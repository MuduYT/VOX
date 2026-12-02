#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/VoxPitchProEngine.h"
#include "../../Source/GUI/RackLookAndFeel.h"

namespace pitchgui
{

// Reusable Pro Real-Time Vocal Pitch Correction UI (Shared by VoxCraft Pitch Pro & Apex Vocal Suite!)
// Features:
// - Top Bar: Key, Scale, Auto-Key Detect, Voice Type, Live/Studio-HQ Mode, Classic Hard-Tune, MIDI Target, Formant Preserve
// - Centerpiece: Giant Live Note + Bidirectional Cents Arc Meter + Scrolling Raw-vs-Corrected Pitch Graph + Clickable 12-Key Piano!
// - Bottom Deck: Correction & Feel | Formant & Throat | Vibrato | Instant 2-Voice Diatonic Harmony & Output
class PitchProComponent : public juce::Component
{
public:
    PitchProComponent(juce::AudioProcessorValueTreeState& state,
                      pitchdsp::VoxPitchProEngine& pitchEngine)
        : apvts(state), engine(pitchEngine)
    {
        initChoice(keyBox,   keyLbl,   "pt_key",   "KEY");
        initChoice(scaleBox, scaleLbl, "pt_scale", "SCALE");
        initChoice(voiceBox, voiceLbl, "pt_voice", "VOICE TYPE");

        autoKeyBtn.getProperties().set("btnType", "link");
        autoKeyBtn.setClickingTogglesState(false);
        autoKeyBtn.setTooltip("Listens for ~3.2s and detects your song's Key & Major/Minor scale automatically");
        autoKeyBtn.onClick = [this]() { engine.startAutoKeyDetect(); };
        addAndMakeVisible(autoKeyBtn);

        hqBtn.getProperties().set("btnType", "ott");
        hqBtn.setTooltip("LIVE (~11ms Low Latency for Recording) vs. STUDIO HQ (~21ms High-Resolution Mixing)");
        addAndMakeVisible(hqBtn);
        hqAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "pt_hq", hqBtn);

        classicBtn.getProperties().set("btnType", "danger");
        classicBtn.setTooltip("Classic 2000s Hard-Tune Mode: zero-flex quantized snap & retro formant-coupled sound");
        addAndMakeVisible(classicBtn);
        classicAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "pt_classic", classicBtn);

        midiBtn.getProperties().set("btnType", "ott");
        midiBtn.setTooltip("Follow incoming MIDI keyboard notes as live target pitch");
        addAndMakeVisible(midiBtn);
        midiAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "pt_midi", midiBtn);

        formantBtn.getProperties().set("btnType", "link");
        formantBtn.setTooltip("Preserve natural vocal timbre & formants across pitch shifts");
        addAndMakeVisible(formantBtn);
        formantAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "pt_fpres", formantBtn);

        resetScaleBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e2430));
        resetScaleBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff5c964));
        resetScaleBtn.onClick = [this]()
        {
            if (auto* p = apvts.getParameter("pt_usemask"))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost(0.0f);
                p->endChangeGesture();
            }
        };
        addAndMakeVisible(resetScaleBtn);

        // 1. CORRECTION & FEEL
        initKnob(retuneK,   "pt_retune", "RETUNE SPEED", voxgui::KnobStyle::PultecVintage, "ff42d4f5");
        initKnob(flexK,     "pt_flex",   "FLEX-TUNE",    voxgui::KnobStyle::SilverFluted,  "ff42d4f5");
        initKnob(humanK,    "pt_human",  "HUMANIZE",     voxgui::KnobStyle::SilverFluted,  "ff42d4f5");

        // 2. FORMANT & THROAT
        initKnob(throatK,   "pt_throat", "THROAT LENGTH",voxgui::KnobStyle::PultecVintage, "fff5b038");
        initKnob(formantK,  "pt_fshift", "FORMANT SHIFT",voxgui::KnobStyle::SilverFluted,  "fff5b038");
        initKnob(transpK,   "pt_transp", "TRANSPOSE",    voxgui::KnobStyle::SilverFluted,  "fff5b038");
        initKnob(detuneK,   "pt_detune", "DETUNE",       voxgui::KnobStyle::SilverFluted,  "fff5b038");

        // 3. VIBRATO
        initKnob(natVibK,   "pt_natvib", "NAT VIBRATO",  voxgui::KnobStyle::SilverFluted,  "ffc07cff");
        initKnob(vibRateK,  "pt_vrate",  "LFO RATE",     voxgui::KnobStyle::SilverFluted,  "ffc07cff");
        initKnob(vibDepthK, "pt_vdepth", "LFO DEPTH",    voxgui::KnobStyle::SilverFluted,  "ffc07cff");
        initKnob(vibOnsetK, "pt_vonset", "ONSET DELAY",  voxgui::KnobStyle::SilverFluted,  "ffc07cff");

        // 4. HARMONY & OUTPUT
        initChoice(harm1Box, harm1Lbl, "pt_h1", "VOICE 1");
        initChoice(harm2Box, harm2Lbl, "pt_h2", "VOICE 2");
        initKnob(harmMixK,  "pt_hmix",   "HARM MIX",     voxgui::KnobStyle::SilverFluted,  "ff48c98a");
        initKnob(harmSprK,  "pt_hspread","SPREAD",       voxgui::KnobStyle::SilverFluted,  "ff48c98a");
        initKnob(mixK,      "pt_mix",    "DRY/WET",      voxgui::KnobStyle::SilverFluted,  "fff5c964");
        initKnob(outK,      "pt_out",    "OUTPUT",       voxgui::KnobStyle::SilverFluted,  "fff5c964");
    }

    void tickAndRepaint()
    {
        int detRoot = 0, detScale = 1;
        if (engine.popDetectedKey(detRoot, detScale))
        {
            auto setP = [this](const char* id, float val)
            {
                if (auto* p = apvts.getParameter(id))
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

        if (engine.isAutoKeyDetecting())
        {
            const int pct = static_cast<int>(std::round(engine.getAutoKeyProgress() * 100.0f));
            autoKeyBtn.setButtonText("KEY " + juce::String(pct) + "%");
            autoKeyBtn.setToggleState(true, juce::dontSendNotification);
        }
        else
        {
            autoKeyBtn.setButtonText("AUTO KEY");
            autoKeyBtn.setToggleState(false, juce::dontSendNotification);
        }

        const bool hq = apvts.getRawParameterValue("pt_hq")->load() > 0.5f;
        hqBtn.setButtonText(hq ? "STUDIO HQ (21ms)" : "LIVE MODE (11ms)");

        const bool classic = apvts.getRawParameterValue("pt_classic")->load() > 0.5f;
        flexK.setDimmed(classic);
        humanK.setDimmed(classic);
        natVibK.setDimmed(classic);

        traceCount = engine.getTraceFifo().copyLatest(traceBuf.data(), static_cast<int>(traceBuf.size()));
        repaint(displayRegion.expanded(4).toNearestInt());
    }

    void resized() override
    {
        auto b = getLocalBounds().reduced(12, 6);

        // Top Key / Scale / Modes Strip (42 px)
        auto topBar = b.removeFromTop(42);
        auto placeC = [](juce::Rectangle<int>& row, int w, juce::ComboBox& box, juce::Label& lbl)
        {
            auto c = row.removeFromLeft(w).reduced(3, 0);
            lbl.setBounds(c.removeFromTop(14));
            box.setBounds(c);
        };
        placeC(topBar, 82,  keyBox,   keyLbl);
        placeC(topBar, 152, scaleBox, scaleLbl);
        autoKeyBtn.setBounds(topBar.removeFromLeft(102).reduced(3, 7));
        placeC(topBar, 130, voiceBox, voiceLbl);
        topBar.removeFromLeft(8);
        hqBtn.setBounds(topBar.removeFromLeft(142).reduced(3, 7));
        classicBtn.setBounds(topBar.removeFromLeft(118).reduced(3, 7));
        midiBtn.setBounds(topBar.removeFromLeft(118).reduced(3, 7));
        formantBtn.setBounds(topBar.removeFromLeft(128).reduced(3, 7));
        resetScaleBtn.setBounds(topBar.removeFromRight(106).reduced(3, 7));

        b.removeFromTop(6);

        // Bottom 4-Section Hardware Control Deck (212 px)
        auto botDeck = b.removeFromBottom(212);
        b.removeFromBottom(8);

        // Middle Live Display Region (Meter + Scrolling Graph + 12-Key Piano)
        displayRegion = b.toFloat();
        auto mid = b;
        meterBox = mid.removeFromLeft(248).toFloat();
        mid.removeFromLeft(10);
        pianoBox = mid.removeFromBottom(58).toFloat();
        mid.removeFromBottom(6);
        graphBox = mid.toFloat();

        // Layout the 4 Bottom Hardware Sections cleanly
        const int gap = 8;
        const int w1 = 316, w2 = 368, w3 = 356;
        const int w4 = botDeck.getWidth() - w1 - w2 - w3 - gap * 3;

        secRects[0] = botDeck.removeFromLeft(w1).toFloat(); botDeck.removeFromLeft(gap);
        secRects[1] = botDeck.removeFromLeft(w2).toFloat(); botDeck.removeFromLeft(gap);
        secRects[2] = botDeck.removeFromLeft(w3).toFloat(); botDeck.removeFromLeft(gap);
        secRects[3] = botDeck.removeFromLeft(w4).toFloat();

        // Section 0: Correction & Feel (Big Retune + Flex + Humanize)
        {
            auto r = secRects[0].toNearestInt().reduced(8, 24);
            retuneK.setBounds(r.removeFromLeft(128).reduced(2, 6));
            auto rightCol = r;
            flexK.setBounds(rightCol.removeFromLeft(rightCol.getWidth() / 2).reduced(2, 18));
            humanK.setBounds(rightCol.reduced(2, 18));
        }
        // Section 1: Formant & Throat (Big Throat + Formant + Transpose + Detune)
        {
            auto r = secRects[1].toNearestInt().reduced(8, 24);
            throatK.setBounds(r.removeFromLeft(116).reduced(2, 6));
            const int kw = r.getWidth() / 3;
            formantK.setBounds(r.removeFromLeft(kw).reduced(2, 18));
            transpK.setBounds(r.removeFromLeft(kw).reduced(2, 18));
            detuneK.setBounds(r.reduced(2, 18));
        }
        // Section 2: Vibrato (Natural + Rate + Depth + Onset)
        {
            auto r = secRects[2].toNearestInt().reduced(8, 24);
            const int kw = r.getWidth() / 4;
            natVibK.setBounds(r.removeFromLeft(kw).reduced(2, 18));
            vibRateK.setBounds(r.removeFromLeft(kw).reduced(2, 18));
            vibDepthK.setBounds(r.removeFromLeft(kw).reduced(2, 18));
            vibOnsetK.setBounds(r.reduced(2, 18));
        }
        // Section 3: Instant 2-Voice Harmony + Output
        {
            auto r = secRects[3].toNearestInt().reduced(8, 24);
            auto topRow = r.removeFromTop(42);
            const int hw = topRow.getWidth() / 2;
            auto h1r = topRow.removeFromLeft(hw).reduced(2, 0);
            harm1Lbl.setBounds(h1r.removeFromTop(14)); harm1Box.setBounds(h1r);
            auto h2r = topRow.reduced(2, 0);
            harm2Lbl.setBounds(h2r.removeFromTop(14)); harm2Box.setBounds(h2r);
            r.removeFromTop(6);
            const int kw = r.getWidth() / 4;
            harmMixK.setBounds(r.removeFromLeft(kw).reduced(2, 2));
            harmSprK.setBounds(r.removeFromLeft(kw).reduced(2, 2));
            mixK.setBounds(r.removeFromLeft(kw).reduced(2, 2));
            outK.setBounds(r.reduced(2, 2));
        }
    }

    void paint(juce::Graphics& g) override
    {
        // Draw 4 Bottom Hardware Sub-Panels
        static const char* kSecTitles[4] = {
            "CORRECTION & FEEL", "FORMANT & THROAT MODELING", "NATURAL & LFO VIBRATO", "INSTANT HARMONY & OUTPUT"
        };
        static const juce::uint32 kSecAccents[4] = { 0xff42d4f5, 0xfff5b038, 0xffc07cff, 0xff48c98a };

        for (int s = 0; s < 4; ++s)
        {
            const auto& r = secRects[static_cast<size_t>(s)];
            juce::ColourGradient grad(juce::Colour(0xff1e232e), r.getX(), r.getY(),
                                      juce::Colour(0xff13161e), r.getX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 6.0f);
            g.setColour(juce::Colour(kSecAccents[s]).withAlpha(0.35f));
            g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.0f);
            g.setColour(juce::Colour(kSecAccents[s]));
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(kSecTitles[s], static_cast<int>(r.getX() + 10), static_cast<int>(r.getY() + 5),
                       static_cast<int>(r.getWidth() - 20), 15, juce::Justification::centredLeft, false);
        }

        paintCentsMeterPanel(g);
        paintScrollingPitchGraph(g);
        paintInteractivePiano(g);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!pianoBox.contains(e.position))
            return;

        const int pc = hitTestPianoKey(e.position);
        if (pc < 0 || pc >= 12)
            return;

        const bool usingCustom = apvts.getRawParameterValue("pt_usemask")->load() > 0.5f;
        const int keyRoot = static_cast<int>(apvts.getRawParameterValue("pt_key")->load());
        const int scaleT  = static_cast<int>(apvts.getRawParameterValue("pt_scale")->load());
        uint16_t curMask = usingCustom
            ? static_cast<uint16_t>(apvts.getRawParameterValue("pt_mask")->load())
            : pitchdsp::VoxPitchProEngine::getScaleMask(keyRoot, scaleT);

        curMask ^= static_cast<uint16_t>(1u << pc);
        if (curMask == 0) curMask = static_cast<uint16_t>(1u << pc); // Never allow all-empty mask

        if (auto* pm = apvts.getParameter("pt_mask"))
        {
            pm->beginChangeGesture();
            pm->setValueNotifyingHost(pm->convertTo0to1(static_cast<float>(curMask)));
            pm->endChangeGesture();
        }
        if (auto* pu = apvts.getParameter("pt_usemask"))
        {
            pu->beginChangeGesture();
            pu->setValueNotifyingHost(1.0f);
            pu->endChangeGesture();
        }
        repaint(pianoBox.toNearestInt());
    }

private:
    struct KnobItem
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;

        void setBounds(juce::Rectangle<int> r)
        {
            label.setBounds(r.removeFromTop(14));
            slider.setBounds(r);
        }
        void setDimmed(bool d)
        {
            slider.setAlpha(d ? 0.35f : 1.0f);
            label.setAlpha(d ? 0.35f : 1.0f);
        }
    };

    void initKnob(KnobItem& k, const juce::String& id, const juce::String& title,
                  voxgui::KnobStyle style, const juce::String& hex)
    {
        k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 15);
        k.slider.getProperties().set("knobStyle", static_cast<int>(style));
        k.slider.getProperties().set("accentHex", hex);
        addAndMakeVisible(k.slider);

        k.label.setText(title, juce::dontSendNotification);
        k.label.setJustificationType(juce::Justification::centred);
        k.label.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
        k.label.setColour(juce::Label::textColourId, juce::Colour(0xffd2dae6));
        addAndMakeVisible(k.label);

        k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, k.slider);
        if (auto* rp = apvts.getParameter(id))
            k.slider.setDoubleClickReturnValue(true, static_cast<double>(rp->convertFrom0to1(rp->getDefaultValue())));
    }

    void initChoice(juce::ComboBox& box, juce::Label& lbl, const juce::String& id, const juce::String& title)
    {
        if (auto* cp = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id)))
            box.addItemList(cp->choices, 1);
        addAndMakeVisible(box);

        lbl.setText(title, juce::dontSendNotification);
        lbl.setJustificationType(juce::Justification::centredLeft);
        lbl.setFont(juce::Font(juce::FontOptions(9.2f, juce::Font::bold)));
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xffa9b4c6));
        addAndMakeVisible(lbl);

        choiceAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, id, box));
    }

    static juce::String midiToNoteName(float midi)
    {
        static const char* kNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        if (midi < 12.0f) return "--";
        const int n = static_cast<int>(std::round(midi));
        const int pc = ((n % 12) + 12) % 12;
        const int oct = (n / 12) - 1;
        return juce::String(kNames[pc]) + juce::String(oct);
    }

    void paintCentsMeterPanel(juce::Graphics& g)
    {
        const auto& r = meterBox;
        g.setColour(juce::Colour(0xff0a0d13));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(juce::Colour(0x4442d4f5));
        g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.1f);

        const float voiced = engine.getVoicedLevel();
        const float tgtMidi = engine.getTargetMidi();
        const float corrCents = std::clamp(engine.getCorrectionCents(), -100.0f, 100.0f);

        // Header + Voiced LED
        g.setColour(voiced > 0.25f ? juce::Colour(0xff42d4f5) : juce::Colour(0xff303845));
        g.fillEllipse(r.getX() + 12.0f, r.getY() + 11.0f, 8.0f, 8.0f);
        g.setColour(juce::Colour(0xff9aa6ba));
        g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
        g.drawText(voiced > 0.25f ? "PITCH LOCKED" : "LISTENING...",
                   static_cast<int>(r.getX() + 26), static_cast<int>(r.getY() + 8), 160, 14,
                   juce::Justification::centredLeft, false);

        // Bidirectional Auto-Tune Style Correction Arc (-50..0..+50 cents)
        const float cx = r.getCentreX();
        const float cy = r.getY() + 132.0f;
        const float rad = 84.0f;

        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, rad, rad, 0.0f, -1.18f, 1.18f, true);
        g.setColour(juce::Colour(0x33ffffff));
        g.strokePath(bgArc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float norm = std::clamp(corrCents / 50.0f, -1.0f, 1.0f);
        if (voiced > 0.2f && std::abs(norm) > 0.01f)
        {
            juce::Path actArc;
            const float endA = norm * 1.18f;
            actArc.addCentredArc(cx, cy, rad, rad, 0.0f, std::min(0.0f, endA), std::max(0.0f, endA), true);
            g.setColour(norm > 0.0f ? juce::Colour(0xff42d4f5) : juce::Colour(0xfff5b038));
            g.strokePath(actArc, juce::PathStrokeType(6.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Center 0-cent tick
        g.setColour(juce::Colour(0xfff5c964));
        g.drawLine(cx, cy - rad - 6.0f, cx, cy - rad + 7.0f, 2.0f);
        g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
        g.setColour(juce::Colour(0xff8a96aa));
        g.drawText("-50", static_cast<int>(r.getX() + 12), static_cast<int>(cy - 28), 32, 12, juce::Justification::centredLeft, false);
        g.drawText("+50", static_cast<int>(r.getRight() - 44), static_cast<int>(cy - 28), 32, 12, juce::Justification::centredRight, false);
        g.drawText("0 ct", static_cast<int>(cx - 20), static_cast<int>(cy - rad - 19), 40, 12, juce::Justification::centred, false);

        // Giant Target Note Display
        g.setColour(voiced > 0.25f ? juce::Colour(0xfff7e6b5) : juce::Colour(0xff525a69));
        g.setFont(juce::FontOptions(44.0f, juce::Font::bold));
        g.drawText(voiced > 0.25f ? midiToNoteName(tgtMidi) : "--",
                   static_cast<int>(r.getX() + 10), static_cast<int>(r.getY() + 92),
                   static_cast<int>(r.getWidth() - 20), 50, juce::Justification::centred, false);

        // Live Correction Cents Pill
        auto pill = juce::Rectangle<float>(cx - 56.0f, r.getBottom() - 44.0f, 112.0f, 24.0f);
        g.setColour(juce::Colour(0xff141922));
        g.fillRoundedRectangle(pill, 4.0f);
        g.setColour(juce::Colour(0x5542d4f5));
        g.drawRoundedRectangle(pill, 4.0f, 1.0f);
        g.setColour(voiced > 0.25f ? juce::Colour(0xff42d4f5) : juce::Colour(0xff778090));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        const juce::String cStr = (voiced > 0.25f)
            ? ((corrCents >= 0.0f ? "+" : "") + juce::String(corrCents, 1) + " cents")
            : "0.0 cents";
        g.drawText(cStr, pill.toNearestInt(), juce::Justification::centred, false);
    }

    void paintScrollingPitchGraph(juce::Graphics& g)
    {
        const auto& r = graphBox;
        g.setColour(juce::Colour(0xff080b10));
        g.fillRoundedRectangle(r, 6.0f);

        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(r.toNearestInt());

        // Determine dynamic vertical MIDI viewport centered smoothly around recent vocal notes
        float centerMidi = 60.0f;
        for (int i = traceCount - 1; i >= 0; --i)
        {
            if (traceBuf[static_cast<size_t>(i)].confidence > 0.25f)
            {
                centerMidi = traceBuf[static_cast<size_t>(i)].targetMidi;
                break;
            }
        }
        const float minMidi = std::floor(centerMidi - 8.0f);
        const float maxMidi = minMidi + 16.0f;

        const bool usingCustom = apvts.getRawParameterValue("pt_usemask")->load() > 0.5f;
        const int keyRoot = static_cast<int>(apvts.getRawParameterValue("pt_key")->load());
        const int scaleT  = static_cast<int>(apvts.getRawParameterValue("pt_scale")->load());
        const uint16_t mask = usingCustom
            ? static_cast<uint16_t>(apvts.getRawParameterValue("pt_mask")->load())
            : pitchdsp::VoxPitchProEngine::getScaleMask(keyRoot, scaleT);

        auto midiToY = [&](float m) -> float
        {
            const float norm = (maxMidi - m) / (maxMidi - minMidi);
            return r.getY() + norm * r.getHeight();
        };

        // Draw note lanes (in-scale notes subtly illuminated)
        g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
        for (int m = static_cast<int>(minMidi); m <= static_cast<int>(maxMidi); ++m)
        {
            const float yTop = midiToY(static_cast<float>(m) + 0.5f);
            const float yBot = midiToY(static_cast<float>(m) - 0.5f);
            const int pc = ((m % 12) + 12) % 12;
            const bool inScale = ((mask >> pc) & 1u) != 0;

            if (inScale)
            {
                g.setColour(juce::Colour(0x0c42d4f5));
                g.fillRect(r.getX(), yTop, r.getWidth(), yBot - yTop);
            }
            g.setColour(juce::Colour(0x14ffffff));
            g.drawHorizontalLine(static_cast<int>(yBot), r.getX(), r.getRight());

            g.setColour(inScale ? juce::Colour(0x99d8e2f0) : juce::Colour(0x44758094));
            g.drawText(midiToNoteName(static_cast<float>(m)),
                       static_cast<int>(r.getX() + 5), static_cast<int>(yTop), 32,
                       static_cast<int>(std::max(10.0f, yBot - yTop)), juce::Justification::centredLeft, false);
        }

        // Draw scrolling Input Pitch (Cyan) & Corrected Pitch (Gold) curves
        if (traceCount > 1)
        {
            juce::Path rawPath, corrPath;
            bool rawOpen = false, corrOpen = false;
            const float xStart = r.getX() + 40.0f;
            const float w = std::max(10.0f, r.getWidth() - 48.0f);

            for (int i = 0; i < traceCount; ++i)
            {
                const auto& pt = traceBuf[static_cast<size_t>(i)];
                const float t = static_cast<float>(i) / static_cast<float>(std::max(1, kTraceDisplayPts - 1));
                const float px = xStart + t * w;

                if (pt.confidence > 0.25f)
                {
                    const float ry = midiToY(pt.inputMidi);
                    const float cy = midiToY(pt.correctedMidi);
                    if (!rawOpen)  { rawPath.startNewSubPath(px, ry);  rawOpen = true; }
                    else           { rawPath.lineTo(px, ry); }
                    if (!corrOpen) { corrPath.startNewSubPath(px, cy); corrOpen = true; }
                    else           { corrPath.lineTo(px, cy); }
                }
                else
                {
                    rawOpen = false;
                    corrOpen = false;
                }
            }

            g.setColour(juce::Colour(0xaa42d4f5));
            g.strokePath(rawPath, juce::PathStrokeType(1.6f));

            g.setColour(juce::Colour(0xfff7cb59));
            g.strokePath(corrPath, juce::PathStrokeType(2.6f));
        }

        // Top-right legend
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.setColour(juce::Colour(0xff42d4f5));
        g.drawText("INPUT PITCH", static_cast<int>(r.getRight() - 188), static_cast<int>(r.getY() + 4), 85, 13, juce::Justification::centredRight, false);
        g.setColour(juce::Colour(0xfff7cb59));
        g.drawText("TUNED OUTPUT", static_cast<int>(r.getRight() - 96), static_cast<int>(r.getY() + 4), 88, 13, juce::Justification::centredRight, false);

        g.setColour(juce::Colour(0x44d9a441));
        g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.1f);
    }

    void paintInteractivePiano(juce::Graphics& g)
    {
        const auto& r = pianoBox;
        g.setColour(juce::Colour(0xff0d1017));
        g.fillRoundedRectangle(r, 5.0f);

        const bool usingCustom = apvts.getRawParameterValue("pt_usemask")->load() > 0.5f;
        const int keyRoot = static_cast<int>(apvts.getRawParameterValue("pt_key")->load());
        const int scaleT  = static_cast<int>(apvts.getRawParameterValue("pt_scale")->load());
        const uint16_t mask = usingCustom
            ? static_cast<uint16_t>(apvts.getRawParameterValue("pt_mask")->load())
            : pitchdsp::VoxPitchProEngine::getScaleMask(keyRoot, scaleT);

        const int activePc = (engine.getVoicedLevel() > 0.25f)
            ? (((static_cast<int>(std::round(engine.getTargetMidi())) % 12) + 12) % 12)
            : -1;

        // 7 White Keys: C(0), D(2), E(4), F(5), G(7), A(9), B(11)
        static constexpr int kWhitePcs[7] = { 0, 2, 4, 5, 7, 9, 11 };
        static const char*   kWhiteLbl[7] = { "C", "D", "E", "F", "G", "A", "B" };
        const float kw = (r.getWidth() - 8.0f) / 7.0f;

        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        for (int i = 0; i < 7; ++i)
        {
            const int pc = kWhitePcs[i];
            const bool on = ((mask >> pc) & 1u) != 0;
            const bool sung = (pc == activePc);
            juce::Rectangle<float> kr(r.getX() + 4.0f + i * kw + 1.5f, r.getY() + 3.0f, kw - 3.0f, r.getHeight() - 6.0f);

            g.setColour(sung ? juce::Colour(0xff42d4f5) : (on ? juce::Colour(0xffe9e4d8) : juce::Colour(0xff2c323d)));
            g.fillRoundedRectangle(kr, 3.0f);
            g.setColour(on ? juce::Colour(0xaa11141a) : juce::Colour(0xff6b7280));
            g.drawText(kWhiteLbl[i], kr.reduced(2.0f).toNearestInt(), juce::Justification::centredBottom, false);
        }

        // 5 Black Keys: C#(1), D#(3), F#(6), G#(8), A#(10)
        static constexpr int kBlackPcs[5] = { 1, 3, 6, 8, 10 };
        static constexpr float kBlackPos[5] = { 0.68f, 1.68f, 3.68f, 4.68f, 5.68f };
        static const char* kBlackLbl[5] = { "C#", "D#", "F#", "G#", "A#" };
        const float bw = kw * 0.60f;
        const float bh = (r.getHeight() - 6.0f) * 0.58f;

        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        for (int i = 0; i < 5; ++i)
        {
            const int pc = kBlackPcs[i];
            const bool on = ((mask >> pc) & 1u) != 0;
            const bool sung = (pc == activePc);
            juce::Rectangle<float> br(r.getX() + 4.0f + kBlackPos[i] * kw, r.getY() + 3.0f, bw, bh);

            g.setColour(sung ? juce::Colour(0xff42d4f5) : (on ? juce::Colour(0xffd9a441) : juce::Colour(0xff14171e)));
            g.fillRoundedRectangle(br, 3.0f);
            g.setColour(juce::Colour(0xff080a0e));
            g.drawRoundedRectangle(br, 3.0f, 1.0f);
            g.setColour(on || sung ? juce::Colour(0xff0d0f14) : juce::Colour(0xff5e6675));
            g.drawText(kBlackLbl[i], br.toNearestInt(), juce::Justification::centred, false);
        }
    }

    int hitTestPianoKey(juce::Point<float> pt) const noexcept
    {
        const auto& r = pianoBox;
        const float kw = (r.getWidth() - 8.0f) / 7.0f;
        static constexpr int kBlackPcs[5] = { 1, 3, 6, 8, 10 };
        static constexpr float kBlackPos[5] = { 0.68f, 1.68f, 3.68f, 4.68f, 5.68f };
        const float bw = kw * 0.60f;
        const float bh = (r.getHeight() - 6.0f) * 0.58f;

        // Check Black keys first (on top!)
        for (int i = 0; i < 5; ++i)
        {
            juce::Rectangle<float> br(r.getX() + 4.0f + kBlackPos[i] * kw, r.getY() + 3.0f, bw, bh);
            if (br.contains(pt))
                return kBlackPcs[i];
        }

        static constexpr int kWhitePcs[7] = { 0, 2, 4, 5, 7, 9, 11 };
        const int idx = std::clamp(static_cast<int>((pt.x - (r.getX() + 4.0f)) / kw), 0, 6);
        return kWhitePcs[idx];
    }

    static constexpr int kTraceDisplayPts = 220;

    juce::AudioProcessorValueTreeState& apvts;
    pitchdsp::VoxPitchProEngine& engine;
    std::array<pitchdsp::PitchTracePoint, kTraceDisplayPts> traceBuf {};
    int traceCount = 0;

    juce::Rectangle<float> displayRegion, meterBox, graphBox, pianoBox;
    std::array<juce::Rectangle<float>, 4> secRects {};

    juce::ComboBox keyBox, scaleBox, voiceBox, harm1Box, harm2Box;
    juce::Label    keyLbl, scaleLbl, voiceLbl, harm1Lbl, harm2Lbl;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> choiceAtts;

    juce::ToggleButton autoKeyBtn { "AUTO KEY" };
    juce::ToggleButton hqBtn      { "LIVE MODE (11ms)" };
    juce::ToggleButton classicBtn { "CLASSIC MODE" };
    juce::ToggleButton midiBtn    { "MIDI TARGET" };
    juce::ToggleButton formantBtn { "FORMANT LOCK" };
    juce::TextButton   resetScaleBtn { "RESET SCALE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> hqAtt, classicAtt, midiAtt, formantAtt;

    KnobItem retuneK, flexK, humanK;
    KnobItem throatK, formantK, transpK, detuneK;
    KnobItem natVibK, vibRateK, vibDepthK, vibOnsetK;
    KnobItem harmMixK, harmSprK, mixK, outK;
};

} // namespace pitchgui
