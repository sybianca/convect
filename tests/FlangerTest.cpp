// SPDX-License-Identifier: AGPL-3.0-only
#include "Flanger.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <numbers>

static void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    constexpr double sampleRate = 48000.0;
    convect::Flanger flanger;
    flanger.prepare(sampleRate);

    // Fixed 2 ms delay: an impulse appears at the wet output after 96 samples.
    for (int n = 0; n < 96; ++n) {
        check(std::abs(flanger.read(2.0f, 0.0f, 0.0f)) < 1e-7f, "impulse arrives after configured delay");
        flanger.push(n == 0 ? 1.0f : 0.0f);
    }
    check(std::abs(flanger.read(2.0f, 0.0f, 0.0f) - 1.0f) < 1e-6f, "impulse wet sample at 2 ms");
    flanger.push(0.0f);
    check(std::abs(flanger.read(2.0f, 0.0f, 0.0f)) < 1e-7f, "impulse ends after one sample");

    // Equal dry/wet mix cancels at the first ideal comb notch, 1/(2T).
    flanger.reset();
    constexpr int delaySamples = 192; // 4 ms
    constexpr double notchHz = sampleRate / (2.0 * delaySamples);
    double sumSquares = 0.0;
    int measured = 0;
    for (int n = 0; n < 24000; ++n) {
        const float input = static_cast<float>(std::sin(2.0 * std::numbers::pi * notchHz * n / sampleRate));
        const float wet = flanger.read(4.0f, 0.0f, 0.0f);
        flanger.push(input);
        if (n > 12000) {
            const double mixed = 0.5 * (static_cast<double>(input) + wet);
            sumSquares += mixed * mixed;
            ++measured;
        }
    }
    const double rms = std::sqrt(sumSquares / measured);
    check(rms < 1e-4, "equal mix has comb cancellation at (k + 1/2) / T");

    flanger.reset();
    check(flanger.read(0.25f, 1.0f, -1.0f) == 0.0f, "minimum flanger delay remains causal after reset");
    flanger.push(0.75f);
    check(std::abs(flanger.read(0.25f, 1.0f, -1.0f) - 0.75f) < 1e-6f,
          "minimum internal delay is one sample");
}
