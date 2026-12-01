#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>

namespace apexdsp
{

// 4-Circuit Vintage Vocal Preamp (Placed post-Gate & post-ProEQ so sub-rumble never muddies harmonics!)
// Models:
//   0 = Neve 1073 Class-A Transformer (Marinair iron punch, solid low-mids, inductor sheen)
//   1 = UA 610 Dual-Triode Tube (Velvet 2nd-order even harmonics, lush vocal body)
//   2 = Telefunken V76 German Tube (Open 3D hi-fi tube clarity, airy presence)
//   3 = API 512c Discrete 2520 Op-Amp (Fast punchy transient snap, forward upper-mids for Rap/Pop)
class MultiPreamp
{
public:
    struct Params
    {
        bool bypass = false;
        int model = 0;          // 0=1073, 1=610, 2=V76, 3=512c
        float driveDb = 6.0f;   // 0..24 dB
        float tone = 0.2f;      // -1.0 (Warm) .. +1.0 (Air/Silk)
        float trimDb = 0.0f;    // -12..+12 dB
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
        preShape.reset();
        postLow.reset();
        postHigh.reset();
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

        const int m = std::clamp(p.model, 0, 3);
        const double t = static_cast<double>(p.tone);

        if (m == 0) // 1073 Transformer
        {
            preShape.makePeak(sampleRate, 60.0, 0.9, 0.85);
            postLow.makePeak(sampleRate, 230.0, 0.8, -1.1 * t);
            postHigh.makeHighShelf(sampleRate, 7800.0, 0.65, 3.2 * t + 0.6);
        }
        else if (m == 1) // 610 Tube
        {
            preShape.makePeak(sampleRate, 310.0, 0.75, 1.2);
            postLow.makeLowShelf(sampleRate, 250.0, 0.65, -1.4 * t + 0.5);
            postHigh.makeHighShelf(sampleRate, 6200.0, 0.60, 2.8 * t - 0.3);
        }
        else if (m == 2) // V76 German Tube
        {
            preShape.makeLowShelf(sampleRate, 140.0, 0.60, 0.65);
            postLow.makePeak(sampleRate, 420.0, 0.85, -0.8 * t);
            postHigh.makeHighShelf(sampleRate, 10500.0, 0.58, 3.5 * t + 0.9);
        }
        else // API 512c 2520 Op-Amp
        {
            preShape.makePeak(sampleRate, 1800.0, 0.85, 0.95);
            postLow.makePeak(sampleRate, 110.0, 1.0, 0.7 - 0.8 * t);
            postHigh.makePeak(sampleRate, 4500.0, 0.80, 2.6 * t + 0.5);
        }

        const float targetDrive = voxdsp::dbToLinF(p.driveDb);
        const float targetTrim  = voxdsp::dbToLinF(p.trimDb);
        const int chCount = std::min(numChannels, 2);
        float maxSat = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedDrive = smoothCoeff * smoothedDrive + (1.0f - smoothCoeff) * targetDrive;
            smoothedTrim  = smoothCoeff * smoothedTrim  + (1.0f - smoothCoeff) * targetTrim;
            const float invComp = 1.0f / std::max(0.75f, std::pow(smoothedDrive, 0.82f));

            for (int ch = 0; ch < chCount; ++ch)
            {
                const float x = preShape.processSample(ch, channels[ch][i]);
                const float d = x * smoothedDrive;
                float sat = d;

                if (m == 0) // 1073 Class-A + Marinair iron
                {
                    const float biased = d + 0.048f * d * d;
                    sat = std::tanh(biased) - 0.042f * (d * d) / (1.0f + std::abs(d));
                }
                else if (m == 1) // 610 Dual-Triode asymmetric
                {
                    sat = (d >= 0.0f) ? (std::tanh(1.14f * d) / 1.07f)
                                      : ((0.82f * d) / (1.0f + 0.72f * std::abs(0.82f * d)) * 1.12f);
                }
                else if (m == 2) // V76 High-headroom pentode/triode clarity
                {
                    const float soft = d / std::sqrt(1.0f + 0.55f * d * d);
                    sat = soft + 0.025f * d * d / (1.0f + d * d);
                }
                else // 512c Crisp discrete op-amp + output transformer punch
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
            }
        }

        meterSat.store(maxSat, std::memory_order_relaxed);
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

    voxdsp::BiquadFilter preShape, postLow, postHigh;
    voxdsp::DCBlocker dcBlocker;
    std::atomic<float> meterSat { 0.0f };
};

} // namespace apexdsp
