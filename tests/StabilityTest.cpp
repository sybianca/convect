// SPDX-License-Identifier: AGPL-3.0-only
#include "Engine.h"
#include <cstdio>

int main() {
    using namespace convect;
    struct Setting { Placement route; float drive; };
    for (const auto& setting : {Setting{Placement::Sum,0}, Setting{Placement::Sum,20},
                                Setting{Placement::Return,20}, Setting{Placement::Output,20}})
    for (int mode=0; mode<3; ++mode) {
        for (auto sign : {-100.f,100.f}) {
            Engine engine;
            engine.prepare(48000,setting.route);
            auto p = preset(mode*2+1);
            p[Param::feedback] = sign;
            p[Param::mix] = 100;
            p[Param::drive] = setting.drive;
            p[Param::tone] = 16000;
            std::array<float,480> l{},r{};
            float maximum = 0;
            for (int block=0; block<3100; ++block) {
                l.fill(0);
                r.fill(0);
                if (!block) l[0] = r[0] = .5f;
                if (block==3000) p[Param::feedback] = 0;
                engine.process(l.data(),r.data(),nullptr,nullptr,480,p);
                for (int j=0;j<480;++j) {
                    if (!std::isfinite(l[j]) || !std::isfinite(r[j])) return 1;
                    float peak = std::max(std::abs(l[j]),std::abs(r[j]));
                    maximum = std::max(maximum,peak);
                    if (peak > 2.5f || (block==3099 && peak > 3.16228e-5f)) return 1;
                }
            }
            std::printf("route %d drive %.0f mode %d feedback %.0f peak %.4f\n",
                        int(setting.route),setting.drive,mode,sign,maximum);
            if (maximum < .01f) return 1;
        }
    }
}
