#include "PitchProProcessor.h"
#include "PitchProEditor.h"
#include <cmath>
#include <algorithm>

VoxCraftPitchProProcessor::VoxCraftPitchProProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input",   juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "VoxCraftPitchProState", createParameterLayout())
{
    cp.cacheFrom(apvts);
    apvts.addParameterListener("pt_hq", this);

    setCurrentProgram(0);
    abStates[0] = apvts.copyState();
    abStates[1] = apvts.copyState();
}

VoxCraftPitchProProcessor::~VoxCraftPitchProProcessor()
{
    apvts.removeParameterListener("pt_hq", this);
    cancelPendingUpdate();
}

juce::AudioProcessorValueTreeState::ParameterLayout VoxCraftPitchProProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    pitchdsp::addPitchProParameters(p, false); // active by default in standalone Pitch Pro
    return { p.begin(), p.end() };
}

void VoxCraftPitchProProcessor::parameterChanged(const juce::String& paramID, float)
{
    if (paramID == "pt_hq")
        triggerAsyncUpdate();
}

void VoxCraftPitchProProcessor::handleAsyncUpdate()
{
    updateReportedLatency();
}

void VoxCraftPitchProProcessor::updateReportedLatency()
{
    const bool hq = (cp.hqMode != nullptr) && (cp.hqMode->load(std::memory_order_relaxed) > 0.5f);
    const int lat = engine.getLatencySamples(hq);
    lastHqState.store(hq, std::memory_order_relaxed);
    if (reportedLatency.exchange(lat, std::memory_order_relaxed) != lat)
        setLatencySamples(lat);
}

bool VoxCraftPitchProProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto inSet  = layouts.getMainInputChannelSet();
    const auto outSet = layouts.getMainOutputChannelSet();

    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    if (inSet == outSet)
        return true;

    // Support Mono -> Stereo vocal tracks (stereo harmony spread!)
    if (inSet == juce::AudioChannelSet::mono() && outSet == juce::AudioChannelSet::stereo())
        return true;

    return false;
}

void VoxCraftPitchProProcessor::prepareToPlay(double sampleRate, int)
{
    hostSampleRate = std::max(22050.0, sampleRate);
    engine.prepare(hostSampleRate);
    updateReportedLatency();
}

void VoxCraftPitchProProcessor::releaseResources()
{
    engine.reset();
}

void VoxCraftPitchProProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0) return;

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear(ch, 0, numSamples);
    if (totalIn == 1 && totalOut >= 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    // Keep ring buffer primed & latency-compensated even when DAW host bypasses the slot!
    auto params = cp.readParams();
    params.bypass = true;
    float* left  = buffer.getWritePointer(0);
    float* right = (totalOut >= 2) ? buffer.getWritePointer(1) : nullptr;
    engine.process(left, right, numSamples, params);

    meterInDb.store(-60.0f, std::memory_order_relaxed);
    meterOutDb.store(-60.0f, std::memory_order_relaxed);
}

void VoxCraftPitchProProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0) return;

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear(ch, 0, numSamples);

    // Mono -> Stereo: duplicate input into right channel before processing
    if (totalIn == 1 && totalOut >= 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    // Parse MIDI Note-On / Note-Off for MIDI Target Mode
    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            engine.handleMidiNoteOn(msg.getNoteNumber());
        else if (msg.isNoteOff())
            engine.handleMidiNoteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            engine.clearMidiNotes();
    }

    float* left  = buffer.getWritePointer(0);
    float* right = (totalOut >= 2) ? buffer.getWritePointer(1) : nullptr;

    float inPeak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        inPeak = std::max(inPeak, std::abs(left[i]));
        if (right) inPeak = std::max(inPeak, std::abs(right[i]));
    }
    meterInDb.store(juce::Decibels::gainToDecibels(inPeak, -60.0f), std::memory_order_relaxed);

    const auto params = cp.readParams();
    if (params.hqMode != lastHqState.load(std::memory_order_relaxed))
        triggerAsyncUpdate();

    engine.process(left, right, numSamples, params);

    float outPeak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        outPeak = std::max(outPeak, std::abs(left[i]));
        if (right) outPeak = std::max(outPeak, std::abs(right[i]));
    }
    meterOutDb.store(juce::Decibels::gainToDecibels(outPeak, -60.0f), std::memory_order_relaxed);
}

// =========================================================================
// FACTORY PRESETS (8 curated vocal tuning presets)
// =========================================================================
struct PitchPresetDef
{
    const char* name;
    std::initializer_list<std::pair<const char*, float>> values;
};

static const std::array<PitchPresetDef, 8> kPitchPresets = {{
    { "01. Modern Pop Polish (18ms)", {
        { "pt_bypass", 0.f }, { "pt_hq", 0.f }, { "pt_voice", 1.f }, { "pt_key", 0.f }, { "pt_scale", 1.f },
        { "pt_retune", 18.f }, { "pt_flex", 28.f }, { "pt_human", 22.f }, { "pt_classic", 0.f },
        { "pt_fpres", 1.f }, { "pt_fshift", 0.f }, { "pt_throat", 100.f },
        { "pt_natvib", 0.f }, { "pt_vdepth", 0.f }, { "pt_hmix", 0.f }, { "pt_mix", 100.f }
    }},
    { "02. Trap / Urban Hard-Tune (0ms Classic)", {
        { "pt_bypass", 0.f }, { "pt_hq", 0.f }, { "pt_voice", 1.f }, { "pt_key", 0.f }, { "pt_scale", 2.f },
        { "pt_retune", 0.f }, { "pt_flex", 0.f }, { "pt_human", 0.f }, { "pt_classic", 1.f },
        { "pt_fpres", 0.f }, { "pt_fshift", 0.f }, { "pt_throat", 100.f },
        { "pt_natvib", -40.f }, { "pt_vdepth", 0.f }, { "pt_hmix", 0.f }, { "pt_mix", 100.f }
    }},
    { "03. Natural R&B Smooth (45ms + Flex)", {
        { "pt_bypass", 0.f }, { "pt_hq", 1.f }, { "pt_voice", 1.f }, { "pt_key", 0.f }, { "pt_scale", 2.f },
        { "pt_retune", 45.f }, { "pt_flex", 55.f }, { "pt_human", 45.f }, { "pt_classic", 0.f },
        { "pt_fpres", 1.f }, { "pt_fshift", 0.f }, { "pt_throat", 103.f },
        { "pt_natvib", 15.f }, { "pt_vdepth", 0.f }, { "pt_hmix", 0.f }, { "pt_mix", 100.f }
    }},
    { "04. Deep Baritone Throat (138%)", {
        { "pt_bypass", 0.f }, { "pt_hq", 1.f }, { "pt_voice", 2.f }, { "pt_key", 0.f }, { "pt_scale", 0.f },
        { "pt_retune", 22.f }, { "pt_flex", 20.f }, { "pt_human", 15.f }, { "pt_classic", 0.f },
        { "pt_transp", -2.f }, { "pt_fpres", 1.f }, { "pt_fshift", -2.5f }, { "pt_throat", 138.f },
        { "pt_mix", 100.f }
    }},
    { "05. Bright Pop Formant Chop (+4st)", {
        { "pt_bypass", 0.f }, { "pt_hq", 1.f }, { "pt_voice", 0.f }, { "pt_key", 0.f }, { "pt_scale", 1.f },
        { "pt_retune", 6.f }, { "pt_flex", 10.f }, { "pt_human", 10.f }, { "pt_classic", 0.f },
        { "pt_fpres", 1.f }, { "pt_fshift", 4.0f }, { "pt_throat", 82.f },
        { "pt_mix", 100.f }
    }},
    { "06. Lush 3rd + 5th Vocal Harmony", {
        { "pt_bypass", 0.f }, { "pt_hq", 1.f }, { "pt_voice", 1.f }, { "pt_key", 0.f }, { "pt_scale", 1.f },
        { "pt_retune", 16.f }, { "pt_flex", 25.f }, { "pt_human", 20.f }, { "pt_classic", 0.f },
        { "pt_fpres", 1.f }, { "pt_fshift", 0.f }, { "pt_throat", 100.f },
        { "pt_h1", 5.f }, { "pt_h2", 7.f }, { "pt_hmix", 38.f }, { "pt_hspread", 85.f },
        { "pt_mix", 100.f }
    }},
    { "07. Dual Octave Thickener (-12/+12)", {
        { "pt_bypass", 0.f }, { "pt_hq", 1.f }, { "pt_voice", 1.f }, { "pt_key", 0.f }, { "pt_scale", 0.f },
        { "pt_retune", 12.f }, { "pt_flex", 15.f }, { "pt_human", 15.f }, { "pt_classic", 0.f },
        { "pt_fpres", 1.f }, { "pt_fshift", 0.f }, { "pt_throat", 100.f },
        { "pt_h1", 1.f }, { "pt_h2", 8.f }, { "pt_hmix", 32.f }, { "pt_hspread", 90.f },
        { "pt_mix", 100.f }
    }},
    { "08. Init / Chromatic Neutral", {
        { "pt_bypass", 0.f }, { "pt_hq", 0.f }, { "pt_voice", 3.f }, { "pt_key", 0.f }, { "pt_scale", 0.f },
        { "pt_retune", 35.f }, { "pt_flex", 30.f }, { "pt_human", 25.f }, { "pt_classic", 0.f },
        { "pt_fpres", 1.f }, { "pt_fshift", 0.f }, { "pt_throat", 100.f },
        { "pt_mix", 100.f }
    }}
}};

int VoxCraftPitchProProcessor::getNumPrograms() { return static_cast<int>(kPitchPresets.size()); }

const juce::String VoxCraftPitchProProcessor::getProgramName(int index)
{
    if (index >= 0 && index < getNumPrograms())
        return kPitchPresets[static_cast<size_t>(index)].name;
    return "Init";
}

void VoxCraftPitchProProcessor::changeProgramName(int, const juce::String&) {}

void VoxCraftPitchProProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    currentPresetIndex = index;
    customPresetName.clear();

    // Reset all parameters to default first so sparse presets never leak previous state
    for (auto* param : getParameters())
    {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(param))
            rp->setValueNotifyingHost(rp->getDefaultValue());
    }

    for (const auto& kv : kPitchPresets[static_cast<size_t>(index)].values)
    {
        if (auto* p = apvts.getParameter(kv.first))
            p->setValueNotifyingHost(p->convertTo0to1(kv.second));
    }
    updateReportedLatency();
}

// =========================================================================
// USER PRESETS (.voxpreset) & PERSISTENT A/B COMPARE
// =========================================================================
juce::File VoxCraftPitchProProcessor::getDefaultUserPresetsFolder() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                   .getChildFile("VoxCraft Audio")
                   .getChildFile("Pitch Pro Presets");
    dir.createDirectory();
    return dir;
}

bool VoxCraftPitchProProcessor::saveUserPresetToFile(const juce::File& file)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (!xml) return false;
    xml->setAttribute("presetFormat", "VoxCraftPitchPro");
    xml->setAttribute("presetVersion", 1);
    xml->setAttribute("presetName", file.getFileNameWithoutExtension());
    if (xml->writeTo(file))
    {
        customPresetName = file.getFileNameWithoutExtension();
        return true;
    }
    return false;
}

bool VoxCraftPitchProProcessor::loadUserPresetFromFile(const juce::File& file)
{
    if (!file.existsAsFile()) return false;
    auto xml = juce::XmlDocument::parse(file);
    if (!xml || !xml->hasTagName(apvts.state.getType())) return false;
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    customPresetName = file.getFileNameWithoutExtension();
    updateReportedLatency();
    return true;
}

void VoxCraftPitchProProcessor::switchABSlot(int targetSlot)
{
    targetSlot = std::clamp(targetSlot, 0, 1);
    if (targetSlot == activeABSlot) return;
    abStates[static_cast<size_t>(activeABSlot)] = apvts.copyState();
    activeABSlot = targetSlot;
    if (abStates[static_cast<size_t>(activeABSlot)].isValid())
        apvts.replaceState(abStates[static_cast<size_t>(activeABSlot)].createCopy());
    updateReportedLatency();
}

void VoxCraftPitchProProcessor::copyCurrentToOtherABSlot()
{
    const int other = 1 - activeABSlot;
    abStates[static_cast<size_t>(activeABSlot)] = apvts.copyState();
    abStates[static_cast<size_t>(other)] = apvts.copyState();
}

void VoxCraftPitchProProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    abStates[static_cast<size_t>(activeABSlot)] = apvts.copyState();
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (!xml) return;

    xml->setAttribute("presetIndex", currentPresetIndex);
    xml->setAttribute("customPresetName", customPresetName);
    xml->setAttribute("activeABSlot", activeABSlot);

    const int otherSlot = 1 - activeABSlot;
    if (abStates[static_cast<size_t>(otherSlot)].isValid())
    {
        if (auto otherXml = abStates[static_cast<size_t>(otherSlot)].createXml())
        {
            auto* holder = new juce::XmlElement("OtherABSlot");
            holder->addChildElement(otherXml.release());
            xml->addChildElement(holder);
        }
    }
    copyXmlToBinary(*xml, destData);
}

void VoxCraftPitchProProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;

    currentPresetIndex = xml->getIntAttribute("presetIndex", 0);
    customPresetName   = xml->getStringAttribute("customPresetName", "");
    activeABSlot       = std::clamp(xml->getIntAttribute("activeABSlot", 0), 0, 1);

    juce::ValueTree otherTree;
    if (auto* holder = xml->getChildByName("OtherABSlot"))
    {
        if (auto* child = holder->getFirstChildElement())
            otherTree = juce::ValueTree::fromXml(*child);
        xml->removeChildElement(holder, true);
    }

    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    abStates[static_cast<size_t>(activeABSlot)] = apvts.copyState();
    abStates[static_cast<size_t>(1 - activeABSlot)] = otherTree.isValid() ? otherTree : apvts.copyState();
    updateReportedLatency();
}

juce::AudioProcessorEditor* VoxCraftPitchProProcessor::createEditor()
{
    return new VoxCraftPitchProEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoxCraftPitchProProcessor();
}
