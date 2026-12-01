#pragma once
#include <array>
#include <atomic>
#include <algorithm>

namespace apexdsp
{

// Lock-free Single-Producer Single-Consumer Audio Ring Buffer for Pre & Post Real-Time FFT Spectrum Display
class SpectrumAnalyzerFIFO
{
public:
    static constexpr int kFftOrder = 11;
    static constexpr int kFftSize  = 1 << kFftOrder; // 2048 samples (~23 Hz resolution, silky 60 FPS!)
    static constexpr int kRingSize = 8192;

    void pushSamples(const float* ch0, const float* ch1, int numSamples, int decimationStep = 1) noexcept
    {
        if (ch0 == nullptr || numSamples <= 0)
            return;

        const int step = std::max(1, decimationStep);
        int wi = writeIndex.load(std::memory_order_relaxed);
        for (int i = 0; i < numSamples; i += step)
        {
            const float mono = (ch1 != nullptr) ? 0.5f * (ch0[i] + ch1[i]) : ch0[i];
            ring[static_cast<size_t>(wi)] = mono;
            wi = (wi + 1) & (kRingSize - 1);
        }
        writeIndex.store(wi, std::memory_order_release);
        samplesAvailable.store(true, std::memory_order_release);
    }

    bool pullLatestBlock(float* destFftBuffer) noexcept
    {
        if (!samplesAvailable.exchange(false, std::memory_order_acq_rel))
            return false;

        const int wi = writeIndex.load(std::memory_order_acquire);
        int start = (wi - kFftSize + kRingSize) & (kRingSize - 1);
        for (int i = 0; i < kFftSize; ++i)
        {
            destFftBuffer[i] = ring[static_cast<size_t>(start)];
            start = (start + 1) & (kRingSize - 1);
        }
        return true;
    }

private:
    std::array<float, kRingSize> ring {};
    std::atomic<int> writeIndex { 0 };
    std::atomic<bool> samplesAvailable { false };
};

} // namespace apexdsp
