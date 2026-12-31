// SPDX-License-Identifier: AGPL-3.0-only
#include "Parameters.h"
#include <cstdlib>
#define CHECK(x) do { if (!(x)) std::abort(); } while (false)
#include <cmath>
#include <type_traits>

int main() {
    using namespace convect;
    static_assert(specs.size() == static_cast<std::size_t>(Param::count));
    Parameters p;
    CHECK(p[Param::rate] == 0.51f);
    CHECK(p[Param::chorus_style] == 2);
    CHECK(std::abs(normalize(Param::rate, 0.51f) - 0.506f) < 0.01f);
    CHECK(std::abs(denormalize(Param::rate, normalize(Param::rate, 0.51f)) - 0.51f) < 1e-5f);
    // auval compares the normalised default exactly after writing it back.
    for (std::size_t i = 0; i < specs.size(); ++i) {
        if (!specs[i].logarithmic) continue;
        const auto id = static_cast<Param>(i);
        const auto n = normalize(id, specs[i].initial);
        CHECK(normalize(id, denormalize(id, n)) == n);
    }
    CHECK(sanitize(Param::depth, -5) == 0);
    CHECK(sanitize(Param::depth, 200) == 100);
    CHECK(sanitize(Param::rate, NAN) == specs[static_cast<std::size_t>(Param::rate)].initial);
    const auto soft = preset(0);
    CHECK(soft[Param::mode] == 0 && soft[Param::chorus_style] == 0);
    CHECK(soft[Param::rate] == 0.32f && soft[Param::chorus_center] == 15);
    const auto jet = preset(3);
    CHECK(jet[Param::mode] == 1 && jet[Param::feedback] == -94);
    const auto glass = preset(5);
    CHECK(glass[Param::mode] == 2 && glass[Param::stages] == 2);
    CHECK(glass[Param::phaser_center] == 1200);
    CHECK(preset(-1)[Param::rate] == p[Param::rate]);
    CHECK(presetNames.size() == 6);
    CHECK(isDiscrete(Param::mode) && isDiscrete(Param::sync));
    CHECK(!isDiscrete(Param::rate));
    CHECK(sanitize(Param::mode, 1.7f) == 2);
    CHECK(sanitize(Param::sync, 0.6f) == 1);
    CHECK(denormalize(Param::phaser_center, 0.0f) == 100);
    CHECK(denormalize(Param::phaser_center, 1.0f) == 3600);
    CHECK(denormalize(Param::mode, 0.8f) == 2);
}
