#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../ApexProcessor.h"

namespace apexgui
{

// Compact module-header button that opens that module's own preset menu.
// Recall is delegated to ApexVocalSuiteProcessor::applyModulePreset(), which
// uses begin/endChangeGesture and writes only that module's parameter IDs.
class ModulePresetMenuButton : public juce::Button
{
public:
    ModulePresetMenuButton() : juce::Button("Module Presets") {}

    void init(ApexVocalSuiteProcessor& processor, juce::String moduleId, juce::String moduleName)
    {
        proc = &processor;
        id = std::move(moduleId);
        name = std::move(moduleName);
        setTooltip(name + " presets - changes this module only");
    }

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced(1.5f);
        g.setColour(down ? juce::Colour(0xff3a4252)
                         : (over ? juce::Colour(0xff2c333f) : juce::Colour(0xff1b2028)));
        g.fillRoundedRectangle(b, 3.0f);
        g.setColour(juce::Colour(0x66f0d080));
        g.drawRoundedRectangle(b, 3.0f, 1.0f);

        g.setColour(over ? juce::Colour(0xffffe0a3) : juce::Colour(0xfff0d080));
        const float x0 = b.getX() + 4.0f;
        const float x1 = b.getRight() - 4.0f;
        for (int i = 0; i < 3; ++i)
        {
            const float y = b.getCentreY() - 4.0f + static_cast<float>(i) * 4.0f;
            g.drawLine(x0, y, x1, y, 1.2f);
        }
    }

    void clicked() override
    {
        if (proc == nullptr)
            return;

        juce::PopupMenu menu;
        menu.addSectionHeader(name);
        const auto names = ApexVocalSuiteProcessor::getModulePresetNames(id);
        for (int i = 0; i < names.size(); ++i)
            menu.addItem(i + 1, names[i]);

        ApexVocalSuiteProcessor* processor = proc;
        const juce::String moduleId = id;
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
            [processor, moduleId](int result)
            {
                if (result > 0)
                    processor->applyModulePreset(moduleId, result - 1);
            });
    }

private:
    ApexVocalSuiteProcessor* proc = nullptr;
    juce::String id, name;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulePresetMenuButton)
};

} // namespace apexgui
