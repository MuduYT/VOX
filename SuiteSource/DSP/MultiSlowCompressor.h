#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>

namespace apexdsp
{

// 6-Model Vintage Slow Vocal Leveler / Glue Compressor (Placed right after FET 1176!)
// Models:
//   0 = Fairchild 660 (Vari-Mu Tube: Push-pull 6386, Time Constants 1-6 incl. dual-program)
//   1 = LA-2A Tube (Classic Original: T4B dual-release optical cell + HA-100X iron & 12AX7 tube warmth)
//   2 = LA-2A Silver (Late 60s Fast Opto: Snappier T4B cell, open modern pop bounce)
//   3 = LA-2A Gray (Early 60s Smooth Opto: Deep velvety R&B/ballad cushion, lush 220Hz iron)
//   4 = UREI LA-3A (Solid-State Opto: Fast grab + forward 2.2kHz Class-AB autoformer punch)
//   5 = Tube-Tech CL 1B (Danish Opto-Tube: Silky transparent modern hip-hop/pop leveling)
class MultiSlowCompressor
{
public:
    struct Params
    {
        bool bypass = false;
        int model = 0;          // 0..5 (see above)
        float inputDb = 0.0f;   // -12..+18 dB
        float peakReduction = 4.8f; // 0.0..10.0 (Universal Peak Reduction / Threshold dial)
        int timeMode = 1;       // 0..5 (TC 1-6 for 660; Fast/Med/Slow/Auto variants for Optos)
        float kneeOrLimit = 0.35f; // 0.0 (Soft Comp / 3:1) .. 1.0 (Firm Limit / 10:1+ / High DC Bias)
        float emphasis = 0.25f; // 0.0..1.0 Sidechain HF emphasis (like LA-2A R37 screw!)
        float makeupDb = 2.4f;  // -12..+18 dB
        float mix = 1.0f;       // 0.0..1.0
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dcBlocker.prepare(sampleRate);
        vuCoeff = static_cast<float>(std::exp(-1.0 / (0.050 * sampleRate)));
        smoothCoeff = static_cast<float>(std::exp(-1.0 / (0.006 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        scEmphasisShelf.reset();
        toneBodyFilter.reset();
        toneTopFilter.reset();
        dcBlocker.reset();
        fastEnvDb = 0.0f;
        slowOptoMemDb = 0.0f;
        vuGrDb = 0.0f;
        smoothedIn = 1.0f;
        smoothedOut = 1.0f;
        meterGrDb.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterGrDb.store(0.0f, std::memory_order_relaxed);
            return;
        }

        const int m = std::clamp(p.model, 0, 5);
        const int tm = std::clamp(p.timeMode, 0, 5);

        // Sidechain R37-style HF emphasis (higher emphasis makes S/air gently duck into warm opto cushion)
        scEmphasisShelf.makeHighShelf(sampleRate, 2600.0, 0.65, static_cast<double>(p.emphasis) * 7.5);

        // Authentic per-hardware tonal & transformer signature
        switch (m)
        {
            case 0: // Fairchild 660
                toneBodyFilter.makePeak(sampleRate, 145.0, 0.70, 0.75);
                toneTopFilter.makeHighShelf(sampleRate, 11500.0, 0.65, 0.40);
                break;
            case 1: // LA-2A Tube Original
                toneBodyFilter.makePeak(sampleRate, 190.0, 0.75, 0.85);
                toneTopFilter.makeHighShelf(sampleRate, 9500.0, 0.60, 0.35);
                break;
            case 2: // LA-2A Silver (Open & Fast)
                toneBodyFilter.makePeak(sampleRate, 165.0, 0.80, 0.45);
                toneTopFilter.makeHighShelf(sampleRate, 8800.0, 0.65, 0.75);
                break;
            case 3: // LA-2A Gray (Velvet Dark Iron)
                toneBodyFilter.makePeak(sampleRate, 225.0, 0.70, 1.05);
                toneTopFilter.makeHighShelf(sampleRate, 7500.0, 0.60, -0.45);
                break;
            case 4: // UREI LA-3A Solid-State
                toneBodyFilter.makePeak(sampleRate, 130.0, 0.90, 0.40);
                toneTopFilter.makePeak(sampleRate, 2400.0, 0.85, 0.95);
                break;
            case 5: // Tube-Tech CL 1B
            default:
                toneBodyFilter.makeLowShelf(sampleRate, 120.0, 0.60, 0.45);
                toneTopFilter.makeHighShelf(sampleRate, 12000.0, 0.60, 0.65);
                break;
        }

        // Determine Attack, Primary Release & Secondary Opto/Dual Memory Release
        double attSec = 0.008, fastRelSec = 0.080, slowRelSec = 1.200;
        float dualMemWeight = 0.55f;

        if (m == 0) // Fairchild 660 exact TC 1-6
        {
            static constexpr double kAtt[6]  = { 0.0002, 0.0002, 0.0004, 0.0008, 0.0002, 0.0004 };
            static constexpr double kRel1[6] = { 0.300,  0.800,  2.000,  5.000,  0.300,  0.300  };
            static constexpr double kRel2[6] = { 0.300,  0.800,  2.000,  5.000,  2.000,  5.000  };
            attSec = kAtt[tm];
            fastRelSec = kRel1[tm];
            slowRelSec = kRel2[tm];
            dualMemWeight = (tm >= 4) ? 0.78f : 0.0f;
        }
        else if (m == 1) // LA-2A Tube
        {
            attSec = 0.0095;
            fastRelSec = 0.065;
            slowRelSec = 0.90 + 0.38 * tm;
            dualMemWeight = 0.58f;
        }
        else if (m == 2) // LA-2A Silver
        {
            attSec = 0.0058;
            fastRelSec = 0.048;
            slowRelSec = 0.60 + 0.25 * tm;
            dualMemWeight = 0.48f;
        }
        else if (m == 3) // LA-2A Gray
        {
            attSec = 0.0125;
            fastRelSec = 0.080;
            slowRelSec = 1.25 + 0.45 * tm;
            dualMemWeight = 0.65f;
        }
        else if (m == 4) // LA-3A Solid State Opto
        {
            attSec = 0.0022;
            fastRelSec = 0.052;
            slowRelSec = 0.55 + 0.22 * tm;
            dualMemWeight = 0.42f;
        }
        else // CL 1B
        {
            static constexpr double kClAtt[6] = { 0.0010, 0.0035, 0.0080, 0.0180, 0.0025, 0.0050 };
            static constexpr double kClRel[6] = { 0.060,  0.160,  0.380,  0.900,  0.120,  0.250  };
            attSec = kClAtt[tm];
            fastRelSec = kClRel[tm];
            slowRelSec = kClRel[tm] * 3.2;
            dualMemWeight = (tm >= 4) ? 0.55f : 0.22f;
        }

        const float attCoeff     = static_cast<float>(std::exp(-1.0 / std::max(1.0, attSec * sampleRate)));
        const float fastRelCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, fastRelSec * sampleRate)));
        const float memAttCoeff  = static_cast<float>(std::exp(-1.0 / (0.085 * sampleRate)));
        const float memRelCoeff  = static_cast<float>(std::exp(-1.0 / std::max(1.0, slowRelSec * sampleRate)));

        const float prNorm = std::clamp(p.peakReduction / 10.0f, 0.0f, 1.0f);
        const float threshDb = 4.0f - prNorm * 39.0f;
        const float limBias = std::clamp(p.kneeOrLimit, 0.0f, 1.0f);
        const float kneeWidth = (m == 0) ? (14.0f - 8.5f * limBias) : (11.0f - 6.0f * limBias);

        const float targetIn = voxdsp::dbToLinF(p.inputDb);
        const float targetOut = voxdsp::dbToLinF(p.makeupDb);
        const float wet = std::clamp(p.mix, 0.0f, 1.0f);
        const float dry = 1.0f - wet;
        const int chCount = std::min(numChannels, 2);

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedIn  = smoothCoeff * smoothedIn  + (1.0f - smoothCoeff) * targetIn;
            smoothedOut = smoothCoeff * smoothedOut + (1.0f - smoothCoeff) * targetOut;

            float scPeak = 0.0f;
            float dryBuf[2] = { 0.0f, 0.0f };
            float inBuf[2]  = { 0.0f, 0.0f };

            for (int ch = 0; ch < chCount; ++ch)
            {
                dryBuf[ch] = channels[ch][i];
                const float s = dryBuf[ch] * smoothedIn;
                inBuf[ch] = s;
                const float sc = scEmphasisShelf.processSample(ch, s);
                scPeak = std::max(scPeak, std::abs(sc));
            }

            float desiredGrDb = 0.0f;
            if (prNorm > 0.01f)
            {
                const float over = voxdsp::linToDbF(scPeak) - threshDb;
                const float hk = kneeWidth * 0.5f;
                if (over > -hk)
                {
                    const float effOver = (over < hk) ? ((over + hk) * (over + hk) / (2.0f * kneeWidth)) : over;
                    float ratio = 3.2f;
                    if (m == 0) // Vari-Mu progressive slope
                        ratio = 1.8f + (0.35f + 0.65f * limBias) * std::min(effOver, 24.0f) * 0.55f;
                    else if (m == 5) // CL 1B smooth 2:1..10:1
                        ratio = 2.0f + 8.0f * limBias;
                    else // LA-2A / LA-3A Comp (~3.2:1) vs Limit (~12:1)
                        ratio = 3.2f + 9.5f * limBias;

                    desiredGrDb = effOver * (1.0f - 1.0f / ratio);
                }
            }

            if (desiredGrDb > fastEnvDb)
                fastEnvDb = attCoeff * fastEnvDb + (1.0f - attCoeff) * desiredGrDb;
            else
                fastEnvDb = fastRelCoeff * fastEnvDb + (1.0f - fastRelCoeff) * desiredGrDb;

            if (desiredGrDb > slowOptoMemDb)
                slowOptoMemDb = memAttCoeff * slowOptoMemDb + (1.0f - memAttCoeff) * desiredGrDb;
            else
                slowOptoMemDb = memRelCoeff * slowOptoMemDb + (1.0f - memRelCoeff) * desiredGrDb;

            const float totalGrDb = std::max(0.0f, std::max(fastEnvDb, slowOptoMemDb * dualMemWeight));
            const float grLin = voxdsp::dbToLinF(-totalGrDb);
            vuGrDb = vuCoeff * vuGrDb + (1.0f - vuCoeff) * totalGrDb;

            for (int ch = 0; ch < chCount; ++ch)
            {
                float y = inBuf[ch] * grLin;

                if (m == 4) // LA-3A Solid-State odd-order crispness
                {
                    y = std::tanh(y * 1.08f) / 1.065f;
                }
                else // Tube / Vari-Mu rich asymmetric + push-pull warmth
                {
                    const float asymAmt = (m == 1 || m == 3) ? 0.032f : 0.018f;
                    const float biased = y + asymAmt * y * y;
                    y = dcBlocker.processSample(ch, std::tanh(biased * 1.07f) / 1.06f);
                }

                y = toneBodyFilter.processSample(ch, y);
                y = toneTopFilter.processSample(ch, y);
                y *= smoothedOut;

                channels[ch][i] = dry * dryBuf[ch] + wet * y;
            }
        }

        meterGrDb.store(vuGrDb, std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept
    {
        return meterGrDb.load(std::memory_order_relaxed);
    }

private:
    double sampleRate = 48000.0;
    float vuCoeff = 0.999f;
    float smoothCoeff = 0.99f;
    float fastEnvDb = 0.0f;
    float slowOptoMemDb = 0.0f;
    float vuGrDb = 0.0f;
    float smoothedIn = 1.0f;
    float smoothedOut = 1.0f;

    voxdsp::BiquadFilter scEmphasisShelf, toneBodyFilter, toneTopFilter;
    voxdsp::DCBlocker dcBlocker;
    std::atomic<float> meterGrDb { 0.0f };
};

} // namespace apexdsp
