#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>
#include <algorithm>

namespace apexdsp
{

// Syrup-inspired "Auto-Vocal-Analyze" Engine:
// Listens to ~2.8 seconds of incoming vocal audio, measures active vocal RMS, noise floor,
// mud energy (200-320 Hz), boxy energy (450-600 Hz), and sibilance energy (6-10 kHz),
// then computes tailored parameter sweet spots for Input Gain, Gate, Pro-EQ, De-Esser & Compressors!
class AutoVocalAnalyzer
{
public:
    struct SuggestedSettings
    {
        float inputGainDb = 0.0f;
        float gateThreshDb = -46.0f;
        float mudCutDb = -2.5f;
        float boxDynRangeDb = -4.0f;
        float deEssThreshDb = -23.0f;
        float fetInputDb = 21.0f;
        float slowPeakRed = 4.8f;
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        mudBp.makeBandPass(sampleRate, 250.0, 1.4);
        boxBp.makeBandPass(sampleRate, 500.0, 2.0);
        sibBp.makeBandPass(sampleRate, 7200.0, 1.5);
        reset();
    }

    void reset() noexcept
    {
        analyzing.store(false, std::memory_order_relaxed);
        resultReady.store(false, std::memory_order_relaxed);
        progress.store(0.0f, std::memory_order_relaxed);
        samplesCollected = 0;
        activeSumSq = 0.0;
        mudSumSq = 0.0;
        boxSumSq = 0.0;
        sibSumSq = 0.0;
        activeCount = 0;
        minBlockRmsDb = 0.0f;
        mudBp.reset();
        boxBp.reset();
        sibBp.reset();
    }

    void startAnalysis() noexcept
    {
        samplesCollected = 0;
        activeSumSq = 0.0;
        mudSumSq = 0.0;
        boxSumSq = 0.0;
        sibSumSq = 0.0;
        activeCount = 0;
        minBlockRmsDb = -30.0f;
        mudBp.reset();
        boxBp.reset();
        sibBp.reset();
        resultReady.store(false, std::memory_order_relaxed);
        progress.store(0.01f, std::memory_order_relaxed);
        analyzing.store(true, std::memory_order_release);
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
        if (!analyzing.load(std::memory_order_acquire) || ch0 == nullptr || numSamples <= 0)
            return;

        const int targetSamples = static_cast<int>(sampleRate * 2.6); // ~2.6 sec capture window
        double blockSq = 0.0;

        for (int i = 0; i < numSamples; ++i)
        {
            const float x = (ch1 != nullptr) ? 0.5f * (ch0[i] + ch1[i]) : ch0[i];
            const double x2 = static_cast<double>(x) * static_cast<double>(x);
            blockSq += x2;

            const float m = mudBp.processSample(0, x);
            const float b = boxBp.processSample(0, x);
            const float s = sibBp.processSample(0, x);

            // Count active vocal frames above -52 dBFS so pauses don't skew vocal level!
            if (std::abs(x) > 0.0025f)
            {
                activeSumSq += x2;
                mudSumSq += static_cast<double>(m) * m;
                boxSumSq += static_cast<double>(b) * b;
                sibSumSq += static_cast<double>(s) * s;
                ++activeCount;
            }
        }

        const float blockRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(blockSq / numSamples)));
        if (blockRmsDb > -85.0f)
            minBlockRmsDb = std::min(minBlockRmsDb, blockRmsDb);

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
    void finalizeSettings() noexcept
    {
        SuggestedSettings res;
        if (activeCount < 256)
        {
            // Almost silent input -> keep safe studio defaults
            latestResult = res;
            return;
        }

        const float voxRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(activeSumSq / activeCount)));
        const float mudRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(mudSumSq / activeCount)));
        const float boxRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(boxSumSq / activeCount)));
        const float sibRmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(sibSumSq / activeCount)));

        // Target -18.5 dBFS RMS analog sweet spot into Preamp & 1176!
        res.inputGainDb = std::clamp(-18.5f - voxRmsDb, -18.0f, 18.0f);

        // Noise gate threshold safely above quietest block floor, below active vocal
        const float calibratedFloor = minBlockRmsDb + res.inputGainDb;
        res.gateThreshDb = std::clamp(calibratedFloor + 6.5f, -62.0f, -32.0f);

        // Spectral ratios relative to broadband vocal RMS
        const float mudRelDb = mudRmsDb - voxRmsDb; // Typically -12..-5 dB
        res.mudCutDb = -std::clamp((mudRelDb + 13.0f) * 0.45f, 1.5f, 5.5f);

        const float boxRelDb = boxRmsDb - voxRmsDb;
        res.boxDynRangeDb = -std::clamp((boxRelDb + 15.0f) * 0.50f, 2.5f, 6.5f);

        const float sibRelDb = sibRmsDb - voxRmsDb;
        res.deEssThreshDb = std::clamp(-18.5f + sibRelDb + 3.0f, -32.0f, -15.0f);

        // Calibrated 1176 & Slow Opto/Vari-Mu sweet spots (~3-5 dB on 1176, ~2-3 dB on Slow Comp)
        res.fetInputDb = 21.5f;
        res.slowPeakRed = 4.8f;

        latestResult = res;
    }

    double sampleRate = 48000.0;
    int samplesCollected = 0;
    double activeSumSq = 0.0, mudSumSq = 0.0, boxSumSq = 0.0, sibSumSq = 0.0;
    int activeCount = 0;
    float minBlockRmsDb = -30.0f;

    voxdsp::BiquadFilter mudBp, boxBp, sibBp;
    SuggestedSettings latestResult;

    std::atomic<bool> analyzing { false };
    std::atomic<bool> resultReady { false };
    std::atomic<float> progress { 0.0f };
};

} // namespace apexdsp
