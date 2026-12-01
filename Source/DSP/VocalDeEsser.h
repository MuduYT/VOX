#pragma once
#include "BiquadFilter.h"
#include <atomic>

namespace voxdsp
{

// High-precision Vocal De-Esser used for:
// - Stage 3: Pre-Comp Gentle De-Esser (Bell focus, prevents harsh S transients from slamming 1176/660)
// - Stage 8: Final Polish De-Esser (Switchable High-Shelf or Bell after Pultec EQP-1A Air boost)
// Uses hybrid absolute + relative sibilance detection so whispered and belted vocals de-ess naturally without lisp!
class VocalDeEsser
{
public:
    struct Params
    {
        bool bypass = false;
        float freqHz = 6800.0f;     // 4000..12000 Hz (or 14000 Hz)
        float thresholdDb = -24.0f; // -48..0 dB
        float maxRangeDb = 6.0f;    // 0..14 dB maximum attenuation
        int filterShape = 0;        // 0 = Focused Bell, 1 = Smooth High-Shelf
        bool listenSolo = false;    // Solo the sibilance sidechain for easy frequency tuning
    };

    void prepare(double newSampleRate, bool isGentlePreStage) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        gentleMode = isGentlePreStage;

        // Fast sibilance catch (0.7ms) & silky vocal release (42ms) so T/K stay crisp and vowels never lisp
        const double attSec = gentleMode ? 0.0012 : 0.0007;
        const double relSec = gentleMode ? 0.0480 : 0.0380;
        attackCoeff = static_cast<float>(std::exp(-1.0 / (attSec * sampleRate)));
        releaseCoeff = static_cast<float>(std::exp(-1.0 / (relSec * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        scBandpass.reset();
        scLowRef.reset();
        dynFilter.reset();
        sibEnv = 0.0f;
        bodyEnv = 0.0f;
        currentGainRedDb = 0.0f;
        lastAppliedDb = -999.0f;
        updateCounter = 0;
        meterGrDb.store(0.0f, std::memory_order_relaxed);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            meterGrDb.store(0.0f, std::memory_order_relaxed);
            return;
        }

        const double detectorQ = gentleMode ? 1.85 : 1.65;
        scBandpass.makeBandPass(sampleRate, p.freqHz, detectorQ);
        scLowRef.makeLowPass(sampleRate, 2400.0, 0.707);

        const int chCount = std::min(numChannels, 2);
        float maxGrBlock = 0.0f;
        const float ratioSlope = gentleMode ? 0.58f : 0.78f;

        for (int i = 0; i < numSamples; ++i)
        {
            float sibPeak = 0.0f;
            float bodyPeak = 0.0f;
            float soloSamples[2] = { 0.0f, 0.0f };

            for (int ch = 0; ch < chCount; ++ch)
            {
                const float x = channels[ch][i];
                const float sBand = scBandpass.processSample(ch, x);
                const float bBand = scLowRef.processSample(ch, x);
                soloSamples[ch] = sBand;
                sibPeak = std::max(sibPeak, std::abs(sBand));
                bodyPeak = std::max(bodyPeak, std::abs(bBand));
            }

            if (sibPeak > sibEnv)
                sibEnv = attackCoeff * sibEnv + (1.0f - attackCoeff) * sibPeak;
            else
                sibEnv = releaseCoeff * sibEnv + (1.0f - releaseCoeff) * sibPeak;

            bodyEnv = releaseCoeff * bodyEnv + (1.0f - releaseCoeff) * bodyPeak;

            float targetGrDb = 0.0f;
            if (p.maxRangeDb > 0.01f)
            {
                const float sibDb = linToDbF(sibEnv);
                const float bodyDb = linToDbF(bodyEnv);
                // Relative sibilance dominance boost: true "S/Sh" sounds have much higher HF-to-LF ratio than loud vowels
                const float dominanceBoostDb = std::clamp((sibDb - bodyDb) + 6.0f, -4.0f, 8.0f) * 0.45f;
                const float overDb = (sibDb + dominanceBoostDb) - p.thresholdDb;

                if (overDb > -2.5f)
                {
                    float effOver = 0.0f;
                    if (overDb < 2.5f)
                    {
                        const float k = overDb + 2.5f;
                        effOver = (k * k) / 10.0f;
                    }
                    else
                    {
                        effOver = overDb;
                    }
                    targetGrDb = std::min(p.maxRangeDb, effOver * ratioSlope);
                }
            }

            currentGainRedDb = 0.90f * currentGainRedDb + 0.10f * targetGrDb;
            maxGrBlock = std::max(maxGrBlock, currentGainRedDb);

            if (p.listenSolo)
            {
                for (int ch = 0; ch < chCount; ++ch)
                    channels[ch][i] = soloSamples[ch] * 1.6f;
                continue;
            }

            if ((updateCounter++ & 7) == 0 && std::abs(currentGainRedDb - lastAppliedDb) > 0.02f)
            {
                if (p.filterShape == 1)
                    dynFilter.makeHighShelf(sampleRate, p.freqHz * 0.85, 0.75, -static_cast<double>(currentGainRedDb));
                else
                    dynFilter.makePeak(sampleRate, p.freqHz, gentleMode ? 2.3 : 2.0, -static_cast<double>(currentGainRedDb));
                lastAppliedDb = currentGainRedDb;
            }
            else if (p.maxRangeDb <= 0.01f && lastAppliedDb != 0.0f)
            {
                dynFilter.setBypass();
                lastAppliedDb = 0.0f;
            }

            for (int ch = 0; ch < chCount; ++ch)
            {
                channels[ch][i] = dynFilter.processSample(ch, channels[ch][i]);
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
    float attackCoeff = 0.95f;
    float releaseCoeff = 0.999f;
    float sibEnv = 0.0f;
    float bodyEnv = 0.0f;
    float currentGainRedDb = 0.0f;
    float lastAppliedDb = -999.0f;
    int updateCounter = 0;

    BiquadFilter scBandpass;
    BiquadFilter scLowRef;
    BiquadFilter dynFilter;

    std::atomic<float> meterGrDb { 0.0f };
};

} // namespace voxdsp
