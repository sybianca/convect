// SPDX-License-Identifier: AGPL-3.0-only

#pragma once

#include <cmath>
#include <numbers>

namespace convect {

class Modulation {
public:
    void prepare(double sampleRate) {
        sampleRate_ = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 0.0;
        firstPhase_ = 0.0;
        secondPhase_ = 0.0;
    }

    void advance(double rateHz, bool hold) {
        if (hold || sampleRate_ <= 0.0 || !std::isfinite(rateHz))
            return;

        const double baseIncrement = 2.0 * std::numbers::pi * rateHz / sampleRate_;
        firstPhase_ = wrap(firstPhase_ + baseIncrement);
        secondPhase_ = wrap(secondPhase_ + baseIncrement * 1.57);
    }

    [[nodiscard]] float sine(bool secondVoice, float offsetDegrees) const {
        const double voicePhase = secondVoice
            ? secondPhase_ + 0.31 * 2.0 * std::numbers::pi
            : firstPhase_;
        const double offset = std::isfinite(offsetDegrees)
            ? static_cast<double>(offsetDegrees) * std::numbers::pi / 180.0
            : 0.0;
        return static_cast<float>(std::sin(voicePhase + offset));
    }

    [[nodiscard]] double phase(bool secondVoice) const {
        return secondVoice ? secondPhase_ : firstPhase_;
    }

    void restore(double first, double second) {
        firstPhase_ = wrap(first);
        secondPhase_ = wrap(second);
    }

private:
    static double wrap(double phase) {
        if (!std::isfinite(phase))
            return 0.0;
        constexpr double tau = 2.0 * std::numbers::pi;
        phase = std::fmod(phase, tau);
        return phase < 0.0 ? phase + tau : phase;
    }

    double sampleRate_ = 0.0;
    double firstPhase_ = 0.0;
    double secondPhase_ = 0.0;
};

// division indexes the SPEC order: 4 bars, 2 bars, 1 bar, then 1/2 through 1/16 bar.
[[nodiscard]] inline double syncedRate(int division, double bpm, int numerator, int denominator) {
    constexpr double barFractions[] = {4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 0.0625};
    if (division < 0 || division >= 7 || !std::isfinite(bpm) || bpm <= 0.0 ||
        numerator <= 0 || denominator <= 0)
        return 0.0;
    const double secondsPerBar = 60.0 * static_cast<double>(numerator) * 4.0 /
                                 (bpm * static_cast<double>(denominator));
    return 1.0 / (secondsPerBar * barFractions[division]);
}

} // namespace convect
