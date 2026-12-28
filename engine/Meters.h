// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "Parameters.h"
#include <atomic>
#include <cstdint>

namespace convect {
struct MeterFrame {
    Parameters controls;
    double phase1{}, phase2{};
    float sampleRate{}, input{}, output{}, reduction{};
    bool valid{};
};

// Single producer. Readers skip an overlapping write, never stall the DSP.
class Meters {
    static_assert(std::atomic<float>::is_always_lock_free && std::atomic<double>::is_always_lock_free);
    std::atomic<unsigned> sequence{};
    std::atomic<float> input{}, output{}, reduction{}, rate{};
    std::atomic<double> first{}, second{};
    std::array<std::atomic<float>,specs.size()> values{};
    static void peak(std::atomic<float>& meter,float value) noexcept {
        // Only the consumer can clear a published maximum.
        if (value > meter.load(std::memory_order_relaxed)) meter.store(value,std::memory_order_relaxed);
    }
public:
    unsigned serial() const noexcept { return sequence.load(); }
    void publish(const MeterFrame& f) noexcept {
        sequence.fetch_add(1);
        for (size_t i=0;i<values.size();++i) values[i].store(f.controls.values[i],std::memory_order_relaxed);
        first.store(f.phase1,std::memory_order_relaxed);
        second.store(f.phase2,std::memory_order_relaxed);
        rate.store(f.sampleRate,std::memory_order_relaxed);
        sequence.fetch_add(1);
        peak(input,f.input);
        peak(output,f.output);
        peak(reduction,f.reduction);
    }
    void read(MeterFrame& frame,bool consume=true) noexcept {
        const auto start = sequence.load();
        if (!(start & 1)) {
            MeterFrame next;
            for (size_t i=0;i<values.size();++i) next.controls.values[i]=values[i].load(std::memory_order_relaxed);
            next.phase1=first.load(std::memory_order_relaxed);
            next.phase2=second.load(std::memory_order_relaxed);
            next.sampleRate=rate.load(std::memory_order_relaxed);
            next.valid=next.sampleRate>0;
            std::atomic_thread_fence(std::memory_order_acquire);
            if (sequence.load()==start) frame=next;
        }
        if (consume) {
            frame.input=input.exchange(0);
            frame.output=output.exchange(0);
            frame.reduction=reduction.exchange(0);
        }
    }
};
}
