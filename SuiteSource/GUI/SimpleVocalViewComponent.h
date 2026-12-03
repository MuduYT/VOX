#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../ApexProcessor.h"
#include "../../Source/GUI/RackLookAndFeel.h"
#include <functional>
#include <array>
#include <cmath>

namespace apexgui
{

// ============================================================================
// SimpleVocalViewComponent ("EASY" / Einsteigermodus)
// Streamlined single-screen Vocal Lead Command Center sharing 100% of the same
// APVTS parameters & DSP chain as Expert Mode:
//  1) Preset & Smart Auto-Analyze Calibration Deck + Live 5-Stage Chain Status
//  2) Pitch Pro Quick Deck (Enable, Key, Scale, Auto-Key, Live Note/Cents, Retune/Flex/Formant)
//  3) Studio Level, Latency/Quality & Macro Action Guide
// ============================================================================
class SimpleVocalViewComponent : public juce::Component
{
public:
    SimpleVocalViewComponent(ApexVocalSuiteProcessor& processor,
                             std::function<void(int)> onJumpToExpertTab)
        : proc(processor), jumpToTab(std::move(onJumpToExpertTab))
    {
        auto& apvts = proc.getAPVTS();

        // --- CARD 1: QUICK START & AUTO-ANALYZE ---
        for (int i = 0; i < proc.getNumPrograms(); ++i)
            styleBox.addItem(proc.getProgramName(i), i + 1);
        styleBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
        styleBox.onChange = [this]()
        {
            const int idx = styleBox.getSelectedId() - 1;
            if (idx >= 0 && idx < proc.getNumPrograms())
                proc.setCurrentProgram(idx);
        };
        addAndMakeVisible(styleBox);

        analyzeBigBtn.getProperties().set("btnType", "ott");
        analyzeBigBtn.setClickingTogglesState(false);
        analyzeBigBtn.setTooltip("Sing for ~3 seconds: calibrates Input Gain, Gate, Mud/Boxy EQ, De-Esser & Compressors");
        analyzeBigBtn.onClick = [this]() { proc.triggerAutoVocalAnalyze(); };
        addAndMakeVisible(analyzeBigBtn);

        expertChainBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff232b38));
        expertChainBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff5c964));
        expertChainBtn.onClick = [this]() { if (jumpToTab) jumpToTab(2); };
        addAndMakeVisible(expertChainBtn);

        // --- CARD 2: PITCH PRO & AUTO-KEY QUICK DECK ---
        pitchEnableBtn.getProperties().set("btnType", "link");
        pitchEnableBtn.setClickingTogglesState(true);
        pitchEnableBtn.setTooltip("Enables real-time VoxCraft Pitch Pro vocal tuning");
        pitchEnableBtn.onClick = [this]()
        {
            if (auto* p = proc.getAPVTS().getParameter("pt_bypass"))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost(pitchEnableBtn.getToggleState() ? 0.0f : 1.0f);
                p->endChangeGesture();
            }
        };
        addAndMakeVisible(pitchEnableBtn);

        initCombo(keyBox,   keyAtt,   apvts, "pt_key");
        initCombo(scaleBox, scaleAtt, apvts, "pt_scale");

        autoKeyBtn.getProperties().set("btnType", "link");
        autoKeyBtn.setClickingTogglesState(false);
        autoKeyBtn.setTooltip("Listens for ~3 seconds and automatically locks Key & Major/Minor Scale");
        autoKeyBtn.onClick = [this]() { proc.getPitchEngine().startAutoKeyDetect(); };
        addAndMakeVisible(autoKeyBtn);

        initSlider(retuneSlider, retuneLbl, retuneAtt, apvts, "pt_retune", "RETUNE SPEED (ms)", "ff42d4f5");
        initSlider(flexSlider,   flexLbl,   flexAtt,   apvts, "pt_flex",   "NATURAL FLEX (%)",  "ff42d4f5");
        initSlider(throatSlider, throatLbl, throatAtt, apvts, "pt_throat", "THROAT LENGTH (%)", "fff5b038");

        formantBtn.getProperties().set("btnType", "link");
        addAndMakeVisible(formantBtn);
        formantAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "pt_fpres", formantBtn);

        classicBtn.getProperties().set("btnType", "solo");
        addAndMakeVisible(classicBtn);
        classicAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "pt_classic", classicBtn);

        openPitchTabBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1b2b3a));
        openPitchTabBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff42d4f5));
        openPitchTabBtn.onClick = [this]() { if (jumpToTab) jumpToTab(0); };
        addAndMakeVisible(openPitchTabBtn);

        // --- CARD 3: GAIN STAGING, QUALITY & MACRO OVERVIEW ---
        initSlider(inSlider,  inLbl,  inAtt,  apvts, "in_gain",    "INPUT GAIN (dB)",  "ff42c690");
        initSlider(outSlider, outLbl, outAtt, apvts, "out_gain",   "OUTPUT GAIN (dB)", "ff42c690");
        initSlider(mixSlider, mixLbl, mixAtt, apvts, "global_mix", "GLOBAL MIX (%)",   "fff5c964");

        initCombo(osBox, osAtt, apvts, "oversampling");
    }

    void resized() override
    {
        // Card 1 (Left: x=16..472, w=456)
        styleBox.setBounds(38, 86, 412, 32);
        analyzeBigBtn.setBounds(38, 134, 412, 44);
        expertChainBtn.setBounds(38, 616, 412, 30);

        // Card 2 (Center: x=488..952, w=464)
        pitchEnableBtn.setBounds(510, 56, 134, 30);
        keyBox.setBounds(654, 56, 72, 30);
        scaleBox.setBounds(732, 56, 126, 30);
        autoKeyBtn.setBounds(864, 56, 68, 30);

        retuneLbl.setBounds(504, 324, 146, 16);
        retuneSlider.setBounds(504, 342, 146, 142);

        flexLbl.setBounds(654, 324, 142, 16);
        flexSlider.setBounds(654, 342, 142, 142);

        throatLbl.setBounds(800, 324, 142, 16);
        throatSlider.setBounds(800, 342, 142, 142);

        formantBtn.setBounds(512, 502, 202, 30);
        classicBtn.setBounds(726, 502, 206, 30);
        openPitchTabBtn.setBounds(512, 616, 420, 30);

        // Card 3 (Right: x=968..1424, w=456)
        inLbl.setBounds(984, 170, 140, 16);
        inSlider.setBounds(984, 188, 140, 132);

        outLbl.setBounds(1128, 170, 140, 16);
        outSlider.setBounds(1128, 188, 140, 132);

        mixLbl.setBounds(1272, 170, 140, 16);
        mixSlider.setBounds(1272, 188, 140, 132);

        osBox.setBounds(990, 348, 412, 30);
    }

    void tickAndRepaint()
    {
        auto& pitchEng = proc.getPitchEngine();
        int detRoot = 0, detScale = 1;
        if (pitchEng.popDetectedKey(detRoot, detScale))
        {
            auto setP = [this](const char* id, float val)
            {
                if (auto* p = proc.getAPVTS().getParameter(id))
                {
                    p->beginChangeGesture();
                    p->setValueNotifyingHost(p->convertTo0to1(val));
                    p->endChangeGesture();
                }
            };
            setP("pt_key", static_cast<float>(detRoot));
            setP("pt_scale", static_cast<float>(detScale));
            setP("pt_usemask", 0.0f);
        }

        if (pitchEng.isAutoKeyDetecting())
        {
            const int pct = juce::roundToInt(pitchEng.getAutoKeyProgress() * 100.0f);
            autoKeyBtn.setButtonText("KEY " + juce::String(pct) + "%");
            autoKeyBtn.setToggleState(true, juce::dontSendNotification);
        }
        else
        {
            autoKeyBtn.setButtonText("AUTO KEY");
            autoKeyBtn.setToggleState(false, juce::dontSendNotification);
        }

        if (proc.isAutoAnalyzing())
        {
            const int pct = juce::roundToInt(proc.getAutoAnalyzeProgress() * 100.0f);
            analyzeBigBtn.setButtonText("LISTENING TO YOUR VOCAL... " + juce::String(pct) + "%");
            analyzeBigBtn.setToggleState(true, juce::dontSendNotification);
        }
        else
        {
            analyzeBigBtn.setButtonText("AUTO ANALYZE VOCAL (~3s SMART CALIBRATION)");
            analyzeBigBtn.setToggleState(false, juce::dontSendNotification);
        }

        const bool ptActive = !(proc.getAPVTS().getRawParameterValue("pt_bypass")->load() > 0.5f);
        pitchEnableBtn.setToggleState(ptActive, juce::dontSendNotification);
        pitchEnableBtn.setButtonText(ptActive ? "PITCH PRO: ON" : "PITCH PRO: OFF");

        if (proc.getCustomPresetName().isNotEmpty())
            styleBox.setText("User: " + proc.getCustomPresetName(), juce::dontSendNotification);
        else if (styleBox.getSelectedId() != proc.getCurrentProgram() + 1)
            styleBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);

        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto drawCard = [&](juce::Rectangle<float> r, const char* stepBadge, const char* title, juce::Colour accent)
        {
            juce::ColourGradient grad(juce::Colour(0xff1b2230), r.getX(), r.getY(),
                                      juce::Colour(0xff10151e), r.getX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 8.0f);

            auto hdr = r.withHeight(38.0f);
            g.setColour(juce::Colour(0xaa0b0e14));
            g.fillRoundedRectangle(hdr, 8.0f);
            g.setColour(accent);
            g.fillRoundedRectangle(r.getX() + 12.0f, r.getY() + 10.0f, 52.0f, 18.0f, 4.0f);
            g.setColour(juce::Colour(0xff0b0e14));
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(stepBadge, juce::Rectangle<int>(static_cast<int>(r.getX() + 12), static_cast<int>(r.getY() + 10), 52, 18),
                       juce::Justification::centred, false);

            g.setColour(juce::Colour(0xfff2f5fa));
            g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
            g.drawText(title, static_cast<int>(r.getX() + 72), static_cast<int>(r.getY() + 9),
                       static_cast<int>(r.getWidth() - 84), 20, juce::Justification::centredLeft, false);

            g.setColour(accent.withAlpha(0.38f));
            g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.2f);
        };

        // ==================== CARD 1: VOCAL SOUND & SMART CALIBRATION ====================
        drawCard({ 16.f, 8.f, 456.f, 658.f }, "STEP 1", "CHOOSE STYLE & AUTO-CALIBRATE", juce::Colour(0xfff5c964));

        g.setColour(juce::Colour(0xff9eb0c7));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("1. SELECT VOCAL LEAD STARTING STYLE", 38, 66, 412, 16, juce::Justification::centredLeft, false);

        // Auto-Analyze Status Readout Box
        {
            juce::Rectangle<float> stBox(38.f, 188.f, 412.f, 36.f);
            const bool ok = proc.wasLastAutoAnalyzeValid();
            g.setColour(ok ? juce::Colour(0xff122320) : juce::Colour(0xff2a1818));
            g.fillRoundedRectangle(stBox, 5.0f);
            g.setColour(ok ? juce::Colour(0xff42c690) : juce::Colour(0xffff6b5b));
            g.drawRoundedRectangle(stBox, 5.0f, 1.0f);
            g.setFont(juce::FontOptions(10.2f, juce::Font::bold));
            g.drawText(proc.getAutoAnalyzeStatusText(), stBox.toNearestInt(), juce::Justification::centred, false);
        }

        // Live 5-Stage Signal Chain Telemetry Overview
        g.setColour(juce::Colour(0xff9eb0c7));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("LIVE VOCAL CHAIN ACTIVITY (REAL-TIME DSP METERS)", 38, 242, 412, 16, juce::Justification::centredLeft, false);

        auto drawStageRow = [&](int idx, const char* name, const juce::String& status, float barNorm, juce::Colour col)
        {
            const float ry = 268.0f + idx * 64.0f;
            juce::Rectangle<float> row(38.f, ry, 412.f, 54.f);
            g.setColour(juce::Colour(0xff0d121a));
            g.fillRoundedRectangle(row, 5.0f);
            g.setColour(juce::Colour(0xffdce4f0));
            g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
            g.drawText(name, static_cast<int>(row.getX() + 12), static_cast<int>(ry + 7), 210, 16, juce::Justification::centredLeft, false);
            g.setColour(col);
            g.drawText(status, static_cast<int>(row.getRight() - 196), static_cast<int>(ry + 7), 184, 16, juce::Justification::centredRight, false);

            juce::Rectangle<float> bar(row.getX() + 12.f, ry + 31.f, row.getWidth() - 24.f, 11.f);
            g.setColour(juce::Colour(0xff18202c));
            g.fillRoundedRectangle(bar, 3.0f);
            const float w = juce::jlimit(0.0f, 1.0f, barNorm) * bar.getWidth();
            if (w > 1.0f)
            {
                g.setColour(col);
                g.fillRoundedRectangle(bar.withWidth(w), 3.0f);
            }
        };

        const float gateAtt = proc.getGateAttenDb();
        const float compGr  = proc.getFet1176GrDb() + proc.getSlowCompGrDb();
        const float dsGr    = proc.getDeEsser1GrDb() + proc.getDeEsser2GrDb();
        const float preSat  = proc.getPreampSat();
        const float limGr   = proc.getLimiterGrDb();

        drawStageRow(0, "1. NOISE GATE",
                     proc.getGateOpen() ? ("OPEN (" + juce::String(proc.getGateInputDb(), 0) + " dB)") : ("CLEANING (-" + juce::String(gateAtt, 1) + " dB)"),
                     gateAtt / 30.0f, proc.getGateOpen() ? juce::Colour(0xff42c690) : juce::Colour(0xfff5b038));
        drawStageRow(1, "2. PREAMP WARMTH",
                     proc.getPreampClipping() ? "CLIP WARNING!" : ("THD " + juce::String(juce::roundToInt(preSat * 100.f)) + "%"),
                     preSat, proc.getPreampClipping() ? juce::Colour(0xffff3b30) : juce::Colour(0xfff39c38));
        drawStageRow(2, "3. DUAL COMPRESSOR GLUE",
                     "-" + juce::String(compGr, 1) + " dB GR",
                     compGr / 18.0f, juce::Colour(0xfff5cb42));
        drawStageRow(3, "4. DUAL SIBILANCE DE-ESSER",
                     "-" + juce::String(dsGr, 1) + " dB SIB",
                     dsGr / 12.0f, juce::Colour(0xff42d4f5));
        drawStageRow(4, "5. BRICKWALL OUTPUT LIMITER",
                     "-" + juce::String(limGr, 1) + " dB CEIL",
                     limGr / 8.0f, juce::Colour(0xffe85d4a));

        // ==================== CARD 2: PITCH PRO & KEY QUICK DECK ====================
        drawCard({ 488.f, 8.f, 464.f, 658.f }, "STEP 2", "PITCH CORRECTION & KEY", juce::Colour(0xff42d4f5));

        // Giant Live Note & Cents Arc Display
        {
            juce::Rectangle<float> tunerBox(512.f, 98.f, 416.f, 210.f);
            g.setColour(juce::Colour(0xff090e16));
            g.fillRoundedRectangle(tunerBox, 7.0f);
            g.setColour(juce::Colour(0x2842d4f5));
            g.drawRoundedRectangle(tunerBox, 7.0f, 1.0f);

            auto& pe = proc.getPitchEngine();
            const bool ptByp = proc.getAPVTS().getRawParameterValue("pt_bypass")->load() > 0.5f;
            const float voiced = pe.getVoicedLevel();
            const float inMidi = pe.getInputMidi();
            const float corrCents = pe.getCorrectionCents();

            static const char* kNoteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            juce::String noteStr = "--";
            if (!ptByp && voiced > 0.20f && inMidi > 12.0f)
            {
                const int mInt = juce::roundToInt(pe.getTargetMidi());
                const int pc   = ((mInt % 12) + 12) % 12;
                const int oct  = (mInt / 12) - 1;
                noteStr = juce::String(kNoteNames[pc]) + juce::String(oct);
            }

            // Cents meter bar (-50 .. +50 ct)
            const float barCx = tunerBox.getCentreX();
            const float barY  = tunerBox.getY() + 34.0f;
            g.setColour(juce::Colour(0xff182230));
            g.fillRoundedRectangle(barCx - 150.f, barY, 300.f, 10.f, 5.f);
            if (!ptByp && voiced > 0.20f)
            {
                const float offPx = juce::jlimit(-1.0f, 1.0f, corrCents / 50.0f) * 145.0f;
                const float x0 = std::min(barCx, barCx + offPx);
                g.setColour(juce::Colour(0xff42d4f5));
                g.fillRoundedRectangle(x0, barY, std::max(3.0f, std::abs(offPx)), 10.0f, 4.0f);
            }
            g.setColour(juce::Colours::white);
            g.drawLine(barCx, barY - 4.f, barCx, barY + 14.f, 2.0f);

            g.setColour(ptByp ? juce::Colour(0xff526075) : juce::Colour(0xfff5e6c4));
            g.setFont(juce::FontOptions(54.0f, juce::Font::bold));
            g.drawText(ptByp ? "OFF" : noteStr, static_cast<int>(tunerBox.getX()), static_cast<int>(tunerBox.getY() + 58),
                       static_cast<int>(tunerBox.getWidth()), 68, juce::Justification::centred, false);

            g.setColour(juce::Colour(0xff8fa4bf));
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            const juce::String subInfo = ptByp
                ? "Click 'PITCH PRO: ON' above to enable zero-click vocal tuning"
                : (voiced > 0.20f ? ("CORRECTION: " + juce::String(corrCents >= 0.f ? "+" : "") + juce::String(corrCents, 1) + " cents")
                                  : "SING INTO MICROPHONE TO DETECT PITCH");
            g.drawText(subInfo, static_cast<int>(tunerBox.getX() + 12), static_cast<int>(tunerBox.getBottom() - 34),
                       static_cast<int>(tunerBox.getWidth() - 24), 22, juce::Justification::centred, false);
        }

        g.setColour(juce::Colour(0xff8fa4bf));
        g.setFont(juce::FontOptions(9.5f, juce::Font::plain));
        g.drawText("TIP: 0-8 ms = Modern Hard-Tune  |  15-35 ms = Natural Pop  |  45+ ms = Transparent",
                   504, 552, 436, 20, juce::Justification::centred, false);

        // ==================== CARD 3: GAIN, LATENCY & SUPER-MACRO GUIDE ====================
        drawCard({ 968.f, 8.f, 456.f, 658.f }, "STEP 3", "LEVELS, LATENCY & MACRO GUIDE", juce::Colour(0xff42c690));

        // Live In / Out Level Readout Strip
        {
            juce::Rectangle<float> lvBox(990.f, 58.f, 412.f, 96.f);
            g.setColour(juce::Colour(0xff0b1017));
            g.fillRoundedRectangle(lvBox, 6.0f);

            auto drawLvBar = [&](float y, const char* lbl, float db)
            {
                g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                g.setColour(juce::Colour(0xffb8c6db));
                g.drawText(lbl, 1004, static_cast<int>(y), 70, 16, juce::Justification::centredLeft, false);
                const juce::String txt = (db <= -90.f) ? "-inf dB" : (juce::String(db, 1) + " dB");
                g.setColour(db > -0.3f ? juce::Colour(0xffff4d3d) : juce::Colour(0xff42c690));
                g.drawText(txt, 1316, static_cast<int>(y), 74, 16, juce::Justification::centredRight, false);

                juce::Rectangle<float> bar(1078.f, y + 3.f, 232.f, 10.f);
                g.setColour(juce::Colour(0xff161f2c));
                g.fillRoundedRectangle(bar, 3.0f);
                const float nrm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
                if (nrm > 0.005f)
                {
                    juce::ColourGradient gr(juce::Colour(0xff42c690), bar.getX(), y,
                                            juce::Colour(0xfff5c964), bar.getRight(), y, false);
                    g.setGradientFill(gr);
                    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * nrm), 3.0f);
                }
            };
            drawLvBar(74.f,  "INPUT",  proc.getInputLevelDb());
            drawLvBar(114.f, "OUTPUT", proc.getOutputLevelDb());
        }

        g.setColour(juce::Colour(0xff9eb0c7));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        const int latSmp = proc.getLatencySamples();
        const double latMs = (proc.getSampleRate() > 1000.0) ? (latSmp * 1000.0 / proc.getSampleRate()) : 0.0;
        g.drawText("QUALITY / OVERSAMPLING   (REPORTED PDC: " + juce::String(latSmp) + " smp / " + juce::String(latMs, 1) + " ms)",
                   990, 330, 412, 16, juce::Justification::centredLeft, false);

        // Plain-Language Macro Guide Box (explains the 6 Super-Macros right below!)
        {
            juce::Rectangle<float> mgBox(990.f, 396.f, 412.f, 252.f);
            g.setColour(juce::Colour(0xff0c1119));
            g.fillRoundedRectangle(mgBox, 6.0f);
            g.setColour(juce::Colour(0x38f5c964));
            g.drawRoundedRectangle(mgBox, 6.0f, 1.0f);

            g.setColour(juce::Colour(0xfff5c964));
            g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
            g.drawText("HOW THE 6 SUPER-MACROS BELOW SHAPE YOUR VOCAL:", 1004, 406, 384, 18, juce::Justification::centredLeft, false);

            struct MacRow { const char* name; const char* desc; juce::uint32 col; };
            static constexpr MacRow kRows[6] = {
                { "CLEANUP",       "Tightens Noise Gate, Mud/Boxy Dyn-EQ & Pre De-Esser", 0xff48c9b0 },
                { "WARMTH",        "Drives analog Preamp Iron/Tube saturation & Low body", 0xfff39c38 },
                { "COMP GLUE",     "Scales FET Peak Catcher, Opto Leveler & Multiband",    0xfff5cb42 },
                { "SILK AIR",      "Adds silky high-band tube sheen & Air-A exciter",      0xff7dc4ff },
                { "CHORUS/WIDTH",  "Blends stereo Micro-Doubler & Vintage Chorus width",   0xffc07cff },
                { "DUCKING SPACE", "Blends auto-ducked Echo, Plate Reverb & Shimmer Hall", 0xffff6b6b }
            };
            for (int r = 0; r < 6; ++r)
            {
                const int ry = 432 + r * 34;
                g.setColour(juce::Colour(kRows[r].col));
                g.setFont(juce::FontOptions(9.6f, juce::Font::bold));
                g.drawText(kRows[r].name, 1004, ry, 104, 15, juce::Justification::centredLeft, false);
                g.setColour(juce::Colour(0xffb8c5d6));
                g.setFont(juce::FontOptions(9.2f, juce::Font::plain));
                g.drawText(kRows[r].desc, 1110, ry, 284, 15, juce::Justification::centredLeft, false);
            }
        }
    }

private:
    void initCombo(juce::ComboBox& box,
                   std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att,
                   juce::AudioProcessorValueTreeState& apvts,
                   const juce::String& id)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id)))
            box.addItemList(p->choices, 1);
        addAndMakeVisible(box);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, id, box);
    }

    void initSlider(juce::Slider& s, juce::Label& l,
                    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                    juce::AudioProcessorValueTreeState& apvts,
                    const juce::String& id, const juce::String& title, const char* accentHex)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
        s.getProperties().set("knobStyle", static_cast<int>(voxgui::KnobStyle::PultecVintage));
        s.getProperties().set("accentHex", juce::String(accentHex));
        addAndMakeVisible(s);

        l.setText(title, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::FontOptions(9.2f, juce::Font::bold));
        l.setColour(juce::Label::textColourId, juce::Colour(0xffd0d9e8));
        addAndMakeVisible(l);

        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s);
        if (auto* rp = apvts.getParameter(id))
            s.setDoubleClickReturnValue(true, static_cast<double>(rp->convertFrom0to1(rp->getDefaultValue())));
    }

    ApexVocalSuiteProcessor& proc;
    std::function<void(int)> jumpToTab;

    // Card 1
    juce::ComboBox styleBox;
    juce::ToggleButton analyzeBigBtn { "AUTO ANALYZE VOCAL (~3s SMART CALIBRATION)" };
    juce::TextButton expertChainBtn { "OPEN EXPERT HARDWARE RACK (17 COMPS, DYN-EQ, MB) ->" };

    // Card 2
    juce::ToggleButton pitchEnableBtn { "PITCH PRO: OFF" };
    juce::ComboBox keyBox, scaleBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt;
    juce::ToggleButton autoKeyBtn { "AUTO KEY" };
    juce::Slider retuneSlider, flexSlider, throatSlider;
    juce::Label  retuneLbl,    flexLbl,    throatLbl;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> retuneAtt, flexAtt, throatAtt;
    juce::ToggleButton formantBtn { "FORMANT LOCK" }, classicBtn { "CLASSIC HARD-TUNE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> formantAtt, classicAtt;
    juce::TextButton openPitchTabBtn { "OPEN FULL PITCH GRAPH, VIBRATO & HARMONY EDITOR ->" };

    // Card 3
    juce::Slider inSlider, outSlider, mixSlider;
    juce::Label  inLbl,    outLbl,    mixLbl;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inAtt, outAtt, mixAtt;
    juce::ComboBox osBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleVocalViewComponent)
};

} // namespace apexgui
