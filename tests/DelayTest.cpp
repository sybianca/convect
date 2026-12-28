// SPDX-License-Identifier: AGPL-3.0-only
#include "Delay.h"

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
    convect::Delay delay;
    delay.prepare(1000.0); // 40 samples
    check(delay.read(1.0f) == 0.0f, "fresh delay reads zero");
    delay.push(1.0f);
    check(delay.read(1.0f) == 1.0f, "minimum delay reads latest sample before next push");
    delay.push(3.0f);
    check(delay.read(1.0f) == 3.0f, "integer delay one");
    check(std::abs(delay.read(1.5f) - 2.0f) < 1e-6f, "fractional linear interpolation");
    check(delay.read(0.0f) == 3.0f, "delay clamps to one sample");

    delay.reset();
    check(delay.read(1.0f) == 0.0f, "reset invalidates old samples");
    delay.push(7.0f);
    check(delay.read(1.0f) == 7.0f, "reads sample after reset");
    check(delay.read(100.0f) == 0.0f, "unwritten history reads zero");

    delay.prepare(100.0); // 4 samples
    for (int i = 1; i <= 6; ++i)
        delay.push(static_cast<float>(i));
    check(delay.read(1.0f) == 6.0f, "ring wrap newest sample");
    check(delay.read(4.0f) == 3.0f, "maximum prepared delay");
    check(delay.read(40.0f) == 3.0f, "delay clamps to capacity");
}
