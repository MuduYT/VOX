#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace apexdsp
{

// Internal Parallel Modulation FX Bus:
// 1. Studio Micro-Doubler (Dual cross-detuned Haas vocal widener with Cubic Hermite interpolation)
// 2. Versatile 4-Mode Vintage Hardware Chorus (Zero-click phase accumulators + Cubic Hermite BBD read):
//    - Mode 0: BBD-60 I+II (Warm BBD triangle quadrature stereo chorus)
//    - Mode 1: Dim-D 320 (Cross-mixed motionless 3D vocal widener with independent LFO phase!)
//    - Mode 2: Analog CE Lush (Rich warm pre-emphasized sine chorus)
//    - Mode 3: Tri-Chorus Ensemble (3-phase 120-deg lush stereo cloud)
class ParallelModulationFX
{
public:
    struct Params
    {
        bool dblBypass = false;
        float dblSend = 0.18f;
        float dblDetune = 0.45f;
        float dblDelayMs = 14.0f;
        float dblWidth = 0.90f;

        bool chrBypass = false;
        int chrMode = 1;
        float chrSend = 0.15f;
        float chrRateHz = 0.65f;
        float chrDepth = 0.50f;
        float chrWarmth = 0.45f;
        float chrWidth = 1.0f;
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        maxDelaySamples = static_cast<int>(sampleRate * 0.100) + 24;
        dblBufL.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        dblBufR.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        chrBufL.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
        chrBufR.assign(static_cast<size_t>(maxDelaySamples), 0.0f);

        dblHp.makeHighPass(sampleRate, 185.0, 0.707);
        dblLp.makeLowPass(sampleRate, 8200.0, 0.707);
        chrHp.makeHighPass(sampleRate, 150.0, 0.707);
        paramSmooth = static_cast<float>(std::exp(-1.0 / (0.025 * sampleRate)));
        sendSmooth  = static_cast<float>(std::exp(-1.0 / (0.008 * sampleRate)));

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
        dimPhase = 0.0;
        smoothedDblMs = 14.0f;
        smoothedWarmth = -1.0f;
        smoothedDblOut = 0.0f; smoothedDblIn = 0.0f;
        smoothedChrOut = 0.0f; smoothedChrIn = 0.0f;
        dblDrainRem = 0; chrDrainRem = 0;
        firstBlock = true;
        dblHp.reset(); dblLp.reset();
        chrHp.reset(); chrLp.reset();
    }

    void processParallel(const float* dryL, const float* dryR,
                         float* wetAccumL, float* wetAccumR,
                         int numSamples, const Params& p, float macroWidthMul = 1.0f) noexcept
    {
        if (numSamples <= 0 || maxDelaySamples < 32)
            return;

        const float clampMacro = std::clamp(macroWidthMul, 0.0f, 2.0f);
        const float targetDblOut = std::clamp(p.dblSend * clampMacro, 0.0f, 1.0f);
        const float targetChrOut = std::clamp(p.chrSend * clampMacro, 0.0f, 1.0f);
        const float targetDblIn  = (!p.dblBypass && targetDblOut > 0.0005f) ? 1.0f : 0.0f;
        const float targetChrIn  = (!p.chrBypass && targetChrOut > 0.0005f) ? 1.0f : 0.0f;

        if (firstBlock)
        {
            smoothedDblMs  = p.dblDelayMs;
            smoothedDblOut = targetDblOut; smoothedDblIn = targetDblIn;
            smoothedChrOut = targetChrOut; smoothedChrIn = targetChrIn;
            firstBlock = false;
        }

        if (targetDblIn > 0.0f) dblDrainRem = maxDelaySamples + 64;
        if (targetChrIn > 0.0f) chrDrainRem = maxDelaySamples + 64;

        if (dblDrainRem <= 0 && chrDrainRem <= 0 && smoothedDblOut <= 1.0e-5f && smoothedChrOut <= 1.0e-5f)
            return;

        const float targetWarmth = std::clamp(p.chrWarmth, 0.0f, 1.0f);
        if (std::abs(targetWarmth - smoothedWarmth) > 0.004f)
        {
            smoothedWarmth = (smoothedWarmth < 0.0f) ? targetWarmth : (0.75f * smoothedWarmth + 0.25f * targetWarmth);
            const double bbdCutoff = 14000.0 * std::pow(3200.0 / 14000.0, static_cast<double>(smoothedWarmth));
            chrLp.makeLowPass(sampleRate, bbdCutoff, 0.707);
        }

        const double dblIncA = (0.28 + 0.55 * p.dblDetune) / sampleRate;
        const double dblIncB = (0.33 + 0.62 * p.dblDetune) / sampleRate;
        const double chrInc  = std::clamp(static_cast<double>(p.chrRateHz), 0.08, 6.0) / sampleRate;
        const double dimInc  = chrInc * 0.55; // Dedicated wrapping accumulator fixes LFO wrap click!
        const float dblModDepth = static_cast<float>((0.0004 + 0.0024 * p.dblDetune) * sampleRate);

        auto tri = [](double ph) noexcept -> float {
            ph -= std::floor(ph);
            return static_cast<float>(ph < 0.5 ? (4.0 * ph - 1.0) : (3.0 - 4.0 * ph));
        };

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = dryL[i];
            const float inR = (dryR != nullptr) ? dryR[i] : inL;
            const float mono = 0.5f * (inL + inR);

            smoothedDblOut = sendSmooth * smoothedDblOut + (1.0f - sendSmooth) * targetDblOut;
            smoothedDblIn  = sendSmooth * smoothedDblIn  + (1.0f - sendSmooth) * targetDblIn;
            smoothedChrOut = sendSmooth * smoothedChrOut + (1.0f - sendSmooth) * targetChrOut;
            smoothedChrIn  = sendSmooth * smoothedChrIn  + (1.0f - sendSmooth) * targetChrIn;

            // ---------------- 1. STUDIO MICRO-DOUBLER ----------------
            if (dblDrainRem > 0 || smoothedDblIn > 1.0e-5f)
            {
                if (targetDblIn <= 0.0f && dblDrainRem > 0) --dblDrainRem;
                smoothedDblMs = paramSmooth * smoothedDblMs + (1.0f - paramSmooth) * std::clamp(p.dblDelayMs, 5.0f, 35.0f);
                const float baseDblSampL = static_cast<float>(smoothedDblMs * 0.001f * sampleRate);
                const float baseDblSampR = static_cast<float>((smoothedDblMs * 1.32f + 3.2f) * 0.001f * sampleRate);

                float fIn = dblHp.processSample(0, mono * smoothedDblIn);
                fIn = dblLp.processSample(0, fIn);
                dblBufL[static_cast<size_t>(writePos)] = fIn;
                dblBufR[static_cast<size_t>(writePos)] = fIn;

                dblPhaseA += dblIncA; if (dblPhaseA >= 1.0) dblPhaseA -= 1.0;
                dblPhaseB += dblIncB; if (dblPhaseB >= 1.0) dblPhaseB -= 1.0;

                const float modL = static_cast<float>(std::sin(2.0 * voxdsp::kPi * dblPhaseA));
                const float modR = static_cast<float>(-std::sin(2.0 * voxdsp::kPi * dblPhaseB));

                const float dL = readHermite(dblBufL, writePos, baseDblSampL + modL * dblModDepth);
                const float dR = readHermite(dblBufR, writePos, baseDblSampR + modR * dblModDepth);

                if (smoothedDblOut > 1.0e-6f)
                {
                    const float mid  = 0.5f * (dL + dR);
                    const float side = 0.5f * (dL - dR) * std::clamp(p.dblWidth, 0.0f, 1.0f);
                    wetAccumL[i] += (mid + side) * smoothedDblOut * 0.85f;
                    wetAccumR[i] += (mid - side) * smoothedDblOut * 0.85f;
                }
            }
            else
            {
                dblBufL[static_cast<size_t>(writePos)] = 0.0f;
                dblBufR[static_cast<size_t>(writePos)] = 0.0f;
            }

            // ---------------- 2. 4-MODE VINTAGE CHORUS ----------------
            if (chrDrainRem > 0 || smoothedChrIn > 1.0e-5f)
            {
                if (targetChrIn <= 0.0f && chrDrainRem > 0) --chrDrainRem;
                float cL = chrHp.processSample(0, inL * smoothedChrIn);
                float cR = chrHp.processSample(1, inR * smoothedChrIn);
                if (p.chrMode == 2)
                {
                    cL = std::tanh(cL * 1.35f) * 0.82f;
                    cR = std::tanh(cR * 1.35f) * 0.82f;
                }
                chrBufL[static_cast<size_t>(writePos)] = cL;
                chrBufR[static_cast<size_t>(writePos)] = cR;

                chrPhase += chrInc; if (chrPhase >= 1.0) chrPhase -= 1.0;
                dimPhase += dimInc; if (dimPhase >= 1.0) dimPhase -= 1.0;

                float outL = 0.0f, outR = 0.0f;
                const float depth = std::clamp(p.chrDepth, 0.0f, 1.0f);

                if (p.chrMode == 0) // BBD-60 Triangle Quadrature
                {
                    const float base = static_cast<float>(0.0065 * sampleRate);
                    const float span = static_cast<float>(0.0038 * depth * sampleRate);
                    outL = readHermite(chrBufL, writePos, base + tri(chrPhase) * span);
                    outR = readHermite(chrBufR, writePos, base + tri(chrPhase + 0.5) * span);
                }
                else if (p.chrMode == 1) // Dim-D 320 Cross-Phased Motionless 3D Widener
                {
                    const float base = static_cast<float>(0.0078 * sampleRate);
                    const float span = static_cast<float>(0.0022 * depth * sampleRate);
                    const float v1 = readHermite(chrBufL, writePos, base + tri(dimPhase) * span);
                    const float v2 = readHermite(chrBufR, writePos, base * 1.18f - tri(dimPhase + 0.25) * span);
                    outL = v1 - 0.35f * v2;
                    outR = v2 - 0.35f * v1;
                }
                else if (p.chrMode == 2) // Analog CE Lush Sine
                {
                    const float base = static_cast<float>(0.0095 * sampleRate);
                    const float span = static_cast<float>(0.0048 * depth * sampleRate);
                    const float s1 = static_cast<float>(std::sin(2.0 * voxdsp::kPi * chrPhase));
                    const float s2 = static_cast<float>(std::cos(2.0 * voxdsp::kPi * chrPhase));
                    outL = readHermite(chrBufL, writePos, base + s1 * span);
                    outR = readHermite(chrBufR, writePos, base + s2 * span);
                }
                else // Tri-Chorus 3-Phase 120-deg Ensemble
                {
                    const float base = static_cast<float>(0.0085 * sampleRate);
                    const float span = static_cast<float>(0.0042 * depth * sampleRate);
                    const float p0   = static_cast<float>(std::sin(2.0 * voxdsp::kPi * chrPhase));
                    const float p120 = static_cast<float>(std::sin(2.0 * voxdsp::kPi * (chrPhase + 1.0 / 3.0)));
                    const float p240 = static_cast<float>(std::sin(2.0 * voxdsp::kPi * (chrPhase + 2.0 / 3.0)));
                    const float v0 = readHermite(chrBufL, writePos, base + p0 * span);
                    const float v1 = readHermite(chrBufR, writePos, base * 1.12f + p120 * span);
                    const float v2 = 0.5f * (readHermite(chrBufL, writePos, base * 1.24f + p240 * span)
                                           + readHermite(chrBufR, writePos, base * 1.24f + p240 * span));
                    outL = 0.65f * v0 + 0.45f * v2;
                    outR = 0.65f * v1 + 0.45f * v2;
                }

                outL = chrLp.processSample(0, outL);
                outR = chrLp.processSample(1, outR);

                if (smoothedChrOut > 1.0e-6f)
                {
                    const float mid  = 0.5f * (outL + outR);
                    const float side = 0.5f * (outL - outR) * std::clamp(p.chrWidth, 0.0f, 1.0f);
                    wetAccumL[i] += (mid + side) * smoothedChrOut * 0.90f;
                    wetAccumR[i] += (mid - side) * smoothedChrOut * 0.90f;
                }
            }
            else
            {
                chrBufL[static_cast<size_t>(writePos)] = 0.0f;
                chrBufR[static_cast<size_t>(writePos)] = 0.0f;
            }

            writePos = (writePos + 1) % maxDelaySamples;
        }
    }

private:
    // 4-point Cubic Hermite interpolation prevents HF dulling on modulated chorus/doubler lines
    float readHermite(const std::vector<float>& buf, int wPos, float delaySamples) const noexcept
    {
        delaySamples = std::clamp(delaySamples, 2.0f, static_cast<float>(maxDelaySamples - 4));
        float readF = static_cast<float>(wPos) - delaySamples;
        while (readF < 0.0f)
            readF += static_cast<float>(maxDelaySamples);

        const int i1 = static_cast<int>(readF);
        const float f = readF - static_cast<float>(i1);

        const int i0 = (i1 - 1 + maxDelaySamples) % maxDelaySamples;
        const int idx1 = i1 % maxDelaySamples;
        const int i2 = (i1 + 1) % maxDelaySamples;
        const int i3 = (i1 + 2) % maxDelaySamples;

        const float y0 = buf[static_cast<size_t>(i0)];
        const float y1 = buf[static_cast<size_t>(idx1)];
        const float y2 = buf[static_cast<size_t>(i2)];
        const float y3 = buf[static_cast<size_t>(i3)];

        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + c0;
    }

    double sampleRate = 48000.0;
    int maxDelaySamples = 4800;
    int writePos = 0;
    double dblPhaseA = 0.0, dblPhaseB = 0.37;
    double chrPhase = 0.0, dimPhase = 0.0;
    float paramSmooth = 0.999f, sendSmooth = 0.995f;
    float smoothedDblMs = 14.0f;
    float smoothedWarmth = -1.0f;
    float smoothedDblOut = 0.0f, smoothedDblIn = 0.0f;
    float smoothedChrOut = 0.0f, smoothedChrIn = 0.0f;
    int dblDrainRem = 0, chrDrainRem = 0;
    bool firstBlock = true;

    std::vector<float> dblBufL, dblBufR;
    std::vector<float> chrBufL, chrBufR;
    voxdsp::BiquadFilter dblHp, dblLp, chrHp, chrLp;
};

} // namespace apexdsp
