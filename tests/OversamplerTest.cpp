// SPDX-License-Identifier: AGPL-3.0-only
#include "Oversampler.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <iostream>
#include <numbers>

static void check(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}

template <std::size_t N>
static std::complex<double> response(const std::array<double, N>& impulse, double f) {
    std::complex<double> sum{};
    for (std::size_t i = 0; i < N; ++i)
        sum += impulse[i] * std::polar(1.0, -2 * std::numbers::pi * f * i);
    return sum;
}

int main() {
    for (int factor : {1, 2, 4}) {
        convect::Oversampler os;
        os.prepare(factor);
        const int latency = factor == 1 ? 0 : factor == 2 ? 48 : 72;
        check(os.latencySamples() == latency, "reported latency");
        std::array<double, 193> impulse{};
        int calls = 0;
        for (std::size_t n = 0; n < impulse.size(); ++n)
            impulse[n] = os.process(n == 0 ? 1.f : 0.f, [&](float x) { ++calls; return x; });
        check(calls == factor * int(impulse.size()), "callback count");
        check(std::max_element(impulse.begin(), impulse.end()) == impulse.begin() + latency,
              "impulse peak matches latency");
        for (int n = 0; n < latency; ++n)
            check(std::abs(impulse[n] - impulse[2 * latency - n]) < 1e-7, "linear phase symmetry");
        for (int bin = 0; bin <= 180; ++bin) {
            double f = bin * 100.0 / 48000;
            auto centered = response(impulse, f) * std::polar(1.0, 2 * std::numbers::pi * f * latency);
            check(centered.real() > 0 && std::abs(centered.imag()) < 2e-6, "passband phase");
            check(std::abs(20 * std::log10(std::abs(centered))) < .1, "passband gain");
        }
        os.reset();
        for (std::size_t n = 0; n < impulse.size(); ++n)
            check(os.process(n == 0 ? 1.f : 0.f, [](float x) { return x; }) == impulse[n], "reset");
    }
    // Compare each callback to explicitly nested interpolation phases.
    for (int factor : {2, 4}) {
        convect::Oversampler os;
        os.prepare(factor);
        convect::detail::HalfBandStage outer, inner;
        for (int n = 0; n < 128; ++n) {
            float input = n == 0 ? 1.f : 0.f;
            auto first = outer.interpolate(input);
            std::array<float, 4> expected{};
            if (factor == 2) {
                expected[0] = float(first[0]); expected[1] = float(first[1]);
            } else {
                auto a = inner.interpolate(first[0]);
                auto b = inner.interpolate(first[1]);
                expected = {float(a[0]), float(a[1]), float(b[0]), float(b[1])};
            }
            int phase = 0;
            os.process(input, [&](float x) {
                check(x == expected[phase++], "callback chronological phase order");
                return x;
            });
        }
    }
    convect::detail::HalfBandStage stage;
    std::array<double, 98> filter{};
    for (std::size_t n = 0; n < filter.size() / 2; ++n) {
        auto phases = stage.interpolate(n == 0 ? 1.0 : 0.0);
        filter[2*n] = .5 * phases[0]; filter[2*n+1] = .5 * phases[1];
    }
    for (int bin = 0; bin <= 4096; ++bin)
        check(std::abs(response(filter, .275 + .225 * bin / 4096)) <= 1e-4, "half-band stopband");

    // Cubic of a coherent tone at 0.19 fs aliases its third harmonic to 0.43 fs.
    std::array<double, 3> alias{};
    int index = 0;
    for (int factor : {1, 2, 4}) {
        convect::Oversampler os;
        os.prepare(factor);
        constexpr int length = 10000, warmup = 512;
        std::complex<double> projection{};
        for (int n = 0; n < length + warmup; ++n) {
            const float x = float(std::sin(2 * std::numbers::pi * .19 * n));
            const float y = os.process(x, [](float v) { return v * v * v; });
            if (n >= warmup) projection += double(y) * std::polar(1.0, -2 * std::numbers::pi * .43 * n);
        }
        alias[index++] = 2 * std::abs(projection) / length;
    }
    check(alias[0] > .24, "baseline third harmonic aliases");
    check(alias[1] < alias[0] * .01 && alias[2] < alias[0] * .01, "oversampling rejects nonlinear alias");
}
