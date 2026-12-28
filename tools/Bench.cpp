// SPDX-License-Identifier: AGPL-3.0-only
#include "Engine.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <numeric>
#include <cstdlib>
#include <ctime>
#include <string_view>
#include <vector>

#if defined(CLOCK_THREAD_CPUTIME_ID)
#include <time.h>
#endif

namespace {
using Clock = std::chrono::steady_clock;

// CLOCK_THREAD_CPUTIME_ID is available on macOS and measures this benchmark thread.
double threadSeconds() noexcept {
#if defined(CLOCK_THREAD_CPUTIME_ID)
    timespec ts{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) == 0)
        return static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) * 1.0e-9;
#endif
    return static_cast<double>(std::clock()) / static_cast<double>(CLOCKS_PER_SEC);
}

struct Result {
    int rate{}, block{}, factor{}, preset{};
    const char* scenario{};
    int latency{}, blocks{}, misses{};
    double meanWall{}, p99Wall{}, maxWall{}, meanCpu{};
    double deadlinePercent{}, maxDeadlinePercent{}, inputRms{}, outputRms{};
};

Result runCase(int rate, int blockSize, int factor, int presetIndex, bool transitions) {
    using namespace convect;
    Engine engine;
    engine.prepare(static_cast<double>(rate), Placement::Sum, factor);
    const int warmupBlocks = std::max(10, (rate / 10 + blockSize - 1) / blockSize);
    const int measuredBlocks = std::max(100, (rate * 3 / 10 + blockSize - 1) / blockSize);
    std::vector<float> left(static_cast<std::size_t>(blockSize));
    std::vector<float> right(static_cast<std::size_t>(blockSize));
    std::vector<double> wallTimes;
    wallTimes.reserve(static_cast<std::size_t>(measuredBlocks));
    double cpuTotal = 0.0, inputEnergy = 0.0, outputEnergy = 0.0;
    std::uint64_t samplePosition = 0;
    const std::array<int, 3> presetSequence{1, 3, 5};
    const auto transitionSamples = static_cast<std::uint64_t>(std::max(1, rate / 50));
    const double deadlineSeconds = static_cast<double>(blockSize) / static_cast<double>(rate);

    auto processBlock = [&](bool measure) {
        const int chosen = transitions
            ? presetSequence[(samplePosition / transitionSamples) % presetSequence.size()]
            : presetIndex;
        auto parameters = preset(chosen);
        for (int i = 0; i < blockSize; ++i) {
            const double t = static_cast<double>(samplePosition + static_cast<std::uint64_t>(i)) /
                             static_cast<double>(rate);
            const float mono = 0.2f * static_cast<float>(std::sin(2.0 * 3.14159265358979323846 * 220.0 * t) +
                                                         0.25 * std::sin(2.0 * 3.14159265358979323846 * 331.0 * t));
            left[static_cast<std::size_t>(i)] = mono;
            right[static_cast<std::size_t>(i)] = mono;
        }
        double wall = 0.0, cpu = 0.0;
        if (measure) {
            const auto wallStart = Clock::now();
            const double cpuStart = threadSeconds();
            engine.process(left.data(), right.data(), nullptr, nullptr, blockSize, parameters);
            cpu = threadSeconds() - cpuStart;
            wall = std::chrono::duration<double>(Clock::now() - wallStart).count();
            wallTimes.push_back(wall);
            cpuTotal += cpu;
            for (int i = 0; i < blockSize; ++i) {
                const double in = 0.2 * (std::sin(2.0 * 3.14159265358979323846 * 220.0 *
                                                  static_cast<double>(samplePosition + i) / rate) +
                                         0.25 * std::sin(2.0 * 3.14159265358979323846 * 331.0 *
                                                  static_cast<double>(samplePosition + i) / rate));
                inputEnergy += 2.0 * in * in;
                const double l = left[static_cast<std::size_t>(i)];
                const double r = right[static_cast<std::size_t>(i)];
                outputEnergy += l * l + r * r;
            }
        } else {
            engine.process(left.data(), right.data(), nullptr, nullptr, blockSize, parameters);
        }
        samplePosition += static_cast<std::uint64_t>(blockSize);
    };

    for (int i = 0; i < warmupBlocks; ++i)
        processBlock(false);
    for (int i = 0; i < measuredBlocks; ++i)
        processBlock(true);

    std::sort(wallTimes.begin(), wallTimes.end());
    const double wallSum = std::accumulate(wallTimes.begin(), wallTimes.end(), 0.0);
    const double meanWall = wallSum / static_cast<double>(wallTimes.size());
    const std::size_t p99Index = std::min(wallTimes.size() - 1,
        static_cast<std::size_t>(std::ceil(0.99 * static_cast<double>(wallTimes.size()))) - 1);
    if (!std::isfinite(outputEnergy) || outputEnergy <= 0) std::abort();
    const auto misses = wallTimes.end()-std::upper_bound(wallTimes.begin(),wallTimes.end(),deadlineSeconds);
    return {rate, blockSize, factor, presetIndex,
            transitions ? "transition_1_3_5_20ms" : "preset",
            engine.latencySamples(), measuredBlocks, int(misses), meanWall * 1e6, wallTimes[p99Index] * 1e6,
            wallTimes.back() * 1e6, cpuTotal / static_cast<double>(measuredBlocks) * 1e6,
            meanWall / deadlineSeconds * 100.0, wallTimes.back() / deadlineSeconds * 100.0,
            std::sqrt(inputEnergy / (2.0 * blockSize * measuredBlocks)),
            std::sqrt(outputEnergy / (2.0 * blockSize * measuredBlocks))};
}

void print(const Result& r) {
    std::printf("%d,%d,%d,%s,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%.6f,%.6f,%.3f,%d\n",
                r.rate, r.block, r.factor, r.scenario, r.preset, r.latency, r.blocks,
                r.meanWall, r.p99Wall, r.maxWall, r.meanCpu,
                r.deadlinePercent, r.maxDeadlinePercent, r.inputRms, r.outputRms, r.meanCpu*r.rate/(10000.*r.block), r.misses);
}
} // namespace

int main(int argc, char** argv) {
    const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke";
    if (argc > 1 && !smoke) {
        std::fprintf(stderr, "usage: Bench [--smoke]\n");
        return 2;
    }
    constexpr std::array<int, 5> rates{44100, 48000, 88200, 96000, 192000};
    constexpr std::array<int, 3> blocks{32, 128, 512};
    constexpr std::array<int, 3> factors{1, 2, 4};
    std::puts("sample_rate,block_size,factor,scenario,preset_index,latency_samples,blocks,mean_wall_us,p99_wall_us,max_wall_us,mean_thread_cpu_us,mean_deadline_pct,max_deadline_pct,input_rms,output_rms,mean_cpu_pct,deadline_misses");

    const int rateCount = smoke ? 1 : static_cast<int>(rates.size());
    const int blockCount = smoke ? 1 : static_cast<int>(blocks.size());
    const int factorCount = smoke ? 1 : static_cast<int>(factors.size());
    for (int ri = 0; ri < rateCount; ++ri) {
        for (int bi = 0; bi < blockCount; ++bi) {
            for (int fi = 0; fi < factorCount; ++fi) {
                for (int presetIndex : {1, 3, 5}) {
                    print(runCase(rates[ri], blocks[bi], factors[fi], presetIndex, false));
                    if (smoke) return 0;
                }
                print(runCase(rates[ri], blocks[bi], factors[fi], 1, true));
            }
        }
    }
    return 0;
}
