// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>

namespace convect {

inline float stimulus(int scene, double t) noexcept {
    if (!std::isfinite(t) || t < 0.0 || t >= 6.0)
        return 0.0f;

    constexpr double pi = 3.1415926535897932384626433832795;
    const double attack = 1.0 - std::exp(-t / 0.045);
    const double release = std::min(1.0, std::max(0.0, (6.0 - t) / 0.30));
    const double envelope = attack * release;

    if (scene == 0) {
        // A held, harmonically rich synthetic note with fixed pitch to expose modulation.
        const double phase = 2.0 * pi * 110.0 * t;
        const double note = 0.75 * (0.55 * std::sin(phase) +
                                    0.25 * std::sin(2.0 * phase + 0.12) +
                                    0.13 * std::sin(3.0 * phase + 0.31) +
                                    0.07 * std::sin(4.0 * phase + 0.47));
        return static_cast<float>(envelope * note);
    }

    if (scene == 1) {
        // Slowly moving original pad: a low triad with upper partials and soft beating.
        const double a = 2.0 * pi * 146.83 * t;
        const double c = 2.0 * pi * 174.61 * t;
        const double e = 2.0 * pi * 220.0 * t;
        const double motion = 0.5 + 0.5 * std::sin(2.0 * pi * 0.11 * t);
        const double pad = 0.62 * (0.37 * std::sin(a) +
                                   0.31 * std::sin(c + 0.18 * std::sin(2.0 * pi * 0.17 * t)) +
                                   0.22 * std::sin(e) +
                                   0.10 * motion * std::sin(2.0 * a));
        return static_cast<float>(envelope * pad);
    }

    if (scene == 2) {
        // 120 BPM: kick on beats 1/3 and snare on 2/4, two beats per second.
        const double beatPosition = t * 2.0;
        const int beat = static_cast<int>(std::floor(beatPosition));
        const double withinBeat = (beatPosition - static_cast<double>(beat)) * 0.5;
        const double kickAge = (beat % 2 == 0) ? withinBeat : -1.0;
        const double snareAge = (beat % 2 != 0) ? withinBeat : -1.0;
        double drums = 0.0;

        if (kickAge >= 0.0) {
            const double env = std::exp(-kickAge * 19.0);
            const double cycles = 48.0 * kickAge + 92.0 / 28.0 * (1 - std::exp(-kickAge * 28.0));
            drums += 0.58 * env * std::sin(2.0 * pi * cycles);
            drums += 0.10 * std::exp(-kickAge * 75.0);
        }
        if (snareAge >= 0.0) {
            const double env = std::exp(-snareAge * 24.0);
            const double noise = 0.55 * std::sin(2.0 * pi * 721.0 * t + 0.3) +
                                 0.30 * std::sin(2.0 * pi * 1177.0 * t + 1.1) +
                                 0.15 * std::sin(2.0 * pi * 1931.0 * t + 2.0);
            const double body = std::sin(2.0 * pi * 185.0 * snareAge);
            drums += 0.48 * env * (0.72 * noise + 0.28 * body);
        }
        return static_cast<float>(drums * release * (1 - std::exp(-withinBeat * 3000)));
    }

    return 0.0f;
}

} // namespace convect
