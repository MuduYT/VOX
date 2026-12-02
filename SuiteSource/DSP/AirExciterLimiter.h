#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>

namespace apexdsp
{

// Final Stage: Stereo-Linked Air-A Dynamic High-Frequency Exciter + Lookahead Velvet Soft-Clip / Brickwall Limiter
// - Zero heap allocations (fixed ring buffer up to 1.5 ms lookahead at up to 384 kHz)
// - Stereo-linked air envelope prevents L/R image shift on stereo vocals
// - Smooth parameter interpolation (zero zipper noise) & true lookahead peak attenuation without hard transient clipping!
class AirExciterLimiter
{
public:
    struct Params
    {
        bool airBypass = false;
        float airAmount = 0.25f;    // 0.0..1.0
        float airFreqHz = 8500.0f;  // 6000..14000 Hz

        bool limBypass = false;
        float limDriveDb = 1.5f;    // 0..12 dB
        float softClip = 0.25f;     // 0.0..1.0
        float ceilingDb = -0.3f;    // -6.0..0.0 dBFS
    };

    void prepare(double newSampleRate, bool enableLookahead = true) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        lookaheadSamples = enableLookahead
            ? std::clamp(static_cast<int>(std::round(0.0015 * sampleRate)), 0, kMaxLookahead)
            : 0;

        airEnvAtt   = static_cast<float>(std::exp(-1.0 / (0.0015 * sampleRate)));
        airEnvRel   = static_cast<float>(std::exp(-1.0 / (0.0450 * sampleRate)));
        // Attack time matches lookahead window so gain smoothly reaches exact ceiling BEFORE the peak arrives!
        const double limAttSec = (lookaheadSamples > 0) ? 0.00055 : 0.00012;
        limAtt      = static_cast<float>(std::exp(-1.0 / std::max(1.0, limAttSec * sampleRate)));
        limRel      = static_cast<float>(std::exp(-1.0 / (0.0750 * sampleRate)));
        paramSmooth = static_cast<float>(std::exp(-1.0 / (0.0080 * sampleRate)));
        reset();
    }

    int getLatencySamples() const noexcept { return lookaheadSamples; }

    void reset() noexcept
    {
        airHighPass.reset();
        delayBuf[0].fill(0.0f);
        delayBuf[1].fill(0.0f);
        writePos = 0;
        airEnv = 0.0f;
        limGainLin = 1.0f;
        smoothedAirGain = 0.0f;
        smoothedDrive = 1.0f;
        smoothedCeiling = 0.966f;
        cachedAirFreq = -1.0f;
        firstBlock = true;
        meterLimGrDb.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (numChannels <= 0 || numSamples <= 0)
            return;

        const int chCount = std::min(numChannels, 2);

        if (!p.airBypass && std::abs(p.airFreqHz - cachedAirFreq) > 1.0f)
        {
            cachedAirFreq = p.airFreqHz;
            airHighPass.makeHighPass(sampleRate, p.airFreqHz, 0.707);
        }

        const float targetAirGain = p.airBypass ? 0.0f : std::clamp(p.airAmount, 0.0f, 1.0f) * 0.85f;
        const float targetDrive   = p.limBypass ? 1.0f : voxdsp::dbToLinF(p.limDriveDb);
        const float targetCeiling = voxdsp::dbToLinF(std::clamp(p.ceilingDb, -12.0f, 0.0f));
        const float clipBlend     = std::clamp(p.softClip, 0.0f, 1.0f);
        if (firstBlock)
        {
            smoothedAirGain = targetAirGain;
            smoothedDrive   = targetDrive;
            smoothedCeiling = targetCeiling;
            firstBlock = false;
        }
        float maxLimGrDb = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedAirGain = paramSmooth * smoothedAirGain + (1.0f - paramSmooth) * targetAirGain;
            smoothedDrive   = paramSmooth * smoothedDrive   + (1.0f - paramSmooth) * targetDrive;
            smoothedCeiling = paramSmooth * smoothedCeiling + (1.0f - paramSmooth) * targetCeiling;

            float sBuf[2] = { channels[0][i], (chCount > 1) ? channels[1][i] : 0.0f };

            // 1. Stereo-Linked Air-A Dynamic High-Frequency Shimmer (zero L/R stereo drift!)
            if (smoothedAirGain > 0.0005f)
            {
                float hf[2] = { 0.0f, 0.0f };
                float hfPeak = 0.0f;
                for (int ch = 0; ch < chCount; ++ch)
                {
                    hf[ch] = airHighPass.processSample(ch, sBuf[ch]);
                    hfPeak = std::max(hfPeak, std::abs(hf[ch]));
                }

                if (hfPeak > airEnv)
                    airEnv = airEnvAtt * airEnv + (1.0f - airEnvAtt) * hfPeak;
                else
                    airEnv = airEnvRel * airEnv + (1.0f - airEnvRel) * hfPeak;

                const float compFactor = 1.0f / std::max(0.18f, std::pow(airEnv + 0.02f, 0.38f));
                for (int ch = 0; ch < chCount; ++ch)
                {
                    const float excitedAir = std::tanh(hf[ch] * compFactor * 1.4f) * 0.42f;
                    sBuf[ch] += smoothedAirGain * excitedAir;
                }
            }

            // 2. Limiter Drive + Optional Velvet Soft-Clip (fed into detector BEFORE lookahead delay!)
            float detPeak = 0.0f;
            for (int ch = 0; ch < chCount; ++ch)
            {
                float s = sBuf[ch] * smoothedDrive;
                if (!p.limBypass && clipBlend > 0.005f)
                {
                    const float norm = s / std::max(0.05f, smoothedCeiling);
                    const float clipped = std::tanh(norm) * smoothedCeiling;
                    s = (1.0f - clipBlend) * s + clipBlend * clipped;
                }
                sBuf[ch] = s;
                detPeak = std::max(detPeak, std::abs(s));
            }

            // 3. Lookahead Ring Delay Alignment (always active when lookaheadSamples > 0 so bypass never shifts PDC!)
            float delayed[2] = { sBuf[0], sBuf[1] };
            if (lookaheadSamples > 0)
            {
                const int rPos = (writePos - lookaheadSamples + kBufLen) % kBufLen;
                for (int ch = 0; ch < chCount; ++ch)
                {
                    delayBuf[ch][static_cast<size_t>(writePos)] = sBuf[ch];
                    delayed[ch] = delayBuf[ch][static_cast<size_t>(rPos)];
                }
                writePos = (writePos + 1) % kBufLen;
            }

            // 4. Smooth Lookahead Brickwall Limiter
            if (!p.limBypass)
            {
                const float delayedPeak = std::max(std::abs(delayed[0]), (chCount > 1) ? std::abs(delayed[1]) : 0.0f);
                const float neededDet   = (detPeak > smoothedCeiling) ? (smoothedCeiling / detPeak) : 1.0f;
                const float neededDel   = (delayedPeak > smoothedCeiling) ? (smoothedCeiling / delayedPeak) : 1.0f;
                const float targetGain  = std::min(neededDet, neededDel);

                if (targetGain < limGainLin)
                    limGainLin = limAtt * limGainLin + (1.0f - limAtt) * targetGain;
                else
                    limGainLin = limRel * limGainLin + (1.0f - limRel) * targetGain;

                // Safety ceiling clamp only catches any micro-overshoot past the smooth lookahead ramp
                const float appliedGain = std::min(limGainLin, neededDel);
                const float grDb = std::max(0.0f, -voxdsp::linToDbF(appliedGain));
                maxLimGrDb = std::max(maxLimGrDb, grDb);

                for (int ch = 0; ch < chCount; ++ch)
                    channels[ch][i] = delayed[ch] * appliedGain;
            }
            else
            {
                limGainLin = 1.0f;
                for (int ch = 0; ch < chCount; ++ch)
                    channels[ch][i] = delayed[ch];
            }
        }

        meterLimGrDb.store(p.limBypass ? 0.0f : maxLimGrDb, std::memory_order_relaxed);
    }

    float getLimiterGrDb() const noexcept { return meterLimGrDb.load(std::memory_order_relaxed); }

private:
    static constexpr int kMaxLookahead = 768;
    static constexpr int kBufLen       = 1024;

    double sampleRate = 48000.0;
    int lookaheadSamples = 0;
    int writePos = 0;

    float airEnvAtt = 0.98f, airEnvRel = 0.999f;
    float limAtt = 0.95f, limRel = 0.999f;
    float paramSmooth = 0.995f;
    float airEnv = 0.0f;
    float limGainLin = 1.0f;
    float smoothedAirGain = 0.0f;
    float smoothedDrive = 1.0f;
    float smoothedCeiling = 0.966f;
    float cachedAirFreq = -1.0f;
    bool firstBlock = true;

    std::array<std::array<float, kBufLen>, 2> delayBuf {};
    voxdsp::BiquadFilter airHighPass;
    std::atomic<float> meterLimGrDb { 0.0f };
};

} // namespace apexdsp
