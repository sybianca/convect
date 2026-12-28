// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cmath>
#include "Knob.h"

namespace convect::ui {

class LevelMeter final : public juce::Component {
public:
    explicit LevelMeter(juce::String label) : label_(std::move(label)) { setSize(86, 84); }

    void refresh(float peakLinear) {
        float next = std::max(peak_*.84f, std::isfinite(peakLinear) ? peakLinear : 0.f);
        if (next < .001f) next=0;
        if (next == peak_) return;
        peak_=next;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xffb9bec2));
        g.setFont(font(12.0f, true));
        g.drawText(label_, 0, 0, getWidth(), 18, juce::Justification::centredLeft);
        auto track = juce::Rectangle<float>(0, 26, static_cast<float>(getWidth()-4), 6);
        g.setColour(juce::Colour(0xff171a1c)); g.fillRoundedRectangle(track, 2.0f);
        const float db = peak_ > 0.0f ? juce::Decibels::gainToDecibels(peak_, -60.0f) : -60.0f;
        const float amount = juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 48.0f);
        g.setColour(juce::Colour(db > 0 ? 0xffff9855 : 0xff77c5f5));
        g.fillRoundedRectangle(track.withWidth(track.getWidth()*amount), 2.0f);
        g.setColour(juce::Colour(0xff899196)); g.setFont(font(11.0f));
        g.drawText(db <= -60.0f ? juce::String::fromUTF8("−∞ dB") : juce::String(db, 1) + " dB",
                   0, 37, getWidth(), 18, juce::Justification::centredLeft);
    }
private:
    juce::String label_;
    float peak_ = 0.0f;
};

class Ducking final : public juce::Component {
public:
    explicit Ducking(Binding& binding) : binding_(binding), effect_(binding, Param::duck, "Effect"),
        dry_(binding, Param::duck_dry, "Dry"), threshold_(binding, Param::duck_threshold, "Threshold"),
        release_(binding, Param::duck_release, "Release") {
        addAndMakeVisible(effect_); addAndMakeVisible(dry_);
        addAndMakeVisible(threshold_); addAndMakeVisible(release_);
        addAndMakeVisible(sourceLabel_); addAndMakeVisible(input_); addAndMakeVisible(sidechain_);
        setSize(950, 92);
        sourceLabel_.setText("Source", juce::dontSendNotification);
        sourceLabel_.setJustificationType(juce::Justification::centred);
        sourceLabel_.setFont(font(12.0f, true));
        setupChoice(input_, "Input", 0); setupChoice(sidechain_, "Sidechain", 1);
        refresh(0.0f);
    }

    void refresh(float reductionDb) {
        effect_.refresh(); dry_.refresh(); threshold_.refresh(); release_.refresh();
        const auto previous = reductionDb_;
        reductionDb_ = std::isfinite(reductionDb) ? std::clamp(reductionDb, 0.0f, 24.0f) : 0.0f;
        const bool active = binding_.get(Param::duck) > 0.0001f || binding_.get(Param::duck_dry) > 0.0001f;
        const bool changed = active_!=active || previous!=reductionDb_;
        active_ = active;
        const float alpha = active ? 1.0f : 0.46f;
        threshold_.setAlpha(alpha); release_.setAlpha(alpha); sourceLabel_.setAlpha(alpha);
        input_.setAlpha(alpha); sidechain_.setAlpha(alpha);
        input_.setToggleState(binding_.get(Param::duck_source) < 0.5f, juce::dontSendNotification);
        sidechain_.setToggleState(binding_.get(Param::duck_source) >= 0.5f, juce::dontSendNotification);
        if (changed) repaint(797,0,153,92);
    }

    void paint(juce::Graphics& g) override {
        if (!active_) g.beginTransparencyLayer(.46f);
        g.setColour(juce::Colour(0xffd0d3d5)); g.setFont(font(11.0f));
        g.drawText("Reduction", 800, 13, 135, 16, juce::Justification::centredLeft);
        auto track = juce::Rectangle<float>(800, 39, 150, 6);
        g.setColour(juce::Colour(0xff171a1c)); g.fillRoundedRectangle(track, 2.0f);
        g.setColour(juce::Colour(0xffff9855));
        g.fillRoundedRectangle(track.withWidth(track.getWidth() * reductionDb_ / 24.0f), 2.0f);
        g.setColour(juce::Colour(0xff899196)); g.setFont(font(11.0f));
        g.drawText(juce::String(reductionDb_, 1) + " dB", 800, 53, 150, 17, juce::Justification::centredLeft);
        if (!active_) g.endTransparencyLayer();
    }

    void resized() override {
        effect_.setBounds(0, 4, 98, 88); dry_.setBounds(145, 4, 98, 88);
        sourceLabel_.setBounds(300, 10, 144, 18); input_.setBounds(300, 34, 58, 30); sidechain_.setBounds(362, 34, 82, 30);
        threshold_.setBounds(475, 4, 98, 88); release_.setBounds(621, 4, 98, 88);
    }
private:
    void setupChoice(juce::TextButton& button, const juce::String& text, float value) {
        button.setButtonText(text); button.setClickingTogglesState(false);
        button.onClick = [this, value] { binding_.begin(Param::duck_source); binding_.set(Param::duck_source, value); binding_.end(Param::duck_source); refresh(reductionDb_); };
        button.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff292d30));
        button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffd9e0e4));
        button.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffaeb5b9));
        button.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff25292b));
    }
    Binding& binding_;
    Knob effect_, dry_, threshold_, release_;
    juce::Label sourceLabel_;
    juce::TextButton input_, sidechain_;
    bool active_{};
    float reductionDb_ = 0.0f;
};

} // namespace convect::ui
