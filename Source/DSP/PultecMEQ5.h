#pragma once
#include "BiquadFilter.h"

namespace voxdsp
{

// Stage 6: Pultec MEQ-5 Midrange Program Equalizer
// Passive LC 3-band midrange sculpting with cathode-follower tube output warmth:
// - Low-Mid Peak (0..10): 200, 300, 500, 700, 1000 Hz
// - Mid Dip      (0..10): 200, 300, 500, 700, 1500, 2000, 3000, 4000, 5000, 7000 Hz
// - High-Mid Peak(0..10): 1500, 2000, 3000, 4000, 5000 Hz
class PultecMEQ5
{
public:
    struct Params
    {
        bool bypass = false;
        int lowPeakFreqIdx = 1;   // 0=200, 1=300, 2=500, 3=700, 4=1000 Hz
        float lowPeakDial = 0.0f; // 0..10
        int midDipFreqIdx = 4;    // 0=200, 1=300, 2=500, 3=700, 4=1.5k, 5=2k, 6=3k, 7=4k, 8=5k, 9=7k
        float midDipDial = 0.0f;  // 0..10
        int highPeakFreqIdx = 2;  // 0=1.5k, 1=2k, 2=3k, 3=4k, 4=5k Hz
        float highPeakDial = 0.0f;// 0..10
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dcBlocker.prepare(sampleRate);
        reset();
    }

    void reset() noexcept
    {
        lowPeakFilter.reset();
        midDipFilter.reset();
        highPeakFilter.reset();
        dcBlocker.reset();
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
            return;

        static constexpr double kLowPeakFreqs[5]  = { 200.0, 300.0, 500.0, 700.0, 1000.0 };
        static constexpr double kMidDipFreqs[10]  = { 200.0, 300.0, 500.0, 700.0, 1500.0, 2000.0, 3000.0, 4000.0, 5000.0, 7000.0 };
        static constexpr double kHighPeakFreqs[5] = { 1500.0, 2000.0, 3000.0, 4000.0, 5000.0 };

        const double lpFreq = kLowPeakFreqs[std::clamp(p.lowPeakFreqIdx, 0, 4)];
        const double mdFreq = kMidDipFreqs[std::clamp(p.midDipFreqIdx, 0, 9)];
        const double hpFreq = kHighPeakFreqs[std::clamp(p.highPeakFreqIdx, 0, 4)];

        // Passive LC inductor curves widen gently at low boost and focus subtly at higher boost
        const double lpNorm = std::clamp(static_cast<double>(p.lowPeakDial) / 10.0, 0.0, 1.0);
        const double mdNorm = std::clamp(static_cast<double>(p.midDipDial) / 10.0, 0.0, 1.0);
        const double hpNorm = std::clamp(static_cast<double>(p.highPeakDial) / 10.0, 0.0, 1.0);

        lowPeakFilter.makePeak(sampleRate, lpFreq, 0.65 + 0.45 * lpNorm, lpNorm * 10.0);
        midDipFilter.makePeak(sampleRate, mdFreq, 0.85 + 0.65 * mdNorm, -mdNorm * 11.0);
        highPeakFilter.makePeak(sampleRate, hpFreq, 0.62 + 0.42 * hpNorm, hpNorm * 10.0);

        const int chCount = std::min(numChannels, 2);
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < chCount; ++ch)
            {
                float s = channels[ch][i];
                s = lowPeakFilter.processSample(ch, s);
                s = midDipFilter.processSample(ch, s);
                s = highPeakFilter.processSample(ch, s);

                // Subtle 12AX7/12AU7 cathode-follower tube makeup stage
                const float tube = s + 0.018f * s * s;
                s = dcBlocker.processSample(ch, std::tanh(tube * 1.03f) / 1.028f);
                channels[ch][i] = s;
            }
        }
    }

private:
    double sampleRate = 48000.0;
    BiquadFilter lowPeakFilter;
    BiquadFilter midDipFilter;
    BiquadFilter highPeakFilter;
    DCBlocker dcBlocker;
};

} // namespace voxdsp
