#pragma once
#include <cmath>
#include <algorithm>
#include <array>

namespace voxdsp
{

constexpr double kPi = 3.14159265358979323846;

inline double dbToLin(double db) noexcept
{
    return std::pow(10.0, db * 0.05);
}

inline float dbToLinF(float db) noexcept
{
    return std::pow(10.0f, db * 0.05f);
}

inline float linToDbF(float lin) noexcept
{
    return 20.0f * std::log10(std::max(lin, 1.0e-9f));
}

// High-precision double-internal Transposed Direct Form II Biquad filter
// Safe across all sample rates including 2x/4x oversampling (up to 384kHz+).
class BiquadFilter
{
public:
    void reset() noexcept
    {
        z1 = { 0.0, 0.0 };
        z2 = { 0.0, 0.0 };
    }

    void setBypass() noexcept
    {
        b0 = 1.0; b1 = 0.0; b2 = 0.0;
        a1 = 0.0; a2 = 0.0;
    }

    void makeHighPass(double sampleRate, double freqHz, double q = 0.70710678) noexcept
    {
        freqHz = clampFreq(sampleRate, freqHz);
        q = std::max(q, 0.1);
        const double w0 = 2.0 * kPi * freqHz / sampleRate;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = sinw / (2.0 * q);

        const double a0Inv = 1.0 / (1.0 + alpha);
        b0 = ((1.0 + cosw) * 0.5) * a0Inv;
        b1 = -(1.0 + cosw) * a0Inv;
        b2 = ((1.0 + cosw) * 0.5) * a0Inv;
        a1 = (-2.0 * cosw) * a0Inv;
        a2 = (1.0 - alpha) * a0Inv;
    }

    void makeLowPass(double sampleRate, double freqHz, double q = 0.70710678) noexcept
    {
        freqHz = clampFreq(sampleRate, freqHz);
        q = std::max(q, 0.1);
        const double w0 = 2.0 * kPi * freqHz / sampleRate;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = sinw / (2.0 * q);

        const double a0Inv = 1.0 / (1.0 + alpha);
        b0 = ((1.0 - cosw) * 0.5) * a0Inv;
        b1 = (1.0 - cosw) * a0Inv;
        b2 = ((1.0 - cosw) * 0.5) * a0Inv;
        a1 = (-2.0 * cosw) * a0Inv;
        a2 = (1.0 - alpha) * a0Inv;
    }

    void makeBandPass(double sampleRate, double freqHz, double q = 1.5) noexcept
    {
        freqHz = clampFreq(sampleRate, freqHz);
        q = std::max(q, 0.1);
        const double w0 = 2.0 * kPi * freqHz / sampleRate;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = sinw / (2.0 * q);

        const double a0Inv = 1.0 / (1.0 + alpha);
        b0 = alpha * a0Inv;
        b1 = 0.0;
        b2 = -alpha * a0Inv;
        a1 = (-2.0 * cosw) * a0Inv;
        a2 = (1.0 - alpha) * a0Inv;
    }

    void makePeak(double sampleRate, double freqHz, double q, double gainDb) noexcept
    {
        if (std::abs(gainDb) < 0.001)
        {
            setBypass();
            return;
        }
        freqHz = clampFreq(sampleRate, freqHz);
        q = std::max(q, 0.1);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freqHz / sampleRate;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = sinw / (2.0 * q);

        const double a0Inv = 1.0 / (1.0 + alpha / A);
        b0 = (1.0 + alpha * A) * a0Inv;
        b1 = (-2.0 * cosw) * a0Inv;
        b2 = (1.0 - alpha * A) * a0Inv;
        a1 = (-2.0 * cosw) * a0Inv;
        a2 = (1.0 - alpha / A) * a0Inv;
    }

    void makeLowShelf(double sampleRate, double freqHz, double q, double gainDb) noexcept
    {
        if (std::abs(gainDb) < 0.001)
        {
            setBypass();
            return;
        }
        freqHz = clampFreq(sampleRate, freqHz);
        q = std::max(q, 0.1);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freqHz / sampleRate;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = sinw / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

        const double a0Inv = 1.0 / ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha);
        b0 = (A * ((A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha)) * a0Inv;
        b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * cosw)) * a0Inv;
        b2 = (A * ((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha)) * a0Inv;
        a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * cosw)) * a0Inv;
        a2 = ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha) * a0Inv;
    }

    void makeHighShelf(double sampleRate, double freqHz, double q, double gainDb) noexcept
    {
        if (std::abs(gainDb) < 0.001)
        {
            setBypass();
            return;
        }
        freqHz = clampFreq(sampleRate, freqHz);
        q = std::max(q, 0.1);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freqHz / sampleRate;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = sinw / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

        const double a0Inv = 1.0 / ((A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha);
        b0 = (A * ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha)) * a0Inv;
        b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosw)) * a0Inv;
        b2 = (A * ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha)) * a0Inv;
        a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosw)) * a0Inv;
        a2 = ((A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha) * a0Inv;
    }

    inline float processSample(int ch, float x) noexcept
    {
        const double in = static_cast<double>(x);
        const double out = b0 * in + z1[ch];
        z1[ch] = b1 * in - a1 * out + z2[ch];
        z2[ch] = b2 * in - a2 * out;
        return static_cast<float>(out);
    }

    // Magnitude response of the *current* coefficients at freqHz.
    // Used by GUI response curves so a display can never drift from the audio path.
    double getMagnitudeDb(double freqHz, double sampleRate) const noexcept
    {
        const double sr = std::max(sampleRate, 1.0);
        const double w = 2.0 * kPi * std::clamp(freqHz, 1.0, sr * 0.4999) / sr;
        const double cw = std::cos(w), sw = std::sin(w);
        const double c2w = std::cos(2.0 * w), s2w = std::sin(2.0 * w);

        const double numRe = b0 + b1 * cw + b2 * c2w;
        const double numIm = -(b1 * sw + b2 * s2w);
        const double denRe = 1.0 + a1 * cw + a2 * c2w;
        const double denIm = -(a1 * sw + a2 * s2w);

        const double num = std::sqrt(numRe * numRe + numIm * numIm);
        const double den = std::max(std::sqrt(denRe * denRe + denIm * denIm), 1.0e-12);
        return 20.0 * std::log10(std::max(num / den, 1.0e-12));
    }

private:
    static double clampFreq(double sampleRate, double freqHz) noexcept
    {
        return std::clamp(freqHz, 10.0, std::max(20.0, sampleRate * 0.465));
    }

    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    std::array<double, 2> z1 { 0.0, 0.0 };
    std::array<double, 2> z2 { 0.0, 0.0 };
};

// 1st-order ultra-low-frequency DC blocker (~8 Hz) for asymmetric analog saturation stages
class DCBlocker
{
public:
    void prepare(double sampleRate) noexcept
    {
        coeff = 1.0 - (2.0 * kPi * 8.0 / std::max(sampleRate, 8000.0));
        coeff = std::clamp(coeff, 0.9, 0.9999);
        reset();
    }

    void reset() noexcept
    {
        xPrev = { 0.0, 0.0 };
        yPrev = { 0.0, 0.0 };
    }

    inline float processSample(int ch, float x) noexcept
    {
        const double in = static_cast<double>(x);
        const double out = in - xPrev[ch] + coeff * yPrev[ch];
        xPrev[ch] = in;
        yPrev[ch] = out;
        return static_cast<float>(out);
    }

private:
    double coeff = 0.9985;
    std::array<double, 2> xPrev { 0.0, 0.0 };
    std::array<double, 2> yPrev { 0.0, 0.0 };
};

} // namespace voxdsp
