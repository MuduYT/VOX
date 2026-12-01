#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <complex>
#include <atomic>

namespace apexdsp
{

// FabFilter Pro-Q 4 Inspired 6-Band Surgical & Dynamic Vocal EQ
// - Band 0: Low-Cut (12, 24, 36, 48 dB/oct slopes, 20..300 Hz, quick 60/80/100/120 Hz buttons!)
// - Band 1: LowShelf / Bell (default 245 Hz Mud Cut, supports static + dynamic range!)
// - Band 2: Bell (default 500 Hz Dynamic Anti-Boxy EQ, live dynamic cut!)
// - Band 3: Bell (default 950 Hz / Mid sculpting, static + dynamic!)
// - Band 4: Bell (default 3800 Hz Presence / Harshness dynamic taming!)
// - Band 5: HighShelf / Bell / LowPass (default 11000 Hz Air / Roll-off, static + dynamic!)
class DynamicProEQ
{
public:
    static constexpr int kNumBands = 6;

    enum class BandShape
    {
        LowCut = 0,  // Band 0 uses slopeIndex: 0=12dB, 1=24dB, 2=36dB, 3=48dB/oct
        LowShelf,
        Bell,
        HighShelf,
        HighCut
    };

    struct BandParams
    {
        bool enabled = true;
        BandShape shape = BandShape::Bell;
        int slopeOrder = 1;         // For LowCut/HighCut: 0=12dB, 1=24dB, 2=36dB, 3=48dB/oct
        float freqHz = 1000.0f;     // 20..20000 Hz
        float gainDb = 0.0f;        // -18..+18 dB static gain
        float q = 1.2f;             // 0.25..12.0
        float dynRangeDb = 0.0f;    // -15..+15 dB dynamic EQ range (negative = dynamic cut like Pro-Q!)
        float dynThresholdDb = -22.0f; // -48..0 dB
    };

    struct Params
    {
        bool bypass = false;
        std::array<BandParams, kNumBands> bands;
    };

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        dynAttCoeff = static_cast<float>(std::exp(-1.0 / (0.0045 * sampleRate)));
        dynRelCoeff = static_cast<float>(std::exp(-1.0 / (0.0750 * sampleRate)));
        dynSmoothCoeff = static_cast<float>(std::exp(-1.0 / (0.0015 * sampleRate)));
        reset();
    }

    void reset() noexcept
    {
        for (auto& st : states)
        {
            for (auto& f : st.cascade)
                f.reset();
            st.scBp.reset();
            st.env = 0.0f;
            st.curDynDb = 0.0f;
            st.appliedGainDb = -999.0f;
            st.appliedFreq = -1.0f;
            st.appliedQ = -1.0f;
            st.appliedShape = -1;
        }
        for (auto& m : meterBandDynDb)
            m.store(0.0f, std::memory_order_relaxed);
        updateTick = 0;
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (p.bypass || numChannels <= 0 || numSamples <= 0)
        {
            for (auto& m : meterBandDynDb)
                m.store(0.0f, std::memory_order_relaxed);
            return;
        }

        const int chCount = std::min(numChannels, 2);

        // Configure static cascades & sidechain detectors for each band
        for (int b = 0; b < kNumBands; ++b)
        {
            const auto& bp = p.bands[static_cast<size_t>(b)];
            auto& st = states[static_cast<size_t>(b)];

            if (!bp.enabled)
            {
                for (auto& f : st.cascade) f.setBypass();
                st.curDynDb = 0.0f;
                meterBandDynDb[static_cast<size_t>(b)].store(0.0f, std::memory_order_relaxed);
                continue;
            }

            if (bp.shape == BandShape::LowCut || bp.shape == BandShape::HighCut)
            {
                configureCutCascade(st, bp);
            }
            else
            {
                for (int s = 1; s < 4; ++s)
                    st.cascade[static_cast<size_t>(s)].setBypass();

                if (std::abs(bp.dynRangeDb) > 0.05f)
                    st.scBp.makeBandPass(sampleRate, bp.freqHz, std::clamp(static_cast<double>(bp.q), 0.7, 6.0));
                else
                {
                    st.curDynDb = 0.0f;
                    configureSingleFilter(st.cascade[0], bp.shape, bp.freqHz, bp.q, bp.gainDb);
                }
            }
        }

        std::array<float, kNumBands> maxAbsDyn {};

        for (int i = 0; i < numSamples; ++i)
        {
            const bool doCoeffRefresh = ((updateTick++ & 7) == 0);

            for (int b = 0; b < kNumBands; ++b)
            {
                const auto& bp = p.bands[static_cast<size_t>(b)];
                if (!bp.enabled)
                    continue;

                auto& st = states[static_cast<size_t>(b)];
                const bool isCut = (bp.shape == BandShape::LowCut || bp.shape == BandShape::HighCut);

                if (!isCut && std::abs(bp.dynRangeDb) > 0.05f)
                {
                    float scPeak = 0.0f;
                    for (int ch = 0; ch < chCount; ++ch)
                        scPeak = std::max(scPeak, std::abs(st.scBp.processSample(ch, channels[ch][i])));

                    if (scPeak > st.env)
                        st.env = dynAttCoeff * st.env + (1.0f - dynAttCoeff) * scPeak;
                    else
                        st.env = dynRelCoeff * st.env + (1.0f - dynRelCoeff) * scPeak;

                    const float overDb = voxdsp::linToDbF(st.env) - bp.dynThresholdDb;
                    float targetDynDb = 0.0f;
                    if (overDb > -3.0f)
                    {
                        float effOver = (overDb < 3.0f) ? ((overDb + 3.0f) * (overDb + 3.0f) / 12.0f) : overDb;
                        const float ratioNorm = std::min(1.0f, effOver / 14.0f);
                        targetDynDb = bp.dynRangeDb * ratioNorm;
                    }

                    st.curDynDb = dynSmoothCoeff * st.curDynDb + (1.0f - dynSmoothCoeff) * targetDynDb;
                    if ( std::abs(st.curDynDb) > std::abs(maxAbsDyn[static_cast<size_t>(b)]) )
                        maxAbsDyn[static_cast<size_t>(b)] = st.curDynDb;

                    const float totalGainDb = bp.gainDb + st.curDynDb;
                    const bool paramsChanged = (std::abs(totalGainDb - st.appliedGainDb) > 0.025f)
                                            || (std::abs(bp.freqHz - st.appliedFreq) > 0.5f)
                                            || (std::abs(bp.q - st.appliedQ) > 0.01f)
                                            || (static_cast<int>(bp.shape) != st.appliedShape);
                    if (doCoeffRefresh && paramsChanged)
                    {
                        configureSingleFilter(st.cascade[0], bp.shape, bp.freqHz, bp.q, totalGainDb);
                        st.appliedGainDb = totalGainDb;
                        st.appliedFreq   = bp.freqHz;
                        st.appliedQ      = bp.q;
                        st.appliedShape  = static_cast<int>(bp.shape);
                    }
                }

                // Process audio sample through active stages
                const int numStages = isCut ? (std::clamp(bp.slopeOrder, 0, 3) + 1) : 1;
                for (int ch = 0; ch < chCount; ++ch)
                {
                    float s = channels[ch][i];
                    for (int stage = 0; stage < numStages; ++stage)
                        s = st.cascade[static_cast<size_t>(stage)].processSample(ch, s);
                    channels[ch][i] = s;
                }
            }
        }

        for (int b = 0; b < kNumBands; ++b)
            meterBandDynDb[static_cast<size_t>(b)].store(maxAbsDyn[static_cast<size_t>(b)], std::memory_order_relaxed);
    }

    float getBandDynamicOffsetDb(int bandIdx) const noexcept
    {
        if (bandIdx < 0 || bandIdx >= kNumBands)
            return 0.0f;
        return meterBandDynDb[static_cast<size_t>(bandIdx)].load(std::memory_order_relaxed);
    }

    // Exact analytical magnitude evaluation in dB for GUI Pro-Q 4 curve rendering!
    static float evaluateBandMagnitudeDb(const BandParams& bp, double evalFreqHz, float extraDynDb = 0.0f, double refSr = 48000.0) noexcept
    {
        if (!bp.enabled)
            return 0.0f;

        evalFreqHz = std::clamp(evalFreqHz, 15.0, refSr * 0.47);
        const double w = 2.0 * voxdsp::kPi * evalFreqHz / refSr;
        const std::complex<double> zInv = std::polar(1.0, -w);
        const std::complex<double> zInv2 = zInv * zInv;

        auto biquadMagDb = [&](double b0, double b1, double b2, double a1, double a2) noexcept -> float
        {
            const std::complex<double> num = b0 + b1 * zInv + b2 * zInv2;
            const std::complex<double> den = 1.0 + a1 * zInv + a2 * zInv2;
            const double mag = std::abs(num) / std::max(1.0e-12, std::abs(den));
            return static_cast<float>(20.0 * std::log10(std::max(1.0e-9, mag)));
        };

        const double fc = std::clamp(static_cast<double>(bp.freqHz), 18.0, refSr * 0.465);
        const double w0 = 2.0 * voxdsp::kPi * fc / refSr;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);

        if (bp.shape == BandShape::LowCut || bp.shape == BandShape::HighCut)
        {
            const int stages = std::clamp(bp.slopeOrder, 0, 3) + 1;
            static constexpr double kQs[4][4] = {
                { 0.7071, 0.7071, 0.7071, 0.7071 },
                { 0.5412, 1.3066, 0.7071, 0.7071 },
                { 0.5176, 0.7071, 1.9319, 0.7071 },
                { 0.5098, 0.6013, 0.8999, 2.5629 }
            };
            float sumDb = 0.0f;
            for (int s = 0; s < stages; ++s)
            {
                const double q = kQs[stages - 1][s];
                const double alpha = sinw / (2.0 * q);
                const double a0Inv = 1.0 / (1.0 + alpha);
                if (bp.shape == BandShape::LowCut)
                {
                    sumDb += biquadMagDb(((1.0 + cosw) * 0.5) * a0Inv, -(1.0 + cosw) * a0Inv, ((1.0 + cosw) * 0.5) * a0Inv,
                                         (-2.0 * cosw) * a0Inv, (1.0 - alpha) * a0Inv);
                }
                else
                {
                    sumDb += biquadMagDb(((1.0 - cosw) * 0.5) * a0Inv, (1.0 - cosw) * a0Inv, ((1.0 - cosw) * 0.5) * a0Inv,
                                         (-2.0 * cosw) * a0Inv, (1.0 - alpha) * a0Inv);
                }
            }
            return sumDb;
        }

        const double totalGain = static_cast<double>(bp.gainDb + extraDynDb);
        if (std::abs(totalGain) < 0.005)
            return 0.0f;

        const double q = std::max(0.2, static_cast<double>(bp.q));
        const double A = std::pow(10.0, totalGain / 40.0);
        const double alpha = sinw / (2.0 * q);

        if (bp.shape == BandShape::Bell)
        {
            const double a0Inv = 1.0 / (1.0 + alpha / A);
            return biquadMagDb((1.0 + alpha * A) * a0Inv, (-2.0 * cosw) * a0Inv, (1.0 - alpha * A) * a0Inv,
                               (-2.0 * cosw) * a0Inv, (1.0 - alpha / A) * a0Inv);
        }
        else if (bp.shape == BandShape::LowShelf)
        {
            const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
            const double a0Inv = 1.0 / ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha);
            return biquadMagDb((A * ((A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha)) * a0Inv,
                               (2.0 * A * ((A - 1.0) - (A + 1.0) * cosw)) * a0Inv,
                               (A * ((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha)) * a0Inv,
                               (-2.0 * ((A - 1.0) + (A + 1.0) * cosw)) * a0Inv,
                               ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha) * a0Inv);
        }
        else // HighShelf
        {
            const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
            const double a0Inv = 1.0 / ((A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha);
            return biquadMagDb((A * ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha)) * a0Inv,
                               (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosw)) * a0Inv,
                               (A * ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha)) * a0Inv,
                               (2.0 * ((A - 1.0) - (A + 1.0) * cosw)) * a0Inv,
                               ((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha) * a0Inv);
        }
    }

private:
    struct BandState
    {
        std::array<voxdsp::BiquadFilter, 4> cascade;
        voxdsp::BiquadFilter scBp;
        float env = 0.0f;
        float curDynDb = 0.0f;
        float appliedGainDb = -999.0f;
        float appliedFreq = -1.0f;
        float appliedQ = -1.0f;
        int appliedShape = -1;
    };

    void configureCutCascade(BandState& st, const BandParams& bp) noexcept
    {
        const int stages = std::clamp(bp.slopeOrder, 0, 3) + 1;
        static constexpr double kQs[4][4] = {
            { 0.7071, 0.7071, 0.7071, 0.7071 },
            { 0.5412, 1.3066, 0.7071, 0.7071 },
            { 0.5176, 0.7071, 1.9319, 0.7071 },
            { 0.5098, 0.6013, 0.8999, 2.5629 }
        };
        for (int s = 0; s < 4; ++s)
        {
            if (s < stages)
            {
                if (bp.shape == BandShape::LowCut)
                    st.cascade[static_cast<size_t>(s)].makeHighPass(sampleRate, bp.freqHz, kQs[stages - 1][s]);
                else
                    st.cascade[static_cast<size_t>(s)].makeLowPass(sampleRate, bp.freqHz, kQs[stages - 1][s]);
            }
            else
            {
                st.cascade[static_cast<size_t>(s)].setBypass();
            }
        }
    }

    void configureSingleFilter(voxdsp::BiquadFilter& f, BandShape shape, float freq, float q, float gainDb) noexcept
    {
        if (shape == BandShape::LowShelf)
            f.makeLowShelf(sampleRate, freq, q, gainDb);
        else if (shape == BandShape::HighShelf)
            f.makeHighShelf(sampleRate, freq, q, gainDb);
        else
            f.makePeak(sampleRate, freq, q, gainDb);
    }

    double sampleRate = 48000.0;
    float dynAttCoeff = 0.98f;
    float dynRelCoeff = 0.999f;
    float dynSmoothCoeff = 0.95f;
    int updateTick = 0;
    std::array<BandState, kNumBands> states;
    std::array<std::atomic<float>, kNumBands> meterBandDynDb {};
};

} // namespace apexdsp
