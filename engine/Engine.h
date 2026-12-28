// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "Chorus.h"
#include "Flanger.h"
#include "Phaser.h"
#include "Ducker.h"
#include "Modulation.h"
#include "Meters.h"
#include "Parameters.h"
#include "Ramp.h"
#include "Saturation.h"
#include "Oversampler.h"

namespace convect {

class Engine {
    using P = Param;
    struct Mode {
        int type, variant;
        bool operator==(const Mode&) const = default;
    };

    static float gain(float db) noexcept { return std::pow(10.f, db / 20); }
    static float safe(float x) noexcept { return std::isfinite(x) ? x : 0.f; }
    Placement placement = Placement::Sum;

    struct Channel {
        Chorus chorus;
        Flanger flanger;
        Phaser phaser;
        float dc{}, low{}, previous{}, dcCoeff{}, radians{};
        void prepare(double fs) {
            chorus.prepare(fs);
            flanger.prepare(fs);
            phaser.prepare(fs);
            radians = float(2 * std::numbers::pi / fs);
            dcCoeff = 1 - std::exp(-15 * radians);
            reset();
        }
        void reset() noexcept {
            chorus.reset();
            flanger.reset();
            phaser.reset();
            dc = low = previous = 0;
        }
        float tick(Mode m, float x, const Parameters& p, float a, float b, float fade, Placement routing) noexcept {
            const float depth = p[P::depth] * .01f;
            // Delay lines already break the loop. Only the all-pass needs z^-1.
            float wet = previous;
            if (m.type == 0) wet = chorus.read(p[P::chorus_center],depth,a,b,m.variant);
            if (m.type == 1) wet = flanger.read(p[P::flanger_center],depth,a);
            dc += dcCoeff * (wet-dc);
            low += (1-std::exp(-radians*p[P::tone])) * (wet-dc-low);
            const float f = p[P::feedback] * .01f;
            const float input = Saturation::input(routing, x, low * fade * 1.02f * f * (2-std::abs(f)),p[P::drive]);
            if (m.type == 0) chorus.push(input);
            if (m.type == 1) flanger.push(input);
            if (m.type == 2)
                wet = previous = Saturation::limit(phaser.process(input,p[P::phaser_center],depth,a,4+2*m.variant));
            if (!std::isfinite(wet) || !std::isfinite(low)) {
                reset();
                return 0;
            }
            return Saturation::output(routing,wet,p[P::drive]);
        }
    };
    struct Chain {
        Mode mode{};
        Channel channels[2];
        void start(Mode m) noexcept {
            mode = m;
            for (auto& ch : channels) ch.reset();
        }
    } chains[2];
    int active{}, remaining{}, fadeLength{}, rampLength{};
    bool fresh = true;
    Modulation lfo;
    Ducker detector;
    std::array<Ramp,specs.size()> ramps;
    Ramp speed;
    Parameters p;
    // A single converter pair per channel, shared by both chains during fades.
    Oversampler converters[2];
    int factor = 1;
    float internalRate{};
    struct Frame {
        Parameters controls;
        Ducker::Gains duck;
        float original[2]{}, dry[2]{}, hz{};
        Mode mode{};
    };
    static constexpr int historySize = 73;
    std::array<Frame,historySize> history{};
    int cursor{}, priming{};
    const Frame& delayed(int samples) const noexcept {
        return history[(cursor + historySize - samples) % historySize];
    }

public:
    int latencySamples() const noexcept { return converters[0].latencySamples(); }

    void prepare(double fs, Placement routing = Placement::Sum, int oversampling = 1) {
        factor = oversampling == 2 || oversampling == 4 ? oversampling : 1;
        for (auto& converter : converters) converter.prepare(factor);
        cursor = 0;
        priming = latencySamples()/2;
        placement = routing;
        if (!(fs > 0) || !std::isfinite(fs)) fs = 48000;
        for (auto& chain : chains)
            for (auto& ch : chain.channels) ch.prepare(fs*factor);
        internalRate = float(fs*factor);
        lfo.prepare(fs*factor);
        detector.prepare(fs);
        fadeLength = std::max(1,int(std::lround(.04*fs)));
        rampLength = std::max(1,int(std::lround(.02*fs)));
        active = remaining = 0;
        fresh = true;
    }

    void restorePhase(double first,double second) noexcept {
        lfo.restore(first,second);
        // Keep the restored phase fixed until Hold reaches the wet branch.
        priming = latencySamples()/2;
    }

    void process(float* left, float* right, const float* sideL, const float* sideR,
                 int count, Parameters target, double bpm=120, int num=4, int den=4, MeterFrame* meter=nullptr) noexcept {
        if (meter) *meter = {};
        if (count <= 0) return;
        for (size_t i=0; i<specs.size(); ++i) {
            auto id = static_cast<P>(i);
            target[id] = sanitize(id,target[id]);
            const float value = specs[i].logarithmic ? std::log(target[id]) : target[id];
            if (fresh || (isDiscrete(id) && id != P::bypass)) ramps[i].reset(value);
            else ramps[i].setTarget(value,(id == P::feedback || id == P::bypass) ? rampLength/2 : rampLength);
            if (!ramps[i].moving()) p[id] = target[id];
        }
        const int type = int(target[P::mode]);
        const Mode requested{type,type==1 ? 0 : int(target[type==0 ? P::chorus_style : P::stages])};
        const float hz = target[P::sync] ? float(syncedRate(int(target[P::division]),bpm,num,den)) : target[P::rate];
        if (fresh) {
            chains[active].start(requested);
            speed.reset(std::log(hz));
            Frame initial;
            initial.controls = target;
            initial.hz = hz;
            initial.mode = requested;
            history.fill(initial);
            fresh = false;
        }
        speed.setTarget(std::log(hz),rampLength);
        for (int j=0; j<count; ++j) {
            for (size_t i=0; i<specs.size(); ++i) {
                if (!ramps[i].moving()) continue;
                float v = ramps[i].next();
                p.values[i] = specs[i].logarithmic ? std::exp(v) : v;
            }
            const float original[2]{safe(left[j]),safe(right ? right[j] : left[j])};
            const float in = gain(p[P::input]);
            const float x[2]{safe(original[0]*in), safe(original[1]*in)};
            const float peak = p[P::duck_source]
                ? std::max(sideL ? std::abs(safe(sideL[j])) : 0.f,sideR ? std::abs(safe(sideR[j])) : 0.f)
                : std::max(std::abs(x[0]),std::abs(x[1]));
            const auto duck = detector.process(peak,p[P::duck_threshold],p[P::duck_release],
                                               p[P::duck]/100,p[P::duck_dry]/100);
            history[cursor] = {p, duck, {original[0],original[1]}, {x[0],x[1]},
                               std::exp(speed.next()), requested};
            // Align controls with the interpolation filter, and the direct path,
            // bypass and ducking envelope with the complete round trip.
            const auto& internal = delayed(latencySamples()/2);
            const auto& out = delayed(latencySamples());
            const auto& controls = internal.controls;
            if (!remaining && internal.mode != chains[active].mode) {
                chains[1-active].start(internal.mode);
                remaining = fadeLength;
            }
            const float fade = 1 - float(remaining)/fadeLength;
            float wet[2];
            const auto startPhase = lfo;
            for (int c=0; c<2; ++c) {
                const float offset = c*controls[P::offset];
                lfo = startPhase;
                wet[c] = converters[c].process(x[c], [&](float up) noexcept {
                    const float a = lfo.sine(false,offset), b = lfo.sine(true,offset);
                    lfo.advance(internal.hz,priming || controls[P::hold]!=0);
                    auto run = [&](Chain& chain,float amount) {
                        return chain.channels[c].tick(chain.mode,up,controls,a,b,amount,placement);
                    };
                    const auto first = run(chains[active],1);
                    return remaining ? std::lerp(first,run(chains[1-active],fade),fade) : first;
                });
            }
            if (priming) --priming;
            if (remaining && --remaining == 0) active = 1-active;
            const auto& post = out.controls;
            const float mid = .5f*(wet[0]+wet[1]), side = .005f*post[P::width]*(wet[0]-wet[1]);
            auto mix = [&](int c,float w) {
                const float y = std::lerp(out.dry[c]*out.duck.dry,w*out.duck.effect,post[P::mix]/100);
                return safe(std::lerp(safe(y*gain(post[P::output])),out.original[c],post[P::bypass]));
            };
            left[j] = mix(0,right ? mid+side : mid);
            if (right) right[j] = mix(1,mid-side);
            if (meter) {
                meter->input = std::max({meter->input,std::abs(x[0]),std::abs(x[1])});
                meter->output = std::max({meter->output,std::abs(left[j]),right ? std::abs(right[j]) : 0.f});
                meter->reduction = std::max(meter->reduction,out.duck.reductionDb*(1-post[P::bypass]));
                if (j==count-1) {
                    meter->controls = controls;
                    meter->phase1 = startPhase.phase(false);
                    meter->phase2 = startPhase.phase(true);
                    meter->sampleRate = internalRate;
                    meter->valid = true;
                }
            }
            cursor = (cursor+1)%historySize;
        }
    }
};
}
