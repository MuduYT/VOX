#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "../ApexProcessor.h"
#include "../../Source/GUI/RackLookAndFeel.h"

namespace apexgui
{

// Interactive Real-Time FFT Spectrum & 6-Band Surgical Dynamic EQ Display ("DYN-EQ 6")
// Includes proper DAW beginChangeGesture/endChangeGesture automation support, Cleanup-macro-synced
// node hit-testing, hover/drag frequency+dB readout badge, scroll-wheel Q, and quick Low-Cut presets.
class ProEQ4Component : public juce::Component
{
public:
    explicit ProEQ4Component(ApexVocalSuiteProcessor& p)
        : proc(p),
          fft(apexdsp::SpectrumAnalyzerFIFO::kFftOrder),
          hannWindow(apexdsp::SpectrumAnalyzerFIFO::kFftSize, juce::dsp::WindowingFunction<float>::hann)
    {
        smoothedPreDb.fill(-90.0f);
        smoothedPostDb.fill(-90.0f);

        const char* lcLabels[5] = { "LC OFF", "60 Hz", "80 Hz", "100 Hz", "120 Hz" };
        const float lcFreqs[5]  = { 0.0f,     60.0f,   80.0f,   100.0f,   120.0f };
        for (int i = 0; i < 5; ++i)
        {
            auto& btn = quickLcBtns[static_cast<size_t>(i)];
            btn.setButtonText(lcLabels[i]);
            btn.setClickingTogglesState(false);
            btn.setTooltip("Quick Vocal Low-Cut Filter Preset");
            btn.onClick = [this, i, f = lcFreqs[i]]()
            {
                auto& apvts = proc.getAPVTS();
                if (i == 0)
                {
                    setParamAtomicGesture(apvts, "eq0_en", 0.0f);
                }
                else
                {
                    setParamAtomicGesture(apvts, "eq0_en", 1.0f);
                    setParamAtomicGesture(apvts, "eq0_shape", 0.0f);
                    setParamAtomicGesture(apvts, "eq0_freq", f);
                }
                selectBand(0);
            };
            addAndMakeVisible(btn);
        }

        for (int b = 0; b < 6; ++b)
        {
            auto& btn = bandSelBtns[static_cast<size_t>(b)];
            btn.setButtonText("BAND " + juce::String(b + 1));
            btn.setClickingTogglesState(false);
            btn.onClick = [this, b]() { selectBand(b); };
            addAndMakeVisible(btn);
        }

        addAndMakeVisible(bandEnableBtn);
        bandShapeBox.addItemList({ "Low-Cut", "Low-Shelf", "Bell", "High-Shelf", "High-Cut" }, 1);
        bandSlopeBox.addItemList({ "12 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" }, 1);
        addAndMakeVisible(bandShapeBox);
        addAndMakeVisible(bandSlopeBox);

        initStripKnob(freqKnob,   freqLbl,   "FREQ (Hz)");
        initStripKnob(gainKnob,   gainLbl,   "STATIC dB");
        initStripKnob(qKnob,      qLbl,      "Q FACTOR");
        initStripKnob(dynKnob,    dynLbl,    "DYN RANGE dB");
        initStripKnob(threshKnob, threshLbl, "DYN THRESH");

        selectBand(2);
    }

    ~ProEQ4Component() override
    {
        endDragGestureIfActive();
    }

    void tickSpectrumAndRepaint()
    {
        pullAndSmoothFft(proc.getPreEqFifo(), smoothedPreDb);
        pullAndSmoothFft(proc.getPostEqFifo(), smoothedPostDb);

        auto& apvts = proc.getAPVTS();
        const bool lcOn = apvts.getRawParameterValue("eq0_en")->load() > 0.5f;
        const float lcF = apvts.getRawParameterValue("eq0_freq")->load();
        const float kLcTargets[5] = { 0.0f, 60.0f, 80.0f, 100.0f, 120.0f };
        for (int i = 0; i < 5; ++i)
        {
            const bool active = (i == 0) ? !lcOn : (lcOn && std::abs(lcF - kLcTargets[i]) < 4.5f);
            quickLcBtns[static_cast<size_t>(i)].setToggleState(active, juce::dontSendNotification);
        }

        for (int b = 0; b < 6; ++b)
            bandSelBtns[static_cast<size_t>(b)].setToggleState(b == selectedBand, juce::dontSendNotification);

        repaint(graphArea.expanded(6.0f).toNearestInt());
    }

    void selectBand(int bandIdx)
    {
        selectedBand = std::clamp(bandIdx, 0, 5);
        auto& apvts = proc.getAPVTS();
        const juce::String pre = "eq" + juce::String(selectedBand) + "_";

        enAtt.reset(); shapeAtt.reset(); slopeAtt.reset();
        freqAtt.reset(); gainAtt.reset(); qAtt.reset(); dynAtt.reset(); threshAtt.reset();

        enAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, pre + "en", bandEnableBtn);
        shapeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, pre + "shape", bandShapeBox);
        slopeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, pre + "slope", bandSlopeBox);
        auto bindK = [&](std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att,
                         const juce::String& id, juce::Slider& s)
        {
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, id, s);
            if (auto* rp = apvts.getParameter(id))
                s.setDoubleClickReturnValue(true, static_cast<double>(rp->convertFrom0to1(rp->getDefaultValue())));
        };
        bindK(freqAtt,   pre + "freq",   freqKnob);
        bindK(gainAtt,   pre + "gain",   gainKnob);
        bindK(qAtt,      pre + "q",      qKnob);
        bindK(dynAtt,    pre + "dyn",    dynKnob);
        bindK(threshAtt, pre + "thresh", threshKnob);

        repaint();
    }

    void resized() override
    {
        auto b = getLocalBounds().reduced(12, 8);
        auto topRow = b.removeFromTop(28);
        topRow.removeFromLeft(290);
        for (int i = 0; i < 5; ++i)
            quickLcBtns[static_cast<size_t>(i)].setBounds(topRow.removeFromLeft(68).reduced(2, 1));
        topRow.removeFromLeft(14);
        for (int i = 0; i < 6; ++i)
            bandSelBtns[static_cast<size_t>(i)].setBounds(topRow.removeFromLeft(66).reduced(2, 1));

        b.removeFromTop(6);
        auto bottomStrip = b.removeFromBottom(112);
        b.removeFromBottom(8);
        graphArea = b.toFloat();

        auto leftCtrl = bottomStrip.removeFromLeft(210);
        bandEnableBtn.setBounds(leftCtrl.removeFromTop(28).reduced(4, 2));
        leftCtrl.removeFromTop(4);
        bandShapeBox.setBounds(leftCtrl.removeFromTop(32).reduced(4, 2));
        leftCtrl.removeFromTop(4);
        bandSlopeBox.setBounds(leftCtrl.removeFromTop(32).reduced(4, 2));

        const int knobW = bottomStrip.getWidth() / 5;
        auto placeK = [&](juce::Slider& s, juce::Label& l)
        {
            auto col = bottomStrip.removeFromLeft(knobW).reduced(4, 0);
            l.setBounds(col.removeFromTop(15));
            s.setBounds(col);
        };
        placeK(freqKnob, freqLbl);
        placeK(gainKnob, gainLbl);
        placeK(qKnob, qLbl);
        placeK(dynKnob, dynLbl);
        placeK(threshKnob, threshLbl);
    }

    void paint(juce::Graphics& g) override
    {
        g.setColour(juce::Colour(0xfff4d078));
        g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
        g.drawText("DYN-EQ 6 // SURGICAL SPECTRUM", 18, 10, 275, 24, juce::Justification::centredLeft, false);

        if (graphArea.getWidth() < 50.0f || graphArea.getHeight() < 50.0f)
            return;

        g.setColour(juce::Colour(0xff090b10));
        g.fillRoundedRectangle(graphArea, 6.0f);

        juce::Graphics::ScopedSaveState clipState(g);
        g.reduceClipRegion(graphArea.toNearestInt());

        static constexpr float kGridFreqs[] = { 30.f, 60.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f };
        static const char*     kGridLbls[]  = { "30", "60", "100", "200", "500", "1k",   "2k",   "5k",   "10k" };
        g.setFont(juce::FontOptions(9.5f, juce::Font::plain));
        for (size_t i = 0; i < std::size(kGridFreqs); ++i)
        {
            const float gx = freqToX(kGridFreqs[i]);
            g.setColour(juce::Colour(0x1fffffff));
            g.drawVerticalLine(static_cast<int>(gx), graphArea.getY(), graphArea.getBottom());
            g.setColour(juce::Colour(0x88a8b2c4));
            g.drawText(kGridLbls[i], static_cast<int>(gx - 16.0f), static_cast<int>(graphArea.getBottom() - 15.0f),
                       32, 13, juce::Justification::centred, false);
        }

        struct ZoneHint { float f1, f2; const char* name; };
        static constexpr ZoneHint kZones[] = {
            { 20.f,   110.f,  "SUB / RUMBLE" },
            { 180.f,  330.f,  "MUD (200-300)" },
            { 400.f,  650.f,  "BOXY (500Hz)" },
            { 2000.f, 4800.f, "PRESENCE / BITE" },
            { 5500.f, 9500.f, "SIBILANCE" },
            { 10000.f,20000.f,"SILK AIR" }
        };
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        for (const auto& z : kZones)
        {
            const float x1 = freqToX(z.f1);
            const float x2 = freqToX(z.f2);
            g.setColour(juce::Colour(0x10d9a441));
            g.fillRect(x1, graphArea.getY(), x2 - x1 - 1.0f, 15.0f);
            g.setColour(juce::Colour(0x88d8c69e));
            g.drawText(z.name, static_cast<int>(x1), static_cast<int>(graphArea.getY() + 1.0f),
                       static_cast<int>(x2 - x1), 13, juce::Justification::centred, false);
        }

        for (int db : { 12, 6, 0, -6, -12 })
        {
            const float gy = gainToY(static_cast<float>(db));
            g.setColour(db == 0 ? juce::Colour(0x48ffffff) : juce::Colour(0x18ffffff));
            g.drawHorizontalLine(static_cast<int>(gy), graphArea.getX(), graphArea.getRight());
            g.setColour(juce::Colour(0x77a8b2c4));
            g.drawText((db > 0 ? "+" : "") + juce::String(db),
                       static_cast<int>(graphArea.getX() + 4.0f), static_cast<int>(gy - 11.0f), 28, 11,
                       juce::Justification::centredLeft, false);
        }

        drawFftTrace(g, smoothedPreDb,  juce::Colour(0x447b889e), juce::Colour(0x107b889e));
        drawFftTrace(g, smoothedPostDb, juce::Colour(0x9948c9b0), juce::Colour(0x2648c9b0));

        const float macCleanScale = getCleanupMacroScale();
        const auto eqP = proc.buildCurrentProEqParams(macCleanScale);
        const int numPts = static_cast<int>(graphArea.getWidth() / 2.5f);
        juce::Path staticCurve, dynCurve, dynFill;

        for (int i = 0; i <= numPts; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numPts);
            const float px = graphArea.getX() + t * graphArea.getWidth();
            const double fHz = xToFreq(px);

            float sumStaticDb = 0.0f;
            float sumLiveDb   = 0.0f;
            for (int b = 0; b < 6; ++b)
            {
                const auto& bp = eqP.bands[static_cast<size_t>(b)];
                sumStaticDb += apexdsp::DynamicProEQ::evaluateBandMagnitudeDb(bp, fHz, 0.0f);
                sumLiveDb   += apexdsp::DynamicProEQ::evaluateBandMagnitudeDb(bp, fHz, proc.getProEqBandDynDb(b));
            }

            const float sy = gainToY(sumStaticDb);
            const float dy = gainToY(sumLiveDb);

            if (i == 0)
            {
                staticCurve.startNewSubPath(px, sy);
                dynCurve.startNewSubPath(px, dy);
                dynFill.startNewSubPath(px, sy);
            }
            else
            {
                staticCurve.lineTo(px, sy);
                dynCurve.lineTo(px, dy);
                dynFill.lineTo(px, dy);
            }
        }

        dynFill.lineTo(graphArea.getRight(), gainToY(0.0f));
        dynFill.lineTo(graphArea.getX(), gainToY(0.0f));
        dynFill.closeSubPath();

        g.setColour(juce::Colour(0x1ff5b038));
        g.fillPath(dynFill);

        g.setColour(juce::Colour(0xddff6b4a));
        g.strokePath(dynCurve, juce::PathStrokeType(1.8f));

        g.setColour(juce::Colour(0xfff7cb59));
        g.strokePath(staticCurve, juce::PathStrokeType(2.4f));

        for (int b = 0; b < 6; ++b)
        {
            const auto& bp = eqP.bands[static_cast<size_t>(b)];
            const juce::Colour bCol = getBandColour(b);
            const float nx = freqToX(bp.freqHz);
            const bool isCut = (bp.shape == apexdsp::DynamicProEQ::BandShape::LowCut
                             || bp.shape == apexdsp::DynamicProEQ::BandShape::HighCut);
            const float ny = isCut ? gainToY(0.0f) : gainToY(bp.gainDb);
            const bool isSel = (b == selectedBand);

            if (!isCut && std::abs(bp.dynRangeDb) > 0.1f && bp.enabled)
            {
                const float dynTargetY = gainToY(bp.gainDb + bp.dynRangeDb);
                const float liveY      = gainToY(bp.gainDb + proc.getProEqBandDynDb(b));
                g.setColour(bCol.withAlpha(0.38f));
                g.drawLine(nx, ny, nx, dynTargetY, 2.0f);
                g.drawHorizontalLine(static_cast<int>(dynTargetY), nx - 5.0f, nx + 5.0f);
                g.setColour(juce::Colour(0xffff6b4a));
                g.fillEllipse(nx - 3.5f, liveY - 3.5f, 7.0f, 7.0f);
            }

            if (isSel)
            {
                g.setColour(bCol.withAlpha(0.28f));
                g.fillEllipse(nx - 14.0f, ny - 14.0f, 28.0f, 28.0f);
            }

            g.setColour(bp.enabled ? bCol : juce::Colour(0xff4a505c));
            g.fillEllipse(nx - 9.0f, ny - 9.0f, 18.0f, 18.0f);
            g.setColour(isSel ? juce::Colours::white : juce::Colour(0xaa000000));
            g.drawEllipse(nx - 9.0f, ny - 9.0f, 18.0f, 18.0f, isSel ? 2.0f : 1.0f);

            g.setColour(bp.enabled ? juce::Colour(0xff0d0f14) : juce::Colour(0xffb0b6c2));
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(juce::String(b + 1), static_cast<int>(nx - 8.0f), static_cast<int>(ny - 8.0f),
                       16, 16, juce::Justification::centred, false);

            // Live floating surgical badge when dragging a band node
            if (b == draggingBand)
            {
                const juce::String fStr = (bp.freqHz >= 1000.0f) ? (juce::String(bp.freqHz * 0.001f, 2) + " kHz")
                                                                 : (juce::String(static_cast<int>(bp.freqHz)) + " Hz");
                const juce::String gStr = isCut ? ("Q " + juce::String(bp.q, 2))
                                                : ((bp.gainDb >= 0.0f ? "+" : "") + juce::String(bp.gainDb, 1) + " dB  |  Q " + juce::String(bp.q, 2));
                const float bx = std::clamp(nx - 66.0f, graphArea.getX() + 6.0f, graphArea.getRight() - 138.0f);
                const float by = (ny > graphArea.getY() + 48.0f) ? (ny - 38.0f) : (ny + 16.0f);
                juce::Rectangle<float> pill(bx, by, 132.0f, 22.0f);
                g.setColour(juce::Colour(0xdd10141c));
                g.fillRoundedRectangle(pill, 4.0f);
                g.setColour(bCol);
                g.drawRoundedRectangle(pill, 4.0f, 1.0f);
                g.setColour(juce::Colours::white);
                g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
                g.drawText(fStr + "  " + gStr, pill.toNearestInt(), juce::Justification::centred, false);
            }
        }

        g.setColour(juce::Colour(0x44d9a441));
        g.drawRoundedRectangle(graphArea.reduced(0.5f), 6.0f, 1.2f);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        endDragGestureIfActive();
        const int hit = findNearestNode(e.position, 20.0f);
        if (hit >= 0)
        {
            selectBand(hit);
            auto& apvts = proc.getAPVTS();
            if (e.getNumberOfClicks() >= 2)
            {
                const juce::String id = "eq" + juce::String(hit) + "_en";
                const bool cur = apvts.getRawParameterValue(id)->load() > 0.5f;
                setParamAtomicGesture(apvts, id, cur ? 0.0f : 1.0f);
                return;
            }

            draggingBand = hit;
            const juce::String pre = "eq" + juce::String(draggingBand) + "_";
            dragFreqParam = apvts.getParameter(pre + "freq");
            const int shape = static_cast<int>(apvts.getRawParameterValue(pre + "shape")->load());
            dragGainParam = (shape != 0 && shape != 4) ? apvts.getParameter(pre + "gain") : nullptr;
            if (dragFreqParam != nullptr) dragFreqParam->beginChangeGesture();
            if (dragGainParam != nullptr) dragGainParam->beginChangeGesture();
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (draggingBand < 0)
            return;

        if (dragFreqParam != nullptr)
        {
            const float newFreq = static_cast<float>(xToFreq(e.position.x));
            dragFreqParam->setValueNotifyingHost(dragFreqParam->convertTo0to1(newFreq));
        }
        if (dragGainParam != nullptr)
        {
            // Account for Cleanup Macro scale on negative gains so cursor stays pinned to node!
            const float scale = std::max(0.15f, getCleanupMacroScale());
            const float targetVisDb = yToGain(e.position.y);
            const float rawDb = (targetVisDb < 0.0f) ? (targetVisDb / scale) : targetVisDb;
            dragGainParam->setValueNotifyingHost(dragGainParam->convertTo0to1(std::clamp(rawDb, -18.0f, 18.0f)));
        }
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        endDragGestureIfActive();
    }

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        const int hit = findNearestNode(e.position, 32.0f);
        const int target = (hit >= 0) ? hit : selectedBand;
        if (target < 0 || !graphArea.contains(e.position))
            return;

        auto& apvts = proc.getAPVTS();
        const juce::String qId = "eq" + juce::String(target) + "_q";
        const float curQ = apvts.getRawParameterValue(qId)->load();
        const float dir = wheel.isReversed ? -wheel.deltaY : wheel.deltaY;
        const float nextQ = std::clamp(curQ * (1.0f + dir * 0.35f), 0.25f, 10.0f);
        setParamAtomicGesture(apvts, qId, nextQ);
    }

private:
    float getCleanupMacroScale() const noexcept
    {
        const float macCleanRaw = proc.getAPVTS().getRawParameterValue("mac_cleanup")->load();
        return (macCleanRaw <= 50.0f) ? (macCleanRaw / 50.0f)
                                      : (1.0f + ((macCleanRaw - 50.0f) / 50.0f) * 0.80f);
    }

    void endDragGestureIfActive()
    {
        if (dragFreqParam != nullptr) { dragFreqParam->endChangeGesture(); dragFreqParam = nullptr; }
        if (dragGainParam != nullptr) { dragGainParam->endChangeGesture(); dragGainParam = nullptr; }
        draggingBand = -1;
    }

    static juce::Colour getBandColour(int b) noexcept
    {
        static const juce::uint32 kCols[6] = {
            0xffe5534b, 0xfff09336, 0xfff5cb42, 0xff48c98a, 0xff4aa8ff, 0xffc07cff
        };
        return juce::Colour(kCols[std::clamp(b, 0, 5)]);
    }

    static void setParamAtomicGesture(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float plainVal)
    {
        if (auto* p = apvts.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(plainVal));
            p->endChangeGesture();
        }
    }

    void initStripKnob(juce::Slider& s, juce::Label& l, const juce::String& title)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 15);
        s.getProperties().set("knobStyle", static_cast<int>(voxgui::KnobStyle::SilverFluted));
        s.getProperties().set("accentHex", "fff7cb59");
        addAndMakeVisible(s);

        l.setText(title, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        l.setColour(juce::Label::textColourId, juce::Colour(0xffcbd2df));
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
        const float norm = (18.0f - std::clamp(db, -18.0f, 18.0f)) / 36.0f;
        return graphArea.getY() + norm * graphArea.getHeight();
    }

    float yToGain(float py) const noexcept
    {
        const float norm = std::clamp((py - graphArea.getY()) / std::max(1.0f, graphArea.getHeight()), 0.0f, 1.0f);
        return 18.0f - norm * 36.0f;
    }

    int findNearestNode(juce::Point<float> pt, float maxDist) const noexcept
    {
        if (!graphArea.contains(pt))
            return -1;
        const auto eqP = proc.buildCurrentProEqParams(getCleanupMacroScale());
        int best = -1;
        float bestD = maxDist;
        for (int b = 0; b < 6; ++b)
        {
            const auto& bp = eqP.bands[static_cast<size_t>(b)];
            const bool isCut = (bp.shape == apexdsp::DynamicProEQ::BandShape::LowCut
                             || bp.shape == apexdsp::DynamicProEQ::BandShape::HighCut);
            const juce::Point<float> np(freqToX(bp.freqHz), isCut ? gainToY(0.0f) : gainToY(bp.gainDb));
            const float d = np.getDistanceFrom(pt);
            if (d < bestD)
            {
                bestD = d;
                best = b;
            }
        }
        return best;
    }

    void pullAndSmoothFft(apexdsp::SpectrumAnalyzerFIFO& fifo,
                          std::array<float, apexdsp::SpectrumAnalyzerFIFO::kFftSize / 2>& smoothedBins)
    {
        std::array<float, apexdsp::SpectrumAnalyzerFIFO::kFftSize * 2> fftBuf {};
        if (fifo.pullLatestBlock(fftBuf.data()))
        {
            hannWindow.multiplyWithWindowingTable(fftBuf.data(), apexdsp::SpectrumAnalyzerFIFO::kFftSize);
            fft.performFrequencyOnlyForwardTransform(fftBuf.data());

            constexpr float invScale = 2.0f / static_cast<float>(apexdsp::SpectrumAnalyzerFIFO::kFftSize);
            for (size_t bin = 1; bin < smoothedBins.size(); ++bin)
            {
                const float mag = fftBuf[bin] * invScale;
                const float tiltDb = 3.0f * std::log2(std::max(1.0f, static_cast<float>(bin) / 22.0f));
                const float db = std::clamp(voxdsp::linToDbF(mag) + tiltDb, -90.0f, 6.0f);
                smoothedBins[bin] = (db > smoothedBins[bin]) ? (0.45f * smoothedBins[bin] + 0.55f * db)
                                                             : (0.82f * smoothedBins[bin] + 0.18f * db);
            }
        }
        else
        {
            for (auto& v : smoothedBins)
                v = std::max(-90.0f, v - 0.8f);
        }
    }

    void drawFftTrace(juce::Graphics& g,
                      const std::array<float, apexdsp::SpectrumAnalyzerFIFO::kFftSize / 2>& bins,
                      juce::Colour strokeCol, juce::Colour fillCol)
    {
        const double sr = std::max(8000.0, proc.getSampleRate());
        juce::Path p;
        bool started = false;

        constexpr int numSteps = 160;
        for (int i = 0; i <= numSteps; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numSteps);
            const float px = graphArea.getX() + t * graphArea.getWidth();
            const double fHz = xToFreq(px);
            const double binF = fHz * apexdsp::SpectrumAnalyzerFIFO::kFftSize / sr;
            const int b0 = std::clamp(static_cast<int>(binF), 1, static_cast<int>(bins.size()) - 2);
            const float frac = static_cast<float>(binF - b0);
            const float specDb = bins[static_cast<size_t>(b0)] * (1.0f - frac) + bins[static_cast<size_t>(b0 + 1)] * frac;

            const float normY = std::clamp((-6.0f - specDb) / 72.0f, 0.0f, 1.0f);
            const float py = graphArea.getY() + 18.0f + normY * (graphArea.getHeight() - 18.0f);

            if (!started) { p.startNewSubPath(px, py); started = true; }
            else          { p.lineTo(px, py); }
        }

        juce::Path fillP = p;
        fillP.lineTo(graphArea.getRight(), graphArea.getBottom());
        fillP.lineTo(graphArea.getX(), graphArea.getBottom());
        fillP.closeSubPath();

        g.setColour(fillCol);
        g.fillPath(fillP);
        g.setColour(strokeCol);
        g.strokePath(p, juce::PathStrokeType(1.3f));
    }

    ApexVocalSuiteProcessor& proc;
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> hannWindow;
    std::array<float, apexdsp::SpectrumAnalyzerFIFO::kFftSize / 2> smoothedPreDb {};
    std::array<float, apexdsp::SpectrumAnalyzerFIFO::kFftSize / 2> smoothedPostDb {};

    juce::Rectangle<float> graphArea;
    int selectedBand = 2;
    int draggingBand = -1;
    juce::RangedAudioParameter* dragFreqParam = nullptr;
    juce::RangedAudioParameter* dragGainParam = nullptr;

    std::array<juce::ToggleButton, 5> quickLcBtns;
    std::array<juce::ToggleButton, 6> bandSelBtns;
    juce::ToggleButton bandEnableBtn { "BAND ENABLED" };
    juce::ComboBox bandShapeBox, bandSlopeBox;
    juce::Slider freqKnob, gainKnob, qKnob, dynKnob, threshKnob;
    juce::Label  freqLbl,  gainLbl,  qLbl,  dynLbl,  threshLbl;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> shapeAtt, slopeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> freqAtt, gainAtt, qAtt, dynAtt, threshAtt;
};

} // namespace apexgui
