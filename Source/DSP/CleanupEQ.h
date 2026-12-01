#pragma once
#include "BiquadFilter.h"
#include <atomic>

namespace voxdsp
{

// Stage 1: Vocal Cleanup EQ
// - Stepped 24 dB/oct Low-Cut: Off, 60 Hz, 80 Hz, 100 Hz, 120 Hz
// - 200-300 Hz Static Mud Reduction (tunable center & cut)
// - 500 Hz Dynamic Anti-Boxiness EQ (sidechain-detected dynamic cut around 500 Hz)
class CleanupEQ
{
public:
    struct Params
    {
        bool bypass = false;
        int lowCutChoice = 2;       // 0=Off, 1=60Hz, 2=80Hz, 3=100Hz, 4=120Hz
        float mudFreqHz = 250.0f;   // 200..300 Hz
        float mudCutDb = 2.5f;      // 0..12 dB reduction
        float boxFreqHz = 500.0f;   // 380..650 Hz (default 500 Hz)
        float boxThreshDb = -22.0f; // -42..0 dB
        float boxMaxCutDb = 4.0f;   // 0..12 dB max dynamic reduction
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        // Fast vocal attack (6 ms) & musical release (85 ms) for boxy resonance control
        attackCoeff = static_cast<float>(std::exp(-1.0 / (0.006 * sampleRate)));
        releaseCoeff = static_cast<float>(std::exp(-1.0 / (0.085 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        hpStage1.reset();
        hpStage2.reset();
        mudFilter.reset();
        boxDetectorBp.reset();
        boxDynBell.reset();
        boxEnv = 0.0f;
        currentDynCutDb = 0.0f;
        lastAppliedDynCutDb = -999.0f;
        dynUpdateCounter = 0;
        meterDynCutDb.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterDynCutDb.store(0.0f, std::memory_order_relaxed);
            return;
        }

        // Configure 24 dB/oct Butterworth Low-Cut
        static constexpr double kLowCutFreqs[5] = { 0.0, 60.0, 80.0, 100.0, 120.0 };
        const int lcIdx = std::clamp(p.lowCutChoice, 0, 4);
        if (lcIdx == 0)
        {
            hpStage1.setBypass();
            hpStage2.setBypass();
        }
        else
        {
            const double fc = kLowCutFreqs[lcIdx];
            hpStage1.makeHighPass(sampleRate, fc, 0.54119610);
            hpStage2.makeHighPass(sampleRate, fc, 1.30656296);
        }

        // Configure 200-300 Hz Mud Cut (musical Q = 1.35)
        mudFilter.makePeak(sampleRate, p.mudFreqHz, 1.35, - static_cast<double>(std::max(0.0f, p.mudCutDb)));

        // Configure 500 Hz Boxiness Sidechain Bandpass (focused Q = 2.2)
        boxDetectorBp.makeBandPass(sampleRate, p.boxFreqHz, 2.2);

        const int chCount = std::min(numChannels, 2);
        float maxDynCutBlock = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            float detectorPeak = 0.0f;

            // Step 1: High-pass & Mud reduction first so sub/mud don't influence 500Hz detector
            float midSamples[2] = { 0.0f, 0.0f };
            for (int ch = 0; ch < chCount; ++ch)
            {
                float s = channels[ch][i];
                if (lcIdx > 0)
                {
                    s = hpStage1.processSample(ch, s);
                    s = hpStage2.processSample(ch, s);
                }
                s = mudFilter.processSample(ch, s);
                midSamples[ch] = s;

                const float sc = std::abs(boxDetectorBp.processSample(ch, s));
                detectorPeak = std::max(detectorPeak, sc);
            }

            // Step 2: Envelope follower on 500 Hz boxy band
            if (detectorPeak > boxEnv)
                boxEnv = attackCoeff * boxEnv + (1.0f - attackCoeff) * detectorPeak;
            else
                boxEnv = releaseCoeff * boxEnv + (1.0f - releaseCoeff) * detectorPeak;

            float targetCutDb = 0.0f;
            if (p.boxMaxCutDb > 0.01f)
            {
                const float envDb = linToDbF(boxEnv);
                const float overDb = envDb - p.boxThreshDb;
                if (overDb > -3.0f) // Smooth 6 dB soft knee
                {
                    float effectiveOver = 0.0f;
                    if (overDb < 3.0f)
                    {
                        const float k = overDb + 3.0f;
                        effectiveOver = (k * k) / 12.0f;
                    }
                    else
                    {
                        effectiveOver = overDb;
                    }
                    // Proportional dynamic attenuation up to boxMaxCutDb
                    targetCutDb = std::min(p.boxMaxCutDb, effectiveOver * 0.65f);
                }
            }

            currentDynCutDb = 0.92f * currentDynCutDb + 0.08f * targetCutDb;
            maxDynCutBlock = std::max(maxDynCutBlock, currentDynCutDb);

            // Update dynamic bell coefficients every 8 samples or on meaningful change (zero zipper noise, low CPU)
            if ((dynUpdateCounter++ & 7) == 0 && std::abs(currentDynCutDb - lastAppliedDynCutDb) > 0.02f)
            {
                boxDynBell.makePeak(sampleRate, p.boxFreqHz, 2.1, -static_cast<double>(currentDynCutDb));
                lastAppliedDynCutDb = currentDynCutDb;
            }
            else if (p.boxMaxCutDb <= 0.01f && lastAppliedDynCutDb != 0.0f)
            {
                boxDynBell.setBypass();
                lastAppliedDynCutDb = 0.0f;
            }

            for (int ch = 0; ch < chCount; ++ch)
            {
                channels[ch][i] = boxDynBell.processSample(ch, midSamples[ch]);
            }
        }

        meterDynCutDb.store(maxDynCutBlock, std::memory_order_relaxed);
    }

    float getDynamicCutDb() const noexcept
    {
        return meterDynCutDb.load(std::memory_order_relaxed);
    }

private:
    double sampleRate = 48000.0;
    float attackCoeff = 0.99f;
    float releaseCoeff = 0.999f;
    float boxEnv = 0.0f;
    float currentDynCutDb = 0.0f;
    float lastAppliedDynCutDb = -999.0f;
    int dynUpdateCounter = 0;

    BiquadFilter hpStage1;
    BiquadFilter hpStage2;
    BiquadFilter mudFilter;
    BiquadFilter boxDetectorBp;
    BiquadFilter boxDynBell;

    std::atomic<float> meterDynCutDb { 0.0f };
};

} // namespace voxdsp
