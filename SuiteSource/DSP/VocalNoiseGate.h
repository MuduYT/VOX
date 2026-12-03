#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>

namespace apexdsp
{

// Breath-safe Hysteresis Vocal Noise Gate
// Uses a vocal-focused sidechain bandpass (130 Hz - 6.5 kHz) so low rumble or mic stand thumps
// don't falsely open the gate, plus smooth Floor/Range dB so natural vocal breaths aren't chopped!
class VocalNoiseGate
{
public:
    struct Params
    {
        bool bypass = false;
        float thresholdDb = -46.0f; // -72..-10 dB
        float rangeDb = 28.0f;      // 0..60 dB max attenuation (20-30 dB = natural studio gate!)
        float attackMs = 1.5f;      // 0.2..25 ms
        float holdMs = 45.0f;       // 5..300 ms
        float releaseMs = 140.0f;   // 20..800 ms
        float hysteresisDb = 4.5f;  // Closes 4.5 dB below open threshold to prevent chatter
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        scHighPass.makeHighPass(sampleRate, 130.0, 0.707);
        scLowPass.makeLowPass(sampleRate, 6500.0, 0.707);
        detAttCoeff = static_cast<float>(std::exp(-1.0 / (0.0015 * sampleRate)));
        detRelCoeff = static_cast<float>(std::exp(-1.0 / (0.0350 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        scHighPass.reset();
        scLowPass.reset();
        detEnv = 0.0f;
        gateGainLin = 1.0f;
        holdSamplesRemaining = 0;
        isOpen = true;
        meterAttenDb.store(0.0f, std::memory_order_relaxed);
        meterInputDb.store(-96.0f, std::memory_order_relaxed);
        meterOpen.store(true, std::memory_order_relaxed);
        meterHolding.store(false, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || p.rangeDb <= 0.05f || numChannels <= 0 || numSamples <= 0)
        {
            gateGainLin = 1.0f;
            isOpen = true;
            holdSamplesRemaining = 0;
            meterAttenDb.store(0.0f, std::memory_order_relaxed);
            meterInputDb.store(-96.0f, std::memory_order_relaxed);
            meterOpen.store(true, std::memory_order_relaxed);
            meterHolding.store(false, std::memory_order_relaxed);
            return;
        }

        const float attCoeff = static_cast<float>(std::exp(-1.0 / (std::max(0.0002, p.attackMs * 0.001) * sampleRate)));
        const float relCoeff = static_cast<float>(std::exp(-1.0 / (std::max(0.0050, p.releaseMs * 0.001) * sampleRate)));
        const int holdSamples = static_cast<int>(p.holdMs * 0.001f * static_cast<float>(sampleRate));
        const float floorLin = voxdsp::dbToLinF(-std::clamp(p.rangeDb, 0.0f, 60.0f));
        const float openThreshDb = p.thresholdDb;
        const float closeThreshDb = p.thresholdDb - std::max(1.0f, p.hysteresisDb);

        const int chCount = std::min(numChannels, 2);
        float maxAttenDb = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            float scPeak = 0.0f;
            for (int ch = 0; ch < chCount; ++ch)
            {
                float sc = scHighPass.processSample(ch, channels[ch][i]);
                sc = scLowPass.processSample(ch, sc);
                scPeak = std::max(scPeak, std::abs(sc));
            }

            if (scPeak > detEnv)
                detEnv = detAttCoeff * detEnv + (1.0f - detAttCoeff) * scPeak;
            else
                detEnv = detRelCoeff * detEnv + (1.0f - detRelCoeff) * scPeak;

            const float envDb = voxdsp::linToDbF(detEnv);

            if (isOpen)
            {
                if (envDb >= closeThreshDb)
                {
                    holdSamplesRemaining = holdSamples;
                }
                else if (holdSamplesRemaining > 0)
                {
                    --holdSamplesRemaining;
                }
                else
                {
                    isOpen = false;
                }
            }
            else
            {
                if (envDb >= openThreshDb)
                {
                    isOpen = true;
                    holdSamplesRemaining = holdSamples;
                }
            }

            const float targetGain = isOpen ? 1.0f : floorLin;
            if (targetGain > gateGainLin)
                gateGainLin = attCoeff * gateGainLin + (1.0f - attCoeff) * targetGain;
            else
                gateGainLin = relCoeff * gateGainLin + (1.0f - relCoeff) * targetGain;

            const float attenDb = std::max(0.0f, -voxdsp::linToDbF(gateGainLin));
            maxAttenDb = std::max(maxAttenDb, attenDb);

            for (int ch = 0; ch < chCount; ++ch)
                channels[ch][i] *= gateGainLin;
        }

        const float lastEnvDb = voxdsp::linToDbF(detEnv);
        meterAttenDb.store(maxAttenDb, std::memory_order_relaxed);
        meterInputDb.store(lastEnvDb, std::memory_order_relaxed);
        meterOpen.store(isOpen, std::memory_order_relaxed);
        meterHolding.store(isOpen && lastEnvDb < closeThreshDb && holdSamplesRemaining > 0, std::memory_order_relaxed);
    }

    float getAttenuationDb() const noexcept
    {
        return meterAttenDb.load(std::memory_order_relaxed);
    }

    float getInputLevelDb() const noexcept
    {
        return meterInputDb.load(std::memory_order_relaxed);
    }

    bool isGateOpen() const noexcept
    {
        return meterOpen.load(std::memory_order_relaxed);
    }

    bool isGateHolding() const noexcept
    {
        return meterHolding.load(std::memory_order_relaxed);
    }

private:
    double sampleRate = 48000.0;
    float detAttCoeff = 0.99f;
    float detRelCoeff = 0.999f;
    float detEnv = 0.0f;
    float gateGainLin = 1.0f;
    int holdSamplesRemaining = 0;
    bool isOpen = true;

    voxdsp::BiquadFilter scHighPass;
    voxdsp::BiquadFilter scLowPass;
    std::atomic<float> meterAttenDb { 0.0f };
    std::atomic<float> meterInputDb { -96.0f };
    std::atomic<bool> meterOpen { true };
    std::atomic<bool> meterHolding { false };
};

} // namespace apexdsp
