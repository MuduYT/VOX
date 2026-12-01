#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <vector>
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>

namespace apexdsp
{

// Internal Parallel Spatial FX Engine with Dedicated Dry-Vocal Sidechain Ducking on Every Unit:
// 1. BPM-Sync Tape / Ping-Pong / Slapback Delay (with Ducking & Abbey EQ Filter)
// 2. Plate & 80s Gated Reverb (EMT 140 Plate / Non-Lin Gate Reverb / Studio Chamber — with Ducking!)
// 3. Lush Concert Hall (Lexicon 224 Vocal Hall / Shimmer Air Hall — with Ducking!)
class ParallelDuckingSpaceFX
{
public:
    struct Params
    {
        double hostBpm = 120.0;

        // --- 1. BPM-SYNC DUCKING DELAY ---
        bool dlyBypass = false;
        int dlyMode = 1;            // 0 = Tape Echo, 1 = Stereo Ping-Pong, 2 = Tight Slapback
        bool dlySync = true;        // true = BPM Sync, false = Free ms
        int dlySyncDiv = 2;         // 0=1/16, 1=1/8D, 2=1/8, 3=1/4T, 4=1/4, 5=1/4D, 6=1/2
        float dlyTimeMs = 280.0f;   // 35..1200 ms (when Sync is off)
        float dlyFeedback = 0.34f;  // 0.0..0.88
        float dlyHighCutHz = 4200.0f;// 1200..14000 Hz (Tape wear / dark echoes sit behind vocal!)
        float dlyDucking = 0.55f;   // 0.0..1.0 Sidechain ducking from dry vocal!
        float dlySend = 0.16f;      // 0.0..1.0

        // --- 2. PLATE & GATED REVERB (WITH DUCKING) ---
        bool revBypass = false;
        int revType = 0;            // 0 = EMT 140 Plate, 1 = 80s Gated Reverb, 2 = Vocal Chamber
        float revPreDelayMs = 22.0f;// 0..120 ms
        float revDecay = 0.45f;     // 0.1..1.0 (Plate decay or Gate Hold duration!)
        float revDamping = 0.38f;   // 0.0 (Bright) .. 1.0 (Warm damped)
        float revDucking = 0.50f;   // 0.0..1.0 Sidechain ducking from dry vocal!
        float revSend = 0.18f;      // 0.0..1.0

        // --- 3. LEXICON-STYLE CONCERT / SHIMMER HALL (WITH DUCKING) ---
        bool hallBypass = false;
        int hallType = 0;           // 0 = 224 Lush Vocal Hall, 1 = Shimmer Air Hall
        float hallPreDelayMs = 38.0f;// 0..150 ms
        float hallSize = 0.62f;     // 0.1..1.0 (up to 6.5s concert bloom!)
        float hallLowCutHz = 260.0f;// 80..600 Hz Abbey Road mud-free hall filter!
        float hallDucking = 0.60f;  // 0.0..1.0 Sidechain ducking from dry vocal!
        float hallSend = 0.14f;     // 0.0..1.0
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);

        // 2.2-second max delay buffer for slow BPM 1/2 notes even at high sample rates
        maxDlySamples = static_cast<int>(sampleRate * 2.2) + 32;
        dlyBufL.assign(static_cast<size_t>(maxDlySamples), 0.0f);
        dlyBufR.assign(static_cast<size_t>(maxDlySamples), 0.0f);

        maxPreSamples = static_cast<int>(sampleRate * 0.20) + 16;
        revPreBuf.assign(static_cast<size_t>(maxPreSamples), 0.0f);
        hallPreBuf.assign(static_cast<size_t>(maxPreSamples), 0.0f);

        const double srScale = sampleRate / 44100.0;
        // Prime-scaled stereo decorrelated tank sizes for Plate/Gate Reverb & Lush Hall
        static constexpr int kPlateCombs[4] = { 1307, 1559, 1787, 1999 };
        static constexpr int kPlateAp[2]    = { 241,  557  };
        static constexpr int kHallCombs[4]  = { 1873, 2213, 2591, 2953 };
        static constexpr int kHallAp[2]     = { 347,  773  };

        for (int c = 0; c < 4; ++c)
        {
            revTankL.combs[c].init(static_cast<int>(kPlateCombs[c] * srScale) + 8);
            revTankR.combs[c].init(static_cast<int>((kPlateCombs[c] + 29) * srScale) + 8);
            hallTankL.combs[c].init(static_cast<int>(kHallCombs[c] * srScale) + 8);
            hallTankR.combs[c].init(static_cast<int>((kHallCombs[c] + 41) * srScale) + 8);
        }
        for (int a = 0; a < 2; ++a)
        {
            revTankL.allpasses[a].init(static_cast<int>(kPlateAp[a] * srScale) + 8);
            revTankR.allpasses[a].init(static_cast<int>((kPlateAp[a] + 19) * srScale) + 8);
            hallTankL.allpasses[a].init(static_cast<int>(kHallAp[a] * srScale) + 8);
            hallTankR.allpasses[a].init(static_cast<int>((kHallAp[a] + 23) * srScale) + 8);
        }

        // Sidechain vocal ducking follower: fast 4ms duck down when singing, lush 240ms swell up in pauses!
        duckAttCoeff = static_cast<float>(std::exp(-1.0 / (0.004 * sampleRate)));
        duckRelCoeff = static_cast<float>(std::exp(-1.0 / (0.240 * sampleRate)));
        gateFastAtt  = static_cast<float>(std::exp(-1.0 / (0.002 * sampleRate)));
        gateRelease  = static_cast<float>(std::exp(-1.0 / (0.045 * sampleRate)));
        dlyTimeSmooth = static_cast<float>(std::exp(-1.0 / (0.030 * sampleRate)));

        reset();
    }

    void reset() noexcept
    {
        std::fill(dlyBufL.begin(), dlyBufL.end(), 0.0f);
        std::fill(dlyBufR.begin(), dlyBufR.end(), 0.0f);
        std::fill(revPreBuf.begin(), revPreBuf.end(), 0.0f);
        std::fill(hallPreBuf.begin(), hallPreBuf.end(), 0.0f);
        dlyWritePos = 0;
        preWritePos = 0;
        revTankL.reset(); revTankR.reset();
        hallTankL.reset(); hallTankR.reset();
        dlyHp.reset(); dlyLp.reset();
        revHp.reset();
        hallHp.reset(); hallLp.reset(); shimmerBp.reset();
        voxDuckEnv = 0.0f;
        gateHoldCounter = 0;
        gateGainLin = 0.0f;
        tapeWowPhase = 0.0;
        shimmerPhase = 0.0;
        smoothedDlySamp = 12000.0f;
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

        // Compute Delay Time in samples (BPM-Synced or Free ms)
        double delaySec = static_cast<double>(p.dlyTimeMs) * 0.001;
        if (p.dlySync)
        {
            const double bpm = std::clamp(p.hostBpm, 40.0, 260.0);
            const double quarterSec = 60.0 / bpm;
            // 0=1/16, 1=1/8D, 2=1/8, 3=1/4T, 4=1/4, 5=1/4D, 6=1/2
            static constexpr double kBeatMults[7] = { 0.25, 0.75, 0.50, 0.6666667, 1.0, 1.5, 2.0 };
            delaySec = quarterSec * kBeatMults[std::clamp(p.dlySyncDiv, 0, 6)];
        }
        if (p.dlyMode == 2) // Tight Slapback overrides long multi-tap feel if needed, or scales cleanly
            delaySec = std::min(delaySec, 0.165);

        const float targetDlySamples = std::clamp(static_cast<float>(delaySec * sampleRate), 32.0f, static_cast<float>(maxDlySamples - 16));
        const float fb = (p.dlyMode == 2) ? std::min(p.dlyFeedback, 0.25f) : std::clamp(p.dlyFeedback, 0.0f, 0.88f);

        dlyHp.makeHighPass(sampleRate, 220.0, 0.707);
        dlyLp.makeLowPass(sampleRate, p.dlyHighCutHz, 0.707);
        revHp.makeHighPass(sampleRate, 180.0, 0.707);
        hallHp.makeHighPass(sampleRate, p.hallLowCutHz, 0.707);
        hallLp.makeLowPass(sampleRate, 8800.0, 0.707);
        shimmerBp.makeBandPass(sampleRate, 3200.0, 0.8);
        duckSidechainHp.makeHighPass(sampleRate, 140.0, 0.707);

        // Reverb feedback & damping parameters
        const bool isGatedRev = (p.revType == 1);
        const bool isChamber  = (p.revType == 2);
        const float revFb = isGatedRev ? 0.86f
                          : (isChamber ? (0.62f + 0.24f * p.revDecay) : (0.72f + 0.22f * p.revDecay));
        const float revDamp = std::clamp(p.revDamping, 0.05f, 0.85f);
        const int gateHoldSamples = static_cast<int>((0.080f + 0.480f * p.revDecay) * static_cast<float>(sampleRate));

        const float hallFb = 0.78f + 0.185f * std::clamp(p.hallSize, 0.0f, 1.0f);
        const float hallDamp = (p.hallType == 1) ? 0.18f : 0.32f;

        const int revPreSamps  = std::clamp(static_cast<int>(p.revPreDelayMs  * 0.001f * sampleRate), 1, maxPreSamples - 4);
        const int hallPreSamps = std::clamp(static_cast<int>(p.hallPreDelayMs * 0.001f * sampleRate), 1, maxPreSamples - 4);

        const double wowInc = 0.55 / sampleRate;
        const double shimInc = 1.8 / sampleRate;

        float maxDlyDuck = 0.0f, maxRevDuck = 0.0f, maxHallDuck = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = dryL[i];
            const float inR = (dryR != nullptr) ? dryR[i] : inL;
            const float mono = 0.5f * (inL + inR);
            const float absVox = std::abs(duckSidechainHp.processSample(0, mono));

            // Track Dry Lead Vocal envelope for automatic Sidechain Ducking!
            if (absVox > voxDuckEnv)
                voxDuckEnv = duckAttCoeff * voxDuckEnv + (1.0f - duckAttCoeff) * absVox;
            else
                voxDuckEnv = duckRelCoeff * voxDuckEnv + (1.0f - duckRelCoeff) * absVox;

            // Compute smooth vocal activity ducker (0 dB when vocal silent -> up to -14 dB duck when singing!)
            const float voxDb = voxdsp::linToDbF(voxDuckEnv);
            const float overDuck = std::clamp((voxDb - (-34.0f)) / 18.0f, 0.0f, 1.0f);

            const float dlyDuckDb  = overDuck * std::clamp(p.dlyDucking,  0.0f, 1.0f) * 14.0f;
            const float revDuckDb  = overDuck * std::clamp(p.revDucking,  0.0f, 1.0f) * 13.0f;
            const float hallDuckDb = overDuck * std::clamp(p.hallDucking, 0.0f, 1.0f) * 15.0f;

            maxDlyDuck  = std::max(maxDlyDuck,  dlyDuckDb);
            maxRevDuck  = std::max(maxRevDuck,  revDuckDb);
            maxHallDuck = std::max(maxHallDuck, hallDuckDb);

            // ==================== 1. BPM-SYNC DUCKING DELAY ====================
            if (effDlySend > 0.001f)
            {
                smoothedDlySamp = dlyTimeSmooth * smoothedDlySamp + (1.0f - dlyTimeSmooth) * targetDlySamples;
                tapeWowPhase += wowInc; if (tapeWowPhase >= 1.0) tapeWowPhase -= 1.0;
                const float wowSamp = (p.dlyMode == 0) ? static_cast<float>(std::sin(2.0 * voxdsp::kPi * tapeWowPhase) * 0.0006 * sampleRate) : 0.0f;

                const float tapL = readRing(dlyBufL, dlyWritePos, smoothedDlySamp + wowSamp, maxDlySamples);
                const float tapR = readRing(dlyBufR, dlyWritePos,
                    (p.dlyMode == 2 ? smoothedDlySamp * 1.19f : smoothedDlySamp) - wowSamp, maxDlySamples);

                float fIn = dlyHp.processSample(0, mono);
                float nextL = 0.0f, nextR = 0.0f;
                if (p.dlyMode == 1) // True Stereo Ping-Pong!
                {
                    nextL = fIn + tapR * fb;
                    nextR = tapL * fb;
                }
                else
                {
                    nextL = fIn + tapL * fb;
                    nextR = fIn + tapR * fb;
                }

                nextL = dlyLp.processSample(0, std::tanh(nextL * 1.05f) * 0.96f);
                nextR = dlyLp.processSample(1, std::tanh(nextR * 1.05f) * 0.96f);

                dlyBufL[static_cast<size_t>(dlyWritePos)] = nextL;
                dlyBufR[static_cast<size_t>(dlyWritePos)] = nextR;
                dlyWritePos = (dlyWritePos + 1) % maxDlySamples;

                const float duckGain = voxdsp::dbToLinF(-dlyDuckDb);
                wetAccumL[i] += tapL * duckGain * effDlySend;
                wetAccumR[i] += tapR * duckGain * effDlySend;
            }
            else
            {
                // Flush delay ring silently while bypassed so stale echoes never blast on re-enable
                dlyBufL[static_cast<size_t>(dlyWritePos)] = 0.0f;
                dlyBufR[static_cast<size_t>(dlyWritePos)] = 0.0f;
                dlyWritePos = (dlyWritePos + 1) % maxDlySamples;
            }

            // ==================== 2. PLATE & 80s GATED REVERB ====================
            revPreBuf[static_cast<size_t>(preWritePos)] = revHp.processSample(0, mono);
            if (effRevSend > 0.001f)
            {
                const int rIdx = (preWritePos - revPreSamps + maxPreSamples) % maxPreSamples;
                const float preSig = revPreBuf[static_cast<size_t>(rIdx)] * 0.35f;

                float rL = revTankL.process(preSig, revFb, revDamp);
                float rR = revTankR.process(preSig, revFb, revDamp);

                // 80s Non-Linear Gate Envelope when Gated Reverb mode is active!
                float gateMult = 1.0f;
                if (isGatedRev)
                {
                    if (absVox > 0.012f) // -38 dBFS vocal trigger opens gate hold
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

                const float duckGain = voxdsp::dbToLinF(-revDuckDb);
                wetAccumL[i] += rL * gateMult * duckGain * effRevSend * 1.35f;
                wetAccumR[i] += rR * gateMult * duckGain * effRevSend * 1.35f;
            }

            // ==================== 3. LEXICON 224 / SHIMMER VOCAL HALL ====================
            float hallIn = hallHp.processSample(0, mono);
            if (p.hallType == 1) // Shimmer Air Hall: subtle full-wave octave harmonic halo!
            {
                shimmerPhase += shimInc; if (shimmerPhase >= 1.0) shimmerPhase -= 1.0;
                const float octave = shimmerBp.processSample(0, std::abs(hallIn) - 0.3f * hallIn);
                hallIn += octave * 0.32f * static_cast<float>(0.75 + 0.25 * std::sin(2.0 * voxdsp::kPi * shimmerPhase));
            }
            hallPreBuf[static_cast<size_t>(preWritePos)] = hallIn;

            if (effHallSend > 0.001f)
            {
                const int hIdx = (preWritePos - hallPreSamps + maxPreSamples) % maxPreSamples;
                const float preSig = hallPreBuf[static_cast<size_t>(hIdx)] * 0.32f;

                float hL = hallLp.processSample(0, hallTankL.process(preSig, hallFb, hallDamp));
                float hR = hallLp.processSample(1, hallTankR.process(preSig, hallFb, hallDamp));

                const float duckGain = voxdsp::dbToLinF(-hallDuckDb);
                wetAccumL[i] += hL * duckGain * effHallSend * 1.45f;
                wetAccumR[i] += hR * duckGain * effHallSend * 1.45f;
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

    struct DiffuserAllpass
    {
        std::vector<float> buf;
        int pos = 0;

        void init(int size) { buf.assign(static_cast<size_t>(std::max(16, size)), 0.0f); pos = 0; }
        void reset() { std::fill(buf.begin(), buf.end(), 0.0f); pos = 0; }

        inline float process(float input) noexcept
        {
            const float bufOut = buf[static_cast<size_t>(pos)];
            const float out = -input + bufOut;
            buf[static_cast<size_t>(pos)] = input + bufOut * 0.5f;
            if (++pos >= static_cast<int>(buf.size())) pos = 0;
            return out;
        }
    };

    struct ReverbChannelTank
    {
        std::array<DampedComb, 4> combs;
        std::array<DiffuserAllpass, 2> allpasses;

        void reset()
        {
            for (auto& c : combs) c.reset();
            for (auto& a : allpasses) a.reset();
        }

        inline float process(float x, float fb, float damp) noexcept
        {
            float sum = 0.0f;
            for (auto& c : combs)
                sum += c.process(x, fb, damp);
            sum *= 0.25f;
            for (auto& a : allpasses)
                sum = a.process(sum);
            return sum;
        }
    };

    static float readRing(const std::vector<float>& buf, int wPos, float delaySamp, int size) noexcept
    {
        delaySamp = std::clamp(delaySamp, 1.0f, static_cast<float>(size - 3));
        float rF = static_cast<float>(wPos) - delaySamp;
        while (rF < 0.0f) rF += static_cast<float>(size);
        const int i0 = static_cast<int>(rF) % size;
        const int i1 = (i0 + 1) % size;
        const float frac = rF - std::floor(rF);
        return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
    }

    double sampleRate = 48000.0;
    int maxDlySamples = 96000;
    int maxPreSamples = 9600;
    int dlyWritePos = 0;
    int preWritePos = 0;
    int gateHoldCounter = 0;

    float duckAttCoeff = 0.99f, duckRelCoeff = 0.999f;
    float gateFastAtt = 0.95f, gateRelease = 0.999f;
    float dlyTimeSmooth = 0.999f;
    float voxDuckEnv = 0.0f;
    float gateGainLin = 0.0f;
    float smoothedDlySamp = 12000.0f;
    double tapeWowPhase = 0.0;
    double shimmerPhase = 0.0;

    std::vector<float> dlyBufL, dlyBufR;
    std::vector<float> revPreBuf, hallPreBuf;
    ReverbChannelTank revTankL, revTankR;
    ReverbChannelTank hallTankL, hallTankR;

    voxdsp::BiquadFilter dlyHp, dlyLp, revHp, hallHp, hallLp, shimmerBp, duckSidechainHp;
    std::atomic<float> meterDlyDuckDb { 0.0f };
    std::atomic<float> meterRevDuckDb { 0.0f };
    std::atomic<float> meterHallDuckDb { 0.0f };
};

} // namespace apexdsp
