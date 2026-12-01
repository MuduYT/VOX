#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <algorithm>

namespace voxgui
{

// Illuminated Vintage Hardware Analog VU Gain-Reduction Meter (for 1176 FET & Fairchild 660)
class AnalogVUMeter : public juce::Component
{
public:
    explicit AnalogVUMeter(juce::String titleText, bool warmCreamFace = true)
        : title(std::move(titleText)), creamFace(warmCreamFace)
    {
    }

    void setGainReductionDb(float grDb, bool bypassed = false) noexcept
    {
        isBypassed = bypassed;
        const float target = bypassed ? 0.0f : std::clamp(grDb, 0.0f, 20.0f);
        // Smooth visual needle ballistics at 30-60 FPS
        if (target > displayedGrDb)
            displayedGrDb = 0.55f * displayedGrDb + 0.45f * target;
        else
            displayedGrDb = 0.82f * displayedGrDb + 0.18f * target;
        repaint();
    }

    void setBlueStripeAccent(bool blueStripe) noexcept
    {
        if (hasBlueStripe != blueStripe)
        {
            hasBlueStripe = blueStripe;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        auto outer = getLocalBounds().toFloat();
        if (outer.getWidth() < 20.0f || outer.getHeight() < 20.0f)
            return;

        // Outer recessed bakelite bezel
        g.setColour(juce::Colour(0xff0b0c0f));
        g.fillRoundedRectangle(outer, 6.0f);

        auto face = outer.reduced(4.0f);

        // Warm backlit amber/parchment face
        const juce::Colour litCentre = isBypassed ? juce::Colour(0xff474642)
                                                  : (creamFace ? juce::Colour(0xfff7e2ae) : juce::Colour(0xfff3d48b));
        const juce::Colour litEdge   = isBypassed ? juce::Colour(0xff2c2b28)
                                                  : (creamFace ? juce::Colour(0xffc79849) : juce::Colour(0xffb57e2d));

        juce::ColourGradient faceGrad(litCentre, face.getCentreX(), face.getY() + face.getHeight() * 0.35f,
                                      litEdge, face.getX(), face.getBottom(), true);
        g.setGradientFill(faceGrad);
        g.fillRoundedRectangle(face, 4.0f);

        // Optional subtle 1176 Rev A blue tint reflection at top bezel
        if (hasBlueStripe && !isBypassed)
        {
            g.setColour(juce::Colour(0x282168b8));
            g.fillRoundedRectangle(face.withHeight(face.getHeight() * 0.22f), 4.0f);
        }

        // Scale geometry: 0 dB rests on the right (+38 deg), -20 dB swings left (-38 deg)
        const float pivotX = face.getCentreX();
        const float pivotY = face.getBottom() + face.getHeight() * 0.28f;
        const float arcRadius = face.getHeight() * 0.96f;

        auto grToAngle = [](float gr) noexcept -> float
        {
            // Non-linear authentic VU GR compression scale so 0..-7 dB gets generous readable sweep!
            const float norm = std::pow(std::clamp(gr / 20.0f, 0.0f, 1.0f), 0.72f);
            // Right (+0.64 rad) at 0 dB -> Left (-0.64 rad) at -20 dB
            return 0.64f - norm * 1.28f;
        };

        struct TickMark { float gr; const char* label; bool major; };
        static constexpr TickMark kMarks[] = {
            { 20.0f, "20", true },
            { 15.0f, "15", false },
            { 10.0f, "10", true },
            {  7.0f, "7",  true },
            {  5.0f, "5",  true },
            {  3.0f, "3",  true },
            {  2.0f, "2",  false },
            {  1.0f, "1",  true },
            {  0.0f, "0",  true }
        };

        // Draw arc line
        juce::Path scaleArc;
        scaleArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, -0.64f, 0.64f, true);
        g.setColour(juce::Colour(0xaa241c12));
        g.strokePath(scaleArc, juce::PathStrokeType(1.3f));

        // Draw red heavy-GR arc (-10 to -20)
        juce::Path redArc;
        redArc.addCentredArc(pivotX, pivotY, arcRadius - 2.5f, arcRadius - 2.5f, 0.0f, -0.64f, grToAngle(10.0f), true);
        g.setColour(juce::Colour(0xccaa2218));
        g.strokePath(redArc, juce::PathStrokeType(2.2f));

        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        for (const auto& m : kMarks)
        {
            const float a = grToAngle(m.gr) - juce::MathConstants<float>::halfPi;
            const float c = std::cos(a);
            const float s = std::sin(a);
            const float rIn = arcRadius - (m.major ? 7.0f : 4.5f);
            const float rOut = arcRadius + 2.0f;

            g.setColour(m.gr >= 10.0f ? juce::Colour(0xff9e1f16) : juce::Colour(0xff201910));
            g.drawLine(pivotX + c * rIn, pivotY + s * rIn, pivotX + c * rOut, pivotY + s * rOut, m.major ? 1.5f : 1.0f);

            if (m.major)
            {
                const float rTxt = arcRadius + 10.5f;
                const float tx = pivotX + c * rTxt;
                const float ty = pivotY + s * rTxt;
                g.drawText(m.label, static_cast<int>(tx - 10.0f), static_cast<int>(ty - 6.0f), 20, 12,
                           juce::Justification::centred, false);
            }
        }

        // Meter legend
        g.setColour(juce::Colour(0xbb2a1f12));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText("VU  -dB GR", face.withTrimmedTop(face.getHeight() * 0.56f).toNearestInt(),
                   juce::Justification::centredTop, false);

        g.setFont(juce::FontOptions(8.5f, juce::Font::plain));
        g.drawText(title, face.reduced(5.0f, 3.0f).toNearestInt(), juce::Justification::bottomLeft, false);

        // Clip needle drawing inside face
        {
            juce::Graphics::ScopedSaveState state(g);
            g.reduceClipRegion(face.toNearestInt());

            const float needleAngle = grToAngle(displayedGrDb) - juce::MathConstants<float>::halfPi;
            const float nx = pivotX + std::cos(needleAngle) * (arcRadius + 6.0f);
            const float ny = pivotY + std::sin(needleAngle) * (arcRadius + 6.0f);

            // Soft needle shadow
            g.setColour(juce::Colour(0x38000000));
            g.drawLine(pivotX + 2.0f, pivotY + 2.0f, nx + 2.0f, ny + 2.0f, 2.0f);

            // Crisp physical needle
            g.setColour(juce::Colour(0xff1c1612));
            g.drawLine(pivotX, pivotY, nx, ny, 1.8f);

            // Pivot shroud at bottom center
            const float capR = 14.0f;
            g.setColour(juce::Colour(0xff1b1918));
            g.fillEllipse(pivotX - capR, face.getBottom() - capR * 0.65f, capR * 2.0f, capR * 2.0f);
        }

        // Live digital GR badge in bottom-right corner for surgical vocal gain staging
        auto pill = juce::Rectangle<float>(face.getRight() - 48.0f, face.getBottom() - 16.5f, 44.0f, 13.5f);
        g.setColour(juce::Colour(0xbb141210));
        g.fillRoundedRectangle(pill, 3.0f);
        g.setColour(isBypassed ? juce::Colour(0xff888888) : juce::Colour(0xfff7d47c));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        const juce::String grTxt = isBypassed ? "BYP" : ("-" + juce::String(displayedGrDb, 1));
        g.drawText(grTxt, pill.toNearestInt(), juce::Justification::centred, false);

        // Inner glass rim highlight
        g.setColour(juce::Colour(0x33ffffff));
        g.drawRoundedRectangle(face, 4.0f, 1.0f);
    }

private:
    juce::String title;
    bool creamFace = true;
    bool hasBlueStripe = false;
    bool isBypassed = false;
    float displayedGrDb = 0.0f;
};

// Compact Horizontal or Vertical Multi-Segment LED Bar Meter (for De-Essers, 500Hz Dyn EQ, Preamp Drive, I/O)
class CompactLedMeter : public juce::Component
{
public:
    enum class Mode { GainReduction, Saturation, AudioLevel };

    explicit CompactLedMeter(Mode m, juce::String labelText = {})
        : mode(m), label(std::move(labelText))
    {
    }

    void setValue(float val) noexcept
    {
        // Smooth decay for crisp readability
        if (mode == Mode::AudioLevel)
        {
            const float norm = std::clamp((val + 48.0f) / 48.0f, 0.0f, 1.0f);
            level = (norm > level) ? norm : (0.85f * level + 0.15f * norm);
        }
        else if (mode == Mode::GainReduction)
        {
            const float norm = std::clamp(val / 10.0f, 0.0f, 1.0f);
            level = (norm > level) ? norm : (0.80f * level + 0.20f * norm);
            rawDb = val;
        }
        else
        {
            const float norm = std::clamp(val, 0.0f, 1.0f);
            level = (norm > level) ? norm : (0.82f * level + 0.18f * norm);
        }
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0d0f13));
        g.fillRoundedRectangle(b, 3.0f);
        g.setColour(juce::Colour(0x33ffffff));
        g.drawRoundedRectangle(b, 3.0f, 0.8f);

        auto inner = b.reduced(3.0f, 2.5f);
        if (label.isNotEmpty() && inner.getWidth() > 75.0f)
        {
            auto lblArea = inner.removeFromLeft(36.0f);
            g.setColour(juce::Colour(0xffa9b1be));
            g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            g.drawText(label, lblArea.toNearestInt(), juce::Justification::centredLeft, false);
        }

        constexpr int numSegs = 12;
        const float segGap = 1.6f;
        const float segW = (inner.getWidth() - segGap * (numSegs - 1)) / static_cast<float>(numSegs);

        for (int i = 0; i < numSegs; ++i)
        {
            const float thresh = static_cast<float>(i + 1) / static_cast<float>(numSegs);
            const bool lit = (level >= thresh - 0.04f) && (level > 0.015f);

            juce::Colour segCol;
            if (mode == Mode::GainReduction)
            {
                segCol = (i < 6) ? juce::Colour(0xffeab338) : (i < 9 ? juce::Colour(0xffe87a24) : juce::Colour(0xffe03c31));
            }
            else if (mode == Mode::Saturation)
            {
                segCol = (i < 7) ? juce::Colour(0xff42b883) : (i < 10 ? juce::Colour(0xffeab338) : juce::Colour(0xffe85d35));
            }
            else
            {
                segCol = (i < 8) ? juce::Colour(0xff3bc47c) : (i < 11 ? juce::Colour(0xffeab338) : juce::Colour(0xffe53935));
            }

            g.setColour(lit ? segCol : segCol.withAlpha(0.14f));
            const float sx = inner.getX() + i * (segW + segGap);
            g.fillRoundedRectangle(sx, inner.getY(), std::max(1.5f, segW), inner.getHeight(), 1.5f);
        }
    }

private:
    Mode mode;
    juce::String label;
    float level = 0.0f;
    float rawDb = 0.0f;
};

} // namespace voxgui
