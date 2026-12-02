#pragma once
#include "BiquadFilter.h"

namespace voxdsp
{

// Stage 7: Pultec EQP-1A Program Equalizer
// Models the iconic passive tank + Triad transformer / push-pull tube makeup stage:
// - Simultaneous Low Boost & Low Atten ("Pultec Low-End Trick" via offset passive corner frequencies!)
// - Silky High Boost inductor bell (3, 4, 5, 8, 10, 12, 16 kHz) with variable Bandwidth (Sharp..Broad)
// - Passive High Atten shelf (5, 10, 20 kHz)
class PultecEQP1A
{
public:
    struct Params
    {
        bool bypass = false;
        int lowFreqIdx = 2;        // 0=20, 1=30, 2=60, 3=100 Hz (60/100 Hz = classic vocal chest!)
        float lowBoostDial = 1.5f; // 0..10 (up to +13.5 dB)
        float lowAttenDial = 1.0f; // 0..10 (up to -17.5 dB at shifted corner -> Pultec pocket!)
        int highFreqIdx = 5;       // 0=3k, 1=4k, 2=5k, 3=8k, 4=10k, 5=12k, 6=16k Hz
        float highBoostDial = 3.0f;// 0..10 (up to +16.0 dB silky air)
        float bandwidthDial = 6.0f;// 0 (Sharp) .. 10 (Broad)
        int highAttenFreqIdx = 2;  // 0=5k, 1=10k, 2=20k Hz
        float highAttenDial = 0.0f;// 0..10 (up to -16.0 dB smooth roll-off)
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dcBlocker.prepare(sampleRate);
        reset();
    }

    void reset() noexcept
    {
        lowBoostShelf.reset();
        lowAttenShelf.reset();
        highBoostBell.reset();
        highAttenShelf.reset();
        dcBlocker.reset();
    }

    // Combined magnitude response in dB at freqHz.
    // The editor draws its live curve with this, using exactly the same coefficient
    // math as process(), so the display cannot disagree with the audio path.
    static float getMagnitudeResponseDb(double freqHz, double sampleRate, const Params& p) noexcept
    {
        BiquadFilter lb, la, hb, ha;
        configureStages(std::max(sampleRate, 8000.0), p, lb, la, hb, ha);
        const double sum = lb.getMagnitudeDb(freqHz, sampleRate)
                         + la.getMagnitudeDb(freqHz, sampleRate)
                         + hb.getMagnitudeDb(freqHz, sampleRate)
                         + ha.getMagnitudeDb(freqHz, sampleRate);
        return static_cast<float>(sum);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
            return;

        configureStages(sampleRate, p, lowBoostShelf, lowAttenShelf, highBoostBell, highAttenShelf);

        const int chCount = std::min(numChannels, 2);
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < chCount; ++ch)
            {
                float s = channels[ch][i];
                s = lowBoostShelf.processSample(ch, s);
                s = lowAttenShelf.processSample(ch, s);
                s = highBoostBell.processSample(ch, s);
                s = highAttenShelf.processSample(ch, s);

                // Push-Pull Tube + Triad HS-29 Output Transformer silk
                const float x = s + 0.015f * s * s;
                s = dcBlocker.processSample(ch, std::tanh(x * 1.045f) / 1.042f);
                channels[ch][i] = s;
            }
        }
    }

private:
    // Shared by process() and getMagnitudeResponseDb() so both always agree.
    static void configureStages(double sr, const Params& p, BiquadFilter& lowBoost,
                                BiquadFilter& lowAtten, BiquadFilter& highBoost,
                                BiquadFilter& highAtten) noexcept
    {
        static constexpr double kLowFreqs[4]       = { 20.0, 30.0, 60.0, 100.0 };
        static constexpr double kHighFreqs[7]      = { 3000.0, 4000.0, 5000.0, 8000.0, 10000.0, 12000.0, 16000.0 };
        static constexpr double kHighAttenFreqs[3] = { 5000.0, 10000.0, 20000.0 };

        const double lowFreq = kLowFreqs[std::clamp(p.lowFreqIdx, 0, 3)];
        const double highFreq = kHighFreqs[std::clamp(p.highFreqIdx, 0, 6)];
        const double attenFreq = kHighAttenFreqs[std::clamp(p.highAttenFreqIdx, 0, 2)];

        const double lbNorm = std::clamp(static_cast<double>(p.lowBoostDial) / 10.0, 0.0, 1.0);
        const double laNorm = std::clamp(static_cast<double>(p.lowAttenDial) / 10.0, 0.0, 1.0);
        const double hbNorm = std::clamp(static_cast<double>(p.highBoostDial) / 10.0, 0.0, 1.0);
        const double bwNorm = std::clamp(static_cast<double>(p.bandwidthDial) / 10.0, 0.0, 1.0);
        const double haNorm = std::clamp(static_cast<double>(p.highAttenDial) / 10.0, 0.0, 1.0);

        // Famous Pultec Low-End Trick:
        // Low Boost acts around 1.15x nominal frequency with gentle slope;
        // Low Atten acts ~1.95x higher so simultaneous boost + cut adds deep weight while scooping 150-250 Hz mud!
        lowBoost.makeLowShelf(sr, lowFreq * 1.15, 0.56, lbNorm * 13.5);
        lowAtten.makeLowShelf(sr, lowFreq * 1.95, 0.52, -laNorm * 17.5);

        // High Boost passive LC tank: Bandwidth 0 = Sharp (Q=1.65), 10 = Broad silky air (Q=0.46)
        const double highQ = 1.65 - 1.19 * bwNorm;
        highBoost.makePeak(sr, highFreq, highQ, hbNorm * 16.0);

        // Passive High Attenuation shelf
        highAtten.makeHighShelf(sr, attenFreq, 0.58, -haNorm * 16.0);
    }

    double sampleRate = 48000.0;
    BiquadFilter lowBoostShelf;
    BiquadFilter lowAttenShelf;
    BiquadFilter highBoostBell;
    BiquadFilter highAttenShelf;
    DCBlocker dcBlocker;
};

} // namespace voxdsp
