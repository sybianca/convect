// SPDX-License-Identifier: AGPL-3.0-only
#include "Engine.h"

#include <array>
#include <cstdio>
#include <cstdlib>

using namespace convect;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::abort(); } } while(false)

using Block = std::array<float,4096>;

static void impulse(Engine& engine, int rate, int factor, bool stereo, bool bypass, bool wet) {
    engine.prepare(rate, Placement::Sum, factor);
    const int latency = factor == 1 ? 0 : factor == 2 ? 48 : 72;
    CHECK(engine.latencySamples() == latency);
    auto p = preset(3);
    p[Param::flanger_center] = 5;
    p[Param::feedback] = p[Param::drive] = p[Param::depth] = 0;
    p[Param::width] = 100;
    p[Param::mix] = wet ? 100 : 0;
    p[Param::bypass] = bypass;
    Block l{}, r{};
    l[64] = .5f;
    r[64] = .25f;
    constexpr std::array sizes{1,17,63,128,7,512};
    for (size_t pos=0, step=0; pos<l.size(); ++step) {
        const auto n = std::min(int(l.size()-pos), sizes[step%sizes.size()]);
        engine.process(l.data()+pos,stereo ? r.data()+pos : nullptr,nullptr,nullptr,n,p);
        pos += n;
    }
    const auto verify = [&](const Block& channel,float amplitude) {
        const int expected = 64 + latency;
        if (bypass || !wet) {
            for (int i=0;i<int(channel.size());++i)
                CHECK(channel[i]==(i==expected ? amplitude : 0.f));
        } else {
            // The converter's linear-phase impulse has pre-ringing. Locate
            // the peak, allowing half-sample ties at 44.1 kHz.
            const auto peak = std::max_element(channel.begin(),channel.end());
            CHECK(*peak > .4f*amplitude);
            CHECK(std::abs((peak-channel.begin()) - expected - .005*rate) <= .51);
        }
    };
    verify(l,.5f);
    if (stereo) verify(r,.25f);
}

static Block ducked(int factor) {
    Engine engine;
    engine.prepare(48000,Placement::Sum,factor);
    Block audio{}, key{};
    audio.fill(.25f);
    key[120] = 1;
    Parameters p;
    p[Param::mix] = 0;
    p[Param::duck_source] = 1;
    p[Param::duck_dry] = 100;
    engine.process(audio.data(),nullptr,key.data(),nullptr,1024,p);
    p[Param::bypass] = 1;
    p[Param::input] = -12;
    engine.process(audio.data()+1024,nullptr,key.data()+1024,nullptr,3072,p);
    return audio;
}

int main() {
    Engine engine;
    const auto reference = ducked(1);
    CHECK(reference[800] < .05f && reference.back()==.25f);
    for (int factor : {1,2,4}) {
        for (int rate : {44100,48000,88200,96000,192000})
            for (bool stereo : {false,true}) {
                impulse(engine,rate,factor,stereo,true,true);
                impulse(engine,rate,factor,stereo,false,false);
                impulse(engine,rate,factor,stereo,false,true);
            }
        const auto actual = ducked(factor);
        const auto delay = engine.latencySamples();
        CHECK(std::equal(actual.begin()+delay,actual.end(),reference.begin()));
    }
}
