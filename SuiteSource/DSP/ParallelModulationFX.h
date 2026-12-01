#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace apexdsp
{

// Internal Parallel Modulation FX Bus:
// 1. Studio Doubler / MicroShift (H3000-inspired dual pitch-detuned Haas thickener)
// 2. Versatile 4-Mode Vintage Hardware Chorus:
//    - Mode 0: Juno-60 BBD I+II (Warm BBD triangle quadrature stereo chorus)
//    - Mode 1: SDD-320 Dimension D (Cross-mixed motionless 3D vocal widener)
//    - Mode 2: Boss CE-1 Analog Lush (Rich warm pre-emphasized sine chorus)
//    - Mode 3: Tri-Chorus Ensemble (3-phase 120-deg lush stereo cloud)
class ParallelModulationFX
{
public:
    struct Params
    {
        // Studio Doubler
        bool dblBypass = false;
        float dblSend = 0.18f;      // 0.0..1.0 parallel send level
        float dblDetune = 0.45f;    // 0.0..1.0 (~2..16 cents micro-pitch spread)
        float dblDelayMs = 14.0f;   // 5..35 ms Haas pocket
        float dblWidth = 0.90f;     // 0.0..1.0 stereo spread

        // Vintage Multi-Mode Chorus
        bool chrBypass = false;
        int chrMode = 1;            // 0=Juno BBD, 1=Dimension D, 2=CE-1 Lush, 3=Tri-Chorus
        float chrSend = 0.15f;      // 0.0..1.0 parallel send level
        float chrRateHz = 0.65f;    // 0.1..5.0 Hz
        float chrDepth = 0.50f;     // 0.0..1.0
        float chrWarmth = 0.45f;    // 0.0 (Bright 14k) .. 1.0 (Warm Vintage BBD 3.5k)
        float chrWidth = 1.0f;      // 0.0..1.0
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        maxDelaySamples = static_cast<int>(sampleRate * 0.100) + 16; // 100 ms buffer
        dblBufL.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        dblBufR.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        chrBufL.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        chrBufR.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        reset();
    }

    void reset() noexcept
    {
        std::fill(dblBufL.begin(), dblBufL.end(), 0.0f);
        std::fill(dblBufR.begin(), dblBufR.end(), 0.0f);
        std::fill(chrBufL.begin(), chrBufL.end(), 0.0f);
        std::fill(chrBufR.begin(), chrBufR.end(), 0.0f);
        writePos = 0;
        dblPhaseA = 0.0;
        dblPhaseB = 0.37;
        chrPhase = 0.0;
        dblHp.reset(); dblLp.reset();
        chrHp.reset(); chrLp.reset();
    }

    // Accumulates parallel stereo return into wetAccumL / wetAccumR from dryLeadL / dryLeadR
    void processParallel(const float* dryL, const float* dryR,
                         float* wetAccumL, float* wetAccumR,
                         int numSamples, const Params& p, float macroWidthMul = 1.0f) noexcept
    {
        if (numSamples <= 0 || maxDelaySamples < 32)
            return;

        const float effDblSend = p.dblBypass ? 0.0f : std::clamp(p.dblSend * macroWidthMul, 0.0f, 1.0f);
        const float effChrSend = p.chrBypass ? 0.0f : std::clamp(p.chrSend * macroWidthMul, 0.0f, 1.0f);

        if (effDblSend <= 0.001f && effChrSend <= 0.001f)
            return;

        // Doubler vocal-pocket filters (rolls off sub mud <180Hz and harsh sibilance >8.5kHz!)
        dblHp.makeHighPass(sampleRate, 185.0, 0.707);
        dblLp.makeLowPass(sampleRate, 8200.0, 0.707);

        // Chorus vintage BBD warmth filters
        chrHp.makeHighPass(sampleRate, 150.0, 0.707);
        const double bbdCutoff = 14000.0 * std::pow(3200.0 / 14000.0, std::clamp(static_cast<double>(p.chrWarmth), 0.0, 1.0));
        chrLp.makeLowPass(sampleRate, bbdCutoff, 0.707);

        const double dblIncA = (0.28 + 0.55 * p.dblDetune) / sampleRate;
        const double dblIncB = (0.33 + 0.62 * p.dblDetune) / sampleRate;
        const double chrInc  = std::clamp(static_cast<double>(p.chrRateHz), 0.08, 6.0) / sampleRate;

        const float baseDblSampL = static_cast<float>(p.dblDelayMs * 0.001 * sampleRate);
        const float baseDblSampR = static_cast<float>((p.dblDelayMs * 1.32f + 3.2f) * 0.001 * sampleRate);
        const float dblModDepth  = static_cast<float>((0.0004 + 0.0024 * p.dblDetune) * sampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = dryL[i];
            const float inR = (dryR != nullptr) ? dryR[i] : inL;
            const float mono = 0.5f * (inL + inR);

            // ---------------- 1. H3000 STUDIO DOUBLER ----------------
            if (effDblSend > 0.001f)
            {
                float fIn = dblHp.processSample(0, mono);
                fIn = dblLp.processSample(0, fIn);
                dblBufL[static_cast<size_t>(writePos)] = fIn;
                dblBufR[static_cast<size_t>(writePos)] = fIn;

                dblPhaseA += dblIncA; if (dblPhaseA >= 1.0) dblPhaseA -= 1.0;
                dblPhaseB += dblIncB; if (dblPhaseB >= 1.0) dblPhaseB -= 1.0;

                // Dual smooth saw/sine crossfaded micro-pitch modulation
                const float modL = static_cast<float>(std::sin(2.0 * voxdsp::kPi * dblPhaseA));
                const float modR = static_cast<float>(-std::sin(2.0 * voxdsp::kPi * dblPhaseB));

                const float dL = readInterp(dblBufL, writePos, baseDblSampL + modL * dblModDepth);
                const float dR = readInterp(dblBufR, writePos, baseDblSampR + modR * dblModDepth);

                const float mid  = 0.5f * (dL + dR);
                const float side = 0.5f * (dL - dR) * p.dblWidth;
                wetAccumL[i] += (mid + side) * effDblSend * 0.85f;
                wetAccumR[i] += (mid - side) * effDblSend * 0.85f;
            }

            // ---------------- 2. 4-MODE VINTAGE CHORUS ----------------
            if (effChrSend > 0.001f)
            {
                float cL = chrHp.processSample(0, inL);
                float cR = chrHp.processSample(1, inR);
                if (p.chrMode == 2) // Boss CE-1 warm pre-saturation
                {
                    cL = std::tanh(cL * 1.35f) * 0.82f;
                    cR = std::tanh(cR * 1.35f) * 0.82f;
                }
                chrBufL[static_cast<size_t>(writePos)] = cL;
                chrBufR[static_cast<size_t>(writePos)] = cR;

                chrPhase += chrInc;
                if (chrPhase >= 1.0) chrPhase -= 1.0;

                float outL = 0.0f, outR = 0.0f;
                const float depth = std::clamp(p.chrDepth, 0.0f, 1.0f);

                if (p.chrMode == 0) // Juno-60 BBD Triangle Quadrature
                {
                    auto tri = [](double ph) noexcept -> float {
                        ph -= std::floor(ph);
                        return static_cast<float>(ph < 0.5 ? (4.0 * ph - 1.0) : (3.0 - 4.0 * ph));
                    };
                    const float base = static_cast<float>(0.0065 * sampleRate);
                    const float span = static_cast<float>(0.0038 * depth * sampleRate);
                    outL = readInterp(chrBufL, writePos, base + tri(chrPhase) * span);
                    outR = readInterp(chrBufR, writePos, base + tri(chrPhase + 0.5) * span);
                }
                else if (p.chrMode == 1) // Dimension D SDD-320 (Cross-phased subtle 3D motionless widener!)
                {
                    auto tri = [](double ph) noexcept -> float {
                        ph -= std::floor(ph);
                        return static_cast<float>(ph < 0.5 ? (4.0 * ph - 1.0) : (3.0 - 4.0 * ph));
                    };
                    const float base = static_cast<float>(0.0078 * sampleRate);
                    const float span = static_cast<float>(0.0022 * depth * sampleRate);
                    const float v1 = readInterp(chrBufL, writePos, base + tri(chrPhase * 0.55) * span);
                    const float v2 = readInterp(chrBufR, writePos, base * 1.18f - tri(chrPhase * 0.55 + 0.25) * span);
                    // Dimension D cross-feed high-pass matrix cancels pitch drift while widening stereo image!
                    outL = v1 - 0.35f * v2;
                    outR = v2 - 0.35f * v1;
                }
                else if (p.chrMode == 2) // Boss CE-1 Lush Sine
                {
                    const float base = static_cast<float>(0.0095 * sampleRate);
                    const float span = static_cast<float>(0.0048 * depth * sampleRate);
                    const float s1 = static_cast<float>(std::sin(2.0 * voxdsp::kPi * chrPhase));
                    const float s2 = static_cast<float>(std::cos(2.0 * voxdsp::kPi * chrPhase));
                    outL = readInterp(chrBufL, writePos, base + s1 * span);
                    outR = readInterp(chrBufR, writePos, base + s2 * span);
                }
                else // Tri-Chorus 3-Phase 120-deg Ensemble
                {
                    const float base = static_cast<float>(0.0085 * sampleRate);
                    const float span = static_cast<float>(0.0042 * depth * sampleRate);
                    const float p0   = static_cast<float>(std::sin(2.0 * voxdsp::kPi * chrPhase));
                    const float p120 = static_cast<float>(std::sin(2.0 * voxdsp::kPi * (chrPhase + 1.0 / 3.0)));
                    const float p240 = static_cast<float>(std::sin(2.0 * voxdsp::kPi * (chrPhase + 2.0 / 3.0)));
                    const float v0 = readInterp(chrBufL, writePos, base + p0 * span);
                    const float v1 = readInterp(chrBufR, writePos, base * 1.12f + p120 * span);
                    const float v2 = 0.5f * (readInterp(chrBufL, writePos, base * 1.24f + p240 * span)
                                           + readInterp(chrBufR, writePos, base * 1.24f + p240 * span));
                    outL = 0.65f * v0 + 0.45f * v2;
                    outR = 0.65f * v1 + 0.45f * v2;
                }

                outL = chrLp.processSample(0, outL);
                outR = chrLp.processSample(1, outR);

                const float mid  = 0.5f * (outL + outR);
                const float side = 0.5f * (outL - outR) * p.chrWidth;
                wetAccumL[i] += (mid + side) * effChrSend * 0.90f;
                wetAccumR[i] += (mid - side) * effChrSend * 0.90f;
            }

            writePos = (writePos + 1) % maxDelaySamples;
        }
    }

private:
    float readInterp(const std::vector<float>& buf, int wPos, float delaySamples) const noexcept
    {
        delaySamples = std::clamp(delaySamples, 1.0f, static_cast<float>(maxDelaySamples - 3));
        float readF = static_cast<float>(wPos) - delaySamples;
        while (readF < 0.0f)
            readF += static_cast<float>(maxDelaySamples);
        const int i0 = static_cast<int>(readF) % maxDelaySamples;
        const int i1 = (i0 + 1) % maxDelaySamples;
        const float frac = readF - std::floor(readF);
        return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
    }

    double sampleRate = 48000.0;
    int maxDelaySamples = 4800;
    int writePos = 0;
    double dblPhaseA = 0.0, dblPhaseB = 0.37;
    double chrPhase = 0.0;

    std::vector<float> dblBufL, dblBufR;
    std::vector<float> chrBufL, chrBufR;
    voxdsp::BiquadFilter dblHp, dblLp, chrHp, chrLp;
};

} // namespace apexdsp
