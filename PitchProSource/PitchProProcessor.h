#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <array>

#include "DSP/VoxPitchProEngine.h"
#include "PitchProParameters.h"

class VoxCraftPitchProProcessor : public juce::AudioProcessor,
                                  private juce::AudioProcessorValueTreeState::Listener,
                                  private juce::AsyncUpdater
{
public:
    VoxCraftPitchProProcessor();
    ~VoxCraftPitchProProcessor() override;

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
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    juce::UndoManager& getUndoManager() noexcept { return undoManager; }
    pitchdsp::VoxPitchProEngine& getEngine() noexcept { return engine; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Undo / Redo
    void performUndo() { undoManager.undo(); }
    void performRedo() { undoManager.redo(); }
    bool canUndo() const noexcept { return undoManager.canUndo(); }
    bool canRedo() const noexcept { return undoManager.canRedo(); }

    // User File Presets (.voxpreset) & Persistent A/B Compare
    juce::File getDefaultUserPresetsFolder() const;
    bool saveUserPresetToFile(const juce::File& file);
    bool loadUserPresetFromFile(const juce::File& file);
    const juce::String& getCustomPresetName() const noexcept { return customPresetName; }

    int getActiveABSlot() const noexcept { return activeABSlot; }
    void switchABSlot(int targetSlot);
    void copyCurrentToOtherABSlot();

    // Live Metering
    float getInputLevelDb() const noexcept  { return meterInDb.load(std::memory_order_relaxed); }
    float getOutputLevelDb() const noexcept { return meterOutDb.load(std::memory_order_relaxed); }

private:
    void parameterChanged(const juce::String& paramID, float newValue) override;
    void handleAsyncUpdate() override;
    void updateReportedLatency();

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    pitchdsp::PitchProParamPtrs cp;
    pitchdsp::VoxPitchProEngine engine;

    double hostSampleRate = 48000.0;
    std::atomic<int> reportedLatency { 0 };
    std::atomic<bool> lastHqState { false };

    int currentPresetIndex = 0;
    juce::String customPresetName;
    int activeABSlot = 0;
    std::array<juce::ValueTree, 2> abStates;

    std::atomic<float> meterInDb  { -60.0f };
    std::atomic<float> meterOutDb { -60.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoxCraftPitchProProcessor)
};
