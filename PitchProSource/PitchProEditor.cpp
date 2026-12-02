#include "PitchProEditor.h"

VoxCraftPitchProEditor::VoxCraftPitchProEditor(VoxCraftPitchProProcessor& p)
    : AudioProcessorEditor(&p),
      proc(p),
      canvas(*this),
      pitchView(p.getAPVTS(), p.getEngine())
{
    setLookAndFeel(&rackLnf);
    setWantsKeyboardFocus(true);
    addAndMakeVisible(canvas);

    // Preset selector
    canvas.addAndMakeVisible(presetPrevBtn);
    canvas.addAndMakeVisible(presetBox);
    canvas.addAndMakeVisible(presetNextBtn);
    canvas.addAndMakeVisible(savePresetBtn);
    canvas.addAndMakeVisible(loadPresetBtn);

    presetPrevBtn.setTooltip("Previous Factory Preset");
    presetNextBtn.setTooltip("Next Factory Preset");
    savePresetBtn.setTooltip("Save current tuning settings as a .voxpreset file");
    loadPresetBtn.setTooltip("Load a saved .voxpreset file");

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem(proc.getProgramName(i), i + 1);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);

    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1 && id <= proc.getNumPrograms())
            proc.setCurrentProgram(id - 1);
    };
    presetPrevBtn.onClick = [this]
    {
        const int n = proc.getNumPrograms();
        const int next = (proc.getCurrentProgram() - 1 + n) % n;
        proc.setCurrentProgram(next);
        presetBox.setSelectedId(next + 1, juce::dontSendNotification);
    };
    presetNextBtn.onClick = [this]
    {
        const int n = proc.getNumPrograms();
        const int next = (proc.getCurrentProgram() + 1) % n;
        proc.setCurrentProgram(next);
        presetBox.setSelectedId(next + 1, juce::dontSendNotification);
    };
    savePresetBtn.onClick = [this] { savePresetDialog(); };
    loadPresetBtn.onClick = [this] { loadPresetDialog(); };

    // A / B Compare
    for (auto* b : { &abBtnA, &abBtnB })
    {
        b->setClickingTogglesState(true);
        b->setRadioGroupId(8841);
        b->setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff38d2ff));
        canvas.addAndMakeVisible(*b);
    }
    abBtnA.setToggleState(proc.getActiveABSlot() == 0, juce::dontSendNotification);
    abBtnB.setToggleState(proc.getActiveABSlot() == 1, juce::dontSendNotification);
    abBtnA.setTooltip("Switch to Compare Slot A");
    abBtnB.setTooltip("Switch to Compare Slot B");
    abCopyBtn.setTooltip("Copy active slot settings into the other A/B slot");
    abBtnA.onClick = [this] { if (abBtnA.getToggleState()) proc.switchABSlot(0); };
    abBtnB.onClick = [this] { if (abBtnB.getToggleState()) proc.switchABSlot(1); };
    abCopyBtn.onClick = [this] { proc.copyCurrentToOtherABSlot(); };
    canvas.addAndMakeVisible(abCopyBtn);

    // Meters & Bypass
    canvas.addAndMakeVisible(inMeter);
    canvas.addAndMakeVisible(outMeter);
    bypassBtn.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffff5252));
    bypassBtn.setTooltip("Hard bypass pitch correction (latency-aligned)");
    canvas.addAndMakeVisible(bypassBtn);
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        proc.getAPVTS(), "pt_bypass", bypassBtn);

    // Main Pitch Pro UI
    canvas.addAndMakeVisible(pitchView);

    // Fixed-coordinate layout inside RootCanvas (scaled cleanly on resize)
    presetPrevBtn.setBounds(342, 14, 24, 28);
    presetBox.setBounds(368, 14, 260, 28);
    presetNextBtn.setBounds(630, 14, 24, 28);
    savePresetBtn.setBounds(660, 14, 48, 28);
    loadPresetBtn.setBounds(712, 14, 48, 28);

    abBtnA.setBounds(774, 14, 30, 28);
    abBtnB.setBounds(806, 14, 30, 28);
    abCopyBtn.setBounds(838, 14, 40, 28);

    inMeter.setBounds(902, 11, 150, 34);
    outMeter.setBounds(1060, 11, 150, 34);
    bypassBtn.setBounds(1222, 14, 86, 28);

    pitchView.setBounds(10, 62, kBaseWidth - 20, kBaseHeight - 70);

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    setResizeLimits(990, 555, 2112, 1184);
    setSize(kBaseWidth, kBaseHeight);

    startTimerHz(30);
}

VoxCraftPitchProEditor::~VoxCraftPitchProEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void VoxCraftPitchProEditor::RootCanvas::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xff0b0f18), 0.f, 0.f,
        juce::Colour(0xff060910), 0.f, bounds.getHeight(), false));
    g.fillRect(bounds);

    // Top studio header bar
    auto hdr = juce::Rectangle<float>(0.f, 0.f, bounds.getWidth(), 56.f);
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xff171f2e), 0.f, 0.f,
        juce::Colour(0xff0e1420), 0.f, 56.f, false));
    g.fillRect(hdr);

    // Subtle cyan/purple accent underline
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xff38d2ff), 16.f, 55.f,
        juce::Colour(0xffa855f7), 340.f, 55.f, false));
    g.fillRect(0.f, 54.5f, bounds.getWidth(), 1.5f);

    // Brand badge
    g.setColour(juce::Colour(0xff38d2ff));
    g.fillRoundedRectangle(14.f, 13.f, 4.f, 30.f, 2.f);

    g.setColour(juce::Colour(0xfff1f5f9));
    g.setFont(juce::FontOptions(19.5f).withStyle("Bold"));
    g.drawText("VOXCRAFT", 26, 8, 126, 22, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff38d2ff));
    g.setFont(juce::FontOptions(19.5f).withStyle("Bold"));
    g.drawText("PITCH PRO", 142, 8, 140, 22, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff8ea2bd));
    g.setFont(juce::FontOptions(9.5f).withStyle("Bold"));
    g.drawText("REAL-TIME PITCH, FORMANT & THROAT ENGINE", 26, 31, 300, 14, juce::Justification::centredLeft);
}

void VoxCraftPitchProEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff060910));
}

void VoxCraftPitchProEditor::resized()
{
    const float sx = static_cast<float>(getWidth())  / static_cast<float>(kBaseWidth);
    const float sy = static_cast<float>(getHeight()) / static_cast<float>(kBaseHeight);
    canvas.setBounds(0, 0, kBaseWidth, kBaseHeight);
    canvas.setTransform(juce::AffineTransform::scale(sx, sy));
}

bool VoxCraftPitchProEditor::keyPressed(const juce::KeyPress& key)
{
    if (key.getModifiers().isCommandDown())
    {
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z')
        {
            if (key.getModifiers().isShiftDown()) proc.performRedo();
            else proc.performUndo();
            return true;
        }
        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y')
        {
            proc.performRedo();
            return true;
        }
    }
    return false;
}

void VoxCraftPitchProEditor::savePresetDialog()
{
    activeFileChooser = std::make_unique<juce::FileChooser>(
        "Save VoxCraft Pitch Pro Preset",
        proc.getDefaultUserPresetsFolder().getChildFile("My Vocal Tune.voxpreset"),
        "*.voxpreset");

    activeFileChooser->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting,
        [this](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f != juce::File())
            {
                if (!f.hasFileExtension(".voxpreset"))
                    f = f.withFileExtension(".voxpreset");
                proc.saveUserPresetToFile(f);
            }
        });
}

void VoxCraftPitchProEditor::loadPresetDialog()
{
    activeFileChooser = std::make_unique<juce::FileChooser>(
        "Load VoxCraft Pitch Pro Preset",
        proc.getDefaultUserPresetsFolder(),
        "*.voxpreset");

    activeFileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f.existsAsFile())
                proc.loadUserPresetFromFile(f);
        });
}

void VoxCraftPitchProEditor::timerCallback()
{
    inMeter.setValue(proc.getInputLevelDb());
    outMeter.setValue(proc.getOutputLevelDb());

    abBtnA.setToggleState(proc.getActiveABSlot() == 0, juce::dontSendNotification);
    abBtnB.setToggleState(proc.getActiveABSlot() == 1, juce::dontSendNotification);

    const auto& customName = proc.getCustomPresetName();
    if (customName.isNotEmpty())
    {
        const auto disp = "[User] " + customName;
        if (lastPresetDisplayText != disp)
        {
            lastPresetDisplayText = disp;
            presetBox.setText(disp, juce::dontSendNotification);
        }
    }
    else
    {
        const auto disp = proc.getProgramName(proc.getCurrentProgram());
        if (lastPresetDisplayText != disp)
        {
            lastPresetDisplayText = disp;
            presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
        }
    }

    pitchView.tickAndRepaint();
}
