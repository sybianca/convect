// SPDX-License-Identifier: AGPL-3.0-only
#include "Chorus.h"
#include <cmath>
#include <cstdlib>

#define CHECK(x) do { if (!(x)) std::abort(); } while (false)

int main() {
    using convect::Chorus;
    constexpr double sr = 48000.0;
    Chorus c;
    c.prepare(sr);
    // Impulse is read at the requested center delay and produces a finite wet response.
    float peak = 0.0f;
    for (int n = 0; n < 1800; ++n) {
        const float wet = c.read(15.0f, 0.0f, 0.0f, 0.0f, 0);
        CHECK(std::isfinite(wet));
        peak = std::max(peak, std::abs(wet));
        c.push(n == 0 ? 1.0f : 0.0f);
    }
    CHECK(peak > 0.01f);
    c.reset();
    // Per channel, I and II each read one voice. I+II averages both.
    for (int style = 0; style < 3; ++style) {
        c.reset();
        for (int n = 0; n <= 480; ++n) {
            const float out = c.read(6, 1, -1, 1, style);
            if (n == 96) CHECK((out > .3f) == (style != 1));
            if (n == 480) CHECK((out > .3f) == (style != 0));
            c.push(n == 0 ? 1.f : 0.f);
        }
    }
}
