// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "Delay.h"

#include <algorithm>
#include <cmath>

namespace convect {

class Flanger {
public:
    void prepare(double sampleRate) {
        sampleRate_ = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 0.0;
        delay_.prepare(sampleRate_);
    }

    void reset() { delay_.reset(); }

    [[nodiscard]] float read(float centerMs, float depth01, float sine) noexcept {
        if (sampleRate_ <= 0.0 || !std::isfinite(centerMs) || !std::isfinite(depth01) ||
            !std::isfinite(sine))
            return 0.0f;

        const double center = std::max(0.0, static_cast<double>(centerMs));
        const double depth = std::clamp(static_cast<double>(depth01), 0.0, 1.0);
        const double wave = std::clamp(static_cast<double>(sine), -1.0, 1.0);
        const double delaySamples = center * (1.0 + 0.93 * depth * wave) * sampleRate_ / 1000.0;
        return delay_.read(static_cast<float>(std::max(1.0, delaySamples)));
    }

    void push(float input) noexcept { delay_.push(input); }

private:
    double sampleRate_ = 0.0;
    Delay delay_;
};

} // namespace convect
