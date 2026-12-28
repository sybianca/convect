// SPDX-License-Identifier: AGPL-3.0-only
#include "Saturation.h"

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
    using convect::Placement;
    using convect::Saturation;
    for (float x : {-2.f, -.5f, 0.f, .5f, 2.f}) {
        for (float feedback : {-1.f, 0.f, 1.f}) {
            for (auto p : {Placement::Sum, Placement::Return, Placement::Output}) {
                check(Saturation::input(p, x, feedback, 0) == Saturation::limit(x + feedback),
                      "zero drive applies precisely one limiter to the sum");
                check(Saturation::output(p, x, 0) == x, "zero drive leaves wet untouched");
            }
        }
    }
    check(Saturation::input(Placement::Sum, .3f, .4f, 12) == Saturation::saturate(.7f, 12),
          "sum placement saturates the sum");
    check(std::abs(Saturation::input(Placement::Return, .3f, .4f, 12)
                   - Saturation::limit(.3f + Saturation::saturate(.4f, 12))) < 1e-7f,
          "return placement saturates feedback then protects the sum");
    check(Saturation::input(Placement::Output, .3f, .4f, 12) == Saturation::limit(.3f + .4f),
          "output placement leaves loop drive-independent");
    check(Saturation::output(Placement::Output, .4f, 12) == Saturation::saturate(.4f, 12),
          "output placement saturates wet");
    for (float x : {-2.f, -.707f, -.3f, .3f, .707f, 2.f}) {
        check(std::abs(Saturation::isolated(x, 1e-5f)-x)<1e-5f, "isolated drive continuity");
        check(std::abs(Saturation::saturate(x, 1e-5f) - Saturation::limit(x)) < 1e-5f,
              "drive is continuous at zero");
        check(std::abs(Saturation::saturate(x, 3.00001f) - Saturation::saturate(x, 2.99999f)) < 1e-5f,
              "drive is continuous at blend boundary");
        check(std::abs(Saturation::limit(x + 1e-5f) - Saturation::limit(x - 1e-5f)) < 3e-5f,
              "limiter is continuous");
    }
    // Coherent sine: measure fundamental and third harmonic by orthogonal projection.
    constexpr int nSamples = 4096;
    double fundamental = 0, third = 0;
    for (int n = 0; n < nSamples; ++n) {
        const double phase = 2 * std::numbers::pi * 23 * n / nSamples;
        const float y = Saturation::saturate(float(.5 * std::sin(phase)), 12);
        fundamental += y * std::sin(phase);
        third += y * std::sin(3 * phase);
    }
    fundamental *= 2.0 / nSamples;
    third *= 2.0 / nSamples;
    check(fundamental > .25 && fundamental < .5, "driven fundamental has bounded gain");
    check(std::abs(third) > .01, "drive produces measurable third harmonic");
    constexpr float epsilon = 1e-4f;
    check(std::abs(Saturation::saturate(epsilon, 12) / epsilon - 1.f) < 1e-5f,
          "small signal gain is unity after drive compensation");
}
