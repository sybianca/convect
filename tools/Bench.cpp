// SPDX-License-Identifier: AGPL-3.0-only
#include "Engine.h"
#include <chrono>
#include <cstdio>
int main() {
    using Clock = std::chrono::steady_clock;
    for (int i=0;i<6;++i) {
        convect::Engine engine;
        engine.prepare(48000);
        auto p = convect::preset(i);
        std::array<float,128> l{},r{},input{};
        for (int j=0;j<128;++j) input[j] = .2f*std::sin(.1f*j);
        double energy = 0;
        const auto start = Clock::now();
        for (int block=0;block<3750;++block) {
            l = r = input;
            engine.process(l.data(),r.data(),nullptr,nullptr,128,p);
            for (int j=0;j<128;++j) energy += l[j]*l[j]+r[j]*r[j];
        }
        double elapsed = std::chrono::duration<double>(Clock::now()-start).count();
        std::printf("%s: %.2f%% real time, RMS %.6f\n",convect::presetNames[i],elapsed*10,std::sqrt(energy/960000));
        if (!(energy > 0 && std::isfinite(energy))) return 1;
    }
}
