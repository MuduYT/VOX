#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/VoxPitchProEngine.h"
#include <atomic>
#include <vector>
#include <memory>

namespace pitchdsp
{

// Cached atomic pointers so reading Pitch Pro parameters in processBlock() has ZERO allocations & ZERO map lookups!
struct PitchProParamPtrs
{
    std::atomic<float>* bypass      = nullptr;
    std::atomic<float>* hqMode      = nullptr;
    std::atomic<float>* voiceType   = nullptr;
    std::atomic<float>* keyRoot     = nullptr;
    std::atomic<float>* scaleType   = nullptr;
    std::atomic<float>* customMask  = nullptr;
    std::atomic<float>* useCustom   = nullptr;

    std::atomic<float>* retuneMs    = nullptr;
    std::atomic<float>* flexTune    = nullptr;
    std::atomic<float>* humanize    = nullptr;
    std::atomic<float>* classicMode = nullptr;

    std::atomic<float>* transpose   = nullptr;
    std::atomic<float>* detune      = nullptr;

    std::atomic<float>* formantPres = nullptr;
    std::atomic<float>* formantSt   = nullptr;
    std::atomic<float>* throatPct   = nullptr;

    std::atomic<float>* natVib      = nullptr;
    std::atomic<float>* vibRate     = nullptr;
    std::atomic<float>* vibDepth    = nullptr;
    std::atomic<float>* vibOnset    = nullptr;

    std::atomic<float>* midiTarget  = nullptr;
    std::atomic<float>* harm1       = nullptr;
    std::atomic<float>* harm2       = nullptr;
    std::atomic<float>* harmMix     = nullptr;
    std::atomic<float>* harmSpread  = nullptr;

    std::atomic<float>* mix         = nullptr;
    std::atomic<float>* outputDb    = nullptr;

    void cacheFrom(juce::AudioProcessorValueTreeState& apvts) noexcept
    {
        auto g = [&](const char* id) { return apvts.getRawParameterValue(id); };
        bypass      = g("pt_bypass");
        hqMode      = g("pt_hq");
        voiceType   = g("pt_voice");
        keyRoot     = g("pt_key");
        scaleType   = g("pt_scale");
        customMask  = g("pt_mask");
        useCustom   = g("pt_usemask");
        retuneMs    = g("pt_retune");
        flexTune    = g("pt_flex");
        humanize    = g("pt_human");
        classicMode = g("pt_classic");
        transpose   = g("pt_transp");
        detune      = g("pt_detune");
        formantPres = g("pt_fpres");
        formantSt   = g("pt_fshift");
        throatPct   = g("pt_throat");
        natVib      = g("pt_natvib");
        vibRate     = g("pt_vrate");
        vibDepth    = g("pt_vdepth");
        vibOnset    = g("pt_vonset");
        midiTarget  = g("pt_midi");
        harm1       = g("pt_h1");
        harm2       = g("pt_h2");
        harmMix     = g("pt_hmix");
        harmSpread  = g("pt_hspread");
        mix         = g("pt_mix");
        outputDb    = g("pt_out");
    }

    VoxPitchProEngine::Params readParams() const noexcept
    {
        VoxPitchProEngine::Params p;
        if (bypass == nullptr) return p;
        p.bypass          = bypass->load(std::memory_order_relaxed) > 0.5f;
        p.hqMode          = hqMode->load(std::memory_order_relaxed) > 0.5f;
        p.voiceType       = static_cast<int>(voiceType->load(std::memory_order_relaxed));
        p.keyRoot         = static_cast<int>(keyRoot->load(std::memory_order_relaxed));
        p.scaleType       = static_cast<int>(scaleType->load(std::memory_order_relaxed));
        p.customNoteMask  = static_cast<uint16_t>(std::clamp(static_cast<int>(customMask->load(std::memory_order_relaxed)), 1, 4095));
        p.useCustomMask   = useCustom->load(std::memory_order_relaxed) > 0.5f;

        p.retuneSpeedMs   = retuneMs->load(std::memory_order_relaxed);
        p.flexTune        = flexTune->load(std::memory_order_relaxed) * 0.01f;
        p.humanize        = humanize->load(std::memory_order_relaxed) * 0.01f;
        p.classicMode     = classicMode->load(std::memory_order_relaxed) > 0.5f;

        p.transposeSemi   = transpose->load(std::memory_order_relaxed);
        p.detuneCents     = detune->load(std::memory_order_relaxed);

        p.formantPreserve = formantPres->load(std::memory_order_relaxed) > 0.5f;
        p.formantShiftSt  = formantSt->load(std::memory_order_relaxed);
        p.throatLengthPct = throatPct->load(std::memory_order_relaxed);

        p.naturalVibrato  = natVib->load(std::memory_order_relaxed) * 0.01f;
        p.vibRateHz       = vibRate->load(std::memory_order_relaxed);
        p.vibDepthCents   = vibDepth->load(std::memory_order_relaxed);
        p.vibOnsetMs      = vibOnset->load(std::memory_order_relaxed);

        p.midiTargetMode  = midiTarget->load(std::memory_order_relaxed) > 0.5f;
        p.harm1Interval   = static_cast<int>(harm1->load(std::memory_order_relaxed));
        p.harm2Interval   = static_cast<int>(harm2->load(std::memory_order_relaxed));
        p.harmMix         = harmMix->load(std::memory_order_relaxed) * 0.01f;
        p.harmSpread      = harmSpread->load(std::memory_order_relaxed) * 0.01f;

        p.mix             = mix->load(std::memory_order_relaxed) * 0.01f;
        p.outputDb        = outputDb->load(std::memory_order_relaxed);
        return p;
    }
};

inline void addPitchProParameters(std::vector<std::unique_ptr<juce::RangedAudioParameter>>& p, bool defaultBypass = false)
{
    auto linR = [](float a, float b, float s = 0.1f) { return juce::NormalisableRange<float>(a, b, s); };
    auto msAttr   = []() { return juce::AudioParameterFloatAttributes().withLabel("ms"); };
    auto pctAttr  = []() { return juce::AudioParameterFloatAttributes().withLabel("%"); };
    auto stAttr   = []() { return juce::AudioParameterFloatAttributes().withLabel("st"); };
    auto ctAttr   = []() { return juce::AudioParameterFloatAttributes().withLabel("ct"); };
    auto dbAttr   = []() { return juce::AudioParameterFloatAttributes().withLabel("dB"); };
    auto hzAttr   = []() { return juce::AudioParameterFloatAttributes().withLabel("Hz"); };

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pt_bypass",1}, "Pitch Pro Bypass", defaultBypass));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pt_hq",1},     "Pitch Studio HQ Mode", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"pt_voice",1}, "Pitch Voice Type",
        juce::StringArray{ "Soprano", "Alto / Tenor", "Low Male", "Full Range" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"pt_key",1}, "Pitch Key Root",
        juce::StringArray{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"pt_scale",1}, "Pitch Scale",
        juce::StringArray{ "Chromatic", "Major", "Natural Minor", "Harmonic Minor", "Melodic Minor",
                           "Pentatonic Maj", "Pentatonic Min", "Blues", "Dorian", "Mixolydian" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"pt_mask",1}, "Pitch Custom Note Mask", 1, 4095, 2741));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pt_usemask",1}, "Pitch Custom Scale Active", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_retune",1}, "Retune Speed",
        juce::NormalisableRange<float>(0.f, 400.f, 0.5f, 0.42f), 18.f, msAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_flex",1},    "Flex-Tune",   linR(0.f, 100.f, 1.f), 25.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_human",1},   "Humanize",    linR(0.f, 100.f, 1.f), 20.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pt_classic",1},  "Classic Hard-Tune", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_transp",1},  "Transpose",   linR(-12.f, 12.f, 1.f), 0.f, stAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_detune",1},  "Detune",      linR(-50.f, 50.f, 0.5f), 0.f, ctAttr()));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pt_fpres",1},    "Formant Preserve", true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_fshift",1},  "Formant Shift", linR(-12.f, 12.f, 0.1f), 0.f, stAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_throat",1},  "Throat Length", linR(50.f, 200.f, 1.f), 100.f, pctAttr()));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_natvib",1},  "Natural Vibrato", linR(-100.f, 100.f, 1.f), 0.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_vrate",1},   "Vibrato Rate",  linR(2.0f, 9.0f, 0.05f), 5.4f, hzAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_vdepth",1},  "Vibrato Depth", linR(0.f, 100.f, 1.f), 0.f, ctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_vonset",1},  "Vibrato Onset", linR(0.f, 1000.f, 5.f), 220.f, msAttr()));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pt_midi",1},     "MIDI Note Target", false));
    const juce::StringArray harmChoices { "Off", "-12st (Oct Dn)", "-5th (Dn)", "-4th (Dn)", "-3rd (Scale)",
                                          "+3rd (Scale)", "+4th (Scale)", "+5th (Up)", "+12st (Oct Up)" };
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"pt_h1",1}, "Harmony Voice 1", harmChoices, 0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"pt_h2",1}, "Harmony Voice 2", harmChoices, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_hmix",1},    "Harmony Mix",    linR(0.f, 100.f, 1.f), 0.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_hspread",1}, "Harmony Spread", linR(0.f, 100.f, 1.f), 85.f, pctAttr()));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_mix",1},     "Pitch Mix",      linR(0.f, 100.f, 0.5f), 100.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pt_out",1},     "Pitch Output",   linR(-12.f, 12.f, 0.1f), 0.f, dbAttr()));
}

} // namespace pitchdsp
