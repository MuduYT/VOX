#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>
#include <algorithm>
#include <cmath>

namespace apexdsp
{

// Smart "Auto-Vocal-Analyze" Engine (Lock-Free & Real-Time Safe):
// Listens to ~2.6 seconds of incoming vocal audio on the audio thread, validates that genuine
// vocal energy (150-3400 Hz core band, sufficient active duration & level) is present, measures
// RMS, crest factor, noise floor, mud (200-320 Hz), boxiness (450-600 Hz) & sibilance (6-10 kHz),
// and produces safe, reproducible calibration settings (or flags invalid/silent input without overwriting!).
class AutoVocalAnalyzer
{
public:
    struct SuggestedSettings
    {
        bool  valid         = false;  // false if silence, pure hiss, or sub-rumble -> caller keeps safe state!
        float detectedRmsDb = -96.0f;
        float crestDb       = 0.0f;

        float inputGainDb   = 0.0f;
        float gateThreshDb  = -46.0f;
        float mudCutDb      = -2.5f;
        float boxDynRangeDb = -4.0f;
        float deEssThreshDb = -23.0f;
        float fetInputDb    = 21.0f;
        float slowPeakRed   = 4.8f;
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        mudBp.makeBandPass(sampleRate, 250.0, 1.4);
        boxBp.makeBandPass(sampleRate, 500.0, 2.0);
        sibBp.makeBandPass(sampleRate, 7200.0, 1.5);
        coreHp.makeHighPass(sampleRate, 145.0, 0.707);
        coreLp.makeLowPass(sampleRate, 3500.0, 0.707);
        resetAudioState();
        startRequested.store(false, std::memory_order_relaxed);
        analyzing.store(false, std::memory_order_relaxed);
        resultReady.store(false, std::memory_order_relaxed);
        progress.store(0.0f, std::memory_order_relaxed);
    }

    void reset() noexcept
    {
        startRequested.store(false, std::memory_order_relaxed);
        analyzing.store(false, std::memory_order_relaxed);
        resultReady.store(false, std::memory_order_relaxed);
        progress.store(0.0f, std::memory_order_relaxed);
        resetAudioState();
    }

    void startAnalysis() noexcept
    {
        resultReady.store(false, std::memory_order_relaxed);
        progress.store(0.01f, std::memory_order_relaxed);
        analyzing.store(true, std::memory_order_relaxed);
        startRequested.store(true, std::memory_order_release);
    }

    bool isAnalyzing() const noexcept { return analyzing.load(std::memory_order_relaxed); }
    float getProgress() const noexcept { return progress.load(std::memory_order_relaxed); }

    bool popCompletedSettings(SuggestedSettings& out) noexcept
    {
        if (!resultReady.exchange(false, std::memory_order_acq_rel))
            return false;
        out = latestResult;
        return true;
    }

    void feedInputBlock(const float* ch0, const float* ch1, int numSamples) noexcept
    {
        if (startRequested.exchange(false, std::memory_order_acq_rel))
        {
            resetAudioState();
            analyzing.store(true, std::memory_order_release);
        }

        if (!analyzing.load(std::memory_order_acquire) || ch0 == nullptr || numSamples <= 0)
            return;

        const int targetSamples = static_cast<int>(sampleRate * 2.6);
        double blockSq = 0.0;

        for (int i = 0; i < numSamples; ++i)
        {
            const float x = (ch1 != nullptr) ? 0.5f * (ch0[i] + ch1[i]) : ch0[i];
            const float ax = std::abs(x);
            const double x2 = static_cast<double>(x) * static_cast<double>(x);
            blockSq += x2;

            const float m = mudBp.processSample(0, x);
            const float b = boxBp.processSample(0, x);
            const float s = sibBp.processSample(0, x);
            const float c = coreLp.processSample(0, coreHp.processSample(0, x));

            if (ax > 0.0022f)
            {
                activeSumSq += x2;
                mudSumSq    += static_cast<double>(m) * m;
                boxSumSq    += static_cast<double>(b) * b;
                sibSumSq    += static_cast<double>(s) * s;
                coreSumSq   += static_cast<double>(c) * c;
                peakAbs      = std::max(peakAbs, ax);
                ++activeCount;
            }
        }

        const float blockRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(blockSq / numSamples)));
        if (blockRmsDb > -85.0f && blockRmsDb < -28.0f)
        {
            minBlockRmsDb = std::min(minBlockRmsDb, blockRmsDb);
            hasQuietBlock = true;
        }

        samplesCollected += numSamples;
        progress.store(std::clamp(static_cast<float>(samplesCollected) / std::max(1, targetSamples), 0.0f, 1.0f),
                       std::memory_order_relaxed);

        if (samplesCollected >= targetSamples)
        {
            finalizeSettings();
            analyzing.store(false, std::memory_order_release);
            progress.store(0.0f, std::memory_order_relaxed);
            resultReady.store(true, std::memory_order_release);
        }
    }

private:
    void resetAudioState() noexcept
    {
        samplesCollected = 0;
        activeSumSq = 0.0;
        mudSumSq = 0.0;
        boxSumSq = 0.0;
        sibSumSq = 0.0;
        coreSumSq = 0.0;
        peakAbs = 0.0f;
        activeCount = 0;
        minBlockRmsDb = 0.0f;
        hasQuietBlock = false;
        mudBp.reset();
        boxBp.reset();
        sibBp.reset();
        coreHp.reset();
        coreLp.reset();
    }

    void finalizeSettings() noexcept
    {
        SuggestedSettings res;
        const int minRequiredActive = std::max(256, static_cast<int>(sampleRate * 0.16));
        if (activeCount < minRequiredActive)
        {
            res.valid = false;
            latestResult = res;
            return;
        }

        const float voxRmsDb  = voxdsp::linToDbF(static_cast<float>(std::sqrt(activeSumSq / activeCount)));
        const float coreRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(coreSumSq / activeCount)));

        // Reject silence, sub-rumble-only, or pure ultrasonic hiss without vocal core energy
        if (voxRmsDb < -54.0f || coreRmsDb < (voxRmsDb - 14.5f))
        {
            res.valid = false;
            res.detectedRmsDb = voxRmsDb;
            latestResult = res;
            return;
        }

        const float mudRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(mudSumSq / activeCount)));
        const float boxRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(boxSumSq / activeCount)));
        const float sibRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(sibSumSq / activeCount)));
        const float peakDb   = voxdsp::linToDbF(peakAbs);
        const float crestDb  = std::clamp(peakDb - voxRmsDb, 3.0f, 24.0f);

        res.valid         = true;
        res.detectedRmsDb = voxRmsDb;
        res.crestDb       = crestDb;

        res.inputGainDb = std::clamp(-18.5f - voxRmsDb, -18.0f, 18.0f);

        if (hasQuietBlock)
        {
            const float calibratedFloor = minBlockRmsDb + res.inputGainDb;
            res.gateThreshDb = std::clamp(calibratedFloor + 6.5f, -62.0f, -32.0f);
        }
        else
        {
            res.gateThreshDb = -46.0f;
        }

        const float mudRelDb = mudRmsDb - voxRmsDb;
        res.mudCutDb = -std::clamp((mudRelDb + 13.0f) * 0.45f, 1.5f, 5.5f);

        const float boxRelDb = boxRmsDb - voxRmsDb;
        res.boxDynRangeDb = -std::clamp((boxRelDb + 15.0f) * 0.50f, 2.5f, 6.5f);

        const float sibRelDb = sibRmsDb - voxRmsDb;
        res.deEssThreshDb = std::clamp(-18.5f + sibRelDb + 3.0f, -32.0f, -15.0f);

        // Crest-aware compressor sweet spots: punchy/rap transients push fast FET slightly harder;
        // sustained sung notes lean gently into smooth optical leveling.
        const float crestNorm = std::clamp((crestDb - 6.0f) / 10.0f, 0.0f, 1.0f);
        res.fetInputDb  = 20.5f + 2.6f * crestNorm;
        res.slowPeakRed = 5.2f  - 0.8f * crestNorm;

        latestResult = res;
    }

    double sampleRate = 48000.0;
    int samplesCollected = 0;
    int activeCount = 0;
    double activeSumSq = 0.0, mudSumSq = 0.0, boxSumSq = 0.0, sibSumSq = 0.0, coreSumSq = 0.0;
    float peakAbs = 0.0f;
    float minBlockRmsDb = 0.0f;
    bool hasQuietBlock = false;

    voxdsp::BiquadFilter mudBp, boxBp, sibBp, coreHp, coreLp;
    SuggestedSettings latestResult;

    std::atomic<bool> startRequested { false };
    std::atomic<bool> analyzing { false };
    std::atomic<bool> resultReady { false };
    std::atomic<float> progress { 0.0f };
};

} // namespace apexdsp
