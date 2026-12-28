// SPDX-License-Identifier: AGPL-3.0-only
#include "Modulation.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

static void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    convect::Modulation modulation;
    modulation.prepare(48000.0);
    modulation.advance(1.0, false);
    check(std::abs(modulation.phase(false) - 2.0 * std::numbers::pi / 48000.0) < 1e-12,
          "base phase increment");
    check(std::abs(modulation.phase(true) - 1.57 * modulation.phase(false)) < 1e-12,
          "second voice rate multiplier");

    const double first = modulation.phase(false);
    modulation.advance(8.0, true);
    check(modulation.phase(false) == first, "hold freezes phase");

    modulation.restore(-1.0, 2.0 * std::numbers::pi + 0.25);
    check(modulation.phase(false) >= 0.0 && modulation.phase(false) < 2.0 * std::numbers::pi,
          "restored phase wraps");
    check(std::abs(modulation.phase(true) - 0.25) < 1e-12, "restores second phase");
    check(std::abs(modulation.sine(false, 90.0f) -
                   static_cast<float>(std::sin(modulation.phase(false) + std::numbers::pi / 2.0))) < 1e-6f,
          "degree offset");
    check(std::abs(modulation.sine(true, 0.0f) -
                   static_cast<float>(std::sin(0.25 + 0.31 * 2.0 * std::numbers::pi))) < 1e-6f,
          "second voice phase offset");

    check(std::abs(convect::syncedRate(2, 120.0, 4, 4) - 0.5) < 1e-12, "one bar sync rate");
    check(std::abs(convect::syncedRate(4, 120.0, 4, 4) - 2.0) < 1e-12, "quarter bar sync rate");
    check(std::abs(convect::syncedRate(2, 120.0, 3, 4) - (2.0 / 3.0)) < 1e-12,
          "signature aware sync rate");
    check(convect::syncedRate(-1, 120.0, 4, 4) == 0.0, "invalid division");
}
