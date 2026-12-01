#pragma once
#include "BiquadFilter.h"
#include <atomic>

namespace voxdsp
{

// Stage 2: Vocal Preamp (Placed right after Cleanup EQ so sub-rumble doesn't saturate!)
// Switchable Character:
//   0 = 1073 Class-A Transformer (Marinair iron punch, asymmetric odd/even harmonics, inductor sheen)
//   1 = 610 Dual-Triode Tube (Warm rich 2nd-order even harmonics, creamy low-mid vocal body, velvet highs)
class VocalPreamp
{
public:
    struct Params
    {
        bool bypass = false;
        int mode = 0;           // 0 = 1073 Transformer, 1 = 610 Tube
        float driveDb = 6.0f;   // 0..24 dB harmonic drive (auto-compensated)
        float tone = 0.2f;      // -1.0 (Warm/Thick) .. +1.0 (Air/Silk Presence)
        float trimDb = 0.0f;    // -12..+12 dB output trim
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dcBlocker.prepare(sampleRate);
        smoothCoeff = static_cast<float>(std::exp(-1.0 / (0.010 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        preShapeFilter.reset();
        postToneLow.reset();
        postToneHigh.reset();
        dcBlocker.reset();
        smoothedDrive = 1.0f;
        smoothedTrim = 1.0f;
        meterSat.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterSat.store(0.0f, std::memory_order_relaxed);
            return;
        }

        const bool isTube = (p.mode == 1);

        if (!isTube)
        {
            // 1073 Transformer: subtle iron head-bump at 58 Hz + inductor presence lift
            preShapeFilter.makePeak(sampleRate, 58.0, 0.9, 0.85);
            postToneLow.makePeak(sampleRate, 220.0, 0.8, -1.2 * static_cast<double>(p.tone));
            postToneHigh.makeHighShelf(sampleRate, 7500.0, 0.65, 3.2 * static_cast<double>(p.tone) + 0.6);
        }
        else
        {
            // 610 Tube: warm vocal chest body around 320 Hz + smooth velvet tube top-end
            preShapeFilter.makePeak(sampleRate, 320.0, 0.75, 1.15);
            postToneLow.makeLowShelf(sampleRate, 260.0, 0.65, -1.5 * static_cast<double>(p.tone) + 0.5);
            postToneHigh.makeHighShelf(sampleRate, 6200.0, 0.60, 2.8 * static_cast<double>(p.tone) - 0.35);
        }

        const float targetDriveLin = dbToLinF(p.driveDb);
        const float targetTrimLin = dbToLinF(p.trimDb);
        const int chCount = std::min(numChannels, 2);
        float peakSat = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedDrive = smoothCoeff * smoothedDrive + (1.0f - smoothCoeff) * targetDriveLin;
            smoothedTrim = smoothCoeff * smoothedTrim + (1.0f - smoothCoeff) * targetTrimLin;

            // Auto gain compensation so driving harmonics increases density, not runaway level
            const float invComp = 1.0f / std::max(0.75f, std::pow(smoothedDrive, 0.82f));

            for (int ch = 0; ch < chCount; ++ch)
            {
                float x = preShapeFilter.processSample(ch, channels[ch][i]);
                const float driven = x * smoothedDrive;
                float sat = 0.0f;

                if (!isTube)
                {
                    // 1073 Class-A + Output Transformer model:
                    // Subtle asymmetric bias + cubic transformer core saturation
                    const float biased = driven + 0.045f * driven * driven;
                    sat = std::tanh(biased) - 0.041f * (driven * driven) / (1.0f + std::abs(driven));
                }
                else
                {
                    // 610 Dual-Triode Tube model:
                    // Rich asymmetric 2nd-order even harmonics (positive grid conduction vs soft cathode cutoff)
                    if (driven >= 0.0f)
                    {
                        sat = std::tanh(1.12f * driven) / 1.06f;
                    }
                    else
                    {
                        const float neg = 0.82f * driven;
                        sat = (neg / (1.0f + 0.72f * std::abs(neg))) * 1.12f;
                    }
                }

                peakSat = std::max(peakSat, std::min(1.0f, std::abs(driven - sat) * 1.8f));

                float y = dcBlocker.processSample(ch, sat) * invComp;
                y = postToneLow.processSample(ch, y);
                y = postToneHigh.processSample(ch, y);
                channels[ch][i] = y * smoothedTrim;
            }
        }

        meterSat.store(peakSat, std::memory_order_relaxed);
    }

    float getSaturationMeter() const noexcept
    {
        return meterSat.load(std::memory_order_relaxed);
    }

private:
    double sampleRate = 48000.0;
    float smoothCoeff = 0.995f;
    float smoothedDrive = 1.0f;
    float smoothedTrim = 1.0f;

    BiquadFilter preShapeFilter;
    BiquadFilter postToneLow;
    BiquadFilter postToneHigh;
    DCBlocker dcBlocker;

    std::atomic<float> meterSat { 0.0f };
};

} // namespace voxdsp
