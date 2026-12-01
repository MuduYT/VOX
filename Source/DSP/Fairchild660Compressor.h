#pragma once
#include "BiquadFilter.h"
#include <atomic>

namespace voxdsp
{

// Stage 5: Fairchild 660 Mono/Dual Vari-Mu Tube Limiter
// Placed right after the 1176: catches remaining phrases in creamy push-pull 6386 tube glue!
// - Continuous Vari-Mu progressive ratio (no hard ratio switch; ratio rises smoothly with GR & DC Bias)
// - Authentic Time Constants 1..6 (including dual-capacitor program-dependent modes 5 & 6)
// - Push-pull tube + transformer harmonic warmth
class Fairchild660Compressor
{
public:
    struct Params
    {
        bool bypass = false;
        float inputGainDb = 0.0f;   // -12..+18 dB input gain
        float threshold = 4.5f;     // 0.0..10.0 (0 = off, clockwise lowers Vari-Mu threshold)
        int timeConstant = 1;       // 0..5 -> Hardware TC 1, 2, 3, 4, 5, 6 (default 1 = TC 2: 0.2ms / 0.8s!)
        float dcBias = 0.45f;       // 0.0 (Soft wide Vari-Mu leveling) .. 1.0 (Firm 660 limiting knee)
        float makeupDb = 2.5f;      // -12..+18 dB output make-up
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        vuBallisticCoeff = static_cast<float>(std::exp(-1.0 / (0.055 * sampleRate)));
        gainSmoothCoeff = static_cast<float>(std::exp(-1.0 / (0.006 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        tubeWarmthLow.reset();
        transformerSilkHigh.reset();
        fastCapDb = 0.0f;
        slowCapDb = 0.0f;
        vuGrDb = 0.0f;
        smoothedInLin = 1.0f;
        smoothedOutLin = 1.0f;
        meterGrDb.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterGrDb.store(0.0f, std::memory_order_relaxed);
            return;
        }

        // Subtle Fairchild 660 transformer & 6386 tube tonal imprint:
        // Lush low-mid authority around 140 Hz + silky rolled transient harshness
        tubeWarmthLow.makePeak(sampleRate, 145.0, 0.70, 0.75);
        transformerSilkHigh.makeHighShelf(sampleRate, 11500.0, 0.65, 0.45);

        // Authentic Fairchild 660 Time Constants 1-6
        const int tc = std::clamp(p.timeConstant, 0, 5);
        static constexpr double kAttackSec[6]  = { 0.0002, 0.0002, 0.0004, 0.0008, 0.0002, 0.0004 };
        static constexpr double kFastRelSec[6] = { 0.300,  0.800,  2.000,  5.000,  0.300,  0.300  };
        static constexpr double kSlowRelSec[6] = { 0.300,  0.800,  2.000,  5.000,  2.000,  5.000  };
        const bool isDualProgram = (tc >= 4);

        const float attCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, kAttackSec[tc] * sampleRate)));
        const float fastRelCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, kFastRelSec[tc] * sampleRate)));
        const float slowAttCoeff = static_cast<float>(std::exp(-1.0 / (0.045 * sampleRate)));
        const float slowRelCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, kSlowRelSec[tc] * sampleRate)));

        // Map Threshold 0..10 to internal Vari-Mu threshold (+4 dBFS down to -34 dBFS)
        const float threshNorm = std::clamp(p.threshold / 10.0f, 0.0f, 1.0f);
        const float threshDb = 4.0f - threshNorm * 38.0f;
        const float bias = std::clamp(p.dcBias, 0.0f, 1.0f);
        // Vari-Mu progressive knee & asymptotic slope
        const float kneeWidth = 14.0f - 9.0f * bias; // Wide creamy knee (14 dB) at low bias, firmer (5 dB) at high bias

        const float targetInLin = dbToLinF(p.inputGainDb);
        const float targetOutLin = dbToLinF(p.makeupDb);
        const int chCount = std::min(numChannels, 2);

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedInLin = gainSmoothCoeff * smoothedInLin + (1.0f - gainSmoothCoeff) * targetInLin;
            smoothedOutLin = gainSmoothCoeff * smoothedOutLin + (1.0f - gainSmoothCoeff) * targetOutLin;

            float peak = 0.0f;
            float inBuf[2] = { 0.0f, 0.0f };
            for (int ch = 0; ch < chCount; ++ch)
            {
                const float s = channels[ch][i] * smoothedInLin;
                inBuf[ch] = s;
                peak = std::max(peak, std::abs(s));
            }

            float desiredGrDb = 0.0f;
            if (threshNorm > 0.01f)
            {
                const float inDb = linToDbF(peak);
                const float over = inDb - threshDb;
                const float halfK = kneeWidth * 0.5f;

                if (over > -halfK)
                {
                    float effOver = 0.0f;
                    if (over < halfK)
                    {
                        const float x = over + halfK;
                        effOver = (x * x) / (2.0f * kneeWidth);
                    }
                    else
                    {
                        effOver = over;
                    }

                    // Vari-Mu curve: gentle 1.8:1 at subtle excursions, curving smoothly toward 12:1+ limiting!
                    const float dynamicRatio = 1.8f + (0.35f + 0.65f * bias) * std::min(effOver, 24.0f) * 0.55f;
                    desiredGrDb = effOver * (1.0f - 1.0f / dynamicRatio);
                }
            }

            if (desiredGrDb > fastCapDb)
                fastCapDb = attCoeff * fastCapDb + (1.0f - attCoeff) * desiredGrDb;
            else
                fastCapDb = fastRelCoeff * fastCapDb + (1.0f - fastRelCoeff) * desiredGrDb;

            float totalGrDb = fastCapDb;
            if (isDualProgram)
            {
                if (desiredGrDb > slowCapDb)
                    slowCapDb = slowAttCoeff * slowCapDb + (1.0f - slowAttCoeff) * desiredGrDb;
                else
                    slowCapDb = slowRelCoeff * slowCapDb + (1.0f - slowRelCoeff) * desiredGrDb;

                // Dual RC network holds density via max/blend of fast & slow capacitors
                totalGrDb = std::max(fastCapDb, slowCapDb * 0.78f);
            }
            else
            {
                slowCapDb = fastCapDb;
            }

            totalGrDb = std::max(0.0f, totalGrDb);
            const float grLin = dbToLinF(-totalGrDb);
            vuGrDb = vuBallisticCoeff * vuGrDb + (1.0f - vuBallisticCoeff) * totalGrDb;

            for (int ch = 0; ch < chCount; ++ch)
            {
                float y = inBuf[ch] * grLin;
                // Push-pull 6386 tube stage: symmetric odd-order lush warmth + soft peak rounding
                const float drive = 1.10f + 0.015f * std::min(totalGrDb, 12.0f);
                y = std::tanh(y * drive) / std::tanh(drive);
                y = tubeWarmthLow.processSample(ch, y);
                y = transformerSilkHigh.processSample(ch, y);
                channels[ch][i] = y * smoothedOutLin;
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
    float vuBallisticCoeff = 0.999f;
    float gainSmoothCoeff = 0.99f;

    float fastCapDb = 0.0f;
    float slowCapDb = 0.0f;
    float vuGrDb = 0.0f;
    float smoothedInLin = 1.0f;
    float smoothedOutLin = 1.0f;

    BiquadFilter tubeWarmthLow;
    BiquadFilter transformerSilkHigh;

    std::atomic<float> meterGrDb { 0.0f };
};

} // namespace voxdsp
