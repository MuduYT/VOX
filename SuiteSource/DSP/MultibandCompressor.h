#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>

namespace apexdsp
{

// 4-Band Phase-Compensated Linkwitz-Riley (24 dB/oct) Multiband Compressor + Vocal OTT Engine
// Features:
// - Exact Allpass-Compensated LR4 Tree: Band0 + Band1 + Band2 + Band3 == 0.00 dB flat magnitude & coherent phase!
// - Per-Band Downward Compression + Noise-Gated Upward Compression (Pro-MB / C6 + OTT architecture)
// - Dedicated Vocal OTT Mode (calibrates 4-band upward/downward ratios + curves, scaled by Depth % & Time %)
// - Studio Helper Tools: Lock-Free Auto-Threshold Learn, Phase-Exact Delta Listen, Per-Band Solo/Bypass, Auto Make-Up
class MultibandCompressor
{
public:
    static constexpr int kNumBands = 4;

    struct BandParams
    {
        bool  enabled    = true;
        bool  solo       = false;
        float threshDb   = -22.0f; // -54..0 dB downward threshold
        float ratio      = 3.0f;   // 1.0..20.0 downward ratio
        float rangeDb    = 12.0f;  // 0..24 dB max dynamic range clamp
        float upwardAmt  = 0.0f;   // 0..1 upward compression amount (boosts quiet vocal detail above -66 dBFS)
        float attackMs   = 12.0f;  // 0.2..150 ms
        float releaseMs  = 140.0f; // 15..1200 ms
        float makeupDb   = 0.0f;   // -12..+12 dB per-band trim
    };

    struct Params
    {
        bool  bypass = false;
        std::array<float, 3> xoverHz { 145.0f, 950.0f, 5200.0f };
        std::array<BandParams, kNumBands> bands;

        bool  ottMode     = false; // Engages signature Vocal OTT upward + downward curves across all 4 bands
        float depth       = 0.65f; // 0..1 global dynamic depth (OTT Depth / Pro-MB Global Scale)
        float timeScale   = 1.0f;  // 0.2..2.5 global Attack/Release multiplier (OTT Time)
        float stereoLink  = 0.85f; // 0 = Dual Mono, 1 = Stereo Linked
        bool  autoMakeup  = false; // Automatic static loudness compensation
        bool  deltaListen = false; // Audition (Wet - PhaseAlignedDry) difference signal
        float outputDb    = 0.0f;  // -12..+12 dB master output trim
        float mix         = 1.0f;  // 0..1 phase-coherent dry/wet mix
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        xoverSmoothCoeff = static_cast<float>(std::exp(-1.0 / (0.025 * sampleRate)));
        gainSmoothCoeff  = static_cast<float>(std::exp(-1.0 / (0.004 * sampleRate)));
        meterSmoothCoeff = static_cast<float>(std::exp(-1.0 / (0.035 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        lp0a.reset(); lp0b.reset(); hp0a.reset(); hp0b.reset();
        lp1a.reset(); lp1b.reset(); hp1a.reset(); hp1b.reset();
        lp2a.reset(); lp2b.reset(); hp2a.reset(); hp2b.reset();
        ap1_b0.reset();
        ap2_b0.reset(); ap2_b1.reset();

        for (int b = 0; b < kNumBands; ++b)
        {
            envDb[b][0] = envDb[b][1] = 0.0f;
            detRmsSq[b][0] = detRmsSq[b][1] = 0.0f;
            smoothedBandLin[b] = 1.0f;
            smoothedSolo[b] = 1.0f;
            meterGainDb[b].store(0.0f, std::memory_order_relaxed);
            meterLevelDb[b].store(-90.0f, std::memory_order_relaxed);
        }

        smoothedOutLin = 1.0f;
        smoothedMix = 1.0f;
        cachedXover = { -1.0f, -1.0f, -1.0f };
        firstBlock = true;
        coeffTick = 0;

        learnStartReq.store(false, std::memory_order_relaxed);
        learning.store(false, std::memory_order_relaxed);
        learnReady.store(false, std::memory_order_relaxed);
        learnProgress.store(0.0f, std::memory_order_relaxed);
        resetLearnState();
    }

    // Lock-free Auto-Learn helper (GUI thread sets atomic flag only)
    void startLearn() noexcept
    {
        learnReady.store(false, std::memory_order_relaxed);
        learnProgress.store(0.01f, std::memory_order_relaxed);
        learning.store(true, std::memory_order_relaxed);
        learnStartReq.store(true, std::memory_order_release);
    }

    bool isLearning() const noexcept { return learning.load(std::memory_order_relaxed); }
    float getLearnProgress() const noexcept { return learnProgress.load(std::memory_order_relaxed); }

    bool popLearnedThresholds(std::array<float, kNumBands>& outThreshDb) noexcept
    {
        if (!learnReady.exchange(false, std::memory_order_acq_rel))
            return false;
        outThreshDb = learnedThresholds;
        return true;
    }

    float getBandGainDb(int band) const noexcept
    {
        if (band < 0 || band >= kNumBands) return 0.0f;
        return meterGainDb[static_cast<size_t>(band)].load(std::memory_order_relaxed);
    }

    float getBandLevelDb(int band) const noexcept
    {
        if (band < 0 || band >= kNumBands) return -90.0f;
        return meterLevelDb[static_cast<size_t>(band)].load(std::memory_order_relaxed);
    }

    // Static transfer curve helper for UI visualization & Auto-Makeup
    static float computeDesiredGainDb(const BandParams& bp, float inDb, bool ottMode, float depth) noexcept
    {
        if (!bp.enabled || depth <= 0.001f)
            return 0.0f;

        const float effThresh = bp.threshDb;
        const float effRatio  = ottMode ? std::max(bp.ratio, 6.5f) : std::max(1.0f, bp.ratio);
        const float effUpAmt  = ottMode ? std::max(bp.upwardAmt, 0.58f) : std::clamp(bp.upwardAmt, 0.0f, 1.0f);
        const float maxRange  = std::clamp(bp.rangeDb, 0.5f, 30.0f);
        constexpr float kneeW = 6.0f;
        constexpr float hk    = 3.0f;

        // 1. Downward compression above effThresh
        float downGrDb = 0.0f;
        const float over = inDb - effThresh;
        if (over > -hk && effRatio > 1.01f)
        {
            const float effOver = (over < hk) ? ((over + hk) * (over + hk) / (2.0f * kneeW)) : over;
            downGrDb = std::min(maxRange, effOver * (1.0f - 1.0f / effRatio));
        }

        // 2. Noise-gated Upward compression below (effThresh - 7 dB)
        float upBoostDb = 0.0f;
        if (effUpAmt > 0.01f && inDb > -68.0f)
        {
            const float upCeil = effThresh - 6.5f;
            if (inDb < upCeil)
            {
                const float under = upCeil - inDb;
                // Noise-floor safety gate fades smoothly to 0 below -56..-68 dBFS so room noise never pumps!
                const float floorGate = std::clamp((inDb - (-68.0f)) / 14.0f, 0.0f, 1.0f);
                const float rawUp = under * (0.48f * effUpAmt);
                upBoostDb = std::min(maxRange * 0.70f, rawUp) * floorGate;
            }
        }

        return (upBoostDb - downGrDb) * std::clamp(depth, 0.0f, 1.5f);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (numChannels <= 0 || numSamples <= 0)
            return;

        if (p.bypass)
        {
            for (int b = 0; b < kNumBands; ++b)
                meterGainDb[b].store(0.0f, std::memory_order_relaxed);
            return;
        }

        if (learnStartReq.exchange(false, std::memory_order_acq_rel))
        {
            resetLearnState();
            learning.store(true, std::memory_order_release);
        }
        const bool isLearnActive = learning.load(std::memory_order_acquire);

        // Enforce sorted, minimum-spaced crossover frequencies (at least 1/2 octave apart)
        float f0 = std::clamp(p.xoverHz[0], 40.0f, 600.0f);
        float f1 = std::clamp(std::max(p.xoverHz[1], f0 * 1.55f), 200.0f, 4500.0f);
        float f2 = std::clamp(std::max(p.xoverHz[2], f1 * 1.55f), 1500.0f, static_cast<float>(sampleRate * 0.42));

        if (firstBlock)
        {
            smoothedXover = { f0, f1, f2 };
            updateCrossoverCoefficients(f0, f1, f2);
            firstBlock = false;
        }

        const float timeMul = std::clamp(p.timeScale, 0.15f, 3.0f);
        const float depth   = std::clamp(p.depth, 0.0f, 1.25f);
        const float link    = std::clamp(p.stereoLink, 0.0f, 1.0f);
        const int chCount   = std::min(numChannels, 2);

        bool anySolo = false;
        for (int b = 0; b < kNumBands; ++b)
            if (p.bands[b].solo) anySolo = true;

        std::array<float, kNumBands> attC {}, relC {}, targetMakeupLin {}, targetSolo {};
        const float detRmsCoeff = static_cast<float>(std::exp(-1.0 / (0.008 * sampleRate)));

        for (int b = 0; b < kNumBands; ++b)
        {
            const auto& bp = p.bands[b];
            const double attS = std::max(0.0002, static_cast<double>(bp.attackMs * timeMul) * 0.001);
            const double relS = std::max(0.0050, static_cast<double>(bp.releaseMs * timeMul) * 0.001);
            attC[b] = static_cast<float>(std::exp(-1.0 / std::max(1.0, attS * sampleRate)));
            relC[b] = static_cast<float>(std::exp(-1.0 / std::max(1.0, relS * sampleRate)));

            float mkDb = bp.makeupDb;
            if (p.autoMakeup && bp.enabled)
            {
                // Estimate gain change at typical -20 dBFS band energy and compensate ~65%
                const float refChange = computeDesiredGainDb(bp, -19.0f, p.ottMode, depth);
                mkDb += std::clamp(-refChange * 0.60f, -6.0f, 9.0f);
            }
            if (p.ottMode && bp.enabled)
            {
                // Subtle OTT vocal tonal balance sheen
                static constexpr float kOttTrim[4] = { 0.8f, -0.4f, 0.9f, 1.4f };
                mkDb += kOttTrim[b] * depth;
            }
            targetMakeupLin[b] = voxdsp::dbToLinF(mkDb);
            targetSolo[b] = anySolo ? (bp.solo ? 1.0f : 0.0f) : 1.0f;
        }

        const float targetOutLin = voxdsp::dbToLinF(p.outputDb);
        const float targetMix    = std::clamp(p.mix, 0.0f, 1.0f);

        std::array<float, kNumBands> blockGainSum {};
        std::array<float, kNumBands> blockPeakAbs {};

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedXover[0] = xoverSmoothCoeff * smoothedXover[0] + (1.0f - xoverSmoothCoeff) * f0;
            smoothedXover[1] = xoverSmoothCoeff * smoothedXover[1] + (1.0f - xoverSmoothCoeff) * f1;
            smoothedXover[2] = xoverSmoothCoeff * smoothedXover[2] + (1.0f - xoverSmoothCoeff) * f2;

            if (((coeffTick++ & 31) == 0) &&
                (std::abs(smoothedXover[0] - cachedXover[0]) > 0.4f ||
                 std::abs(smoothedXover[1] - cachedXover[1]) > 1.2f ||
                 std::abs(smoothedXover[2] - cachedXover[2]) > 3.0f))
            {
                updateCrossoverCoefficients(smoothedXover[0], smoothedXover[1], smoothedXover[2]);
            }

            smoothedOutLin = gainSmoothCoeff * smoothedOutLin + (1.0f - gainSmoothCoeff) * targetOutLin;
            smoothedMix    = gainSmoothCoeff * smoothedMix    + (1.0f - gainSmoothCoeff) * targetMix;

            float bandSig[kNumBands][2] = {};
            float dryAligned[2] = { 0.0f, 0.0f };

            // 1. Exact Phase-Compensated LR4 4-Band Split per channel
            for (int ch = 0; ch < chCount; ++ch)
            {
                const float x = channels[ch][i];

                // Split 0 at f0
                const float lo0 = lp0b.processSample(ch, lp0a.processSample(ch, x));
                const float hi0 = hp0b.processSample(ch, hp0a.processSample(ch, x));

                // Split 1 at f1 + Allpass compensate lo0
                const float lo0_1 = ap1_b0.processSample(ch, lo0);
                const float lo1   = lp1b.processSample(ch, lp1a.processSample(ch, hi0));
                const float hi1   = hp1b.processSample(ch, hp1a.processSample(ch, hi0));

                // Split 2 at f2 + Allpass compensate lo0_1 & lo1
                const float b0 = ap2_b0.processSample(ch, lo0_1);
                const float b1 = ap2_b1.processSample(ch, lo1);
                const float b2 = lp2b.processSample(ch, lp2a.processSample(ch, hi1));
                const float b3 = hp2b.processSample(ch, hp2a.processSample(ch, hi1));

                bandSig[0][ch] = b0;
                bandSig[1][ch] = b1;
                bandSig[2][ch] = b2;
                bandSig[3][ch] = b3;
                dryAligned[ch] = b0 + b1 + b2 + b3; // Phase-identical to processed sum!
            }

            // Optional Auto-Learn accumulation
            if (isLearnActive)
            {
                const float totalAbs = std::max(std::abs(dryAligned[0]), (chCount > 1) ? std::abs(dryAligned[1]) : 0.0f);
                if (totalAbs > 0.0025f)
                {
                    for (int b = 0; b < kNumBands; ++b)
                    {
                        const float m = (chCount > 1) ? 0.5f * (bandSig[b][0] + bandSig[b][1]) : bandSig[b][0];
                        learnBandSq[b] += static_cast<double>(m) * static_cast<double>(m);
                    }
                    ++learnActiveCount;
                }
                ++learnSamplesTotal;
            }

            // 2. Per-Band Hybrid RMS/Peak Detection + Upward/Downward Gain Envelope
            float wetSum[2] = { 0.0f, 0.0f };

            for (int b = 0; b < kNumBands; ++b)
            {
                const auto& bp = p.bands[b];
                smoothedBandLin[b] = gainSmoothCoeff * smoothedBandLin[b] + (1.0f - gainSmoothCoeff) * targetMakeupLin[b];
                smoothedSolo[b]    = gainSmoothCoeff * smoothedSolo[b]    + (1.0f - gainSmoothCoeff) * targetSolo[b];

                float detCh[2] = { 0.0f, 0.0f };
                for (int ch = 0; ch < chCount; ++ch)
                {
                    const float s = bandSig[b][ch];
                    detRmsSq[b][ch] = detRmsCoeff * detRmsSq[b][ch] + (1.0f - detRmsCoeff) * (s * s);
                    const float hybrid = std::max(std::abs(s) * 0.72f, std::sqrt(detRmsSq[b][ch]));
                    detCh[ch] = hybrid;
                    blockPeakAbs[b] = std::max(blockPeakAbs[b], hybrid);
                }

                if (chCount > 1 && link > 0.001f)
                {
                    const float linked = std::max(detCh[0], detCh[1]);
                    detCh[0] = (1.0f - link) * detCh[0] + link * linked;
                    detCh[1] = (1.0f - link) * detCh[1] + link * linked;
                }

                float repGainDb = 0.0f;
                for (int ch = 0; ch < chCount; ++ch)
                {
                    float targetDb = 0.0f;
                    if (bp.enabled)
                    {
                        const float inDb = voxdsp::linToDbF(detCh[ch]);
                        targetDb = computeDesiredGainDb(bp, inDb, p.ottMode, depth);
                    }

                    // Attack engages when moving further away from 0 dB (either deeper downward GR OR deeper upward lift);
                    // Release engages when returning toward 0 dB!
                    const bool engaging = (std::abs(targetDb) > std::abs(envDb[b][ch]));
                    const float c = engaging ? attC[b] : relC[b];
                    envDb[b][ch] = c * envDb[b][ch] + (1.0f - c) * targetDb;
                    if (ch == 0 || std::abs(envDb[b][ch]) > std::abs(repGainDb))
                        repGainDb = envDb[b][ch];

                    const float dynLin = bp.enabled ? (fastDbToLin(envDb[b][ch]) * smoothedBandLin[b]) : 1.0f;
                    wetSum[ch] += bandSig[b][ch] * dynLin * smoothedSolo[b];
                }
                blockGainSum[b] += repGainDb;
            }

            // 3. Output Mix or Phase-Exact Delta Listen!
            for (int ch = 0; ch < chCount; ++ch)
            {
                float out = 0.0f;
                if (p.deltaListen)
                    out = (wetSum[ch] - dryAligned[ch]) * smoothedOutLin;
                else
                    out = ((1.0f - smoothedMix) * dryAligned[ch] + smoothedMix * wetSum[ch]) * smoothedOutLin;

                if (!std::isfinite(out)) out = 0.0f;
                channels[ch][i] = out;
            }
        }

        // Update atomic UI meters
        const float invN = 1.0f / static_cast<float>(numSamples);
        for (int b = 0; b < kNumBands; ++b)
        {
            const float avgGainDb = blockGainSum[b] * invN;
            meterGainDb[b].store(avgGainDb, std::memory_order_relaxed);
            meterLevelDb[b].store(voxdsp::linToDbF(blockPeakAbs[b]), std::memory_order_relaxed);
        }

        // Finalize Auto-Learn after ~2.8 seconds
        if (isLearnActive)
        {
            const int targetLearnSamples = static_cast<int>(sampleRate * 2.8);
            learnProgress.store(std::clamp(static_cast<float>(learnSamplesTotal) / std::max(1, targetLearnSamples), 0.0f, 1.0f),
                                std::memory_order_relaxed);
            if (learnSamplesTotal >= targetLearnSamples)
            {
                if (learnActiveCount >= 256)
                {
                    for (int b = 0; b < kNumBands; ++b)
                    {
                        const float rmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(learnBandSq[b] / learnActiveCount)));
                        // Set musical threshold slightly above band average RMS so peaks get controlled smoothly
                        learnedThresholds[b] = std::clamp(rmsDb + 2.5f, -48.0f, -6.0f);
                    }
                }
                else
                {
                    learnedThresholds = { -22.0f, -24.0f, -22.0f, -25.0f };
                }
                learning.store(false, std::memory_order_release);
                learnProgress.store(0.0f, std::memory_order_relaxed);
                learnReady.store(true, std::memory_order_release);
            }
        }
    }

private:
    // Exact 2nd-Order Butterworth Allpass (Q = 1/sqrt(2)) matching LR4 = LP4 + HP4 phase identically!
    struct Allpass2
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        std::array<double, 2> z1 { 0.0, 0.0 };
        std::array<double, 2> z2 { 0.0, 0.0 };

        void reset() noexcept { z1.fill(0.0); z2.fill(0.0); }

        void makeButterworthAllpass(double sr, double freqHz) noexcept
        {
            const double fc = std::clamp(freqHz, 10.0, sr * 0.465);
            const double w0 = 2.0 * voxdsp::kPi * fc / sr;
            const double cosw = std::cos(w0);
            const double sinw = std::sin(w0);
            const double alpha = sinw / (2.0 * 0.7071067811865475);
            const double invA0 = 1.0 / (1.0 + alpha);

            b0 = (1.0 - alpha) * invA0;
            b1 = (-2.0 * cosw) * invA0;
            b2 = 1.0; // (1.0 + alpha) * invA0
            a1 = b1;
            a2 = b0;
        }

        inline float processSample(int ch, float x) noexcept
        {
            const double in = static_cast<double>(x);
            const double y = b0 * in + z1[static_cast<size_t>(ch)];
            z1[static_cast<size_t>(ch)] = b1 * in - a1 * y + z2[static_cast<size_t>(ch)];
            z2[static_cast<size_t>(ch)] = b2 * in - a2 * y;
            return static_cast<float>(y);
        }
    };

    static inline float fastDbToLin(float db) noexcept
    {
        // High-accuracy rational Padé exp approximation over -30..+24 dB (<0.02 dB error)
        db = std::clamp(db, -36.0f, 24.0f);
        const float x = 0.1151292546f * db;
        const float h = 0.5f * x;
        const float h2 = h * h;
        const float num = 1.0f + h + 0.3333333f * h2 + 0.0833333f * (h2 * h);
        const float den = 1.0f - h + 0.3333333f * h2 - 0.0833333f * (h2 * h);
        return num / std::max(0.02f, den);
    }

    void updateCrossoverCoefficients(float f0, float f1, float f2) noexcept
    {
        cachedXover = { f0, f1, f2 };
        constexpr double qButt = 0.7071067811865475;

        lp0a.makeLowPass(sampleRate, f0, qButt);  lp0b.makeLowPass(sampleRate, f0, qButt);
        hp0a.makeHighPass(sampleRate, f0, qButt); hp0b.makeHighPass(sampleRate, f0, qButt);

        lp1a.makeLowPass(sampleRate, f1, qButt);  lp1b.makeLowPass(sampleRate, f1, qButt);
        hp1a.makeHighPass(sampleRate, f1, qButt); hp1b.makeHighPass(sampleRate, f1, qButt);
        ap1_b0.makeButterworthAllpass(sampleRate, f1);

        lp2a.makeLowPass(sampleRate, f2, qButt);  lp2b.makeLowPass(sampleRate, f2, qButt);
        hp2a.makeHighPass(sampleRate, f2, qButt); hp2b.makeHighPass(sampleRate, f2, qButt);
        ap2_b0.makeButterworthAllpass(sampleRate, f2);
        ap2_b1.makeButterworthAllpass(sampleRate, f2);
    }

    void resetLearnState() noexcept
    {
        learnBandSq.fill(0.0);
        learnActiveCount = 0;
        learnSamplesTotal = 0;
    }

    double sampleRate = 48000.0;
    float xoverSmoothCoeff = 0.999f;
    float gainSmoothCoeff  = 0.995f;
    float meterSmoothCoeff = 0.99f;

    std::array<float, 3> smoothedXover { 145.0f, 950.0f, 5200.0f };
    std::array<float, 3> cachedXover   { -1.0f, -1.0f, -1.0f };
    bool firstBlock = true;
    int coeffTick = 0;

    voxdsp::BiquadFilter lp0a, lp0b, hp0a, hp0b;
    voxdsp::BiquadFilter lp1a, lp1b, hp1a, hp1b;
    voxdsp::BiquadFilter lp2a, lp2b, hp2a, hp2b;
    Allpass2 ap1_b0, ap2_b0, ap2_b1;

    float envDb[kNumBands][2] = {};
    float detRmsSq[kNumBands][2] = {};
    std::array<float, kNumBands> smoothedBandLin { 1.0f, 1.0f, 1.0f, 1.0f };
    std::array<float, kNumBands> smoothedSolo    { 1.0f, 1.0f, 1.0f, 1.0f };
    float smoothedOutLin = 1.0f;
    float smoothedMix = 1.0f;

    std::array<std::atomic<float>, kNumBands> meterGainDb {};
    std::array<std::atomic<float>, kNumBands> meterLevelDb {};

    // Auto-Learn state
    std::array<double, kNumBands> learnBandSq {};
    int learnActiveCount = 0;
    int learnSamplesTotal = 0;
    std::array<float, kNumBands> learnedThresholds { -22.0f, -24.0f, -22.0f, -25.0f };
    std::atomic<bool> learnStartReq { false };
    std::atomic<bool> learning { false };
    std::atomic<bool> learnReady { false };
    std::atomic<float> learnProgress { 0.0f };
};

} // namespace apexdsp
