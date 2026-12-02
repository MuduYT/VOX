#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <atomic>
#include <algorithm>
#include <cmath>

namespace apexdsp
{

// 11-Model Character, Opto, Vari-Mu & VCA Leveler / Glue Compressor Engine (Slot B)
// Commercial-Safe VoxCraft Designations (0..5 preserve backward preset compatibility!):
//   0  = Vari-660 Tube      (Push-Pull Vari-Mu: Time Constants 1-6 incl. dual-program TC 5/6)
//   1  = Opto-2A Classic    (Warm Putty-Gray Tube Opto: Dual-release T4B cell + R37 emphasis)
//   2  = Opto-2A Silver     (Brushed Silver Fast Opto: Snappier pop vocal bounce & open top)
//   3  = Opto-2A Gray       (Early 60s Slate Opto: Deep velvety R&B/ballad iron cushion)
//   4  = Opto-3A Solid      (Solid-State Autoformer Opto: Fast grab + forward 2.4 kHz presence)
//   5  = Nordic CL-1B       (Royal Blue Opto-Tube: Silky modern pop/rap leveling, variable ratio/speed)
//   6  = Bronze TAN-VCA     (Warm Bronze VCA Bus/Vocal Glue: SHMod transient curvature + Auto-Rel + SC HPF)
//   7  = Duo-1A Micro       (2-Knob Chameleon Leveler: Input/Output + DEEP, RELAXED, NEGATIVE, DUAL MONO)
//   8  = SLX-Opto Studio    (Precision Studio Opto: Peak/Gain/Emph/Comp-Lim + Flat / Fat 1 / Fat 2 + Overflow LED)
//   9  = Seeker-LA mkI      (Zero-Delay Feedback Opto-Tube: Drive, Range, SC Low-Cut + Clean/Tube/Iron Interstage Mojo)
//   10 = Molotok-M          (Soviet Military Character Comp: Soft-Knee, Alpha vs Sigma S-Attack, Mid/Side, Grit/Crush)
class MultiSlowCompressor
{
public:
    enum Model
    {
        Vari660      = 0,
        Opto2ATube   = 1,
        Opto2ASilver = 2,
        Opto2AGray   = 3,
        Opto3ASolid  = 4,
        NordicCl1B   = 5,
        BronzeTanVca = 6,
        DuoOneA      = 7,
        SlxOpto      = 8,
        SeekerLaMk1  = 9,
        MolotokM     = 10
    };

    struct Params
    {
        bool bypass = false;
        int model = 2;             // 0..10
        float inputDb = 0.0f;      // -12..+24 dB (Primary Drive on Duo-1A & Seeker-LA!)
        float peakReduction = 5.0f;// 0.0..10.0 (Universal Peak Reduction / Threshold dial)
        int timeMode = 1;          // 0..5 (TC 1-6 / Fast..Slow..Auto)
        float kneeOrLimit = 0.25f; // 0.0..1.0 (Comp/Lim bias or Ratio morph 1.5:1..15:1)
        float emphasis = 0.25f;    // 0.0..1.0 (HF R37 Emphasis on Optos, or SC HPF 20..450 Hz on VCA/Seeker/Molotok)
        float makeupDb = 2.4f;     // -12..+24 dB
        float mix = 1.0f;          // 0.0..1.0

        // Extended Hardware Character Controls for Models 6..10 (and optional seasoning on 0..5)
        int charMode = 0;          // 0=Clean/Flat, 1=Warm/Fat1/Tube/Grit, 2=Hot/Fat2/Iron/Crush
        float shapeParam = 0.5f;   // 0..1: SHMod transient curve (TAN-VCA), Comp Range (Seeker-LA), Knee Softness (Molotok)
        int stereoMode = 0;        // 0=Stereo Linked, 1=Dual Mono, 2=Mid/Side (Molotok/TAN-VCA)
        bool optDeepOrSigma = false; // Duo-1A: DEEP (SC HPF) | Molotok: SIGMA Attack | TAN-VCA: AUTO-REL
        bool optNegative    = false; // Duo-1A: NEGATIVE over-compression curve
        bool optRelaxed     = false; // Duo-1A: RELAXED smooth RMS vocal timing
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dcBlocker.prepare(sampleRate);
        vuCoeff       = static_cast<float>(std::exp(-1.0 / (0.050 * sampleRate)));
        smoothCoeff   = static_cast<float>(std::exp(-1.0 / (0.006 * sampleRate)));
        sigmaLagCoeff = static_cast<float>(std::exp(-1.0 / (0.0042 * sampleRate)));
        sigmaRelCoeff = static_cast<float>(std::exp(-1.0 / (0.0018 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        scFilter.reset();
        toneBodyFilter.reset();
        toneTopFilter.reset();
        dcBlocker.reset();
        fastEnvDb[0] = fastEnvDb[1] = 0.0f;
        slowOptoMemDb[0] = slowOptoMemDb[1] = 0.0f;
        sigmaPreEnv[0] = sigmaPreEnv[1] = 0.0f;
        fbPrevOut[0] = fbPrevOut[1] = 0.0f;
        vuGrDb = 0.0f;
        smoothedIn = 1.0f;
        smoothedOut = 1.0f;
        cachedModel = -1;
        cachedChar = -1;
        cachedEmph = -999.0f;
        cachedDeep = false;
        meterGrDb.store(0.0f, std::memory_order_relaxed);
        overflowFlag.store(false, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterGrDb.store(0.0f, std::memory_order_relaxed);
            overflowFlag.store(false, std::memory_order_relaxed);
            return;
        }

        const int m = std::clamp(p.model, 0, 10);
        const int tm = std::clamp(p.timeMode, 0, 5);
        const int chMode = std::clamp(p.charMode, 0, 2);
        const float emph = std::clamp(p.emphasis, 0.0f, 1.0f);

        if (m != cachedModel || chMode != cachedChar || std::abs(emph - cachedEmph) > 0.005f || p.optDeepOrSigma != cachedDeep)
            configureHardwareFilters(m, chMode, emph, p.optDeepOrSigma);

        // Compute timing constants per model
        double attSec = 0.008, fastRelSec = 0.080, slowRelSec = 1.200;
        float dualMemWeight = 0.55f;
        computeModelTiming(m, tm, p, attSec, fastRelSec, slowRelSec, dualMemWeight);

        const float attCoeff     = static_cast<float>(std::exp(-1.0 / std::max(1.0, attSec * sampleRate)));
        const float fastRelCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, fastRelSec * sampleRate)));
        const float memAttCoeff  = static_cast<float>(std::exp(-1.0 / (0.085 * sampleRate)));
        const float memRelCoeff  = static_cast<float>(std::exp(-1.0 / std::max(1.0, slowRelSec * sampleRate)));

        const float prNorm = std::clamp(p.peakReduction / 10.0f, 0.0f, 1.0f);
        const float limBias = std::clamp(p.kneeOrLimit, 0.0f, 1.0f);
        const float shape = std::clamp(p.shapeParam, 0.0f, 1.0f);

        // Duo-1A & Seeker-LA allow pure Input/Drive compression even if Peak Reduction stays at default;
        // on Duo-1A, Input knob directly drives into a fixed -19.5 dBFS sweet-spot threshold!
        const float threshDb = (m == DuoOneA)
            ? (-19.5f - (prNorm - 0.5f) * 12.0f)
            : (4.0f - prNorm * 39.0f);

        float kneeWidth = 10.0f - 5.0f * limBias;
        if (m == Vari660)      kneeWidth = 14.0f - 8.5f * limBias;
        else if (m == MolotokM) kneeWidth = 2.0f + 16.0f * shape;
        else if (m == BronzeTanVca) kneeWidth = 6.5f - 4.0f * limBias;

        const int stMode = (chCountHelper(numChannels) < 2) ? 0 : std::clamp(p.stereoMode, 0, 2);
        const bool isMidSide  = (stMode == 2);
        const bool isDualMono = (stMode == 1) || isMidSide;
        const bool isFeedback = (m == SeekerLaMk1);
        const bool useSigmaAttack = (m == MolotokM && p.optDeepOrSigma);
        const bool useNegative = (m == DuoOneA && p.optNegative);

        const float seekerMaxRangeDb = (m == SeekerLaMk1) ? (3.0f + 21.0f * shape) : 64.0f;

        // Effective input drive: Duo-1A & Seeker-LA scale generously with inputDb
        const float effInDb = (m == DuoOneA) ? (p.inputDb * 1.25f) : p.inputDb;
        const float targetIn  = voxdsp::dbToLinF(effInDb);
        const float targetOut = voxdsp::dbToLinF(p.makeupDb);
        const float wet = std::clamp(p.mix, 0.0f, 1.0f);
        const float dry = 1.0f - wet;
        const int chCount = std::min(numChannels, 2);
        const float tanhBias = std::tanh(0.15f);
        bool hitOverflow = false;

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedIn  = smoothCoeff * smoothedIn  + (1.0f - smoothCoeff) * targetIn;
            smoothedOut = smoothCoeff * smoothedOut + (1.0f - smoothCoeff) * targetOut;

            float dryBuf[2] = { channels[0][i], (chCount > 1) ? channels[1][i] : 0.0f };
            float work[2]   = { dryBuf[0] * smoothedIn, dryBuf[1] * smoothedIn };

            if (isMidSide && chCount == 2)
            {
                const float mid  = 0.5f * (work[0] + work[1]);
                const float side = 0.5f * (work[0] - work[1]);
                work[0] = mid;
                work[1] = side;
            }

            // Sidechain detection (Feed-forward for most models; zero-delay 1-sample Feedback for Seeker-LA mkI!)
            float scAbs[2] = { 0.0f, 0.0f };
            for (int ch = 0; ch < chCount; ++ch)
            {
                const float detSrc = isFeedback ? fbPrevOut[ch] : work[ch];
                const float sc = scFilter.processSample(ch, detSrc);
                scAbs[ch] = std::abs(sc);
            }

            if (!isDualMono && chCount > 1)
            {
                const float linked = std::max(scAbs[0], scAbs[1]);
                scAbs[0] = scAbs[1] = linked;
            }

            const int detChannels = isDualMono ? chCount : 1;
            float grLinCh[2] = { 1.0f, 1.0f };
            float maxGrSample = 0.0f;

            for (int d = 0; d < detChannels; ++d)
            {
                float desiredGrDb = 0.0f;
                const bool activeComp = (m == DuoOneA) || (prNorm > 0.01f);
                if (activeComp)
                {
                    const float over = voxdsp::linToDbF(scAbs[d]) - threshDb;
                    const float hk = kneeWidth * 0.5f;
                    if (over > -hk)
                    {
                        const float effOver = (over < hk) ? ((over + hk) * (over + hk) / std::max(0.5f, 2.0f * kneeWidth)) : over;
                        float ratio = 3.2f;
                        if (m == Vari660)
                            ratio = 1.8f + (0.35f + 0.65f * limBias) * std::min(effOver, 24.0f) * 0.55f;
                        else if (m == NordicCl1B || m == BronzeTanVca)
                            ratio = 1.5f + 8.5f * limBias;
                        else if (m == DuoOneA)
                            ratio = p.optRelaxed ? 2.4f : 4.2f;
                        else if (m == MolotokM)
                            ratio = 1.5f + 14.5f * limBias;
                        else if (m == SeekerLaMk1)
                            ratio = 2.6f + 5.5f * limBias;
                        else // Opto-2A / 3A / SLX-Opto
                            ratio = 3.2f + 9.5f * limBias;

                        desiredGrDb = effOver * (1.0f - 1.0f / ratio);

                        // Duo-1A NEGATIVE mode: energetic over-compression curve above +7 dB over threshold!
                        if (useNegative && effOver > 7.0f)
                            desiredGrDb += (effOver - 7.0f) * 0.62f;

                        desiredGrDb = std::min(desiredGrDb, seekerMaxRangeDb);
                    }
                }

                // TAN-VCA SHMod & Molotok Sigma S-Curve Attack Shaping!
                float shapedTargetGr = desiredGrDb;
                if (useSigmaAttack)
                {
                    if (desiredGrDb > sigmaPreEnv[d])
                        sigmaPreEnv[d] = sigmaLagCoeff * sigmaPreEnv[d] + (1.0f - sigmaLagCoeff) * desiredGrDb;
                    else
                        sigmaPreEnv[d] = sigmaRelCoeff * sigmaPreEnv[d] + (1.0f - sigmaRelCoeff) * desiredGrDb;
                    const float sNorm = std::clamp(sigmaPreEnv[d] / std::max(0.5f, desiredGrDb), 0.0f, 1.0f);
                    shapedTargetGr = desiredGrDb * (sNorm * sNorm * (3.0f - 2.0f * sNorm));
                }

                if (shapedTargetGr > fastEnvDb[d])
                    fastEnvDb[d] = attCoeff * fastEnvDb[d] + (1.0f - attCoeff) * shapedTargetGr;
                else
                    fastEnvDb[d] = fastRelCoeff * fastEnvDb[d] + (1.0f - fastRelCoeff) * shapedTargetGr;

                if (desiredGrDb > slowOptoMemDb[d])
                    slowOptoMemDb[d] = memAttCoeff * slowOptoMemDb[d] + (1.0f - memAttCoeff) * desiredGrDb;
                else
                    slowOptoMemDb[d] = memRelCoeff * slowOptoMemDb[d] + (1.0f - memRelCoeff) * desiredGrDb;

                const float totalGrDb = std::max(0.0f, std::max(fastEnvDb[d], slowOptoMemDb[d] * dualMemWeight));
                maxGrSample = std::max(maxGrSample, totalGrDb);
                grLinCh[d] = voxdsp::dbToLinF(-totalGrDb);
            }

            if (!isDualMono)
                grLinCh[1] = grLinCh[0];

            vuGrDb = vuCoeff * vuGrDb + (1.0f - vuCoeff) * maxGrSample;

            // Apply gain reduction + authentic per-model analog stage coloration
            for (int ch = 0; ch < chCount; ++ch)
            {
                float y = work[ch] * grLinCh[ch];
                fbPrevOut[ch] = y; // Feeds Seeker-LA mkI feedback loop on next sample!

                if (m == Opto3ASolid)
                {
                    y = std::tanh(y * 1.08f) / 1.065f;
                }
                else if (m == DuoOneA)
                {
                    const float driveAmt = p.optRelaxed ? 1.04f : (1.16f + 0.02f * std::min(maxGrSample, 14.0f));
                    y = dcBlocker.processSample(ch, (std::tanh(driveAmt * y + 0.10f) - std::tanh(0.10f)) / (driveAmt * 0.96f));
                }
                else if (m == SlxOpto) // Flat / Fat 1 / Fat 2 harmonic saturation
                {
                    if (chMode == 1)
                        y = dcBlocker.processSample(ch, (std::tanh(1.22f * y + 0.15f) - tanhBias) / 1.16f);
                    else if (chMode == 2)
                        y = dcBlocker.processSample(ch, (std::tanh(1.48f * y + 0.20f) - std::tanh(0.20f)) / 1.34f);
                    else
                        y = std::tanh(y * 1.03f) / 1.025f;
                }
                else if (m == SeekerLaMk1) // Compression-dependent stateful Interstage Mojo (Clean / Tube / Iron)
                {
                    const float grMojo = 0.012f * std::min(maxGrSample, 15.0f);
                    if (chMode == 1) // Tube 2nd-order bloom
                        y = dcBlocker.processSample(ch, y + (0.045f + grMojo) * y * y / (1.0f + std::abs(y)));
                    else if (chMode == 2) // Iron transformer odd+even saturation
                        y = dcBlocker.processSample(ch, std::tanh((1.18f + grMojo * 3.0f) * (y + 0.04f * y * y)) / 1.14f);
                }
                else if (m == MolotokM || m == BronzeTanVca)
                {
                    const float satDrive = (chMode == 0) ? 1.04f : (chMode == 1 ? 1.24f : 1.52f);
                    y = dcBlocker.processSample(ch, std::tanh(satDrive * (y + 0.025f * chMode * y * y)) / (satDrive * 0.94f));
                }
                else // Classic Tube / Vari-Mu models 0..5
                {
                    const float asymAmt = (m == Opto2ATube || m == Opto2AGray) ? 0.032f : 0.018f;
                    const float biased = y + asymAmt * y * y;
                    y = dcBlocker.processSample(ch, std::tanh(biased * 1.07f) / 1.06f);
                }

                y = toneBodyFilter.processSample(ch, y);
                y = toneTopFilter.processSample(ch, y);
                y *= smoothedOut;

                // SLX-Opto -0.1 dBFS (~0.9885) Overflow Indicator & safety soft-ceiling
                if (m == SlxOpto && std::abs(y) >= 0.9885f)
                {
                    hitOverflow = true;
                    y = std::tanh(y * 1.02f) * 0.9885f;
                }

                work[ch] = y;
            }

            if (isMidSide && chCount == 2)
            {
                const float mid  = work[0];
                const float side = work[1];
                work[0] = mid + side;
                work[1] = mid - side;
            }

            for (int ch = 0; ch < chCount; ++ch)
                channels[ch][i] = dry * dryBuf[ch] + wet * work[ch];
        }

        meterGrDb.store(vuGrDb, std::memory_order_relaxed);
        overflowFlag.store(hitOverflow, std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept { return meterGrDb.load(std::memory_order_relaxed); }
    bool  getOverflowFlag() const noexcept    { return overflowFlag.load(std::memory_order_relaxed); }

private:
    static int chCountHelper(int n) noexcept { return std::min(n, 2); }

    void configureHardwareFilters(int m, int chMode, float emph, bool optDeep) noexcept
    {
        const bool modelChanged = (m != cachedModel);
        cachedModel = m;
        cachedChar  = chMode;
        cachedEmph  = emph;
        cachedDeep  = optDeep;

        if (modelChanged)
        {
            scFilter.reset();
            toneBodyFilter.reset();
            toneTopFilter.reset();
            dcBlocker.reset();
            fbPrevOut[0] = fbPrevOut[1] = 0.0f;
            sigmaPreEnv[0] = sigmaPreEnv[1] = 0.0f;
        }

        // Sidechain filter: R37 HF Emphasis on Optos/Vari-Mu vs variable SC HPF on VCA/Duo-1A/Seeker/Molotok
        if (m == DuoOneA)
        {
            if (optDeep) scFilter.makeHighPass(sampleRate, 125.0, 0.707);
            else         scFilter.setBypass();
        }
        else if (m == BronzeTanVca || m == SeekerLaMk1 || m == MolotokM)
        {
            const double hpfHz = 20.0 * std::pow(450.0 / 20.0, static_cast<double>(emph));
            if (hpfHz > 24.0) scFilter.makeHighPass(sampleRate, hpfHz, 0.707);
            else              scFilter.setBypass();
        }
        else
        {
            scFilter.makeHighShelf(sampleRate, 2600.0, 0.65, static_cast<double>(emph) * 7.5);
        }

        // Authentic Hardware Output Transformer & Tube Tone Signature
        switch (m)
        {
            case Vari660:
                toneBodyFilter.makePeak(sampleRate, 145.0, 0.70, 0.75);
                toneTopFilter.makeHighShelf(sampleRate, 11500.0, 0.65, 0.40);
                break;
            case Opto2ATube:
                toneBodyFilter.makePeak(sampleRate, 190.0, 0.75, 0.85);
                toneTopFilter.makeHighShelf(sampleRate, 9500.0, 0.60, 0.35);
                break;
            case Opto2ASilver:
                toneBodyFilter.makePeak(sampleRate, 165.0, 0.80, 0.45);
                toneTopFilter.makeHighShelf(sampleRate, 8800.0, 0.65, 0.75);
                break;
            case Opto2AGray:
                toneBodyFilter.makePeak(sampleRate, 225.0, 0.70, 1.05);
                toneTopFilter.makeHighShelf(sampleRate, 7500.0, 0.60, -0.45);
                break;
            case Opto3ASolid:
                toneBodyFilter.makePeak(sampleRate, 130.0, 0.90, 0.40);
                toneTopFilter.makePeak(sampleRate, 2400.0, 0.85, 0.95);
                break;
            case NordicCl1B:
                toneBodyFilter.makeLowShelf(sampleRate, 120.0, 0.60, 0.45);
                toneTopFilter.makeHighShelf(sampleRate, 12000.0, 0.60, 0.65);
                break;
            case BronzeTanVca:
                toneBodyFilter.makePeak(sampleRate, 110.0, 0.85, 0.35 + 0.30 * chMode);
                toneTopFilter.makeHighShelf(sampleRate, 10500.0, 0.65, 0.45);
                break;
            case DuoOneA:
                toneBodyFilter.makePeak(sampleRate, 175.0, 0.80, 0.55);
                toneTopFilter.makePeak(sampleRate, 3400.0, 0.85, 0.40);
                break;
            case SlxOpto: // Flat / Fat 1 / Fat 2
                toneBodyFilter.makePeak(sampleRate, 185.0, 0.75, chMode == 0 ? 0.0 : (chMode == 1 ? 1.15 : 2.10));
                toneTopFilter.makeHighShelf(sampleRate, 9200.0, 0.65, chMode == 0 ? 0.25 : (chMode == 1 ? 0.45 : -0.35));
                break;
            case SeekerLaMk1: // Clean / Tube / Iron
                toneBodyFilter.makePeak(sampleRate, 155.0, 0.75, chMode == 2 ? 1.10 : (chMode == 1 ? 0.65 : 0.15));
                toneTopFilter.makeHighShelf(sampleRate, 10000.0, 0.60, chMode == 2 ? -0.45 : 0.55);
                break;
            case MolotokM:
            default:
                toneBodyFilter.makePeak(sampleRate, 125.0, 0.95, 0.65 + 0.35 * chMode);
                toneTopFilter.makePeak(sampleRate, 2900.0, 0.90, 0.55);
                break;
        }
    }

    static void computeModelTiming(int m, int tm, const Params& p,
                                   double& attSec, double& fastRelSec, double& slowRelSec, float& dualMemWeight) noexcept
    {
        if (m == Vari660)
        {
            static constexpr double kAtt[6]  = { 0.0002, 0.0002, 0.0004, 0.0008, 0.0002, 0.0004 };
            static constexpr double kRel1[6] = { 0.300,  0.800,  2.000,  5.000,  0.300,  0.300  };
            static constexpr double kRel2[6] = { 0.300,  0.800,  2.000,  5.000,  2.000,  5.000  };
            attSec = kAtt[tm]; fastRelSec = kRel1[tm]; slowRelSec = kRel2[tm];
            dualMemWeight = (tm >= 4) ? 0.78f : 0.0f;
        }
        else if (m == Opto2ATube)
        {
            attSec = 0.0095; fastRelSec = 0.065; slowRelSec = 0.90 + 0.38 * tm; dualMemWeight = 0.58f;
        }
        else if (m == Opto2ASilver)
        {
            attSec = 0.0058; fastRelSec = 0.048; slowRelSec = 0.60 + 0.25 * tm; dualMemWeight = 0.48f;
        }
        else if (m == Opto2AGray)
        {
            attSec = 0.0125; fastRelSec = 0.080; slowRelSec = 1.25 + 0.45 * tm; dualMemWeight = 0.65f;
        }
        else if (m == Opto3ASolid)
        {
            attSec = 0.0022; fastRelSec = 0.052; slowRelSec = 0.55 + 0.22 * tm; dualMemWeight = 0.42f;
        }
        else if (m == NordicCl1B)
        {
            static constexpr double kAtt[6] = { 0.0010, 0.0035, 0.0080, 0.0180, 0.0025, 0.0050 };
            static constexpr double kRel[6] = { 0.060,  0.160,  0.380,  0.900,  0.120,  0.250  };
            attSec = kAtt[tm]; fastRelSec = kRel[tm]; slowRelSec = kRel[tm] * 3.2;
            dualMemWeight = (tm >= 4) ? 0.55f : 0.22f;
        }
        else if (m == BronzeTanVca)
        {
            static constexpr double kAtt[6] = { 0.0003, 0.0015, 0.0045, 0.0120, 0.0250, 0.0035 };
            static constexpr double kRel[6] = { 0.070,  0.140,  0.280,  0.600,  1.100,  0.120  };
            // SHMod (shapeParam 0..1) smoothly scales attack time: 0 = 2.4x slower punchy transient pass, 1 = 0.35x tight grab!
            const double shScale = 2.4 * std::pow(0.35 / 2.4, std::clamp(static_cast<double>(p.shapeParam), 0.0, 1.0));
            attSec = kAtt[tm] * shScale;
            fastRelSec = kRel[tm];
            slowRelSec = 0.950;
            dualMemWeight = (p.optDeepOrSigma || tm == 5) ? 0.62f : 0.0f;
        }
        else if (m == DuoOneA)
        {
            if (p.optRelaxed) { attSec = 0.0160; fastRelSec = 0.190; slowRelSec = 0.850; dualMemWeight = 0.52f; }
            else              { attSec = 0.0014; fastRelSec = 0.058; slowRelSec = 0.340; dualMemWeight = 0.30f; }
        }
        else if (m == SlxOpto)
        {
            const double speed = 1.0 - 0.45 * std::clamp(static_cast<double>(p.kneeOrLimit), 0.0, 1.0);
            attSec = 0.0070 * speed; fastRelSec = 0.055 * speed; slowRelSec = (0.75 + 0.30 * tm) * speed;
            dualMemWeight = 0.54f;
        }
        else if (m == SeekerLaMk1)
        {
            static constexpr double kAtt[6] = { 0.0008, 0.0040, 0.0110, 0.0280, 0.0650, 0.0060 };
            static constexpr double kRel[6] = { 0.045,  0.130,  0.320,  0.850,  1.800,  0.160  };
            attSec = kAtt[tm]; fastRelSec = kRel[tm]; slowRelSec = kRel[tm] * 2.8;
            dualMemWeight = 0.48f;
        }
        else // MolotokM
        {
            static constexpr double kAtt[6] = { 0.0005, 0.0025, 0.0080, 0.0200, 0.0450, 0.0040 };
            static constexpr double kRel[6] = { 0.035,  0.085,  0.190,  0.420,  0.900,  0.110  };
            attSec = kAtt[tm]; fastRelSec = kRel[tm]; slowRelSec = 0.650;
            dualMemWeight = (tm == 5) ? 0.50f : 0.12f;
        }
    }

    double sampleRate = 48000.0;
    float vuCoeff = 0.999f;
    float smoothCoeff = 0.99f;
    float sigmaLagCoeff = 0.99f;
    float sigmaRelCoeff = 0.98f;

    float fastEnvDb[2] = { 0.0f, 0.0f };
    float slowOptoMemDb[2] = { 0.0f, 0.0f };
    float sigmaPreEnv[2] = { 0.0f, 0.0f };
    float fbPrevOut[2] = { 0.0f, 0.0f };
    float vuGrDb = 0.0f;
    float smoothedIn = 1.0f;
    float smoothedOut = 1.0f;

    int cachedModel = -1;
    int cachedChar = -1;
    float cachedEmph = -999.0f;
    bool cachedDeep = false;

    voxdsp::BiquadFilter scFilter, toneBodyFilter, toneTopFilter;
    voxdsp::DCBlocker dcBlocker;
    std::atomic<float> meterGrDb { 0.0f };
    std::atomic<bool> overflowFlag { false };
};

} // namespace apexdsp
