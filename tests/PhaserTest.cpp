// SPDX-License-Identifier: AGPL-3.0-only
// Standalone checks: clang++ -std=c++20 -Iengine tests/PhaserTest.cpp -o /tmp/phaser-test && /tmp/phaser-test
#include "Phaser.h"

#include <cmath>
#include <cstdlib>

namespace { void check(bool condition) { if (!condition) std::abort(); } }

static double responseAt(double frequency, int stages)
{
    constexpr double fs = 48000.0;
    convect::Phaser p;
    p.prepare(fs);
    // Measure the settled sinusoidal amplitude from in-phase and quadrature projections.
    double cosine = 0.0, sine = 0.0;
    constexpr int n = 48000;
    for (int i = 0; i < n; ++i)
    {
        const double phase = 2.0 * 3.14159265358979323846 * frequency * i / fs;
        const float input = static_cast<float>(std::sin(phase));
        const float wet = p.process(input, 1000.0f, 0.0f, 0.0f, stages);
        const float output = 0.5f * (input + wet);
        if (i >= n / 2) { cosine += output * std::cos(phase); sine += output * std::sin(phase); }
    }
    const double amplitude = 2.0 * std::sqrt(cosine * cosine + sine * sine) / (n / 2);
    return amplitude;
}

int main()
{
    for (int stages : {4, 6, 8})
    {
        constexpr double fs = 48000.0;
        constexpr double center = 1000.0;
        const int notchCount = stages / 2;
        for (int k = 0; k < notchCount; ++k)
        {
            const double tangent = std::tan(3.14159265358979323846 * center / fs)
                * std::tan((2.0 * k + 1.0) * 3.14159265358979323846 / (2.0 * stages));
            const double notchHz = fs / 3.14159265358979323846 * std::atan(tangent);
            const double notch = responseAt(notchHz, stages);
            const double neighbor = responseAt(notchHz * 1.1, stages);
            check(notch < 0.02);
            check(neighbor > notch + 0.05);
        }
    }
    convect::Phaser p;
    p.prepare(48000.0);
    const float a = p.process(0.25f, 740.0f, 0.8f, 0.0f, 4);
    p.reset();
    const float b = p.process(0.25f, 740.0f, 0.8f, 0.0f, 4);
    check(a == b);
    return 0;
}
