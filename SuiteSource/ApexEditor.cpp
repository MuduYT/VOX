#include "ApexEditor.h"

void ApexVocalSuiteEditor::KnobCtrl::init(
    juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
    const juce::String& id, const juce::String& title,
    voxgui::KnobStyle style, const juce::String& accentHex)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 16);
    slider.getProperties().set("knobStyle", static_cast<int>(style));
    slider.getProperties().set("accentHex", accentHex);
    parent.addAndMakeVisible(slider);

    label.setText(title, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    label.setColour(juce::Label::textColourId, juce::Colour(0xffdce2ec));
    parent.addAndMakeVisible(label);

    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, slider);
}

void ApexVocalSuiteEditor::KnobCtrl::setBounds(juce::Rectangle<int> r)
{
    label.setBounds(r.removeFromTop(15));
    slider.setBounds(r);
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
        label.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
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

// ============================================================================
// Vintage Hardware Faceplate Renderer
// ============================================================================
void ApexVocalSuiteEditor::drawHardwareRackUnit(
    juce::Graphics& g, juce::Rectangle<float> r,
    const juce::String& title, const juce::String& sub,
    juce::Colour topCol, juce::Colour botCol,
    juce::Colour jewelCol, bool bypassed, bool blueStripe)
{
    g.setColour(juce::Colour(0x80000000));
    g.fillRoundedRectangle(r.translated(0.0f, 3.0f), 7.0f);

    juce::ColourGradient grad(bypassed ? topCol.withMultipliedSaturation(0.25f).darker(0.35f) : topCol,
                              r.getX(), r.getY(),
                              bypassed ? botCol.withMultipliedSaturation(0.25f).darker(0.35f) : botCol,
                              r.getX(), r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(r, 7.0f);

    if (blueStripe)
    {
        auto stripe = juce::Rectangle<float>(r.getX() + 1.5f, r.getY() + 38.0f, r.getWidth() - 3.0f, 68.0f);
        g.setColour(bypassed ? juce::Colour(0xff253952) : juce::Colour(0xff1e5aa8));
        g.fillRect(stripe);
        g.setColour(juce::Colour(0x44ffffff));
        g.drawHorizontalLine(static_cast<int>(stripe.getY()), stripe.getX(), stripe.getRight());
        g.drawHorizontalLine(static_cast<int>(stripe.getBottom()), stripe.getX(), stripe.getRight());
    }

    // Brushed aluminum texture lines
    g.setColour(juce::Colour(0x09ffffff));
    for (float y = r.getY() + 8.0f; y < r.getBottom() - 6.0f; y += 4.0f)
        g.drawHorizontalLine(static_cast<int>(y), r.getX() + 3.0f, r.getRight() - 3.0f);

    // Header bezel
    auto hdr = r.withHeight(35.0f);
    g.setColour(juce::Colour(0x6607080b));
    g.fillRoundedRectangle(hdr, 7.0f);
    g.setColour(juce::Colour(0x2affffff));
    g.drawLine(r.getX() + 4.0f, hdr.getBottom(), r.getRight() - 4.0f, hdr.getBottom(), 1.0f);

    // 4 Corner Rack Screws
    auto screw = [&](float sx, float sy)
    {
        g.setColour(juce::Colour(0xff0f1115));
        g.fillEllipse(sx - 4.5f, sy - 4.5f, 9.0f, 9.0f);
        g.setColour(juce::Colour(0xff636b7a));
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
        g.setColour(jewelCol.withAlpha(0.34f));
        g.fillEllipse(jx - 8.0f, jy - 8.0f, 16.0f, 16.0f);
        g.setColour(jewelCol);
        g.fillEllipse(jx - 4.5f, jy - 4.5f, 9.0f, 9.0f);
        g.setColour(juce::Colours::white.withAlpha(0.70f));
        g.fillEllipse(jx - 2.0f, jy - 2.5f, 3.2f, 3.2f);
    }
    else
    {
        g.setColour(juce::Colour(0xff2d313a));
        g.fillEllipse(jx - 4.5f, jy - 4.5f, 9.0f, 9.0f);
    }

    g.setColour(bypassed ? juce::Colour(0xff7f8694) : juce::Colour(0xfff6f1e6));
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(title, static_cast<int>(r.getX() + 28.0f), static_cast<int>(hdr.getY() + 3.0f),
               static_cast<int>(r.getWidth() - 84.0f), 16, juce::Justification::centredLeft, false);

    g.setColour(bypassed ? juce::Colour(0xff5e6470) : juce::Colour(0xffb8c2d0));
    g.setFont(juce::FontOptions(9.5f, juce::Font::plain));
    g.drawText(sub, static_cast<int>(r.getX() + 28.0f), static_cast<int>(hdr.getY() + 18.0f),
               static_cast<int>(r.getWidth() - 84.0f), 14, juce::Justification::centredLeft, false);

    g.setColour(bypassed ? juce::Colour(0xff2c313b) : juce::Colour(0x46ffffff));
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
    g.setFont(juce::FontOptions(19.5f, juce::Font::bold));
    g.drawText("APEX VOCAL SUITE", 24, 12, 215, 22, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xff9fa9ba));
    g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
    g.drawText("ALL-IN-ONE VINTAGE HARDWARE & PRO-EQ", 24, 35, 220, 14, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xffb5becb));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("PRESET", 246, 11, 70, 13, juce::Justification::centredLeft, false);

    // ==================== PERMANENT SYRUP-STYLE BOTTOM MACRO CONSOLE ====================
    const juce::Rectangle<float> macroBar(12.0f, 756.0f, 1416.0f, 114.0f);
    juce::ColourGradient macGrad(juce::Colour(0xff21242d), 0.0f, 756.0f, juce::Colour(0xff12141a), 0.0f, 870.0f, false);
    g.setGradientFill(macGrad);
    g.fillRoundedRectangle(macroBar, 7.0f);
    g.setColour(juce::Colour(0x55d9a441));
    g.drawRoundedRectangle(macroBar, 7.0f, 1.2f);

    g.setColour(juce::Colour(0xfff5c964));
    g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
    g.drawText("SYRUP-STYLE", 28, 774, 175, 20, juce::Justification::centredLeft, false);
    g.drawText("SUPER MACROS", 28, 793, 175, 20, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xff9aa4b4));
    g.setFont(juce::FontOptions(9.5f, juce::Font::plain));
    g.drawText("50% = Hardware Neutral", 28, 814, 175, 14, juce::Justification::centredLeft, false);
}

// ============================================================================
// Editor Construction & Multi-Tab Hardware Layout
// ============================================================================
ApexVocalSuiteEditor::ApexVocalSuiteEditor(ApexVocalSuiteProcessor& p)
    : AudioProcessorEditor(&p), proc(p), canvas(*this), proEqComp(p)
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

    // ==================== HEADER BAR ====================
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem(proc.getProgramName(i), i + 1);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) proc.setCurrentProgram(idx);
    };
    canvas.addAndMakeVisible(presetBox);

    autoAnalyzeBtn.getProperties().set("btnType", "link");
    autoAnalyzeBtn.setClickingTogglesState(false);
    autoAnalyzeBtn.onClick = [this]() { proc.triggerAutoVocalAnalyze(); };
    canvas.addAndMakeVisible(autoAnalyzeBtn);

    canvas.addAndMakeVisible(inMeter);
    canvas.addAndMakeVisible(outMeter);

    inGainKnob.init(canvas, apvts, "in_gain", "INPUT", voxgui::KnobStyle::SilverFluted, "ff42c690");
    outGainKnob.init(canvas, apvts, "out_gain", "OUTPUT", voxgui::KnobStyle::SilverFluted, "ff42c690");
    globalMixKnob.init(canvas, apvts, "global_mix", "DRY/WET", voxgui::KnobStyle::SilverFluted, "ffd9a441");
    inGainKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 42, 18);
    outGainKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 42, 18);
    globalMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);

    ioLinkBtn.getProperties().set("btnType", "link");
    canvas.addAndMakeVisible(ioLinkBtn);
    ioLinkAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "io_link", ioLinkBtn);
    osChoice.init(canvas, apvts, "oversampling", "QUALITY / OS");
    initByp(canvas, globalBypBtn, globalBypAtt, "global_bypass");

    presetBox.setBounds(246, 26, 232, 26);
    autoAnalyzeBtn.setBounds(486, 22, 134, 30);
    inMeter.setBounds(628, 25, 96, 23);
    inGainKnob.setBounds({ 730, 10, 88, 50 });
    ioLinkBtn.setBounds(822, 23, 72, 26);
    osChoice.setBounds({ 900, 14, 138, 40 });
    outGainKnob.setBounds({ 1044, 10, 88, 50 });
    globalMixKnob.setBounds({ 1136, 10, 92, 50 });
    outMeter.setBounds(1234, 25, 92, 23);
    globalBypBtn.setBounds(1332, 21, 86, 30);

    // ==================== 5 SIGNAL-CHAIN NAVIGATION TABS ====================
    static const char* kTabTitles[5] = {
        "1. GATE & PRO-EQ 4",
        "2. PREAMP & DUAL COMPS",
        "3. PULTECS, DE-ESS & AIR",
        "4. DOUBLER, CHORUS & DELAY",
        "5. DUCKING VERB, HALL & LIMIT"
    };
    for (int t = 0; t < 5; ++t)
    {
        auto& b = navTabBtns[static_cast<size_t>(t)];
        b.setButtonText(kTabTitles[t]);
        b.setClickingTogglesState(false);
        b.onClick = [this, t]() { selectTab(t); };
        canvas.addAndMakeVisible(b);
        b.setBounds(12 + t * 284, 70, 278, 38);

        canvas.addAndMakeVisible(pages[static_cast<size_t>(t)]);
        pages[static_cast<size_t>(t)].setBounds(0, 114, kBaseWidth, 636);
    }

    // ==================== PERMANENT MACRO BAR ====================
    static const char* kMacIds[6]    = { "mac_cleanup", "mac_warmth", "mac_comp", "mac_air", "mac_width", "mac_space" };
    static const char* kMacTitles[6] = { "CLEANUP", "WARMTH", "COMP GLUE", "SILK AIR", "CHORUS / WIDTH", "DUCKING SPACE" };
    static const char* kMacCols[6]   = { "ff48c9b0", "fff39c38", "fff5cb42", "ff7dc4ff", "ffc07cff", "ffff6b6b" };

    for (int m = 0; m < 6; ++m)
    {
        macroKnobs[static_cast<size_t>(m)].init(canvas, apvts, kMacIds[m], kMacTitles[m],
                                                voxgui::KnobStyle::PultecVintage, kMacCols[m]);
        macroKnobs[static_cast<size_t>(m)].setBounds({ 226 + m * 196, 764, 176, 98 });
    }

    resetMacrosBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff282e3b));
    resetMacrosBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff5c964));
    resetMacrosBtn.onClick = [this]()
    {
        for (const char* id : { "mac_cleanup", "mac_warmth", "mac_comp", "mac_air", "mac_width", "mac_space" })
            if (auto* param = proc.getAPVTS().getParameter(id))
                param->setValueNotifyingHost(param->convertTo0to1(50.0f));
    };
    canvas.addAndMakeVisible(resetMacrosBtn);
    resetMacrosBtn.setBounds(28, 836, 170, 24);

    // ========================================================================
    // PAGE 0: VOCAL NOISE GATE & GRAPHICAL PRO-EQ 4
    // ========================================================================
    auto& p0 = pages[0];
    p0.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        drawHardwareRackUnit(g, { 12.f, 4.f, 304.f, 626.f },
            "1. STUDIO VOCAL GATE", "BREATH-SAFE HYSTERESIS CLEANER",
            juce::Colour(0xff282e3a), juce::Colour(0xff181c24), juce::Colour(0xff42c690),
            a.getRawParameterValue("gate_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 324.f, 4.f, 1104.f, 626.f },
            "2. PRO-EQ 4 SURGICAL ANALYZER", "REAL-TIME PRE/POST FFT  //  6 DYNAMIC BANDS  //  DRAG NODES & SCROLL Q",
            juce::Colour(0xff232833), juce::Colour(0xff14171f), juce::Colour(0xfff5c964),
            a.getRawParameterValue("eq_bypass")->load() > 0.5f);
    };

    initByp(p0, gateBypBtn, gateBypAtt, "gate_bypass");
    initByp(p0, eqBypBtn, eqBypAtt, "eq_bypass");
    gateBypBtn.setBounds(260, 11, 46, 22);
    eqBypBtn.setBounds(1370, 11, 46, 22);

    gateThreshKnob.init(p0, apvts, "gate_thresh", "THRESHOLD (dB)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    gateRangeKnob.init(p0,  apvts, "gate_range",  "FLOOR RANGE (dB)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    gateAttKnob.init(p0,    apvts, "gate_att",    "ATTACK (ms)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    gateHoldKnob.init(p0,   apvts, "gate_hold",   "HOLD (ms)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    gateRelKnob.init(p0,    apvts, "gate_rel",    "RELEASE (ms)", voxgui::KnobStyle::SilverFluted, "ff42c690");
    p0.addAndMakeVisible(gateMeter);

    gateThreshKnob.setBounds({ 34, 62, 124, 130 });
    gateRangeKnob.setBounds({ 170, 62, 124, 130 });
    gateAttKnob.setBounds({ 34, 226, 124, 130 });
    gateHoldKnob.setBounds({ 170, 226, 124, 130 });
    gateRelKnob.setBounds({ 102, 386, 124, 130 });
    gateMeter.setBounds(34, 560, 260, 28);

    p0.addAndMakeVisible(proEqComp);
    proEqComp.setBounds(330, 42, 1092, 582);

    // ========================================================================
    // PAGE 1: 4-MODEL PREAMP, PRE DE-ESSER, FET 1176 & 6-MODEL SLOW COMP
    // ========================================================================
    auto& p1 = pages[1];
    p1.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        const int preM  = static_cast<int>(a.getRawParameterValue("pre_model")->load());
        const int fetR  = static_cast<int>(a.getRawParameterValue("fet_rev")->load());
        const int slowM = static_cast<int>(a.getRawParameterValue("slow_model")->load());

        static const juce::uint32 kPreTop[4] = { 0xff283546, 0xff3b2b22, 0xff2b3832, 0xff272d3d };
        static const char*        kPreSub[4] = { "1073 CLASS-A IRON", "UA 610 DUAL-TRIODE", "TELEFUNKEN V76 TUBE", "API 512c 2520 OP-AMP" };
        drawHardwareRackUnit(g, { 12.f, 4.f, 236.f, 626.f }, "3. VOCAL PREAMP", kPreSub[std::clamp(preM, 0, 3)],
            juce::Colour(kPreTop[std::clamp(preM, 0, 3)]), juce::Colour(0xff161a21), juce::Colour(0xfff39c38),
            a.getRawParameterValue("pre_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 256.f, 4.f, 208.f, 626.f }, "4. PRE DE-ESSER", "PRE-COMP TAMER",
            juce::Colour(0xff2e323c), juce::Colour(0xff1b1e25), juce::Colour(0xffeab338),
            a.getRawParameterValue("ds1_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 472.f, 4.f, 472.f, 626.f }, "5. FET 1176 FAST COMP",
            fetR == 1 ? "REV A BLUE STRIPE  //  GRITTY PRESENT" : "REV E BLACKFACE LN  //  TIGHT PEAK CATCH",
            juce::Colour(0xff22262d), juce::Colour(0xff12151a), juce::Colour(0xfff5b038),
            a.getRawParameterValue("fet_bypass")->load() > 0.5f, fetR == 1);

        // Dynamic Slow-Compressor Faceplates matching all 6 iconic hardware legends!!
        static const juce::uint32 kSlowTop[6] = {
            0xff212226, // 0: Fairchild 660 Hammer-Tone Black
            0xff484b44, // 1: LA-2A Tube Classic Warm Putty-Gray
            0xff525a66, // 2: LA-2A Silver Brushed Aluminum
            0xff3a3f46, // 3: LA-2A Gray Early 60s Slate
            0xff262930, // 4: UREI LA-3A Solid-State Black/Silver
            0xff1f3758  // 5: Tube-Tech CL 1B Royal Danish Blue!
        };
        static const char* kSlowSub[6] = {
            "FAIRCHILD 660 PUSH-PULL VARI-MU",
            "TELETRONIX LA-2A CLASSIC T4B TUBE",
            "TELETRONIX LA-2A SILVER FAST OPTO",
            "TELETRONIX LA-2A GRAY VELVET OPTO",
            "UREI LA-3A SOLID-STATE AUTOFORMER",
            "TUBE-TECH CL 1B DANISH OPTO-TUBE"
        };
        const int sm = std::clamp(slowM, 0, 5);
        drawHardwareRackUnit(g, { 952.f, 4.f, 476.f, 626.f }, "6. SLOW GLUE LEVELER", kSlowSub[sm],
            juce::Colour(kSlowTop[sm]), juce::Colour(kSlowTop[sm]).darker(0.55f), juce::Colour(0xffe84d3d),
            a.getRawParameterValue("slow_bypass")->load() > 0.5f);
    };

    initByp(p1, preBypBtn, preBypAtt, "pre_bypass");   preBypBtn.setBounds(192, 11, 46, 22);
    initByp(p1, ds1BypBtn, ds1BypAtt, "ds1_bypass");   ds1BypBtn.setBounds(408, 11, 46, 22);
    initByp(p1, fetBypBtn, fetBypAtt, "fet_bypass");   fetBypBtn.setBounds(888, 11, 46, 22);
    initByp(p1, slowBypBtn, slowBypAtt, "slow_bypass");slowBypBtn.setBounds(1372, 11, 46, 22);

    preModelChoice.init(p1, apvts, "pre_model", "PREAMP CIRCUIT");
    preDriveKnob.init(p1, apvts, "pre_drive", "HARMONIC DRIVE", voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    preToneKnob.init(p1,  apvts, "pre_tone",  "TONE / SILK",    voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    preTrimKnob.init(p1,  apvts, "pre_trim",  "OUTPUT TRIM",    voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    p1.addAndMakeVisible(preSatMeter);
    preModelChoice.setBounds({ 28, 56, 204, 42 });
    preDriveKnob.setBounds({ 56, 122, 148, 145 });
    preToneKnob.setBounds({ 24, 304, 102, 118 });
    preTrimKnob.setBounds({ 134, 304, 102, 118 });
    preSatMeter.setBounds(28, 560, 204, 28);

    ds1ListenBtn.getProperties().set("btnType", "solo");
    p1.addAndMakeVisible(ds1ListenBtn);
    ds1ListenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ds1_listen", ds1ListenBtn);
    ds1FreqKnob.init(p1,   apvts, "ds1_freq",   "SIB FREQ (Hz)", voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds1ThreshKnob.init(p1, apvts, "ds1_thresh", "THRESHOLD",     voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds1RangeKnob.init(p1,  apvts, "ds1_range",  "MAX AMOUNT",    voxgui::KnobStyle::SilverFluted, "ffeab338");
    p1.addAndMakeVisible(ds1Meter);
    ds1ListenBtn.setBounds(274, 62, 172, 30);
    ds1FreqKnob.setBounds({ 294, 122, 132, 138 });
    ds1ThreshKnob.setBounds({ 294, 284, 132, 124 });
    ds1RangeKnob.setBounds({ 294, 422, 132, 124 });
    ds1Meter.setBounds(274, 560, 172, 28);

    p1.addAndMakeVisible(fetVuMeter);
    fetRevChoice.init(p1, apvts, "fet_rev", "1176 REVISION");
    fetScChoice.init(p1,  apvts, "fet_schpf", "SIDECHAIN HPF");
    fetInKnob.init(p1,  apvts, "fet_input",   "INPUT (DRIVE)", voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetOutKnob.init(p1, apvts, "fet_output",  "OUTPUT",        voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetMixKnob.init(p1, apvts, "fet_mix",     "PARALLEL MIX",  voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetAttKnob.init(p1, apvts, "fet_attack",  "ATTACK (7=FAST)", voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetRelKnob.init(p1, apvts, "fet_release", "RELEASE (7=FAST)",voxgui::KnobStyle::FetKnurled, "fff5b038");

    fetVuMeter.setBounds(492, 56, 432, 185);
    fetRevChoice.setBounds({ 492, 254, 208, 42 });
    fetScChoice.setBounds({ 716, 254, 208, 42 });
    fetInKnob.setBounds({ 492, 314, 136, 124 });
    fetOutKnob.setBounds({ 640, 314, 136, 124 });
    fetMixKnob.setBounds({ 788, 314, 136, 124 });
    fetAttKnob.setBounds({ 548, 446, 140, 114 });
    fetRelKnob.setBounds({ 728, 446, 140, 114 });

    for (size_t r = 0; r < 5; ++r)
    {
        auto& b = fetRatioBtns[r];
        b.setClickingTogglesState(false);
        b.onClick = [this, r]()
        {
            if (auto* param = proc.getAPVTS().getParameter("fet_ratio"))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(r)));
        };
        p1.addAndMakeVisible(b);
        b.setBounds(496 + static_cast<int>(r) * 86, 574, 78, 30);
    }

    p1.addAndMakeVisible(slowVuMeter);
    slowModelChoice.init(p1, apvts, "slow_model", "SLOW COMPRESSOR HARDWARE (6 MODELS)");
    slowTcChoice.init(p1,    apvts, "slow_tc",    "TIME CONSTANT / OPTO SPEED");
    slowInKnob.init(p1,     apvts, "slow_in",     "INPUT TRIM",     voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowPrKnob.init(p1,     apvts, "slow_pr",     "PEAK REDUCTION", voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowMakeupKnob.init(p1, apvts, "slow_makeup", "MAKE-UP GAIN",   voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowKneeKnob.init(p1,   apvts, "slow_knee",   "COMP / LIMIT",   voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowEmphKnob.init(p1,   apvts, "slow_emph",   "HF EMPHASIS",    voxgui::KnobStyle::BakeliteBlack, "ffff7a59");
    slowMixKnob.init(p1,    apvts, "slow_mix",    "PARALLEL MIX",   voxgui::KnobStyle::BakeliteBlack, "ffff7a59");

    slowVuMeter.setBounds(972, 56, 436, 185);
    slowModelChoice.setBounds({ 972, 254, 232, 42 });
    slowTcChoice.setBounds({ 1212, 254, 196, 42 });
    slowInKnob.setBounds({ 972, 316, 138, 128 });
    slowPrKnob.setBounds({ 1121, 316, 138, 128 });
    slowMakeupKnob.setBounds({ 1270, 316, 138, 128 });
    slowKneeKnob.setBounds({ 972, 464, 138, 128 });
    slowEmphKnob.setBounds({ 1121, 464, 138, 128 });
    slowMixKnob.setBounds({ 1270, 464, 138, 128 });

    // ========================================================================
    // PAGE 2: PULTEC MEQ-5, PULTEC EQP-1A, FINAL DE-ESSER & DOLBY AIR
    // ========================================================================
    auto& p2 = pages[2];
    p2.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        drawHardwareRackUnit(g, { 12.f, 4.f, 380.f, 626.f }, "7. PULTEC MEQ-5", "PASSIVE LC MIDRANGE SCULPTOR",
            juce::Colour(0xff2c3d4f), juce::Colour(0xff1a2530), juce::Colour(0xfff0b243),
            a.getRawParameterValue("meq_bypass")->load() > 0.5f);
        drawHardwareRackUnit(g, { 400.f, 4.f, 468.f, 626.f }, "8. PULTEC EQP-1A", "TUBE PROGRAM EQ  //  LOW TRICK & SILK AIR",
            juce::Colour(0xff2e4052), juce::Colour(0xff1b2733), juce::Colour(0xfff0b243),
            a.getRawParameterValue("eqp_bypass")->load() > 0.5f);
        drawHardwareRackUnit(g, { 876.f, 4.f, 280.f, 626.f }, "9. FINAL DE-ESSER", "POST-PULTEC SHELF / BELL POLISH",
            juce::Colour(0xff2a2e38), juce::Colour(0xff181b22), juce::Colour(0xffeab338),
            a.getRawParameterValue("ds2_bypass")->load() > 0.5f);
        drawHardwareRackUnit(g, { 1164.f, 4.f, 264.f, 626.f }, "10. DOLBY AIR SHIMMER", "UPWARD HIGH-BAND VOCAL SHEEN",
            juce::Colour(0xff383024), juce::Colour(0xff1e1a14), juce::Colour(0xfff7cb59),
            a.getRawParameterValue("air_bypass")->load() > 0.5f);
    };

    initByp(p2, meqBypBtn, meqBypAtt, "meq_bypass"); meqBypBtn.setBounds(336, 11, 46, 22);
    initByp(p2, eqpBypBtn, eqpBypAtt, "eqp_bypass"); eqpBypBtn.setBounds(812, 11, 46, 22);
    initByp(p2, ds2BypBtn, ds2BypAtt, "ds2_bypass"); ds2BypBtn.setBounds(1100, 11, 46, 22);
    initByp(p2, airBypBtn, airBypAtt, "air_bypass"); airBypBtn.setBounds(1372, 11, 46, 22);

    meqLpGain.init(p2, apvts, "meq_lp_gain", "LOW-MID PEAK", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqDipGain.init(p2,apvts, "meq_dip_gain","MIDRANGE DIP", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqHpGain.init(p2, apvts, "meq_hp_gain", "HIGH-MID PEAK",voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqLpFreq.init(p2, apvts, "meq_lp_freq", "PEAK FREQ (200-1k)");
    meqDipFreq.init(p2,apvts, "meq_dip_freq","DIP FREQ (200-7k)");
    meqHpFreq.init(p2, apvts, "meq_hp_freq", "PEAK FREQ (1.5k-5k)");

    meqLpGain.setBounds({ 28, 100, 110, 150 });  meqLpFreq.setBounds({ 28, 300, 110, 44 });
    meqDipGain.setBounds({ 147, 100, 110, 150 }); meqDipFreq.setBounds({ 147, 300, 110, 44 });
    meqHpGain.setBounds({ 266, 100, 110, 150 });  meqHpFreq.setBounds({ 266, 300, 110, 44 });

    eqpLfBoost.init(p2, apvts, "eqp_lf_boost", "LOW BOOST",  voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpLfAtten.init(p2, apvts, "eqp_lf_atten", "LOW ATTEN",  voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHfBoost.init(p2, apvts, "eqp_hf_boost", "HIGH BOOST", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHfBw.init(p2,    apvts, "eqp_hf_bw",    "BANDWIDTH",  voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHaAtten.init(p2, apvts, "eqp_ha_atten", "HIGH ATTEN", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpLfFreq.init(p2,  apvts, "eqp_lf_freq",  "LOW FREQ (20-100)");
    eqpHfFreq.init(p2,  apvts, "eqp_hf_freq",  "AIR FREQ (3k-16k)");
    eqpHaFreq.init(p2,  apvts, "eqp_ha_freq",  "ATTEN SEL (5k-20k)");

    eqpLfBoost.setBounds({ 416, 86, 106, 146 });
    eqpLfAtten.setBounds({ 528, 86, 106, 146 });
    eqpHfBoost.setBounds({ 640, 86, 106, 146 });
    eqpHfBw.setBounds({ 752, 86, 106, 146 });
    eqpLfFreq.setBounds({ 424, 286, 196, 44 });
    eqpHfFreq.setBounds({ 648, 286, 196, 44 });
    eqpHaFreq.setBounds({ 424, 396, 196, 44 });
    eqpHaAtten.setBounds({ 676, 366, 140, 150 });

    ds2ShapeChoice.init(p2, apvts, "ds2_shape", "FILTER MODE");
    ds2ListenBtn.getProperties().set("btnType", "solo");
    p2.addAndMakeVisible(ds2ListenBtn);
    ds2ListenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ds2_listen", ds2ListenBtn);
    ds2FreqKnob.init(p2,   apvts, "ds2_freq",   "AIR SIB FREQ", voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds2ThreshKnob.init(p2, apvts, "ds2_thresh", "THRESHOLD",    voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds2RangeKnob.init(p2,  apvts, "ds2_range",  "MAX RANGE",    voxgui::KnobStyle::SilverFluted, "ffeab338");
    p2.addAndMakeVisible(ds2Meter);

    ds2ShapeChoice.setBounds({ 894, 56, 148, 42 });
    ds2ListenBtn.setBounds(1050, 70, 88, 28);
    ds2FreqKnob.setBounds({ 946, 128, 140, 140 });
    ds2ThreshKnob.setBounds({ 892, 304, 118, 130 });
    ds2RangeKnob.setBounds({ 1022, 304, 118, 130 });
    ds2Meter.setBounds(894, 560, 244, 28);

    airAmtKnob.init(p2,  apvts, "air_amt",  "AIR SHIMMER (%)", voxgui::KnobStyle::PultecVintage, "fff7cb59");
    airFreqKnob.init(p2, apvts, "air_freq", "CORNER FREQ (Hz)",voxgui::KnobStyle::PultecVintage, "fff7cb59");
    airAmtKnob.setBounds({ 1216, 120, 160, 170 });
    airFreqKnob.setBounds({ 1216, 336, 160, 170 });

    // ========================================================================
    // PAGE 3: PARALLEL STUDIO DOUBLER, 4-MODE CHORUS & BPM DUCKING DELAY
    // ========================================================================
    auto& p3 = pages[3];
    p3.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        const int chrM = static_cast<int>(a.getRawParameterValue("chr_mode")->load());
        static const juce::uint32 kChrTop[4] = { 0xff3b2638, 0xff2b2640, 0xff382e24, 0xff213838 };

        drawHardwareRackUnit(g, { 12.f, 4.f, 360.f, 626.f }, "PARALLEL: H3000 DOUBLER", "MICRO-PITCH HAAS VOCAL WIDENER",
            juce::Colour(0xff262e3d), juce::Colour(0xff161b24), juce::Colour(0xff4da3ff),
            a.getRawParameterValue("dbl_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 380.f, 4.f, 496.f, 626.f }, "PARALLEL: VINTAGE CHORUS",
            "JUNO-60 BBD  |  DIMENSION D  |  BOSS CE-1  |  TRI-CHORUS",
            juce::Colour(kChrTop[std::clamp(chrM, 0, 3)]), juce::Colour(0xff161820), juce::Colour(0xffc07cff),
            a.getRawParameterValue("chr_bypass")->load() > 0.5f);

        const juce::String bpmStr = "HOST BPM: " + juce::String(proc.getCurrentHostBpm(), 1) + "  //  AUTO VOCAL DUCKING";
        drawHardwareRackUnit(g, { 884.f, 4.f, 544.f, 626.f }, "PARALLEL: DUCKING ECHO / DELAY", bpmStr,
            juce::Colour(0xff23332c), juce::Colour(0xff141d19), juce::Colour(0xff48c98a),
            a.getRawParameterValue("dly_bypass")->load() > 0.5f);
    };

    initByp(p3, dblBypBtn, dblBypAtt, "dbl_bypass"); dblBypBtn.setBounds(316, 11, 46, 22);
    initByp(p3, chrBypBtn, chrBypAtt, "chr_bypass"); chrBypBtn.setBounds(820, 11, 46, 22);
    initByp(p3, dlyBypBtn, dlyBypAtt, "dly_bypass"); dlyBypBtn.setBounds(1372, 11, 46, 22);

    dblSendKnob.init(p3,   apvts, "dbl_send",   "SEND LEVEL (%)", voxgui::KnobStyle::SilverFluted, "ff4da3ff");
    dblDetuneKnob.init(p3, apvts, "dbl_detune", "MICRO DETUNE",   voxgui::KnobStyle::SilverFluted, "ff4da3ff");
    dblDelayKnob.init(p3,  apvts, "dbl_delay",  "HAAS DELAY (ms)",voxgui::KnobStyle::SilverFluted, "ff4da3ff");
    dblWidthKnob.init(p3,  apvts, "dbl_width",  "STEREO WIDTH",   voxgui::KnobStyle::SilverFluted, "ff4da3ff");
    dblSendKnob.setBounds({ 40, 108, 140, 150 });
    dblDetuneKnob.setBounds({ 204, 108, 140, 150 });
    dblDelayKnob.setBounds({ 40, 316, 140, 150 });
    dblWidthKnob.setBounds({ 204, 316, 140, 150 });

    chrModeChoice.init(p3, apvts, "chr_mode", "VINTAGE CHORUS CIRCUIT (4 MODES)");
    chrSendKnob.init(p3,   apvts, "chr_send",   "SEND LEVEL (%)", voxgui::KnobStyle::PultecVintage, "ffc07cff");
    chrRateKnob.init(p3,   apvts, "chr_rate",   "LFO RATE (Hz)",  voxgui::KnobStyle::PultecVintage, "ffc07cff");
    chrDepthKnob.init(p3,  apvts, "chr_depth",  "DEPTH (%)",      voxgui::KnobStyle::PultecVintage, "ffc07cff");
    chrWarmthKnob.init(p3, apvts, "chr_warmth", "BBD WARMTH",     voxgui::KnobStyle::PultecVintage, "ffc07cff");
    chrWidthKnob.init(p3,  apvts, "chr_width",  "STEREO SPREAD",  voxgui::KnobStyle::PultecVintage, "ffc07cff");

    chrModeChoice.setBounds({ 404, 62, 448, 44 });
    chrSendKnob.setBounds({ 404, 138, 140, 148 });
    chrRateKnob.setBounds({ 558, 138, 140, 148 });
    chrDepthKnob.setBounds({ 712, 138, 140, 148 });
    chrWarmthKnob.setBounds({ 476, 336, 144, 148 });
    chrWidthKnob.setBounds({ 644, 336, 144, 148 });

    dlyModeChoice.init(p3, apvts, "dly_mode", "DELAY CHARACTER");
    dlySyncBtn.getProperties().set("btnType", "link");
    p3.addAndMakeVisible(dlySyncBtn);
    dlySyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dly_sync", dlySyncBtn);
    dlyDivChoice.init(p3, apvts, "dly_div", "BPM SYNC DIVISION");

    dlySendKnob.init(p3, apvts, "dly_send", "SEND LEVEL (%)", voxgui::KnobStyle::BakeliteBlack, "ff48c98a");
    dlyDuckKnob.init(p3, apvts, "dly_duck", "VOCAL DUCKING",  voxgui::KnobStyle::BakeliteBlack, "ffff6b4a");
    dlyFbKnob.init(p3,   apvts, "dly_fb",   "FEEDBACK (%)",   voxgui::KnobStyle::BakeliteBlack, "ff48c98a");
    dlyTimeKnob.init(p3, apvts, "dly_time", "FREE TIME (ms)", voxgui::KnobStyle::BakeliteBlack, "ff48c98a");
    dlyHcutKnob.init(p3, apvts, "dly_hcut", "TAPE HIGH-CUT",  voxgui::KnobStyle::BakeliteBlack, "ff48c98a");
    p3.addAndMakeVisible(dlyDuckMeter);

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
    // PAGE 4: DUCKING PLATE/GATE REVERB, DUCKING HALL & FINAL VOCAL LIMITER
    // ========================================================================
    auto& p4 = pages[4];
    p4.onPaint = [this](juce::Graphics& g)
    {
        auto& a = proc.getAPVTS();
        drawHardwareRackUnit(g, { 12.f, 4.f, 492.f, 626.f }, "PARALLEL: PLATE & GATE REVERB",
            "EMT 140 GOLD PLATE  |  80s NON-LIN GATE  //  AUTO VOCAL DUCKING",
            juce::Colour(0xff352d26), juce::Colour(0xff1c1814), juce::Colour(0xfff5b038),
            a.getRawParameterValue("rev_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 512.f, 4.f, 492.f, 626.f }, "PARALLEL: 224 CONCERT & SHIMMER HALL",
            "LUSH VOCAL BLOOM  |  ABBEY FILTER  //  AUTO VOCAL DUCKING",
            juce::Colour(0xff283444), juce::Colour(0xff171e28), juce::Colour(0xff7dc4ff),
            a.getRawParameterValue("hall_bypass")->load() > 0.5f);

        drawHardwareRackUnit(g, { 1012.f, 4.f, 416.f, 626.f }, "FINAL VOCAL MASTER LIMITER",
            "VELVET TUBE SOFT-CLIP  +  TRUE CEILING BRICKWALL",
            juce::Colour(0xff24262e), juce::Colour(0xff14161b), juce::Colour(0xffe84d3d),
            a.getRawParameterValue("lim_bypass")->load() > 0.5f);
    };

    initByp(p4, revBypBtn,  revBypAtt,  "rev_bypass");  revBypBtn.setBounds(448, 11, 46, 22);
    initByp(p4, hallBypBtn, hallBypAtt, "hall_bypass"); hallBypBtn.setBounds(948, 11, 46, 22);
    initByp(p4, limBypBtn,  limBypAtt,  "lim_bypass");  limBypBtn.setBounds(1372, 11, 46, 22);

    revTypeChoice.init(p4, apvts, "rev_type", "REVERB ARCHITECTURE (PLATE / 80s GATED / CHAMBER)");
    revSendKnob.init(p4,  apvts, "rev_send",  "SEND LEVEL (%)",    voxgui::KnobStyle::PultecVintage, "fff5b038");
    revDuckKnob.init(p4,  apvts, "rev_duck",  "VOCAL DUCKING (%)", voxgui::KnobStyle::PultecVintage, "ffff6b4a");
    revDecayKnob.init(p4, apvts, "rev_decay", "DECAY / GATE HOLD", voxgui::KnobStyle::PultecVintage, "fff5b038");
    revPreKnob.init(p4,   apvts, "rev_pre",   "PRE-DELAY (ms)",    voxgui::KnobStyle::PultecVintage, "fff5b038");
    revDampKnob.init(p4,  apvts, "rev_damp",  "HIGH DAMPING",      voxgui::KnobStyle::PultecVintage, "fff5b038");
    p4.addAndMakeVisible(revDuckMeter);

    revTypeChoice.setBounds({ 34, 60, 448, 44 });
    revSendKnob.setBounds({ 34, 138, 140, 150 });
    revDuckKnob.setBounds({ 188, 138, 140, 150 });
    revDecayKnob.setBounds({ 342, 138, 140, 150 });
    revPreKnob.setBounds({ 104, 326, 144, 150 });
    revDampKnob.setBounds({ 268, 326, 144, 150 });
    revDuckMeter.setBounds(34, 560, 448, 28);

    hallTypeChoice.init(p4, apvts, "hall_type", "HALL ARCHITECTURE (224 LUSH HALL / SHIMMER AIR)");
    hallSendKnob.init(p4, apvts, "hall_send", "SEND LEVEL (%)",    voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    hallDuckKnob.init(p4, apvts, "hall_duck", "VOCAL DUCKING (%)", voxgui::KnobStyle::PultecVintage, "ffff6b4a");
    hallSizeKnob.init(p4, apvts, "hall_size", "HALL SIZE / DECAY", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    hallPreKnob.init(p4,  apvts, "hall_pre",  "PRE-DELAY (ms)",    voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    hallLcutKnob.init(p4, apvts, "hall_lcut", "ABBEY LOW-CUT (Hz)",voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    p4.addAndMakeVisible(hallDuckMeter);

    hallTypeChoice.setBounds({ 534, 60, 448, 44 });
    hallSendKnob.setBounds({ 534, 138, 140, 150 });
    hallDuckKnob.setBounds({ 688, 138, 140, 150 });
    hallSizeKnob.setBounds({ 842, 138, 140, 150 });
    hallPreKnob.setBounds({ 604, 326, 144, 150 });
    hallLcutKnob.setBounds({ 768, 326, 144, 150 });
    hallDuckMeter.setBounds(534, 560, 448, 28);

    p4.addAndMakeVisible(limVuMeter);
    limDriveKnob.init(p4, apvts, "lim_drive", "LIMITER GAIN (dB)", voxgui::KnobStyle::FetKnurled, "ffe84d3d");
    limClipKnob.init(p4,  apvts, "lim_clip",  "VELVET SOFT-CLIP",  voxgui::KnobStyle::FetKnurled, "fff39c38");
    limCeilKnob.init(p4,  apvts, "lim_ceil",  "OUTPUT CEILING",    voxgui::KnobStyle::FetKnurled, "ff48c98a");

    limVuMeter.setBounds(1034, 62, 372, 200);
    limDriveKnob.setBounds({ 1030, 316, 122, 150 });
    limClipKnob.setBounds({ 1159, 316, 122, 150 });
    limCeilKnob.setBounds({ 1288, 316, 122, 150 });

    selectTab(0);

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

void ApexVocalSuiteEditor::selectTab(int tabIndex)
{
    activeTab = std::clamp(tabIndex, 0, 4);
    for (int t = 0; t < 5; ++t)
    {
        navTabBtns[static_cast<size_t>(t)].setToggleState(t == activeTab, juce::dontSendNotification);
        pages[static_cast<size_t>(t)].setVisible(t == activeTab);
    }
    repaint();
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
        autoAnalyzeBtn.setButtonText("LISTENING " + juce::String(pct) + "%");
        autoAnalyzeBtn.setToggleState(true, juce::dontSendNotification);
    }
    else
    {
        autoAnalyzeBtn.setButtonText("AUTO ANALYZE");
        autoAnalyzeBtn.setToggleState(false, juce::dontSendNotification);
    }

    inMeter.setValue(proc.getInputLevelDb());
    outMeter.setValue(proc.getOutputLevelDb());

    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);

    auto& apvts = proc.getAPVTS();

    if (activeTab == 0)
    {
        gateMeter.setValue(proc.getGateAttenDb());
        proEqComp.tickSpectrumAndRepaint();
    }
    else if (activeTab == 1)
    {
        preSatMeter.setValue(proc.getPreampSat());
        ds1Meter.setValue(proc.getDeEsser1GrDb());
        const int fetRev = static_cast<int>(apvts.getRawParameterValue("fet_rev")->load());
        const int rIdx   = static_cast<int>(apvts.getRawParameterValue("fet_ratio")->load());
        fetVuMeter.setBlueStripeAccent(fetRev == 1);
        fetVuMeter.setGainReductionDb(proc.getFet1176GrDb(), apvts.getRawParameterValue("fet_bypass")->load() > 0.5f);
        slowVuMeter.setGainReductionDb(proc.getSlowCompGrDb(), apvts.getRawParameterValue("slow_bypass")->load() > 0.5f);
        for (int r = 0; r < 5; ++r)
            fetRatioBtns[static_cast<size_t>(r)].setToggleState(r == rIdx, juce::dontSendNotification);
        pages[1].repaint();
    }
    else if (activeTab == 2)
    {
        ds2Meter.setValue(proc.getDeEsser2GrDb());
    }
    else if (activeTab == 3)
    {
        dlyDuckMeter.setValue(proc.getDelayDuckDb());
        pages[3].repaint();
    }
    else if (activeTab == 4)
    {
        revDuckMeter.setValue(proc.getReverbDuckDb());
        hallDuckMeter.setValue(proc.getHallDuckDb());
        limVuMeter.setGainReductionDb(proc.getLimiterGrDb(), apvts.getRawParameterValue("lim_bypass")->load() > 0.5f);
    }
}
