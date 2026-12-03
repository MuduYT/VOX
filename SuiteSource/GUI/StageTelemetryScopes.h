#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../ApexProcessor.h"
#include <array>
#include <cmath>
#include <algorithm>

namespace apexgui
{

// Live DSP-driven Gate Telemetry Scope:
// Shows OPEN / HOLD / CLOSED state badge, Sidechain Detector level vs Open Threshold & Close Hysteresis
// markers, and a rolling 96-frame Open/Close Attenuation trajectory.
class GateScopeComponent : public juce::Component
{
public:
    explicit GateScopeComponent(ApexVocalSuiteProcessor& processor)
        : proc(processor)
    {
        attenHist.fill(0.0f);
        setInterceptsMouseClicks(false, false);
    }

    void tick()
    {
        detDb   = proc.getGateInputDb();
        attenDb = std::max(0.0f, proc.getGateAttenDb());
        isOpen  = proc.getGateOpen();
        isHold  = proc.getGateHolding();

        attenHist[static_cast<size_t>(histPos)] = attenDb;
        histPos = (histPos + 1) % static_cast<int>(attenHist.size());
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(juce::Colour(0xff0b1017));
        g.fillRoundedRectangle(b, 5.0f);

        auto& apvts = proc.getAPVTS();
        const bool bypassed = apvts.getRawParameterValue("gate_bypass")->load() > 0.5f;
        const float thrDb   = apvts.getRawParameterValue("gate_thresh")->load();
        const float closeDb = thrDb - 4.5f;
        const float rangeDb = std::max(6.0f, apvts.getRawParameterValue("gate_range")->load());
        const float holdMs  = apvts.getRawParameterValue("gate_hold")->load();

        auto area = getLocalBounds().reduced(8, 5);
        auto hdr  = area.removeFromTop(14);
        auto foot = area.removeFromBottom(12);
        area.removeFromTop(3);
        area.removeFromBottom(3);

        // State pill: OPEN / HOLD / CLOSED
        const juce::String stateTxt = bypassed ? "BYPASS" : (isHold ? "HOLD" : (isOpen ? "OPEN" : "CLOSED"));
        const juce::Colour stateCol = bypassed ? juce::Colour(0xff5f6773)
                                    : (isHold  ? juce::Colour(0xfff5b038)
                                    : (isOpen  ? juce::Colour(0xff42c690) : juce::Colour(0xffe85d4a)));

        g.setFont(juce::FontOptions(8.4f, juce::Font::bold));
        g.setColour(juce::Colour(0x999cb4cc));
        g.drawText("GATE DETECTOR & TRAJECTORY", hdr, juce::Justification::centredLeft, false);

        auto badge = hdr.removeFromRight(52).toFloat();
        g.setColour(stateCol.withAlpha(0.22f));
        g.fillRoundedRectangle(badge, 3.0f);
        g.setColour(stateCol);
        g.drawRoundedRectangle(badge, 3.0f, 1.0f);
        g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
        g.drawText(stateTxt, badge.toNearestInt(), juce::Justification::centred, false);

        // Left vertical detector bar (-72..0 dB) with OPEN THR & CLOSE HYS markers
        auto detRect = area.removeFromLeft(28).toFloat();
        area.removeFromLeft(6);
        auto trajRect = area.toFloat();

        g.setColour(juce::Colour(0xff131922));
        g.fillRoundedRectangle(detRect, 3.0f);

        auto dbToY = [&](float db) noexcept -> float
        {
            const float norm = juce::jlimit(0.0f, 1.0f, (0.0f - db) / 72.0f);
            return detRect.getY() + 2.0f + norm * (detRect.getHeight() - 4.0f);
        };

        const float detY = dbToY(detDb);
        g.setColour(bypassed ? juce::Colour(0x4442c690) : stateCol.withAlpha(0.85f));
        g.fillRect(juce::Rectangle<float>(detRect.getX() + 2.0f, detY,
                                          detRect.getWidth() - 4.0f,
                                          std::max(0.0f, detRect.getBottom() - 2.0f - detY)));

        // Open Threshold line (cyan) & Hysteresis Close line (amber dashed)
        const float openY  = dbToY(thrDb);
        const float closeY = dbToY(closeDb);
        g.setColour(juce::Colour(0xff42d4f5));
        g.drawLine(detRect.getX() + 1.0f, openY, detRect.getRight() - 1.0f, openY, 1.4f);
        g.setColour(juce::Colour(0xccf5b038));
        g.drawLine(detRect.getX() + 3.0f, closeY, detRect.getRight() - 3.0f, closeY, 1.0f);

        // Rolling Attenuation Trajectory (0 dB = top / open, -rangeDb = bottom / closed)
        g.setColour(juce::Colour(0xff0e141d));
        g.fillRoundedRectangle(trajRect, 3.0f);
        g.setColour(juce::Colour(0x18ffffff));
        g.drawHorizontalLine(static_cast<int>(trajRect.getCentreY()), trajRect.getX() + 2.0f, trajRect.getRight() - 2.0f);

        juce::Path path;
        const int n = static_cast<int>(attenHist.size());
        for (int i = 0; i < n; ++i)
        {
            const int idx = (histPos + i) % n;
            const float t = static_cast<float>(i) / static_cast<float>(n - 1);
            const float x = trajRect.getX() + t * trajRect.getWidth();
            const float norm = juce::jlimit(0.0f, 1.0f, attenHist[static_cast<size_t>(idx)] / rangeDb);
            const float y = trajRect.getY() + 2.0f + norm * (trajRect.getHeight() - 4.0f);
            if (i == 0) path.startNewSubPath(x, y);
            else        path.lineTo(x, y);
        }

        juce::Path fillP(path);
        fillP.lineTo(trajRect.getRight(), trajRect.getY() + 1.0f);
        fillP.lineTo(trajRect.getX(), trajRect.getY() + 1.0f);
        fillP.closeSubPath();
        g.setColour(bypassed ? juce::Colour(0x1842c690) : juce::Colour(0x2e42c690));
        g.fillPath(fillP);
        g.setColour(bypassed ? juce::Colour(0x668fa0b5) : juce::Colour(0xff42c690));
        g.strokePath(path, juce::PathStrokeType(1.4f));

        g.setFont(juce::FontOptions(7.6f, juce::Font::plain));
        g.setColour(juce::Colour(0xff96a6bc));
        const juce::String detStr = (detDb <= -90.0f) ? "-inf" : (juce::String(detDb, 0) + "dB");
        g.drawText("DET " + detStr + "  THR " + juce::String(thrDb, 0) + "dB  HOLD "
                   + juce::String(juce::roundToInt(holdMs)) + "ms  ATT -" + juce::String(attenDb, 1) + "dB",
                   foot, juce::Justification::centredLeft, false);

        g.setColour(juce::Colour(0x28ffffff));
        g.drawRoundedRectangle(b, 5.0f, 1.0f);
    }

private:
    ApexVocalSuiteProcessor& proc;
    std::array<float, 96> attenHist {};
    int histPos = 0;
    float detDb = -96.0f;
    float attenDb = 0.0f;
    bool isOpen = true;
    bool isHold = false;
};

// Live DSP-driven Preamp Peak, Peak-Hold & Prominent CLIP Lamp Display:
// Clickable to clear latched CLIP hold immediately.
class PreampTelemetryComponent : public juce::Component,
                                 public juce::SettableTooltipClient
{
public:
    explicit PreampTelemetryComponent(ApexVocalSuiteProcessor& processor)
        : proc(processor)
    {
        setTooltip("Live Preamp Input/Output Peak, Peak-Hold & Clip Monitor (Click to reset Peak/Clip hold)");
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        inHoldDb = -96.0f;
        outHoldDb = -96.0f;
        clipHoldFrames = 0;
        repaint();
    }

    void tick()
    {
        inPeakDb  = proc.getPreampInputPeakDb();
        outPeakDb = proc.getPreampOutputPeakDb();
        satNorm   = juce::jlimit(0.0f, 1.0f, proc.getPreampSat());

        inHoldDb  = std::max(inHoldDb - 0.18f, inPeakDb);
        outHoldDb = std::max(outHoldDb - 0.18f, outPeakDb);

        if (proc.getPreampClipping())
            clipHoldFrames = 55; // ~1.8s prominent latch so brief overs are never missed!
        else if (clipHoldFrames > 0)
            --clipHoldFrames;

        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(juce::Colour(0xff0b1017));
        g.fillRoundedRectangle(b, 5.0f);

        const bool bypassed = proc.getAPVTS().getRawParameterValue("pre_bypass")->load() > 0.5f;
        const bool clipLit  = !bypassed && (clipHoldFrames > 0);

        auto area = getLocalBounds().reduced(8, 6);
        auto hdr  = area.removeFromTop(18);
        area.removeFromTop(5);

        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.setColour(juce::Colour(0x99b8c6db));
        g.drawText("STAGE PEAKS & CLIP", hdr, juce::Justification::centredLeft, false);

        // Prominent CLIP lamp badge
        auto clipBox = hdr.removeFromRight(62).toFloat();
        g.setColour(clipLit ? juce::Colour(0xffff2e24) : juce::Colour(0xff2a1718));
        g.fillRoundedRectangle(clipBox, 3.5f);
        g.setColour(clipLit ? juce::Colours::white : juce::Colour(0xff7d5c5c));
        g.drawRoundedRectangle(clipBox, 3.5f, 1.0f);
        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.drawText(clipLit ? "! CLIP !" : "CLIP OK", clipBox.toNearestInt(), juce::Justification::centred, false);

        auto drawHorizPeakBar = [&](juce::Rectangle<int> row, const char* lbl, float curDb, float holdDb, juce::Colour col)
        {
            auto topRow = row.removeFromTop(13);
            g.setFont(juce::FontOptions(7.8f, juce::Font::bold));
            g.setColour(juce::Colour(0xffaab6c8));
            g.drawText(lbl, topRow, juce::Justification::centredLeft, false);
            const juce::String pkTxt = (holdDb <= -90.0f) ? "-inf dB" : (juce::String(holdDb, 1) + " dB pk");
            g.setColour(holdDb > -0.5f ? juce::Colour(0xffff5c4d) : juce::Colour(0xffd6deeb));
            g.drawText(pkTxt, topRow, juce::Justification::centredRight, false);

            auto bar = row.removeFromTop(12).toFloat();
            g.setColour(juce::Colour(0xff141b24));
            g.fillRoundedRectangle(bar, 2.5f);

            const float curNorm  = bypassed ? 0.0f : juce::jlimit(0.0f, 1.0f, (curDb + 48.0f) / 48.0f);
            const float holdNorm = bypassed ? 0.0f : juce::jlimit(0.0f, 1.0f, (holdDb + 48.0f) / 48.0f);

            if (curNorm > 0.005f)
            {
                g.setColour(col);
                g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * curNorm), 2.5f);
            }
            if (holdNorm > 0.01f)
            {
                const float hx = bar.getX() + bar.getWidth() * holdNorm;
                g.setColour(holdDb > -0.5f ? juce::Colour(0xffff3b30) : juce::Colours::white);
                g.drawLine(hx, bar.getY(), hx, bar.getBottom(), 1.8f);
            }
        };

        drawHorizPeakBar(area.removeFromTop(30), "IN DRIVE",  inPeakDb,  inHoldDb,  juce::Colour(0xff48c98a));
        area.removeFromTop(6);
        drawHorizPeakBar(area.removeFromTop(30), "OUT STAGE", outPeakDb, outHoldDb, juce::Colour(0xfff39c38));
        area.removeFromTop(6);

        // Harmonic Drive Density Bar
        auto satRow = area.removeFromTop(28);
        auto satTop = satRow.removeFromTop(13);
        g.setFont(juce::FontOptions(7.8f, juce::Font::bold));
        g.setColour(juce::Colour(0xffaab6c8));
        g.drawText("HARMONIC THD", satTop, juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xfff5c964));
        g.drawText(juce::String(juce::roundToInt(satNorm * 100.0f)) + "%", satTop, juce::Justification::centredRight, false);

        auto satBar = satRow.removeFromTop(11).toFloat();
        g.setColour(juce::Colour(0xff141b24));
        g.fillRoundedRectangle(satBar, 2.5f);
        if (!bypassed && satNorm > 0.005f)
        {
            juce::ColourGradient grad(juce::Colour(0xfff5b038), satBar.getX(), satBar.getY(),
                                      juce::Colour(0xffff5238), satBar.getRight(), satBar.getY(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(satBar.withWidth(satBar.getWidth() * satNorm), 2.5f);
        }

        g.setColour(clipLit ? juce::Colour(0xaaee3b30) : juce::Colour(0x28ffffff));
        g.drawRoundedRectangle(b, 5.0f, 1.0f);
    }

private:
    ApexVocalSuiteProcessor& proc;
    float inPeakDb  = -96.0f, outPeakDb  = -96.0f;
    float inHoldDb  = -96.0f, outHoldDb  = -96.0f;
    float satNorm   = 0.0f;
    int clipHoldFrames = 0;
};

} // namespace apexgui
