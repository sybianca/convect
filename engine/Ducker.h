// SPDX-License-Identifier: AGPL-3.0-only
// Peak driven effect and dry ducking, adapted from Confine's Ducker (ADR 0019).
#pragma once

#include <algorithm>
#include <cmath>

namespace convect
{

class Ducker
{
public:
    static constexpr double kRangeDb = 24.0;
    static constexpr double kAttackMs = 10.0;
    static constexpr double kDetectorWindowMs = 7.0;
    static constexpr double kSmoothingMs = 1.5;

    struct Gains
    {
        float effect = 1.0f;
        float dry = 1.0f;
        float reductionDb = 0.0f;
    };

    void prepare(double sampleRate) noexcept
    {
        sampleRate_ = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 48000.0;
        window_ = std::max(1, samples(kDetectorWindowMs));
        attackStep_ = 1.0f / static_cast<float>(std::max(1, samples(kAttackMs)));
        smoothing_ = static_cast<float>(1.0 - std::exp(-1000.0 / (kSmoothingMs * sampleRate_)));
        reset();
    }

    void reset() noexcept
    {
        current_ = previous_ = reduction_ = effectDepth_ = dryDepth_ = 0.0f;
        position_ = 0;
        threshold_ = 1.0f;
        releaseStep_ = 1.0f;
        thresholdDb_ = 0.0f;
        releaseMs_ = 0.0f;
    }

    Gains process(float peak, float thresholdDb, float releaseMs, float effect01, float dry01) noexcept
    {
        if (std::isfinite(peak)) current_ = std::max(current_, std::abs(peak));
        const float level = std::max(current_, previous_);
        if (++position_ >= window_)
        {
            position_ = 0;
            previous_ = current_;
            current_ = 0.0f;
        }

        if (!std::isfinite(thresholdDb)) thresholdDb = 0.0f;
        if (thresholdDb != thresholdDb_)
        {
            thresholdDb_ = thresholdDb;
            threshold_ = static_cast<float>(std::pow(10.0, static_cast<double>(thresholdDb) / 20.0));
            threshold_ = std::max(threshold_, 1.0e-20f);
        }
        if (!std::isfinite(releaseMs)) releaseMs = 0.0f;
        releaseMs = std::max(0.0f, releaseMs);
        if (releaseMs != releaseMs_)
        {
            releaseMs_ = releaseMs;
            releaseStep_ = 1.0f / static_cast<float>(std::max(1, samples(releaseMs)));
        }

        const float target = std::clamp((level / threshold_) - 1.0f, 0.0f, 1.0f);
        reduction_ = target > reduction_ ? std::min(target, reduction_ + attackStep_)
                                         : std::max(target, reduction_ - releaseStep_);
        const float effectAmount = std::clamp(std::isfinite(effect01) ? effect01 : 0.0f, 0.0f, 1.0f);
        const float dryAmount = std::clamp(std::isfinite(dry01) ? dry01 : 0.0f, 0.0f, 1.0f);
        const float effectWanted = effectAmount * reduction_;
        const float dryWanted = dryAmount * reduction_;
        effectDepth_ = follow(effectDepth_, effectWanted);
        dryDepth_ = follow(dryDepth_, dryWanted);
        constexpr float logGainAtFull = static_cast<float>(-kRangeDb * 0.11512925464970228);
        return {effectDepth_ > 0.0f ? std::exp(logGainAtFull * effectDepth_) : 1.0f,
                dryDepth_ > 0.0f ? std::exp(logGainAtFull * dryDepth_) : 1.0f,
                std::max(effectDepth_, dryDepth_) * static_cast<float>(kRangeDb)};
    }

private:
    float follow(float depth, float wanted) const noexcept
    {
        return std::abs(wanted - depth) < 1.0e-5f ? wanted : depth + smoothing_ * (wanted - depth);
    }

    int samples(double ms) const noexcept
    {
        return static_cast<int>(std::lround(ms * sampleRate_ / 1000.0));
    }

    double sampleRate_ = 48000.0;
    double thresholdDb_ = 0.0;
    double releaseMs_ = 0.0;
    int window_ = 336;
    int position_ = 0;
    float current_ = 0.0f;
    float previous_ = 0.0f;
    float threshold_ = 1.0f;
    float reduction_ = 0.0f;
    float effectDepth_ = 0.0f;
    float dryDepth_ = 0.0f;
    float attackStep_ = 1.0f / 480.0f;
    float releaseStep_ = 1.0f;
    float smoothing_ = 1.0f;
};

} // namespace convect
