// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace convect {

enum class Param : std::size_t {
    mode, chorus_style, stages, rate, sync, division, hold, depth,
    chorus_center, flanger_center, phaser_center, feedback, drive, tone,
    offset, width, input, output, mix, duck, duck_dry, duck_source,
    duck_threshold, duck_release, bypass, count
};

struct ParamSpec {
    const char* id;
    const char* name;
    const char* unit;
    float min;
    float max;
    float initial;
    bool logarithmic;
};

inline constexpr std::array<ParamSpec, static_cast<std::size_t>(Param::count)> specs{{
    {"mode", "Mode", "", 0, 2, 0, false},
    {"chorus_style", "Chorus Style", "", 0, 2, 2, false},
    {"stages", "Stages", "", 0, 2, 0, false},
    {"rate", "Rate", "Hz", 0.02f, 12, 0.51f, true},
    {"sync", "Sync", "", 0, 1, 0, false},
    {"division", "Division", "", 0, 6, 2, false},
    {"hold", "Hold", "", 0, 1, 0, false},
    {"depth", "Depth", "%", 0, 100, 54, false},
    {"chorus_center", "Chorus Center", "ms", 6, 28, 17, false},
    {"flanger_center", "Flanger Center", "ms", 0.25f, 8, 3, true},
    {"phaser_center", "Phaser Center", "Hz", 100, 3600, 740, true},
    {"feedback", "Feedback", "%", -100, 100, 68, false},
    {"drive", "Drive", "dB", 0, 30, 14, false},
    {"tone", "Tone", "Hz", 300, 16000, 3800, true},
    {"offset", "Offset", "°", 0, 180, 112, false},
    {"width", "Width", "%", 0, 160, 126, false},
    {"input", "Input", "dB", -18, 18, 0, false},
    {"output", "Output", "dB", -18, 18, 0, false},
    {"mix", "Mix", "%", 0, 100, 48, false},
    {"duck", "Duck Effect", "%", 0, 100, 0, false},
    {"duck_dry", "Duck Dry", "%", 0, 100, 0, false},
    {"duck_source", "Duck Source", "", 0, 1, 0, false},
    {"duck_threshold", "Duck Threshold", "dBFS", -60, 0, -18, false},
    {"duck_release", "Duck Release", "ms", 10, 1000, 150, true},
    {"bypass", "Bypass", "", 0, 1, 0, false}
}};

constexpr std::size_t paramIndex(Param p) noexcept { return static_cast<std::size_t>(p); }

constexpr bool isDiscrete(Param p) noexcept {
    switch (p) {
        case Param::mode: case Param::chorus_style: case Param::stages:
        case Param::sync: case Param::division: case Param::hold:
        case Param::duck_source: case Param::bypass:
            return true;
        default:
            return false;
    }
}

struct Parameters {
    std::array<float, static_cast<std::size_t>(Param::count)> values{};

    constexpr Parameters() noexcept {
        for (std::size_t i = 0; i < values.size(); ++i) values[i] = specs[i].initial;
    }
    constexpr float& operator[](Param p) noexcept { return values[paramIndex(p)]; }
    constexpr const float& operator[](Param p) const noexcept { return values[paramIndex(p)]; }
};

inline float sanitize(Param p, float value) noexcept {
    const auto& s = specs[paramIndex(p)];
    if (!std::isfinite(value)) value = s.initial;
    value = std::clamp(value, s.min, s.max);
    return isDiscrete(p) ? std::round(value) : value;
}

inline float normalize(Param p, float value) noexcept {
    const auto& s = specs[paramIndex(p)];
    value = sanitize(p, value);
    if (s.logarithmic)
        // Round only the final ratio so the Rate default survives host readback.
        return static_cast<float>(std::log(double(value) / s.min) / std::log(double(s.max) / s.min));
    return (value - s.min) / (s.max - s.min);
}

inline float denormalize(Param p, float normalized) noexcept {
    const auto& s = specs[paramIndex(p)];
    normalized = std::clamp(std::isfinite(normalized) ? normalized : 0.0f, 0.0f, 1.0f);
    if (normalized <= 0.0f) return s.min;
    if (normalized >= 1.0f) return s.max;
    if (s.logarithmic) return sanitize(p, s.min * std::pow(s.max / s.min, normalized));
    return sanitize(p, s.min + normalized * (s.max - s.min));
}

inline constexpr std::array<const char*, 6> presetNames{{
    "Soft Current", "Thermal Bloom", "Tape Tide", "Jet Furnace", "Amber Sweep", "Molten Glass"
}};

inline Parameters preset(int index) noexcept {
    Parameters p;
    if (index < 0 || index >= static_cast<int>(presetNames.size())) return p;
    struct Values { float rate, depth, center, feedback, drive, tone, offset, width, mix; int mode, style, stages; };
    constexpr Values v[] = {
        {0.32f,24,15,8,2,5200,145,100,42,0,0,0},
        {0.51f,54,17,68,14,3800,112,126,48,0,2,0},
        {0.09f,84,3,52,3,6800,12,100,50,1,0,0},
        {0.18f,71,1.4f,-94,20,9400,65,112,50,1,0,0},
        {0.45f,72,740,12,1,6400,0,100,50,2,0,0},
        {0.23f,87,1200,91,18,4300,92,118,46,2,0,2}
    };
    const auto& x = v[index];
    p[Param::mode] = static_cast<float>(x.mode);
    p[Param::chorus_style] = static_cast<float>(x.style);
    p[Param::stages] = static_cast<float>(x.stages);
    p[Param::rate] = x.rate; p[Param::depth] = x.depth;
    p[Param::feedback] = x.feedback; p[Param::drive] = x.drive;
    p[Param::tone] = x.tone; p[Param::offset] = x.offset;
    p[Param::width] = x.width; p[Param::mix] = x.mix;
    if (x.mode == 0) p[Param::chorus_center] = x.center;
    else if (x.mode == 1) p[Param::flanger_center] = x.center;
    else p[Param::phaser_center] = x.center;
    return p;
}

} // namespace convect
