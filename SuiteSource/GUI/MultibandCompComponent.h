#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "../ApexProcessor.h"
#include "../../Source/GUI/RackLookAndFeel.h"

namespace apexgui
{

// Interactive 4-Band Phase-Compensated Multiband Compressor + Vocal OTT Display
// Inspired by FabFilter Pro-MB, Waves C6 & OTT:
// - Draggable Linkwitz-Riley 24dB/oct Crossover Lines (X1, X2, X3) + Draggable Per-Band Threshold Handles
// - Real-Time Vocal FFT Spectrum + Live Animated Downward GR & Upward Boost Band Curves
// - One-Click OTT Vocal Mode, Auto-Learn Thresholds, Phase-Exact Delta Listen, Per-Band Solo/Bypass & Style Presets
class MultibandCompComponent : public juce::Component
{
public:
    explicit MultibandCompComponent(ApexVocalSuiteProcessor& p)
        : proc(p),
          fft(apexdsp::SpectrumAnalyzerFIFO::kFftOrder),
          hannWindow(apexdsp::SpectrumAnalyzerFIFO::kFftSize, juce::dsp::WindowingFunction<float>::hann)
    {
        smoothedSpecDb.fill(-90.0f);
        auto& apvts = proc.getAPVTS();

        // Top Helper & OTT Bar
        stylePresetBox.setTextWhenNothingSelected("Quick Multiband Style...");
        stylePresetBox.addItemList({
            "Style: Vocal Tonal Balance",
            "Style: De-Boom & Presence Lock",
            "Style: OTT Pop Vocal Sheen (28%)",
            "Style: OTT Hyper-Pop Crisp (60%)",
            "Style: Intimate Upward Breath",
            "Style: Rock / Dense Vocal Control",
            "Style: Broadcast / Voiceover Stability",
            "Style: Flat / Neutral"
        }, 1);
        stylePresetBox.setSelectedId(1, juce::dontSendNotification);
        stylePresetBox.onChange = [this]()
        {
            const int id = stylePresetBox.getSelectedId();
            if (id > 0) proc.applyMultibandStylePreset(id - 1);
        };
        addAndMakeVisible(stylePresetBox);

        ottBtn.getProperties().set("btnType", "ott");
        ottBtn.setTooltip("Engages 4-Band Upward + Downward Vocal OTT Curve (scaled by Depth % & Time %)");
        addAndMakeVisible(ottBtn);
        ottAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "mb_ott", ottBtn);

        learnBtn.getProperties().set("btnType", "link");
        learnBtn.setClickingTogglesState(false);
        learnBtn.setTooltip("Listens for ~3 seconds and calibrates all 4 band thresholds to your vocal");
        learnBtn.onClick = [this]() { proc.triggerMultibandLearn(); };
        addAndMakeVisible(learnBtn);

        deltaBtn.getProperties().set("btnType", "solo");
        deltaBtn.setTooltip("Audition ONLY the dynamic difference (Wet - Dry) to tune crossovers & timing");
        addAndMakeVisible(deltaBtn);
        deltaAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "mb_delta", deltaBtn);

        autoMkBtn.getProperties().set("btnType", "link");
        addAndMakeVisible(autoMkBtn);
        autoMkAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "mb_automk", autoMkBtn);

        // Band selector pills 1..4
        static const char* kBandNames[4] = { "1. LOW CHEST", "2. LOW-MID", "3. PRESENCE", "4. HIGH AIR" };
        for (int b = 0; b < 4; ++b)
        {
            auto& btn = bandSelBtns[static_cast<size_t>(b)];
            btn.setButtonText(kBandNames[b]);
            btn.setClickingTogglesState(false);
            btn.onClick = [this, b]() { selectBand(b); };
            addAndMakeVisible(btn);
        }

        bandEnBtn.getProperties().set("btnType", "link");
        bandSoloBtn.getProperties().set("btnType", "solo");
        addAndMakeVisible(bandEnBtn);
        addAndMakeVisible(bandSoloBtn);

        initKnob(bThreshKnob, bThreshLbl, "THRESH (dB)", "fff7cb59");
        initKnob(bRatioKnob,  bRatioLbl,  "RATIO",       "fff7cb59");
        initKnob(bRangeKnob,  bRangeLbl,  "MAX RANGE",   "fff7cb59");
        initKnob(bUpKnob,     bUpLbl,     "UPWARD (%)",  "ff42d4f5");
        initKnob(bAttKnob,    bAttLbl,    "ATTACK (ms)", "fff7cb59");
        initKnob(bRelKnob,    bRelLbl,    "RELEASE (ms)","fff7cb59");
        initKnob(bGainKnob,   bGainLbl,   "BAND TRIM",   "fff7cb59");

        // Global Multiband / OTT Macro Knobs
        initKnob(depthKnob, depthLbl, "DEPTH / OTT %", "ff42d4f5");
        initKnob(timeKnob,  timeLbl,  "TIME %",        "ff42d4f5");
        initKnob(linkKnob,  linkLbl,  "STEREO LINK",   "ff48c98a");
        initKnob(outKnob,   outLbl,   "OUTPUT dB",     "fff5c964");
        initKnob(mixKnob,   mixLbl,   "MIX %",         "fff5c964");

        auto attachWithDefault = [&](std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                                     const juce::String& id, juce::Slider& s)
        {
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s);
            if (auto* rp = apvts.getParameter(id))
                s.setDoubleClickReturnValue(true, static_cast<double>(rp->convertFrom0to1(rp->getDefaultValue())));
        };
        attachWithDefault(depthAtt, "mb_depth", depthKnob);
        attachWithDefault(timeAtt,  "mb_time",  timeKnob);
        attachWithDefault(linkAtt,  "mb_link",  linkKnob);
        attachWithDefault(outAtt,   "mb_out",   outKnob);
        attachWithDefault(mixAtt,   "mb_mix",   mixKnob);

        selectBand(2); // Default select Vocal Presence band
    }

    ~MultibandCompComponent() override
    {
        endActiveDrag();
    }

    void tickAndRepaint()
    {
        proc.pollAndApplyMultibandLearn();

        if (proc.isMultibandLearning())
        {
            const int pct = static_cast<int>(std::round(proc.getMultibandLearnProgress() * 100.0f));
            learnBtn.setButtonText("LEARNING " + juce::String(pct) + "%");
            learnBtn.setToggleState(true, juce::dontSendNotification);
        }
        else
        {
            learnBtn.setButtonText("AUTO LEARN");
            learnBtn.setToggleState(false, juce::dontSendNotification);
        }

        const int styleIdx = proc.getLastMultibandStylePreset();
        const int targetId = (styleIdx >= 0) ? (styleIdx + 1) : 0;
        if (stylePresetBox.getSelectedId() != targetId)
            stylePresetBox.setSelectedId(targetId, juce::dontSendNotification);

        pullSpectrum();
        static const char* kShortBandNames[4] = { "1. LOW", "2. L-MID", "3. PRES", "4. AIR" };
        for (int b = 0; b < 4; ++b)
        {
            bandSelBtns[static_cast<size_t>(b)].setToggleState(b == selectedBand, juce::dontSendNotification);
            const float gDb = proc.getMbBandGainDb(b);
            const int tenth = juce::roundToInt(gDb * 10.0f);
            if (lastBandGainTenths[static_cast<size_t>(b)] != tenth)
            {
                lastBandGainTenths[static_cast<size_t>(b)] = tenth;
                const juce::String sign = (tenth > 0) ? "+" : "";
                bandSelBtns[static_cast<size_t>(b)].setButtonText(
                    juce::String(kShortBandNames[b]) + " " + sign + juce::String(tenth * 0.1f, 1) + "dB");
            }
        }

        repaint(getLocalBounds().withBottom(static_cast<int>(graphArea.getBottom()) + 6));
    }

    void selectBand(int b)
    {
        selectedBand = std::clamp(b, 0, 3);
        auto& apvts = proc.getAPVTS();
        const juce::String pre = "mb" + juce::String(selectedBand) + "_";

        bEnAtt.reset(); bSoloAtt.reset();
        bThrAtt.reset(); bRatAtt.reset(); bRngAtt.reset(); bUpAtt.reset();
        bAttAtt.reset(); bRelAtt.reset(); bGainAtt.reset();

        bEnAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, pre + "en", bandEnBtn);
        bSoloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, pre + "solo", bandSoloBtn);
        auto bindK = [&](std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                         const juce::String& id, juce::Slider& s)
        {
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s);
            if (auto* rp = apvts.getParameter(id))
                s.setDoubleClickReturnValue(true, static_cast<double>(rp->convertFrom0to1(rp->getDefaultValue())));
        };
        bindK(bThrAtt,  pre + "thresh", bThreshKnob);
        bindK(bRatAtt,  pre + "ratio",  bRatioKnob);
        bindK(bRngAtt,  pre + "range",  bRangeKnob);
        bindK(bUpAtt,   pre + "up",     bUpKnob);
        bindK(bAttAtt,  pre + "att",    bAttKnob);
        bindK(bRelAtt,  pre + "rel",    bRelKnob);
        bindK(bGainAtt, pre + "gain",   bGainKnob);

        const juce::String hex = getBandColour(selectedBand).toDisplayString(true);
        for (auto* s : { &bThreshKnob, &bRatioKnob, &bRangeKnob, &bAttKnob, &bRelKnob, &bGainKnob })
            s->getProperties().set("accentHex", hex);

        repaint();
    }

    void resized() override
    {
        auto b = getLocalBounds().reduced(14, 8);

        // Top toolbar
        auto topBar = b.removeFromTop(30);
        topBar.removeFromLeft(280); // Title area
        stylePresetBox.setBounds(topBar.removeFromLeft(238).reduced(2, 1));
        topBar.removeFromLeft(8);
        ottBtn.setBounds(topBar.removeFromLeft(132).reduced(2, 1));
        learnBtn.setBounds(topBar.removeFromLeft(128).reduced(2, 1));
        deltaBtn.setBounds(topBar.removeFromLeft(124).reduced(2, 1));
        autoMkBtn.setBounds(topBar.removeFromLeft(128).reduced(2, 1));

        b.removeFromTop(8);
        auto botArea = b.removeFromBottom(148);
        b.removeFromBottom(8);
        graphArea = b.toFloat();

        // Bottom Left: Selected Band Controls (width ~860)
        auto bandPanel = botArea.removeFromLeft(872);
        auto selRow = bandPanel.removeFromTop(28);
        for (int i = 0; i < 4; ++i)
            bandSelBtns[static_cast<size_t>(i)].setBounds(selRow.removeFromLeft(142).reduced(2, 1));
        selRow.removeFromLeft(10);
        bandEnBtn.setBounds(selRow.removeFromLeft(138).reduced(2, 1));
        bandSoloBtn.setBounds(selRow.removeFromLeft(124).reduced(2, 1));

        bandPanel.removeFromTop(6);
        const int bKnobW = bandPanel.getWidth() / 7;
        auto placeKnob = [](juce::Rectangle<int>& row, int w, juce::Slider& s, juce::Label& l)
        {
            auto c = row.removeFromLeft(w).reduced(3, 0);
            l.setBounds(c.removeFromTop(15));
            s.setBounds(c);
        };
        placeKnob(bandPanel, bKnobW, bThreshKnob, bThreshLbl);
        placeKnob(bandPanel, bKnobW, bRatioKnob,  bRatioLbl);
        placeKnob(bandPanel, bKnobW, bRangeKnob,  bRangeLbl);
        placeKnob(bandPanel, bKnobW, bUpKnob,     bUpLbl);
        placeKnob(bandPanel, bKnobW, bAttKnob,    bAttLbl);
        placeKnob(bandPanel, bKnobW, bRelKnob,    bRelLbl);
        placeKnob(bandPanel, bKnobW, bGainKnob,   bGainLbl);

        // Bottom Right: Master Multiband / OTT Controls
        botArea.removeFromLeft(18);
        botArea.removeFromTop(26); // Leave room for section header
        const int gKnobW = botArea.getWidth() / 5;
        placeKnob(botArea, gKnobW, depthKnob, depthLbl);
        placeKnob(botArea, gKnobW, timeKnob,  timeLbl);
        placeKnob(botArea, gKnobW, linkKnob,  linkLbl);
        placeKnob(botArea, gKnobW, outKnob,   outLbl);
        placeKnob(botArea, gKnobW, mixKnob,   mixLbl);
    }

    void paint(juce::Graphics& g) override
    {
        const bool ottOn = proc.getAPVTS().getRawParameterValue("mb_ott")->load() > 0.5f;
        const int effDepth = juce::roundToInt(proc.buildCurrentMultibandParams(
            [&]() {
                const float v = proc.getAPVTS().getRawParameterValue("mac_comp")->load();
                return (v <= 50.f) ? (v / 50.f) : (1.f + ((v - 50.f) / 50.f) * 0.80f);
            }()).depth * 100.0f);

        g.setColour(ottOn ? juce::Colour(0xff42d4f5) : juce::Colour(0xfff5c964));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(ottOn ? ("APEX-MB 4 // OTT ON (" + juce::String(effDepth) + "%)")
                         : ("APEX-MB 4 // MULTIBAND (" + juce::String(effDepth) + "%)"),
                   18, 10, 275, 26, juce::Justification::centredLeft, false);

        // Live 4-Band Gain Summary Pill in top-right toolbar
        {
            juce::String sumTxt = "LIVE dB: ";
            for (int b = 0; b < 4; ++b)
            {
                const float gDb = proc.getMbBandGainDb(b);
                sumTxt += "B" + juce::String(b + 1) + (gDb >= 0.05f ? " +" : " ") + juce::String(gDb, 1) + (b < 3 ? " | " : "");
            }
            juce::Rectangle<float> pill(1058.f, 10.f, 326.f, 24.f);
            g.setColour(juce::Colour(0xff0d131c));
            g.fillRoundedRectangle(pill, 4.0f);
            g.setColour(ottOn ? juce::Colour(0x6642d4f5) : juce::Colour(0x44f5c964));
            g.drawRoundedRectangle(pill, 4.0f, 1.0f);
            g.setColour(juce::Colour(0xffd6e0ee));
            g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
            g.drawText(sumTxt, pill.toNearestInt(), juce::Justification::centred, false);
        }

        // Divider & Master section label in bottom right
        const float masterX = 898.0f;
        const float masterY = static_cast<float>(getHeight() - 156);
        g.setColour(juce::Colour(0x28ffffff));
        g.drawVerticalLine(static_cast<int>(masterX - 8.0f), masterY + 4.0f, static_cast<float>(getHeight() - 12));
        g.setColour(ottOn ? juce::Colour(0xff42d4f5) : juce::Colour(0xfff5c964));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("GLOBAL MULTIBAND & OTT MACROS", static_cast<int>(masterX), static_cast<int>(masterY + 2), 360, 20,
                   juce::Justification::centredLeft, false);

        if (graphArea.getWidth() < 60.0f || graphArea.getHeight() < 60.0f)
            return;

        // Obsidian Analyzer Screen
        g.setColour(juce::Colour(0xff080b10));
        g.fillRoundedRectangle(graphArea, 6.0f);

        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(graphArea.toNearestInt());

        // Frequency grid
        static constexpr float kGridF[] = { 30.f, 60.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f };
        static const char*     kGridL[] = { "30", "60", "100", "200", "500", "1k",   "2k",   "5k",   "10k" };
        g.setFont(juce::FontOptions(9.0f, juce::Font::plain));
        for (size_t i = 0; i < std::size(kGridF); ++i)
        {
            const float gx = freqToX(kGridF[i]);
            g.setColour(juce::Colour(0x1affffff));
            g.drawVerticalLine(static_cast<int>(gx), graphArea.getY(), graphArea.getBottom());
            g.setColour(juce::Colour(0x77a8b2c4));
            g.drawText(kGridL[i], static_cast<int>(gx - 15.f), static_cast<int>(graphArea.getBottom() - 14.f),
                       30, 12, juce::Justification::centred, false);
        }

        // Gain grid (+12, +6, 0, -6, -12, -18 dB)
        const float zeroY = gainToY(0.0f);
        for (int db : { 12, 6, 0, -6, -12 })
        {
            const float gy = gainToY(static_cast<float>(db));
            g.setColour(db == 0 ? juce::Colour(0x55ffffff) : juce::Colour(0x18ffffff));
            g.drawHorizontalLine(static_cast<int>(gy), graphArea.getX(), graphArea.getRight());
            g.setColour(juce::Colour(0x77a8b2c4));
            g.drawText((db > 0 ? "+" : "") + juce::String(db) + " dB",
                       static_cast<int>(graphArea.getX() + 5.f), static_cast<int>(gy - 11.f), 42, 11,
                       juce::Justification::centredLeft, false);
        }

        // Real-time Vocal FFT Spectrum behind Multiband curves
        drawSpectrum(g);

        const auto mbP = proc.buildCurrentMultibandParams(1.0f);
        const float xBounds[5] = {
            graphArea.getX(),
            freqToX(mbP.xoverHz[0]),
            freqToX(mbP.xoverHz[1]),
            freqToX(mbP.xoverHz[2]),
            graphArea.getRight()
        };

        static const char* kZoneTitles[4] = { "LOW (SUB/CHEST)", "LOW-MID (BODY)", "HIGH-MID (PRESENCE)", "HIGH (SILK AIR)" };

        // Draw each of the 4 Bands: Active highlight, Threshold handle, Upward/Downward Gain Bar & Live Envelope!
        for (int b = 0; b < 4; ++b)
        {
            const float x1 = xBounds[b];
            const float x2 = xBounds[b + 1];
            const float bw = std::max(10.0f, x2 - x1);
            const float cx = 0.5f * (x1 + x2);
            const auto& bp = mbP.bands[static_cast<size_t>(b)];
            const juce::Colour col = getBandColour(b);
            const bool isSel = (b == selectedBand);

            if (isSel)
            {
                g.setColour(col.withAlpha(0.08f));
                g.fillRect(x1, graphArea.getY(), bw, graphArea.getHeight());
            }

            // Top band header badge
            g.setColour(bp.enabled ? col.withAlpha(0.90f) : juce::Colour(0xff6b7280));
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(kZoneTitles[b], static_cast<int>(x1 + 6.f), static_cast<int>(graphArea.getY() + 4.f),
                       static_cast<int>(bw - 12.f), 14, juce::Justification::centred, false);

            // Live Dynamic Gain Offset (negative = downward GR, positive = upward OTT lift!)
            const float liveGainDb = bp.enabled ? proc.getMbBandGainDb(b) : 0.0f;
            const float liveY = gainToY(liveGainDb + bp.makeupDb);

            // Smooth Pro-MB style plateau fill between 0 dB and live band gain
            juce::Path bandFill;
            const float edgeInset = std::min(16.0f, bw * 0.16f);
            bandFill.startNewSubPath(x1, zeroY);
            bandFill.cubicTo(x1 + edgeInset * 0.5f, zeroY, x1 + edgeInset * 0.5f, liveY, x1 + edgeInset, liveY);
            bandFill.lineTo(x2 - edgeInset, liveY);
            bandFill.cubicTo(x2 - edgeInset * 0.5f, liveY, x2 - edgeInset * 0.5f, zeroY, x2, zeroY);

            g.setColour((liveGainDb >= 0.0f ? juce::Colour(0xff42d4f5) : col).withAlpha(bp.enabled ? 0.28f : 0.06f));
            juce::Path closedFill = bandFill;
            closedFill.closeSubPath();
            g.fillPath(closedFill);

            g.setColour(bp.enabled ? col.brighter(0.2f) : juce::Colour(0xff555c68));
            g.strokePath(bandFill, juce::PathStrokeType(isSel ? 2.6f : 1.9f));

            // Threshold Horizontal Handle Line (mapped from -54..0 dB into lower-to-upper screen)
            const float thrY = threshToY(bp.threshDb);
            g.setColour(col.withAlpha(isSel ? 0.85f : 0.48f));
            const float hHalf = std::min(46.0f, bw * 0.34f);
            g.drawLine(cx - hHalf, thrY, cx + hHalf, thrY, isSel ? 2.2f : 1.4f);

            // Draggable Threshold Node
            g.setColour(bp.enabled ? col : juce::Colour(0xff4c5360));
            g.fillRoundedRectangle(cx - 24.0f, thrY - 8.0f, 48.0f, 16.0f, 4.0f);
            g.setColour(juce::Colour(0xff0b0d12));
            g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
            g.drawText(juce::String(bp.threshDb, 1), static_cast<int>(cx - 24.f), static_cast<int>(thrY - 8.f),
                       48, 16, juce::Justification::centred, false);

            // Live Band Level vertical mini-bar & live Gain readout pill
            const float lvlDb = proc.getMbBandLevelDb(b);
            const float lvlY  = threshToY(lvlDb);
            g.setColour(col.withAlpha(0.45f));
            g.fillRect(cx - 3.0f, lvlY, 6.0f, std::max(0.0f, graphArea.getBottom() - 18.0f - lvlY));

            const juce::String dynTxt = !bp.enabled ? "BYP"
                : ((liveGainDb >= 0.0f ? "+" : "") + juce::String(liveGainDb, 1) + " dB");
            juce::Rectangle<float> dynPill(cx - 30.0f, graphArea.getY() + 22.0f, 60.0f, 16.0f);
            g.setColour(juce::Colour(0xcc10141c));
            g.fillRoundedRectangle(dynPill, 3.0f);
            g.setColour(liveGainDb > 0.15f ? juce::Colour(0xff42d4f5) : col);
            g.drawText(dynTxt, dynPill.toNearestInt(), juce::Justification::centred, false);
        }

        // Draw 3 Draggable Crossover Lines (X1, X2, X3)
        for (int x = 0; x < 3; ++x)
        {
            const float px = xBounds[x + 1];
            const bool activeX = (draggingXover == x);
            g.setColour(activeX ? juce::Colour(0xffffdf7e) : juce::Colour(0xbbdce4f2));
            g.drawLine(px, graphArea.getY(), px, graphArea.getBottom(), activeX ? 2.4f : 1.5f);

            const float hz = mbP.xoverHz[static_cast<size_t>(x)];
            const juce::String hzStr = (hz >= 1000.0f) ? (juce::String(hz * 0.001f, 2) + "k") : (juce::String(static_cast<int>(hz)) + "Hz");
            juce::Rectangle<float> tag(px - 26.0f, graphArea.getBottom() - 34.0f, 52.0f, 16.0f);
            g.setColour(juce::Colour(0xee161b24));
            g.fillRoundedRectangle(tag, 3.0f);
            g.setColour(juce::Colour(0xfff5c964));
            g.drawRoundedRectangle(tag, 3.0f, 1.0f);
            g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
            g.drawText(hzStr, tag.toNearestInt(), juce::Justification::centred, false);
        }

        g.setColour(ottOn ? juce::Colour(0x6642d4f5) : juce::Colour(0x44d9a441));
        g.drawRoundedRectangle(graphArea.reduced(0.5f), 6.0f, 1.3f);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        endActiveDrag();
        if (!graphArea.contains(e.position))
            return;

        auto& apvts = proc.getAPVTS();
        const auto mbP = proc.buildCurrentMultibandParams(1.0f);

        // 1. Check Crossover Line Hit
        for (int x = 0; x < 3; ++x)
        {
            const float px = freqToX(mbP.xoverHz[static_cast<size_t>(x)]);
            if (std::abs(e.position.x - px) < 9.0f)
            {
                draggingXover = x;
                activeDragParam = apvts.getParameter("mb_x" + juce::String(x));
                if (activeDragParam != nullptr) activeDragParam->beginChangeGesture();
                return;
            }
        }

        // 2. Determine which Band column was clicked
        const float xBounds[5] = {
            graphArea.getX(), freqToX(mbP.xoverHz[0]), freqToX(mbP.xoverHz[1]), freqToX(mbP.xoverHz[2]), graphArea.getRight()
        };
        for (int b = 0; b < 4; ++b)
        {
            if (e.position.x >= xBounds[b] && e.position.x <= xBounds[b + 1])
            {
                selectBand(b);
                if (e.getNumberOfClicks() >= 2)
                {
                    if (auto* enP = apvts.getParameter("mb" + juce::String(b) + "_en"))
                    {
                        const bool cur = apvts.getRawParameterValue("mb" + juce::String(b) + "_en")->load() > 0.5f;
                        enP->beginChangeGesture();
                        enP->setValueNotifyingHost(cur ? 0.0f : 1.0f);
                        enP->endChangeGesture();
                    }
                    return;
                }
                draggingThreshBand = b;
                activeDragParam = apvts.getParameter("mb" + juce::String(b) + "_thresh");
                if (activeDragParam != nullptr) activeDragParam->beginChangeGesture();
                return;
            }
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (activeDragParam == nullptr)
            return;

        if (draggingXover >= 0)
        {
            float f = static_cast<float>(xToFreq(e.position.x));
            auto& a = proc.getAPVTS();
            if (draggingXover == 0) f = std::clamp(f, 40.0f, std::min(600.0f, a.getRawParameterValue("mb_x1")->load() / 1.55f));
            if (draggingXover == 1) f = std::clamp(f, a.getRawParameterValue("mb_x0")->load() * 1.55f, a.getRawParameterValue("mb_x2")->load() / 1.55f);
            if (draggingXover == 2) f = std::clamp(f, std::max(1500.0f, a.getRawParameterValue("mb_x1")->load() * 1.55f), 16000.0f);
            activeDragParam->setValueNotifyingHost(activeDragParam->convertTo0to1(f));
        }
        else if (draggingThreshBand >= 0)
        {
            const float thrDb = yToThresh(e.position.y);
            activeDragParam->setValueNotifyingHost(activeDragParam->convertTo0to1(thrDb));
        }
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        endActiveDrag();
    }

private:
    void endActiveDrag()
    {
        if (activeDragParam != nullptr)
        {
            activeDragParam->endChangeGesture();
            activeDragParam = nullptr;
        }
        draggingXover = -1;
        draggingThreshBand = -1;
    }

    static juce::Colour getBandColour(int b) noexcept
    {
        static const juce::uint32 kCols[4] = { 0xffe5534b, 0xfff39c38, 0xff48c98a, 0xff4aa8ff };
        return juce::Colour(kCols[std::clamp(b, 0, 3)]);
    }

    void initKnob(juce::Slider& s, juce::Label& l, const juce::String& title, const juce::String& hex)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 15);
        s.getProperties().set("knobStyle", static_cast<int>(voxgui::KnobStyle::SilverFluted));
        s.getProperties().set("accentHex", hex);
        addAndMakeVisible(s);

        l.setText(title, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::Font(juce::FontOptions(9.6f, juce::Font::bold)));
        l.setColour(juce::Label::textColourId, juce::Colour(0xffcfd6e3));
        addAndMakeVisible(l);
    }

    float freqToX(double fHz) const noexcept
    {
        const double norm = std::log10(std::clamp(fHz, 20.0, 20000.0) / 20.0) / 3.0;
        return graphArea.getX() + static_cast<float>(norm) * graphArea.getWidth();
    }

    double xToFreq(float px) const noexcept
    {
        const double norm = std::clamp((px - graphArea.getX()) / std::max(1.0f, graphArea.getWidth()), 0.0f, 1.0f);
        return 20.0 * std::pow(10.0, norm * 3.0);
    }

    float gainToY(float db) const noexcept
    {
        const float norm = (16.0f - std::clamp(db, -18.0f, 16.0f)) / 34.0f;
        return graphArea.getY() + norm * graphArea.getHeight();
    }

    float threshToY(float thrDb) const noexcept
    {
        const float norm = (0.0f - std::clamp(thrDb, -54.0f, 0.0f)) / 54.0f;
        return graphArea.getY() + 34.0f + norm * (graphArea.getHeight() - 56.0f);
    }

    float yToThresh(float py) const noexcept
    {
        const float norm = std::clamp((py - (graphArea.getY() + 34.0f)) / std::max(1.0f, graphArea.getHeight() - 56.0f), 0.0f, 1.0f);
        return -norm * 54.0f;
    }

    void pullSpectrum()
    {
        std::array<float, apexdsp::SpectrumAnalyzerFIFO::kFftSize * 2> fftBuf {};
        if (proc.getMbFifo().pullLatestBlock(fftBuf.data()))
        {
            hannWindow.multiplyWithWindowingTable(fftBuf.data(), apexdsp::SpectrumAnalyzerFIFO::kFftSize);
            fft.performFrequencyOnlyForwardTransform(fftBuf.data());
            constexpr float invScale = 2.0f / static_cast<float>(apexdsp::SpectrumAnalyzerFIFO::kFftSize);
            for (size_t bin = 1; bin < smoothedSpecDb.size(); ++bin)
            {
                const float mag = fftBuf[bin] * invScale;
                const float tiltDb = 3.0f * std::log2(std::max(1.0f, static_cast<float>(bin) / 22.0f));
                const float db = std::clamp(voxdsp::linToDbF(mag) + tiltDb, -90.0f, 6.0f);
                smoothedSpecDb[bin] = (db > smoothedSpecDb[bin]) ? (0.45f * smoothedSpecDb[bin] + 0.55f * db)
                                                                 : (0.82f * smoothedSpecDb[bin] + 0.18f * db);
            }
        }
        else
        {
            for (auto& v : smoothedSpecDb)
                v = std::max(-90.0f, v - 0.8f);
        }
    }

    void drawSpectrum(juce::Graphics& g)
    {
        const double sr = std::max(8000.0, proc.getSampleRate());
        juce::Path p;
        constexpr int numSteps = 160;
        for (int i = 0; i <= numSteps; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numSteps);
            const float px = graphArea.getX() + t * graphArea.getWidth();
            const double fHz = xToFreq(px);
            const double binF = fHz * apexdsp::SpectrumAnalyzerFIFO::kFftSize / sr;
            const int b0 = std::clamp(static_cast<int>(binF), 1, static_cast<int>(smoothedSpecDb.size()) - 2);
            const float frac = static_cast<float>(binF - b0);
            const float specDb = smoothedSpecDb[static_cast<size_t>(b0)] * (1.0f - frac)
                               + smoothedSpecDb[static_cast<size_t>(b0 + 1)] * frac;

            const float normY = std::clamp((-6.0f - specDb) / 72.0f, 0.0f, 1.0f);
            const float py = graphArea.getY() + 18.0f + normY * (graphArea.getHeight() - 18.0f);
            if (i == 0) p.startNewSubPath(px, py);
            else        p.lineTo(px, py);
        }
        juce::Path fillP = p;
        fillP.lineTo(graphArea.getRight(), graphArea.getBottom());
        fillP.lineTo(graphArea.getX(), graphArea.getBottom());
        fillP.closeSubPath();

        g.setColour(juce::Colour(0x1f6495ed));
        g.fillPath(fillP);
        g.setColour(juce::Colour(0x777aa6f7));
        g.strokePath(p, juce::PathStrokeType(1.2f));
    }

    ApexVocalSuiteProcessor& proc;
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> hannWindow;
    std::array<float, apexdsp::SpectrumAnalyzerFIFO::kFftSize / 2> smoothedSpecDb {};

    juce::Rectangle<float> graphArea;
    int selectedBand = 2;
    int draggingXover = -1;
    int draggingThreshBand = -1;
    juce::RangedAudioParameter* activeDragParam = nullptr;

    juce::ComboBox stylePresetBox;
    juce::ToggleButton ottBtn    { "OTT VOCAL" };
    juce::ToggleButton learnBtn  { "AUTO LEARN" };
    juce::ToggleButton deltaBtn  { "DELTA LISTEN" };
    juce::ToggleButton autoMkBtn { "AUTO MAKE-UP" };

    std::array<juce::ToggleButton, 4> bandSelBtns;
    std::array<int, 4> lastBandGainTenths { 9999, 9999, 9999, 9999 };
    juce::ToggleButton bandEnBtn   { "BAND ENABLED" };
    juce::ToggleButton bandSoloBtn { "SOLO BAND" };

    juce::Slider bThreshKnob, bRatioKnob, bRangeKnob, bUpKnob, bAttKnob, bRelKnob, bGainKnob;
    juce::Label  bThreshLbl,  bRatioLbl,  bRangeLbl,  bUpLbl,  bAttLbl,  bRelLbl,  bGainLbl;

    juce::Slider depthKnob, timeKnob, linkKnob, outKnob, mixKnob;
    juce::Label  depthLbl,  timeLbl,  linkLbl,  outLbl,  mixLbl;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ottAtt, deltaAtt, autoMkAtt, bEnAtt, bSoloAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bThrAtt, bRatAtt, bRngAtt, bUpAtt, bAttAtt, bRelAtt, bGainAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> depthAtt, timeAtt, linkAtt, outAtt, mixAtt;
};

} // namespace apexgui
