#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>

namespace apexdsp
{

// Final Stage: Dolby-A Style High-Frequency Air Exciter + Vocal Soft-Clip / Brickwall Limiter
// - Air Exciter isolates >7.8 kHz vocal breath band, applies gentle upward dynamic harmonic excitement
//   so vocals get expensive silky shimmer without harsh 3-5 kHz ear fatigue!
// - Vocal Limiter combines optional velvet soft-clipping + ultra-fast brickwall ceiling control.
class AirExciterLimiter
{
public:
    struct Params
    {
        bool airBypass = false;
        float airAmount = 0.25f;    // 0.0..1.0 Dolby-style air shimmer
        float airFreqHz = 8500.0f;  // 6000..14000 Hz

        bool limBypass = false;
        float limDriveDb = 1.5f;    // 0..12 dB push into limiter
        float softClip = 0.25f;     // 0.0..1.0 analog soft-clipper blend before brickwall
        float ceilingDb = -0.3f;    // -6.0..0.0 dBFS true output ceiling
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        airEnvAtt = static_cast<float>(std::exp(-1.0 / (0.0015 * sampleRate)));
        airEnvRel = static_cast<float>(std::exp(-1.0 / (0.0450 * sampleRate)));
        limAtt    = static_cast<float>(std::exp(-1.0 / (0.00015 * sampleRate)));
        limRel    = static_cast<float>(std::exp(-1.0 / (0.0650 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        airHighPass.reset();
        airEnv = 0.0f;
        limGainLin = 1.0f;
        meterLimGrDb.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (numChannels <= 0 || numSamples <= 0)
            return;

        const int chCount = std::min(numChannels, 2);
        airHighPass.makeHighPass(sampleRate, p.airFreqHz, 0.707);

        const float airGain = p.airBypass ? 0.0f : std::clamp(p.airAmount, 0.0f, 1.0f) * 0.85f;
        const float driveLin = p.limBypass ? 1.0f : voxdsp::dbToLinF(p.limDriveDb);
        const float ceilingLin = voxdsp::dbToLinF(std::clamp(p.ceilingDb, -12.0f, 0.0f));
        const float clipBlend = std::clamp(p.softClip, 0.0f, 1.0f);
        float maxLimGrDb = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            float peakAfterAir = 0.0f;
            float sBuf[2] = { 0.0f, 0.0f };

            for (int ch = 0; ch < chCount; ++ch)
            {
                float s = channels[ch][i];

                // 1. Dolby-A Style Dynamic Air Shimmer
                if (airGain > 0.001f)
                {
                    const float hf = airHighPass.processSample(ch, s);
                    const float absHf = std::abs(hf);
                    if (absHf > airEnv)
                        airEnv = airEnvAtt * airEnv + (1.0f - airEnvAtt) * absHf;
                    else
                        airEnv = airEnvRel * airEnv + (1.0f - airEnvRel) * absHf;

                    // Dynamic upward compression on quiet breath details, smooth saturation on loud peaks!
                    const float compFactor = 1.0f / std::max(0.18f, std::pow(airEnv + 0.02f, 0.38f));
                    const float excitedAir = std::tanh(hf * compFactor * 1.4f) * 0.42f;
                    s += airGain * excitedAir;
                }

                // 2. Limiter Input Drive + Optional Velvet Soft-Clip
                s *= driveLin;
                if (!p.limBypass && clipBlend > 0.005f)
                {
                    const float norm = s / std::max(0.05f, ceilingLin);
                    const float clipped = std::tanh(norm) * ceilingLin;
                    s = (1.0f - clipBlend) * s + clipBlend * clipped;
                }

                sBuf[ch] = s;
                peakAfterAir = std::max(peakAfterAir, std::abs(s));
            }

            // 3. Ultra-Fast Vocal Brickwall Limiter
            if (!p.limBypass)
            {
                const float neededGain = (peakAfterAir > ceilingLin) ? (ceilingLin / peakAfterAir) : 1.0f;
                if (neededGain < limGainLin)
                    limGainLin = limAtt * limGainLin + (1.0f - limAtt) * neededGain;
                else
                    limGainLin = limRel * limGainLin + (1.0f - limRel) * neededGain;

                // Hard safety guarantee at ceilingLin
                const float appliedGain = std::min(limGainLin, neededGain);
                const float grDb = std::max(0.0f, -voxdsp::linToDbF(appliedGain));
                maxLimGrDb = std::max(maxLimGrDb, grDb);

                for (int ch = 0; ch < chCount; ++ch)
                    channels[ch][i] = sBuf[ch] * appliedGain;
            }
            else
            {
                for (int ch = 0; ch < chCount; ++ch)
                    channels[ch][i] = sBuf[ch];
            }
        }

        meterLimGrDb.store(p.limBypass ? 0.0f : maxLimGrDb, std::memory_order_relaxed);
    }

    float getLimiterGrDb() const noexcept
    {
        return meterLimGrDb.load(std::memory_order_relaxed);
    }

private:
    double sampleRate = 48000.0;
    float airEnvAtt = 0.98f, airEnvRel = 0.999f;
    float limAtt = 0.5f, limRel = 0.999f;
    float airEnv = 0.0f;
    float limGainLin = 1.0f;

    voxdsp::BiquadFilter airHighPass;
    std::atomic<float> meterLimGrDb { 0.0f };
};

} // namespace apexdsp
