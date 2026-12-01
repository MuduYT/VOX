#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "GUI/RackLookAndFeel.h"
#include "GUI/AnalogVUMeter.h"

class Vox76660AudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    static constexpr int kBaseWidth  = 1380;
    static constexpr int kBaseHeight = 820;

    explicit Vox76660AudioProcessorEditor(Vox76660AudioProcessor&);
    ~Vox76660AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void refreshMetersForSnapshot() { timerCallback(); }

private:
    void timerCallback() override;

    struct LabeledKnob
    {
        juce::Slider slider;
        juce::Label titleLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        void init(juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& paramId, const juce::String& title,
                  voxgui::KnobStyle style, const juce::String& accentHex = "ffd9a441");
        void setBounds(juce::Rectangle<int> area);
    };

    struct LabeledChoice
    {
        juce::ComboBox box;
        juce::Label titleLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;

        void init(juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& paramId, const juce::String& title);
        void setBounds(juce::Rectangle<int> area);
    };

    // Fixed-coordinate canvas scaled smoothly to any window resolution
    class RackCanvas : public juce::Component
    {
    public:
        explicit RackCanvas(Vox76660AudioProcessor& p) : proc(p) {}
        void paint(juce::Graphics& g) override;

    private:
        void drawModulePanel(juce::Graphics& g, juce::Rectangle<float> r,
                             const juce::String& title, const juce::String& subtitle,
                             juce::Colour topCol, juce::Colour botCol,
                             juce::Colour jewelCol, bool bypassed, bool blueStripe = false);
        Vox76660AudioProcessor& proc;
    };

    Vox76660AudioProcessor& audioProcessor;
    voxgui::RackLookAndFeel rackLnf;
    RackCanvas canvas;

    // ==================== MASTER BAR ====================
    juce::ComboBox presetBox;
    voxgui::CompactLedMeter inMeter  { voxgui::CompactLedMeter::Mode::AudioLevel, "IN" };
    voxgui::CompactLedMeter outMeter { voxgui::CompactLedMeter::Mode::AudioLevel, "OUT" };
    LabeledKnob inGainKnob, outGainKnob, globalMixKnob;
    juce::ToggleButton ioLinkBtn { "I/O LINK" };
    juce::ToggleButton globalBypBtn { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ioLinkAtt, globalBypAtt;
    LabeledChoice oversamplingChoice;

    // ==================== 1. CLEANUP EQ ====================
    juce::ToggleButton cleanBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> cleanBypAtt;
    LabeledChoice cleanLowCutChoice;
    LabeledKnob cleanMudFreqKnob, cleanMudCutKnob;
    LabeledKnob cleanBoxFreqKnob, cleanBoxThreshKnob, cleanBoxCutKnob;
    voxgui::CompactLedMeter cleanDynMeter { voxgui::CompactLedMeter::Mode::GainReduction, "DYN" };

    // ==================== 2. VOCAL PREAMP ====================
    juce::ToggleButton preBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> preBypAtt;
    LabeledChoice preModeChoice;
    LabeledKnob preDriveKnob, preToneKnob, preTrimKnob;
    voxgui::CompactLedMeter preSatMeter { voxgui::CompactLedMeter::Mode::Saturation, "SAT" };

    // ==================== 3. PRE DE-ESSER ====================
    juce::ToggleButton ds1BypBtn { "BYP" };
    juce::ToggleButton ds1ListenBtn { "S-LISTEN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ds1BypAtt, ds1ListenAtt;
    LabeledKnob ds1FreqKnob, ds1ThreshKnob, ds1RangeKnob;
    voxgui::CompactLedMeter ds1GrMeter { voxgui::CompactLedMeter::Mode::GainReduction, "GR" };

    // ==================== 4. FET 1176 ====================
    juce::ToggleButton fetBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> fetBypAtt;
    voxgui::AnalogVUMeter fetVuMeter { "1176 FET LIMITER", true };
    LabeledChoice fetRevChoice, fetScHpfChoice;
    LabeledKnob fetInputKnob, fetOutputKnob, fetAttackKnob, fetReleaseKnob, fetMixKnob;
    std::array<juce::ToggleButton, 5> fetRatioBtns {
        juce::ToggleButton("4:1"), juce::ToggleButton("8:1"),
        juce::ToggleButton("12:1"), juce::ToggleButton("20:1"), juce::ToggleButton("ALL")
    };

    // ==================== 5. FAIRCHILD 660 ====================
    juce::ToggleButton fcBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> fcBypAtt;
    voxgui::AnalogVUMeter fcVuMeter { "FAIRCHILD 660 VARI-MU", false };
    LabeledChoice fcTcChoice;
    LabeledKnob fcInputKnob, fcThreshKnob, fcBiasKnob, fcMakeupKnob;

    // ==================== 6. PULTEC MEQ-5 ====================
    juce::ToggleButton meqBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> meqBypAtt;
    LabeledKnob meqLpGainKnob, meqDipGainKnob, meqHpGainKnob;
    LabeledChoice meqLpFreqChoice, meqDipFreqChoice, meqHpFreqChoice;

    // ==================== 7. PULTEC EQP-1A ====================
    juce::ToggleButton eqpBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqpBypAtt;
    LabeledKnob eqpLfBoostKnob, eqpLfAttenKnob, eqpHfBoostKnob, eqpHfBwKnob, eqpHaAttenKnob;
    LabeledChoice eqpLfFreqChoice, eqpHfFreqChoice, eqpHaFreqChoice;

    // ==================== 8. FINAL DE-ESSER ====================
    juce::ToggleButton ds2BypBtn { "BYP" };
    juce::ToggleButton ds2ListenBtn { "S-LISTEN" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ds2BypAtt, ds2ListenAtt;
    LabeledChoice ds2ShapeChoice;
    LabeledKnob ds2FreqKnob, ds2ThreshKnob, ds2RangeKnob;
    voxgui::CompactLedMeter ds2GrMeter { voxgui::CompactLedMeter::Mode::GainReduction, "GR" };

    int lastFetRev = -1;
    int lastPreMode = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Vox76660AudioProcessorEditor)
};
