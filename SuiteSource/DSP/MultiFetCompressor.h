#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>
#include <algorithm>
#include <cmath>

namespace apexdsp
{

// 6-Model Fast FET & Empirical Peak Compressor Engine (Slot A)
// Commercial-Safe VoxCraft Hardware Designations:
//   0 = FET-76 Black (LN)     — Classic low-noise Blackface FET (4:1, 8:1, 12:1, 20:1, ALL)
//   1 = FET-76 Blue Stripe    — Early gritty FET with 3.8 kHz presence bite & rich even harmonics
//   2 = FET-76 Anniversary    — AE edition with smooth 2:1 vocal ratio + optional 10ms Slow-Attack mod
//   3 = Violet FET-77         — Custom iron-transformer FET (95 Hz punch, ultra-tight grab, Dual-Mono option)
//   4 = Stress-8 Lab          — Digitally-controlled analog knee/brickwall (2:1..NUKE, Dist 2 Tube / Dist 3 Tape, 6kHz Emp)
//   5 = Class-A FET III       — Discrete transistor console FET (1.5:1..20:1, continuous timing + Compex Auto-Release)
class MultiFetCompressor
{
public:
    enum Model
    {
        Black76 = 0,
        Blue76  = 1,
        Anniv76 = 2,
        Violet77 = 3,
        Stress8  = 4,
        ClassAFet3 = 5
    };

    struct Params
    {
        bool bypass = false;
        int model = 0;          // 0..5 (see Model enum)
        int ratioIndex = 0;     // 0..4 (per-model ratio table, e.g. 4/8/12/20/ALL or 2/4/6/10/NUKE)
        float inputDb = 21.0f;  // 0..48 dB (18 dB = unity reference)
        float outputDb = 20.0f; // 0..48 dB (18 dB = unity reference)
        float attackDial = 4.4f;// 1.0..7.0
        float releaseDial = 6.5f;// 1.0..7.0
        int scMode = 1;         // 0 = Off, 1 = 90 Hz HPF, 2 = 150 Hz HPF, 3 = 6 kHz Band Emphasis
        int charMode = 0;       // 0 = Clean, 1 = Dist 2 (2nd-order Tube), 2 = Dist 3 (3rd-order Tape)
        bool modSwitch = false; // Model-specific mod: AE=10ms SlowAtt, Violet=DualMono, Stress8=HP+6k, FET-III=AutoRel
        float mix = 1.0f;       // 0.0..1.0
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dcBlocker.prepare(sampleRate);
        vuBallisticCoeff = static_cast<float>(std::exp(-1.0 / (0.045 * sampleRate)));
        gainSmoothCoeff  = static_cast<float>(std::exp(-1.0 / (0.004 * sampleRate)));
        slowMemAtt       = static_cast<float>(std::exp(-1.0 / (0.065 * sampleRate)));
        slowMemRel       = static_cast<float>(std::exp(-1.0 / (0.680 * sampleRate)));
        nukePumpingRel   = static_cast<float>(std::exp(-1.0 / (0.190 * sampleRate)));
        progSlowRelCoeff = static_cast<float>(std::exp(-1.0 / (0.420 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        scHpf.reset();
        scBandEmp.reset();
        toneLowFilter.reset();
        toneHighFilter.reset();
        dcBlocker.reset();
        fastEnvDb[0] = fastEnvDb[1] = 0.0f;
        slowProgEnvDb[0] = slowProgEnvDb[1] = 0.0f;
        vuGrDb = 0.0f;
        smoothedInLin = 1.0f;
        smoothedOutLin = 1.0f;
        cachedModel = -1;
        cachedScMode = -1;
        cachedMod = false;
        meterGrDb.store(0.0f, std::memory_order_relaxed);
        meterThdNorm.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterGrDb.store(0.0f, std::memory_order_relaxed);
            meterThdNorm.store(0.0f, std::memory_order_relaxed);
            return;
        }

        const int m = std::clamp(p.model, 0, 5);
        const int rIdx = std::clamp(p.ratioIndex, 0, 4);
        const int sc = std::clamp(p.scMode, 0, 3);
        const int chMode = std::clamp(p.charMode, 0, 2);

        if (m != cachedModel || sc != cachedScMode || p.modSwitch != cachedMod)
            configureFilters(m, sc, p.modSwitch);

        // Per-model Ratio, Threshold & Knee calibration (18 dB Input = 0 dB drive)
        float ratio = 4.0f;
        float threshDb = -20.0f;
        float kneeW = 5.0f;
        bool isAllOrNuke = false;

        if (m == Anniv76) // 2:1, 4:1, 8:1, 20:1, S.L.O. (All-Buttons)
        {
            static constexpr float kRat[5] = { 2.0f,   4.0f,   8.0f,   20.0f,  12.5f };
            static constexpr float kThr[5] = { -22.5f, -20.5f, -18.5f, -15.5f, -21.5f };
            static constexpr float kKnw[5] = { 7.5f,   5.5f,   4.0f,   2.2f,   9.5f };
            ratio = kRat[rIdx]; threshDb = kThr[rIdx]; kneeW = kKnw[rIdx];
            isAllOrNuke = (rIdx == 4);
        }
        else if (m == Stress8) // 2:1, 4:1, 6:1, 10:1, NUKE (Brickwall)
        {
            static constexpr float kRat[5] = { 2.0f,   4.0f,   6.0f,   10.0f,  35.0f };
            static constexpr float kThr[5] = { -21.5f, -19.8f, -18.5f, -17.0f, -22.8f };
            static constexpr float kKnw[5] = { 8.0f,   5.5f,   4.5f,   3.0f,   7.5f };
            ratio = kRat[rIdx]; threshDb = kThr[rIdx]; kneeW = kKnw[rIdx];
            isAllOrNuke = (rIdx == 4);
        }
        else if (m == ClassAFet3) // 1.5:1, 2:1, 3:1, 5:1, 10:1 (20:1 hard)
        {
            static constexpr float kRat[5] = { 1.5f,   2.0f,   3.2f,   5.5f,   14.0f };
            static constexpr float kThr[5] = { -22.0f, -20.8f, -19.5f, -18.0f, -16.2f };
            static constexpr float kKnw[5] = { 7.0f,   6.0f,   4.8f,   3.8f,   2.6f };
            ratio = kRat[rIdx]; threshDb = kThr[rIdx]; kneeW = kKnw[rIdx];
        }
        else // Black76, Blue76, Violet77: 4:1, 8:1, 12:1, 20:1, ALL
        {
            static constexpr float kRat[5] = { 4.0f,   8.0f,   12.0f,  20.0f,  14.5f };
            static constexpr float kThr[5] = { -20.5f, -18.8f, -17.2f, -15.5f, -21.5f };
            static constexpr float kKnw[5] = { 5.5f,   4.2f,   3.2f,   2.2f,   9.5f };
            ratio = kRat[rIdx];
            threshDb = kThr[rIdx] + (m == Blue76 ? -0.8f : (m == Violet77 ? -0.4f : 0.0f));
            kneeW = kKnw[rIdx];
            isAllOrNuke = (rIdx == 4);
        }

        // Attack & Release timing calculation
        const float attNorm = std::clamp((p.attackDial - 1.0f) / 6.0f, 0.0f, 1.0f);
        const float relNorm = std::clamp((p.releaseDial - 1.0f) / 6.0f, 0.0f, 1.0f);

        double attSec = 0.0008 * std::pow(20.0 / 800.0, static_cast<double>(attNorm)); // 800us -> 20us
        double relSec = 1.100  * std::pow(0.050 / 1.100, static_cast<double>(relNorm)); // 1100ms -> 50ms

        if (m == Anniv76 && p.modSwitch)
        {
            // Anniversary 10ms Slow-Attack Mod lets vocal consonants snap cleanly!
            attSec = 0.010 * std::pow(0.0008 / 0.010, static_cast<double>(attNorm));
        }
        else if (m == Stress8)
        {
            // Distressor wider attack range: 30ms (dial 1) down to 40us (dial 7)
            attSec = 0.030 * std::pow(0.00004 / 0.030, static_cast<double>(attNorm));
            relSec = 1.400 * std::pow(0.045 / 1.400, static_cast<double>(relNorm));
            if (isAllOrNuke)
                attSec = std::max(attSec, 0.00045); // Nuke room/vocal logarithmic attack bloom
        }
        else if (m == ClassAFet3)
        {
            // Daking FET III: 64ms (dial 1) down to 250us (dial 7)
            attSec = 0.064 * std::pow(0.00025 / 0.064, static_cast<double>(attNorm));
            relSec = 1.500 * std::pow(0.060 / 1.500, static_cast<double>(relNorm));
        }
        else if (isAllOrNuke)
        {
            attSec = std::max(attSec, 0.00028);
        }

        const float attCoeff     = static_cast<float>(std::exp(-1.0 / std::max(1.0, attSec * sampleRate)));
        const float fastRelCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, relSec * sampleRate)));

        const bool dualMono = (m == Violet77 && p.modSwitch);
        const bool compexAutoRel = (m == ClassAFet3 && p.modSwitch);

        const float targetInLin  = voxdsp::dbToLinF(p.inputDb - 18.0f);
        const float targetOutLin = voxdsp::dbToLinF(p.outputDb - 18.0f);
        const float wetMix = std::clamp(p.mix, 0.0f, 1.0f);
        const float dryMix = 1.0f - wetMix;
        const int chCount = std::min(numChannels, 2);
        const float tanhBiasDist2 = std::tanh(0.22f);
        float maxThd = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedInLin  = gainSmoothCoeff * smoothedInLin  + (1.0f - gainSmoothCoeff) * targetInLin;
            smoothedOutLin = gainSmoothCoeff * smoothedOutLin + (1.0f - gainSmoothCoeff) * targetOutLin;

            float drySample[2] = { 0.0f, 0.0f };
            float drivenSample[2] = { 0.0f, 0.0f };
            float scAbs[2] = { 0.0f, 0.0f };

            for (int ch = 0; ch < chCount; ++ch)
            {
                drySample[ch] = channels[ch][i];
                const float driven = drySample[ch] * smoothedInLin;
                drivenSample[ch] = driven;
                float scSig = scHpf.processSample(ch, driven);
                scSig = scBandEmp.processSample(ch, scSig);
                scAbs[ch] = std::abs(scSig);
            }

            if (!dualMono && chCount > 1)
            {
                const float linked = std::max(scAbs[0], scAbs[1]);
                scAbs[0] = scAbs[1] = linked;
            }

            float maxChGrDb = 0.0f;
            float grLinCh[2] = { 1.0f, 1.0f };
            const int detCount = dualMono ? chCount : 1;

            for (int d = 0; d < detCount; ++d)
            {
                const float inDb = voxdsp::linToDbF(scAbs[d]);
                float desiredGrDb = 0.0f;
                const float over = inDb - threshDb;
                const float halfKnee = kneeW * 0.5f;
                if (over > -halfKnee)
                {
                    const float effOver = (over < halfKnee)
                        ? ((over + halfKnee) * (over + halfKnee) / (2.0f * kneeW))
                        : over;
                    desiredGrDb = effOver * (1.0f - 1.0f / ratio);
                }

                if (desiredGrDb > slowProgEnvDb[d])
                    slowProgEnvDb[d] = slowMemAtt * slowProgEnvDb[d] + (1.0f - slowMemAtt) * desiredGrDb;
                else
                    slowProgEnvDb[d] = slowMemRel * slowProgEnvDb[d] + (1.0f - slowMemRel) * desiredGrDb;

                const float autoWeight = compexAutoRel ? 0.72f : (isAllOrNuke ? 0.62f : 0.30f);
                const float progFactor = std::clamp(slowProgEnvDb[d] / 14.0f, 0.0f, 1.0f) * autoWeight;
                const float baseRel = (m == Stress8 && isAllOrNuke) ? nukePumpingRel : fastRelCoeff;
                const float effRelCoeff = baseRel + progFactor * (progSlowRelCoeff - baseRel);

                if (desiredGrDb > fastEnvDb[d])
                    fastEnvDb[d] = attCoeff * fastEnvDb[d] + (1.0f - attCoeff) * desiredGrDb;
                else
                    fastEnvDb[d] = effRelCoeff * fastEnvDb[d] + (1.0f - effRelCoeff) * desiredGrDb;

                const float grDb = std::max(0.0f, fastEnvDb[d]);
                maxChGrDb = std::max(maxChGrDb, grDb);
                grLinCh[d] = voxdsp::dbToLinF(-grDb);
            }

            if (!dualMono)
                grLinCh[1] = grLinCh[0];

            vuGrDb = vuBallisticCoeff * vuGrDb + (1.0f - vuBallisticCoeff) * maxChGrDb;

            // Model + Character harmonic shaping (Dist 2 = 2nd-order Tube, Dist 3 = 3rd-order Tape)
            const float baseFetDrive = (m == Blue76 ? 0.14f : (m == Violet77 ? 0.09f : (m == ClassAFet3 ? 0.035f : 0.055f)))
                                     + (isAllOrNuke ? 0.11f : 0.0f)
                                     + 0.010f * std::min(maxChGrDb, 16.0f);

            for (int ch = 0; ch < chCount; ++ch)
            {
                float y = drivenSample[ch] * grLinCh[ch];
                const float preSat = y;

                if (chMode == 1) // Dist 2: Warm Asymmetric Triode 2nd-Order Harmonics
                {
                    const float drive2 = 1.28f + baseFetDrive;
                    y = (std::tanh(drive2 * y + 0.22f) - tanhBiasDist2) / (drive2 * 0.94f);
                }
                else if (chMode == 2) // Dist 3: Saturated Odd-Order Tape Crunch
                {
                    const float drive3 = 1.48f + baseFetDrive * 1.4f;
                    y = std::tanh(drive3 * y) / (drive3 * 0.88f);
                }
                else // Authentic FET Drain-Source harmonic curve
                {
                    const float asym = y + baseFetDrive * y * y;
                    y = std::tanh(asym * (1.0f + baseFetDrive)) / (1.0f + baseFetDrive * 0.85f);
                }

                maxThd = std::max(maxThd, std::min(1.0f, std::abs(y - preSat) * 4.2f));

                y = dcBlocker.processSample(ch, y);
                y = toneLowFilter.processSample(ch, y);
                y = toneHighFilter.processSample(ch, y);
                y *= smoothedOutLin;

                channels[ch][i] = dryMix * drySample[ch] + wetMix * y;
            }
        }

        meterGrDb.store(vuGrDb, std::memory_order_relaxed);
        meterThdNorm.store(maxThd, std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept { return meterGrDb.load(std::memory_order_relaxed); }
    float getThdMeterNorm() const noexcept    { return meterThdNorm.load(std::memory_order_relaxed); }

private:
    void configureFilters(int m, int sc, bool modSwitch) noexcept
    {
        const bool modelChanged = (m != cachedModel);
        cachedModel = m;
        cachedScMode = sc;
        cachedMod = modSwitch;

        if (modelChanged)
        {
            toneLowFilter.reset();
            toneHighFilter.reset();
            dcBlocker.reset();
        }

        // Sidechain detector filtering (incl. Distressor-style 6 kHz vocal harshness emphasis!)
        const bool stressDualDet = (m == Stress8 && modSwitch);
        if (sc == 1 || stressDualDet)
            scHpf.makeHighPass(sampleRate, 90.0, 0.707);
        else if (sc == 2)
            scHpf.makeHighPass(sampleRate, 150.0, 0.707);
        else
            scHpf.setBypass();

        if (sc == 3 || stressDualDet)
            scBandEmp.makePeak(sampleRate, 6000.0, 1.35, 8.5);
        else
            scBandEmp.setBypass();

        // Hardware transformer & output amplifier tonal signature
        switch (m)
        {
            case Blue76:
                toneLowFilter.makePeak(sampleRate, 140.0, 0.8, 0.35);
                toneHighFilter.makePeak(sampleRate, 3800.0, 0.85, 1.15);
                break;
            case Anniv76:
                toneLowFilter.makeLowShelf(sampleRate, 110.0, 0.65, 0.45);
                toneHighFilter.makeHighShelf(sampleRate, 10000.0, 0.65, 0.55);
                break;
            case Violet77:
                toneLowFilter.makePeak(sampleRate, 95.0, 0.95, 0.95);
                toneHighFilter.makePeak(sampleRate, 4800.0, 0.85, 0.65);
                break;
            case Stress8:
                toneLowFilter.makePeak(sampleRate, 125.0, 0.85, 0.55);
                toneHighFilter.makePeak(sampleRate, 3200.0, 0.90, 0.45);
                break;
            case ClassAFet3:
                toneLowFilter.makeLowShelf(sampleRate, 90.0, 0.65, 0.35);
                toneHighFilter.makeHighShelf(sampleRate, 11500.0, 0.65, 0.60);
                break;
            case Black76:
            default:
                toneLowFilter.setBypass();
                toneHighFilter.setBypass();
                break;
        }
    }

    double sampleRate = 48000.0;
    float vuBallisticCoeff = 0.999f;
    float gainSmoothCoeff = 0.99f;
    float slowMemAtt = 0.99f;
    float slowMemRel = 0.9995f;
    float nukePumpingRel = 0.999f;
    float progSlowRelCoeff = 0.9995f;

    float fastEnvDb[2] = { 0.0f, 0.0f };
    float slowProgEnvDb[2] = { 0.0f, 0.0f };
    float vuGrDb = 0.0f;
    float smoothedInLin = 1.0f;
    float smoothedOutLin = 1.0f;
    int cachedModel = -1;
    int cachedScMode = -1;
    bool cachedMod = false;

    voxdsp::BiquadFilter scHpf, scBandEmp;
    voxdsp::BiquadFilter toneLowFilter, toneHighFilter;
    voxdsp::DCBlocker dcBlocker;

    std::atomic<float> meterGrDb { 0.0f };
    std::atomic<float> meterThdNorm { 0.0f };
};

} // namespace apexdsp
