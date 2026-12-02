#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <algorithm>

namespace voxgui
{

// Multi-Theme Hardware Gain-Reduction Meter:
// Morphs dynamically between Classic Amber VU, Cool Brushed Silver VU (LA-2A Silver), Aged Cream VU (LA-2A Gray),
// Royal Blue White-Face VU (CL-1B), Violet MC77 VU, Bronze VCA VU, Cyan SLX Studio VU (with OVERFLOW LED),
// Soviet Military Artillery VU (Molotok-M), and Empirical Multi-LED Lab Bar + THD Redline (Stress-8)!
class AnalogVUMeter : public juce::Component
{
public:
    enum class Theme
    {
        WarmAmber = 0,
        CoolSilver,
        AgedCream,
        RoyalWhite,
        VioletWhite,
        WhiteLabLed,     // Stress-8 16-LED horizontal GR bar + 1% / REDLINE THD lamps!
        BronzeCopper,
        CyanStudio,      // SLX-Opto dark cyan/amber meter + OVERFLOW indicator!
        SovietMilitary   // Molotok-M cream/crimson artillery gauge!
    };

    explicit AnalogVUMeter(juce::String titleText, bool warmCreamFace = true)
        : title(std::move(titleText)),
          theme(warmCreamFace ? Theme::WarmAmber : Theme::AgedCream)
    {
    }

    void setGainReductionDb(float grDb, bool bypassed = false) noexcept
    {
        isBypassed = bypassed;
        const float target = bypassed ? 0.0f : std::clamp(grDb, 0.0f, 24.0f);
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

    void setHardwareTheme(Theme newTheme, const juce::String& newTitle = {},
                          bool overflow = false, float thdNorm = 0.0f) noexcept
    {
        bool changed = (theme != newTheme) || (overflowLit != overflow) || (std::abs(thdLevel - thdNorm) > 0.02f);
        if (newTitle.isNotEmpty() && title != newTitle)
        {
            title = newTitle;
            changed = true;
        }
        theme = newTheme;
        overflowLit = overflow;
        thdLevel = thdNorm;
        if (changed)
            repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto outer = getLocalBounds().toFloat();
        if (outer.getWidth() < 20.0f || outer.getHeight() < 20.0f)
            return;

        if (theme == Theme::WhiteLabLed)
        {
            paintStress8LedMeter(g, outer);
            return;
        }

        // Outer recessed bezel
        juce::Colour bezelCol = juce::Colour(0xff0b0c0f);
        if (theme == Theme::CoolSilver)     bezelCol = juce::Colour(0xff262b33);
        else if (theme == Theme::SovietMilitary) bezelCol = juce::Colour(0xff171b14);
        else if (theme == Theme::BronzeCopper)   bezelCol = juce::Colour(0xff231710);

        g.setColour(bezelCol);
        g.fillRoundedRectangle(outer, 6.0f);

        auto face = outer.reduced(4.0f);

        juce::Colour litCentre, litEdge, tickCol, redArcCol, needleCol, legendCol;
        switch (theme)
        {
            case Theme::CoolSilver: // LA-2A Silver bright cool aluminum/ice-white VU
                litCentre = juce::Colour(0xfff4f7fb); litEdge = juce::Colour(0xffb8c3d1);
                tickCol   = juce::Colour(0xff18202c); redArcCol = juce::Colour(0xffc92a2a);
                needleCol = juce::Colour(0xff11161f); legendCol = juce::Colour(0xff2a3444);
                break;
            case Theme::AgedCream: // LA-2A Gray / Duo-1A / Seeker-LA vintage parchment
                litCentre = juce::Colour(0xfff3e5c0); litEdge = juce::Colour(0xffbaa06a);
                tickCol   = juce::Colour(0xff2b2114); redArcCol = juce::Colour(0xffa82419);
                needleCol = juce::Colour(0xff1f1710); legendCol = juce::Colour(0xff3b2d1b);
                break;
            case Theme::RoyalWhite: // Nordic CL-1B crisp studio white/gold
                litCentre = juce::Colour(0xfffaf9f5); litEdge = juce::Colour(0xffd4d9e2);
                tickCol   = juce::Colour(0xff14243d); redArcCol = juce::Colour(0xffbf2626);
                needleCol = juce::Colour(0xff0f1c30); legendCol = juce::Colour(0xff1c3257);
                break;
            case Theme::VioletWhite: // Violet FET-77 backlit crisp lavender-white
                litCentre = juce::Colour(0xfff7f4fc); litEdge = juce::Colour(0xffc8bce0);
                tickCol   = juce::Colour(0xff241638); redArcCol = juce::Colour(0xffc9264e);
                needleCol = juce::Colour(0xff180d26); legendCol = juce::Colour(0xff3c225e);
                break;
            case Theme::BronzeCopper: // TAN-VCA warm copper-amber glow
                litCentre = juce::Colour(0xfffbe3c2); litEdge = juce::Colour(0xffb87a44);
                tickCol   = juce::Colour(0xff2b180a); redArcCol = juce::Colour(0xffb52618);
                needleCol = juce::Colour(0xff1f1006); legendCol = juce::Colour(0xff3d220e);
                break;
            case Theme::CyanStudio: // SLX-Opto dark obsidian/cyan studio face!
                litCentre = juce::Colour(0xff16212b); litEdge = juce::Colour(0xff0c1218);
                tickCol   = juce::Colour(0xffb8d4e8); redArcCol = juce::Colour(0xffff5948);
                needleCol = juce::Colour(0xff48dcff); legendCol = juce::Colour(0xff7ec8e3);
                break;
            case Theme::SovietMilitary: // Molotok-M Soviet artillery cream/olive + bold crimson!
                litCentre = juce::Colour(0xffebe2c5); litEdge = juce::Colour(0xffafa482);
                tickCol   = juce::Colour(0xff1a1d16); redArcCol = juce::Colour(0xffc92218);
                needleCol = juce::Colour(0xffb81d14); legendCol = juce::Colour(0xff2c3025);
                break;
            case Theme::WarmAmber:
            default:
                litCentre = juce::Colour(0xfff7e2ae); litEdge = juce::Colour(0xffc79849);
                tickCol   = juce::Colour(0xff201910); redArcCol = juce::Colour(0xffaa2218);
                needleCol = juce::Colour(0xff1c1612); legendCol = juce::Colour(0xff2a1f12);
                break;
        }

        if (isBypassed)
        {
            litCentre = juce::Colour(0xff43454a);
            litEdge   = juce::Colour(0xff282a2e);
            tickCol   = juce::Colour(0xff8c9099);
            needleCol = juce::Colour(0xffaeb4bf);
            legendCol = juce::Colour(0xff8c9099);
        }

        juce::ColourGradient faceGrad(litCentre, face.getCentreX(), face.getY() + face.getHeight() * 0.35f,
                                      litEdge, face.getX(), face.getBottom(), true);
        g.setGradientFill(faceGrad);
        g.fillRoundedRectangle(face, 4.0f);

        if (hasBlueStripe && !isBypassed)
        {
            g.setColour(juce::Colour(0x282168b8));
            g.fillRoundedRectangle(face.withHeight(face.getHeight() * 0.22f), 4.0f);
        }

        // Soviet star emblem on Molotok-M meter (crisp vector star + ASCII label)
        if (theme == Theme::SovietMilitary && !isBypassed)
        {
            juce::Path star;
            star.addStar({ face.getX() + 14.0f, face.getY() + 13.0f }, 5, 3.2f, 7.5f, 0.0f);
            g.setColour(juce::Colour(0xbbc92218));
            g.fillPath(star);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText("MOLOTOK-M", static_cast<int>(face.getX() + 25), static_cast<int>(face.getY() + 6), 95, 14,
                       juce::Justification::centredLeft, false);
        }

        // SLX-Opto OVERFLOW lamp in top-right corner!
        if (theme == Theme::CyanStudio)
        {
            auto ovArea = juce::Rectangle<float>(face.getRight() - 78.0f, face.getY() + 6.0f, 70.0f, 15.0f);
            g.setColour(juce::Colour(0xaa080b0f));
            g.fillRoundedRectangle(ovArea, 3.0f);
            g.setColour(overflowLit ? juce::Colour(0xffff3b30) : juce::Colour(0xff3b2222));
            g.fillEllipse(ovArea.getX() + 5.0f, ovArea.getCentreY() - 3.5f, 7.0f, 7.0f);
            g.setColour(overflowLit ? juce::Colours::white : juce::Colour(0xff7d8b99));
            g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
            g.drawText("OVERFLOW", ovArea.withTrimmedLeft(14.0f).toNearestInt(), juce::Justification::centredLeft, false);
        }

        const float pivotX = face.getCentreX();
        const float pivotY = face.getBottom() + face.getHeight() * 0.28f;
        const float arcRadius = face.getHeight() * 0.96f;

        auto grToAngle = [](float gr) noexcept -> float
        {
            const float norm = std::pow(std::clamp(gr / 20.0f, 0.0f, 1.0f), 0.72f);
            return 0.64f - norm * 1.28f;
        };

        struct TickMark { float gr; const char* label; bool major; };
        static constexpr TickMark kMarks[] = {
            { 20.0f, "20", true }, { 15.0f, "15", false }, { 10.0f, "10", true },
            {  7.0f, "7",  true }, {  5.0f, "5",  true },  {  3.0f, "3",  true },
            {  2.0f, "2",  false },{  1.0f, "1",  true },  {  0.0f, "0",  true }
        };

        juce::Path scaleArc;
        scaleArc.addCentredArc(pivotX, pivotY, arcRadius, arcRadius, 0.0f, -0.64f, 0.64f, true);
        g.setColour(tickCol.withAlpha(0.72f));
        g.strokePath(scaleArc, juce::PathStrokeType(1.3f));

        juce::Path redArc;
        redArc.addCentredArc(pivotX, pivotY, arcRadius - 2.5f, arcRadius - 2.5f, 0.0f, -0.64f, grToAngle(10.0f), true);
        g.setColour(redArcCol.withAlpha(0.85f));
        g.strokePath(redArc, juce::PathStrokeType(2.3f));

        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        for (const auto& m : kMarks)
        {
            const float a = grToAngle(m.gr) - juce::MathConstants<float>::halfPi;
            const float c = std::cos(a);
            const float s = std::sin(a);
            const float rIn = arcRadius - (m.major ? 7.0f : 4.5f);
            const float rOut = arcRadius + 2.0f;

            g.setColour(m.gr >= 10.0f ? redArcCol : tickCol);
            g.drawLine(pivotX + c * rIn, pivotY + s * rIn, pivotX + c * rOut, pivotY + s * rOut, m.major ? 1.5f : 1.0f);

            if (m.major)
            {
                const float rTxt = arcRadius + 10.5f;
                g.drawText(m.label, static_cast<int>(pivotX + c * rTxt - 10.0f), static_cast<int>(pivotY + s * rTxt - 6.0f),
                           20, 12, juce::Justification::centred, false);
            }
        }

        g.setColour(legendCol);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(theme == Theme::SovietMilitary ? "UROVEN  -dB GR" : "VU  -dB GR",
                   face.withTrimmedTop(face.getHeight() * 0.56f).toNearestInt(),
                   juce::Justification::centredTop, false);

        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText(title, face.reduced(6.0f, 3.0f).toNearestInt(), juce::Justification::bottomLeft, false);

        {
            juce::Graphics::ScopedSaveState state(g);
            g.reduceClipRegion(face.toNearestInt());

            const float needleAngle = grToAngle(displayedGrDb) - juce::MathConstants<float>::halfPi;
            const float nx = pivotX + std::cos(needleAngle) * (arcRadius + 6.0f);
            const float ny = pivotY + std::sin(needleAngle) * (arcRadius + 6.0f);

            g.setColour(juce::Colour(0x38000000));
            g.drawLine(pivotX + 2.0f, pivotY + 2.0f, nx + 2.0f, ny + 2.0f, 2.0f);

            g.setColour(needleCol);
            g.drawLine(pivotX, pivotY, nx, ny, 1.9f);

            const float capR = 14.0f;
            g.setColour(juce::Colour(0xff191a1d));
            g.fillEllipse(pivotX - capR, face.getBottom() - capR * 0.65f, capR * 2.0f, capR * 2.0f);
        }

        auto pill = juce::Rectangle<float>(face.getRight() - 50.0f, face.getBottom() - 17.0f, 46.0f, 14.0f);
        g.setColour(juce::Colour(0xcc121418));
        g.fillRoundedRectangle(pill, 3.0f);
        g.setColour(isBypassed ? juce::Colour(0xff888888) : juce::Colour(0xfff7d47c));
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        const juce::String grTxt = isBypassed ? "BYP" : ("-" + juce::String(displayedGrDb, 1));
        g.drawText(grTxt, pill.toNearestInt(), juce::Justification::centred, false);

        g.setColour(juce::Colour(0x38ffffff));
        g.drawRoundedRectangle(face, 4.0f, 1.0f);
    }

private:
    // Dedicated Distressor / Stress-8 style Multi-LED Lab Gain Reduction + THD Redline Display!
    void paintStress8LedMeter(juce::Graphics& g, juce::Rectangle<float> outer)
    {
        g.setColour(juce::Colour(0xff161920));
        g.fillRoundedRectangle(outer, 6.0f);
        auto face = outer.reduced(4.0f);

        juce::ColourGradient bg(juce::Colour(0xff232832), face.getX(), face.getY(),
                                juce::Colour(0xff12151b), face.getX(), face.getBottom(), false);
        g.setGradientFill(bg);
        g.fillRoundedRectangle(face, 4.0f);

        g.setColour(juce::Colour(0xffe8edf5));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("STRESS-8 LAB  //  DIGITAL-ANALOG GAIN REDUCTION",
                   static_cast<int>(face.getX() + 12), static_cast<int>(face.getY() + 8), 320, 16,
                   juce::Justification::centredLeft, false);

        // 16-LED Precision GR Bar (1..24 dB)
        static constexpr float kThresh[16] = { 0.5f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 8.f, 10.f, 12.f, 14.f, 16.f, 18.f, 20.f, 22.f, 24.f };
        static const char*     kLbl[16]    = { "1",  "",  "2", "3", "",  "5", "6", "8", "10", "12", "",   "16", "",   "20", "",   "24" };

        const float barX = face.getX() + 14.0f;
        const float barW = face.getWidth() - 28.0f;
        const float barY = face.getY() + 42.0f;
        const float segGap = 4.0f;
        const float segW = (barW - segGap * 15.0f) / 16.0f;

        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        for (int i = 0; i < 16; ++i)
        {
            const bool lit = !isBypassed && (displayedGrDb >= kThresh[i]);
            juce::Colour c = (i < 6) ? juce::Colour(0xff3ddc84)
                           : (i < 11 ? juce::Colour(0xffffc13b) : juce::Colour(0xffff453a));
            const float sx = barX + i * (segW + segGap);
            g.setColour(lit ? c : c.withAlpha(0.14f));
            g.fillRoundedRectangle(sx, barY, segW, 38.0f, 3.0f);
            if (lit)
            {
                g.setColour(juce::Colours::white.withAlpha(0.45f));
                g.fillRoundedRectangle(sx + 2.0f, barY + 2.0f, segW - 4.0f, 8.0f, 2.0f);
            }
            if (kLbl[i][0] != '\0')
            {
                g.setColour(juce::Colour(0xffb5becb));
                g.drawText(kLbl[i], static_cast<int>(sx - 4.0f), static_cast<int>(barY + 42.0f),
                           static_cast<int>(segW + 8.0f), 12, juce::Justification::centred, false);
            }
        }

        // Bottom THD 1% Warmth & 3% REDLINE indicators + Digital GR readout
        const float botY = face.getBottom() - 28.0f;
        const bool thd1 = !isBypassed && thdLevel > 0.04f;
        const bool thdRed = !isBypassed && thdLevel > 0.16f;

        g.setColour(thd1 ? juce::Colour(0xffffb830) : juce::Colour(0xff3b3526));
        g.fillEllipse(barX, botY + 3.0f, 11.0f, 11.0f);
        g.setColour(juce::Colour(0xffcfd6e2));
        g.drawText("1% THD WARM", static_cast<int>(barX + 16), static_cast<int>(botY + 1), 90, 15, juce::Justification::centredLeft, false);

        g.setColour(thdRed ? juce::Colour(0xffff3b30) : juce::Colour(0xff3d2222));
        g.fillEllipse(barX + 118.0f, botY + 3.0f, 11.0f, 11.0f);
        g.setColour(thdRed ? juce::Colour(0xffff8a80) : juce::Colour(0xffcfd6e2));
        g.drawText("REDLINE CLIP", static_cast<int>(barX + 134), static_cast<int>(botY + 1), 95, 15, juce::Justification::centredLeft, false);

        auto pill = juce::Rectangle<float>(face.getRight() - 82.0f, botY - 1.0f, 68.0f, 18.0f);
        g.setColour(juce::Colour(0xff0b0d12));
        g.fillRoundedRectangle(pill, 3.0f);
        g.setColour(juce::Colour(0xff42d4f5));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(isBypassed ? "BYP" : ("-" + juce::String(displayedGrDb, 1) + " dB"),
                   pill.toNearestInt(), juce::Justification::centred, false);

        g.setColour(juce::Colour(0x44ffffff));
        g.drawRoundedRectangle(face, 4.0f, 1.0f);
    }

    juce::String title;
    Theme theme = Theme::WarmAmber;
    bool hasBlueStripe = false;
    bool isBypassed = false;
    bool overflowLit = false;
    float thdLevel = 0.0f;
    float displayedGrDb = 0.0f;
};

// Compact Horizontal Multi-Segment LED Bar Meter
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

    void setLabel(juce::String newLabel)
    {
        if (label != newLabel)
        {
            label = std::move(newLabel);
            repaint();
        }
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
                segCol = (i < 6) ? juce::Colour(0xffeab338) : (i < 9 ? juce::Colour(0xffe87a24) : juce::Colour(0xffe03c31));
            else if (mode == Mode::Saturation)
                segCol = (i < 7) ? juce::Colour(0xff42b883) : (i < 10 ? juce::Colour(0xffeab338) : juce::Colour(0xffe85d35));
            else
                segCol = (i < 8) ? juce::Colour(0xff3bc47c) : (i < 11 ? juce::Colour(0xffeab338) : juce::Colour(0xffe53935));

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
