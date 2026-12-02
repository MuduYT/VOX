#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PitchProProcessor.h"
#include "GUI/PitchProComponent.h"
#include "../Source/GUI/RackLookAndFeel.h"
#include "../Source/GUI/AnalogVUMeter.h"

class VoxCraftPitchProEditor : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    static constexpr int kBaseWidth  = 1320;
    static constexpr int kBaseHeight = 740;

    explicit VoxCraftPitchProEditor(VoxCraftPitchProProcessor&);
    ~VoxCraftPitchProEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void refreshForSnapshot() { timerCallback(); }

private:
    void timerCallback() override;
    void savePresetDialog();
    void loadPresetDialog();

    class RootCanvas : public juce::Component
    {
    public:
        explicit RootCanvas(VoxCraftPitchProEditor& e) : owner(e) {}
        void paint(juce::Graphics& g) override;
    private:
        VoxCraftPitchProEditor& owner;
    };

    VoxCraftPitchProProcessor& proc;
    voxgui::RackLookAndFeel rackLnf;
    juce::TooltipWindow tooltipWindow { this, 450 };
    RootCanvas canvas;
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    // Header bar
    juce::TextButton presetPrevBtn { "<" }, presetNextBtn { ">" };
    juce::ComboBox presetBox;
    juce::TextButton savePresetBtn { "SAVE" }, loadPresetBtn { "LOAD" };
    juce::ToggleButton abBtnA { "A" }, abBtnB { "B" };
    juce::TextButton abCopyBtn { "CPY" };

    voxgui::CompactLedMeter inMeter  { voxgui::CompactLedMeter::Mode::AudioLevel, "IN" };
    voxgui::CompactLedMeter outMeter { voxgui::CompactLedMeter::Mode::AudioLevel, "OUT" };
    juce::ToggleButton bypassBtn { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;

    // Main Pitch Pro interface
    pitchgui::PitchProComponent pitchView;
    juce::String lastPresetDisplayText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoxCraftPitchProEditor)
};
