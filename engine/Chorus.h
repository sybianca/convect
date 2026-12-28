// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "Delay.h"
#include <algorithm>
#include <cmath>

namespace convect {

class Chorus {
public:
    void prepare(double sampleRate) {
        sampleRate_ = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 0.0;
        delay_.prepare(sampleRate_);
        reset();
        const double cutoff = std::min(8000.0, sampleRate_ * 0.49);
        filterCoefficient_ = sampleRate_ > 0.0
            ? static_cast<float>(1.0 - std::exp(-2.0 * 3.14159265358979323846 * cutoff / sampleRate_))
            : 1.0f;
    }

    void reset() noexcept {
        delay_.reset();
        filterState_ = 0.0f;
    }

    // sine1 and sine2 are the instantaneous LFO values for the two voice pairs.
    [[nodiscard]] float read(float centerMs, float depth01, float sine1, float sine2,
                             int style) noexcept {
        if (!(sampleRate_ > 0.0)) return 0.0f;
        const float center = std::isfinite(centerMs) ? std::clamp(centerMs, 6.0f, 28.0f) : 17.0f;
        const float depth = std::isfinite(depth01) ? std::clamp(depth01, 0.0f, 1.0f) : 0.0f;
        sine1 = std::isfinite(sine1) ? std::clamp(sine1, -1.0f, 1.0f) : 0.0f;
        sine2 = std::isfinite(sine2) ? std::clamp(sine2, -1.0f, 1.0f) : 0.0f;
        const float amplitudeMs = 4.0f * depth;
        const auto voice = [&](float lfo) noexcept {
            const float ms = center + amplitudeMs * lfo;
            return delay_.read(ms * static_cast<float>(sampleRate_ / 1000.0));
        };
        float wet = 0.0f;
        switch (style) {
            case 0: wet = voice(sine1); break;
            case 1: wet = voice(sine2); break;
            default:
                wet = 0.5f * (voice(sine1) + voice(sine2));
                break;
        }
        filterState_ += filterCoefficient_ * (wet - filterState_);
        return filterState_;
    }

    void push(float input) noexcept { delay_.push(std::isfinite(input) ? input : 0.0f); }

private:
    Delay delay_;
    double sampleRate_ = 0.0;
    float filterCoefficient_ = 1.0f;
    float filterState_ = 0.0f;
};

} // namespace convect
