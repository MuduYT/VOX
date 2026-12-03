#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "ApexProcessor.h"
#include "../Source/GUI/RackLookAndFeel.h"
#include "../Source/GUI/AnalogVUMeter.h"
#include "GUI/ProEQ4Component.h"
#include "GUI/MultibandCompComponent.h"
#include "GUI/DeEsserScopeComponent.h"
#include "GUI/StageTelemetryScopes.h"
#include "GUI/SimpleVocalViewComponent.h"
#include "GUI/PresetBrowserComponent.h"
#include "GUI/ModulePresetMenuButton.h"
#include "../PitchProSource/GUI/PitchProComponent.h"

class ApexVocalSuiteEditor : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    static constexpr int kBaseWidth  = 1440;
    static constexpr int kBaseHeight = 880;
    static constexpr int kNumTabs    = 7;

    explicit ApexVocalSuiteEditor(ApexVocalSuiteProcessor&);
    ~ApexVocalSuiteEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    void setSimpleMode(bool useSimpleMode);
    bool isSimpleMode() const noexcept { return proc.isSimpleMode(); }
    void selectTab(int tabIndex);
    void openPresetBrowser(int programIndex = -1);
    void refreshForSnapshot() { timerCallback(); }

private:
    void timerCallback() override;
    void updateCompressorChameleonUI(bool forceLayout = false);
    void savePresetDialog();
    void loadPresetDialog();

    struct KnobCtrl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;

        void init(juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& id, const juce::String& title,
                  voxgui::KnobStyle style, const juce::String& accentHex = "ffd9a441");
        void setBounds(juce::Rectangle<int> r);
        void setVisible(bool v);
        void setStyle(voxgui::KnobStyle style, const juce::String& accentHex,
                      juce::Colour labelCol = juce::Colour(0xffdce2ec), bool lightPanel = false);
    };

    struct ChoiceCtrl
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;

        void init(juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& id, const juce::String& title);
        void setBounds(juce::Rectangle<int> r);
        void setVisible(bool v);
        void setLabelStyle(const juce::String& text, juce::Colour col);
    };

    static void drawHardwareRackUnit(juce::Graphics& g, juce::Rectangle<float> r,
                                     const juce::String& title, const juce::String& sub,
                                     juce::Colour topCol, juce::Colour botCol,
                                     juce::Colour jewelCol, bool bypassed,
                                     int specialAccentMode = 0);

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
    juce::TooltipWindow tooltipWindow { this, 450 };
    SuiteCanvas canvas;
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    int activeTab = 0;
    int lastFetModel = -1;
    int lastSlowModel = -1;
    uint32_t lastPage0Sig = 0xffffffffu;
    uint32_t lastPage1Sig = 0xffffffffu;
    uint32_t lastPage2Sig = 0xffffffffu;
    uint32_t lastPage3Sig = 0xffffffffu;
    uint32_t lastPage4Sig = 0xffffffffu;
    uint32_t lastEqpSig = 0xffffffffu;
    uint32_t lastPage5Sig = 0xffffffffu;
    uint32_t lastPage6Sig = 0xffffffffu;
    uint32_t lastMacroSig = 0xffffffffu;
    juce::String lastPresetDisplayText;
    std::array<juce::ToggleButton, kNumTabs> navTabBtns;
    std::array<TabPage, kNumTabs> pages;
    apexgui::SimpleVocalViewComponent simpleView;
    apexgui::PresetBrowserComponent presetBrowser;

    // ==================== HEADER, EASY/EXPERT SWITCH, PRESET MANAGER, A/B & MACRO BAR ====================
    juce::ToggleButton modeEasyBtn { "EASY" }, modeExpertBtn { "EXPERT" };
    juce::TextButton presetPrevBtn { "<" }, presetNextBtn { ">" };
    juce::TextButton presetBrowseBtn { "PRESET SUITE" };
    juce::TextButton savePresetBtn { "SAVE" }, loadPresetBtn { "LOAD" };
    juce::ToggleButton abBtnA { "A" }, abBtnB { "B" };
    juce::TextButton abCopyBtn { "CPY" };

    juce::ToggleButton autoAnalyzeBtn { "AUTO ANALYZE" };
    voxgui::CompactLedMeter inMeter  { voxgui::CompactLedMeter::Mode::AudioLevel, "IN" };
    voxgui::CompactLedMeter outMeter { voxgui::CompactLedMeter::Mode::AudioLevel, "OUT" };
    KnobCtrl inGainKnob, outGainKnob, globalMixKnob;
    juce::ToggleButton ioLinkBtn { "I/O LINK" }, globalBypBtn { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ioLinkAtt, globalBypAtt;
    ChoiceCtrl osChoice;

    std::array<KnobCtrl, 6> macroKnobs;
    juce::TextButton resetMacrosBtn { "RESET MACROS (50%)" };

    // Per-module preset menus: each one writes only its own module's parameters.
    apexgui::ModulePresetMenuButton eqPresetBtn, ds1PresetBtn, prePresetBtn, fetPresetBtn,
                                     slowPresetBtn, mbPresetBtn, ds2PresetBtn, airPresetBtn,
                                     dblPresetBtn, chrPresetBtn, dlyPresetBtn, revPresetBtn,
                                     hallPresetBtn;

    // ==================== TAB 0: VOXCRAFT PITCH PRO ====================
    juce::ToggleButton ptBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ptBypAtt;
    pitchgui::PitchProComponent pitchProComp;

    // ==================== TAB 1: GATE & SURGICAL DYN-EQ 6 ====================
    juce::ToggleButton gateBypBtn { "BYP" }, eqBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> gateBypAtt, eqBypAtt;
    KnobCtrl gateThreshKnob, gateRangeKnob, gateAttKnob, gateHoldKnob, gateRelKnob;
    apexgui::GateScopeComponent gateScope;
    voxgui::CompactLedMeter gateMeter { voxgui::CompactLedMeter::Mode::GainReduction, "ATT" };
    apexgui::ProEQ4Component proEqComp;

    // ==================== TAB 2: PREAMP, DS1, 6 FET COMPS & 11 CHARACTER COMPS ====================
    juce::ToggleButton preBypBtn { "BYP" }, ds1BypBtn { "BYP" }, ds1ListenBtn { "S-LISTEN" };
    juce::ToggleButton fetBypBtn { "BYP" }, slowBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> preBypAtt, ds1BypAtt, ds1ListenAtt, fetBypAtt, slowBypAtt;

    ChoiceCtrl preModelChoice;
    KnobCtrl preDriveKnob, preToneKnob, preTrimKnob;
    apexgui::PreampTelemetryComponent preScope;
    voxgui::CompactLedMeter preSatMeter { voxgui::CompactLedMeter::Mode::Saturation, "SAT" };

    KnobCtrl ds1FreqKnob, ds1ThreshKnob, ds1RangeKnob;
    apexgui::DeEsserScopeComponent ds1Scope;
    voxgui::CompactLedMeter ds1Meter { voxgui::CompactLedMeter::Mode::GainReduction, "GR" };

    // Slot A: 6-Model Morphing FET Compressor
    voxgui::AnalogVUMeter fetVuMeter { "FET PEAK CATCHER", true };
    ChoiceCtrl fetRevChoice, fetScChoice, fetCharChoice;
    KnobCtrl fetInKnob, fetOutKnob, fetMixKnob, fetAttKnob, fetRelKnob;
    juce::ToggleButton fetModBtn { "MOD" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> fetModAtt;
    std::array<juce::ToggleButton, 5> fetRatioBtns {
        juce::ToggleButton("4:1"), juce::ToggleButton("8:1"),
        juce::ToggleButton("12:1"), juce::ToggleButton("20:1"), juce::ToggleButton("ALL")
    };

    // Slot B: 11-Model Morphing Character / Opto / Vari-Mu / VCA Compressor
    voxgui::AnalogVUMeter slowVuMeter { "CHARACTER LEVELER", false };
    ChoiceCtrl slowModelChoice, slowTcChoice, slowCharChoice, slowStereoChoice;
    KnobCtrl slowInKnob, slowPrKnob, slowKneeKnob, slowEmphKnob, slowShapeKnob, slowMakeupKnob, slowMixKnob;
    juce::ToggleButton slowOptDeepBtn { "DEEP" }, slowOptRelBtn { "RELAXED" }, slowOptNegBtn { "NEGATIVE" }, slowDualMonoBtn { "DUAL MONO" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> slowOptDeepAtt, slowOptRelAtt, slowOptNegAtt;

    // ==================== TAB 2: 4-BAND MULTIBAND COMPRESSOR + VOCAL OTT ====================
    juce::ToggleButton mbBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> mbBypAtt;
    apexgui::MultibandCompComponent multibandComp;

    // ==================== TAB 3: TUBE PROGRAM EQs, FINAL DE-ESS & AIR-A ====================
    juce::ToggleButton meqBypBtn { "BYP" }, eqpBypBtn { "BYP" }, ds2BypBtn { "BYP" }, ds2ListenBtn { "S-LISTEN" }, airBypBtn { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> meqBypAtt, eqpBypAtt, ds2BypAtt, ds2ListenAtt, airBypAtt;

    KnobCtrl meqLpGain, meqDipGain, meqHpGain;
    ChoiceCtrl meqLpFreq, meqDipFreq, meqHpFreq;

    KnobCtrl eqpLfBoost, eqpLfAtten, eqpHfBoost, eqpHfBw, eqpHaAtten;
    ChoiceCtrl eqpLfFreq, eqpHfFreq, eqpHaFreq;

    ChoiceCtrl ds2ShapeChoice;
    KnobCtrl ds2FreqKnob, ds2ThreshKnob, ds2RangeKnob;
    voxgui::CompactLedMeter ds2Meter { voxgui::CompactLedMeter::Mode::GainReduction, "GR" };
    apexgui::DeEsserScopeComponent ds2Scope;

    KnobCtrl airAmtKnob, airFreqKnob;

    // ==================== TAB 4: PARALLEL DOUBLER, CHORUS & BPM DUCKING DELAY ====================
    juce::ToggleButton dblBypBtn { "BYP" }, chrBypBtn { "BYP" }, dlyBypBtn { "BYP" }, dlySyncBtn { "BPM SYNC" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dblBypAtt, chrBypAtt, dlyBypAtt, dlySyncAtt;

    KnobCtrl dblSendKnob, dblDetuneKnob, dblDelayKnob, dblWidthKnob;
    ChoiceCtrl chrModeChoice;
    KnobCtrl chrSendKnob, chrRateKnob, chrDepthKnob, chrWarmthKnob, chrWidthKnob;
    ChoiceCtrl dlyModeChoice, dlyDivChoice;
    KnobCtrl dlyTimeKnob, dlyFbKnob, dlyHcutKnob, dlyDuckKnob, dlySendKnob;
    voxgui::CompactLedMeter dlyDuckMeter { voxgui::CompactLedMeter::Mode::GainReduction, "DUCK" };

    // ==================== TAB 5: DUCKING PLATE/GATE REVERB, HALL & FINAL LIMITER ====================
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
