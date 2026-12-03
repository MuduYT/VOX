#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <array>

#include "../Source/DSP/VocalDeEsser.h"
#include "../Source/DSP/PultecMEQ5.h"
#include "../Source/DSP/PultecEQP1A.h"

#include "DSP/VocalNoiseGate.h"
#include "DSP/SpectrumAnalyzerFIFO.h"
#include "DSP/DynamicProEQ.h"
#include "DSP/MultiPreamp.h"
#include "DSP/AutoVocalAnalyzer.h"
#include "DSP/MultiFetCompressor.h"
#include "DSP/MultiSlowCompressor.h"
#include "DSP/MultibandCompressor.h"
#include "DSP/ParallelModulationFX.h"
#include "DSP/ParallelDuckingSpaceFX.h"
#include "DSP/AirExciterLimiter.h"
#include "../PitchProSource/DSP/VoxPitchProEngine.h"
#include "../PitchProSource/PitchProParameters.h"

class ApexVocalSuiteProcessor : public juce::AudioProcessor,
                                private juce::AudioProcessorValueTreeState::Listener,
                                private juce::AsyncUpdater
{
public:
    struct PresetCatalogInfo
    {
        juce::String id;
        juce::String category;
        juce::String description;
        juce::String references;
        juce::String tags;
        juce::String role;
    };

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
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    bool isSimpleMode() const noexcept { return uiSimpleMode.load(std::memory_order_relaxed); }
    void setSimpleMode(bool shouldUseSimpleMode) noexcept
    {
        uiSimpleMode.store(shouldUseSimpleMode, std::memory_order_relaxed);
    }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;
    PresetCatalogInfo getPresetCatalogInfo(int programIndex) const;
    static juce::StringArray getPresetCategories();
    bool isPresetFavorite(const juce::String& presetId) const;
    void setPresetFavorite(const juce::String& presetId, bool shouldBeFavorite);

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    juce::UndoManager& getUndoManager() noexcept { return undoManager; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Undo / Redo API
    void performUndo() { undoManager.undo(); }
    void performRedo() { undoManager.redo(); }
    bool canUndo() const noexcept { return undoManager.canUndo(); }
    bool canRedo() const noexcept { return undoManager.canRedo(); }

    // Auto-Analyze API
    void triggerAutoVocalAnalyze() noexcept { autoAnalyzeLastValid = true; autoAnalyzeStatusText = "LISTENING TO VOCAL..."; autoAnalyzer.startAnalysis(); }
    bool isAutoAnalyzing() const noexcept   { return autoAnalyzer.isAnalyzing(); }
    float getAutoAnalyzeProgress() const noexcept { return autoAnalyzer.getProgress(); }
    void pollAndApplyAutoAnalysis();
    const juce::String& getAutoAnalyzeStatusText() const noexcept { return autoAnalyzeStatusText; }
    bool wasLastAutoAnalyzeValid() const noexcept { return autoAnalyzeLastValid; }

    // Multiband Auto-Learn & Sub-Presets API
    void triggerMultibandLearn() noexcept { multibandComp.startLearn(); }
    bool isMultibandLearning() const noexcept { return multibandComp.isLearning(); }
    float getMultibandLearnProgress() const noexcept { return multibandComp.getLearnProgress(); }
    void pollAndApplyMultibandLearn();
    void applyMultibandStylePreset(int styleIndex);
    int getLastMultibandStylePreset() const noexcept { return activeMbStylePreset; }

    // Module-local presets: each entry writes only that module's own parameter IDs.
    // Recall uses host gestures so automation and undo see a normal edit.
    bool applyModulePreset(const juce::String& moduleId, int presetIndex);
    static juce::StringArray getModulePresetNames(const juce::String& moduleId);
    static juce::StringArray getModulePresetParameterIds(const juce::String& moduleId);

    // User File Presets (.voxpreset) & Persistent A/B Compare
    juce::File getDefaultUserPresetsFolder() const;
    bool saveUserPresetToFile(const juce::File& file);
    bool loadUserPresetFromFile(const juce::File& file);
    const juce::String& getCustomPresetName() const noexcept { return customPresetName; }

    int getActiveABSlot() const noexcept { return activeABSlot; }
    void switchABSlot(int targetSlot);
    void copyCurrentToOtherABSlot();

    // Real-time Pitch Pro Engine & FFT Spectrum FIFOs (Dyn-EQ 6 & Multiband)
    pitchdsp::VoxPitchProEngine& getPitchEngine() noexcept  { return pitchEngine; }
    apexdsp::SpectrumAnalyzerFIFO& getPreEqFifo() noexcept  { return preEqFifo; }
    apexdsp::SpectrumAnalyzerFIFO& getPostEqFifo() noexcept { return postEqFifo; }
    apexdsp::SpectrumAnalyzerFIFO& getMbFifo() noexcept     { return mbFifo; }

    apexdsp::DynamicProEQ::Params buildCurrentProEqParams(float cleanupMacroScale = 1.0f) const noexcept;
    apexdsp::MultibandCompressor::Params buildCurrentMultibandParams(float compMacroScale = 1.0f) const noexcept;
    float getProEqBandDynDb(int band) const noexcept { return proEq.getBandDynamicOffsetDb(band); }

    // Live Hardware Metering Accessors
    float getInputLevelDb() const noexcept   { return meterInDb.load(std::memory_order_relaxed); }
    float getOutputLevelDb() const noexcept  { return meterOutDb.load(std::memory_order_relaxed); }
    float getGateAttenDb() const noexcept    { return noiseGate.getAttenuationDb(); }
    float getGateInputDb() const noexcept    { return noiseGate.getInputLevelDb(); }
    bool getGateOpen() const noexcept        { return noiseGate.isGateOpen(); }
    bool getGateHolding() const noexcept     { return noiseGate.isGateHolding(); }
    float getPreampSat() const noexcept      { return multiPreamp.getSaturationMeter(); }
    float getPreampInputPeakDb() const noexcept { return multiPreamp.getInputPeakDb(); }
    float getPreampOutputPeakDb() const noexcept { return multiPreamp.getOutputPeakDb(); }
    bool getPreampClipping() const noexcept  { return multiPreamp.isClipping(); }
    float getDeEsser1GrDb() const noexcept   { return deEsser1.getGainReductionDb(); }
    float getDeEsser1SibilanceDb() const noexcept { return deEsser1.getSibilanceLevelDb(); }
    float getDeEsser1BodyDb() const noexcept { return deEsser1.getBodyLevelDb(); }
    float getFet1176GrDb() const noexcept    { return fetComp.getGainReductionDb(); }
    float getFetThdNorm() const noexcept     { return fetComp.getThdMeterNorm(); }
    float getSlowCompGrDb() const noexcept   { return slowComp.getGainReductionDb(); }
    bool  getSlowOverflow() const noexcept   { return slowComp.getOverflowFlag(); }
    float getMbBandGainDb(int b) const noexcept  { return multibandComp.getBandGainDb(b); }
    float getMbBandLevelDb(int b) const noexcept { return multibandComp.getBandLevelDb(b); }
    float getDeEsser2GrDb() const noexcept   { return deEsser2.getGainReductionDb(); }
    float getDeEsser2SibilanceDb() const noexcept { return deEsser2.getSibilanceLevelDb(); }
    float getDeEsser2BodyDb() const noexcept { return deEsser2.getBodyLevelDb(); }
    float getDelayDuckDb() const noexcept    { return spaceFX.getDelayDuckDb(); }
    float getReverbDuckDb() const noexcept   { return spaceFX.getReverbDuckDb(); }
    float getHallDuckDb() const noexcept     { return spaceFX.getHallDuckDb(); }
    float getLimiterGrDb() const noexcept    { return airLimiter.getLimiterGrDb(); }
    double getCurrentHostBpm() const noexcept { return currentBpm.load(std::memory_order_relaxed); }

private:
    struct CachedParams
    {
        std::atomic<float>* inGain = nullptr;
        std::atomic<float>* outGain = nullptr;
        std::atomic<float>* ioLink = nullptr;
        std::atomic<float>* oversampling = nullptr;
        std::atomic<float>* globalMix = nullptr;
        std::atomic<float>* globalBypass = nullptr;

        std::atomic<float>* macCleanup = nullptr;
        std::atomic<float>* macWarmth = nullptr;
        std::atomic<float>* macComp = nullptr;
        std::atomic<float>* macAir = nullptr;
        std::atomic<float>* macWidth = nullptr;
        std::atomic<float>* macSpace = nullptr;

        std::atomic<float>* gateBypass = nullptr;
        std::atomic<float>* gateThresh = nullptr;
        std::atomic<float>* gateRange = nullptr;
        std::atomic<float>* gateAtt = nullptr;
        std::atomic<float>* gateHold = nullptr;
        std::atomic<float>* gateRel = nullptr;

        std::atomic<float>* eqBypass = nullptr;
        struct EqBandPtrs
        {
            std::atomic<float>* en = nullptr;
            std::atomic<float>* shape = nullptr;
            std::atomic<float>* slope = nullptr;
            std::atomic<float>* freq = nullptr;
            std::atomic<float>* gain = nullptr;
            std::atomic<float>* q = nullptr;
            std::atomic<float>* dyn = nullptr;
            std::atomic<float>* thresh = nullptr;
        };
        std::array<EqBandPtrs, 6> eq {};

        std::atomic<float>* preBypass = nullptr;
        std::atomic<float>* preModel = nullptr;
        std::atomic<float>* preDrive = nullptr;
        std::atomic<float>* preTone = nullptr;
        std::atomic<float>* preTrim = nullptr;

        std::atomic<float>* ds1Bypass = nullptr;
        std::atomic<float>* ds1Freq = nullptr;
        std::atomic<float>* ds1Thresh = nullptr;
        std::atomic<float>* ds1Range = nullptr;
        std::atomic<float>* ds1Listen = nullptr;

        std::atomic<float>* fetBypass = nullptr;
        std::atomic<float>* fetRev = nullptr;
        std::atomic<float>* fetRatio = nullptr;
        std::atomic<float>* fetInput = nullptr;
        std::atomic<float>* fetOutput = nullptr;
        std::atomic<float>* fetAttack = nullptr;
        std::atomic<float>* fetRelease = nullptr;
        std::atomic<float>* fetScHpf = nullptr;
        std::atomic<float>* fetChar = nullptr;
        std::atomic<float>* fetMod = nullptr;
        std::atomic<float>* fetMix = nullptr;

        std::atomic<float>* slowBypass = nullptr;
        std::atomic<float>* slowModel = nullptr;
        std::atomic<float>* slowIn = nullptr;
        std::atomic<float>* slowPr = nullptr;
        std::atomic<float>* slowTc = nullptr;
        std::atomic<float>* slowKnee = nullptr;
        std::atomic<float>* slowEmph = nullptr;
        std::atomic<float>* slowMakeup = nullptr;
        std::atomic<float>* slowMix = nullptr;
        std::atomic<float>* slowChar = nullptr;
        std::atomic<float>* slowShape = nullptr;
        std::atomic<float>* slowStereo = nullptr;
        std::atomic<float>* slowOptDeep = nullptr;
        std::atomic<float>* slowOptNeg = nullptr;
        std::atomic<float>* slowOptRel = nullptr;

        std::atomic<float>* mbBypass = nullptr;
        std::atomic<float>* mbOtt = nullptr;
        std::atomic<float>* mbDepth = nullptr;
        std::atomic<float>* mbTime = nullptr;
        std::atomic<float>* mbLink = nullptr;
        std::atomic<float>* mbAutoMk = nullptr;
        std::atomic<float>* mbDelta = nullptr;
        std::atomic<float>* mbOut = nullptr;
        std::atomic<float>* mbMix = nullptr;
        std::array<std::atomic<float>*, 3> mbXover {};
        struct MbBandPtrs
        {
            std::atomic<float>* en = nullptr;
            std::atomic<float>* solo = nullptr;
            std::atomic<float>* thresh = nullptr;
            std::atomic<float>* ratio = nullptr;
            std::atomic<float>* range = nullptr;
            std::atomic<float>* up = nullptr;
            std::atomic<float>* att = nullptr;
            std::atomic<float>* rel = nullptr;
            std::atomic<float>* gain = nullptr;
        };
        std::array<MbBandPtrs, 4> mb {};

        std::atomic<float>* meqBypass = nullptr;
        std::atomic<float>* meqLpFreq = nullptr;
        std::atomic<float>* meqLpGain = nullptr;
        std::atomic<float>* meqDipFreq = nullptr;
        std::atomic<float>* meqDipGain = nullptr;
        std::atomic<float>* meqHpFreq = nullptr;
        std::atomic<float>* meqHpGain = nullptr;

        std::atomic<float>* eqpBypass = nullptr;
        std::atomic<float>* eqpLfFreq = nullptr;
        std::atomic<float>* eqpLfBoost = nullptr;
        std::atomic<float>* eqpLfAtten = nullptr;
        std::atomic<float>* eqpHfFreq = nullptr;
        std::atomic<float>* eqpHfBoost = nullptr;
        std::atomic<float>* eqpHfBw = nullptr;
        std::atomic<float>* eqpHaFreq = nullptr;
        std::atomic<float>* eqpHaAtten = nullptr;

        std::atomic<float>* ds2Bypass = nullptr;
        std::atomic<float>* ds2Shape = nullptr;
        std::atomic<float>* ds2Freq = nullptr;
        std::atomic<float>* ds2Thresh = nullptr;
        std::atomic<float>* ds2Range = nullptr;
        std::atomic<float>* ds2Listen = nullptr;

        std::atomic<float>* dblBypass = nullptr;
        std::atomic<float>* dblSend = nullptr;
        std::atomic<float>* dblDetune = nullptr;
        std::atomic<float>* dblDelay = nullptr;
        std::atomic<float>* dblWidth = nullptr;

        std::atomic<float>* chrBypass = nullptr;
        std::atomic<float>* chrMode = nullptr;
        std::atomic<float>* chrSend = nullptr;
        std::atomic<float>* chrRate = nullptr;
        std::atomic<float>* chrDepth = nullptr;
        std::atomic<float>* chrWarmth = nullptr;
        std::atomic<float>* chrWidth = nullptr;

        std::atomic<float>* dlyBypass = nullptr;
        std::atomic<float>* dlyMode = nullptr;
        std::atomic<float>* dlySync = nullptr;
        std::atomic<float>* dlyDiv = nullptr;
        std::atomic<float>* dlyTime = nullptr;
        std::atomic<float>* dlyFb = nullptr;
        std::atomic<float>* dlyHcut = nullptr;
        std::atomic<float>* dlyDuck = nullptr;
        std::atomic<float>* dlySend = nullptr;

        std::atomic<float>* revBypass = nullptr;
        std::atomic<float>* revType = nullptr;
        std::atomic<float>* revPre = nullptr;
        std::atomic<float>* revDecay = nullptr;
        std::atomic<float>* revDamp = nullptr;
        std::atomic<float>* revDuck = nullptr;
        std::atomic<float>* revSend = nullptr;

        std::atomic<float>* hallBypass = nullptr;
        std::atomic<float>* hallType = nullptr;
        std::atomic<float>* hallPre = nullptr;
        std::atomic<float>* hallSize = nullptr;
        std::atomic<float>* hallLcut = nullptr;
        std::atomic<float>* hallDuck = nullptr;
        std::atomic<float>* hallSend = nullptr;

        std::atomic<float>* airBypass = nullptr;
        std::atomic<float>* airAmt = nullptr;
        std::atomic<float>* airFreq = nullptr;

        std::atomic<float>* limBypass = nullptr;
        std::atomic<float>* limDrive = nullptr;
        std::atomic<float>* limClip = nullptr;
        std::atomic<float>* limCeil = nullptr;
    };

    void cacheParameterPointers();
    void sanitizeLoadedParameters();
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;
    void prepareChainForRate(double effectiveRate, bool enableLookahead);
    void updateOversamplingLatency(int osIndex, bool syncHostReport);
    void runCoreInsertChain(float* const* channelPtrs, int numChannels, int numSamples, int fftDecimStep);
    void processSingleChunk(juce::AudioBuffer<float>& chunkBuffer, int numChannels);

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    CachedParams cp;
    pitchdsp::PitchProParamPtrs pitchCp;

    // Core Insert Modules
    pitchdsp::VoxPitchProEngine pitchEngine;
    apexdsp::AutoVocalAnalyzer autoAnalyzer;
    apexdsp::VocalNoiseGate noiseGate;
    apexdsp::SpectrumAnalyzerFIFO preEqFifo;
    apexdsp::DynamicProEQ proEq;
    apexdsp::SpectrumAnalyzerFIFO postEqFifo;
    apexdsp::MultiPreamp multiPreamp;
    voxdsp::VocalDeEsser deEsser1;
    apexdsp::MultiFetCompressor fetComp;
    apexdsp::MultiSlowCompressor slowComp;
    apexdsp::SpectrumAnalyzerFIFO mbFifo;
    apexdsp::MultibandCompressor multibandComp;
    voxdsp::PultecMEQ5 pultecMEQ5;
    voxdsp::PultecEQP1A pultecEQP1A;
    voxdsp::VocalDeEsser deEsser2;

    // Internal Parallel Send FX Bus & Final Master Polish
    apexdsp::ParallelModulationFX modFX;
    apexdsp::ParallelDuckingSpaceFX spaceFX;
    apexdsp::AirExciterLimiter airLimiter;

    juce::AudioBuffer<float> parallelWetBus;
    juce::AudioBuffer<float> dryBuffer;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler2x;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler4x;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> dryDelayLine { 8192 };

    double hostSampleRate = 48000.0;
    int maxBlockSize = 512;
    int activeOversamplingIdx = -1;
    int activePitchLatMode = -1;
    int currentLatencySamples = 0;
    float currentLatencyFloat = 0.0f;
    int osFadeTotalSamples = 256;
    int osFadeRemaining = 0;
    float previousLatencyFloat = 0.0f;
    int latencyTransitionTotal = 0;
    int latencyTransitionRemaining = 0;

    int currentPresetIndex = 0;
    int activeMbStylePreset = 0;
    juce::String customPresetName;
    mutable juce::CriticalSection presetFavoriteLock;
    juce::StringArray favoritePresetIds;
    juce::String autoAnalyzeStatusText { "READY (SING ~3s TO CALIBRATE)" };
    bool autoAnalyzeLastValid = true;

    // Persistent A/B State Storage
    int activeABSlot = 0;
    juce::ValueTree abSnapshots[2];
    int abPresetIndices[2] = { 0, 0 };
    juce::String abCustomNames[2];
    bool abInitialized = false;

    // Lock-free AsyncUpdater messaging between audio & message threads
    std::atomic<bool> isUpdatingLinkedGain { false };
    std::atomic<float> lastInputGainDb { 0.0f };
    std::atomic<float> pendingLinkedOutDeltaDb { 0.0f };
    std::atomic<int> pendingLatencyReport { -1 };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedInGain { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedOutGain { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedGlobalMix { 1.0f };

    std::atomic<float> meterInDb  { -96.0f };
    std::atomic<float> meterOutDb { -96.0f };
    std::atomic<double> currentBpm { 120.0 };
    std::atomic<bool> uiSimpleMode { true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApexVocalSuiteProcessor)
};
