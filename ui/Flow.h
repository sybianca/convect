// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "Binding.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace convect::ui {

class Flow : public juce::Component {
public:
    explicit Flow(Binding& binding) : binding_(binding) {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }

    ~Flow() override { endDrag(); }

    void update(const Parameters& p, const MeterFrame& frame) {
        const auto& next = frame.valid ? frame.controls : p;
        if (controls_.values==next.values && phase1_==frame.phase1 && phase2_==frame.phase2
            && (!frame.valid || sampleRate_==frame.sampleRate)) return;
        controls_ = next;
        phase1_ = frame.valid && std::isfinite(frame.phase1) ? frame.phase1 : 0.0;
        phase2_ = frame.valid && std::isfinite(frame.phase2) ? frame.phase2 : 0.0;
        sampleRate_ = frame.valid && std::isfinite(frame.sampleRate) && frame.sampleRate > 1000
            ? frame.sampleRate : 48000.0;
        repaint();
    }

    void paint(juce::Graphics& g) override {
        g.addTransform(juce::AffineTransform::scale(getWidth() / 950.f, getHeight() / 248.f));
        g.setColour(juce::Colour(0xff191e22));
        g.fillRoundedRectangle(0.f, 0.f, 950.f, 248.f, 5.f);
        g.setColour(juce::Colour(0xff434b51));
        g.drawRoundedRectangle(.5f, .5f, 949.f, 247.f, 5.f, 1.f);
        const int mode = std::clamp(int(controls_[Param::mode]), 0, 2);
        const auto centerParam = centerFor(mode);
        const float center = sanitize(centerParam, controls_[centerParam]);
        const float depth = sanitize(Param::depth, controls_[Param::depth]) / 100.f;
        const float feedback = std::abs(sanitize(Param::feedback, controls_[Param::feedback])) / 100.f;
        const float drive = sanitize(Param::drive, controls_[Param::drive]) / 30.f;
        const float offset = sanitize(Param::offset, controls_[Param::offset]) * float(std::numbers::pi / 180.0);
        const int variant = mode == 0 ? int(sanitize(Param::chorus_style, controls_[Param::chorus_style]))
                                     : int(sanitize(Param::stages, controls_[Param::stages]));
        const int count = mode == 0 ? (variant == 2 ? 4 : 2) : mode == 1 ? 16 : 2 + variant;
        auto xHz = [](double hz) { return float(44.0 + 881.0 * std::log(std::max(1.0, hz) / 20.0) / std::log(1000.0)); };
        auto position = [&](int j, double wave) -> float {
            if (mode == 0) return float(105.0 - 19.0 * 4.0 * depth * wave);
            if (mode == 1) {
                const double delay = std::max(1.0 / sampleRate_, center * .001 * (1.0 + .93 * depth * wave));
                return xHz((j + .5) / delay);
            }
            const int stages = 4 + 2 * variant;
            const double frequency = std::clamp(center * std::exp2(2.3 * depth * wave), 20.0, .45 * sampleRate_);
            const double warped = std::tan(std::numbers::pi * frequency / sampleRate_);
            const double notch = sampleRate_ / std::numbers::pi * std::atan(warped * std::tan(std::numbers::pi * (2*j+1) / (2*stages)));
            return xHz(notch);
        };
        g.setFont(font(11.f));
        g.setColour(juce::Colour(0xff344048));
        for (int j = 0; j < 5; ++j) {
            float y = 29.f + j * 38.f;
            g.drawHorizontalLine(int(y), 44.f, 925.f);
            if (mode == 0) {
                g.setColour(juce::Colour(0xff92a1ac));
                g.drawText(juce::String(center + 4.f - 2.f*j, 1), 6, int(y)-8, 37, 16, juce::Justification::centredLeft);
                g.setColour(juce::Colour(0xff344048));
            }
        }
        for (int hz : {20,50,100,200,500,1000,2000,5000,10000,20000}) {
            float x = xHz(hz);
            g.setColour(juce::Colour(0xff344048)); g.drawVerticalLine(int(x), 14.f, 189.f);
            if (mode != 0) {
                g.setColour(juce::Colour(0xff92a1ac));
                const juce::String label = hz >= 1000 ? juce::String(hz/1000) + "k" : juce::String(hz);
                g.drawText(label, int(x)-16, 190, 32, 18, juce::Justification::centred);
            }
        }
        {
            juce::Graphics::ScopedSaveState save(g);
            g.reduceClipRegion(juce::Rectangle<int>(44, 8, 882, 182));
            g.setColour(juce::Colour(0xff84c4ff).withAlpha(mode ? .045f : .08f));
            for (int j = 0; j < (mode ? count : 1); ++j) {
                float a = position(j, -1), b = position(j, 1);
                if (mode) g.fillRect(std::min(a,b), 8.f, std::abs(a-b), 182.f);
                else g.fillRect(44.f, std::min(a,b), 882.f, std::abs(a-b));
            }
            const float length = .34f + .66f * feedback;
            const int strands = 2 + int(std::round(drive * (mode==1 ? 4 : 9)));
            // Rasterise the strands together. Stroking hundreds of separate
            // gradient paths on the message thread is costly at Retina scale.
            const int scale = g.getInternalContext().getPhysicalPixelScaleFactor() > 1.1f ? 2 : 1;
            if (layer.getWidth()!=950*scale)
                layer=juce::Image(juce::Image::ARGB,950*scale,212*scale,true,juce::SoftwareImageType{});
            else layer.clear(layer.getBounds());
            std::array<juce::Point<float>,32> heads;
            int nHeads=0;
            {
                juce::Image::BitmapData pixels(layer,juce::Image::BitmapData::readWrite);
                for (int j = 0; j < count; ++j) {
                    const int channels = mode == 0 ? 1 : (offset > 0 ? 2 : 1);
                    for (int ch = 0; ch < channels; ++ch) {
                        const bool second = mode == 0 && (variant == 1 || (variant == 2 && j >= 2));
                        const int channel = mode == 0 ? j % 2 : ch;
                        const double phase = (second ? phase2_ + .31 * 2 * std::numbers::pi : phase1_) + channel * offset;
                        const double speed = second ? 1.57 : 1.0;
                        const auto colour = channel ? juce::Colour(0xff50aaff) : juce::Colour(0xffb0e5ff);
                        std::array<float,81> curve;
                        for (int i=0;i<=80;++i) {
                            const float t = float(i)/80.f*length;
                            curve[i] = position(j,std::sin(phase-2*std::numbers::pi*t*(mode ? .81 : 1.28)*speed));
                        }
                        for (int k = -strands; k <= strands; ++k) {
                            float lastX=0,lastY=0;
                            for (int i = 0; i <= 80; ++i) {
                                const float t = float(i) / 80.f * length;
                                const float spread = k * (mode==1 ? 2.f : 1.35f) * (.45f + drive * 1.35f) * (1.f + .43f * std::sin(t*14.f+j+k*.12f)) * (.25f + std::sin(t*float(std::numbers::pi)));
                                const float x = mode ? curve[i] + spread : 923.f - t * 879.f;
                                const float y = mode ? 185.f - t * 170.f : curve[i] + spread;
                                if (i>0) {
                                    const float f=(i-.5f)/80.f;
                                    const auto ink=colour.interpolatedWith(juce::Colour(0xff3774bf),f);
                                    segment(pixels,lastX*scale,lastY*scale,x*scale,y*scale,
                                            (k ? .82f : 1.65f)*scale,ink.getPixelARGB(),
                                            (1.f-f)*(k ? .24f : .98f));
                                }
                                lastX=x; lastY=y;
                            }
                        }
                        heads[nHeads++] = mode ? juce::Point<float>{curve[0],185.f}
                                               : juce::Point<float>{923.f,curve[0]};
                    }
                }
            }
            g.setOpacity(1);
            g.drawImage(layer,juce::Rectangle<float>(0,0,950,212));
            g.setColour(juce::Colour(0xffdcf5ff));
            for (int i=0;i<nHeads;++i)
                g.fillEllipse(heads[i].x-2.5f,heads[i].y-2.5f,5.f,5.f);
        }
        g.setColour(juce::Colour(0xff343c41)); g.drawHorizontalLine(212, 0.f, 950.f);
        g.setFont(font(12.f, true)); g.setColour(juce::Colour(0xff93cdff));
        const char* names[] = {"Voice delay", "Comb notches", "Phase notches"};
        const auto value = mode == 2 ? juce::String(juce::roundToInt(center)) + " Hz" : juce::String(center, mode==1 ? 2 : 1) + " ms";
        g.drawText(juce::String(names[mode]) + juce::String::fromUTF8("  ·  ") + value + " / " + juce::String(juce::roundToInt(depth*100.f)) + "%", 14, 213, 330, 34, juce::Justification::centredLeft);
        g.setFont(font(12.f)); g.setColour(juce::Colour(0xffacbdc8));
        g.drawText(juce::String::fromUTF8("Drag ↔ Center    ↕ Depth"), 345, 213, 260, 34, juce::Justification::centred);
        g.drawText(juce::String::fromUTF8(mode ? "Estimated response  ·  log Hz" : "Time →  ·  ms"), 650, 213, 286, 34, juce::Justification::centredRight);
    }

    void mouseDown(const juce::MouseEvent& e) override {
        if (!e.mods.isLeftButtonDown()) return;
        dragCenter_ = centerFor(std::clamp(int(controls_[Param::mode]), 0, 2));
        startCenter_ = normalize(dragCenter_, binding_.get(dragCenter_));
        startDepth_ = normalize(Param::depth, binding_.get(Param::depth));
        dragging_ = true;
        binding_.begin(dragCenter_); binding_.begin(Param::depth);
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (!dragging_) return;
        const float sx = 950.f / std::max(1, getWidth()), sy = 248.f / std::max(1, getHeight());
        binding_.set(dragCenter_, denormalize(dragCenter_, startCenter_ + e.getDistanceFromDragStartX()*sx/500.f));
        binding_.set(Param::depth, denormalize(Param::depth, startDepth_ - e.getDistanceFromDragStartY()*sy/175.f));
    }
    void mouseUp(const juce::MouseEvent&) override { endDrag(); }
    void endDrag() {
        if (dragging_) { binding_.end(dragCenter_); binding_.end(Param::depth); dragging_ = false; }
    }
private:
    juce::Image layer;
    static void segment(const juce::Image::BitmapData& image,float x,float y,float endX,float endY,
                        float width,juce::PixelARGB ink,float alpha) {
        const bool steep=std::abs(endY-y)>std::abs(endX-x);
        if (steep) { std::swap(x,y); std::swap(endX,endY); }
        if (endX<x) { std::swap(x,endX); std::swap(y,endY); }
        if (endX==x) return;
        const float slope=(endY-y)/(endX-x);
        const float edge=.5f*(1.f+width*std::sqrt(1.f+slope*slope));
        const int stop=std::min(int(std::ceil(endX)),steep ? image.height : image.width);
        for (int u=std::max(0,int(std::ceil(x)));u<stop;++u) {
            const float centre=y+(u-x)*slope;
            const int last=std::min(int(centre+edge), (steep ? image.width : image.height)-1);
            for (int v=std::max(0,int(std::ceil(centre-edge)));v<=last;++v) {
                const float cover=std::clamp(edge-std::abs(v-centre),0.f,1.f);
                auto* pixel=image.getPixelPointer(steep ? v : u, steep ? u : v);
                reinterpret_cast<juce::PixelARGB*>(pixel)->blend(ink,juce::uint32(255*alpha*cover));
            }
        }
    }

    static Param centerFor(int mode) noexcept {
        return mode == 0 ? Param::chorus_center : mode == 1 ? Param::flanger_center : Param::phaser_center;
    }
    Binding& binding_;
    Parameters controls_{};
    double phase1_{}, phase2_{}, sampleRate_{48000};
    Param dragCenter_{Param::chorus_center};
    float startCenter_{}, startDepth_{};
    bool dragging_{};
};
}
