#pragma once
#include "BiquadFilter.h"
#include <atomic>
#include <vector>
#include <algorithm>
#include <cmath>

namespace voxdsp
{

// Mastering-Grade Vocal De-Esser:
// - ZERO biquad coefficient zipper noise:
//     * Bell Mode (filterShape == 0): Parallel Constant-Q Bandpass Subtraction -> y = x - (1 - g) * BP(x)
//     * High-Shelf Split-Band Mode (filterShape == 1): 4th-Order Linkwitz-Riley (LR4) Crossover
// - 4th-order (24 dB/oct) Sibilance Sidechain Detector + Vowel Body Reference (120-2400 Hz)
// - True sample-rate-invariant ballistics (including slow release memory!) & lookahead-aligned S-Listen!
class VocalDeEsser
{
public:
    struct Params
    {
        bool bypass = false;
        float freqHz = 6800.0f;     // 4000..14000 Hz
        float thresholdDb = -24.0f; // -48..0 dB
        float maxRangeDb = 6.0f;    // 0..14 dB maximum attenuation
        int filterShape = 0;        // 0 = Focused Constant-Q Bell, 1 = LR4 Split-Band High-Shelf
        bool listenSolo = false;    // Solo the isolated sibilance band for surgical tuning
    };

    void prepare(double newSampleRate, bool isGentlePreStage, bool enableLookahead = false) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        gentleMode = isGentlePreStage;

        lookaheadSamples = enableLookahead ? std::clamp(static_cast<int>(std::round(0.0010 * sampleRate)), 0, kMaxLookahead) : 0;
        delaySize = kBufLen;

        const double attSec  = gentleMode ? 0.00055 : 0.00030;
        const double relFast = gentleMode ? 0.0360  : 0.0280;
        const double relSlow = gentleMode ? 0.0950  : 0.0750;
        const double bodyRel = 0.0550;
        const double gainSmoothSec = 0.00065;
        const double slowMemSec = 0.0260; // SR-invariant slow sibilance memory (~26 ms)

        attCoeff        = static_cast<float>(std::exp(-1.0 / std::max(1.0, attSec * sampleRate)));
        relFastCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, relFast * sampleRate)));
        relSlowCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, relSlow * sampleRate)));
        bodyAttCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, 0.004 * sampleRate)));
        bodyRelCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, bodyRel * sampleRate)));
        gainSmoothCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, gainSmoothSec * sampleRate)));
        slowMemCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, slowMemSec * sampleRate)));
        holdMaxSamples  = static_cast<int>(std::round((gentleMode ? 0.006 : 0.009) * sampleRate));

        scBodyLp.makeLowPass(sampleRate, 2400.0, 0.7071);
        scBodyHp.makeHighPass(sampleRate, 120.0, 0.7071);

        reset();
    }

    int getLatencySamples() const noexcept { return lookaheadSamples; }

    void reset() noexcept
    {
        scBp1.reset(); scBp2.reset();
        scBodyLp.reset(); scBodyHp.reset();
        bellBp.reset();
        lrLp1.reset(); lrLp2.reset();
        lrHp1.reset(); lrHp2.reset();
        delayBuf[0].fill(0.0f);
        delayBuf[1].fill(0.0f);
        soloDelayBuf[0].fill(0.0f);
        soloDelayBuf[1].fill(0.0f);
        delayWritePos = 0;

        sibEnv = 0.0f;
        bodyEnv = 0.0f;
        grEnvDb = 0.0f;
        slowGrMemDb = 0.0f;
        smoothedGainLin = 1.0f;
        holdCounter = 0;
        lastFreqHz = -1.0f;
        lastShape = -1;
        meterGrDb.store(0.0f, std::memory_order_relaxed);
        meterSibilanceDb.store(-96.0f, std::memory_order_relaxed);
        meterBodyDb.store(-96.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (numChannels <= 0 || numSamples <= 0)
            return;

        const int chCount = std::min(numChannels, 2);

        if (p.bypass)
        {
            if (lookaheadSamples > 0)
            {
                for (int i = 0; i < numSamples; ++i)
                {
                    const int rPos = (delayWritePos - lookaheadSamples + delaySize) % delaySize;
                    for (int ch = 0; ch < chCount; ++ch)
                    {
                        delayBuf[ch][static_cast<size_t>(delayWritePos)] = channels[ch][i];
                        soloDelayBuf[ch][static_cast<size_t>(delayWritePos)] = 0.0f;
                        channels[ch][i] = delayBuf[ch][static_cast<size_t>(rPos)];
                    }
                    delayWritePos = (delayWritePos + 1) % delaySize;
                }
            }
            smoothedGainLin = 1.0f;
            grEnvDb = 0.0f;
            meterGrDb.store(0.0f, std::memory_order_relaxed);
            meterSibilanceDb.store(-96.0f, std::memory_order_relaxed);
            meterBodyDb.store(-96.0f, std::memory_order_relaxed);
            return;
        }

        const float clampedFreq = std::clamp(p.freqHz, 3000.0f, static_cast<float>(sampleRate * 0.42));
        if (std::abs(clampedFreq - lastFreqHz) > 0.5f)
        {
            lastFreqHz = clampedFreq;
            const double scQ = gentleMode ? 1.55 : 1.35;
            scBp1.makeBandPass(sampleRate, clampedFreq, scQ);
            scBp2.makeBandPass(sampleRate, clampedFreq, scQ);
            bellBp.makeBandPass(sampleRate, clampedFreq, gentleMode ? 1.95 : 1.65);

            const double xoverFreq = std::clamp(static_cast<double>(clampedFreq) * 0.78, 2200.0, sampleRate * 0.40);
            lrLp1.makeLowPass(sampleRate, xoverFreq, 0.70710678);
            lrLp2.makeLowPass(sampleRate, xoverFreq, 0.70710678);
            lrHp1.makeHighPass(sampleRate, xoverFreq, 0.70710678);
            lrHp2.makeHighPass(sampleRate, xoverFreq, 0.70710678);
        }

        const bool splitShelfMode = (p.filterShape == 1);
        if (lastShape != p.filterShape)
        {
            lastShape = p.filterShape;
            bellBp.reset();
            lrLp1.reset(); lrLp2.reset();
            lrHp1.reset(); lrHp2.reset();
        }

        const float maxRange = std::clamp(p.maxRangeDb, 0.0f, 16.0f);
        const float ratioSlope = gentleMode ? 0.65f : 0.86f;
        float maxGrBlock = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            float sibPeak = 0.0f;
            float bodyPeak = 0.0f;
            float soloOut[2] = { 0.0f, 0.0f };

            for (int ch = 0; ch < chCount; ++ch)
            {
                const float x = channels[ch][i];
                float sib = scBp1.processSample(ch, x);
                sib = scBp2.processSample(ch, sib);
                soloOut[ch] = sib;
                sibPeak = std::max(sibPeak, std::abs(sib));

                float body = scBodyHp.processSample(ch, x);
                body = scBodyLp.processSample(ch, body);
                bodyPeak = std::max(bodyPeak, std::abs(body));
            }

            if (sibPeak > sibEnv)
                sibEnv = attCoeff * sibEnv + (1.0f - attCoeff) * sibPeak;
            else
                sibEnv = relFastCoeff * sibEnv + (1.0f - relFastCoeff) * sibPeak;

            if (bodyPeak > bodyEnv)
                bodyEnv = bodyAttCoeff * bodyEnv + (1.0f - bodyAttCoeff) * bodyPeak;
            else
                bodyEnv = bodyRelCoeff * bodyEnv + (1.0f - bodyRelCoeff) * bodyPeak;

            float desiredGrDb = 0.0f;
            if (maxRange > 0.01f && sibEnv > 1.0e-6f)
            {
                const float sibDb  = linToDbF(sibEnv);
                const float bodyDb = linToDbF(bodyEnv);
                const float sibToBodyDb = sibDb - bodyDb;
                const float vowelGuard = std::clamp((sibToBodyDb + 17.5f) / 9.5f, 0.0f, 1.0f);
                const float relBoostDb = std::clamp((sibToBodyDb + 6.0f) * 0.35f, -3.5f, 6.5f);

                const float overDb = (sibDb + relBoostDb) - p.thresholdDb;
                if (overDb > -3.0f && vowelGuard > 0.01f)
                {
                    const float effOver = (overDb < 3.0f)
                        ? ((overDb + 3.0f) * (overDb + 3.0f) / 12.0f)
                        : overDb;
                    desiredGrDb = std::min(maxRange, effOver * ratioSlope * vowelGuard);
                }
            }

            if (desiredGrDb > grEnvDb)
            {
                grEnvDb = attCoeff * grEnvDb + (1.0f - attCoeff) * desiredGrDb;
                holdCounter = holdMaxSamples;
            }
            else if (holdCounter > 0)
            {
                --holdCounter;
            }
            else
            {
                const float prog = std::clamp(slowGrMemDb / 10.0f, 0.0f, 1.0f) * 0.45f;
                const float relC = relFastCoeff + prog * (relSlowCoeff - relFastCoeff);
                grEnvDb = relC * grEnvDb + (1.0f - relC) * desiredGrDb;
            }

            slowGrMemDb = slowMemCoeff * slowGrMemDb + (1.0f - slowMemCoeff) * grEnvDb;

            const float targetGainLin = dbToLinF(-std::max(0.0f, grEnvDb));
            smoothedGainLin = gainSmoothCoeff * smoothedGainLin + (1.0f - gainSmoothCoeff) * targetGainLin;
            maxGrBlock = std::max(maxGrBlock, grEnvDb);

            float aligned[2] = { channels[0][i], (chCount > 1) ? channels[1][i] : 0.0f };
            float alignedSolo[2] = { soloOut[0], soloOut[1] };
            if (lookaheadSamples > 0)
            {
                const int rPos = (delayWritePos - lookaheadSamples + delaySize) % delaySize;
                for (int ch = 0; ch < chCount; ++ch)
                {
                    delayBuf[ch][static_cast<size_t>(delayWritePos)] = aligned[ch];
                    soloDelayBuf[ch][static_cast<size_t>(delayWritePos)] = soloOut[ch];
                    aligned[ch] = delayBuf[ch][static_cast<size_t>(rPos)];
                    alignedSolo[ch] = soloDelayBuf[ch][static_cast<size_t>(rPos)];
                }
                delayWritePos = (delayWritePos + 1) % delaySize;
            }

            for (int ch = 0; ch < chCount; ++ch)
            {
                const float x = aligned[ch];
                float processed = x;
                if (splitShelfMode)
                {
                    float lo = lrLp1.processSample(ch, x);
                    lo = lrLp2.processSample(ch, lo);
                    float hi = lrHp1.processSample(ch, x);
                    hi = lrHp2.processSample(ch, hi);
                    processed = lo + hi * smoothedGainLin;
                }
                else
                {
                    const float bp = bellBp.processSample(ch, x);
                    processed = x - (1.0f - smoothedGainLin) * bp;
                }

                channels[ch][i] = p.listenSolo ? (alignedSolo[ch] * 1.8f) : processed;
            }
        }

        meterGrDb.store(maxGrBlock, std::memory_order_relaxed);
        meterSibilanceDb.store(linToDbF(sibEnv), std::memory_order_relaxed);
        meterBodyDb.store(linToDbF(bodyEnv), std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept
    {
        return meterGrDb.load(std::memory_order_relaxed);
    }

    float getSibilanceLevelDb() const noexcept
    {
        return meterSibilanceDb.load(std::memory_order_relaxed);
    }

    float getBodyLevelDb() const noexcept
    {
        return meterBodyDb.load(std::memory_order_relaxed);
    }

private:
    double sampleRate = 48000.0;
    bool gentleMode = true;
    int lookaheadSamples = 0;
    int delaySize = 16;
    int delayWritePos = 0;
    int holdMaxSamples = 256;
    int holdCounter = 0;

    float attCoeff = 0.95f;
    float relFastCoeff = 0.999f;
    float relSlowCoeff = 0.9995f;
    float bodyAttCoeff = 0.98f;
    float bodyRelCoeff = 0.999f;
    float gainSmoothCoeff = 0.95f;
    float slowMemCoeff = 0.9992f;

    float sibEnv = 0.0f;
    float bodyEnv = 0.0f;
    float grEnvDb = 0.0f;
    float slowGrMemDb = 0.0f;
    float smoothedGainLin = 1.0f;
    float lastFreqHz = -1.0f;
    int lastShape = -1;

    static constexpr int kMaxLookahead = 512;
    static constexpr int kBufLen       = 528;
    std::array<std::array<float, kBufLen>, 2> delayBuf {};
    std::array<std::array<float, kBufLen>, 2> soloDelayBuf {};

    BiquadFilter scBp1, scBp2;
    BiquadFilter scBodyLp, scBodyHp;
    BiquadFilter bellBp;
    BiquadFilter lrLp1, lrLp2, lrHp1, lrHp2;

    std::atomic<float> meterGrDb { 0.0f };
    std::atomic<float> meterSibilanceDb { -96.0f };
    std::atomic<float> meterBodyDb { -96.0f };
};

} // namespace voxdsp
