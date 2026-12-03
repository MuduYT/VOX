#include "ApexEditor.h"

void ApexVocalSuiteEditor::KnobCtrl::init(
    juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
    const juce::String& id, const juce::String& title,
    voxgui::KnobStyle style, const juce::String& accentHex)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 16);
    slider.getProperties().set("knobStyle", static_cast<int>(style));
    slider.getProperties().set("accentHex", accentHex);
    parent.addAndMakeVisible(slider);

    label.setText(title, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(juce::FontOptions(10.2f, juce::Font::bold)));
    label.setColour(juce::Label::textColourId, juce::Colour(0xffdce2ec));
    parent.addAndMakeVisible(label);

    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, slider);
    if (auto* rp = apvts.getParameter(id))
        slider.setDoubleClickReturnValue(true, static_cast<double>(rp->convertFrom0to1(rp->getDefaultValue())));
}

void ApexVocalSuiteEditor::KnobCtrl::setBounds(juce::Rectangle<int> r)
{
    label.setBounds(r.removeFromTop(15));
    slider.setBounds(r);
}

void ApexVocalSuiteEditor::KnobCtrl::setVisible(bool v)
{
    slider.setVisible(v);
    label.setVisible(v);
}

void ApexVocalSuiteEditor::KnobCtrl::setStyle(
    voxgui::KnobStyle style, const juce::String& accentHex, juce::Colour labelCol, bool lightPanel)
{
    slider.getProperties().set("knobStyle", static_cast<int>(style));
    slider.getProperties().set("accentHex", accentHex);
    slider.getProperties().set("lightPanel", lightPanel);
    label.setColour(juce::Label::textColourId, labelCol);
    slider.setColour(juce::Slider::textBoxTextColourId, lightPanel ? juce::Colour(0xfff5f7fa) : juce::Colour(0xffebe6dc));
}

void ApexVocalSuiteEditor::ChoiceCtrl::init(
    juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
    const juce::String& id, const juce::String& title)
{
    if (auto* cp = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id)))
        box.addItemList(cp->choices, 1);
    parent.addAndMakeVisible(box);

    if (title.isNotEmpty())
    {
        label.setText(title, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centredLeft);
        label.setFont(juce::Font(juce::FontOptions(9.6f, juce::Font::bold)));
        label.setColour(juce::Label::textColourId, juce::Colour(0xffb8c1d0));
        parent.addAndMakeVisible(label);
    }
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, id, box);
}

void ApexVocalSuiteEditor::ChoiceCtrl::setBounds(juce::Rectangle<int> r)
{
    if (label.getText().isNotEmpty())
        label.setBounds(r.removeFromTop(14));
    box.setBounds(r);
}

void ApexVocalSuiteEditor::ChoiceCtrl::setVisible(bool v)
{
    box.setVisible(v);
    label.setVisible(v);
}

void ApexVocalSuiteEditor::ChoiceCtrl::setLabelStyle(const juce::String& text, juce::Colour col)
{
    label.setText(text, juce::dontSendNotification);
    label.setColour(juce::Label::textColourId, col);
}

// ============================================================================
// Multi-Hardware Chameleon Faceplate Renderer
// specialAccentMode:
//   0 = Standard Rack
//   1 = FET-76 Blue Stripe
//   2 = FET-76 Crimson Anniversary Stripe
//   3 = Violet FET-77 Silver Sub-Panel
//   4 = Stress-8 Crisp White Lab Panel
//   5 = Opto-2A Bright Brushed Silver Panel
//   6 = Opto-3A Split Black/Silver Panel
//   7 = Bronze TAN-VCA Warm Copper Hairline
//   8 = Duo-1A Cream/Charcoal Center Badge
//   9 = Molotok-M Soviet Military Hazard Trim
//   10 = Nordic CL-1B Royal Gold Pinstripe
// ============================================================================
void ApexVocalSuiteEditor::drawHardwareRackUnit(
    juce::Graphics& g, juce::Rectangle<float> r,
    const juce::String& title, const juce::String& sub,
    juce::Colour topCol, juce::Colour botCol,
    juce::Colour jewelCol, bool bypassed, int specialAccentMode)
{
    g.setColour(juce::Colour(0x80000000));
    g.fillRoundedRectangle(r.translated(0.0f, 3.0f), 7.0f);

    juce::ColourGradient grad(bypassed ? topCol.withMultipliedSaturation(0.25f).darker(0.35f) : topCol,
                              r.getX(), r.getY(),
                              bypassed ? botCol.withMultipliedSaturation(0.25f).darker(0.35f) : botCol,
                              r.getX(), r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(r, 7.0f);

    if (!bypassed)
    {
        if (specialAccentMode == 1) // Blue Stripe
        {
            auto stripe = juce::Rectangle<float>(r.getX() + 1.5f, r.getY() + 38.0f, r.getWidth() - 3.0f, 68.0f);
            g.setColour(juce::Colour(0xff1e5aa8));
            g.fillRect(stripe);
            g.setColour(juce::Colour(0x44ffffff));
            g.drawHorizontalLine(static_cast<int>(stripe.getY()), stripe.getX(), stripe.getRight());
            g.drawHorizontalLine(static_cast<int>(stripe.getBottom()), stripe.getX(), stripe.getRight());
        }
        else if (specialAccentMode == 2) // Anniversary Crimson/Gold Stripe
        {
            auto stripe = juce::Rectangle<float>(r.getX() + 1.5f, r.getY() + 38.0f, r.getWidth() - 3.0f, 52.0f);
            g.setColour(juce::Colour(0xff7a1c24));
            g.fillRect(stripe);
            g.setColour(juce::Colour(0xaaefb84b));
            g.drawHorizontalLine(static_cast<int>(stripe.getBottom()), stripe.getX(), stripe.getRight());
        }
        else if (specialAccentMode == 3) // Violet FET-77 Brushed Silver Lower Deck
        {
            auto deck = juce::Rectangle<float>(r.getX() + 10.0f, r.getY() + 286.0f, r.getWidth() - 20.0f, 272.0f);
            g.setColour(juce::Colour(0x24ffffff));
            g.fillRoundedRectangle(deck, 5.0f);
            g.setColour(juce::Colour(0x55d8c8ff));
            g.drawRoundedRectangle(deck, 5.0f, 1.0f);
        }
        else if (specialAccentMode == 6) // Opto-3A Solid Black/Silver Split
        {
            auto lower = juce::Rectangle<float>(r.getX() + 2.0f, r.getY() + 284.0f, r.getWidth() - 4.0f, r.getHeight() - 288.0f);
            g.setColour(juce::Colour(0xff6b7380));
            g.fillRoundedRectangle(lower, 5.0f);
        }
        else if (specialAccentMode == 7 || specialAccentMode == 10) // Gold / Copper Pinstripe Frame
        {
            g.setColour(specialAccentMode == 10 ? juce::Colour(0x88f2c968) : juce::Colour(0x88e8a368));
            g.drawRoundedRectangle(r.reduced(6.0f).withTrimmedTop(34.0f), 5.0f, 1.2f);
        }
        else if (specialAccentMode == 8) // Duo-1A Center Dual-Dial Cream Plate
        {
            auto plate = juce::Rectangle<float>(r.getX() + 16.0f, r.getY() + 286.0f, r.getWidth() - 32.0f, 200.0f);
            g.setColour(juce::Colour(0x28f5ebd4));
            g.fillRoundedRectangle(plate, 6.0f);
            g.setColour(juce::Colour(0x66e8d5b0));
            g.drawRoundedRectangle(plate, 6.0f, 1.2f);
        }
        else if (specialAccentMode == 9) // Molotok-M Soviet Military Hazard Stripe & Rivets
        {
            auto bar = juce::Rectangle<float>(r.getX() + 8.0f, r.getBottom() - 22.0f, r.getWidth() - 16.0f, 8.0f);
            g.setColour(juce::Colour(0xff181b14));
            g.fillRect(bar);
            g.setColour(juce::Colour(0xccdfb034));
            for (float hx = bar.getX(); hx < bar.getRight() - 12.0f; hx += 20.0f)
                g.fillRect(hx, bar.getY(), 10.0f, bar.getHeight());
        }
    }

    // Brushed metallic texture lines
    g.setColour((specialAccentMode == 4 || specialAccentMode == 5) ? juce::Colour(0x16000000) : juce::Colour(0x09ffffff));
    for (float y = r.getY() + 40.0f; y < r.getBottom() - 6.0f; y += 4.0f)
        g.drawHorizontalLine(static_cast<int>(y), r.getX() + 3.0f, r.getRight() - 3.0f);

    // Header bezel
    auto hdr = r.withHeight(35.0f);
    g.setColour(juce::Colour(0xbd0b0d12));
    g.fillRoundedRectangle(hdr, 7.0f);
    g.setColour(juce::Colour(0x30ffffff));
    g.drawLine(r.getX() + 4.0f, hdr.getBottom(), r.getRight() - 4.0f, hdr.getBottom(), 1.0f);

    // Corner Rack Screws
    auto screw = [&](float sx, float sy)
    {
        g.setColour(juce::Colour(0xff0f1115));
        g.fillEllipse(sx - 4.5f, sy - 4.5f, 9.0f, 9.0f);
        g.setColour(juce::Colour(0xff6b7485));
        g.fillEllipse(sx - 3.3f, sy - 3.3f, 6.6f, 6.6f);
        g.setColour(juce::Colour(0xff1b1e24));
        g.drawLine(sx - 2.2f, sy - 1.5f, sx + 2.2f, sy + 1.5f, 1.2f);
    };
    screw(r.getX() + 10.0f, r.getBottom() - 10.0f);
    screw(r.getRight() - 10.0f, r.getBottom() - 10.0f);

    // Hardware Jewel Lamp
    const float jx = r.getX() + 15.0f;
    const float jy = hdr.getCentreY();
    if (!bypassed)
    {
        g.setColour(jewelCol.withAlpha(0.36f));
        g.fillEllipse(jx - 8.0f, jy - 8.0f, 16.0f, 16.0f);
        g.setColour(jewelCol);
        g.fillEllipse(jx - 4.5f, jy - 4.5f, 9.0f, 9.0f);
        g.setColour(juce::Colours::white.withAlpha(0.75f));
        g.fillEllipse(jx - 2.0f, jy - 2.5f, 3.2f, 3.2f);
    }
    else
    {
        g.setColour(juce::Colour(0xff2d313a));
        g.fillEllipse(jx - 4.5f, jy - 4.5f, 9.0f, 9.0f);
    }

    g.setColour(bypassed ? juce::Colour(0xff7f8694) : juce::Colour(0xfff6f1e6));
    g.setFont(juce::FontOptions(12.8f, juce::Font::bold));
    g.drawText(title, static_cast<int>(r.getX() + 28.0f), static_cast<int>(hdr.getY() + 3.0f),
               static_cast<int>(r.getWidth() - 84.0f), 16, juce::Justification::centredLeft, false);

    g.setColour(bypassed ? juce::Colour(0xff5e6470) : juce::Colour(0xffbcc6d6));
    g.setFont(juce::FontOptions(9.2f, juce::Font::plain));
    g.drawText(sub, static_cast<int>(r.getX() + 28.0f), static_cast<int>(hdr.getY() + 18.0f),
               static_cast<int>(r.getWidth() - 84.0f), 14, juce::Justification::centredLeft, false);

    g.setColour(bypassed ? juce::Colour(0xff2c313b) : juce::Colour(0x4affffff));
    g.drawRoundedRectangle(r.reduced(0.5f), 7.0f, 1.1f);
}

void ApexVocalSuiteEditor::SuiteCanvas::paint(juce::Graphics& g)
{
    juce::ColourGradient bgGrad(juce::Colour(0xff12151b), 0.0f, 0.0f,
                                juce::Colour(0xff090b0e), 0.0f, static_cast<float>(kBaseHeight), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // ==================== TOP MASTER STUDIO CONSOLE BAR ====================
    const juce::Rectangle<float> topBar(12.0f, 8.0f, 1416.0f, 56.0f);
    juce::ColourGradient topGrad(juce::Colour(0xff252a35), 0.0f, 8.0f, juce::Colour(0xff161921), 0.0f, 64.0f, false);
    g.setGradientFill(topGrad);
    g.fillRoundedRectangle(topBar, 6.0f);
    g.setColour(juce::Colour(0x40d9a441));
    g.drawRoundedRectangle(topBar, 6.0f, 1.1f);

    g.setColour(juce::Colour(0xfff5c964));
    g.setFont(juce::FontOptions(17.5f, juce::Font::bold));
    g.drawText("VOX APEX SUITE", 20, 12, 152, 22, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xff9fa9ba));
    g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
    g.drawText("VOCAL LEAD SUITE", 20, 35, 152, 14, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xffb5becb));
    g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
    g.drawText("MODE", 178, 10, 110, 12, juce::Justification::centredLeft, false);
    g.drawText("PRESET & USER BANK", 298, 10, 210, 12, juce::Justification::centredLeft, false);
    g.drawText("A/B", 594, 10, 80, 12, juce::Justification::centredLeft, false);

    // ==================== PERMANENT SUPER MACRO CONSOLE ====================
    const juce::Rectangle<float> macroBar(12.0f, 756.0f, 1416.0f, 114.0f);
    juce::ColourGradient macGrad(juce::Colour(0xff21242d), 0.0f, 756.0f, juce::Colour(0xff12141a), 0.0f, 870.0f, false);
    g.setGradientFill(macGrad);
    g.fillRoundedRectangle(macroBar, 7.0f);
    g.setColour(juce::Colour(0x55d9a441));
    g.drawRoundedRectangle(macroBar, 7.0f, 1.2f);

    g.setColour(juce::Colour(0xfff5c964));
    g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
    g.drawText("VOXCRAFT", 28, 770, 175, 20, juce::Justification::centredLeft, false);
    g.drawText("SUPER MACROS", 28, 789, 175, 20, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xff9aa4b4));
    g.setFont(juce::FontOptions(9.2f, juce::Font::plain));
    g.drawText("50% = Hardware Neutral", 28, 810, 175, 14, juce::Justification::centredLeft, false);

    // Visible Macro Target Mapping & Live Effective Multiplier Badges under each Super-Macro knob
    {
        auto& a = owner.proc.getAPVTS();
        static const char* kMacIds[6]     = { "mac_cleanup", "mac_warmth", "mac_comp", "mac_air", "mac_width", "mac_space" };
        static const char* kMacTargets[6] = { "Gate/DynEQ/DS", "Preamp/TubeLo", "FET/Opto/MB", "EQP-Hi/Air-A", "Doubler/Chr", "Dly/Rev/Hall" };
        static constexpr juce::uint32 kMacCols[6] = { 0xff48c9b0, 0xfff39c38, 0xfff5cb42, 0xff7dc4ff, 0xffc07cff, 0xffff6b6b };

        for (int m = 0; m < 6; ++m)
        {
            const float v = a.getRawParameterValue(kMacIds[m])->load();
            const float topScale = (m >= 4) ? 0.90f : 0.80f;
            const float mult = (v <= 50.0f) ? (v / 50.0f) : (1.0f + ((v - 50.0f) / 50.0f) * topScale);
            const juce::String txt = juce::String(kMacTargets[m]) + "  " + juce::String(mult, 2) + "x";
            const int bx = 226 + m * 196;
            g.setColour(juce::Colour(kMacCols[m]).withAlpha(std::abs(v - 50.f) > 0.5f ? 0.95f : 0.68f));
            g.setFont(juce::FontOptions(8.4f, juce::Font::bold));
            g.drawText(txt, bx, 853, 176, 13, juce::Justification::centred, false);
        }
    }
}

// ============================================================================
// Editor Construction & Easy/Expert 7-Tab Chameleon Hardware Layout
// ============================================================================
ApexVocalSuiteEditor::ApexVocalSuiteEditor(ApexVocalSuiteProcessor& p)
    : AudioProcessorEditor(&p), proc(p), canvas(*this),
      simpleView(p, [this](int tab) { selectTab(tab); }),
      presetBrowser(p,
                    [this](int presetIndex)
                    {
                        proc.setCurrentProgram(presetIndex);
                        presetBrowser.setVisible(false);
                    },
                    [this](const juce::File& file)
                    {
                        proc.loadUserPresetFromFile(file);
                        presetBrowser.setVisible(false);
                    },
                    [this]
                    {
                        presetBrowser.setVisible(false);
                        savePresetDialog();
                    },
                    [this]
                    {
                        presetBrowser.setVisible(false);
                        loadPresetDialog();
                    },
                    [this] { presetBrowser.setVisible(false); }),
      pitchProComp(p.getAPVTS(), p.getPitchEngine()),
      gateScope(p), proEqComp(p),
      preScope(p),
      ds1Scope(p.getAPVTS(), "ds1", "PRE DE-ESS SCOPE",
               { [&p]() { return p.getDeEsser1SibilanceDb(); },
                 [&p]() { return p.getDeEsser1BodyDb(); },
                 [&p]() { return p.getDeEsser1GrDb(); } }),
      multibandComp(p),
      ds2Scope(p.getAPVTS(), "ds2", "FINAL DE-ESSER DETECTOR SCOPE",
               { [&p]() { return p.getDeEsser2SibilanceDb(); },
                 [&p]() { return p.getDeEsser2BodyDb(); },
                 [&p]() { return p.getDeEsser2GrDb(); } })
{
    setLookAndFeel(&rackLnf);
    addAndMakeVisible(canvas);
    canvas.setBounds(0, 0, kBaseWidth, kBaseHeight);

    auto& apvts = proc.getAPVTS();

    auto initByp = [&](juce::Component& parent, juce::ToggleButton& btn,
                       std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att,
                       const juce::String& id)
    {
        btn.getProperties().set("btnType", "bypass");
        parent.addAndMakeVisible(btn);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, id, btn);
    };

    // ==================== HEADER BAR, PRESET SUITE & A/B COMPARE ====================
    auto styleTopBtn = [&](juce::TextButton& b, const juce::String& tip)
    {
        b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1c212b));
        b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff0d080));
        b.setTooltip(tip);
        canvas.addAndMakeVisible(b);
    };
    styleTopBtn(presetPrevBtn, "Previous Factory Preset");
    styleTopBtn(presetNextBtn, "Next Factory Preset");
    styleTopBtn(presetBrowseBtn, "Open the searchable APEX Preset Suite");
    styleTopBtn(savePresetBtn, "Save Custom .voxpreset File");
    styleTopBtn(loadPresetBtn, "Load Custom .voxpreset File");
    styleTopBtn(abCopyBtn,     "Copy Active State (A/B) to Other Slot");

    presetPrevBtn.onClick = [this]()
    {
        const int n = proc.getNumPrograms();
        proc.setCurrentProgram((proc.getCurrentProgram() - 1 + n) % n);
    };
    presetNextBtn.onClick = [this]()
    {
        const int n = proc.getNumPrograms();
        proc.setCurrentProgram((proc.getCurrentProgram() + 1) % n);
    };
    presetBrowseBtn.onClick = [this] { openPresetBrowser(); };
    savePresetBtn.onClick = [this]() { savePresetDialog(); };
    loadPresetBtn.onClick = [this]() { loadPresetDialog(); };

    abBtnA.setClickingTogglesState(false);
    abBtnB.setClickingTogglesState(false);
    abBtnA.setTooltip("Switch to Compare State A");
    abBtnB.setTooltip("Switch to Compare State B");
    abBtnA.onClick = [this]() { proc.switchABSlot(0); };
    abBtnB.onClick = [this]() { proc.switchABSlot(1); };
    abCopyBtn.onClick = [this]() { proc.copyCurrentToOtherABSlot(); };
    canvas.addAndMakeVisible(abBtnA);
    canvas.addAndMakeVisible(abBtnB);

    autoAnalyzeBtn.getProperties().set("btnType", "link");
    autoAnalyzeBtn.setClickingTogglesState(false);
    autoAnalyzeBtn.setTooltip("Smart 2.6s Vocal Calibration: Sets Input Gain, Gate, Dyn-EQ, De-Esser & Compressors");
    autoAnalyzeBtn.onClick = [this]() { proc.triggerAutoVocalAnalyze(); };
    canvas.addAndMakeVisible(autoAnalyzeBtn);

    canvas.addAndMakeVisible(inMeter);
    canvas.addAndMakeVisible(outMeter);

    inGainKnob.init(canvas, apvts, "in_gain", "INPUT", voxgui::KnobStyle::SilverFluted, "ff42c690");
    outGainKnob.init(canvas, apvts, "out_gain", "OUTPUT", voxgui::KnobStyle::SilverFluted, "ff42c690");
    globalMixKnob.init(canvas, apvts, "global_mix", "DRY/WET", voxgui::KnobStyle::SilverFluted, "ffd9a441");
    inGainKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 18);
    outGainKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 18);
    globalMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 42, 18);

    ioLinkBtn.getProperties().set("btnType", "link");
    ioLinkBtn.setTooltip("Automatically compensates Output Gain inversely when adjusting Input Gain");
    canvas.addAndMakeVisible(ioLinkBtn);
    ioLinkAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "io_link", ioLinkBtn);
    osChoice.init(canvas, apvts, "oversampling", "QUALITY / OS");
    initByp(canvas, globalBypBtn, globalBypAtt, "global_bypass");

    modeEasyBtn.getProperties().set("btnType", "link");
    modeExpertBtn.getProperties().set("btnType", "solo");
    modeEasyBtn.setClickingTogglesState(false);
    modeExpertBtn.setClickingTogglesState(false);
    modeEasyBtn.setTooltip("Easy Mode: Streamlined 1-screen Lead Vocal setup (Preset, Auto-Analyze, Key/Pitch & Macros)");
    modeExpertBtn.setTooltip("Expert Mode: Full 7-Tab Hardware Rack (Pitch Graph, Dyn-EQ 6, 17 Comps, Multiband/OTT & FX)");
    modeEasyBtn.onClick   = [this]() { setSimpleMode(true); };
    modeExpertBtn.onClick = [this]() { setSimpleMode(false); };
    canvas.addAndMakeVisible(modeEasyBtn);
    canvas.addAndMakeVisible(modeExpertBtn);

    modeEasyBtn.setBounds(176, 24, 54, 28);
    modeExpertBtn.setBounds(232, 24, 60, 28);

    presetPrevBtn.setBounds(298, 25, 20, 26);
    presetBrowseBtn.setBounds(320, 25, 154, 26);
    presetNextBtn.setBounds(476, 25, 20, 26);
    savePresetBtn.setBounds(500, 25, 42, 26);
    loadPresetBtn.setBounds(544, 25, 44, 26);

    abBtnA.setBounds(594, 25, 24, 26);
    abBtnB.setBounds(620, 25, 24, 26);
    abCopyBtn.setBounds(646, 25, 32, 26);

    autoAnalyzeBtn.setBounds(684, 21, 96, 30);
    inMeter.setBounds(784, 25, 58, 23);
    inGainKnob.setBounds({ 844, 10, 78, 50 });
    ioLinkBtn.setBounds(924, 23, 62, 26);
    osChoice.setBounds({ 990, 14, 108, 40 });
    outGainKnob.setBounds({ 1102, 10, 78, 50 });
    globalMixKnob.setBounds({ 1182, 10, 80, 50 });
    outMeter.setBounds(1266, 25, 62, 23);
    globalBypBtn.setBounds(1334, 21, 84, 30);

    canvas.addAndMakeVisible(simpleView);
    simpleView.setBounds(0, 72, kBaseWidth, 678);
    canvas.addChildComponent(presetBrowser);
    presetBrowser.setBounds(0, 0, kBaseWidth, kBaseHeight);

    // ==================== 7 SIGNAL-CHAIN NAVIGATION TABS ====================
    static const char* kTabTitles[kNumTabs] = {
        "1. PITCH PRO",
        "2. GATE & DYN-EQ 6",
        "3. PREAMP & 17 COMPS",
        "4. MULTIBAND & OTT",
        "5. TUBE EQs, DS & AIR",
        "6. DOUBLER, CHR & DLY",
        "7. VERB, HALL & LIM"
    };
    for (int t = 0; t < kNumTabs; ++t)
    {
        auto& b = navTabBtns[static_cast<size_t>(t)];
        b.setButtonText(kTabTitles[t]);
        b.setClickingTogglesState(false);
        b.onClick = [this, t]() { selectTab(t); };
        canvas.addAndMakeVisible(b);
        b.setBounds(12 + t * 203, 70, 198, 38);

        canvas.addAndMakeVisible(pages[static_cast<size_t>(t)]);
        pages[static_cast<size_t>(t)].setBounds(0, 114, kBaseWidth, 636);
    }

    // ==================== PERMANENT MACRO BAR ====================
    static const char* kMacIds[6]    = { "mac_cleanup", "mac_warmth", "mac_comp", "mac_air", "mac_width", "mac_space" };
    static const char* kMacTitles[6] = { "CLEANUP", "WARMTH", "COMP GLUE", "SILK AIR", "CHORUS / WIDTH", "DUCKING SPACE" };
    static const char* kMacCols[6]   = { "ff48c9b0", "fff39c38", "fff5cb42", "ff7dc4ff", "ffc07cff", "ffff6b6b" };
    static const char* kMacHelp[6]   = {
        "Scales Gate range and Dyn-EQ cuts. 50% keeps the saved module settings unchanged.",
        "Scales preamp drive and the Tube EQ low boost for more harmonic weight.",
        "Scales FET, character compressor and multiband intensity without changing their timing.",
        "Scales EQP-1A high boost and Air-A shimmer for controlled top-end lift.",
        "Scales doubler and chorus send levels; it does not alter the dry vocal.",
        "Scales delay, reverb and hall sends together while their individual ducking remains active."
    };

    for (int m = 0; m < 6; ++m)
    {
        macroKnobs[static_cast<size_t>(m)].init(canvas, apvts, kMacIds[m], kMacTitles[m],
                                                voxgui::KnobStyle::PultecVintage, kMacCols[m]);
        macroKnobs[static_cast<size_t>(m)].slider.setTooltip(kMacHelp[m]);
        macroKnobs[static_cast<size_t>(m)].label.setTooltip(kMacHelp[m]);
        macroKnobs[static_cast<size_t>(m)].setBounds({ 226 + m * 196, 759, 176, 92 });
    }

    resetMacrosBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff282e3b));
    resetMacrosBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff5c964));
    resetMacrosBtn.onClick = [this]()
    {
        for (const char* id : { "mac_cleanup", "mac_warmth", "mac_comp", "mac_air", "mac_width", "mac_space" })
            if (auto* param = proc.getAPVTS().getParameter(id))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost(param->convertTo0to1(50.0f));
                param->endChangeGesture();
            }
    };
    canvas.addAndMakeVisible(resetMacrosBtn);
    resetMacrosBtn.setBounds(28, 836, 170, 24);

    // ========================================================================
    // PAGE 0: VOXCRAFT PITCH PRO (PITCH, FORMANT, THROAT & HARMONY)
    // ========================================================================
    auto& pPitch = pages[0];
    pPitch.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        const bool byp = a.getRawParameterValue("pt_bypass")->load() > 0.5f;
        const bool cls = a.getRawParameterValue("pt_classic")->load() > 0.5f;
        drawHardwareRackUnit(g, { 12.f, 4.f, 1416.f, 626.f },
            "0. VOXCRAFT PITCH PRO",
            "REAL-TIME YIN + PSOLA PITCH CORRECTION  //  FORMANT & THROAT MODELING  //  AUTO-KEY, MIDI & 2-VOICE HARMONY",
            cls ? juce::Colour(0xff2d1b2e) : juce::Colour(0xff172434),
            juce::Colour(0xff0d121a),
            cls ? juce::Colour(0xfff59e0b) : juce::Colour(0xff38d2ff),
            byp);
    };
    initByp(pPitch, ptBypBtn, ptBypAtt, "pt_bypass");
    ptBypBtn.setBounds(1372, 11, 46, 22);
    pPitch.addAndMakeVisible(pitchProComp);
    pitchProComp.setBounds(18, 42, 1404, 582);

    // ========================================================================
    // PAGE 1: VOCAL NOISE GATE & SURGICAL DYN-EQ 6
    // ========================================================================
    auto& p0 = pages[1];
    p0.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        drawHardwareRackUnit(g, { 12.f, 4.f, 304.f, 626.f },
            "1. STUDIO VOCAL GATE", "BREATH-SAFE HYSTERESIS CLEANER",
            juce::Colour(0xff282e3a), juce::Colour(0xff181c24), juce::Colour(0xff42c690),
            a.getRawParameterValue("gate_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 324.f, 4.f, 1104.f, 626.f },
            "2. DYN-EQ 6 SURGICAL ANALYZER", "REAL-TIME PRE/POST FFT  //  6 DYNAMIC BANDS  //  DRAG NODES & SCROLL Q",
            juce::Colour(0xff232833), juce::Colour(0xff14171f), juce::Colour(0xfff5c964),
            a.getRawParameterValue("eq_bypass")->load() > 0.5f);
    };

    initByp(p0, gateBypBtn, gateBypAtt, "gate_bypass"); gateBypBtn.setBounds(260, 11, 46, 22);
    initByp(p0, eqBypBtn,   eqBypAtt,   "eq_bypass");   eqBypBtn.setBounds(1370, 11, 46, 22);

    gateThreshKnob.init(p0, apvts, "gate_thresh", "THRESHOLD (dB)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    gateRangeKnob.init(p0,  apvts, "gate_range",  "FLOOR RANGE (dB)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    gateAttKnob.init(p0,    apvts, "gate_att",    "ATTACK (ms)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    gateHoldKnob.init(p0,   apvts, "gate_hold",   "HOLD (ms)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    gateRelKnob.init(p0,    apvts, "gate_rel",    "RELEASE (ms)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    p0.addAndMakeVisible(gateScope);
    p0.addAndMakeVisible(gateMeter);

    gateThreshKnob.setBounds({ 34, 48, 124, 118 });
    gateRangeKnob.setBounds({ 170, 48, 124, 118 });
    gateAttKnob.setBounds({ 34, 174, 124, 118 });
    gateHoldKnob.setBounds({ 170, 174, 124, 118 });
    gateRelKnob.setBounds({ 102, 300, 124, 118 });
    gateScope.setBounds(28, 426, 272, 126);
    gateMeter.setBounds(34, 560, 260, 28);

    p0.addAndMakeVisible(proEqComp);
    proEqComp.setBounds(330, 42, 1092, 582);

    // ========================================================================
    // PAGE 2: 4-MODEL PREAMP, PRE DE-ESSER, 6 FET COMPS & 11 CHARACTER COMPS
    // ========================================================================
    auto& p1 = pages[2];
    p1.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        const int preM  = std::clamp(static_cast<int>(a.getRawParameterValue("pre_model")->load()), 0, 3);
        const int fetM  = std::clamp(static_cast<int>(a.getRawParameterValue("fet_rev")->load()), 0, 5);
        const int slowM = std::clamp(static_cast<int>(a.getRawParameterValue("slow_model")->load()), 0, 10);

        static const juce::uint32 kPreTop[4] = { 0xff283546, 0xff3b2b22, 0xff2b3832, 0xff272d3d };
        static const char*        kPreSub[4] = { "BRIT-73 CLASS-A IRON", "VELVET-610 DUAL-TRIODE", "GERMAN V76 TUBE", "CONSOLE 512 DISCRETE" };
        drawHardwareRackUnit(g, { 12.f, 4.f, 228.f, 626.f }, "3. VOCAL PREAMP", kPreSub[preM],
            juce::Colour(kPreTop[preM]), juce::Colour(0xff161a21), juce::Colour(0xfff39c38),
            a.getRawParameterValue("pre_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 246.f, 4.f, 194.f, 626.f }, "4. PRE DE-ESSER", "PRE-COMP SIB TAMER",
            juce::Colour(0xff2e323c), juce::Colour(0xff1b1e25), juce::Colour(0xffeab338),
            a.getRawParameterValue("ds1_bypass")->load() > 0.5f);

        // --- SLOT A: 6 DYNAMIC FET HARDWARE FACEPLATES ---
        struct FetFaceSpec { juce::uint32 top, bot, jewel; int accent; const char* title; const char* sub; };
        static constexpr FetFaceSpec kFetFaces[6] = {
            { 0xff22262e, 0xff111419, 0xfff5b038, 0, "5A. FET-76 BLACK (LN)",    "LOW-NOISE CLASS-A FET PEAK LIMITER" },
            { 0xff232830, 0xff12151b, 0xff4da6ff, 1, "5A. FET-76 BLUE STRIPE",   "EARLY GRITTY FET  //  3.8kHz VOCAL BITE" },
            { 0xff262226, 0xff141114, 0xfff04e4e, 2, "5A. FET-76 ANNIVERSARY",   "AE EDITION  //  2:1 GENTLE RATIO & 10ms ATT" },
            { 0xff4e2a7f, 0xff281445, 0xffd79eff, 3, "5A. VIOLET FET-77",        "CUSTOM IRON TRANSFORMER  //  ULTRA-PUNCH" },
            { 0xffdce2ec, 0xffb8c1d0, 0xff38d480, 4, "5A. STRESS-8 LAB",         "EMPIRICAL KNEE + NUKE  //  DIST 2 & DIST 3" },
            { 0xff2c3038, 0xff181b20, 0xfff2c968, 7, "5A. CLASS-A FET III",      "DISCRETE TRANSISTOR  //  COMPEX AUTO-RELEASE" }
        };
        const auto& ff = kFetFaces[fetM];
        drawHardwareRackUnit(g, { 446.f, 4.f, 486.f, 626.f }, ff.title, ff.sub,
            juce::Colour(ff.top), juce::Colour(ff.bot), juce::Colour(ff.jewel),
            a.getRawParameterValue("fet_bypass")->load() > 0.5f, ff.accent);

        // --- SLOT B: 11 DYNAMIC CHARACTER / OPTO / VARI-MU / VCA FACEPLATES ---
        struct SlowFaceSpec { juce::uint32 top, bot, jewel; int accent; const char* title; const char* sub; };
        static constexpr SlowFaceSpec kSlowFaces[11] = {
            { 0xff202226, 0xff101114, 0xffe84d3d, 0,  "5B. VARI-660 TUBE",       "PUSH-PULL VARI-MU  //  TIME CONSTANTS 1-6" },
            { 0xff52554a, 0xff2e3029, 0xfff29d38, 0,  "5B. OPTO-2A CLASSIC",     "ORIGINAL WARM PUTTY TUBE OPTICAL LEVELER" },
            { 0xffb0b8c5, 0xff788292, 0xff52c4ff, 5,  "5B. OPTO-2A SILVER",      "BRUSHED ALUMINUM  //  FAST POP OPTICAL BOUNCE" },
            { 0xff434952, 0xff262a30, 0xfff5c964, 0,  "5B. OPTO-2A GRAY",        "EARLY 60s SLATE IRON  //  VELVET R&B CUSHION" },
            { 0xff252930, 0xff181b20, 0xfff5b038, 6,  "5B. OPTO-3A SOLID",       "SOLID-STATE AUTOFORMER  //  2.4kHz PUNCH" },
            { 0xff1c3a6b, 0xff0f203d, 0xfff7d47c, 10, "5B. NORDIC CL-1B",        "ROYAL DANISH OPTO-TUBE  //  SILKY LEVELER" },
            { 0xff6e462a, 0xff382213, 0xffffb066, 7,  "5B. BRONZE TAN-VCA",      "CONSOLE VCA GLUE  //  SHMod TRANSIENT SHAPE" },
            { 0xff36383d, 0xff1d1f24, 0xfff5cb5c, 8,  "5B. DUO-1A MICRO",        "2-KNOB CHAMELEON  //  DEEP / RELAXED / NEGATIVE" },
            { 0xff1b2733, 0xff0e151d, 0xff42d4f5, 0,  "5B. SLX-OPTO STUDIO",     "PRECISION OPTO  //  FLAT / FAT 1 / FAT 2 + OVERFLOW" },
            { 0xff545243, 0xff2e2d24, 0xffe8b84b, 0,  "5B. SEEKER-LA mkI",       "ZERO-DELAY FEEDBACK OPTO  //  TUBE & IRON MOJO" },
            { 0xff3a4331, 0xff1f241a, 0xfff04438, 9,  "5B. MOLOTOK-M",           "SOVIET MILITARY COMP  //  ALPHA / SIGMA & M/S" }
        };
        const auto& sf = kSlowFaces[slowM];
        drawHardwareRackUnit(g, { 938.f, 4.f, 490.f, 626.f }, sf.title, sf.sub,
            juce::Colour(sf.top), juce::Colour(sf.bot), juce::Colour(sf.jewel),
            a.getRawParameterValue("slow_bypass")->load() > 0.5f, sf.accent);
    };

    initByp(p1, preBypBtn,  preBypAtt,  "pre_bypass");  preBypBtn.setBounds(184, 11, 46, 22);
    initByp(p1, ds1BypBtn,  ds1BypAtt,  "ds1_bypass");  ds1BypBtn.setBounds(384, 11, 46, 22);
    initByp(p1, fetBypBtn,  fetBypAtt,  "fet_bypass");  fetBypBtn.setBounds(876, 11, 46, 22);
    initByp(p1, slowBypBtn, slowBypAtt, "slow_bypass"); slowBypBtn.setBounds(1372, 11, 46, 22);

    preModelChoice.init(p1, apvts, "pre_model", "PREAMP CIRCUIT");
    preDriveKnob.init(p1, apvts, "pre_drive", "HARMONIC DRIVE", voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    preToneKnob.init(p1,  apvts, "pre_tone",  "TONE / SILK",    voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    preTrimKnob.init(p1,  apvts, "pre_trim",  "OUTPUT TRIM",    voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    p1.addAndMakeVisible(preScope);
    p1.addAndMakeVisible(preSatMeter);
    preModelChoice.setBounds({ 24, 48, 204, 40 });
    preDriveKnob.setBounds({ 52, 96, 148, 132 });
    preToneKnob.setBounds({ 22, 236, 100, 112 });
    preTrimKnob.setBounds({ 130, 236, 100, 112 });
    preScope.setBounds(24, 358, 204, 192);
    preSatMeter.setBounds(24, 558, 204, 28);

    ds1ListenBtn.getProperties().set("btnType", "solo");
    p1.addAndMakeVisible(ds1ListenBtn);
    ds1ListenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ds1_listen", ds1ListenBtn);
    ds1FreqKnob.init(p1,   apvts, "ds1_freq",   "SIB FREQ",   voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds1ThreshKnob.init(p1, apvts, "ds1_thresh", "THRESHOLD",  voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds1RangeKnob.init(p1,  apvts, "ds1_range",  "MAX AMOUNT", voxgui::KnobStyle::SilverFluted, "ffeab338");
    p1.addAndMakeVisible(ds1Scope);
    p1.addAndMakeVisible(ds1Meter);
    ds1ListenBtn.setBounds(260, 46, 166, 26);
    ds1FreqKnob.setBounds({ 252, 78, 90, 106 });
    ds1ThreshKnob.setBounds({ 344, 78, 90, 106 });
    ds1RangeKnob.setBounds({ 298, 190, 90, 106 });
    ds1Scope.setBounds(258, 304, 170, 244);
    ds1Meter.setBounds(260, 556, 166, 28);

    // --- SLOT A CONTROLS ---
    p1.addAndMakeVisible(fetVuMeter);
    fetRevChoice.init(p1,  apvts, "fet_rev",   "FET HARDWARE (6 MODELS)");
    fetScChoice.init(p1,   apvts, "fet_schpf", "DETECTOR");
    fetCharChoice.init(p1, apvts, "fet_char",  "DIST / COLOR");
    fetInKnob.init(p1,  apvts, "fet_input",   "INPUT (DRIVE)",   voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetOutKnob.init(p1, apvts, "fet_output",  "OUTPUT",          voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetMixKnob.init(p1, apvts, "fet_mix",     "PARALLEL MIX",    voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetAttKnob.init(p1, apvts, "fet_attack",  "ATTACK (7=FAST)", voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetRelKnob.init(p1, apvts, "fet_release", "RELEASE (7=FAST)",voxgui::KnobStyle::FetKnurled, "fff5b038");

    fetModBtn.getProperties().set("btnType", "link");
    p1.addAndMakeVisible(fetModBtn);
    fetModAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "fet_mod", fetModBtn);

    fetVuMeter.setBounds(464, 52, 450, 174);
    fetRevChoice.setBounds({ 464, 236, 188, 42 });
    fetScChoice.setBounds({ 658, 236, 130, 42 });
    fetCharChoice.setBounds({ 794, 236, 120, 42 });

    fetInKnob.setBounds({ 466, 294, 140, 122 });
    fetOutKnob.setBounds({ 618, 294, 140, 122 });
    fetMixKnob.setBounds({ 770, 294, 140, 122 });
    fetAttKnob.setBounds({ 478, 430, 136, 118 });
    fetRelKnob.setBounds({ 628, 430, 136, 118 });
    fetModBtn.setBounds(778, 468, 132, 34);

    for (size_t r = 0; r < 5; ++r)
    {
        auto& b = fetRatioBtns[r];
        b.setClickingTogglesState(false);
        b.onClick = [this, r]()
        {
            if (auto* param = proc.getAPVTS().getParameter("fet_ratio"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(r)));
                param->endChangeGesture();
            }
        };
        p1.addAndMakeVisible(b);
        b.setBounds(466 + static_cast<int>(r) * 91, 574, 84, 30);
    }

    // --- SLOT B CONTROLS ---
    p1.addAndMakeVisible(slowVuMeter);
    slowModelChoice.init(p1,  apvts, "slow_model",  "CHARACTER HARDWARE (11 MODELS)");
    slowTcChoice.init(p1,     apvts, "slow_tc",     "TIME CONSTANT / SPEED");
    slowCharChoice.init(p1,   apvts, "slow_char",   "ANALOG MOJO / FAT");
    slowStereoChoice.init(p1, apvts, "slow_stereo", "CHANNEL MODE");

    slowInKnob.init(p1,     apvts, "slow_in",     "INPUT TRIM",     voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowPrKnob.init(p1,     apvts, "slow_pr",     "PEAK REDUCTION", voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowMakeupKnob.init(p1, apvts, "slow_makeup", "MAKE-UP GAIN",   voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowKneeKnob.init(p1,   apvts, "slow_knee",   "COMP / LIMIT",   voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowEmphKnob.init(p1,   apvts, "slow_emph",   "HF EMPHASIS",    voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowShapeKnob.init(p1,  apvts, "slow_shape",  "SHMod / RANGE",  voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowMixKnob.init(p1,    apvts, "slow_mix",    "PARALLEL MIX",   voxgui::KnobStyle::BakeliteBlack, "ffff7a59");

    slowOptDeepBtn.getProperties().set("btnType", "link");
    slowOptRelBtn.getProperties().set("btnType", "solo");
    slowOptNegBtn.getProperties().set("btnType", "danger");
    slowDualMonoBtn.getProperties().set("btnType", "link");
    slowDualMonoBtn.setClickingTogglesState(false);
    slowDualMonoBtn.onClick = [this]()
    {
        auto& a = proc.getAPVTS();
        const int cur = static_cast<int>(a.getRawParameterValue("slow_stereo")->load());
        if (auto* sp = a.getParameter("slow_stereo"))
        {
            sp->beginChangeGesture();
            sp->setValueNotifyingHost(sp->convertTo0to1(cur == 1 ? 0.0f : 1.0f));
            sp->endChangeGesture();
        }
    };
    p1.addAndMakeVisible(slowOptDeepBtn);
    p1.addAndMakeVisible(slowOptRelBtn);
    p1.addAndMakeVisible(slowOptNegBtn);
    p1.addAndMakeVisible(slowDualMonoBtn);

    slowOptDeepAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "slow_opt_deep", slowOptDeepBtn);
    slowOptRelAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "slow_opt_rel",  slowOptRelBtn);
    slowOptNegAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "slow_opt_neg",  slowOptNegBtn);

    slowVuMeter.setBounds(956, 52, 454, 174);
    slowModelChoice.setBounds({ 956, 236, 224, 42 });

    // ========================================================================
    // PAGE 3: 4-BAND MULTIBAND COMPRESSOR + VOCAL OTT + HELPER TOOLS
    // ========================================================================
    auto& p2 = pages[3];
    p2.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        const bool ott = a.getRawParameterValue("mb_ott")->load() > 0.5f;
        drawHardwareRackUnit(g, { 12.f, 4.f, 1416.f, 626.f },
            "6. APEX-MB 4 DYNAMIC MULTIBAND & VOCAL OTT",
            "PHASE-COMPENSATED 24dB/oct LR4  //  UPWARD + DOWNWARD DYNAMICS  //  AUTO-LEARN & DELTA LISTEN",
            ott ? juce::Colour(0xff1b2b38) : juce::Colour(0xff232834),
            juce::Colour(0xff12161e),
            ott ? juce::Colour(0xff42d4f5) : juce::Colour(0xfff5c964),
            a.getRawParameterValue("mb_bypass")->load() > 0.5f);
    };
    initByp(p2, mbBypBtn, mbBypAtt, "mb_bypass");
    mbBypBtn.setBounds(1372, 11, 46, 22);
    p2.addAndMakeVisible(multibandComp);
    multibandComp.setBounds(18, 42, 1404, 582);

    // ========================================================================
    // PAGE 4: PASSIVE MID-LC, TUBE PROGRAM EQ, FINAL DE-ESSER & AIR-A SHIMMER
    // ========================================================================
    auto& p3 = pages[4];
    p3.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        drawHardwareRackUnit(g, { 12.f, 4.f, 380.f, 626.f }, "7. MID-LC EQ-5", "PASSIVE INDUCTOR MIDRANGE SCULPTOR",
            juce::Colour(0xff2c3d4f), juce::Colour(0xff1a2530), juce::Colour(0xfff0b243),
            a.getRawParameterValue("meq_bypass")->load() > 0.5f);

        // Live Passive Mid-LC Sculpting Curve Visualizer in lower deck of Module 7
        {
            const juce::Rectangle<float> scr(28.f, 378.f, 348.f, 210.f);
            g.setColour(juce::Colour(0xff0b1017));
            g.fillRoundedRectangle(scr, 5.0f);
            g.setColour(juce::Colour(0x28ffffff));
            const float midY = scr.getCentreY();
            g.drawHorizontalLine(static_cast<int>(midY), scr.getX() + 4.f, scr.getRight() - 4.f);
            g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
            g.setColour(juce::Colour(0x889cb4cc));
            g.drawText("PASSIVE LC MIDRANGE RESPONSE (100 Hz - 10 kHz)", static_cast<int>(scr.getX() + 8),
                       static_cast<int>(scr.getY() + 5), 290, 13, juce::Justification::centredLeft, false);

            static constexpr double kLpF[5] = { 200., 300., 500., 700., 1000. };
            static constexpr double kMdF[10]= { 200., 300., 500., 700., 1500., 2000., 3000., 4000., 5000., 7000. };
            static constexpr double kHpF[5] = { 1500., 2000., 3000., 4000., 5000. };

            const double lpF = kLpF[std::clamp(static_cast<int>(a.getRawParameterValue("meq_lp_freq")->load()), 0, 4)];
            const double mdF = kMdF[std::clamp(static_cast<int>(a.getRawParameterValue("meq_dip_freq")->load()), 0, 9)];
            const double hpF = kHpF[std::clamp(static_cast<int>(a.getRawParameterValue("meq_hp_freq")->load()), 0, 4)];
            const double lpG = a.getRawParameterValue("meq_lp_gain")->load();
            const double mdG = -a.getRawParameterValue("meq_dip_gain")->load() * 1.1;
            const double hpG = a.getRawParameterValue("meq_hp_gain")->load();

            juce::Path curve;
            for (int i = 0; i <= 88; ++i)
            {
                const double t = static_cast<double>(i) / 88.0;
                const double f = 100.0 * std::pow(100.0, t); // 100 Hz .. 10 kHz
                auto bellDb = [&](double fc, double gainDb, double widthOct)
                {
                    const double oct = std::log2(f / fc);
                    return gainDb * std::exp(-0.5 * (oct / widthOct) * (oct / widthOct));
                };
                const double sumDb = bellDb(lpF, lpG, 0.72) + bellDb(mdF, mdG, 0.52) + bellDb(hpF, hpG, 0.75);
                const float px = scr.getX() + 6.f + static_cast<float>(t) * (scr.getWidth() - 12.f);
                const float py = midY - static_cast<float>(std::clamp(sumDb, -12.0, 12.0)) * (scr.getHeight() * 0.036f);
                if (i == 0) curve.startNewSubPath(px, py);
                else        curve.lineTo(px, py);
            }
            g.setColour(juce::Colour(0xff7dc4ff));
            g.strokePath(curve, juce::PathStrokeType(2.2f));
            g.setColour(juce::Colour(0x447dc4ff));
            g.drawRoundedRectangle(scr, 5.0f, 1.0f);
        }
        drawHardwareRackUnit(g, { 400.f, 4.f, 468.f, 626.f }, "8. TUBE PROGRAM EQ-1A", "SIMULTANEOUS LOW TRICK & SILK HIGH BOOST",
            juce::Colour(0xff2e4052), juce::Colour(0xff1b2733), juce::Colour(0xfff0b243),
            a.getRawParameterValue("eqp_bypass")->load() > 0.5f);
        // EQP-1A: the live curve is evaluated from the real DSP coefficients
        // (PultecEQP1A::getMagnitudeResponseDb), so low boost/attenuation trick,
        // HF bell bandwidth and the 5/10/20 kHz attenuator always match the audio.
        {
            // Free strip below ATTN SEL and left of the HIGH ATTEN knob.
            const juce::Rectangle<float> scr(416.f, 452.f, 244.f, 164.f);
            g.setColour(juce::Colour(0xff0b1017));
            g.fillRoundedRectangle(scr, 5.0f);
            const float midY = scr.getCentreY();
            g.setColour(juce::Colour(0x28ffffff));
            g.drawHorizontalLine(static_cast<int>(midY), scr.getX() + 4.f, scr.getRight() - 4.f);
            g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
            g.setColour(juce::Colour(0x889cb4cc));
            g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
            g.drawText("EQP-1A TONE CURVE (20 Hz-20 kHz)", 422, 456, 232, 12,
                       juce::Justification::centredLeft, false);

            voxdsp::PultecEQP1A::Params ep;
            ep.lowFreqIdx       = std::clamp(static_cast<int>(a.getRawParameterValue("eqp_lf_freq")->load()), 0, 3);
            ep.highFreqIdx      = std::clamp(static_cast<int>(a.getRawParameterValue("eqp_hf_freq")->load()), 0, 6);
            ep.highAttenFreqIdx = std::clamp(static_cast<int>(a.getRawParameterValue("eqp_ha_freq")->load()), 0, 2);
            ep.lowBoostDial     = a.getRawParameterValue("eqp_lf_boost")->load();
            ep.lowAttenDial     = a.getRawParameterValue("eqp_lf_atten")->load();
            ep.highBoostDial    = a.getRawParameterValue("eqp_hf_boost")->load();
            ep.bandwidthDial    = a.getRawParameterValue("eqp_hf_bw")->load();
            ep.highAttenDial    = a.getRawParameterValue("eqp_ha_atten")->load();

            const double curveRate = proc.getSampleRate() > 0.0 ? proc.getSampleRate() : 48000.0;
            const float pxSpan = scr.getWidth() - 12.f;
            const float dbScale = scr.getHeight() * 0.036f;

            // +/-6 and +/-12 dB reference grid
            g.setColour(juce::Colour(0x16ffffff));
            for (float dbTick : { -12.0f, -6.0f, 6.0f, 12.0f })
                g.drawHorizontalLine(static_cast<int>(midY - dbTick * dbScale), scr.getX() + 6.f, scr.getRight() - 6.f);

            // Decade markers so the selected frequency choices are readable
            g.setColour(juce::Colour(0x507d8ea3));
            g.setFont(juce::FontOptions(7.6f, juce::Font::plain));
            for (double markerHz : { 100.0, 1000.0, 10000.0 })
            {
                const float mx = scr.getX() + 6.f + static_cast<float>(std::log(markerHz / 20.0) / std::log(1000.0)) * pxSpan;
                g.drawVerticalLine(static_cast<int>(mx), scr.getY() + 16.f, scr.getBottom() - 13.f);
                g.drawText(markerHz >= 1000.0 ? juce::String(markerHz * 0.001, 0) + "k" : juce::String(markerHz, 0),
                           static_cast<int>(mx) - 12, static_cast<int>(scr.getBottom()) - 12, 24, 11,
                           juce::Justification::centred, false);
            }

            juce::Path curve;
            for (int i = 0; i <= 160; ++i)
            {
                const double t = static_cast<double>(i) / 160.0;
                const double f = 20.0 * std::pow(1000.0, t);
                const double db = static_cast<double>(voxdsp::PultecEQP1A::getMagnitudeResponseDb(f, curveRate, ep));
                const float px = scr.getX() + 6.f + static_cast<float>(t) * pxSpan;
                const float py = midY - static_cast<float>(std::clamp(db, -14.0, 14.0)) * dbScale;
                if (i == 0) curve.startNewSubPath(px, py); else curve.lineTo(px, py);
            }
            g.setColour(juce::Colour(0xfff0b243));
            g.strokePath(curve, juce::PathStrokeType(2.2f));
            g.setColour(juce::Colour(0x447dc4ff));
            g.drawRoundedRectangle(scr, 5.0f, 1.0f);
        }
        drawHardwareRackUnit(g, { 876.f, 4.f, 280.f, 626.f }, "9. FINAL DE-ESSER", "POST-EQ LR4 SHELF / BELL POLISH",
            juce::Colour(0xff2a2e38), juce::Colour(0xff181b22), juce::Colour(0xffeab338),
            a.getRawParameterValue("ds2_bypass")->load() > 0.5f);
        drawHardwareRackUnit(g, { 1164.f, 4.f, 264.f, 626.f }, "10. AIR-A SHIMMER", "UPWARD HIGH-BAND VOCAL SHEEN",
            juce::Colour(0xff383024), juce::Colour(0xff1e1a14), juce::Colour(0xfff7cb59),
            a.getRawParameterValue("air_bypass")->load() > 0.5f);
    };

    initByp(p3, meqBypBtn, meqBypAtt, "meq_bypass"); meqBypBtn.setBounds(336, 11, 46, 22);
    initByp(p3, eqpBypBtn, eqpBypAtt, "eqp_bypass"); eqpBypBtn.setBounds(812, 11, 46, 22);
    initByp(p3, ds2BypBtn, ds2BypAtt, "ds2_bypass"); ds2BypBtn.setBounds(1100, 11, 46, 22);
    initByp(p3, airBypBtn, airBypAtt, "air_bypass"); airBypBtn.setBounds(1372, 11, 46, 22);

    meqLpGain.init(p3, apvts, "meq_lp_gain", "LOW-MID PEAK", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqDipGain.init(p3,apvts, "meq_dip_gain","MIDRANGE DIP", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqHpGain.init(p3, apvts, "meq_hp_gain", "HIGH-MID PEAK",voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqLpFreq.init(p3, apvts, "meq_lp_freq", "PEAK FREQ (200-1k)");
    meqDipFreq.init(p3,apvts, "meq_dip_freq","DIP FREQ (200-7k)");
    meqHpFreq.init(p3, apvts, "meq_hp_freq", "PEAK FREQ (1.5k-5k)");

    meqLpGain.setBounds({ 28, 100, 110, 150 });   meqLpFreq.setBounds({ 28, 300, 110, 44 });
    meqDipGain.setBounds({ 147, 100, 110, 150 }); meqDipFreq.setBounds({ 147, 300, 110, 44 });
    meqHpGain.setBounds({ 266, 100, 110, 150 });  meqHpFreq.setBounds({ 266, 300, 110, 44 });

    eqpLfBoost.init(p3, apvts, "eqp_lf_boost", "LOW BOOST",  voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpLfAtten.init(p3, apvts, "eqp_lf_atten", "LOW ATTEN",  voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHfBoost.init(p3, apvts, "eqp_hf_boost", "HIGH BOOST", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHfBw.init(p3,    apvts, "eqp_hf_bw",    "BANDWIDTH",  voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHaAtten.init(p3, apvts, "eqp_ha_atten", "HIGH ATTEN", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpLfFreq.init(p3,  apvts, "eqp_lf_freq",  "LOW FREQ (20-100)");
    eqpHfFreq.init(p3,  apvts, "eqp_hf_freq",  "AIR FREQ (3k-16k)");
    eqpHaFreq.init(p3,  apvts, "eqp_ha_freq",  "ATTEN SEL (5k-20k)");

    eqpLfBoost.setBounds({ 416, 86, 106, 146 });
    eqpLfAtten.setBounds({ 528, 86, 106, 146 });
    eqpHfBoost.setBounds({ 640, 86, 106, 146 });
    eqpHfBw.setBounds({ 752, 86, 106, 146 });
    eqpLfFreq.setBounds({ 424, 286, 196, 44 });
    eqpHfFreq.setBounds({ 648, 286, 196, 44 });
    eqpHaFreq.setBounds({ 424, 396, 196, 44 });
    eqpHaAtten.setBounds({ 676, 366, 140, 150 });

    ds2ShapeChoice.init(p3, apvts, "ds2_shape", "FILTER MODE");
    ds2ListenBtn.getProperties().set("btnType", "solo");
    p3.addAndMakeVisible(ds2ListenBtn);
    ds2ListenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ds2_listen", ds2ListenBtn);
    ds2FreqKnob.init(p3,   apvts, "ds2_freq",   "AIR SIB FREQ", voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds2ThreshKnob.init(p3, apvts, "ds2_thresh", "THRESHOLD",    voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds2RangeKnob.init(p3,  apvts, "ds2_range",  "MAX RANGE",    voxgui::KnobStyle::SilverFluted, "ffeab338");
    p3.addAndMakeVisible(ds2Meter);

    ds2ShapeChoice.setBounds({ 894, 56, 148, 42 });
    ds2ListenBtn.setBounds(1050, 70, 88, 28);
    ds2FreqKnob.setBounds({ 946, 128, 140, 140 });
    ds2ThreshKnob.setBounds({ 892, 304, 118, 130 });
    ds2RangeKnob.setBounds({ 1022, 304, 118, 130 });
    ds2Meter.setBounds(894, 560, 244, 28);
    p3.addAndMakeVisible(ds2Scope);
    ds2Scope.setBounds(894, 448, 250, 102);

    airAmtKnob.init(p3,  apvts, "air_amt",  "AIR SHIMMER (%)", voxgui::KnobStyle::PultecVintage, "fff7cb59");
    airFreqKnob.init(p3, apvts, "air_freq", "CORNER FREQ (Hz)",voxgui::KnobStyle::PultecVintage, "fff7cb59");
    airAmtKnob.setBounds({ 1216, 120, 160, 170 });
    airFreqKnob.setBounds({ 1216, 336, 160, 170 });

    // ========================================================================
    // PAGE 5: PARALLEL STUDIO DOUBLER, 4-MODE CHORUS & BPM DUCKING DELAY
    // ========================================================================
    auto& p4 = pages[5];
    p4.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        const int chrM = std::clamp(static_cast<int>(a.getRawParameterValue("chr_mode")->load()), 0, 3);
        static const juce::uint32 kChrTop[4] = { 0xff3b2638, 0xff2b2640, 0xff382e24, 0xff213838 };

        drawHardwareRackUnit(g, { 12.f, 4.f, 360.f, 626.f }, "PARALLEL: STUDIO DOUBLER", "MICRO-PITCH HAAS VOCAL WIDENER",
            juce::Colour(0xff262e3d), juce::Colour(0xff161b24), juce::Colour(0xff4da3ff),
            a.getRawParameterValue("dbl_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 380.f, 4.f, 496.f, 626.f }, "PARALLEL: VINTAGE CHORUS",
            "BBD-60  |  DIM-D 320  |  ANALOG CE  |  TRI-CHORUS",
            juce::Colour(kChrTop[chrM]), juce::Colour(0xff161820), juce::Colour(0xffc07cff),
            a.getRawParameterValue("chr_bypass")->load() > 0.5f);

        const juce::String bpmStr = "HOST BPM: " + juce::String(proc.getCurrentHostBpm(), 1) + "  //  AUTO VOCAL DUCKING";
        drawHardwareRackUnit(g, { 884.f, 4.f, 544.f, 626.f }, "PARALLEL: DUCKING ECHO / DELAY", bpmStr,
            juce::Colour(0xff23332c), juce::Colour(0xff141d19), juce::Colour(0xff48c98a),
            a.getRawParameterValue("dly_bypass")->load() > 0.5f);
    };

    initByp(p4, dblBypBtn, dblBypAtt, "dbl_bypass"); dblBypBtn.setBounds(316, 11, 46, 22);
    initByp(p4, chrBypBtn, chrBypAtt, "chr_bypass"); chrBypBtn.setBounds(820, 11, 46, 22);
    initByp(p4, dlyBypBtn, dlyBypAtt, "dly_bypass"); dlyBypBtn.setBounds(1372, 11, 46, 22);

    dblSendKnob.init(p4,   apvts, "dbl_send",   "SEND LEVEL (%)", voxgui::KnobStyle::SilverFluted, "ff4da3ff");
    dblDetuneKnob.init(p4, apvts, "dbl_detune", "MICRO DETUNE",   voxgui::KnobStyle::SilverFluted, "ff4da3ff");
    dblDelayKnob.init(p4,  apvts, "dbl_delay",  "HAAS DELAY (ms)",voxgui::KnobStyle::SilverFluted, "ff4da3ff");
    dblWidthKnob.init(p4,  apvts, "dbl_width",  "STEREO WIDTH",   voxgui::KnobStyle::SilverFluted, "ff4da3ff");
    dblSendKnob.setBounds({ 40, 108, 140, 150 });
    dblDetuneKnob.setBounds({ 204, 108, 140, 150 });
    dblDelayKnob.setBounds({ 40, 316, 140, 150 });
    dblWidthKnob.setBounds({ 204, 316, 140, 150 });

    chrModeChoice.init(p4, apvts, "chr_mode", "VINTAGE CHORUS CIRCUIT (4 MODES)");
    chrSendKnob.init(p4,   apvts, "chr_send",   "SEND LEVEL (%)", voxgui::KnobStyle::PultecVintage, "ffc07cff");
    chrRateKnob.init(p4,   apvts, "chr_rate",   "LFO RATE (Hz)",  voxgui::KnobStyle::PultecVintage, "ffc07cff");
    chrDepthKnob.init(p4,  apvts, "chr_depth",  "DEPTH (%)",      voxgui::KnobStyle::PultecVintage, "ffc07cff");
    chrWarmthKnob.init(p4, apvts, "chr_warmth", "BBD WARMTH",     voxgui::KnobStyle::PultecVintage, "ffc07cff");
    chrWidthKnob.init(p4,  apvts, "chr_width",  "STEREO SPREAD",  voxgui::KnobStyle::PultecVintage, "ffc07cff");

    chrModeChoice.setBounds({ 404, 62, 448, 44 });
    chrSendKnob.setBounds({ 404, 138, 140, 148 });
    chrRateKnob.setBounds({ 558, 138, 140, 148 });
    chrDepthKnob.setBounds({ 712, 138, 140, 148 });
    chrWarmthKnob.setBounds({ 476, 336, 144, 148 });
    chrWidthKnob.setBounds({ 644, 336, 144, 148 });

    dlyModeChoice.init(p4, apvts, "dly_mode", "DELAY CHARACTER");
    dlySyncBtn.getProperties().set("btnType", "link");
    p4.addAndMakeVisible(dlySyncBtn);
    dlySyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dly_sync", dlySyncBtn);
    dlyDivChoice.init(p4, apvts, "dly_div", "BPM SYNC DIVISION");

    dlySendKnob.init(p4, apvts, "dly_send", "SEND LEVEL (%)", voxgui::KnobStyle::BakeliteBlack, "ff48c98a");
    dlyDuckKnob.init(p4, apvts, "dly_duck", "VOCAL DUCKING",  voxgui::KnobStyle::BakeliteBlack, "ffff6b4a");
    dlyFbKnob.init(p4,   apvts, "dly_fb",   "FEEDBACK (%)",   voxgui::KnobStyle::BakeliteBlack, "ff48c98a");
    dlyTimeKnob.init(p4, apvts, "dly_time", "FREE TIME (ms)", voxgui::KnobStyle::BakeliteBlack, "ff48c98a");
    dlyHcutKnob.init(p4, apvts, "dly_hcut", "TAPE HIGH-CUT",  voxgui::KnobStyle::BakeliteBlack, "ff48c98a");
    p4.addAndMakeVisible(dlyDuckMeter);

    dlyModeChoice.setBounds({ 906, 60, 196, 44 });
    dlySyncBtn.setBounds(1112, 74, 102, 30);
    dlyDivChoice.setBounds({ 1224, 60, 184, 44 });

    dlySendKnob.setBounds({ 906, 138, 156, 150 });
    dlyDuckKnob.setBounds({ 1078, 138, 156, 150 });
    dlyFbKnob.setBounds({ 1250, 138, 156, 150 });
    dlyTimeKnob.setBounds({ 984, 326, 156, 150 });
    dlyHcutKnob.setBounds({ 1176, 326, 156, 150 });
    dlyDuckMeter.setBounds(906, 560, 500, 28);

    // ========================================================================
    // PAGE 5: DUCKING PLATE/GATE REVERB, CONCERT/SHIMMER HALL & FINAL LIMITER
    // ========================================================================
    auto& p5 = pages[6];
    p5.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        drawHardwareRackUnit(g, { 12.f, 4.f, 492.f, 626.f }, "PARALLEL: GOLD PLATE & GATE REVERB",
            "8-COMB MODULATED PLATE  |  80s GATE  //  AUTO VOCAL DUCKING",
            juce::Colour(0xff352d26), juce::Colour(0xff1c1814), juce::Colour(0xfff5b038),
            a.getRawParameterValue("rev_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 512.f, 4.f, 492.f, 626.f }, "PARALLEL: CONCERT & OCTAVE SHIMMER HALL",
            "DUAL-GRAIN +12st SHIMMER  |  STUDIO LOW-CUT  //  AUTO VOCAL DUCKING",
            juce::Colour(0xff283444), juce::Colour(0xff171e28), juce::Colour(0xff7dc4ff),
            a.getRawParameterValue("hall_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 1012.f, 4.f, 416.f, 626.f }, "FINAL VOCAL MASTER LIMITER",
            "VELVET TUBE SOFT-CLIP  +  TRUE CEILING BRICKWALL",
            juce::Colour(0xff24262e), juce::Colour(0xff14161b), juce::Colour(0xffe84d3d),
            a.getRawParameterValue("lim_bypass")->load() > 0.5f);
    };

    initByp(p5, revBypBtn,  revBypAtt,  "rev_bypass");  revBypBtn.setBounds(448, 11, 46, 22);
    initByp(p5, hallBypBtn, hallBypAtt, "hall_bypass"); hallBypBtn.setBounds(948, 11, 46, 22);
    initByp(p5, limBypBtn,  limBypAtt,  "lim_bypass");  limBypBtn.setBounds(1372, 11, 46, 22);

    revTypeChoice.init(p5, apvts, "rev_type", "REVERB ARCHITECTURE (PLATE / 80s GATED / CHAMBER)");
    revSendKnob.init(p5,  apvts, "rev_send",  "SEND LEVEL (%)",    voxgui::KnobStyle::PultecVintage, "fff5b038");
    revDuckKnob.init(p5,  apvts, "rev_duck",  "VOCAL DUCKING (%)", voxgui::KnobStyle::PultecVintage, "ffff6b4a");
    revDecayKnob.init(p5, apvts, "rev_decay", "DECAY / GATE HOLD", voxgui::KnobStyle::PultecVintage, "fff5b038");
    revPreKnob.init(p5,   apvts, "rev_pre",   "PRE-DELAY (ms)",    voxgui::KnobStyle::PultecVintage, "fff5b038");
    revDampKnob.init(p5,  apvts, "rev_damp",  "HIGH DAMPING",      voxgui::KnobStyle::PultecVintage, "fff5b038");
    p5.addAndMakeVisible(revDuckMeter);

    revTypeChoice.setBounds({ 34, 60, 448, 44 });
    revSendKnob.setBounds({ 34, 138, 140, 150 });
    revDuckKnob.setBounds({ 188, 138, 140, 150 });
    revDecayKnob.setBounds({ 342, 138, 140, 150 });
    revPreKnob.setBounds({ 104, 326, 144, 150 });
    revDampKnob.setBounds({ 268, 326, 144, 150 });
    revDuckMeter.setBounds(34, 560, 448, 28);

    hallTypeChoice.init(p5, apvts, "hall_type", "HALL ARCHITECTURE (CONCERT HALL / OCTAVE SHIMMER)");
    hallSendKnob.init(p5, apvts, "hall_send", "SEND LEVEL (%)",    voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    hallDuckKnob.init(p5, apvts, "hall_duck", "VOCAL DUCKING (%)", voxgui::KnobStyle::PultecVintage, "ffff6b4a");
    hallSizeKnob.init(p5, apvts, "hall_size", "HALL SIZE / DECAY", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    hallPreKnob.init(p5,  apvts, "hall_pre",  "PRE-DELAY (ms)",    voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    hallLcutKnob.init(p5, apvts, "hall_lcut", "HALL LOW-CUT (Hz)", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    p5.addAndMakeVisible(hallDuckMeter);

    hallTypeChoice.setBounds({ 534, 60, 448, 44 });
    hallSendKnob.setBounds({ 534, 138, 140, 150 });
    hallDuckKnob.setBounds({ 688, 138, 140, 150 });
    hallSizeKnob.setBounds({ 842, 138, 140, 150 });
    hallPreKnob.setBounds({ 604, 326, 144, 150 });
    hallLcutKnob.setBounds({ 768, 326, 144, 150 });
    hallDuckMeter.setBounds(534, 560, 448, 28);

    p5.addAndMakeVisible(limVuMeter);
    limDriveKnob.init(p5, apvts, "lim_drive", "LIMITER GAIN (dB)", voxgui::KnobStyle::FetKnurled, "ffe84d3d");
    limClipKnob.init(p5,  apvts, "lim_clip",  "VELVET SOFT-CLIP",  voxgui::KnobStyle::FetKnurled, "fff39c38");
    limCeilKnob.init(p5,  apvts, "lim_ceil",  "OUTPUT CEILING",    voxgui::KnobStyle::FetKnurled, "ff48c98a");

    limVuMeter.setBounds(1034, 62, 372, 200);
    limDriveKnob.setBounds({ 1030, 316, 122, 150 });
    limClipKnob.setBounds({ 1159, 316, 122, 150 });
    limCeilKnob.setBounds({ 1288, 316, 122, 150 });

    // ==================== MODULE-LOCAL PRESET MENUS ====================
    auto initModulePreset = [this](apexgui::ModulePresetMenuButton& btn, juce::Component& page,
                                   const juce::String& id, const juce::String& name,
                                   juce::Rectangle<int> bounds)
    {
        btn.init(proc, id, name);
        page.addAndMakeVisible(btn);
        btn.setBounds(bounds);
    };

    initModulePreset(eqPresetBtn,  p0, "eq",  "DYN-EQ 6",              { 1344, 11, 20, 22 });
    initModulePreset(prePresetBtn, p1, "pre", "VOCAL PREAMP",          { 210, 596, 20, 22 });
    initModulePreset(ds1PresetBtn, p1, "ds1", "PRE DE-ESSER",          { 410, 596, 20, 22 });
    initModulePreset(fetPresetBtn, p1, "fet", "FET COMPRESSOR",        { 850, 11, 20, 22 });
    initModulePreset(slowPresetBtn,p1, "slow","CHARACTER COMPRESSOR",  { 1346, 11, 20, 22 });
    initModulePreset(mbPresetBtn,  p2, "mb",  "MULTIBAND / OTT",       { 1346, 11, 20, 22 });
    initModulePreset(ds2PresetBtn, p3, "ds2", "FINAL DE-ESSER",        { 1074, 11, 20, 22 });
    initModulePreset(airPresetBtn, p3, "air", "AIR-A SHIMMER",         { 1346, 11, 20, 22 });
    initModulePreset(dblPresetBtn, p4, "dbl", "STUDIO DOUBLER",        { 290, 11, 20, 22 });
    initModulePreset(chrPresetBtn, p4, "chr", "VINTAGE CHORUS",        { 794, 11, 20, 22 });
    initModulePreset(dlyPresetBtn, p4, "dly", "DUCKING DELAY",         { 1346, 11, 20, 22 });
    initModulePreset(revPresetBtn, p5, "rev", "PLATE / GATE REVERB",   { 422, 11, 20, 22 });
    initModulePreset(hallPresetBtn,p5, "hall","CONCERT / SHIMMER HALL",{ 922, 11, 20, 22 });

    updateCompressorChameleonUI(true);
    selectTab(0);
    setSimpleMode(proc.isSimpleMode());

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    setResizeLimits(1008, 616, 2016, 1232);
    setSize(kBaseWidth, kBaseHeight);

    startTimerHz(30);
}

ApexVocalSuiteEditor::~ApexVocalSuiteEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ApexVocalSuiteEditor::savePresetDialog()
{
    activeFileChooser = std::make_unique<juce::FileChooser>(
        "Save VoxCraft Apex Preset", proc.getDefaultUserPresetsFolder(), "*.voxpreset");
    activeFileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [this](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f != juce::File())
                proc.saveUserPresetToFile(f.withFileExtension(".voxpreset"));
        });
}

void ApexVocalSuiteEditor::loadPresetDialog()
{
    activeFileChooser = std::make_unique<juce::FileChooser>(
        "Load VoxCraft Apex Preset", proc.getDefaultUserPresetsFolder(), "*.voxpreset");
    activeFileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f.existsAsFile())
                proc.loadUserPresetFromFile(f);
        });
}

// ============================================================================
// Dynamic Hardware Chameleon Morphing Engine (6 FETs + 11 Character Comps!)
// ============================================================================
void ApexVocalSuiteEditor::updateCompressorChameleonUI(bool forceLayout)
{
    auto& apvts = proc.getAPVTS();
    const int fetM  = std::clamp(static_cast<int>(apvts.getRawParameterValue("fet_rev")->load()), 0, 5);
    const int slowM = std::clamp(static_cast<int>(apvts.getRawParameterValue("slow_model")->load()), 0, 10);

    // ---------------- 1. MORPH SLOT A (6 FET COMPRESSORS) ----------------
    if (forceLayout || fetM != lastFetModel)
    {
        lastFetModel = fetM;
        const bool isWhiteLab = (fetM == 4);
        const juce::Colour lblCol = isWhiteLab ? juce::Colour(0xff141820) : juce::Colour(0xffdce2ec);
        const juce::Colour subLbl = isWhiteLab ? juce::Colour(0xff232a36) : juce::Colour(0xffb8c1d0);

        voxgui::KnobStyle fetKStyle = voxgui::KnobStyle::FetKnurled;
        juce::String fetAccent = "fff5b038";
        if (fetM == 1)      { fetAccent = "ff4da6ff"; }
        else if (fetM == 2) { fetAccent = "fff05454"; }
        else if (fetM == 3) { fetKStyle = voxgui::KnobStyle::SilverFluted; fetAccent = "ffd79eff"; }
        else if (fetM == 4) { fetKStyle = voxgui::KnobStyle::WhiteLab;     fetAccent = "ff1f9d62"; }
        else if (fetM == 5) { fetKStyle = voxgui::KnobStyle::BronzeAnodized; fetAccent = "fff2c968"; }

        for (auto* k : { &fetInKnob, &fetOutKnob, &fetMixKnob, &fetAttKnob, &fetRelKnob })
            k->setStyle(fetKStyle, fetAccent, lblCol, isWhiteLab);

        fetRevChoice.setLabelStyle("FET HARDWARE (6 MODELS)", subLbl);
        fetScChoice.setLabelStyle("DETECTOR", subLbl);
        fetCharChoice.setLabelStyle(fetM == 4 ? "DISTORTION MODE" : "HARMONICS", subLbl);

        fetAttKnob.label.setText((fetM == 4 || fetM == 5) ? "ATTACK SPEED" : "ATTACK (7=FAST)", juce::dontSendNotification);
        fetRelKnob.label.setText((fetM == 4 || fetM == 5) ? "RELEASE SPEED" : "RELEASE (7=FAST)", juce::dontSendNotification);

        // Morph Ratio Button Labels per FET Unit!
        static const char* kRatLabels[6][5] = {
            { "4:1",   "8:1", "12:1", "20:1", "ALL"   }, // Black76
            { "4:1",   "8:1", "12:1", "20:1", "ALL"   }, // Blue76
            { "2:1",   "4:1", "8:1",  "20:1", "S.L.O."}, // Anniv76
            { "4:1",   "8:1", "12:1", "20:1", "ALL"   }, // Violet77
            { "2:1",   "4:1", "6:1",  "10:1", "NUKE"  }, // Stress8
            { "1.5:1", "2:1", "3:1",  "5:1",  "10:1"  }  // ClassAFet3
        };
        for (int r = 0; r < 5; ++r)
            fetRatioBtns[static_cast<size_t>(r)].setButtonText(kRatLabels[fetM][r]);

        // Morph Special Mod Switch!
        if (fetM == 2)      { fetModBtn.setVisible(true); fetModBtn.setButtonText("10ms SLOW ATT"); }
        else if (fetM == 3) { fetModBtn.setVisible(true); fetModBtn.setButtonText("DUAL MONO"); }
        else if (fetM == 4) { fetModBtn.setVisible(true); fetModBtn.setButtonText("HP + 6k EMPH"); }
        else if (fetM == 5) { fetModBtn.setVisible(true); fetModBtn.setButtonText("COMPEX AUTO"); }
        else                { fetModBtn.setVisible(false); }
    }

    // Update live FET VU Theme (incl. Stress-8 THD Redline!)
    {
        using T = voxgui::AnalogVUMeter::Theme;
        static constexpr T kFetVuThemes[6] = {
            T::WarmAmber, T::WarmAmber, T::AgedCream, T::VioletWhite, T::WhiteLabLed, T::BronzeCopper
        };
        static const char* kFetVuNames[6] = {
            "FET-76 BLACK PEAK LIMITER", "FET-76 BLUE STRIPE LIMITER", "FET-76 ANNIVERSARY EDITION",
            "VIOLET FET-77 LIMITING AMP", "STRESS-8 LAB", "CLASS-A FET III DISCRETE"
        };
        fetVuMeter.setBlueStripeAccent(fetM == 1);
        fetVuMeter.setHardwareTheme(kFetVuThemes[fetM], kFetVuNames[fetM], false, proc.getFetThdNorm());
    }

    // ---------------- 2. MORPH SLOT B (11 CHARACTER COMPRESSORS) ----------------
    if (forceLayout || slowM != lastSlowModel)
    {
        lastSlowModel = slowM;

        const bool isSilver2A = (slowM == 2);
        const juce::Colour lblCol = isSilver2A ? juce::Colour(0xff141922) : juce::Colour(0xffdce2ec);
        const juce::Colour subLbl = isSilver2A ? juce::Colour(0xff1e2532) : juce::Colour(0xffb8c1d0);

        voxgui::KnobStyle sk = voxgui::KnobStyle::BakeliteBlack;
        juce::String sAcc = "ffff7a59";
        switch (slowM)
        {
            case 0:  sk = voxgui::KnobStyle::BakeliteBlack;  sAcc = "ffff6b4a"; break; // Vari-660
            case 1:  sk = voxgui::KnobStyle::BakeliteBlack;  sAcc = "fff29d38"; break; // Opto-2A Classic
            case 2:  sk = voxgui::KnobStyle::SilverFluted;   sAcc = "ff1d6fd6"; break; // Opto-2A Silver
            case 3:  sk = voxgui::KnobStyle::CreamVintage;   sAcc = "fff5c964"; break; // Opto-2A Gray
            case 4:  sk = voxgui::KnobStyle::FetKnurled;     sAcc = "fff5b038"; break; // Opto-3A Solid
            case 5:  sk = voxgui::KnobStyle::DanishRoyal;    sAcc = "fff7d47c"; break; // Nordic CL-1B
            case 6:  sk = voxgui::KnobStyle::BronzeAnodized; sAcc = "ffffb066"; break; // Bronze TAN-VCA
            case 7:  sk = voxgui::KnobStyle::CreamVintage;   sAcc = "fff5cb5c"; break; // Duo-1A Micro
            case 8:  sk = voxgui::KnobStyle::SilverFluted;   sAcc = "ff42d4f5"; break; // SLX-Opto
            case 9:  sk = voxgui::KnobStyle::CreamVintage;   sAcc = "ffe8b84b"; break; // Seeker-LA mkI
            case 10: sk = voxgui::KnobStyle::SovietMilitary; sAcc = "fff04438"; break; // Molotok-M
            default: break;
        }

        for (auto* k : { &slowInKnob, &slowPrKnob, &slowKneeKnob, &slowEmphKnob, &slowShapeKnob, &slowMakeupKnob, &slowMixKnob })
        {
            k->setStyle(sk, sAcc, lblCol, isSilver2A);
            k->setVisible(false);
        }
        slowTcChoice.setVisible(false);
        slowCharChoice.setVisible(false);
        slowStereoChoice.setVisible(false);
        slowOptDeepBtn.setVisible(false);
        slowOptRelBtn.setVisible(false);
        slowOptNegBtn.setVisible(false);
        slowDualMonoBtn.setVisible(false);

        slowModelChoice.setLabelStyle("CHARACTER HARDWARE (11 MODELS)", subLbl);

        if (slowM == 7) // ==================== DUO-1A MICRO (2-KNOB + 4 SWITCHES!) ====================
        {
            slowMixKnob.setVisible(true);
            slowMixKnob.label.setText("PARALLEL MIX", juce::dontSendNotification);
            slowMixKnob.setBounds({ 1290, 228, 120, 56 });
            slowMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 16);

            slowInKnob.setVisible(true);
            slowInKnob.label.setText("INPUT (DRIVE)", juce::dontSendNotification);
            slowInKnob.setBounds({ 974, 294, 196, 184 });

            slowMakeupKnob.setVisible(true);
            slowMakeupKnob.label.setText("OUTPUT (GAIN)", juce::dontSendNotification);
            slowMakeupKnob.setBounds({ 1196, 294, 196, 184 });

            slowOptDeepBtn.setVisible(true);  slowOptDeepBtn.setButtonText("DEEP (HPF)");
            slowOptRelBtn.setVisible(true);   slowOptRelBtn.setButtonText("RELAXED");
            slowOptNegBtn.setVisible(true);   slowOptNegBtn.setButtonText("NEGATIVE");
            slowDualMonoBtn.setVisible(true); slowDualMonoBtn.setButtonText("DUAL MONO");

            slowOptDeepBtn.setBounds(956,  554, 108, 34);
            slowOptRelBtn.setBounds(1071,  554, 108, 34);
            slowOptNegBtn.setBounds(1186,  554, 108, 34);
            slowDualMonoBtn.setBounds(1301, 554, 109, 34);
        }
        else if (slowM == 6) // ==================== BRONZE TAN-VCA (SHMod + AUTO REL!) ====================
        {
            slowMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 16);
            slowTcChoice.setVisible(true);
            slowTcChoice.setLabelStyle("ATTACK / RELEASE", subLbl);
            slowTcChoice.setBounds({ 1188, 236, 222, 42 });

            slowPrKnob.setVisible(true);     slowPrKnob.label.setText("THRESHOLD", juce::dontSendNotification);
            slowKneeKnob.setVisible(true);   slowKneeKnob.label.setText("VCA RATIO", juce::dontSendNotification);
            slowShapeKnob.setVisible(true);  slowShapeKnob.label.setText("SHMod SHAPE", juce::dontSendNotification);
            slowEmphKnob.setVisible(true);   slowEmphKnob.label.setText("SC HPF (Hz)", juce::dontSendNotification);
            slowMakeupKnob.setVisible(true); slowMakeupKnob.label.setText("MAKE-UP GAIN", juce::dontSendNotification);
            slowMixKnob.setVisible(true);    slowMixKnob.label.setText("DRY / WET MIX", juce::dontSendNotification);

            slowPrKnob.setBounds({ 958, 296, 142, 122 });
            slowKneeKnob.setBounds({ 1112, 296, 142, 122 });
            slowShapeKnob.setBounds({ 1266, 296, 142, 122 });
            slowEmphKnob.setBounds({ 958, 428, 142, 122 });
            slowMakeupKnob.setBounds({ 1112, 428, 142, 122 });
            slowMixKnob.setBounds({ 1266, 428, 142, 122 });

            slowCharChoice.setVisible(true);
            slowCharChoice.setLabelStyle("HYPER CONSOLE ENGINE", subLbl);
            slowCharChoice.setBounds({ 958, 560, 200, 42 });

            slowOptDeepBtn.setVisible(true);
            slowOptDeepBtn.setButtonText("AUTO RELEASE");
            slowOptDeepBtn.setBounds(1172, 572, 116, 30);

            slowDualMonoBtn.setVisible(true);
            slowDualMonoBtn.setButtonText("DUAL MONO");
            slowDualMonoBtn.setBounds(1296, 572, 114, 30);
        }
        else if (slowM == 8) // ==================== SLX-OPTO STUDIO (FLAT / FAT 1 / FAT 2) ====================
        {
            slowMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 16);
            slowCharChoice.setVisible(true);
            slowCharChoice.setLabelStyle("ANALOG MODE (FLAT / FAT 1 / FAT 2)", subLbl);
            slowCharChoice.setBounds({ 1188, 236, 222, 42 });

            slowPrKnob.setVisible(true);     slowPrKnob.label.setText("PEAK REDUCTION", juce::dontSendNotification);
            slowMakeupKnob.setVisible(true); slowMakeupKnob.label.setText("GAIN (OUTPUT)", juce::dontSendNotification);
            slowEmphKnob.setVisible(true);   slowEmphKnob.label.setText("HF EMPHASIS", juce::dontSendNotification);
            slowKneeKnob.setVisible(true);   slowKneeKnob.label.setText("COMP / LIMIT", juce::dontSendNotification);
            slowInKnob.setVisible(true);     slowInKnob.label.setText("INPUT TRIM", juce::dontSendNotification);
            slowMixKnob.setVisible(true);    slowMixKnob.label.setText("PARALLEL MIX", juce::dontSendNotification);

            slowPrKnob.setBounds({ 958, 308, 142, 134 });
            slowMakeupKnob.setBounds({ 1112, 308, 142, 134 });
            slowEmphKnob.setBounds({ 1266, 308, 142, 134 });
            slowKneeKnob.setBounds({ 958, 462, 142, 134 });
            slowInKnob.setBounds({ 1112, 462, 142, 134 });
            slowMixKnob.setBounds({ 1266, 462, 142, 134 });
        }
        else if (slowM == 9) // ==================== SEEKER-LA mkI (FEEDBACK + MOJO!) ====================
        {
            slowMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 16);
            slowTcChoice.setVisible(true);
            slowTcChoice.setLabelStyle("FEEDBACK TIMING", subLbl);
            slowTcChoice.setBounds({ 1188, 236, 222, 42 });

            slowInKnob.setVisible(true);     slowInKnob.label.setText("INPUT / DRIVE", juce::dontSendNotification);
            slowPrKnob.setVisible(true);     slowPrKnob.label.setText("PEAK DETECT", juce::dontSendNotification);
            slowShapeKnob.setVisible(true);  slowShapeKnob.label.setText("COMP RANGE (%)", juce::dontSendNotification);
            slowEmphKnob.setVisible(true);   slowEmphKnob.label.setText("SC LOW-CUT", juce::dontSendNotification);
            slowMakeupKnob.setVisible(true); slowMakeupKnob.label.setText("OUTPUT GAIN", juce::dontSendNotification);
            slowMixKnob.setVisible(true);    slowMixKnob.label.setText("PARALLEL MIX", juce::dontSendNotification);

            slowInKnob.setBounds({ 958, 296, 142, 122 });
            slowPrKnob.setBounds({ 1112, 296, 142, 122 });
            slowShapeKnob.setBounds({ 1266, 296, 142, 122 });
            slowEmphKnob.setBounds({ 958, 428, 142, 122 });
            slowMakeupKnob.setBounds({ 1112, 428, 142, 122 });
            slowMixKnob.setBounds({ 1266, 428, 142, 122 });

            slowCharChoice.setVisible(true);
            slowCharChoice.setLabelStyle("INTERSTAGE MOJO (CLEAN / TUBE / IRON)", subLbl);
            slowCharChoice.setBounds({ 958, 560, 310, 42 });

            slowDualMonoBtn.setVisible(true);
            slowDualMonoBtn.setButtonText("DUAL MONO");
            slowDualMonoBtn.setBounds(1280, 572, 128, 30);
        }
        else if (slowM == 10) // ==================== MOLOTOK-M (ALPHA/SIGMA + M/S!) ====================
        {
            slowMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 16);
            slowTcChoice.setVisible(true);
            slowTcChoice.setLabelStyle("BALLISTICS SPEED", subLbl);
            slowTcChoice.setBounds({ 1188, 236, 222, 42 });

            slowPrKnob.setVisible(true);     slowPrKnob.label.setText("THRESHOLD", juce::dontSendNotification);
            slowKneeKnob.setVisible(true);   slowKneeKnob.label.setText("RATIO", juce::dontSendNotification);
            slowShapeKnob.setVisible(true);  slowShapeKnob.label.setText("KNEE SOFTNESS", juce::dontSendNotification);
            slowEmphKnob.setVisible(true);   slowEmphKnob.label.setText("SC HP FILTER", juce::dontSendNotification);
            slowMakeupKnob.setVisible(true); slowMakeupKnob.label.setText("MAKE-UP", juce::dontSendNotification);
            slowMixKnob.setVisible(true);    slowMixKnob.label.setText("DRY / WET", juce::dontSendNotification);

            slowPrKnob.setBounds({ 958, 296, 142, 120 });
            slowKneeKnob.setBounds({ 1112, 296, 142, 120 });
            slowShapeKnob.setBounds({ 1266, 296, 142, 120 });
            slowEmphKnob.setBounds({ 958, 424, 142, 120 });
            slowMakeupKnob.setBounds({ 1112, 424, 142, 120 });
            slowMixKnob.setBounds({ 1266, 424, 142, 120 });

            slowOptDeepBtn.setVisible(true);
            slowOptDeepBtn.setButtonText("SIGMA S-ATTACK");
            slowOptDeepBtn.setBounds(958, 566, 136, 32);

            slowStereoChoice.setVisible(true);
            slowStereoChoice.setLabelStyle("MODE (L/R / M-S)", subLbl);
            slowStereoChoice.setBounds({ 1104, 554, 152, 44 });

            slowCharChoice.setVisible(true);
            slowCharChoice.setLabelStyle("SATURATION", subLbl);
            slowCharChoice.setBounds({ 1264, 554, 146, 44 });
        }
        else // ==================== MODELS 0..5 (VARI-660, OPTO-2A/3A, NORDIC CL-1B) ====================
        {
            slowMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 16);
            slowTcChoice.setVisible(true);
            slowTcChoice.setLabelStyle(slowM == 0 ? "TIME CONSTANT (TC 1-6)" : (slowM == 5 ? "ATT / REL MODE" : "OPTO CELL SPEED"), subLbl);
            slowTcChoice.setBounds({ 1188, 236, 222, 42 });

            slowInKnob.setVisible(true);     slowInKnob.label.setText("INPUT TRIM", juce::dontSendNotification);
            slowPrKnob.setVisible(true);     slowPrKnob.label.setText(slowM == 0 || slowM == 5 ? "THRESHOLD" : "PEAK REDUCTION", juce::dontSendNotification);
            slowMakeupKnob.setVisible(true); slowMakeupKnob.label.setText("MAKE-UP GAIN", juce::dontSendNotification);
            slowKneeKnob.setVisible(true);   slowKneeKnob.label.setText(slowM == 0 ? "DC BIAS / KNEE" : (slowM == 5 ? "RATIO (2:1..10:1)" : "COMP / LIMIT"), juce::dontSendNotification);
            slowEmphKnob.setVisible(true);   slowEmphKnob.label.setText("R37 HF EMPH", juce::dontSendNotification);
            slowMixKnob.setVisible(true);    slowMixKnob.label.setText("PARALLEL MIX", juce::dontSendNotification);

            slowInKnob.setBounds({ 958, 308, 142, 134 });
            slowPrKnob.setBounds({ 1112, 308, 142, 134 });
            slowMakeupKnob.setBounds({ 1266, 308, 142, 134 });
            slowKneeKnob.setBounds({ 958, 462, 142, 134 });
            slowEmphKnob.setBounds({ 1112, 462, 142, 134 });
            slowMixKnob.setBounds({ 1266, 462, 142, 134 });
        }
    }

    // Update live Slot B VU Theme + Overflow Lamp!
    {
        using T = voxgui::AnalogVUMeter::Theme;
        static constexpr T kSlowThemes[11] = {
            T::WarmAmber, T::WarmAmber, T::CoolSilver, T::AgedCream, T::WarmAmber, T::RoyalWhite,
            T::BronzeCopper, T::AgedCream, T::CyanStudio, T::AgedCream, T::SovietMilitary
        };
        static const char* kSlowVuTitles[11] = {
            "VARI-660 PUSH-PULL VARI-MU", "OPTO-2A CLASSIC TUBE", "OPTO-2A SILVER FAST OPTO",
            "OPTO-2A GRAY VELVET IRON",   "OPTO-3A SOLID-STATE",  "NORDIC CL-1B OPTO-TUBE",
            "BRONZE TAN-VCA CONSOLE",     "DUO-1A CHAMELEON",     "SLX-OPTO PRECISION",
            "SEEKER-LA mkI FEEDBACK",     "MOLOTOK-M CHARACTER"
        };
        slowVuMeter.setHardwareTheme(kSlowThemes[slowM], kSlowVuTitles[slowM], proc.getSlowOverflow(), 0.0f);
    }

    const int stVal = static_cast<int>(apvts.getRawParameterValue("slow_stereo")->load());
    slowDualMonoBtn.setToggleState(stVal != 0, juce::dontSendNotification);
    slowDualMonoBtn.setButtonText(stVal == 2 ? "MID / SIDE" : "DUAL MONO");
}

bool ApexVocalSuiteEditor::keyPressed(const juce::KeyPress& key)
{
    if (key.getModifiers().isCommandDown())
    {
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z')
        {
            if (key.getModifiers().isShiftDown()) proc.performRedo();
            else                                  proc.performUndo();
            return true;
        }
        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y')
        {
            proc.performRedo();
            return true;
        }
    }
    return false;
}

void ApexVocalSuiteEditor::openPresetBrowser(int programIndex)
{
    presetBrowser.openForProgram(programIndex >= 0 ? programIndex : proc.getCurrentProgram());
    presetBrowser.setVisible(true);
    presetBrowser.toFront(true);
}

void ApexVocalSuiteEditor::setSimpleMode(bool useSimpleMode)
{
    proc.setSimpleMode(useSimpleMode);
    modeEasyBtn.setToggleState(useSimpleMode, juce::dontSendNotification);
    modeExpertBtn.setToggleState(!useSimpleMode, juce::dontSendNotification);

    simpleView.setVisible(useSimpleMode);
    for (int t = 0; t < kNumTabs; ++t)
    {
        navTabBtns[static_cast<size_t>(t)].setVisible(!useSimpleMode);
        navTabBtns[static_cast<size_t>(t)].setToggleState(!useSimpleMode && t == activeTab, juce::dontSendNotification);
        pages[static_cast<size_t>(t)].setVisible(!useSimpleMode && t == activeTab);
    }
    repaint();
}

void ApexVocalSuiteEditor::selectTab(int tabIndex)
{
    presetBrowser.setVisible(false);
    activeTab = std::clamp(tabIndex, 0, kNumTabs - 1);
    setSimpleMode(false);
}

void ApexVocalSuiteEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090b0e));
}

void ApexVocalSuiteEditor::resized()
{
    const float sx = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    const float sy = static_cast<float>(getHeight()) / static_cast<float>(kBaseHeight);
    canvas.setTransform(juce::AffineTransform::scale(std::min(sx, sy)));
}

void ApexVocalSuiteEditor::timerCallback()
{
    proc.pollAndApplyAutoAnalysis();

    if (proc.isAutoAnalyzing())
    {
        const int pct = static_cast<int>(std::round(proc.getAutoAnalyzeProgress() * 100.0f));
        autoAnalyzeBtn.setButtonText("ANALYZE " + juce::String(pct) + "%");
        autoAnalyzeBtn.setToggleState(true, juce::dontSendNotification);
    }
    else
    {
        autoAnalyzeBtn.setButtonText("AUTO ANALYZE");
        autoAnalyzeBtn.setToggleState(false, juce::dontSendNotification);
    }

    abBtnA.setToggleState(proc.getActiveABSlot() == 0, juce::dontSendNotification);
    abBtnB.setToggleState(proc.getActiveABSlot() == 1, juce::dontSendNotification);

    inMeter.setValue(proc.getInputLevelDb());
    outMeter.setValue(proc.getOutputLevelDb());

    const juce::String activePresetName = proc.getCustomPresetName().isNotEmpty()
                                        ? "USER: " + proc.getCustomPresetName()
                                        : proc.getProgramName(proc.getCurrentProgram());
    const juce::String concisePresetName = activePresetName.length() > 19
                                         ? activePresetName.substring(0, 17) + juce::String::charToString(0x2026)
                                         : activePresetName;
    if (lastPresetDisplayText != activePresetName)
    {
        lastPresetDisplayText = activePresetName;
        presetBrowseBtn.setButtonText(concisePresetName);
        presetBrowseBtn.setTooltip("Open APEX Preset Suite — Current: " + activePresetName);
    }

    auto& apvts = proc.getAPVTS();

    // Sync Easy/Expert toggle if DAW state reload changed proc.isSimpleMode()
    const bool simpleNow = proc.isSimpleMode();
    if (simpleView.isVisible() != simpleNow)
        setSimpleMode(simpleNow);

    // Event-driven repaint of bottom Super-Macro multiplier readouts when any macro knob moves
    {
        uint32_t mSig = 0;
        static const char* kMIds[6] = { "mac_cleanup", "mac_warmth", "mac_comp", "mac_air", "mac_width", "mac_space" };
        for (int m = 0; m < 6; ++m)
            mSig = (mSig * 131u) ^ static_cast<uint32_t>(juce::roundToInt(apvts.getRawParameterValue(kMIds[m])->load() * 2.0f));
        if (mSig != lastMacroSig)
        {
            lastMacroSig = mSig;
            canvas.repaint(220, 850, 1190, 20);
        }
    }

    if (simpleNow)
    {
        simpleView.tickAndRepaint();
        return;
    }

    if (activeTab == 0)
    {
        pitchProComp.tickAndRepaint();
        const uint32_t sig0 =
            (apvts.getRawParameterValue("pt_bypass")->load() > 0.5f ? 1u : 0u)
          | ((apvts.getRawParameterValue("pt_classic")->load() > 0.5f ? 1u : 0u) << 1);
        if (sig0 != lastPage0Sig)
        {
            lastPage0Sig = sig0;
            pages[0].repaint();
        }
    }
    else if (activeTab == 1)
    {
        gateScope.tick();
        gateMeter.setValue(proc.getGateAttenDb());
        gateMeter.setLabel((proc.getGateHolding() ? "HOLD " : (proc.getGateOpen() ? "OPEN " : "CLOSED "))
                           + juce::String(static_cast<int>(std::round(proc.getGateInputDb()))) + "dB");
        proEqComp.tickSpectrumAndRepaint();
    }
    else if (activeTab == 2)
    {
        updateCompressorChameleonUI(false);
        preScope.tick();
        preSatMeter.setValue(proc.getPreampSat());
        const auto preIn = static_cast<int>(std::round(proc.getPreampInputPeakDb()));
        const auto preOut = static_cast<int>(std::round(proc.getPreampOutputPeakDb()));
        preSatMeter.setLabel(proc.getPreampClipping()
                                 ? "CLIP " + juce::String(preOut) + "dB"
                                 : "DRV " + juce::String(preIn) + "/" + juce::String(preOut));
        ds1Scope.tick();
        ds1Meter.setValue(proc.getDeEsser1GrDb());
        ds1Meter.setLabel("SIB " + juce::String(static_cast<int>(std::round(proc.getDeEsser1SibilanceDb()))) + "dB");
        const int rIdx = static_cast<int>(apvts.getRawParameterValue("fet_ratio")->load());
        fetVuMeter.setGainReductionDb(proc.getFet1176GrDb(), apvts.getRawParameterValue("fet_bypass")->load() > 0.5f);
        slowVuMeter.setGainReductionDb(proc.getSlowCompGrDb(), apvts.getRawParameterValue("slow_bypass")->load() > 0.5f);
        for (int r = 0; r < 5; ++r)
            fetRatioBtns[static_cast<size_t>(r)].setToggleState(r == rIdx, juce::dontSendNotification);

        // Event-driven Page 2 faceplate repaint (avoids 30 Hz brushed-metal redraws!)
        const uint32_t sig2 =
            (static_cast<uint32_t>(apvts.getRawParameterValue("pre_model")->load()) & 0xf)
          | ((static_cast<uint32_t>(apvts.getRawParameterValue("fet_rev")->load()) & 0xf) << 4)
          | ((static_cast<uint32_t>(apvts.getRawParameterValue("slow_model")->load()) & 0x1f) << 8)
          | ((apvts.getRawParameterValue("pre_bypass")->load() > 0.5f ? 1u : 0u) << 14)
          | ((apvts.getRawParameterValue("ds1_bypass")->load() > 0.5f ? 1u : 0u) << 15)
          | ((apvts.getRawParameterValue("fet_bypass")->load() > 0.5f ? 1u : 0u) << 16)
          | ((apvts.getRawParameterValue("slow_bypass")->load() > 0.5f ? 1u : 0u) << 17);
        if (sig2 != lastPage2Sig)
        {
            lastPage2Sig = sig2;
            pages[2].repaint();
        }
    }
    else if (activeTab == 3)
    {
        multibandComp.tickAndRepaint();
        const uint32_t sig3 =
            (apvts.getRawParameterValue("mb_ott")->load() > 0.5f ? 1u : 0u)
          | ((apvts.getRawParameterValue("mb_bypass")->load() > 0.5f ? 1u : 0u) << 1);
        if (sig3 != lastPage3Sig)
        {
            lastPage3Sig = sig3;
            pages[3].repaint();
        }
    }
    else if (activeTab == 4)
    {
        ds2Meter.setValue(proc.getDeEsser2GrDb());
        ds2Meter.setLabel("SIB " + juce::String(static_cast<int>(std::round(proc.getDeEsser2SibilanceDb()))) + "dB");
        ds2Scope.tick();
        const uint32_t sig4 =
            (static_cast<uint32_t>(std::round(apvts.getRawParameterValue("meq_lp_gain")->load() * 10.f)) & 0x7f)
          | ((static_cast<uint32_t>(std::round(apvts.getRawParameterValue("meq_dip_gain")->load() * 10.f)) & 0x7f) << 7)
          | ((static_cast<uint32_t>(std::round(apvts.getRawParameterValue("meq_hp_gain")->load() * 10.f)) & 0x7f) << 14)
          | ((static_cast<uint32_t>(apvts.getRawParameterValue("meq_lp_freq")->load()) & 0x7) << 21)
          | ((static_cast<uint32_t>(apvts.getRawParameterValue("meq_dip_freq")->load()) & 0xf) << 24)
          | ((static_cast<uint32_t>(apvts.getRawParameterValue("meq_hp_freq")->load()) & 0x7) << 28)
          | ((apvts.getRawParameterValue("meq_bypass")->load() > 0.5f ? 1u : 0u) << 31);
        static const char* kEqpIds[] = { "eqp_bypass", "eqp_lf_freq", "eqp_lf_boost", "eqp_lf_atten", "eqp_hf_freq",
                                         "eqp_hf_boost", "eqp_hf_bw", "eqp_ha_freq", "eqp_ha_atten" };
        uint32_t eqpSig = 2166136261u;
        for (const char* id : kEqpIds)
            eqpSig = (eqpSig ^ static_cast<uint32_t>(std::lround(apvts.getRawParameterValue(id)->load() * 100.0f))) * 16777619u;
        if (sig4 != lastPage4Sig || eqpSig != lastEqpSig)
        {
            lastPage4Sig = sig4;
            lastEqpSig = eqpSig;
            pages[4].repaint();
        }
    }
    else if (activeTab == 5)
    {
        dlyDuckMeter.setValue(proc.getDelayDuckDb());
        dlyDuckMeter.setLabel("DUCK -" + juce::String(proc.getDelayDuckDb(), 1) + " dB");
        const bool dlySync = apvts.getRawParameterValue("dly_sync")->load() > 0.5f;
        dlyTimeKnob.slider.setAlpha(dlySync ? 0.35f : 1.0f);
        dlyTimeKnob.label.setAlpha(dlySync ? 0.35f : 1.0f);
        dlyDivChoice.box.setAlpha(dlySync ? 1.0f : 0.35f);
        dlyDivChoice.label.setAlpha(dlySync ? 1.0f : 0.35f);

        const uint32_t sig5 =
            (static_cast<uint32_t>(apvts.getRawParameterValue("chr_mode")->load()) & 0xf)
          | ((static_cast<uint32_t>(std::round(proc.getCurrentHostBpm() * 10.0)) & 0xfff) << 4)
          | ((apvts.getRawParameterValue("dbl_bypass")->load() > 0.5f ? 1u : 0u) << 16)
          | ((apvts.getRawParameterValue("chr_bypass")->load() > 0.5f ? 1u : 0u) << 17)
          | ((apvts.getRawParameterValue("dly_bypass")->load() > 0.5f ? 1u : 0u) << 18);
        if (sig5 != lastPage5Sig)
        {
            lastPage5Sig = sig5;
            pages[5].repaint();
        }
    }
    else if (activeTab == 6)
    {
        revDuckMeter.setValue(proc.getReverbDuckDb());
        hallDuckMeter.setValue(proc.getHallDuckDb());
        revDuckMeter.setLabel("DUCK -" + juce::String(proc.getReverbDuckDb(), 1) + " dB");
        hallDuckMeter.setLabel("DUCK -" + juce::String(proc.getHallDuckDb(), 1) + " dB");
        limVuMeter.setGainReductionDb(proc.getLimiterGrDb(), apvts.getRawParameterValue("lim_bypass")->load() > 0.5f);
        const uint32_t sig6 =
            (apvts.getRawParameterValue("rev_bypass")->load() > 0.5f ? 1u : 0u)
          | ((apvts.getRawParameterValue("hall_bypass")->load() > 0.5f ? 1u : 0u) << 1)
          | ((apvts.getRawParameterValue("lim_bypass")->load() > 0.5f ? 1u : 0u) << 2);
        if (sig6 != lastPage6Sig)
        {
            lastPage6Sig = sig6;
            pages[6].repaint();
        }
    }
}
