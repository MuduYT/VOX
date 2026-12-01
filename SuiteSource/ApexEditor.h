#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "ApexProcessor.h"
#include "../Source/GUI/RackLookAndFeel.h"
#include "../Source/GUI/AnalogVUMeter.h"
#include "GUI/ProEQ4Component.h"

class ApexVocalSuiteEditor : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    static constexpr int kBaseWidth  = 1440;
    static constexpr int kBaseHeight = 880;

    explicit ApexVocalSuiteEditor(ApexVocalSuiteProcessor&);
    ~ApexVocalSuiteEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void selectTab(int tabIndex);
    void refreshForSnapshot() { timerCallback(); }

private:
    void timerCallback() override;

    struct KnobCtrl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;

        void init(juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& id, const juce::String& title,
                  voxgui::KnobStyle style, const juce::String& accentHex = "ffd9a441");
        void setBounds(juce::Rectangle<int> r);
    };

    struct ChoiceCtrl
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;

        void init(juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& id, const juce::String& title);
        void setBounds(juce::Rectangle<int> r);
    };

    static void drawHardwareRackUnit(juce::Graphics& g, juce::Rectangle<float> r,
                                     const juce::String& title, const juce::String& sub,
                                     juce::Colour topCol, juce::Colour botCol,
                                     juce::Colour jewelCol, bool bypassed, bool blueStripe = false);

    class SuiteCanvas : public juce::Component
    {
    public:
        explicit SuiteCanvas(ApexVocalSuiteEditor& ed) : owner(ed) {}
        void paint(juce::Graphics& g) override;
    private:
        ApexVocalSuiteEditor& owner;
    };

    class TabPage : public juce::Component
    {
    public:
        std::function<void(juce::Graphics&)> onPaint;
        void paint(juce::Graphics& g) override { if (onPaint) onPaint(g); }
    };

    ApexVocalSuiteProcessor& proc;
    voxgui::RackLookAndFeel rackLnf;
    SuiteCanvas canvas;

    int activeTab = 0;
    std::array<juce::ToggleButton, 5> navTabBtns;
    std::array<TabPage, 5> pages;

    // ==================== HEADER & PERMANENT MACRO BAR ====================
    juce::ComboBox presetBox;
    juce::ToggleButton autoAnalyzeBtn { "AUTO ANALYZE" };
    voxgui::CompactLedMeter inMeter  { voxgui::CompactLedMeter::Mode::AudioLevel, "IN" };
    voxgui::CompactLedMeter outMeter { voxgui::CompactLedMeter::Mode::AudioLevel, "OUT" };
    KnobCtrl inGainKnob, outGainKnob, globalMixKnob;
    juce::ToggleButton ioLinkBtn { "I/O LINK" }, globalBypBtn { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ioLinkAtt, globalBypAtt;
    ChoiceCtrl osChoice;

    std::array<KnobCtrl, 6> macroKnobs;
    juce::TextButton resetMacrosBtn { "RESET MACROS (50%)" };

    // ==================== TAB 0: GATE & PRO-EQ 4 ====================
    juce::ToggleButton gateBypBtn { "BYP" }, eqBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> gateBypAtt, eqBypAtt;
    KnobCtrl gateThreshKnob, gateRangeKnob, gateAttKnob, gateHoldKnob, gateRelKnob;
    voxgui::CompactLedMeter gateMeter { voxgui::CompactLedMeter::Mode::GainReduction, "ATT" };
    apexgui::ProEQ4Component proEqComp;

    // ==================== TAB 1: PREAMP, DS1, 1176 & 6-MODEL SLOW COMP ====================
    juce::ToggleButton preBypBtn { "BYP" }, ds1BypBtn { "BYP" }, ds1ListenBtn { "S-LISTEN" };
    juce::ToggleButton fetBypBtn { "BYP" }, slowBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> preBypAtt, ds1BypAtt, ds1ListenAtt, fetBypAtt, slowBypAtt;

    ChoiceCtrl preModelChoice;
    KnobCtrl preDriveKnob, preToneKnob, preTrimKnob;
    voxgui::CompactLedMeter preSatMeter { voxgui::CompactLedMeter::Mode::Saturation, "SAT" };

    KnobCtrl ds1FreqKnob, ds1ThreshKnob, ds1RangeKnob;
    voxgui::CompactLedMeter ds1Meter { voxgui::CompactLedMeter::Mode::GainReduction, "GR" };

    voxgui::AnalogVUMeter fetVuMeter { "1176 FET PEAK CATCHER", true };
    ChoiceCtrl fetRevChoice, fetScChoice;
    KnobCtrl fetInKnob, fetOutKnob, fetMixKnob, fetAttKnob, fetRelKnob;
    std::array<juce::ToggleButton, 5> fetRatioBtns {
        juce::ToggleButton("4:1"), juce::ToggleButton("8:1"),
        juce::ToggleButton("12:1"), juce::ToggleButton("20:1"), juce::ToggleButton("ALL")
    };

    voxgui::AnalogVUMeter slowVuMeter { "OPTO / VARI-MU LEVELER", false };
    ChoiceCtrl slowModelChoice, slowTcChoice;
    KnobCtrl slowInKnob, slowPrKnob, slowKneeKnob, slowEmphKnob, slowMakeupKnob, slowMixKnob;

    // ==================== TAB 2: PULTECS, FINAL DE-ESS & DOLBY AIR ====================
    juce::ToggleButton meqBypBtn { "BYP" }, eqpBypBtn { "BYP" }, ds2BypBtn { "BYP" }, ds2ListenBtn { "S-LISTEN" }, airBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> meqBypAtt, eqpBypAtt, ds2BypAtt, ds2ListenAtt, airBypAtt;

    KnobCtrl meqLpGain, meqDipGain, meqHpGain;
    ChoiceCtrl meqLpFreq, meqDipFreq, meqHpFreq;

    KnobCtrl eqpLfBoost, eqpLfAtten, eqpHfBoost, eqpHfBw, eqpHaAtten;
    ChoiceCtrl eqpLfFreq, eqpHfFreq, eqpHaFreq;

    ChoiceCtrl ds2ShapeChoice;
    KnobCtrl ds2FreqKnob, ds2ThreshKnob, ds2RangeKnob;
    voxgui::CompactLedMeter ds2Meter { voxgui::CompactLedMeter::Mode::GainReduction, "GR" };

    KnobCtrl airAmtKnob, airFreqKnob;

    // ==================== TAB 3: PARALLEL DOUBLER, CHORUS & BPM DUCKING DELAY ====================
    juce::ToggleButton dblBypBtn { "BYP" }, chrBypBtn { "BYP" }, dlyBypBtn { "BYP" }, dlySyncBtn { "BPM SYNC" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dblBypAtt, chrBypAtt, dlyBypAtt, dlySyncAtt;

    KnobCtrl dblSendKnob, dblDetuneKnob, dblDelayKnob, dblWidthKnob;

    ChoiceCtrl chrModeChoice;
    KnobCtrl chrSendKnob, chrRateKnob, chrDepthKnob, chrWarmthKnob, chrWidthKnob;

    ChoiceCtrl dlyModeChoice, dlyDivChoice;
    KnobCtrl dlyTimeKnob, dlyFbKnob, dlyHcutKnob, dlyDuckKnob, dlySendKnob;
    voxgui::CompactLedMeter dlyDuckMeter { voxgui::CompactLedMeter::Mode::GainReduction, "DUCK" };

    // ==================== TAB 4: DUCKING PLATE/GATE REVERB, HALL & FINAL LIMITER ====================
    juce::ToggleButton revBypBtn { "BYP" }, hallBypBtn { "BYP" }, limBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> revBypAtt, hallBypAtt, limBypAtt;

    ChoiceCtrl revTypeChoice;
    KnobCtrl revPreKnob, revDecayKnob, revDampKnob, revDuckKnob, revSendKnob;
    voxgui::CompactLedMeter revDuckMeter { voxgui::CompactLedMeter::Mode::GainReduction, "DUCK" };

    ChoiceCtrl hallTypeChoice;
    KnobCtrl hallPreKnob, hallSizeKnob, hallLcutKnob, hallDuckKnob, hallSendKnob;
    voxgui::CompactLedMeter hallDuckMeter { voxgui::CompactLedMeter::Mode::GainReduction, "DUCK" };

    voxgui::AnalogVUMeter limVuMeter { "FINAL VOCAL LIMITER", true };
    KnobCtrl limDriveKnob, limClipKnob, limCeilKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ApexVocalSuiteEditor)
};
