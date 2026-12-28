// SPDX-License-Identifier: AGPL-3.0-only
#include "Engine.h"
#include <cstdio>

using namespace convect;
using P = Param;
using Block = std::array<float,8192>;

static Block run(Parameters p, Placement placement) {
    Engine engine;
    engine.prepare(48000,placement);
    Block samples{};
    for (size_t i=0;i<4096;++i)
        samples[i] = .8f*std::sin(.037f*i);
    engine.process(samples.data(),nullptr,nullptr,nullptr,int(samples.size()),p);
    return samples;
}

int main() {
    for (int i : {1,3,5}) {
        auto p = preset(i);
        auto noDrive = p;
        noDrive[P::drive] = 0;
        const auto clean = run(noDrive,Placement::Sum);
        const auto sum = run(p,Placement::Sum);
        const auto feedback = run(p,Placement::Return);
        const auto output = run(p,Placement::Output);
        if (sum == feedback || sum == output || output == feedback) return 1;
        auto dry = p;
        dry[P::mix] = 0;
        const auto direct = run(dry,Placement::Sum);
        for (auto route : {Placement::Sum,Placement::Return,Placement::Output}) {
            if (run(noDrive,route)!=clean || run(dry,route)!=direct) return 2;
        }
        noDrive[P::feedback] = p[P::feedback] = 0;
        if (run(noDrive,Placement::Sum)!=run(p,Placement::Return)) return 3;
        if (run(noDrive,Placement::Sum)==run(p,Placement::Sum)) return 4;
    }
    // With no new input, switching Drive off on an output-only route must
    // reveal the original loop state, including after the 20 ms ramp.
    auto p = preset(3);
    auto clean = p;
    clean[P::drive] = 0;
    Block a{}, b{};
    a[0] = b[0] = .5f;
    Engine left, right;
    left.prepare(48000,Placement::Output);
    right.prepare(48000,Placement::Sum);
    left.process(a.data(),nullptr,nullptr,nullptr,4096,p);
    right.process(b.data(),nullptr,nullptr,nullptr,4096,clean);
    if (a == b) return 5;
    left.process(a.data()+4096,nullptr,nullptr,nullptr,4096,clean);
    right.process(b.data()+4096,nullptr,nullptr,nullptr,4096,clean);
    if (!std::equal(a.begin()+4096+960,a.end(),b.begin()+4096+960)) return 6;
}
