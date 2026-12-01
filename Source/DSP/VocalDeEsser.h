#pragma once
#include "BiquadFilter.h"
#include <atomic>
#include <vector>
#include <algorithm>
#include <cmath>

namespace voxdsp
{

// Mastering-Grade Vocal De-Esser (FabFilter Pro-DS / Weiss DS1-MK3 inspired):
// - ZERO biquad coefficient zipper noise:
//     * Bell Mode (filterShape == 0): Parallel Constant-Q Bandpass Subtraction -> y = x - (1 - g) * BP(x)
//       Exact 0 deg phase at center frequency, 100% transparent away from freqHz, sample-accurate gain!
//     * High-Shelf Split-Band Mode (filterShape == 1): 4th-Order Linkwitz-Riley (LR4) Crossover
//       LP4(x) + g * HP4(x) sums to 100% flat 0.00 dB all-pass at 0 dB GR, silky attenuation above freqHz!
// - 4th-order (24 dB/oct) Sibilance Sidechain Detector + Vowel Body Reference (120-2600 Hz):
//     * Discriminates true unvoiced sibilants ("S", "Z", "Sh", "Ts") from bright sung vowels ("ee", "ay")
//     * Zero lisp on vowels; catches both whispered and belted "S" sounds accurately!
// - Sample-rate-invariant attack, micro-hold (prevents chatter), adaptive release & optional 1.0 ms Lookahead!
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

        // 1.0 ms lookahead in Mixing/Oversampled mode; 0 samples in Zero-Latency Tracking mode!
        lookaheadSamples = enableLookahead ? std::clamp(static_cast<int>(std::round(0.0010 * sampleRate)), 0, 512) : 0;
        const int bufLen = std::max(16, lookaheadSamples + 8);
        delayBuf[0].assign(static_cast<size_t>(bufLen), 0.0f);
        delayBuf[1].assign(static_cast<size_t>(bufLen), 0.0f);
        delaySize = bufLen;

        // Sample-rate-invariant ballistics (identical feel at 44.1k, 48k, 96k, 192k, 384k!)
        const double attSec  = gentleMode ? 0.00055 : 0.00030;
        const double relFast = gentleMode ? 0.0360  : 0.0280;
        const double relSlow = gentleMode ? 0.0950  : 0.0750;
        const double bodyRel = 0.0550;
        const double gainSmoothSec = 0.00065; // 0.65 ms zipper-free gain smoother

        attCoeff        = static_cast<float>(std::exp(-1.0 / std::max(1.0, attSec * sampleRate)));
        relFastCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, relFast * sampleRate)));
        relSlowCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, relSlow * sampleRate)));
        bodyAttCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, 0.004 * sampleRate)));
        bodyRelCoeff    = static_cast<float>(std::exp(-1.0 / std::max(1.0, bodyRel * sampleRate)));
        gainSmoothCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, gainSmoothSec * sampleRate)));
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
        std::fill(delayBuf[0].begin(), delayBuf[0].end(), 0.0f);
        std::fill(delayBuf[1].begin(), delayBuf[1].end(), 0.0f);
        delayWritePos = 0;

        sibEnv = 0.0f;
        bodyEnv = 0.0f;
        grEnvDb = 0.0f;
        slowGrMemDb = 0.0f;
        smoothedGainLin = 1.0f;
        holdCounter = 0;
        lastFreqHz = -1.0f;
        meterGrDb.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (numChannels <= 0 || numSamples <= 0)
            return;

        const int chCount = std::min(numChannels, 2);

        if (p.bypass)
        {
            // Keep lookahead alignment seamless when bypassed!
            if (lookaheadSamples > 0)
            {
                for (int i = 0; i < numSamples; ++i)
                {
                    const int rPos = (delayWritePos - lookaheadSamples + delaySize) % delaySize;
                    for (int ch = 0; ch < chCount; ++ch)
                    {
                        delayBuf[ch][static_cast<size_t>(delayWritePos)] = channels[ch][i];
                        channels[ch][i] = delayBuf[ch][static_cast<size_t>(rPos)];
                    }
                    delayWritePos = (delayWritePos + 1) % delaySize;
                }
            }
            smoothedGainLin = 1.0f;
            grEnvDb = 0.0f;
            meterGrDb.store(0.0f, std::memory_order_relaxed);
            return;
        }

        // Update frequency-dependent filters ONLY when freqHz actually changes (zero per-sample jitter!)
        const float clampedFreq = std::clamp(p.freqHz, 3000.0f, static_cast<float>(sampleRate * 0.42));
        if (std::abs(clampedFreq - lastFreqHz) > 0.5f)
        {
            lastFreqHz = clampedFreq;

            // 4th-order cascaded sibilance sidechain bandpass (24 dB/oct selectivity!)
            const double scQ = gentleMode ? 1.55 : 1.35;
            scBp1.makeBandPass(sampleRate, clampedFreq, scQ);
            scBp2.makeBandPass(sampleRate, clampedFreq, scQ);

            // Focused Bell subtraction filter (exact unity gain & 0 deg phase at clampedFreq!)
            bellBp.makeBandPass(sampleRate, clampedFreq, gentleMode ? 1.95 : 1.65);

            // 4th-Order Linkwitz-Riley (LR4 = two cascaded Q=0.7071 Butterworth stages)
            // Crossover set slightly below center freq so the entire sibilant band sits cleanly in HP4!
            const double xoverFreq = std::clamp(static_cast<double>(clampedFreq) * 0.78, 2200.0, sampleRate * 0.40);
            lrLp1.makeLowPass(sampleRate, xoverFreq, 0.70710678);
            lrLp2.makeLowPass(sampleRate, xoverFreq, 0.70710678);
            lrHp1.makeHighPass(sampleRate, xoverFreq, 0.70710678);
            lrHp2.makeHighPass(sampleRate, xoverFreq, 0.70710678);
        }

        const bool splitShelfMode = (p.filterShape == 1);
        const float maxRange = std::clamp(p.maxRangeDb, 0.0f, 16.0f);
        const float ratioSlope = gentleMode ? 0.65f : 0.86f;
        float maxGrBlock = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            // 1. Feed un-delayed audio into 4th-order Sibilance & Vowel-Body Sidechain Detectors!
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

            // 2. Smooth Sidechain Envelopes
            if (sibPeak > sibEnv)
                sibEnv = attCoeff * sibEnv + (1.0f - attCoeff) * sibPeak;
            else
                sibEnv = relFastCoeff * sibEnv + (1.0f - relFastCoeff) * sibPeak;

            if (bodyPeak > bodyEnv)
                bodyEnv = bodyAttCoeff * bodyEnv + (1.0f - bodyAttCoeff) * bodyPeak;
            else
                bodyEnv = bodyRelCoeff * bodyEnv + (1.0f - bodyRelCoeff) * bodyPeak;

            // 3. Spectral Sibilance Classifier (Protects Open Vowels, Catches Quiet & Loud "S/Sh/Ts"!)
            float desiredGrDb = 0.0f;
            if (maxRange > 0.01f && sibEnv > 1.0e-6f)
            {
                const float sibDb  = linToDbF(sibEnv);
                const float bodyDb = linToDbF(bodyEnv);

                // Spectral ratio: true sibilants ("S/Sh") have strong HF relative to 120-2400 Hz vowel body;
                // open vowels ("ah/ee") have bodyDb >> sibDb by 12-25 dB!
                const float sibToBodyDb = sibDb - bodyDb;
                // Vowel protection gate: smoothly attenuates trigger when vowel body dominates by >16 dB
                const float vowelGuard = std::clamp((sibToBodyDb + 17.5f) / 9.5f, 0.0f, 1.0f);
                // Relative dominance boost helps catch quiet whispered sibilants naturally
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

            // 4. Micro-Hold + Adaptive Dual-Stage Release (prevents flutter on long "Sssss" tails!)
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

            slowGrMemDb = 0.9992f * slowGrMemDb + 0.0008f * grEnvDb;

            const float targetGainLin = dbToLinF(-std::max(0.0f, grEnvDb));
            smoothedGainLin = gainSmoothCoeff * smoothedGainLin + (1.0f - gainSmoothCoeff) * targetGainLin;
            maxGrBlock = std::max(maxGrBlock, grEnvDb);

            // 5. Lookahead Delay Alignment on Audio Path
            float aligned[2] = { channels[0][i], (chCount > 1) ? channels[1][i] : 0.0f };
            if (lookaheadSamples > 0)
            {
                const int rPos = (delayWritePos - lookaheadSamples + delaySize) % delaySize;
                for (int ch = 0; ch < chCount; ++ch)
                {
                    delayBuf[ch][static_cast<size_t>(delayWritePos)] = aligned[ch];
                    aligned[ch] = delayBuf[ch][static_cast<size_t>(rPos)];
                }
                delayWritePos = (delayWritePos + 1) % delaySize;
            }

            if (p.listenSolo)
            {
                for (int ch = 0; ch < chCount; ++ch)
                    channels[ch][i] = soloOut[ch] * 1.8f;
                continue;
            }

            // 6. Zero-Zipper Phase-Coherent Gain Application!
            for (int ch = 0; ch < chCount; ++ch)
            {
                const float x = aligned[ch];
                if (splitShelfMode)
                {
                    // LR4 Split-Band High-Shelf: LP4(x) + HP4(x) is 100% flat all-pass at g = 1.0!
                    float lo = lrLp1.processSample(ch, x);
                    lo = lrLp2.processSample(ch, lo);
                    float hi = lrHp1.processSample(ch, x);
                    hi = lrHp2.processSample(ch, hi);
                    channels[ch][i] = lo + hi * smoothedGainLin;
                }
                else
                {
                    // Constant-Q Focused Bell Subtraction: y = x - (1 - g) * BP(x)
                    const float bp = bellBp.processSample(ch, x);
                    channels[ch][i] = x - (1.0f - smoothedGainLin) * bp;
                }
            }
        }

        meterGrDb.store(maxGrBlock, std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept
    {
        return meterGrDb.load(std::memory_order_relaxed);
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

    float sibEnv = 0.0f;
    float bodyEnv = 0.0f;
    float grEnvDb = 0.0f;
    float slowGrMemDb = 0.0f;
    float smoothedGainLin = 1.0f;
    float lastFreqHz = -1.0f;

    std::array<std::vector<float>, 2> delayBuf;

    BiquadFilter scBp1, scBp2;
    BiquadFilter scBodyLp, scBodyHp;
    BiquadFilter bellBp;
    BiquadFilter lrLp1, lrLp2, lrHp1, lrHp2;

    std::atomic<float> meterGrDb { 0.0f };
};

} // namespace voxdsp
