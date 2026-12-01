#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace voxgui
{

enum class KnobStyle
{
    SilverFluted,   // Cleanup / De-Esser / Master
    BakeliteBlack,  // Fairchild 660 / 1073
    FetKnurled,     // 1176 Black/Silver cap
    PultecVintage   // Pultec blackskirted aluminum cap
};

class RackLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RackLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffebe6dc));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0x88101216));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0x33ffffff));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff16191f));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xffece7dc));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3b424f));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xffd9a441));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff181c22));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xffece7dc));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff384860));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(3.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        if (radius < 6.0f)
            return;

        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        const int styleProp = slider.getProperties().getWithDefault("knobStyle", 0);
        const auto style = static_cast<KnobStyle>(styleProp);
        const juce::Colour accent = juce::Colour::fromString(
            slider.getProperties().getWithDefault("accentHex", "ffd9a441").toString());

        // 1. Outer scale ticks
        const float tickOuter = radius * 0.98f;
        const float tickInner = radius * 0.86f;
        constexpr int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float c = std::cos(a);
            const float s = std::sin(a);
            const bool active = (t <= sliderPosProportional + 0.005f);
            g.setColour(active ? accent.withAlpha(0.88f) : juce::Colour(0x44d8d8d8));
            g.drawLine(centre.x + c * tickInner, centre.y + s * tickInner,
                       centre.x + c * tickOuter, centre.y + s * tickOuter, (i == 0 || i == 5 || i == 10) ? 1.6f : 1.0f);
        }

        // 2. Subtle drop shadow under physical knob skirt
        const float knobR = radius * 0.76f;
        g.setColour(juce::Colour(0x88000000));
        g.fillEllipse(centre.x - knobR + 1.5f, centre.y - knobR + 2.5f, knobR * 2.0f, knobR * 2.0f);

        // 3. Knob skirt & face by hardware style
        juce::Colour skirtTop, skirtBot, capTop, capBot, pointerCol;
        switch (style)
        {
            case KnobStyle::BakeliteBlack:
                skirtTop = juce::Colour(0xff2c2d30);
                skirtBot = juce::Colour(0xff0d0e10);
                capTop   = juce::Colour(0xff35373c);
                capBot   = juce::Colour(0xff16181b);
                pointerCol = juce::Colour(0xfff5efe2);
                break;
            case KnobStyle::FetKnurled:
                skirtTop = juce::Colour(0xff25282e);
                skirtBot = juce::Colour(0xff0e1014);
                capTop   = juce::Colour(0xffc9ced6);
                capBot   = juce::Colour(0xff6f7682);
                pointerCol = juce::Colour(0xff111317);
                break;
            case KnobStyle::PultecVintage:
                skirtTop = juce::Colour(0xff262b33);
                skirtBot = juce::Colour(0xff101318);
                capTop   = juce::Colour(0xffdfe3e8);
                capBot   = juce::Colour(0xff8e96a0);
                pointerCol = juce::Colour(0xff181b20);
                break;
            case KnobStyle::SilverFluted:
            default:
                skirtTop = juce::Colour(0xff3e444f);
                skirtBot = juce::Colour(0xff1a1d24);
                capTop   = juce::Colour(0xff858d99);
                capBot   = juce::Colour(0xff414752);
                pointerCol = juce::Colour(0xfffaf6ed);
                break;
        }

        juce::ColourGradient skirtGrad(skirtTop, centre.x, centre.y - knobR, skirtBot, centre.x, centre.y + knobR, false);
        g.setGradientFill(skirtGrad);
        g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

        g.setColour(juce::Colour(0x55ffffff));
        g.drawEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

        const float capR = knobR * 0.74f;
        juce::ColourGradient capGrad(capTop, centre.x - capR * 0.4f, centre.y - capR, capBot, centre.x + capR * 0.4f, centre.y + capR, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(juce::Colour(0x44000000));
        g.drawEllipse(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // 4. Crisp pointer line
        juce::Path pointer;
        const float pLen = (style == KnobStyle::BakeliteBlack) ? knobR * 0.90f : capR * 0.88f;
        const float pStart = knobR * 0.20f;
        pointer.addRoundedRectangle(-1.35f, -pLen, 2.7f, pLen - pStart, 1.1f);
        g.setColour(pointerCol);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override
    {
        auto b = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool on = button.getToggleState();
        const juce::String mode = button.getProperties().getWithDefault("btnType", "standard").toString();

        juce::Colour onCol = juce::Colour(0xffd9a441); // Warm amber default
        if (mode == "bypass")
            onCol = juce::Colour(0xffdf4236); // Red when bypassed!
        else if (mode == "solo")
            onCol = juce::Colour(0xfff5b82e); // Bright gold S-Listen
        else if (mode == "link")
            onCol = juce::Colour(0xff3fb984); // Studio emerald green

        juce::Colour bg = on ? onCol.withMultipliedBrightness(0.36f) : juce::Colour(0xff191c22);
        if (shouldDrawButtonAsHighlighted)
            bg = bg.brighter(0.12f);

        g.setColour(bg);
        g.fillRoundedRectangle(b, 4.0f);

        g.setColour(on ? onCol : juce::Colour(0xff3e4552));
        g.drawRoundedRectangle(b, 4.0f, on ? 1.4f : 1.0f);

        // Small LED dot on left if wide enough
        auto textArea = b;
        if (b.getWidth() > 42.0f)
        {
            const float ledR = 3.2f;
            const float ledX = b.getX() + 7.0f;
            const float ledY = b.getCentreY() - ledR;
            g.setColour(on ? onCol.brighter(0.35f) : juce::Colour(0xff343942));
            g.fillEllipse(ledX, ledY, ledR * 2.0f, ledR * 2.0f);
            textArea.removeFromLeft(14.0f);
        }

        g.setColour(on ? juce::Colours::white : juce::Colour(0xffb8bec9));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawFittedText(button.getButtonText(), textArea.toNearestInt(), juce::Justification::centred, 1);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                      juce::ComboBox& box) override
    {
        auto b = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(b, 4.0f);

        g.setColour(box.findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(b, 4.0f, 1.0f);

        juce::Path arrow;
        const float cx = static_cast<float>(width) - 10.5f;
        const float cy = static_cast<float>(height) * 0.5f;
        arrow.addTriangle(cx - 3.8f, cy - 2.0f, cx + 3.8f, cy - 2.0f, cx, cy + 3.0f);
        g.setColour(box.findColour(juce::ComboBox::arrowColourId));
        g.fillPath(arrow);
    }

    juce::Font getComboBoxFont(juce::ComboBox& /*box*/) override
    {
        return juce::Font(juce::FontOptions(11.5f, juce::Font::bold));
    }

    juce::Label* createSliderTextBox(juce::Slider& slider) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox(slider);
        l->setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::plain)));
        l->setJustificationType(juce::Justification::centred);
        return l;
    }
};

} // namespace voxgui
