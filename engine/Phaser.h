// SPDX-License-Identifier: AGPL-3.0-only
// First-order all-pass phaser stages with a parallel dry path.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace convect
{

class Phaser
{
public:
    void prepare(double sampleRate) noexcept
    {
        sampleRate_ = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 48000.0;
        reset();
    }

    void reset() noexcept
    {
        for (auto& s : state_) s = {};
        coefficient_ = 0.0f;
        cachedFrequency_ = -1.0;
    }

    float process(float input, float centerHz, float depth01, float sine, int stages) noexcept
    {
        const int count = stages <= 5 ? 4 : (stages <= 7 ? 6 : 8);
        if (!std::isfinite(input)) input = 0.0f;
        if (!std::isfinite(centerHz)) centerHz = 20.0f;
        centerHz = static_cast<float>(std::clamp(static_cast<double>(centerHz), 20.0, 0.45 * sampleRate_));
        if (!std::isfinite(depth01)) depth01 = 0.0f;
        if (!std::isfinite(sine)) sine = 0.0f;
        const double frequency = std::clamp(centerHz * std::exp2(2.3 * std::clamp(static_cast<double>(depth01), 0.0, 1.0)
                                                                    * std::clamp(static_cast<double>(sine), -1.0, 1.0)),
                                            20.0, 0.45 * sampleRate_);
        if (frequency != cachedFrequency_)
        {
            const double tangent = std::tan(3.14159265358979323846 * frequency / sampleRate_);
            coefficient_ = static_cast<float>((tangent - 1.0) / (tangent + 1.0));
            cachedFrequency_ = frequency;
        }
        float wet = input;
        for (int i = 0; i < count; ++i)
        {
            const float output = coefficient_ * wet + state_[static_cast<std::size_t>(i)].x1
                               - coefficient_ * state_[static_cast<std::size_t>(i)].y1;
            state_[static_cast<std::size_t>(i)].x1 = wet;
            state_[static_cast<std::size_t>(i)].y1 = output;
            wet = output;
        }
        return wet;
    }

private:
    struct State { float x1 = 0.0f, y1 = 0.0f; };
    double sampleRate_ = 48000.0;
    double cachedFrequency_ = -1.0;
    std::array<State, 8> state_ {};
    float coefficient_ = 0.0f;
};

} // namespace convect
