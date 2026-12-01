#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>

#include "../Source/DSP/VocalDeEsser.h"
#include "../Source/DSP/Fet1176Compressor.h"
#include "../Source/DSP/PultecMEQ5.h"
#include "../Source/DSP/PultecEQP1A.h"

#include "DSP/VocalNoiseGate.h"
#include "DSP/SpectrumAnalyzerFIFO.h"
#include "DSP/DynamicProEQ.h"
#include "DSP/MultiPreamp.h"
#include "DSP/AutoVocalAnalyzer.h"
#include "DSP/MultiSlowCompressor.h"
#include "DSP/ParallelModulationFX.h"
#include "DSP/ParallelDuckingSpaceFX.h"
#include "DSP/AirExciterLimiter.h"

class ApexVocalSuiteProcessor : public juce::AudioProcessor,
                                private juce::AudioProcessorValueTreeState::Listener
{
public:
    ApexVocalSuiteProcessor();
    ~ApexVocalSuiteProcessor() override;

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
    double getTailLengthSeconds() const override { return 3.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Auto-Analyze API (Syrup-style smart vocal calibration)
    void triggerAutoVocalAnalyze() noexcept { autoAnalyzer.startAnalysis(); }
    bool isAutoAnalyzing() const noexcept   { return autoAnalyzer.isAnalyzing(); }
    float getAutoAnalyzeProgress() const noexcept { return autoAnalyzer.getProgress(); }
    void pollAndApplyAutoAnalysis();

    // Real-time Pre & Post EQ FFT Spectrum FIFOs for Pro-EQ 4 Display
    apexdsp::SpectrumAnalyzerFIFO& getPreEqFifo() noexcept  { return preEqFifo; }
    apexdsp::SpectrumAnalyzerFIFO& getPostEqFifo() noexcept { return postEqFifo; }
    apexdsp::DynamicProEQ::Params buildCurrentProEqParams(float cleanupMacroScale = 1.0f) const noexcept;
    float getProEqBandDynDb(int band) const noexcept { return proEq.getBandDynamicOffsetDb(band); }

    // Metering Accessors for Vintage Hardware GUI
    float getInputLevelDb() const noexcept   { return meterInDb.load(std::memory_order_relaxed); }
    float getOutputLevelDb() const noexcept  { return meterOutDb.load(std::memory_order_relaxed); }
    float getGateAttenDb() const noexcept    { return noiseGate.getAttenuationDb(); }
    float getPreampSat() const noexcept      { return multiPreamp.getSaturationMeter(); }
    float getDeEsser1GrDb() const noexcept   { return deEsser1.getGainReductionDb(); }
    float getFet1176GrDb() const noexcept    { return fet1176.getGainReductionDb(); }
    float getSlowCompGrDb() const noexcept   { return slowComp.getGainReductionDb(); }
    float getDeEsser2GrDb() const noexcept   { return deEsser2.getGainReductionDb(); }
    float getDelayDuckDb() const noexcept    { return spaceFX.getDelayDuckDb(); }
    float getReverbDuckDb() const noexcept   { return spaceFX.getReverbDuckDb(); }
    float getHallDuckDb() const noexcept     { return spaceFX.getHallDuckDb(); }
    float getLimiterGrDb() const noexcept    { return airLimiter.getLimiterGrDb(); }
    double getCurrentHostBpm() const noexcept { return currentBpm.load(std::memory_order_relaxed); }

private:
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void prepareChainForRate(double effectiveRate, bool enableDeEsserLookahead);
    void updateOversamplingLatency(int osIndex);
    void runCoreInsertChain(float* const* channelPtrs, int numChannels, int numSamples, int fftDecimStep);
    void processSingleChunk(juce::AudioBuffer<float>& chunkBuffer, int numChannels);

    juce::AudioProcessorValueTreeState apvts;

    // Core Insert Modules
    apexdsp::AutoVocalAnalyzer autoAnalyzer;
    apexdsp::VocalNoiseGate noiseGate;
    apexdsp::SpectrumAnalyzerFIFO preEqFifo;
    apexdsp::DynamicProEQ proEq;
    apexdsp::SpectrumAnalyzerFIFO postEqFifo;
    apexdsp::MultiPreamp multiPreamp;
    voxdsp::VocalDeEsser deEsser1;
    voxdsp::Fet1176Compressor fet1176;
    apexdsp::MultiSlowCompressor slowComp;
    voxdsp::PultecMEQ5 pultecMEQ5;
    voxdsp::PultecEQP1A pultecEQP1A;
    voxdsp::VocalDeEsser deEsser2;

    // Internal Parallel Send FX Bus (runs at base stereo host rate for lush efficiency & stereo width!)
    apexdsp::ParallelModulationFX modFX;
    apexdsp::ParallelDuckingSpaceFX spaceFX;
    apexdsp::AirExciterLimiter airLimiter;

    juce::AudioBuffer<float> parallelWetBus;
    juce::AudioBuffer<float> dryBuffer;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler2x;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler4x;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> dryDelayLine { 2048 };

    double hostSampleRate = 48000.0;
    int maxBlockSize = 512;
    int activeOversamplingIdx = -1;
    int currentLatencySamples = 0;
    int currentPresetIndex = 0;

    std::atomic<bool> isUpdatingLinkedGain { false };
    float lastInputGainDb = 0.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedInGain { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedOutGain { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedGlobalMix { 1.0f };

    std::atomic<float> meterInDb  { -96.0f };
    std::atomic<float> meterOutDb { -96.0f };
    std::atomic<double> currentBpm { 120.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApexVocalSuiteProcessor)
};
