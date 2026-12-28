// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "Binding.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace convect::ui {

class Knob final : public juce::Component {
public:
    Knob(Binding& binding, Param parameter, juce::String label, bool big = false)
        : binding_(binding), parameter_(parameter), label_(std::move(label)), big_(big),
          value_(binding.get(parameter)) {
        setWantsKeyboardFocus(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setTitle(label_);
        setDescription(label_ + ", " + displayValue(value_));
    }

    ~Knob() override { if (dragging_) binding_.end(parameter_); }

    void refresh() {
        const float next = binding_.get(parameter_);
        if (!std::isfinite(next) || !std::isfinite(value_) || std::abs(next - value_) > 1.0e-5f) {
            value_ = std::isfinite(next) ? next : specs[paramIndex(parameter_)].initial;
            setDescription(label_ + ", " + displayValue(value_));
            repaint();
        }
    }

    void paint(juce::Graphics& g) override {
        const auto bounds = getLocalBounds().toFloat();
        const float cx = bounds.getCentreX();
        const bool division = parameter_ == Param::division;
        const float diameter = big_ ? 56.0f : 36.0f;
        const float top = big_ ? 26.0f : 25.0f;
        const float cy = top + diameter * 0.5f;
        const float radius = diameter * 0.5f;
        const auto ink = juce::Colour(0xffe4e8eb);

        const auto blue = juce::Colour(0xff83caff);

        g.setColour(ink);
        g.setFont(font(big_ ? 13.f : 12.f, true));
        g.drawFittedText(label_, getLocalBounds().withHeight(big_ ? 17 : 16),
                         juce::Justification::centred, 1);

        if (division) {
            drawDivision(g, cx, cy, diameter, blue, ink);
        } else {
            juce::ColourGradient face(juce::Colour(0xff303538), cx - radius * 0.55f, cy - radius,
                                      juce::Colour(0xff1d2123), cx + radius * 0.60f, cy + radius,
                                      false);
            g.setGradientFill(face);
            g.fillEllipse(cx - radius + 1.4f, cy - radius + 1.4f,
                          diameter - 2.8f, diameter - 2.8f);
            g.setColour(juce::Colour(0xff525b60));
            g.drawEllipse(cx - radius + 0.6f, cy - radius + 0.6f,
                          diameter - 1.2f, diameter - 1.2f, 1.2f);

            constexpr float start = juce::MathConstants<float>::pi * -140.0f / 180.0f;
            constexpr float sweep = juce::MathConstants<float>::pi * 280.0f / 180.0f;
            const float norm = normalize(parameter_, value_);
            juce::Path arc;
            arc.addCentredArc(cx, cy, radius + 2.0f, radius + 2.0f, 0.0f,
                              start, start + sweep * norm, true);
            g.setColour(juce::Colour(0xff35444f));
            juce::Path track;
            track.addCentredArc(cx, cy, radius + 2.0f, radius + 2.0f, 0.0f,
                                start, start + sweep, true);
            g.strokePath(track, juce::PathStrokeType(big_ ? 2.5f : 2.0f,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
            g.setColour(blue);
            g.strokePath(arc, juce::PathStrokeType(big_ ? 2.5f : 2.0f,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

            const float angle = start + sweep * norm;
            const float px = cx + std::sin(angle) * radius * 0.78f;
            const float py = cy - std::cos(angle) * radius * 0.78f;
            g.setColour(ink);
            g.drawLine(cx + .1f*(px-cx), cy + .1f*(py-cy), px, py, big_ ? 2.0f : 1.7f);
        }

        if (division) return;
        g.setColour(blue);
        g.setFont(font(13.f, true));
        const int valueY = big_ ? 88 : 67;
        g.drawFittedText(displayValue(value_), 2, valueY, getWidth() - 4,
                         big_ ? 18 : 17, juce::Justification::centred, 1);

        if (hasKeyboardFocus(true)) {
            g.setColour(blue.withAlpha(0.65f));
            g.drawRoundedRectangle(bounds.reduced(1.0f), 4.0f, 1.0f);
        }

    }

    void mouseDown(const juce::MouseEvent& event) override {
        if (dragging_) return;
        dragging_ = true;
        grabKeyboardFocus();
        dragStartY_ = event.position.y;
        dragStartX_ = event.position.x;
        startValue_ = value_;
        moved_ = false;
        binding_.begin(parameter_);
    }

    void mouseDrag(const juce::MouseEvent& event) override {
        if (!dragging_) return;
        const float dy = event.position.y - dragStartY_;
        const float dx = event.position.x - dragStartX_;
        if (std::abs(dy) + std::abs(dx) > 3.0f)
            moved_ = true;
        if (!moved_)
            return;

        if (parameter_ == Param::division) {
            const int steps = static_cast<int>(std::round(-dy / (event.mods.isShiftDown() ? 30.0f : 10.0f)));
            setValue(static_cast<float>(std::clamp(static_cast<int>(std::round(startValue_)) + steps, 0, 6)));
        } else {
            const float fine = event.mods.isShiftDown() ? 0.1f : 1.0f;
            const float start = normalize(parameter_, startValue_);
            setValue(denormalize(parameter_, start - dy * fine / 160.0f));
        }
    }

    void mouseUp(const juce::MouseEvent& event) override {
        if (!dragging_) return;
        dragging_=false;
        if (parameter_ == Param::division && !moved_) {
            const int current = static_cast<int>(std::round(binding_.get(parameter_)));
            const int direction = event.position.x < getWidth() * 0.5f ? -1 : 1;
            setValue(static_cast<float>(std::clamp(current + direction, 0, 6)));
        }
        binding_.end(parameter_);
    }

    void mouseDoubleClick(const juce::MouseEvent&) override {
        binding_.begin(parameter_);
        setValue(specs[paramIndex(parameter_)].initial);
        binding_.end(parameter_);
    }

    bool keyPressed(const juce::KeyPress& key) override {
        const auto code = key.getKeyCode();
        const bool division = parameter_ == Param::division;
        if (code == juce::KeyPress::homeKey || code == juce::KeyPress::backspaceKey) {
            binding_.begin(parameter_);
            setValue(specs[paramIndex(parameter_)].initial);
            binding_.end(parameter_);
            return true;
        }

        int direction = 0;
        if (code == juce::KeyPress::upKey || code == juce::KeyPress::rightKey ||
            code == juce::KeyPress::pageUpKey)
            direction = 1;
        else if (code == juce::KeyPress::downKey || code == juce::KeyPress::leftKey ||
                 code == juce::KeyPress::pageDownKey)
            direction = -1;
        if (direction == 0)
            return false;

        binding_.begin(parameter_);
        if (division) {
            setValue(static_cast<float>(std::clamp(static_cast<int>(std::round(binding_.get(parameter_))) + direction, 0, 6)));
        } else {
            const float step = key.getModifiers().isShiftDown() ? 0.001f :
                               (code == juce::KeyPress::pageUpKey || code == juce::KeyPress::pageDownKey ? 0.1f : 0.01f);
            const float normalized = normalize(parameter_, binding_.get(parameter_));
            setValue(denormalize(parameter_, normalized + static_cast<float>(direction) * step));
        }
        binding_.end(parameter_);
        return true;
    }

private:
    static constexpr std::array<const char*, 7> divisionNames{
        "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16"
    };

    void setValue(float next) {
        binding_.set(parameter_, next);
        refresh();
    }

    juce::String displayValue(float value) const {
        if (parameter_ == Param::division) {
            const int index = std::clamp(static_cast<int>(std::lround(value)), 0, 6);
            return divisionNames[static_cast<std::size_t>(index)];
        }
        const auto& spec = specs[paramIndex(parameter_)];
        int decimals = 0;
        if (parameter_ == Param::rate)
            decimals = 2;
        else if (parameter_ == Param::flanger_center)
            decimals = 2;
        juce::String number = decimals ? juce::String(value, decimals) : juce::String(juce::roundToInt(value));
        if (decimals > 0) {
            while (number.containsChar('.') && number.endsWithChar('0'))
                number = number.dropLastCharacters(1);
            if (number.endsWithChar('.'))
                number = number.dropLastCharacters(1);
        }
        return number + (spec.unit[0] != '\0' ? (parameter_==Param::offset || spec.unit[0]=='%' ? juce::String{} : juce::String(" ")) + juce::String::fromUTF8(spec.unit) : juce::String{});
    }

    void drawDivision(juce::Graphics& g, float cx, float cy, float diameter,
                      juce::Colour blue, juce::Colour ink) const {
        const float width = diameter + (big_ ? 22.0f : 16.0f);
        const float height = big_ ? 37.0f : 31.0f;
        auto box = juce::Rectangle<float>(cx - width * 0.5f, cy - height * 0.5f, width, height);
        g.setColour(juce::Colour(0xff202527));
        g.fillRoundedRectangle(box, 5.0f);
        g.setColour(juce::Colour(0xff4a555b));
        g.drawRoundedRectangle(box, 5.0f, 1.0f);
        const float arrow = big_ ? 10.0f : 8.0f;
        juce::Path left;
        left.addTriangle(box.getX() + arrow, cy,
                         box.getX() + arrow + 5.0f, cy - 5.0f,
                         box.getX() + arrow + 5.0f, cy + 5.0f);
        juce::Path right;
        right.addTriangle(box.getRight() - arrow, cy,
                          box.getRight() - arrow - 5.0f, cy - 5.0f,
                          box.getRight() - arrow - 5.0f, cy + 5.0f);
        g.setColour(blue.withAlpha(0.85f));
        g.fillPath(left);
        g.fillPath(right);
        g.setColour(ink);
        g.setFont(font(big_ ? 12.0f : 10.5f, true));
        g.drawFittedText(displayValue(value_), box.reduced(13.0f, 2.0f).toNearestInt(),
                         juce::Justification::centred, 1);
    }

    Binding& binding_;
    Param parameter_;
    juce::String label_;
    bool big_{};
    float value_{};
    float dragStartY_{};
    float dragStartX_{};
    float startValue_{};
    bool moved_{},dragging_{};
};

} // namespace convect::ui
