// SPDX-License-Identifier: AGPL-3.0-only
#include "Engine.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace convect;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::abort(); } } while(false)

int main() {
    using P = Param;
    Engine engine;
    std::array<float,2048> l{}, r{}, key{};
    for (int fs : {44100,48000,88200,96000,192000}) {
        engine.prepare(fs);
        Parameters p;
        p[P::mix] = 0;
        l.fill(.125f);
        engine.process(l.data(),nullptr,nullptr,nullptr,2048,p);
        for (auto v:l) CHECK(v == .125f);
        for (int k=0;k<70;++k) {
            const int n = std::array{1,32,64,128,512,2048,373}[k%7];
            p = preset(k%6);
            p[P::feedback] = k%2 ? -100 : 100;
            p[P::hold] = k%2;
            p[P::sync] = k%3 == 0;
            p[P::bypass] = k%5 == 0;
            p[P::duck] = 100;
            p[P::duck_source] = 1;
            for (int j=0;j<n;++j) {
                l[j] = .4f*std::sin(.03f*j);
                r[j] = .2f*std::cos(.1f*j);
            }
            l[0] = std::numeric_limits<float>::quiet_NaN();
            r[0] = std::numeric_limits<float>::infinity();
            key[0] = 1;
            engine.process(l.data(),r.data(),k%2 ? key.data() : nullptr,nullptr,n,p);
            for (int j=0;j<n;++j) CHECK(std::abs(l[j]) < 4 && std::abs(r[j]) < 4);
        }
        p[P::bypass] = 1;
        l.fill(.25f);
        engine.process(l.data(),nullptr,nullptr,nullptr,2048,p);
        CHECK(l.back()==.25f);
    }

    // External ducking must leave the feedback history identical.
    for (int mode=0;mode<3;++mode) {
        Engine reference;
        reference.prepare(48000);
        engine.prepare(48000);
        auto p = preset(2*mode+1);
        p[P::duck_source] = 1;
        p[P::duck] = p[P::duck_dry] = 100;
        p[P::duck_release] = 10;
        key.fill(1);
        bool reduced = false;
        for (int block=0;block<5;++block) {
            for (int i=0;i<2048;++i) l[i] = r[i] = .2f*std::sin(.07f*i);
            engine.process(l.data(),nullptr,block==0 ? key.data() : nullptr,nullptr,2048,p);
            reference.process(r.data(),nullptr,nullptr,nullptr,2048,p);
            if (!block) reduced = l != r;
        }
        CHECK(reduced && l == r);
    }
}
