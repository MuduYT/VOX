#pragma once
#include "BiquadFilter.h"
#include <atomic>

namespace voxdsp
{

// Stage 4: UAD-inspired 1176 FET Limiting Amplifier
// - Switchable Rev E (Blackface LN: clean, tight, fast) & Rev A (Blue Stripe: gritty FET harmonics, forward vocal presence)
// - Authentic Ratio buttons: 4:1, 8:1, 12:1, 20:1, ALL (All-Buttons-In / British Mode)
// - Authentic 1..7 Attack & Release dials (7 = Fastest: 20 us Attack / 50 ms Release, 1 = Slowest: 800 us / 1100 ms)
// - Program-dependent dual-capacitor release stage prevents bass/chest distortion on fast vocal settings
class Fet1176Compressor
{
public:
    struct Params
    {
        bool bypass = false;
        int revision = 0;       // 0 = Rev E (Blackface), 1 = Rev A (Blue Stripe)
        int ratioIndex = 0;     // 0 = 4:1, 1 = 8:1, 2 = 12:1, 3 = 20:1, 4 = ALL (All-Buttons-In)
        float inputDb = 18.0f;  // 0..48 dB (drives signal into fixed FET threshold, just like hardware)
        float outputDb = 18.0f; // 0..48 dB calibrated output gain (18 dB = unity when uncompressed)
        float attackDial = 4.5f;// 1.0 (Slow 800us) .. 7.0 (Fast 20us)
        float releaseDial = 6.5f;// 1.0 (Slow 1100ms) .. 7.0 (Fast 50ms)
        int scHpfChoice = 1;    // 0 = Off, 1 = 90 Hz, 2 = 150 Hz
        float mix = 1.0f;       // 0.0..1.0 (Parallel FET blend, default 100%)
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dcBlocker.prepare(sampleRate);
        vuBallisticCoeff = static_cast<float>(std::exp(-1.0 / (0.045 * sampleRate)));
        gainSmoothCoeff = static_cast<float>(std::exp(-1.0 / (0.004 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        scHpf.reset();
        bluePresenceEq.reset();
        dcBlocker.reset();
        fastEnvDb = -96.0f;
        slowProgramEnvDb = 0.0f;
        vuGrDb = 0.0f;
        smoothedInLin = 1.0f;
        smoothedOutLin = 1.0f;
        meterGrDb.store(0.0f, std::memory_order_relaxed);
    }

    // Helper for UI readout
    static float dialToAttackUs(float dial) noexcept
    {
        const float norm = std::clamp((dial - 1.0f) / 6.0f, 0.0f, 1.0f);
        // Exponential mapping: 1.0 -> 800 us, 7.0 -> 20 us
        return 800.0f * std::pow(20.0f / 800.0f, norm);
    }

    static float dialToReleaseMs(float dial) noexcept
    {
        const float norm = std::clamp((dial - 1.0f) / 6.0f, 0.0f, 1.0f);
        // Exponential mapping: 1.0 -> 1100 ms, 7.0 -> 50 ms
        return 1100.0f * std::pow(50.0f / 1100.0f, norm);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterGrDb.store(0.0f, std::memory_order_relaxed);
            return;
        }

        const bool isBlueStripe = (p.revision == 1);
        const int rIdx = std::clamp(p.ratioIndex, 0, 4);
        const bool isAllButtons = (rIdx == 4);

        // Sidechain HPF so vocal plosives don't over-clamp
        if (p.scHpfChoice == 1)
            scHpf.makeHighPass(sampleRate, 90.0, 0.707);
        else if (p.scHpfChoice == 2)
            scHpf.makeHighPass(sampleRate, 150.0, 0.707);
        else
            scHpf.setBypass();

        // Blue Stripe (Rev A) has a subtle upper-mid vocal excitement from its early preamp circuit
        if (isBlueStripe)
            bluePresenceEq.makePeak(sampleRate, 3800.0, 0.85, 1.15);
        else
            bluePresenceEq.setBypass();

        // Authentic 1176 Ratio & Threshold calibration (referenced to Input=18 dB unity)
        static constexpr float kRatios[5]     = { 4.0f,   8.0f,   12.0f,  20.0f,  14.5f };
        static constexpr float kThreshDb[5]   = { -20.5f, -18.8f, -17.2f, -15.5f, -21.5f };
        static constexpr float kKneeWidth[5]  = { 5.5f,   4.2f,   3.2f,   2.2f,   9.5f  };

        const float ratio = kRatios[rIdx];
        const float threshDb = kThreshDb[rIdx] + (isBlueStripe ? -0.8f : 0.0f);
        const float kneeW = kKneeWidth[rIdx];

        double attSec = static_cast<double>(dialToAttackUs(p.attackDial)) * 1.0e-6;
        if (isAllButtons)
            attSec = std::max(attSec, 0.00028); // All-Buttons-In introduces classic bias attack lag

        const double baseRelSec = static_cast<double>(dialToReleaseMs(p.releaseDial)) * 1.0e-3;
        const float attCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, attSec * sampleRate)));
        const float fastRelCoeff = static_cast<float>(std::exp(-1.0 / std::max(1.0, baseRelSec * sampleRate)));
        const float slowMemAtt = static_cast<float>(std::exp(-1.0 / (0.065 * sampleRate)));
        const float slowMemRel = static_cast<float>(std::exp(-1.0 / (0.650 * sampleRate)));

        // Input knob calibrated so 18.0 dB = 0 dB drive offset (allowing -18 dB attenuation to +30 dB drive!)
        const float targetInLin = dbToLinF(p.inputDb - 18.0f);
        const float targetOutLin = dbToLinF(p.outputDb - 18.0f);
        const float wetMix = std::clamp(p.mix, 0.0f, 1.0f);
        const float dryMix = 1.0f - wetMix;
        const int chCount = std::min(numChannels, 2);

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedInLin = gainSmoothCoeff * smoothedInLin + (1.0f - gainSmoothCoeff) * targetInLin;
            smoothedOutLin = gainSmoothCoeff * smoothedOutLin + (1.0f - gainSmoothCoeff) * targetOutLin;

            float scPeak = 0.0f;
            float drySample[2] = { 0.0f, 0.0f };
            float drivenSample[2] = { 0.0f, 0.0f };

            for (int ch = 0; ch < chCount; ++ch)
            {
                drySample[ch] = channels[ch][i];
                const float driven = drySample[ch] * smoothedInLin;
                drivenSample[ch] = driven;
                const float sc = scHpf.processSample(ch, driven);
                scPeak = std::max(scPeak, std::abs(sc));
            }

            const float inDb = linToDbF(scPeak);

            // Compute desired FET gain reduction in dB with soft knee
            float desiredGrDb = 0.0f;
            const float over = inDb - threshDb;
            const float halfKnee = kneeW * 0.5f;
            if (over > -halfKnee)
            {
                float effOver = 0.0f;
                if (over < halfKnee)
                {
                    const float x = over + halfKnee;
                    effOver = (x * x) / (2.0f * kneeW);
                }
                else
                {
                    effOver = over;
                }
                desiredGrDb = effOver * (1.0f - 1.0f / ratio);
            }

            // Program-dependent release: heavy sustained GR blends slower recovery capacitor
            if (desiredGrDb > slowProgramEnvDb)
                slowProgramEnvDb = slowMemAtt * slowProgramEnvDb + (1.0f - slowMemAtt) * desiredGrDb;
            else
                slowProgramEnvDb = slowMemRel * slowProgramEnvDb + (1.0f - slowMemRel) * desiredGrDb;

            const float progFactor = std::clamp(slowProgramEnvDb / 14.0f, 0.0f, 1.0f) * (isAllButtons ? 0.65f : 0.32f);
            const float effectiveRelCoeff = fastRelCoeff + progFactor * (0.9997f - fastRelCoeff);

            if (desiredGrDb > fastEnvDb)
                fastEnvDb = attCoeff * fastEnvDb + (1.0f - attCoeff) * desiredGrDb;
            else
                fastEnvDb = effectiveRelCoeff * fastEnvDb + (1.0f - effectiveRelCoeff) * desiredGrDb;

            const float grDb = std::max(0.0f, fastEnvDb);
            const float grLin = dbToLinF(-grDb);

            // Smooth VU needle ballistics
            vuGrDb = vuBallisticCoeff * vuGrDb + (1.0f - vuBallisticCoeff) * grDb;

            // FET + Output Transformer harmonic character (stronger on Blue Stripe & All-Buttons-In)
            const float fetHarmAmount = (isBlueStripe ? 0.14f : 0.055f) + (isAllButtons ? 0.11f : 0.0f) + 0.012f * std::min(grDb, 16.0f);

            for (int ch = 0; ch < chCount; ++ch)
            {
                float y = drivenSample[ch] * grLin;

                // FET Drain-Source non-linearity (adds subtle musical 2nd & 3rd harmonics under compression)
                const float asym = y + fetHarmAmount * y * y;
                y = (std::tanh(asym * (1.0f + fetHarmAmount)) / (1.0f + fetHarmAmount * 0.85f));
                y = dcBlocker.processSample(ch, y);
                y = bluePresenceEq.processSample(ch, y);
                y *= smoothedOutLin;

                channels[ch][i] = dryMix * drySample[ch] + wetMix * y;
            }
        }

        meterGrDb.store(vuGrDb, std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept
    {
        return meterGrDb.load(std::memory_order_relaxed);
    }

private:
    double sampleRate = 48000.0;
    float vuBallisticCoeff = 0.999f;
    float gainSmoothCoeff = 0.99f;

    float fastEnvDb = 0.0f;
    float slowProgramEnvDb = 0.0f;
    float vuGrDb = 0.0f;
    float smoothedInLin = 1.0f;
    float smoothedOutLin = 1.0f;

    BiquadFilter scHpf;
    BiquadFilter bluePresenceEq;
    DCBlocker dcBlocker;

    std::atomic<float> meterGrDb { 0.0f };
};

} // namespace voxdsp
