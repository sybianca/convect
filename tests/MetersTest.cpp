// SPDX-License-Identifier: AGPL-3.0-only
#include "Engine.h"
#include <cstdio>
#include <cstdlib>

using namespace convect;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::abort(); } } while(false)

int main() {
    // Measured with Confine 1b2580a, Ducker at 48 kHz, -18 dB, 150 ms.
    // Amounts ramp from zero to 80/35%, then to 40/100% at sample 2350.
    struct Point { int sample; double wet,dry; };
    constexpr Point reference[]{
        {0,0.9999952316,0.9999979138},
        {119,0.9735265374,0.9883136749},
        {336,0.7398374677,0.8764891624},
        {480,0.6195270419,0.8110091686},
        {720,0.4669614434,0.7166538239},
        {959,0.3528231382,0.6339520216},
        {1320,0.3246082366,0.6112514138},
        {1750,0.1119735390,0.3836967051},
        {2350,0.1096495464,0.3801796138},
        {2670,0.1462757736,0.2380174994},
        {3309,0.3049820662,0.0721229240},
        {3500,0.3292175829,0.0636929646},
        {4031,0.3311311305,0.0630957410},
        {5189,0.3912274539,0.0957354084},
        {9000,0.7022259831,0.4132300913},
        {11999,1.0000000000,1.0000000000},
    };
    Ducker detector;
    detector.prepare(48000);
    Ramp wet, dry;
    wet.setTarget(.8f,960);
    dry.setTarget(.35f,960);
    int index=0;
    for (int i=0;i<12000;++i) {
        if (i==2350) { wet.setTarget(.4f,960); dry.setTarget(1,960); }
        auto g=detector.process(i<1320 ? -.19f : i<3450 ? .8f : 0,-18,150,wet.next(),dry.next());
        if (i==reference[index].sample) {
            CHECK(std::abs(20*std::log10(g.effect/reference[index].wet))<.01);
            CHECK(std::abs(20*std::log10(g.dry/reference[index].dry))<.01);
            ++index;
        }
    }
    CHECK(index==std::size(reference));
    for (int factor : {1,2,4}) {
        Engine engine;
        engine.prepare(48000,Placement::Sum,factor);
        Meters meters;
        MeterFrame frame,read;
        auto p=preset(1);
        p[Param::duck_source]=1;
        p[Param::duck]=80;
        p[Param::duck_dry]=100;
        p[Param::duck_release]=10;
        std::array<float,2048> main{},silent{},key{};
        auto block=[&](const float* a,const float* b) {
            main.fill(.5f);
            engine.process(main.data(),nullptr,a,b,2048,p,120,4,4,&frame);
            meters.publish(frame);
        };
        block(nullptr,nullptr);
        CHECK(frame.reduction==0 && frame.phase1>0 && frame.input==.5f);
        block(silent.data(),nullptr);
        CHECK(frame.reduction==0 && frame.sampleRate==48000*factor);
        key.fill(-1);
        block(silent.data(),key.data());
        CHECK(frame.reduction>23.99f);
        block(nullptr,nullptr);
        block(nullptr,nullptr);
        CHECK(frame.reduction==0);
        meters.read(read);
        CHECK(read.valid && read.reduction>23.99f && read.output>0);
        meters.read(read);
        CHECK(read.reduction==0 && read.input==0 && read.output==0);
        p[Param::hold]=1;
        p[Param::bypass]=1;
        block(key.data(),nullptr);
        const auto held=frame.phase1;
        block(key.data(),nullptr);
        CHECK(frame.phase1==held && frame.reduction==0 && frame.output==.5f);
    }
}
