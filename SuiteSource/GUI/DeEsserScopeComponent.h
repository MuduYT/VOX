#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <functional>
#include <cmath>

namespace apexgui
{

// Live sibilance scope for either de-esser stage.
// Everything numeric comes from the DSP thread's meters, never from knob positions:
// detector level, vowel-body reference, gain reduction and the active frequency zone.
// Includes a rolling GR history so a sibilant burst is visible after it passed.
class DeEsserScopeComponent : public juce::Component
{
public:
    struct MeterSource
    {
        std::function<float()> sibilanceDb;
        std::function<float()> bodyDb;
        std::function<float()> gainReductionDb;
    };

    DeEsserScopeComponent(juce::AudioProcessorValueTreeState& state,
                          juce::String paramPrefix,
                          juce::String caption,
                          MeterSource source)
        : apvts(state), prefix(std::move(paramPrefix)), title(std::move(caption)), meters(std::move(source))
    {
        grHistory.fill(0.0f);
        setInterceptsMouseClicks(false, false);
    }

    // Called from the editor timer (~30 Hz) while this module is on screen.
    void tick()
    {
        sibDb  = meters.sibilanceDb ? meters.sibilanceDb() : -96.0f;
        bodyDb = meters.bodyDb ? meters.bodyDb() : -96.0f;
        grDb   = std::max(0.0f, meters.gainReductionDb ? meters.gainReductionDb() : 0.0f);

        grHistory[static_cast<size_t>(histPos)] = grDb;
        histPos = (histPos + 1) % static_cast<int>(grHistory.size());
        peakGrDb = std::max(peakGrDb * 0.996f, grDb);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(juce::Colour(0xff0b1017));
        g.fillRoundedRectangle(bounds, 5.0f);

        const bool bypassed = value(prefix + "_bypass", 0.0f) > 0.5f;
        const bool listen   = value(prefix + "_listen", 0.0f) > 0.5f;
        const float freq    = value(prefix + "_freq", 7600.0f);
        const float thr     = value(prefix + "_thresh", -22.0f);
        const float range   = std::max(1.0f, value(prefix + "_range", 5.0f));
        const bool shelf    = value(prefix + "_shape", 0.0f) > 0.5f;

        auto area = getLocalBounds().reduced(7, 4);
        auto header = area.removeFromTop(11);
        auto footer = area.removeFromBottom(12);

        g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
        g.setColour(listen ? juce::Colour(0xffffd166)
                           : (bypassed ? juce::Colour(0xff5f6773) : juce::Colour(0x889cb4cc)));
        g.drawText(listen ? title + "  //  S-LISTEN" : title, header,
                   juce::Justification::centredLeft, false);
        if (bypassed)
        {
            g.setColour(juce::Colour(0xff5f6773));
            g.drawText("BYPASS", header, juce::Justification::centredRight, false);
        }

        auto meterArea = area.removeFromLeft(30);
        area.removeFromLeft(6);
        auto zoneArea = area.removeFromTop(28);
        area.removeFromTop(4);
        auto historyArea = area;

        drawDetectorMeter(g, meterArea, thr, bypassed);
        drawFrequencyZone(g, zoneArea, freq, thr, shelf, bypassed);
        drawGainHistory(g, historyArea, range, bypassed);

        g.setFont(juce::FontOptions(7.8f, juce::Font::plain));
        g.setColour(juce::Colour(0xff8fa0b5));
        const juce::String mode = shelf ? "SHELF" : "BELL";
        const juce::String foot = (getWidth() < 210)
            ? ("B " + juce::String(juce::roundToInt(bodyDb))
               + "  T " + juce::String(juce::roundToInt(thr))
               + "  GR -" + juce::String(grDb, 1) + "  " + mode)
            : ("BODY " + dbText(bodyDb)
               + "   THR " + dbText(thr)
               + "   GR " + dbText(-grDb)
               + "   " + mode);
        g.drawText(foot, footer, juce::Justification::centredLeft, false);
    }

private:
    float value(const juce::String& id, float fallback) const
    {
        if (auto* p = apvts.getRawParameterValue(id))
            return p->load();
        return fallback;
    }

    static juce::String dbText(float db)
    {
        if (db <= -90.0f)
            return "-inf";
        return juce::String(db, 1) + " dB";
    }

    static float levelToY(float db, float top, float height)
    {
        const float norm = juce::jlimit(0.0f, 1.0f, (0.0f - db) / 60.0f);
        return top + norm * height;
    }

    void drawDetectorMeter(juce::Graphics& g, juce::Rectangle<int> r, float thr, bool bypassed) const
    {
        auto bar = r.toFloat().withTrimmedTop(2.0f);
        g.setColour(juce::Colour(0xff131922));
        g.fillRoundedRectangle(bar, 3.0f);

        // -60..0 dB detector scale, sibilance band level filled from the bottom.
        const float levelY = levelToY(sibDb, bar.getY(), bar.getHeight());
        juce::ColourGradient levelGrad(juce::Colour(0xffff6b4a), bar.getX(), bar.getBottom(),
                                       juce::Colour(0xfff0b243), bar.getX(), bar.getY(), false);
        g.setGradientFill(levelGrad);
        g.fillRect(juce::Rectangle<float>(bar.getX() + 1.0f, levelY, bar.getWidth() - 2.0f,
                                          std::max(0.0f, bar.getBottom() - levelY - 1.0f)));

        // Threshold marker on the detector scale.
        const float thrY = levelToY(thr, bar.getY(), bar.getHeight());
        g.setColour(juce::Colour(0xcc7dc4ff));
        g.drawLine(bar.getX() + 1.0f, thrY, bar.getRight() - 1.0f, thrY, 1.0f);

        // Vowel-body reference as a thin marker so false vowel triggers are visible.
        const float bodyY = levelToY(bodyDb, bar.getY(), bar.getHeight());
        g.setColour(bypassed ? juce::Colour(0xff3c4450) : juce::Colour(0x99b8c1d0));
        g.drawLine(bar.getX() + 4.0f, bodyY, bar.getRight() - 4.0f, bodyY, 1.0f);

        // Backing strip keeps the label legible when the detector is hot.
        g.setColour(juce::Colour(0xee0b1017));
        g.fillRect(r.getX(), r.getY(), r.getWidth(), 11);
        g.setColour(juce::Colour(0xffc9d3e0));
        g.setFont(juce::FontOptions(7.2f, juce::Font::bold));
        g.drawText("SIB", r.withTrimmedTop(1).removeFromTop(9), juce::Justification::centred, false);
    }

    void drawFrequencyZone(juce::Graphics& g, juce::Rectangle<int> r, float freq, float thr,
                           bool shelf, bool bypassed) const
    {
        auto zone = r.toFloat();
        g.setColour(juce::Colour(0xff101722));
        g.fillRoundedRectangle(zone, 3.0f);

        auto xForHz = [&](float hz)
        {
            const float t = std::log(std::max(hz, 2000.0f) / 2000.0f) / std::log(16000.0f / 2000.0f);
            return zone.getX() + juce::jlimit(0.0f, 1.0f, t) * zone.getWidth();
        };

        const float loHz = shelf ? freq * 0.78f : freq / std::pow(2.0f, 0.55f);
        const float hiHz = shelf ? 16000.0f : freq * std::pow(2.0f, 0.55f);
        const float x0 = std::max(zone.getX(), xForHz(loHz));
        const float x1 = std::min(zone.getRight(), xForHz(hiHz));
        g.setColour(bypassed ? juce::Colour(0x2238d480) : juce::Colour(0x6638d480));
        g.fillRect(juce::Rectangle<float>(x0, zone.getY() + 1.0f, std::max(1.0f, x1 - x0), zone.getHeight() - 2.0f));

        // Detector level drawn across the zone, threshold as a dashed limit.
        const float levelY = zone.getY() + 3.0f + (1.0f - juce::jlimit(0.0f, 1.0f, (sibDb + 60.0f) / 60.0f)) * (zone.getHeight() - 6.0f);
        const float thrY   = zone.getY() + 3.0f + (1.0f - juce::jlimit(0.0f, 1.0f, (thr + 60.0f) / 60.0f)) * (zone.getHeight() - 6.0f);
        g.setColour(bypassed ? juce::Colour(0x55aab4c4) : juce::Colour(0xfff0b243));
        g.drawLine(zone.getX() + 2.0f, levelY, zone.getRight() - 2.0f, levelY, 1.4f);
        g.setColour(juce::Colour(0xaa7dc4ff));
        for (float x = zone.getX() + 2.0f; x < zone.getRight() - 2.0f; x += 6.0f)
            g.drawLine(x, thrY, std::min(x + 3.0f, zone.getRight() - 2.0f), thrY, 1.0f);

        // Active frequency marker.
        const float fx = xForHz(freq);
        g.setColour(juce::Colour(0xffffe0a3));
        g.drawLine(fx, zone.getY() + 1.0f, fx, zone.getBottom() - 1.0f, 1.2f);

        g.setFont(juce::FontOptions(7.4f, juce::Font::bold));
        g.setColour(juce::Colour(0xffdce2ec));
        const juce::String fLabel = freq >= 1000.0f ? juce::String(freq * 0.001f, 1) + "k"
                                                    : juce::String(static_cast<int>(freq));
        g.drawText(fLabel, static_cast<int>(zone.getRight()) - 30, static_cast<int>(zone.getY()) + 1, 28, 9,
                   juce::Justification::centredRight, false);
    }

    void drawGainHistory(juce::Graphics& g, juce::Rectangle<int> r, float range, bool bypassed) const
    {
        auto hist = r.toFloat();
        g.setColour(juce::Colour(0xff0e141d));
        g.fillRoundedRectangle(hist, 3.0f);

        g.setColour(juce::Colour(0x16ffffff));
        g.drawHorizontalLine(static_cast<int>(hist.getCentreY()), hist.getX() + 2.0f, hist.getRight() - 2.0f);

        // Newest sample on the right, oldest on the left; 0 dB at top, max range at bottom.
        juce::Path path;
        const int n = static_cast<int>(grHistory.size());
        for (int i = 0; i < n; ++i)
        {
            const int idx = (histPos + i) % n;
            const float t = n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) : 0.0f;
            const float x = hist.getX() + t * hist.getWidth();
            const float norm = juce::jlimit(0.0f, 1.0f, grHistory[static_cast<size_t>(idx)] / range);
            const float y = hist.getY() + 1.0f + norm * (hist.getHeight() - 2.0f);
            if (i == 0) path.startNewSubPath(x, y); else path.lineTo(x, y);
        }

        juce::Path filled(path);
        filled.lineTo(hist.getRight(), hist.getBottom());
        filled.lineTo(hist.getX(), hist.getBottom());
        filled.closeSubPath();
        g.setColour(bypassed ? juce::Colour(0x2238d480) : juce::Colour(0x3338d480));
        g.fillPath(filled);

        g.setColour(bypassed ? juce::Colour(0x88aab4c4) : juce::Colour(0xff38d480));
        g.strokePath(path, juce::PathStrokeType(1.3f));

        g.setFont(juce::FontOptions(7.4f, juce::Font::plain));
        g.setColour(juce::Colour(0x99dce2ec));
        g.drawText("-" + juce::String(peakGrDb, 1) + " peak",
                   static_cast<int>(hist.getX()) + 3, static_cast<int>(hist.getY()) + 1, 90, 9,
                   juce::Justification::centredLeft, false);
        g.drawText("GR", static_cast<int>(hist.getRight()) - 18, static_cast<int>(hist.getY()) + 1, 16, 9,
                   juce::Justification::centredRight, false);
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::String prefix, title;
    MeterSource meters;

    std::array<float, 96> grHistory {};
    int histPos = 0;
    float sibDb = -96.0f;
    float bodyDb = -96.0f;
    float grDb = 0.0f;
    float peakGrDb = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeEsserScopeComponent)
};

} // namespace apexgui
