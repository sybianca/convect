// SPDX-License-Identifier: AGPL-3.0-only
// Standalone checks: clang++ -std=c++20 -Iengine tests/DuckerTest.cpp -o /tmp/ducker-test && /tmp/ducker-test
#include "Ducker.h"

#include <cstdlib>

namespace { void check(bool condition) { if (!condition) std::abort(); } }
#include <cmath>

int main()
{
    using convect::Ducker;
    constexpr int fs = 48000;
    Ducker d;
    d.prepare(fs);

    // At 6 dB above threshold the detector reaches full 24 dB reduction.
    Ducker::Gains g;
    for (int i = 0; i < fs; ++i) g = d.process(2.0f, 0.0f, 150.0f, 1.0f, 0.5f);
    check(std::abs(g.reductionDb - 24.0f) < 0.03f);
    check(std::abs(g.effect - std::pow(10.0f, -24.0f / 20.0f)) < 0.002f);
    check(std::abs(g.dry - std::pow(10.0f, -12.0f / 20.0f)) < 0.002f);

    // No duck amount gives unity gain; release decays after the key goes quiet.
    d.reset();
    for (int i = 0; i < fs; ++i) g = d.process(2.0f, 0.0f, 100.0f, 0.0f, 0.0f);
    check(g.effect == 1.0f && g.dry == 1.0f);
    d.reset();
    for (int i = 0; i < fs; ++i) g = d.process(2.0f, 0.0f, 100.0f, 1.0f, 1.0f);
    const float before = g.reductionDb;
    for (int i = 0; i < 4800; ++i) g = d.process(0.0f, 0.0f, 100.0f, 1.0f, 1.0f);
    check(g.reductionDb < before);
    check(g.reductionDb >= 0.0f);

    // Threshold and release are applied on the next sample, with finite output.
    for (int i = 0; i < fs; ++i) g = d.process(0.5f, -6.0206f, 150.0f, 1.0f, 1.0f);
    check(std::isfinite(g.effect) && std::isfinite(g.reductionDb));
    return 0;
}
