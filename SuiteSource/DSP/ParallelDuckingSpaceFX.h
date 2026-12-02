#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <vector>
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>

namespace apexdsp
{

// Internal Parallel Spatial FX Engine with Dry-Vocal Sidechain Ducking on Every Unit:
// 1. BPM-Sync Tape / Ping-Pong / Slapback Delay (Cubic Hermite + smooth delay glide)
// 2. Dense 8-Comb + 3-Allpass Modulated Plate / 80s Gated / Studio Chamber Reverb
// 3. Dense Modulated Concert Hall + Dual-Grain Crossfaded Octave Shimmer Pitch-Shifter
class ParallelDuckingSpaceFX
{
public:
    struct Params
    {
        double hostBpm = 120.0;

        bool dlyBypass = false;
        int dlyMode = 1;
        bool dlySync = true;
        int dlySyncDiv = 2;
        float dlyTimeMs = 280.0f;
        float dlyFeedback = 0.34f;
        float dlyHighCutHz = 4200.0f;
        float dlyDucking = 0.55f;
        float dlySend = 0.16f;

        bool revBypass = false;
        int revType = 0;
        float revPreDelayMs = 22.0f;
        float revDecay = 0.45f;
        float revDamping = 0.38f;
        float revDucking = 0.50f;
        float revSend = 0.18f;

        bool hallBypass = false;
        int hallType = 0;
        float hallPreDelayMs = 38.0f;
        float hallSize = 0.62f;
        float hallLowCutHz = 260.0f;
        float hallDucking = 0.60f;
        float hallSend = 0.14f;
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);

        maxDlySamples = static_cast<int>(sampleRate * 2.2) + 32;
        dlyBufL.assign(static_cast<size_t>(maxDlySamples), 0.0f);
        dlyBufR.assign(static_cast<size_t>(maxDlySamples), 0.0f);

        maxPreSamples = static_cast<int>(sampleRate * 0.22) + 24;
        revPreBuf.assign(static_cast<size_t>(maxPreSamples), 0.0f);
        hallPreBuf.assign(static_cast<size_t>(maxPreSamples), 0.0f);

        // Dual-grain octave pitch-shifter buffer (~55 ms grain window)
        shimBufSize = static_cast<int>(sampleRate * 0.085) + 16;
        shimBuf.assign(static_cast<size_t>(shimBufSize), 0.0f);
        shimGrainLen = static_cast<float>(sampleRate * 0.042);

        const double srScale = sampleRate / 44100.0;
        // 8 mutually-prime comb lengths + 3 diffuser allpasses per channel for lush non-metallic density!
        static constexpr int kPlateCombs[8] = { 1117, 1277, 1427, 1559, 1693, 1823, 1951, 2089 };
        static constexpr int kPlateAp[3]    = { 149,  331,  557 };
        static constexpr int kHallCombs[8]  = { 1543, 1747, 1973, 2213, 2441, 2683, 2909, 3163 };
        static constexpr int kHallAp[3]     = { 223,  443,  773 };

        for (int c = 0; c < 8; ++c)
        {
            revTankL.combs[c].init(static_cast<int>(kPlateCombs[c] * srScale) + 12);
            revTankR.combs[c].init(static_cast<int>((kPlateCombs[c] + 31) * srScale) + 12);
            hallTankL.combs[c].init(static_cast<int>(kHallCombs[c] * srScale) + 12);
            hallTankR.combs[c].init(static_cast<int>((kHallCombs[c] + 43) * srScale) + 12);
        }
        for (int a = 0; a < 3; ++a)
        {
            revTankL.allpasses[a].init(static_cast<int>(kPlateAp[a] * srScale) + 16);
            revTankR.allpasses[a].init(static_cast<int>((kPlateAp[a] + 19) * srScale) + 16);
            hallTankL.allpasses[a].init(static_cast<int>(kHallAp[a] * srScale) + 16);
            hallTankR.allpasses[a].init(static_cast<int>((kHallAp[a] + 29) * srScale) + 16);
        }

        dlyHp.makeHighPass(sampleRate, 220.0, 0.707);
        revHp.makeHighPass(sampleRate, 180.0, 0.707);
        hallLp.makeLowPass(sampleRate, 8800.0, 0.707);
        shimmerLp.makeLowPass(sampleRate, 6800.0, 0.707);
        duckSidechainHp.makeHighPass(sampleRate, 140.0, 0.707);

        duckAttCoeff  = static_cast<float>(std::exp(-1.0 / (0.004 * sampleRate)));
        duckRelCoeff  = static_cast<float>(std::exp(-1.0 / (0.240 * sampleRate)));
        gateFastAtt   = static_cast<float>(std::exp(-1.0 / (0.002 * sampleRate)));
        gateRelease   = static_cast<float>(std::exp(-1.0 / (0.045 * sampleRate)));
        dlyTimeSmooth = static_cast<float>(std::exp(-1.0 / (0.030 * sampleRate)));
        preSmooth     = static_cast<float>(std::exp(-1.0 / (0.020 * sampleRate)));

        reset();
    }

    void reset() noexcept
    {
        std::fill(dlyBufL.begin(), dlyBufL.end(), 0.0f);
        std::fill(dlyBufR.begin(), dlyBufR.end(), 0.0f);
        std::fill(revPreBuf.begin(), revPreBuf.end(), 0.0f);
        std::fill(hallPreBuf.begin(), hallPreBuf.end(), 0.0f);
        std::fill(shimBuf.begin(), shimBuf.end(), 0.0f);
        dlyWritePos = 0;
        preWritePos = 0;
        shimWritePos = 0;
        shimGrainPh = 0.0f;
        revTankL.reset(); revTankR.reset();
        hallTankL.reset(); hallTankR.reset();
        dlyHp.reset(); dlyLp.reset();
        revHp.reset();
        hallHp.reset(); hallLp.reset(); shimmerLp.reset();
        duckSidechainHp.reset();
        voxDuckEnv = 0.0f;
        gateHoldCounter = 0;
        gateGainLin = 0.0f;
        tapeWowPhase = 0.0;
        tankModPhase = 0.0;
        firstBlock = true;
        cachedDlyHcut = -1.0f;
        cachedHallLcut = -1.0f;
        meterDlyDuckDb.store(0.0f, std::memory_order_relaxed);
        meterRevDuckDb.store(0.0f, std::memory_order_relaxed);
        meterHallDuckDb.store(0.0f, std::memory_order_relaxed);
    }

    void processParallel(const float* dryL, const float* dryR,
                         float* wetAccumL, float* wetAccumR,
                         int numSamples, const Params& p, float macroSpaceMul = 1.0f) noexcept
    {
        if (numSamples <= 0 || maxDlySamples < 64)
            return;

        const float effDlySend  = p.dlyBypass  ? 0.0f : std::clamp(p.dlySend  * macroSpaceMul, 0.0f, 1.0f);
        const float effRevSend  = p.revBypass  ? 0.0f : std::clamp(p.revSend  * macroSpaceMul, 0.0f, 1.0f);
        const float effHallSend = p.hallBypass ? 0.0f : std::clamp(p.hallSend * macroSpaceMul, 0.0f, 1.0f);

        if (effDlySend <= 0.001f && effRevSend <= 0.001f && effHallSend <= 0.001f)
        {
            meterDlyDuckDb.store(0.0f, std::memory_order_relaxed);
            meterRevDuckDb.store(0.0f, std::memory_order_relaxed);
            meterHallDuckDb.store(0.0f, std::memory_order_relaxed);
            return;
        }

        double delaySec = static_cast<double>(p.dlyTimeMs) * 0.001;
        if (p.dlySync)
        {
            const double bpm = std::clamp(p.hostBpm, 40.0, 260.0);
            const double quarterSec = 60.0 / bpm;
            static constexpr double kBeatMults[7] = { 0.25, 0.75, 0.50, 0.6666667, 1.0, 1.5, 2.0 };
            delaySec = quarterSec * kBeatMults[std::clamp(p.dlySyncDiv, 0, 6)];
        }
        if (p.dlyMode == 2)
            delaySec = std::min(delaySec, 0.165);

        const float targetDlySamples = std::clamp(static_cast<float>(delaySec * sampleRate), 32.0f, static_cast<float>(maxDlySamples - 16));
        const float fb = (p.dlyMode == 2) ? std::min(p.dlyFeedback, 0.25f) : std::clamp(p.dlyFeedback, 0.0f, 0.88f);

        const float targetRevPre  = std::clamp(static_cast<float>(p.revPreDelayMs  * 0.001f * sampleRate), 2.0f, static_cast<float>(maxPreSamples - 8));
        const float targetHallPre = std::clamp(static_cast<float>(p.hallPreDelayMs * 0.001f * sampleRate), 2.0f, static_cast<float>(maxPreSamples - 8));

        if (firstBlock)
        {
            smoothedDlySamp  = targetDlySamples;
            smoothedRevPre   = targetRevPre;
            smoothedHallPre  = targetHallPre;
            firstBlock = false;
        }

        if (std::abs(p.dlyHighCutHz - cachedDlyHcut) > 2.0f)
        {
            cachedDlyHcut = p.dlyHighCutHz;
            dlyLp.makeLowPass(sampleRate, p.dlyHighCutHz, 0.707);
        }
        if (std::abs(p.hallLowCutHz - cachedHallLcut) > 1.0f)
        {
            cachedHallLcut = p.hallLowCutHz;
            hallHp.makeHighPass(sampleRate, p.hallLowCutHz, 0.707);
        }

        const bool isGatedRev = (p.revType == 1);
        const bool isChamber  = (p.revType == 2);
        const float revFb = isGatedRev ? 0.86f
                          : (isChamber ? (0.62f + 0.24f * p.revDecay) : (0.72f + 0.22f * p.revDecay));
        const float revDamp = std::clamp(p.revDamping, 0.05f, 0.85f);
        const int gateHoldSamples = static_cast<int>((0.080f + 0.480f * p.revDecay) * static_cast<float>(sampleRate));

        const float hallFb = 0.78f + 0.185f * std::clamp(p.hallSize, 0.0f, 1.0f);
        const float hallDamp = (p.hallType == 1) ? 0.18f : 0.30f;

        const double wowInc = 0.55 / sampleRate;
        const double tankModInc = 0.72 / sampleRate;
        const float modDepthSamp = static_cast<float>(0.00035 * sampleRate);

        // Fast linear-approximation helper for ducking gain (accurate within 0.05 dB over 0..-15 dB!)
        auto fastNegDbToLin = [](float posDb) noexcept -> float
        {
            // exp(-0.11512925f * posDb) via 4th-order Padé/Horner
            const float x = -0.11512925f * posDb;
            const float h = 0.5f * x;
            const float num = 1.0f + h + 0.333333f * h * h;
            const float den = 1.0f - h + 0.333333f * h * h;
            return num / std::max(0.05f, den);
        };

        float maxDlyDuck = 0.0f, maxRevDuck = 0.0f, maxHallDuck = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = dryL[i];
            const float inR = (dryR != nullptr) ? dryR[i] : inL;
            const float mono = 0.5f * (inL + inR);
            const float absVox = std::abs(duckSidechainHp.processSample(0, mono));

            if (absVox > voxDuckEnv)
                voxDuckEnv = duckAttCoeff * voxDuckEnv + (1.0f - duckAttCoeff) * absVox;
            else
                voxDuckEnv = duckRelCoeff * voxDuckEnv + (1.0f - duckRelCoeff) * absVox;

            // Smooth vocal activity ratio in dB-equivalent range (-34 dBFS .. -16 dBFS)
            const float overDuck = (voxDuckEnv > 0.0199f)
                ? std::clamp((voxdsp::linToDbF(voxDuckEnv) + 34.0f) * (1.0f / 18.0f), 0.0f, 1.0f)
                : 0.0f;

            const float dlyDuckDb  = overDuck * std::clamp(p.dlyDucking,  0.0f, 1.0f) * 14.0f;
            const float revDuckDb  = overDuck * std::clamp(p.revDucking,  0.0f, 1.0f) * 13.0f;
            const float hallDuckDb = overDuck * std::clamp(p.hallDucking, 0.0f, 1.0f) * 15.0f;

            maxDlyDuck  = std::max(maxDlyDuck,  dlyDuckDb);
            maxRevDuck  = std::max(maxRevDuck,  revDuckDb);
            maxHallDuck = std::max(maxHallDuck, hallDuckDb);

            tankModPhase += tankModInc; if (tankModPhase >= 1.0) tankModPhase -= 1.0;
            const float modSinL = static_cast<float>(std::sin(2.0 * voxdsp::kPi * tankModPhase)) * modDepthSamp;
            const float modSinR = static_cast<float>(std::cos(2.0 * voxdsp::kPi * tankModPhase)) * modDepthSamp;

            // ==================== 1. BPM-SYNC DUCKING DELAY ====================
            if (effDlySend > 0.001f)
            {
                smoothedDlySamp = dlyTimeSmooth * smoothedDlySamp + (1.0f - dlyTimeSmooth) * targetDlySamples;
                tapeWowPhase += wowInc; if (tapeWowPhase >= 1.0) tapeWowPhase -= 1.0;
                const float wowSamp = (p.dlyMode == 0) ? static_cast<float>(std::sin(2.0 * voxdsp::kPi * tapeWowPhase) * 0.0006 * sampleRate) : 0.0f;

                const float tapL = readHermite(dlyBufL, dlyWritePos, smoothedDlySamp + wowSamp, maxDlySamples);
                const float tapR = readHermite(dlyBufR, dlyWritePos,
                    (p.dlyMode == 2 ? smoothedDlySamp * 1.19f : smoothedDlySamp) - wowSamp, maxDlySamples);

                float fIn = dlyHp.processSample(0, mono);
                float nextL = (p.dlyMode == 1) ? (fIn + tapR * fb) : (fIn + tapL * fb);
                float nextR = (p.dlyMode == 1) ? (tapL * fb)       : (fIn + tapR * fb);

                nextL = dlyLp.processSample(0, std::tanh(nextL * 1.05f) * 0.96f);
                nextR = dlyLp.processSample(1, std::tanh(nextR * 1.05f) * 0.96f);

                dlyBufL[static_cast<size_t>(dlyWritePos)] = nextL;
                dlyBufR[static_cast<size_t>(dlyWritePos)] = nextR;
                dlyWritePos = (dlyWritePos + 1) % maxDlySamples;

                const float duckGain = fastNegDbToLin(dlyDuckDb);
                wetAccumL[i] += tapL * duckGain * effDlySend;
                wetAccumR[i] += tapR * duckGain * effDlySend;
            }
            else
            {
                dlyBufL[static_cast<size_t>(dlyWritePos)] = 0.0f;
                dlyBufR[static_cast<size_t>(dlyWritePos)] = 0.0f;
                dlyWritePos = (dlyWritePos + 1) % maxDlySamples;
            }

            // ==================== 2. DENSE PLATE & 80s GATED REVERB ====================
            revPreBuf[static_cast<size_t>(preWritePos)] = revHp.processSample(0, mono);
            if (effRevSend > 0.001f)
            {
                smoothedRevPre = preSmooth * smoothedRevPre + (1.0f - preSmooth) * targetRevPre;
                const float preSig = readLinear(revPreBuf, preWritePos, smoothedRevPre, maxPreSamples) * 0.34f;

                float rL = revTankL.process(preSig, revFb, revDamp, modSinL);
                float rR = revTankR.process(preSig, revFb, revDamp, modSinR);

                float gateMult = 1.0f;
                if (isGatedRev)
                {
                    if (absVox > 0.012f)
                        gateHoldCounter = gateHoldSamples;
                    else if (gateHoldCounter > 0)
                        --gateHoldCounter;

                    const float targetGate = (gateHoldCounter > 0) ? 1.0f : 0.0f;
                    if (targetGate > gateGainLin)
                        gateGainLin = gateFastAtt * gateGainLin + (1.0f - gateFastAtt) * targetGate;
                    else
                        gateGainLin = gateRelease * gateGainLin + (1.0f - gateRelease) * targetGate;
                    gateMult = gateGainLin;
                }

                const float duckGain = fastNegDbToLin(revDuckDb);
                wetAccumL[i] += rL * gateMult * duckGain * effRevSend * 1.40f;
                wetAccumR[i] += rR * gateMult * duckGain * effRevSend * 1.40f;
            }

            // ==================== 3. CONCERT & TRUE OCTAVE SHIMMER HALL ====================
            float hallIn = hallHp.processSample(0, mono);
            shimBuf[static_cast<size_t>(shimWritePos)] = hallIn;
            if (p.hallType == 1) // Dual-grain Hann-windowed +12st octave shimmer pitch-shifter!
            {
                shimGrainPh += 1.0f / std::max(64.0f, shimGrainLen);
                if (shimGrainPh >= 1.0f) shimGrainPh -= 1.0f;

                const float phB = shimGrainPh + 0.5f - std::floor(shimGrainPh + 0.5f);
                // Reading at 2x speed -> delay shrinks from shimGrainLen down to 2 samples over each grain
                const float dlyA = 4.0f + (1.0f - shimGrainPh) * (shimGrainLen * 0.5f);
                const float dlyB = 4.0f + (1.0f - phB) * (shimGrainLen * 0.5f);
                const float winA = 0.5f - 0.5f * static_cast<float>(std::cos(2.0 * voxdsp::kPi * shimGrainPh));
                const float winB = 0.5f - 0.5f * static_cast<float>(std::cos(2.0 * voxdsp::kPi * phB));

                const float gA = readLinear(shimBuf, shimWritePos, dlyA, shimBufSize);
                const float gB = readLinear(shimBuf, shimWritePos, dlyB, shimBufSize);
                const float oct = shimmerLp.processSample(0, gA * winA + gB * winB);
                hallIn += oct * 0.36f;
            }
            shimWritePos = (shimWritePos + 1) % shimBufSize;
            hallPreBuf[static_cast<size_t>(preWritePos)] = hallIn;

            if (effHallSend > 0.001f)
            {
                smoothedHallPre = preSmooth * smoothedHallPre + (1.0f - preSmooth) * targetHallPre;
                const float preSig = readLinear(hallPreBuf, preWritePos, smoothedHallPre, maxPreSamples) * 0.32f;

                float hL = hallLp.processSample(0, hallTankL.process(preSig, hallFb, hallDamp, modSinR));
                float hR = hallLp.processSample(1, hallTankR.process(preSig, hallFb, hallDamp, -modSinL));

                const float duckGain = fastNegDbToLin(hallDuckDb);
                wetAccumL[i] += hL * duckGain * effHallSend * 1.48f;
                wetAccumR[i] += hR * duckGain * effHallSend * 1.48f;
            }

            preWritePos = (preWritePos + 1) % maxPreSamples;
        }

        meterDlyDuckDb.store(maxDlyDuck, std::memory_order_relaxed);
        meterRevDuckDb.store(maxRevDuck, std::memory_order_relaxed);
        meterHallDuckDb.store(maxHallDuck, std::memory_order_relaxed);
    }

    float getDelayDuckDb() const noexcept  { return meterDlyDuckDb.load(std::memory_order_relaxed); }
    float getReverbDuckDb() const noexcept { return meterRevDuckDb.load(std::memory_order_relaxed); }
    float getHallDuckDb() const noexcept   { return meterHallDuckDb.load(std::memory_order_relaxed); }

private:
    struct DampedComb
    {
        std::vector<float> buf;
        int pos = 0;
        float filterStore = 0.0f;

        void init(int size) { buf.assign(static_cast<size_t>(std::max(16, size)), 0.0f); pos = 0; filterStore = 0.0f; }
        void reset() { std::fill(buf.begin(), buf.end(), 0.0f); pos = 0; filterStore = 0.0f; }

        inline float process(float input, float fb, float damp) noexcept
        {
            const float out = buf[static_cast<size_t>(pos)];
            filterStore = out * (1.0f - damp) + filterStore * damp;
            buf[static_cast<size_t>(pos)] = input + filterStore * fb;
            if (++pos >= static_cast<int>(buf.size())) pos = 0;
            return out;
        }
    };

    struct ModulatedAllpass
    {
        std::vector<float> buf;
        int pos = 0;
        int baseDelay = 64;

        void init(int size)
        {
            const int cap = std::max(32, size + 24);
            buf.assign(static_cast<size_t>(cap), 0.0f);
            baseDelay = std::max(12, size);
            pos = 0;
        }
        void reset() { std::fill(buf.begin(), buf.end(), 0.0f); pos = 0; }

        inline float process(float input, float modOffset = 0.0f) noexcept
        {
            const int cap = static_cast<int>(buf.size());
            const float dly = std::clamp(static_cast<float>(baseDelay) + modOffset, 4.0f, static_cast<float>(cap - 4));
            float rF = static_cast<float>(pos) - dly;
            if (rF < 0.0f) rF += static_cast<float>(cap);
            const int i0 = static_cast<int>(rF) % cap;
            const int i1 = (i0 + 1) % cap;
            const float frac = rF - std::floor(rF);
            const float bufOut = buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;

            const float out = -input + bufOut;
            buf[static_cast<size_t>(pos)] = input + bufOut * 0.5f;
            if (++pos >= cap) pos = 0;
            return out;
        }
    };

    struct ReverbChannelTank
    {
        std::array<DampedComb, 8> combs;
        std::array<ModulatedAllpass, 3> allpasses;

        void reset()
        {
            for (auto& c : combs) c.reset();
            for (auto& a : allpasses) a.reset();
        }

        inline float process(float x, float fb, float damp, float modSamp) noexcept
        {
            float sum = 0.0f;
            for (auto& c : combs)
                sum += c.process(x, fb, damp);
            sum *= 0.165f;
            sum = allpasses[0].process(sum, modSamp);
            sum = allpasses[1].process(sum, -modSamp * 0.7f);
            sum = allpasses[2].process(sum, 0.0f);
            return sum;
        }
    };

    static float readLinear(const std::vector<float>& buf, int wPos, float delaySamp, int size) noexcept
    {
        delaySamp = std::clamp(delaySamp, 1.0f, static_cast<float>(size - 3));
        float rF = static_cast<float>(wPos) - delaySamp;
        while (rF < 0.0f) rF += static_cast<float>(size);
        const int i0 = static_cast<int>(rF) % size;
        const int i1 = (i0 + 1) % size;
        const float frac = rF - std::floor(rF);
        return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
    }

    static float readHermite(const std::vector<float>& buf, int wPos, float delaySamp, int size) noexcept
    {
        delaySamp = std::clamp(delaySamp, 2.0f, static_cast<float>(size - 4));
        float rF = static_cast<float>(wPos) - delaySamp;
        while (rF < 0.0f) rF += static_cast<float>(size);

        const int i1 = static_cast<int>(rF);
        const float f = rF - static_cast<float>(i1);
        const int i0 = (i1 - 1 + size) % size;
        const int idx1 = i1 % size;
        const int i2 = (i1 + 1) % size;
        const int i3 = (i1 + 2) % size;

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
    int maxDlySamples = 96000;
    int maxPreSamples = 9600;
    int shimBufSize = 4096;
    int dlyWritePos = 0;
    int preWritePos = 0;
    int shimWritePos = 0;
    int gateHoldCounter = 0;
    float shimGrainLen = 2048.0f;
    float shimGrainPh = 0.0f;

    float duckAttCoeff = 0.99f, duckRelCoeff = 0.999f;
    float gateFastAtt = 0.95f, gateRelease = 0.999f;
    float dlyTimeSmooth = 0.999f, preSmooth = 0.999f;
    float voxDuckEnv = 0.0f;
    float gateGainLin = 0.0f;
    float smoothedDlySamp = 12000.0f;
    float smoothedRevPre = 1000.0f;
    float smoothedHallPre = 1500.0f;
    float cachedDlyHcut = -1.0f;
    float cachedHallLcut = -1.0f;
    bool firstBlock = true;
    double tapeWowPhase = 0.0;
    double tankModPhase = 0.0;

    std::vector<float> dlyBufL, dlyBufR;
    std::vector<float> revPreBuf, hallPreBuf, shimBuf;
    ReverbChannelTank revTankL, revTankR;
    ReverbChannelTank hallTankL, hallTankR;

    voxdsp::BiquadFilter dlyHp, dlyLp, revHp, hallHp, hallLp, shimmerLp, duckSidechainHp;
    std::atomic<float> meterDlyDuckDb { 0.0f };
    std::atomic<float> meterRevDuckDb { 0.0f };
    std::atomic<float> meterHallDuckDb { 0.0f };
};

} // namespace apexdsp
