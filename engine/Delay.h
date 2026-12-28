// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace convect {

class Delay {
public:
    void prepare(double sampleRate) {
        sampleRate_ = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 0.0;
        const auto capacity = sampleRate_ > 0.0
            ? static_cast<std::size_t>(std::ceil(sampleRate_ * 0.040))
            : std::size_t{1};
        samples_.assign(capacity > 0 ? capacity : 1, 0.0f);
        generations_.assign(samples_.size(), 0);
        writeIndex_ = 0;
        generation_ = 1;
    }

    void reset() {
        writeIndex_ = 0;
        if (++generation_ == 0) {
            // Practically unreachable; preserve correct invalidation after counter wrap.
            std::fill(generations_.begin(), generations_.end(), 0);
            generation_ = 1;
        }
    }

    void push(float value) {
        if (samples_.empty())
            return;
        samples_[writeIndex_] = value;
        generations_[writeIndex_] = generation_;
        writeIndex_ = (writeIndex_ + 1) % samples_.size();
    }

    [[nodiscard]] float read(float delaySamples) const {
        if (samples_.empty())
            return 0.0f;
        double delay = std::isfinite(delaySamples) ? static_cast<double>(delaySamples) : 1.0;
        if (delay < 1.0)
            delay = 1.0;
        const double maxDelay = static_cast<double>(samples_.size());
        if (delay > maxDelay)
            delay = maxDelay;

        const double position = static_cast<double>(writeIndex_) - delay;
        const auto lowerUnwrapped = static_cast<std::int64_t>(std::floor(position));
        const double fraction = position - static_cast<double>(lowerUnwrapped);
        const auto lower = wrap(lowerUnwrapped);
        const auto upper = (lower + 1) % samples_.size();
        const float a = valid(lower) ? samples_[lower] : 0.0f;
        const float b = valid(upper) ? samples_[upper] : 0.0f;
        return static_cast<float>(static_cast<double>(a) * (1.0 - fraction) +
                                  static_cast<double>(b) * fraction);
    }

private:
    [[nodiscard]] std::size_t wrap(std::int64_t index) const {
        const auto size = static_cast<std::int64_t>(samples_.size());
        index %= size;
        if (index < 0)
            index += size;
        return static_cast<std::size_t>(index);
    }

    [[nodiscard]] bool valid(std::size_t index) const {
        return generations_[index] == generation_;
    }

    double sampleRate_ = 0.0;
    std::vector<float> samples_;
    std::vector<std::uint32_t> generations_;
    std::size_t writeIndex_ = 0;
    std::uint32_t generation_ = 1;
};

} // namespace convect
