// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

namespace convect {

enum class Placement { Sum, Return, Output };

struct Saturation {
    static float limit(float x) noexcept {
        const float excess = std::abs(x) - .707f;
        return excess <= 0 ? x : std::copysign(.707f + .793f * std::tanh(excess / .793f), x);
    }

    static float saturate(float x, float db) noexcept {
        if (db <= 0) return limit(x);
        const float g = std::pow(10.f, db / 20);
        return std::lerp(limit(x), std::tanh(g * x) / g, std::min(1.f, db / 3));
    }

    // Outside the protected sum, blend from identity to avoid a second
    // limiter appearing abruptly as Drive moves away from zero.
    static float isolated(float x, float db) noexcept {
        if (db <= 0) return x;
        const float g = std::pow(10.f, db / 20);
        return std::lerp(x, std::tanh(g*x)/g, std::min(1.f,db/3));
    }

    static float input(Placement placement, float x, float feedback, float db) noexcept {
        if (db <= 0 || placement == Placement::Output) return limit(x + feedback);
        if (placement == Placement::Return) return limit(x + isolated(feedback, db));
        return saturate(x + feedback, db);
    }

    static float output(Placement placement, float wet, float db) noexcept {
        // Bypass entirely at zero drive: the loop has already been protected.
        return placement == Placement::Output && db > 0 ? isolated(wet, db) : wet;
    }
};
}
