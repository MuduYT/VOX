#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

#include "DSP/CleanupEQ.h"
#include "DSP/VocalPreamp.h"
#include "DSP/VocalDeEsser.h"
#include "DSP/Fet1176Compressor.h"
#include "DSP/Fairchild660Compressor.h"
#include "DSP/PultecMEQ5.h"
#include "DSP/PultecEQP1A.h"

class Vox76660AudioProcessor : public juce::AudioProcessor,
                               private juce::AudioProcessorValueTreeState::Listener
{
public:
    Vox76660AudioProcessor();
    ~Vox76660AudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }

    // Factory Presets
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Real-time Metering Accessors for GUI
    float getInputLevelDb() const noexcept     { return meterInDb.load(std::memory_order_relaxed); }
    float getOutputLevelDb() const noexcept    { return meterOutDb.load(std::memory_order_relaxed); }
    float getCleanupDynCutDb() const noexcept  { return cleanupEQ.getDynamicCutDb(); }
    float getPreampSat() const noexcept        { return vocalPreamp.getSaturationMeter(); }
    float getDeEsser1GrDb() const noexcept     { return deEsser1.getGainReductionDb(); }
    float getFet1176GrDb() const noexcept      { return fet1176.getGainReductionDb(); }
    float getFairchild660GrDb() const noexcept { return fairchild660.getGainReductionDb(); }
    float getDeEsser2GrDb() const noexcept     { return deEsser2.getGainReductionDb(); }

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void prepareChainForRate(double effectiveRate, bool enableDeEsserLookahead);
    void updateOversamplingLatency(int osIndex);
    void runVocalChain(float* const* channelPtrs, int numChannels, int numSamples);
    void processSingleChunk(juce::AudioBuffer<float>& chunkBuffer, int numChannels);

    juce::AudioProcessorValueTreeState apvts;

    // 8-Module Vocal Chain
    voxdsp::CleanupEQ cleanupEQ;
    voxdsp::VocalPreamp vocalPreamp;
    voxdsp::VocalDeEsser deEsser1;
    voxdsp::Fet1176Compressor fet1176;
    voxdsp::Fairchild660Compressor fairchild660;
    voxdsp::PultecMEQ5 pultecMEQ5;
    voxdsp::PultecEQP1A pultecEQP1A;
    voxdsp::VocalDeEsser deEsser2;

    // Oversampling (0 = 1x Zero-Latency, 1 = 2x, 2 = 4x)
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler2x;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler4x;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> dryDelayLine { 2048 };
    juce::AudioBuffer<float> dryBuffer;

    double hostSampleRate = 48000.0;
    int maxBlockSize = 512;
    int activeOversamplingIdx = -1;
    int currentLatencySamples = 0;
    int currentPresetIndex = 0;

    // I/O Auto-Link tracking
    std::atomic<bool> isUpdatingLinkedGain { false };
    float lastInputGainDb = 0.0f;

    // Smoothed Global Gains
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedInGain { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedOutGain { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedGlobalMix { 1.0f };

    std::atomic<float> meterInDb  { -96.0f };
    std::atomic<float> meterOutDb { -96.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Vox76660AudioProcessor)
};
