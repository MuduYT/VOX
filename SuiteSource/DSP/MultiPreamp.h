#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>
#include <cmath>
#include <algorithm>

namespace apexdsp
{

// 4-Circuit Vintage Vocal Preamp (Placed post-Gate & post-DynEQ so sub-rumble never muddies harmonics!)
// Models (Commercial-Safe VoxCraft Designations):
//   0 = Brit-73 Class-A Iron (Inductor sheen, solid low-mids, warm iron punch)
//   1 = Velvet-610 Dual-Triode (Smooth C^inf asymmetric even-order tube harmonics, zero crossover kink)
//   2 = German V76 Tube (Open 3D hi-fi pentode/triode clarity, airy presence)
//   3 = Console 512 Discrete (Fast punchy op-amp transient snap, forward upper-mids)
class MultiPreamp
{
public:
    struct Params
    {
        bool bypass = false;
        int model = 0;          // 0..3
        float driveDb = 6.0f;   // 0..24 dB
        float tone = 0.2f;      // -1.0 (Warm) .. +1.0 (Air/Silk)
        float trimDb = 0.0f;    // -12..+12 dB
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dcBlocker.prepare(sampleRate);
        smoothCoeff = static_cast<float>(std::exp(-1.0 / (0.010 * sampleRate)));
        toneSmoothCoeff = static_cast<float>(std::exp(-1.0 / (0.015 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        preShape.reset();
        postLow.reset();
        postHigh.reset();
        dcBlocker.reset();
        smoothedDrive = 1.0f;
        smoothedTrim = 1.0f;
        smoothedTone = 0.2f;
        cachedModel = -1;
        cachedTone = -999.0f;
        coeffTick = 0;
        meterSat.store(0.0f, std::memory_order_relaxed);
        meterInputPeakDb.store(-96.0f, std::memory_order_relaxed);
        meterOutputPeakDb.store(-96.0f, std::memory_order_relaxed);
        meterClipped.store(false, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterSat.store(0.0f, std::memory_order_relaxed);
            meterInputPeakDb.store(-96.0f, std::memory_order_relaxed);
            meterOutputPeakDb.store(-96.0f, std::memory_order_relaxed);
            meterClipped.store(false, std::memory_order_relaxed);
            return;
        }

        const int m = std::clamp(p.model, 0, 3);
        const float targetTone  = std::clamp(p.tone, -1.0f, 1.0f);
        const float targetDrive = voxdsp::dbToLinF(p.driveDb);
        const float targetTrim  = voxdsp::dbToLinF(p.trimDb);
        const int chCount = std::min(numChannels, 2);
        float maxSat = 0.0f;
        float inputPeak = 0.0f;
        float outputPeak = 0.0f;

        if (cachedModel != m)
            updateToneFilters(m, static_cast<double>(smoothedTone));

        const float tanhBias610 = std::tanh(0.16f);

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedDrive = smoothCoeff * smoothedDrive + (1.0f - smoothCoeff) * targetDrive;
            smoothedTrim  = smoothCoeff * smoothedTrim  + (1.0f - smoothCoeff) * targetTrim;
            smoothedTone  = toneSmoothCoeff * smoothedTone + (1.0f - toneSmoothCoeff) * targetTone;

            if (((coeffTick++ & 15) == 0) && (m != cachedModel || std::abs(smoothedTone - cachedTone) > 0.002f))
                updateToneFilters(m, static_cast<double>(smoothedTone));

            // Fast rational gain-compensation curve (~pow(smoothedDrive, -0.82)) computed cleanly
            const float invComp = (std::abs(smoothedDrive - lastDriveForComp) > 0.0015f)
                ? (lastInvComp = 1.0f / std::max(0.75f, std::pow(smoothedDrive, 0.82f)), lastDriveForComp = smoothedDrive, lastInvComp)
                : lastInvComp;

            for (int ch = 0; ch < chCount; ++ch)
            {
                const float x = preShape.processSample(ch, channels[ch][i]);
                const float d = x * smoothedDrive;
                inputPeak = std::max(inputPeak, std::abs(d));
                float sat = d;

                if (m == 0) // Brit-73 Class-A + Iron
                {
                    const float biased = d + 0.048f * d * d;
                    sat = std::tanh(biased) - 0.042f * (d * d) / (1.0f + std::abs(d));
                }
                else if (m == 1) // Velvet-610 Smooth C^inf Dual-Triode (zero slope discontinuity at 0!)
                {
                    sat = (std::tanh(1.08f * d + 0.16f) - tanhBias610) / 1.055f;
                }
                else if (m == 2) // German V76 High-headroom tube clarity
                {
                    const float soft = d / std::sqrt(1.0f + 0.55f * d * d);
                    sat = soft + 0.025f * d * d / (1.0f + d * d);
                }
                else // Console 512 Crisp discrete op-amp + output transformer punch
                {
                    const float k = 1.18f * d;
                    sat = (k - 0.12f * k * k * k / (1.0f + k * k));
                    sat = std::tanh(sat) * 0.98f;
                }

                maxSat = std::max(maxSat, std::min(1.0f, std::abs(d - sat) * 1.8f));

                float y = dcBlocker.processSample(ch, sat) * invComp;
                y = postLow.processSample(ch, y);
                y = postHigh.processSample(ch, y);
                channels[ch][i] = y * smoothedTrim;
                outputPeak = std::max(outputPeak, std::abs(channels[ch][i]));
            }
        }

        meterSat.store(maxSat, std::memory_order_relaxed);
        meterInputPeakDb.store(voxdsp::linToDbF(inputPeak), std::memory_order_relaxed);
        meterOutputPeakDb.store(voxdsp::linToDbF(outputPeak), std::memory_order_relaxed);
        meterClipped.store(inputPeak >= 1.0f || outputPeak >= 0.988f, std::memory_order_relaxed);
    }

    float getSaturationMeter() const noexcept
    {
        return meterSat.load(std::memory_order_relaxed);
    }

    float getInputPeakDb() const noexcept { return meterInputPeakDb.load(std::memory_order_relaxed); }
    float getOutputPeakDb() const noexcept { return meterOutputPeakDb.load(std::memory_order_relaxed); }
    bool isClipping() const noexcept { return meterClipped.load(std::memory_order_relaxed); }

private:
    void updateToneFilters(int m, double t) noexcept
    {
        cachedModel = m;
        cachedTone  = static_cast<float>(t);
        if (m == 0)
        {
            preShape.makePeak(sampleRate, 60.0, 0.9, 0.85);
            postLow.makePeak(sampleRate, 230.0, 0.8, -1.1 * t);
            postHigh.makeHighShelf(sampleRate, 7800.0, 0.65, 3.2 * t + 0.6);
        }
        else if (m == 1)
        {
            preShape.makePeak(sampleRate, 310.0, 0.75, 1.2);
            postLow.makeLowShelf(sampleRate, 250.0, 0.65, -1.4 * t + 0.5);
            postHigh.makeHighShelf(sampleRate, 6200.0, 0.60, 2.8 * t - 0.3);
        }
        else if (m == 2)
        {
            preShape.makeLowShelf(sampleRate, 140.0, 0.60, 0.65);
            postLow.makePeak(sampleRate, 420.0, 0.85, -0.8 * t);
            postHigh.makeHighShelf(sampleRate, 10500.0, 0.58, 3.5 * t + 0.9);
        }
        else
        {
            preShape.makePeak(sampleRate, 1800.0, 0.85, 0.95);
            postLow.makePeak(sampleRate, 110.0, 1.0, 0.7 - 0.8 * t);
            postHigh.makePeak(sampleRate, 4500.0, 0.80, 2.6 * t + 0.5);
        }
    }

    double sampleRate = 48000.0;
    float smoothCoeff = 0.995f;
    float toneSmoothCoeff = 0.996f;
    float smoothedDrive = 1.0f;
    float smoothedTrim = 1.0f;
    float smoothedTone = 0.2f;
    float lastDriveForComp = 1.0f;
    float lastInvComp = 1.0f;
    int cachedModel = -1;
    float cachedTone = -999.0f;
    int coeffTick = 0;

    voxdsp::BiquadFilter preShape, postLow, postHigh;
    voxdsp::DCBlocker dcBlocker;
    std::atomic<float> meterSat { 0.0f };
    std::atomic<float> meterInputPeakDb { -96.0f };
    std::atomic<float> meterOutputPeakDb { -96.0f };
    std::atomic<bool> meterClipped { false };
};

} // namespace apexdsp
