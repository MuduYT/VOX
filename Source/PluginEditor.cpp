#include "PluginEditor.h"

// ============================================================================
// Helper Control Initializers
// ============================================================================
void Vox76660AudioProcessorEditor::LabeledKnob::init(
    juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
    const juce::String& paramId, const juce::String& title,
    voxgui::KnobStyle style, const juce::String& accentHex)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 15);
    slider.getProperties().set("knobStyle", static_cast<int>(style));
    slider.getProperties().set("accentHex", accentHex);
    parent.addAndMakeVisible(slider);

    titleLabel.setText(title, juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffd7dce5));
    parent.addAndMakeVisible(titleLabel);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);
}

void Vox76660AudioProcessorEditor::LabeledKnob::setBounds(juce::Rectangle<int> area)
{
    titleLabel.setBounds(area.removeFromTop(14));
    slider.setBounds(area);
}

void Vox76660AudioProcessorEditor::LabeledChoice::init(
    juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
    const juce::String& paramId, const juce::String& title)
{
    if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(paramId)))
    {
        box.addItemList(choiceParam->choices, 1);
    }
    parent.addAndMakeVisible(box);

    if (title.isNotEmpty())
    {
        titleLabel.setText(title, juce::dontSendNotification);
        titleLabel.setJustificationType(juce::Justification::centredLeft);
        titleLabel.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffb8c0cc));
        parent.addAndMakeVisible(titleLabel);
    }

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, paramId, box);
}

void Vox76660AudioProcessorEditor::LabeledChoice::setBounds(juce::Rectangle<int> area)
{
    if (titleLabel.getText().isNotEmpty())
    {
        titleLabel.setBounds(area.removeFromTop(13));
    }
    box.setBounds(area);
}

// ============================================================================
// RackCanvas Hardware Faceplate Renderer
// ============================================================================
void Vox76660AudioProcessorEditor::RackCanvas::drawModulePanel(
    juce::Graphics& g, juce::Rectangle<float> r,
    const juce::String& title, const juce::String& subtitle,
    juce::Colour topCol, juce::Colour botCol,
    juce::Colour jewelCol, bool bypassed, bool blueStripe)
{
    // Drop shadow
    g.setColour(juce::Colour(0x77000000));
    g.fillRoundedRectangle(r.translated(0.0f, 2.5f), 6.0f);

    // Metallic vertical faceplate gradient
    juce::ColourGradient grad(bypassed ? topCol.withMultipliedSaturation(0.25f).darker(0.35f) : topCol,
                              r.getX(), r.getY(),
                              bypassed ? botCol.withMultipliedSaturation(0.25f).darker(0.35f) : botCol,
                              r.getX(), r.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(r, 6.0f);

    // Iconic UAD 1176 Rev A Blue Stripe across top & VU zone!
    if (blueStripe)
    {
        auto stripe = juce::Rectangle<float>(r.getX() + 1.5f, r.getY() + 34.0f, r.getWidth() - 3.0f, 56.0f);
        juce::Colour stripeCol = bypassed ? juce::Colour(0xff263b54) : juce::Colour(0xff1e5aa8);
        g.setColour(stripeCol);
        g.fillRect(stripe);
        g.setColour(juce::Colour(0x44ffffff));
        g.drawHorizontalLine(static_cast<int>(stripe.getY()), stripe.getX(), stripe.getRight());
        g.drawHorizontalLine(static_cast<int>(stripe.getBottom()), stripe.getX(), stripe.getRight());
    }

    // Subtle horizontal brushed-metal lines
    g.setColour(juce::Colour(0x09ffffff));
    for (float y = r.getY() + 6.0f; y < r.getBottom() - 4.0f; y += 4.0f)
        g.drawHorizontalLine(static_cast<int>(y), r.getX() + 3.0f, r.getRight() - 3.0f);

    // Header bar
    auto header = r.withHeight(31.0f);
    g.setColour(juce::Colour(0x5508090c));
    g.fillRoundedRectangle(header, 6.0f);
    g.setColour(juce::Colour(0x28ffffff));
    g.drawLine(r.getX() + 4.0f, header.getBottom(), r.getRight() - 4.0f, header.getBottom(), 1.0f);

    // 4 Rack corner screws
    auto drawScrew = [&](float sx, float sy)
    {
        g.setColour(juce::Colour(0xff101216));
        g.fillEllipse(sx - 4.0f, sy - 4.0f, 8.0f, 8.0f);
        g.setColour(juce::Colour(0xff5b6270));
        g.fillEllipse(sx - 3.0f, sy - 3.0f, 6.0f, 6.0f);
        g.setColour(juce::Colour(0xff1d2026));
        g.drawLine(sx - 2.0f, sy - 1.5f, sx + 2.0f, sy + 1.5f, 1.1f);
    };
    drawScrew(r.getX() + 9.0f, r.getBottom() - 9.0f);
    drawScrew(r.getRight() - 9.0f, r.getBottom() - 9.0f);

    // Illuminated Hardware Jewel Lamp (ON when module is active!)
    const float jx = r.getX() + 14.0f;
    const float jy = header.getCentreY();
    if (!bypassed)
    {
        g.setColour(jewelCol.withAlpha(0.32f));
        g.fillEllipse(jx - 7.5f, jy - 7.5f, 15.0f, 15.0f);
        g.setColour(jewelCol);
        g.fillEllipse(jx - 4.2f, jy - 4.2f, 8.4f, 8.4f);
        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.fillEllipse(jx - 2.0f, jy - 2.5f, 3.0f, 3.0f);
    }
    else
    {
        g.setColour(juce::Colour(0xff2c3038));
        g.fillEllipse(jx - 4.2f, jy - 4.2f, 8.4f, 8.4f);
    }

    // Module Title & Subtitle
    g.setColour(bypassed ? juce::Colour(0xff7d838f) : juce::Colour(0xfff4efe4));
    g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
    g.drawText(title, static_cast<int>(r.getX() + 26.0f), static_cast<int>(header.getY() + 2.0f),
               static_cast<int>(r.getWidth() - 80.0f), 16, juce::Justification::centredLeft, false);

    g.setColour(bypassed ? juce::Colour(0xff5e6470) : juce::Colour(0xffb5becb));
    g.setFont(juce::FontOptions(9.2f, juce::Font::plain));
    g.drawText(subtitle, static_cast<int>(r.getX() + 26.0f), static_cast<int>(header.getY() + 16.0f),
               static_cast<int>(r.getWidth() - 80.0f), 13, juce::Justification::centredLeft, false);

    // Outer metallic bevel
    g.setColour(bypassed ? juce::Colour(0xff2c313b) : juce::Colour(0x44ffffff));
    g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.0f);
}

void Vox76660AudioProcessorEditor::RackCanvas::paint(juce::Graphics& g)
{
    // Dark studio wood/anodized rack background
    juce::ColourGradient bgGrad(juce::Colour(0xff121419), 0.0f, 0.0f,
                                juce::Colour(0xff0b0c10), 0.0f, static_cast<float>(kBaseHeight), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // ==================== TOP STUDIO MASTER BAR ====================
    const juce::Rectangle<float> topBar(12.0f, 8.0f, 1356.0f, 56.0f);
    juce::ColourGradient topGrad(juce::Colour(0xff232832), 0.0f, 8.0f, juce::Colour(0xff161920), 0.0f, 64.0f, false);
    g.setGradientFill(topGrad);
    g.fillRoundedRectangle(topBar, 6.0f);
    g.setColour(juce::Colour(0x38ffffff));
    g.drawRoundedRectangle(topBar, 6.0f, 1.0f);

    // Brand Title Plate
    g.setColour(juce::Colour(0xfff0c05a));
    g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
    g.drawText("VOX 76-660", 26, 13, 185, 22, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xff9aa4b4));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("ALL-IN-ONE VOCAL MIX & MASTER STRIP", 26, 35, 220, 14, juce::Justification::centredLeft, false);

    g.setColour(juce::Colour(0xffadb6c4));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("PRESET", 232, 12, 60, 12, juce::Justification::centredLeft, false);

    // ==================== SIGNAL CHAIN FLOW BAR ====================
    const juce::Rectangle<float> flowBar(12.0f, 67.0f, 1356.0f, 17.0f);
    g.setColour(juce::Colour(0xff14171d));
    g.fillRoundedRectangle(flowBar, 3.0f);

    auto& apvts = proc.getAPVTS();
    const bool bClean = apvts.getRawParameterValue("clean_bypass")->load() > 0.5f;
    const bool bPre   = apvts.getRawParameterValue("pre_bypass")->load() > 0.5f;
    const bool bDs1   = apvts.getRawParameterValue("ds1_bypass")->load() > 0.5f;
    const bool bFet   = apvts.getRawParameterValue("fet_bypass")->load() > 0.5f;
    const bool bFc    = apvts.getRawParameterValue("fc_bypass")->load() > 0.5f;
    const bool bMeq   = apvts.getRawParameterValue("meq_bypass")->load() > 0.5f;
    const bool bEqp   = apvts.getRawParameterValue("eqp_bypass")->load() > 0.5f;
    const bool bDs2   = apvts.getRawParameterValue("ds2_bypass")->load() > 0.5f;
    const bool isBlueStripe = static_cast<int>(apvts.getRawParameterValue("fet_rev")->load()) == 1;
    const bool isTubePre = static_cast<int>(apvts.getRawParameterValue("pre_mode")->load()) == 1;

    struct StagePill { const char* name; bool byp; };
    const StagePill pills[8] = {
        { "1. CLEANUP EQ", bClean },
        { isTubePre ? "2. 610 TUBE PRE" : "2. 1073 PREAMP", bPre },
        { "3. PRE DE-ESSER", bDs1 },
        { isBlueStripe ? "4. FET 1176 (BLUE)" : "4. FET 1176 (LN)", bFet },
        { "5. FAIRCHILD 660", bFc },
        { "6. PULTEC MEQ-5", bMeq },
        { "7. PULTEC EQP-1A", bEqp },
        { "8. FINAL DE-ESSER", bDs2 }
    };

    const float pillStep = 1340.0f / 8.0f;
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    for (int i = 0; i < 8; ++i)
    {
        const float px = 20.0f + i * pillStep;
        g.setColour(pills[i].byp ? juce::Colour(0xff525866) : juce::Colour(0xffe5b85c));
        g.drawText(pills[i].name, static_cast<int>(px), 67, static_cast<int>(pillStep - 14.0f), 17,
                   juce::Justification::centred, false);
        if (i < 7)
        {
            g.setColour(juce::Colour(0xff6b7385));
            g.drawText(">", static_cast<int>(px + pillStep - 14.0f), 67, 14, 17, juce::Justification::centred, false);
        }
    }

    // ==================== ROW 1 HARDWARE UNITS ====================
    // 1. Cleanup EQ
    drawModulePanel(g, { 12.0f, 88.0f, 296.0f, 356.0f },
                    "1. CLEANUP EQ", "24dB LOW-CUT  |  MUD  |  500Hz DYN BOX",
                    juce::Colour(0xff282e38), juce::Colour(0xff1b1f27),
                    juce::Colour(0xff42c690), bClean);

    // Subtle divider between Static & Dynamic 500Hz section
    g.setColour(juce::Colour(0x22ffffff));
    g.drawLine(24.0f, 266.0f, 296.0f, 266.0f, 1.0f);

    // 2. Vocal Preamp (Color shifts subtly between 1073 Mariner Slate & 610 Warm Tube Bronze!)
    drawModulePanel(g, { 316.0f, 88.0f, 228.0f, 356.0f },
                    "2. VOCAL PREAMP", isTubePre ? "UA 610 DUAL-TRIODE TUBE" : "1073 CLASS-A TRANSFORMER",
                    isTubePre ? juce::Colour(0xff382b24) : juce::Colour(0xff273240),
                    isTubePre ? juce::Colour(0xff211915) : juce::Colour(0xff182029),
                    isTubePre ? juce::Colour(0xfff39c38) : juce::Colour(0xff4da3ff), bPre);

    // 3. Pre De-Esser
    drawModulePanel(g, { 552.0f, 88.0f, 224.0f, 356.0f },
                    "3. PRE DE-ESSER", "GENTLE PRE-COMP DE-ESSER",
                    juce::Colour(0xff2e323b), juce::Colour(0xff1d2026),
                    juce::Colour(0xffeab338), bDs1);

    // 4. FET 1176 Limiter (Authentic Blackface vs Blue Stripe!)
    drawModulePanel(g, { 784.0f, 88.0f, 584.0f, 356.0f },
                    "4. FET 1176 LIMITER", isBlueStripe ? "REV A BLUE STRIPE  //  GRITTY FORWARD FET" : "REV E BLACKFACE LN  //  ULTRA-FAST PEAK CATCHER",
                    juce::Colour(0xff22252b), juce::Colour(0xff131519),
                    juce::Colour(0xfff5b038), bFet, isBlueStripe);

    g.setColour(juce::Colour(0xffb5becb));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("RATIO (ALL = BRITISH)", 1024, 384, 330, 13, juce::Justification::centred, false);

    // ==================== ROW 2 HARDWARE UNITS ====================
    // 5. Fairchild 660 Vari-Mu
    drawModulePanel(g, { 12.0f, 452.0f, 448.0f, 356.0f },
                    "5. FAIRCHILD 660", "PUSH-PULL 6386 VARI-MU TUBE LIMITER",
                    juce::Colour(0xff202124), juce::Colour(0xff111214),
                    juce::Colour(0xffe84538), bFc);

    // Classic Fairchild vintage cream inner pinstripe
    g.setColour(juce::Colour(0x28f2e8cf));
    g.drawRoundedRectangle(juce::Rectangle<float>(18.0f, 489.0f, 436.0f, 313.0f), 4.0f, 1.0f);

    // 6. Pultec MEQ-5
    drawModulePanel(g, { 468.0f, 452.0f, 304.0f, 356.0f },
                    "6. PULTEC MEQ-5", "PASSIVE LC MIDRANGE EQUALIZER",
                    juce::Colour(0xff2b3b4b), juce::Colour(0xff1b2631),
                    juce::Colour(0xfff0b243), bMeq);

    // 7. Pultec EQP-1A
    drawModulePanel(g, { 780.0f, 452.0f, 364.0f, 356.0f },
                    "7. PULTEC EQP-1A", "TUBE PROGRAM EQ  //  BODY & SILK AIR",
                    juce::Colour(0xff2d3e50), juce::Colour(0xff1c2733),
                    juce::Colour(0xfff0b243), bEqp);

    // 8. Final Polish De-Esser
    drawModulePanel(g, { 1152.0f, 452.0f, 216.0f, 356.0f },
                    "8. FINAL DE-ESSER", "POST-PULTEC SILK POLISH",
                    juce::Colour(0xff292d36), juce::Colour(0xff191c22),
                    juce::Colour(0xffeab338), bDs2);
}

// ============================================================================
// Editor Constructor & Layout
// ============================================================================
Vox76660AudioProcessorEditor::Vox76660AudioProcessorEditor(Vox76660AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), canvas(p)
{
    setLookAndFeel(&rackLnf);
    addAndMakeVisible(canvas);

    auto& apvts = audioProcessor.getAPVTS();

    auto initBypassBtn = [&](juce::ToggleButton& btn, std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att, const juce::String& id)
    {
        btn.getProperties().set("btnType", "bypass");
        canvas.addAndMakeVisible(btn);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, id, btn);
    };

    // -------------------- MASTER BAR --------------------
    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        presetBox.addItem(audioProcessor.getProgramName(i), i + 1);
    presetBox.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]()
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.setCurrentProgram(idx);
    };
    canvas.addAndMakeVisible(presetBox);

    canvas.addAndMakeVisible(inMeter);
    canvas.addAndMakeVisible(outMeter);

    inGainKnob.init(canvas, apvts, "in_gain", "INPUT", voxgui::KnobStyle::SilverFluted, "ff42c690");
    outGainKnob.init(canvas, apvts, "out_gain", "OUTPUT", voxgui::KnobStyle::SilverFluted, "ff42c690");
    globalMixKnob.init(canvas, apvts, "global_mix", "DRY/WET", voxgui::KnobStyle::SilverFluted, "ffd9a441");
    inGainKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);
    outGainKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);
    globalMixKnob.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 18);

    ioLinkBtn.getProperties().set("btnType", "link");
    canvas.addAndMakeVisible(ioLinkBtn);
    ioLinkAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "io_link", ioLinkBtn);

    oversamplingChoice.init(canvas, apvts, "oversampling", "QUALITY / OS");
    initBypassBtn(globalBypBtn, globalBypAtt, "global_bypass");

    // -------------------- 1. CLEANUP EQ --------------------
    initBypassBtn(cleanBypBtn, cleanBypAtt, "clean_bypass");
    cleanLowCutChoice.init(canvas, apvts, "clean_lowcut", "LOW-CUT (60-120 Hz)");
    cleanMudFreqKnob.init(canvas, apvts, "clean_mud_freq", "MUD FREQ", voxgui::KnobStyle::SilverFluted, "ff42c690");
    cleanMudCutKnob.init(canvas, apvts, "clean_mud_cut", "MUD CUT", voxgui::KnobStyle::SilverFluted, "ff42c690");
    cleanBoxFreqKnob.init(canvas, apvts, "clean_box_freq", "BOX FREQ", voxgui::KnobStyle::SilverFluted, "ff4ecdc4");
    cleanBoxThreshKnob.init(canvas, apvts, "clean_box_thresh", "DYN THRESH", voxgui::KnobStyle::SilverFluted, "ff4ecdc4");
    cleanBoxCutKnob.init(canvas, apvts, "clean_box_cut", "DYN CUT", voxgui::KnobStyle::SilverFluted, "ff4ecdc4");
    canvas.addAndMakeVisible(cleanDynMeter);

    // -------------------- 2. VOCAL PREAMP --------------------
    initBypassBtn(preBypBtn, preBypAtt, "pre_bypass");
    preModeChoice.init(canvas, apvts, "pre_mode", "PREAMP CIRCUIT");
    preDriveKnob.init(canvas, apvts, "pre_drive", "DRIVE", voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    preToneKnob.init(canvas, apvts, "pre_tone", "TONE / SILK", voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    preTrimKnob.init(canvas, apvts, "pre_trim", "OUTPUT TRIM", voxgui::KnobStyle::BakeliteBlack, "fff39c38");
    canvas.addAndMakeVisible(preSatMeter);

    // -------------------- 3. PRE DE-ESSER --------------------
    initBypassBtn(ds1BypBtn, ds1BypAtt, "ds1_bypass");
    ds1ListenBtn.getProperties().set("btnType", "solo");
    canvas.addAndMakeVisible(ds1ListenBtn);
    ds1ListenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ds1_listen", ds1ListenBtn);
    ds1FreqKnob.init(canvas, apvts, "ds1_freq", "SIB FREQ", voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds1ThreshKnob.init(canvas, apvts, "ds1_thresh", "THRESHOLD", voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds1RangeKnob.init(canvas, apvts, "ds1_range", "AMOUNT", voxgui::KnobStyle::SilverFluted, "ffeab338");
    canvas.addAndMakeVisible(ds1GrMeter);

    // -------------------- 4. FET 1176 --------------------
    initBypassBtn(fetBypBtn, fetBypAtt, "fet_bypass");
    canvas.addAndMakeVisible(fetVuMeter);
    fetRevChoice.init(canvas, apvts, "fet_rev", "1176 REVISION");
    fetScHpfChoice.init(canvas, apvts, "fet_schpf", "SIDECHAIN HPF");
    fetInputKnob.init(canvas, apvts, "fet_input", "INPUT (DRIVE)", voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetOutputKnob.init(canvas, apvts, "fet_output", "OUTPUT", voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetMixKnob.init(canvas, apvts, "fet_mix", "FET MIX", voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetAttackKnob.init(canvas, apvts, "fet_attack", "ATTACK (7=FAST)", voxgui::KnobStyle::FetKnurled, "fff5b038");
    fetReleaseKnob.init(canvas, apvts, "fet_release", "RELEASE (7=FAST)", voxgui::KnobStyle::FetKnurled, "fff5b038");

    for (size_t r = 0; r < fetRatioBtns.size(); ++r)
    {
        auto& b = fetRatioBtns[r];
        b.setClickingTogglesState(false);
        b.onClick = [this, r]()
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter("fet_ratio"))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(r)));
        };
        canvas.addAndMakeVisible(b);
    }

    // -------------------- 5. FAIRCHILD 660 --------------------
    initBypassBtn(fcBypBtn, fcBypAtt, "fc_bypass");
    canvas.addAndMakeVisible(fcVuMeter);
    fcTcChoice.init(canvas, apvts, "fc_tc", "TIME CONSTANT (1-6)");
    fcInputKnob.init(canvas, apvts, "fc_input", "INPUT GAIN", voxgui::KnobStyle::BakeliteBlack, "ffe85d35");
    fcThreshKnob.init(canvas, apvts, "fc_thresh", "THRESHOLD", voxgui::KnobStyle::BakeliteBlack, "ffe85d35");
    fcBiasKnob.init(canvas, apvts, "fc_bias", "DC BIAS / KNEE", voxgui::KnobStyle::BakeliteBlack, "ffe85d35");
    fcMakeupKnob.init(canvas, apvts, "fc_makeup", "MAKE-UP", voxgui::KnobStyle::BakeliteBlack, "ffe85d35");

    // -------------------- 6. PULTEC MEQ-5 --------------------
    initBypassBtn(meqBypBtn, meqBypAtt, "meq_bypass");
    meqLpGainKnob.init(canvas, apvts, "meq_lp_gain", "LOW PEAK", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqDipGainKnob.init(canvas, apvts, "meq_dip_gain", "MID DIP", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqHpGainKnob.init(canvas, apvts, "meq_hp_gain", "HIGH PEAK", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    meqLpFreqChoice.init(canvas, apvts, "meq_lp_freq", "PEAK FREQ");
    meqDipFreqChoice.init(canvas, apvts, "meq_dip_freq", "DIP FREQ");
    meqHpFreqChoice.init(canvas, apvts, "meq_hp_freq", "PEAK FREQ");

    // -------------------- 7. PULTEC EQP-1A --------------------
    initBypassBtn(eqpBypBtn, eqpBypAtt, "eqp_bypass");
    eqpLfBoostKnob.init(canvas, apvts, "eqp_lf_boost", "LOW BOOST", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpLfAttenKnob.init(canvas, apvts, "eqp_lf_atten", "LOW ATTEN", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHfBoostKnob.init(canvas, apvts, "eqp_hf_boost", "HIGH BOOST", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHfBwKnob.init(canvas, apvts, "eqp_hf_bw", "BANDWIDTH", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpHaAttenKnob.init(canvas, apvts, "eqp_ha_atten", "HIGH ATTEN", voxgui::KnobStyle::PultecVintage, "ff7dc4ff");
    eqpLfFreqChoice.init(canvas, apvts, "eqp_lf_freq", "LOW FREQ");
    eqpHfFreqChoice.init(canvas, apvts, "eqp_hf_freq", "HIGH FREQ");
    eqpHaFreqChoice.init(canvas, apvts, "eqp_ha_freq", "ATTEN SEL");

    // -------------------- 8. FINAL DE-ESSER --------------------
    initBypassBtn(ds2BypBtn, ds2BypAtt, "ds2_bypass");
    ds2ListenBtn.getProperties().set("btnType", "solo");
    canvas.addAndMakeVisible(ds2ListenBtn);
    ds2ListenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ds2_listen", ds2ListenBtn);
    ds2ShapeChoice.init(canvas, apvts, "ds2_shape", "");
    ds2FreqKnob.init(canvas, apvts, "ds2_freq", "AIR SIB FREQ", voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds2ThreshKnob.init(canvas, apvts, "ds2_thresh", "THRESHOLD", voxgui::KnobStyle::SilverFluted, "ffeab338");
    ds2RangeKnob.init(canvas, apvts, "ds2_range", "MAX RANGE", voxgui::KnobStyle::SilverFluted, "ffeab338");
    canvas.addAndMakeVisible(ds2GrMeter);

    // ==================== FIXED CANVAS COORDINATE LAYOUT ====================
    canvas.setBounds(0, 0, kBaseWidth, kBaseHeight);

    // Master Top Bar (y = 8..64)
    presetBox.setBounds(232, 26, 232, 26);
    inMeter.setBounds(472, 25, 114, 23);
    inGainKnob.setBounds({ 592, 10, 92, 50 });
    ioLinkBtn.setBounds(688, 23, 72, 26);
    oversamplingChoice.setBounds({ 766, 14, 144, 40 });
    outGainKnob.setBounds({ 916, 10, 92, 50 });
    globalMixKnob.setBounds({ 1012, 10, 94, 50 });
    outMeter.setBounds(1112, 25, 116, 23);
    globalBypBtn.setBounds(1236, 21, 118, 30);

    // 1. Cleanup EQ (x = 12, y = 88, w = 296, h = 356)
    cleanBypBtn.setBounds(256, 93, 44, 21);
    cleanLowCutChoice.setBounds({ 26, 125, 268, 37 });
    cleanMudFreqKnob.setBounds({ 46, 170, 96, 88 });
    cleanMudCutKnob.setBounds({ 176, 170, 96, 88 });
    cleanBoxFreqKnob.setBounds({ 20, 274, 88, 92 });
    cleanBoxThreshKnob.setBounds({ 116, 274, 88, 92 });
    cleanBoxCutKnob.setBounds({ 212, 274, 88, 92 });
    cleanDynMeter.setBounds(26, 392, 268, 22);

    // 2. Vocal Preamp (x = 316, y = 88, w = 228, h = 356)
    preBypBtn.setBounds(492, 93, 44, 21);
    preModeChoice.setBounds({ 330, 125, 200, 37 });
    preDriveKnob.setBounds({ 374, 168, 112, 105 });
    preToneKnob.setBounds({ 328, 280, 98, 96 });
    preTrimKnob.setBounds({ 434, 280, 98, 96 });
    preSatMeter.setBounds(330, 392, 200, 22);

    // 3. Pre De-Esser (x = 552, y = 88, w = 224, h = 356)
    ds1BypBtn.setBounds(724, 93, 44, 21);
    ds1ListenBtn.setBounds(568, 128, 192, 26);
    ds1FreqKnob.setBounds({ 610, 164, 108, 104 });
    ds1ThreshKnob.setBounds({ 562, 278, 98, 96 });
    ds1RangeKnob.setBounds({ 668, 278, 98, 96 });
    ds1GrMeter.setBounds(568, 392, 192, 22);

    // 4. FET 1176 Limiter (x = 784, y = 88, w = 584, h = 356)
    fetBypBtn.setBounds(1316, 93, 44, 21);
    fetVuMeter.setBounds(800, 130, 212, 152);
    fetRevChoice.setBounds({ 800, 294, 212, 40 });
    fetScHpfChoice.setBounds({ 800, 344, 212, 40 });

    fetInputKnob.setBounds({ 1026, 128, 104, 104 });
    fetOutputKnob.setBounds({ 1138, 128, 104, 104 });
    fetMixKnob.setBounds({ 1250, 128, 104, 104 });
    fetAttackKnob.setBounds({ 1068, 246, 120, 110 });
    fetReleaseKnob.setBounds({ 1208, 246, 120, 110 });

    for (int r = 0; r < 5; ++r)
        fetRatioBtns[static_cast<size_t>(r)].setBounds(1030 + r * 65, 399, 60, 26);

    // 5. Fairchild 660 (x = 12, y = 452, w = 448, h = 356)
    fcBypBtn.setBounds(408, 457, 44, 21);
    fcVuMeter.setBounds(28, 498, 208, 160);
    fcTcChoice.setBounds({ 28, 680, 208, 42 });
    fcInputKnob.setBounds({ 248, 496, 96, 106 });
    fcThreshKnob.setBounds({ 350, 496, 96, 106 });
    fcBiasKnob.setBounds({ 248, 622, 96, 106 });
    fcMakeupKnob.setBounds({ 350, 622, 96, 106 });

    // 6. Pultec MEQ-5 (x = 468, y = 452, w = 304, h = 356)
    meqBypBtn.setBounds(720, 457, 44, 21);
    meqLpGainKnob.setBounds({ 478, 504, 90, 112 });
    meqDipGainKnob.setBounds({ 575, 504, 90, 112 });
    meqHpGainKnob.setBounds({ 672, 504, 90, 112 });
    meqLpFreqChoice.setBounds({ 480, 646, 86, 42 });
    meqDipFreqChoice.setBounds({ 577, 646, 86, 42 });
    meqHpFreqChoice.setBounds({ 674, 646, 86, 42 });

    // 7. Pultec EQP-1A (x = 780, y = 452, w = 364, h = 356)
    eqpBypBtn.setBounds(1092, 457, 44, 21);
    eqpLfBoostKnob.setBounds({ 790, 498, 84, 106 });
    eqpLfAttenKnob.setBounds({ 878, 498, 84, 106 });
    eqpHfBoostKnob.setBounds({ 966, 498, 84, 106 });
    eqpHfBwKnob.setBounds({ 1054, 498, 84, 106 });

    eqpLfFreqChoice.setBounds({ 792, 636, 118, 42 });
    eqpHfFreqChoice.setBounds({ 920, 636, 118, 42 });
    eqpHaFreqChoice.setBounds({ 792, 704, 118, 42 });
    eqpHaAttenKnob.setBounds({ 1044, 626, 92, 106 });

    // 8. Final Polish De-Esser (x = 1152, y = 452, w = 216, h = 356)
    ds2BypBtn.setBounds(1316, 457, 44, 21);
    ds2ShapeChoice.setBounds({ 1164, 492, 108, 26 });
    ds2ListenBtn.setBounds(1278, 492, 78, 26);
    ds2FreqKnob.setBounds({ 1206, 528, 108, 104 });
    ds2ThreshKnob.setBounds({ 1160, 642, 96, 96 });
    ds2RangeKnob.setBounds({ 1264, 642, 96, 96 });
    ds2GrMeter.setBounds(1164, 756, 192, 22);

    // Resizable window with locked aspect ratio so it fits 1080p, 1440p, and 4K monitors cleanly
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    setResizeLimits(966, 574, 1932, 1148);
    setSize(kBaseWidth, kBaseHeight);

    startTimerHz(30);
}

Vox76660AudioProcessorEditor::~Vox76660AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void Vox76660AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b0c10));
}

void Vox76660AudioProcessorEditor::resized()
{
    const float sx = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    const float sy = static_cast<float>(getHeight()) / static_cast<float>(kBaseHeight);
    const float scale = std::min(sx, sy);
    canvas.setTransform(juce::AffineTransform::scale(scale));
}

void Vox76660AudioProcessorEditor::timerCallback()
{
    auto& apvts = audioProcessor.getAPVTS();

    inMeter.setValue(audioProcessor.getInputLevelDb());
    outMeter.setValue(audioProcessor.getOutputLevelDb());

    cleanDynMeter.setValue(audioProcessor.getCleanupDynCutDb());
    preSatMeter.setValue(audioProcessor.getPreampSat());
    ds1GrMeter.setValue(audioProcessor.getDeEsser1GrDb());
    ds2GrMeter.setValue(audioProcessor.getDeEsser2GrDb());

    const bool fetByp = apvts.getRawParameterValue("fet_bypass")->load() > 0.5f;
    const bool fcByp  = apvts.getRawParameterValue("fc_bypass")->load() > 0.5f;
    const int fetRev  = static_cast<int>(apvts.getRawParameterValue("fet_rev")->load());
    const int preMode = static_cast<int>(apvts.getRawParameterValue("pre_mode")->load());
    const int ratioIdx = static_cast<int>(apvts.getRawParameterValue("fet_ratio")->load());

    fetVuMeter.setBlueStripeAccent(fetRev == 1);
    fetVuMeter.setGainReductionDb(audioProcessor.getFet1176GrDb(), fetByp);
    fcVuMeter.setGainReductionDb(audioProcessor.getFairchild660GrDb(), fcByp);

    for (int r = 0; r < 5; ++r)
        fetRatioBtns[static_cast<size_t>(r)].setToggleState(r == ratioIdx, juce::dontSendNotification);

    if (presetBox.getSelectedId() != audioProcessor.getCurrentProgram() + 1)
        presetBox.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);

    if (fetRev != lastFetRev || preMode != lastPreMode)
    {
        lastFetRev = fetRev;
        lastPreMode = preMode;
        canvas.repaint();
    }
}
