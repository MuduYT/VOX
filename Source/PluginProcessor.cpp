#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct PresetEntry
{
    const char* name;
    std::initializer_list<std::pair<const char*, float>> values;
};

static const PresetEntry kFactoryPresets[] =
{
    {
        "1. Lead Vocal Gold (76 + 660)",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 1.0f }, { "global_mix", 100.0f },
            // 1. Cleanup EQ
            { "clean_bypass", 0.0f }, { "clean_lowcut", 2.0f }, { "clean_mud_freq", 245.0f }, { "clean_mud_cut", 2.5f },
            { "clean_box_freq", 500.0f }, { "clean_box_thresh", -22.0f }, { "clean_box_cut", 3.8f },
            // 2. Preamp (1073 Transformer)
            { "pre_bypass", 0.0f }, { "pre_mode", 0.0f }, { "pre_drive", 5.5f }, { "pre_tone", 0.20f }, { "pre_trim", 0.0f },
            // 3. Pre De-Esser (Gentle)
            { "ds1_bypass", 0.0f }, { "ds1_freq", 6800.0f }, { "ds1_thresh", -23.0f }, { "ds1_range", 3.5f }, { "ds1_listen", 0.0f },
            // 4. FET 1176 (Blackface 4:1, Fast Release 6.5)
            { "fet_bypass", 0.0f }, { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 21.0f }, { "fet_output", 20.5f },
            { "fet_attack", 4.2f }, { "fet_release", 6.5f }, { "fet_schpf", 1.0f }, { "fet_mix", 100.0f },
            // 5. Fairchild 660 (TC 2 Creamy Vocal Glue)
            { "fc_bypass", 0.0f }, { "fc_input", 0.0f }, { "fc_thresh", 4.6f }, { "fc_tc", 1.0f }, { "fc_bias", 0.42f }, { "fc_makeup", 2.2f },
            // 6. Pultec MEQ-5
            { "meq_bypass", 0.0f }, { "meq_lp_freq", 1.0f }, { "meq_lp_gain", 1.2f },
            { "meq_dip_freq", 3.0f }, { "meq_dip_gain", 1.5f }, { "meq_hp_freq", 2.0f }, { "meq_hp_gain", 1.8f },
            // 7. Pultec EQP-1A (60Hz Tight Trick + 12kHz Silk Air)
            { "eqp_bypass", 0.0f }, { "eqp_lf_freq", 2.0f }, { "eqp_lf_boost", 1.8f }, { "eqp_lf_atten", 1.2f },
            { "eqp_hf_freq", 5.0f }, { "eqp_hf_boost", 3.2f }, { "eqp_hf_bw", 6.5f }, { "eqp_ha_freq", 2.0f }, { "eqp_ha_atten", 0.5f },
            // 8. Final De-Esser
            { "ds2_bypass", 0.0f }, { "ds2_shape", 1.0f }, { "ds2_freq", 7600.0f }, { "ds2_thresh", -21.0f }, { "ds2_range", 5.0f }, { "ds2_listen", 0.0f }
        }
    },
    {
        "2. Modern Pop Silk (610 Tube + 16k Air)",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 1.0f }, { "global_mix", 100.0f },
            { "clean_bypass", 0.0f }, { "clean_lowcut", 3.0f }, { "clean_mud_freq", 235.0f }, { "clean_mud_cut", 3.2f },
            { "clean_box_freq", 490.0f }, { "clean_box_thresh", -23.0f }, { "clean_box_cut", 4.2f },
            { "pre_bypass", 0.0f }, { "pre_mode", 1.0f }, { "pre_drive", 7.0f }, { "pre_tone", 0.35f }, { "pre_trim", 0.0f },
            { "ds1_bypass", 0.0f }, { "ds1_freq", 6500.0f }, { "ds1_thresh", -24.0f }, { "ds1_range", 4.0f }, { "ds1_listen", 0.0f },
            { "fet_bypass", 0.0f }, { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 22.0f }, { "fet_output", 21.0f },
            { "fet_attack", 4.6f }, { "fet_release", 6.7f }, { "fet_schpf", 1.0f }, { "fet_mix", 100.0f },
            { "fc_bypass", 0.0f }, { "fc_input", 0.5f }, { "fc_thresh", 5.0f }, { "fc_tc", 1.0f }, { "fc_bias", 0.38f }, { "fc_makeup", 2.5f },
            { "meq_bypass", 0.0f }, { "meq_lp_freq", 0.0f }, { "meq_lp_gain", 0.8f },
            { "meq_dip_freq", 4.0f }, { "meq_dip_gain", 1.2f }, { "meq_hp_freq", 3.0f }, { "meq_hp_gain", 2.2f },
            { "eqp_bypass", 0.0f }, { "eqp_lf_freq", 3.0f }, { "eqp_lf_boost", 1.6f }, { "eqp_lf_atten", 1.4f },
            { "eqp_hf_freq", 6.0f }, { "eqp_hf_boost", 4.4f }, { "eqp_hf_bw", 7.2f }, { "eqp_ha_freq", 2.0f }, { "eqp_ha_atten", 0.8f },
            { "ds2_bypass", 0.0f }, { "ds2_shape", 1.0f }, { "ds2_freq", 7800.0f }, { "ds2_thresh", -22.0f }, { "ds2_range", 6.2f }, { "ds2_listen", 0.0f }
        }
    },
    {
        "3. Rap / In-Your-Face (Blue Stripe 8:1)",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 1.0f }, { "global_mix", 100.0f },
            { "clean_bypass", 0.0f }, { "clean_lowcut", 3.0f }, { "clean_mud_freq", 260.0f }, { "clean_mud_cut", 3.5f },
            { "clean_box_freq", 510.0f }, { "clean_box_thresh", -21.0f }, { "clean_box_cut", 5.0f },
            { "pre_bypass", 0.0f }, { "pre_mode", 0.0f }, { "pre_drive", 9.0f }, { "pre_tone", 0.30f }, { "pre_trim", -0.5f },
            { "ds1_bypass", 0.0f }, { "ds1_freq", 6400.0f }, { "ds1_thresh", -24.0f }, { "ds1_range", 4.2f }, { "ds1_listen", 0.0f },
            { "fet_bypass", 0.0f }, { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 23.5f }, { "fet_output", 21.5f },
            { "fet_attack", 3.8f }, { "fet_release", 6.8f }, { "fet_schpf", 2.0f }, { "fet_mix", 100.0f },
            { "fc_bypass", 0.0f }, { "fc_input", 0.0f }, { "fc_thresh", 4.2f }, { "fc_tc", 0.0f }, { "fc_bias", 0.58f }, { "fc_makeup", 2.0f },
            { "meq_bypass", 0.0f }, { "meq_lp_freq", 0.0f }, { "meq_lp_gain", 1.5f },
            { "meq_dip_freq", 2.0f }, { "meq_dip_gain", 2.0f }, { "meq_hp_freq", 1.0f }, { "meq_hp_gain", 2.5f },
            { "eqp_bypass", 0.0f }, { "eqp_lf_freq", 2.0f }, { "eqp_lf_boost", 2.2f }, { "eqp_lf_atten", 1.8f },
            { "eqp_hf_freq", 4.0f }, { "eqp_hf_boost", 3.0f }, { "eqp_hf_bw", 5.5f }, { "eqp_ha_freq", 2.0f }, { "eqp_ha_atten", 0.0f },
            { "ds2_bypass", 0.0f }, { "ds2_shape", 0.0f }, { "ds2_freq", 7200.0f }, { "ds2_thresh", -21.0f }, { "ds2_range", 5.8f }, { "ds2_listen", 0.0f }
        }
    },
    {
        "4. All-Buttons Parallel + 660 Glue",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 1.0f }, { "global_mix", 100.0f },
            { "clean_bypass", 0.0f }, { "clean_lowcut", 2.0f }, { "clean_mud_freq", 250.0f }, { "clean_mud_cut", 2.8f },
            { "clean_box_freq", 500.0f }, { "clean_box_thresh", -22.0f }, { "clean_box_cut", 4.0f },
            { "pre_bypass", 0.0f }, { "pre_mode", 0.0f }, { "pre_drive", 7.5f }, { "pre_tone", 0.15f }, { "pre_trim", 0.0f },
            { "ds1_bypass", 0.0f }, { "ds1_freq", 6800.0f }, { "ds1_thresh", -23.0f }, { "ds1_range", 3.8f }, { "ds1_listen", 0.0f },
            { "fet_bypass", 0.0f }, { "fet_rev", 1.0f }, { "fet_ratio", 4.0f }, { "fet_input", 25.0f }, { "fet_output", 22.0f },
            { "fet_attack", 3.5f }, { "fet_release", 6.6f }, { "fet_schpf", 2.0f }, { "fet_mix", 48.0f },
            { "fc_bypass", 0.0f }, { "fc_input", 0.0f }, { "fc_thresh", 4.8f }, { "fc_tc", 4.0f }, { "fc_bias", 0.45f }, { "fc_makeup", 2.4f },
            { "meq_bypass", 0.0f }, { "meq_lp_freq", 1.0f }, { "meq_lp_gain", 1.0f },
            { "meq_dip_freq", 3.0f }, { "meq_dip_gain", 1.5f }, { "meq_hp_freq", 2.0f }, { "meq_hp_gain", 2.0f },
            { "eqp_bypass", 0.0f }, { "eqp_lf_freq", 3.0f }, { "eqp_lf_boost", 1.8f }, { "eqp_lf_atten", 1.2f },
            { "eqp_hf_freq", 5.0f }, { "eqp_hf_boost", 3.4f }, { "eqp_hf_bw", 6.5f }, { "eqp_ha_freq", 2.0f }, { "eqp_ha_atten", 0.5f },
            { "ds2_bypass", 0.0f }, { "ds2_shape", 1.0f }, { "ds2_freq", 7600.0f }, { "ds2_thresh", -21.0f }, { "ds2_range", 5.5f }, { "ds2_listen", 0.0f }
        }
    },
    {
        "5. Warm Soul / R&B Ballad",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 1.0f }, { "global_mix", 100.0f },
            { "clean_bypass", 0.0f }, { "clean_lowcut", 1.0f }, { "clean_mud_freq", 240.0f }, { "clean_mud_cut", 2.0f },
            { "clean_box_freq", 500.0f }, { "clean_box_thresh", -23.0f }, { "clean_box_cut", 3.2f },
            { "pre_bypass", 0.0f }, { "pre_mode", 1.0f }, { "pre_drive", 8.5f }, { "pre_tone", -0.15f }, { "pre_trim", 0.0f },
            { "ds1_bypass", 0.0f }, { "ds1_freq", 6600.0f }, { "ds1_thresh", -24.0f }, { "ds1_range", 3.2f }, { "ds1_listen", 0.0f },
            { "fet_bypass", 0.0f }, { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 19.8f }, { "fet_output", 19.5f },
            { "fet_attack", 3.6f }, { "fet_release", 5.8f }, { "fet_schpf", 1.0f }, { "fet_mix", 100.0f },
            { "fc_bypass", 0.0f }, { "fc_input", 0.5f }, { "fc_thresh", 5.4f }, { "fc_tc", 2.0f }, { "fc_bias", 0.32f }, { "fc_makeup", 2.8f },
            { "meq_bypass", 0.0f }, { "meq_lp_freq", 1.0f }, { "meq_lp_gain", 1.8f },
            { "meq_dip_freq", 5.0f }, { "meq_dip_gain", 1.2f }, { "meq_hp_freq", 2.0f }, { "meq_hp_gain", 1.4f },
            { "eqp_bypass", 0.0f }, { "eqp_lf_freq", 3.0f }, { "eqp_lf_boost", 2.4f }, { "eqp_lf_atten", 1.2f },
            { "eqp_hf_freq", 4.0f }, { "eqp_hf_boost", 2.8f }, { "eqp_hf_bw", 7.5f }, { "eqp_ha_freq", 2.0f }, { "eqp_ha_atten", 1.0f },
            { "ds2_bypass", 0.0f }, { "ds2_shape", 1.0f }, { "ds2_freq", 7400.0f }, { "ds2_thresh", -22.0f }, { "ds2_range", 4.5f }, { "ds2_listen", 0.0f }
        }
    },
    {
        "6. Init / Flat Hardware Strip",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 0.0f }, { "global_mix", 100.0f },
            { "clean_bypass", 0.0f }, { "clean_lowcut", 0.0f }, { "clean_mud_freq", 250.0f }, { "clean_mud_cut", 0.0f },
            { "clean_box_freq", 500.0f }, { "clean_box_thresh", -20.0f }, { "clean_box_cut", 0.0f },
            { "pre_bypass", 0.0f }, { "pre_mode", 0.0f }, { "pre_drive", 0.0f }, { "pre_tone", 0.0f }, { "pre_trim", 0.0f },
            { "ds1_bypass", 0.0f }, { "ds1_freq", 6800.0f }, { "ds1_thresh", -20.0f }, { "ds1_range", 0.0f }, { "ds1_listen", 0.0f },
            { "fet_bypass", 0.0f }, { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 18.0f }, { "fet_output", 18.0f },
            { "fet_attack", 4.5f }, { "fet_release", 6.5f }, { "fet_schpf", 1.0f }, { "fet_mix", 100.0f },
            { "fc_bypass", 0.0f }, { "fc_input", 0.0f }, { "fc_thresh", 0.0f }, { "fc_tc", 1.0f }, { "fc_bias", 0.45f }, { "fc_makeup", 0.0f },
            { "meq_bypass", 0.0f }, { "meq_lp_freq", 1.0f }, { "meq_lp_gain", 0.0f },
            { "meq_dip_freq", 3.0f }, { "meq_dip_gain", 0.0f }, { "meq_hp_freq", 2.0f }, { "meq_hp_gain", 0.0f },
            { "eqp_bypass", 0.0f }, { "eqp_lf_freq", 2.0f }, { "eqp_lf_boost", 0.0f }, { "eqp_lf_atten", 0.0f },
            { "eqp_hf_freq", 5.0f }, { "eqp_hf_boost", 0.0f }, { "eqp_hf_bw", 5.0f }, { "eqp_ha_freq", 2.0f }, { "eqp_ha_atten", 0.0f },
            { "ds2_bypass", 0.0f }, { "ds2_shape", 1.0f }, { "ds2_freq", 7600.0f }, { "ds2_thresh", -20.0f }, { "ds2_range", 0.0f }, { "ds2_listen", 0.0f }
        }
    }
};

constexpr int kNumFactoryPresets = static_cast<int>(std::size(kFactoryPresets));
} // namespace

Vox76660AudioProcessor::Vox76660AudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "VOX76660_PARAMS", createParameterLayout())
{
    lastInputGainDb = apvts.getRawParameterValue("in_gain")->load();
    apvts.addParameterListener("in_gain", this);
}

Vox76660AudioProcessor::~Vox76660AudioProcessor()
{
    apvts.removeParameterListener("in_gain", this);
}

juce::AudioProcessorValueTreeState::ParameterLayout Vox76660AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto dbRange = [](float minV, float maxV, float step = 0.1f)
    {
        return juce::NormalisableRange<float>(minV, maxV, step);
    };

    // ==================== GLOBAL MASTER CONTROLS ====================
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "in_gain", 1 }, "Input Gain", dbRange(-24.0f, 24.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "out_gain", 1 }, "Output Gain", dbRange(-24.0f, 24.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "io_link", 1 }, "I/O Auto-Link", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "oversampling", 1 }, "Oversampling",
        juce::StringArray{ "1x (Zero Latency)", "2x Oversampling", "4x Oversampling" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "global_mix", 1 }, "Global Dry/Wet", dbRange(0.0f, 100.0f, 0.5f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "global_bypass", 1 }, "Global Bypass", false));

    // ==================== 1. CLEANUP EQ ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "clean_bypass", 1 }, "1. Cleanup Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "clean_lowcut", 1 }, "Low-Cut Freq",
        juce::StringArray{ "Off", "60 Hz", "80 Hz", "100 Hz", "120 Hz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "clean_mud_freq", 1 }, "Mud Freq",
        juce::NormalisableRange<float>(200.0f, 300.0f, 1.0f), 245.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "clean_mud_cut", 1 }, "Mud Reduction", dbRange(0.0f, 12.0f), 2.5f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "clean_box_freq", 1 }, "Boxy Dyn Freq",
        juce::NormalisableRange<float>(380.0f, 650.0f, 1.0f), 500.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "clean_box_thresh", 1 }, "Boxy Dyn Thresh", dbRange(-42.0f, 0.0f), -22.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "clean_box_cut", 1 }, "Boxy Max Cut", dbRange(0.0f, 12.0f), 3.8f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // ==================== 2. VOCAL PREAMP ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "pre_bypass", 1 }, "2. Preamp Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "pre_mode", 1 }, "Preamp Type",
        juce::StringArray{ "1073 Transformer", "610 Tube" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "pre_drive", 1 }, "Preamp Drive", dbRange(0.0f, 24.0f), 5.5f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "pre_tone", 1 }, "Preamp Tone/Air",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.20f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "pre_trim", 1 }, "Preamp Trim", dbRange(-12.0f, 12.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // ==================== 3. PRE DE-ESSER (GENTLE) ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ds1_bypass", 1 }, "3. Pre De-Esser Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ds1_freq", 1 }, "Pre DS Freq",
        juce::NormalisableRange<float>(4000.0f, 11000.0f, 10.0f, 0.65f), 6800.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ds1_thresh", 1 }, "Pre DS Threshold", dbRange(-48.0f, 0.0f), -23.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ds1_range", 1 }, "Pre DS Amount", dbRange(0.0f, 10.0f), 3.5f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ds1_listen", 1 }, "Pre DS S-Listen", false));

    // ==================== 4. FET 1176 COMPRESSOR ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "fet_bypass", 1 }, "4. FET 1176 Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "fet_rev", 1 }, "1176 Revision",
        juce::StringArray{ "Rev E (Blackface)", "Rev A (Blue Stripe)" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "fet_ratio", 1 }, "1176 Ratio",
        juce::StringArray{ "4:1", "8:1", "12:1", "20:1", "ALL" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fet_input", 1 }, "1176 Input", dbRange(0.0f, 48.0f), 21.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fet_output", 1 }, "1176 Output", dbRange(0.0f, 48.0f), 20.5f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fet_attack", 1 }, "1176 Attack", dbRange(1.0f, 7.0f, 0.05f), 4.2f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fet_release", 1 }, "1176 Release", dbRange(1.0f, 7.0f, 0.05f), 6.5f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "fet_schpf", 1 }, "1176 SC Filter",
        juce::StringArray{ "Off", "90 Hz", "150 Hz" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fet_mix", 1 }, "1176 Parallel Mix", dbRange(0.0f, 100.0f, 0.5f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    // ==================== 5. FAIRCHILD 660 ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "fc_bypass", 1 }, "5. Fairchild 660 Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fc_input", 1 }, "660 Input Gain", dbRange(-12.0f, 18.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fc_thresh", 1 }, "660 Threshold", dbRange(0.0f, 10.0f, 0.05f), 4.6f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "fc_tc", 1 }, "660 Time Constant",
        juce::StringArray{ "TC 1 (0.2ms / 0.3s)", "TC 2 (0.2ms / 0.8s)", "TC 3 (0.4ms / 2.0s)",
                           "TC 4 (0.8ms / 5.0s)", "TC 5 (Dual Prog)", "TC 6 (Dual Sustain)" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fc_bias", 1 }, "660 DC Bias (Knee)", dbRange(0.0f, 1.0f, 0.01f), 0.42f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "fc_makeup", 1 }, "660 Make-Up", dbRange(-12.0f, 18.0f), 2.2f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    // ==================== 6. PULTEC MEQ-5 ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "meq_bypass", 1 }, "6. MEQ-5 Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "meq_lp_freq", 1 }, "MEQ Low Peak Freq",
        juce::StringArray{ "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1000 Hz" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "meq_lp_gain", 1 }, "MEQ Low Peak", dbRange(0.0f, 10.0f), 1.2f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "meq_dip_freq", 1 }, "MEQ Mid Dip Freq",
        juce::StringArray{ "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz", "7 kHz" }, 3));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "meq_dip_gain", 1 }, "MEQ Mid Dip", dbRange(0.0f, 10.0f), 1.5f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "meq_hp_freq", 1 }, "MEQ High Peak Freq",
        juce::StringArray{ "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "meq_hp_gain", 1 }, "MEQ High Peak", dbRange(0.0f, 10.0f), 1.8f));

    // ==================== 7. PULTEC EQP-1A ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "eqp_bypass", 1 }, "7. EQP-1A Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "eqp_lf_freq", 1 }, "EQP Low Freq",
        juce::StringArray{ "20 Hz", "30 Hz", "60 Hz", "100 Hz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "eqp_lf_boost", 1 }, "EQP Low Boost", dbRange(0.0f, 10.0f), 1.8f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "eqp_lf_atten", 1 }, "EQP Low Atten", dbRange(0.0f, 10.0f), 1.2f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "eqp_hf_freq", 1 }, "EQP High Freq",
        juce::StringArray{ "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" }, 5));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "eqp_hf_boost", 1 }, "EQP High Boost", dbRange(0.0f, 10.0f), 3.2f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "eqp_hf_bw", 1 }, "EQP Bandwidth", dbRange(0.0f, 10.0f), 6.5f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "eqp_ha_freq", 1 }, "EQP High Atten Sel",
        juce::StringArray{ "5 kHz", "10 kHz", "20 kHz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "eqp_ha_atten", 1 }, "EQP High Atten", dbRange(0.0f, 10.0f), 0.5f));

    // ==================== 8. FINAL DE-ESSER ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ds2_bypass", 1 }, "8. Final De-Esser Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ds2_shape", 1 }, "Final DS Shape",
        juce::StringArray{ "Focused Bell", "Smooth High-Shelf" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ds2_freq", 1 }, "Final DS Freq",
        juce::NormalisableRange<float>(4000.0f, 14000.0f, 10.0f, 0.65f), 7600.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ds2_thresh", 1 }, "Final DS Threshold", dbRange(-48.0f, 0.0f), -21.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ds2_range", 1 }, "Final DS Range", dbRange(0.0f, 14.0f), 5.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ds2_listen", 1 }, "Final DS S-Listen", false));

    return { p.begin(), p.end() };
}

void Vox76660AudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == "in_gain")
    {
        const float deltaDb = newValue - lastInputGainDb;
        lastInputGainDb = newValue;

        const bool linked = apvts.getRawParameterValue("io_link")->load() > 0.5f;
        if (linked && !isUpdatingLinkedGain.load(std::memory_order_relaxed) && std::abs(deltaDb) > 0.0001f)
        {
            isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
            if (auto* outParam = apvts.getParameter("out_gain"))
            {
                const float curOutDb = apvts.getRawParameterValue("out_gain")->load();
                const float newOutDb = std::clamp(curOutDb - deltaDb, -24.0f, 24.0f);
                outParam->setValueNotifyingHost(outParam->convertTo0to1(newOutDb));
            }
            isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
        }
    }
}

bool Vox76660AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto inSet = layouts.getMainInputChannelSet();
    const auto outSet = layouts.getMainOutputChannelSet();

    if (inSet != outSet)
        return false;

    return (inSet == juce::AudioChannelSet::mono() || inSet == juce::AudioChannelSet::stereo());
}

void Vox76660AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    hostSampleRate = std::max(sampleRate, 8000.0);
    maxBlockSize = std::max(samplesPerBlock, 32);

    const size_t numCh = static_cast<size_t>(std::max(1, getTotalNumOutputChannels()));

    oversampler2x = std::make_unique<juce::dsp::Oversampling<float>>(
        numCh, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampler4x = std::make_unique<juce::dsp::Oversampling<float>>(
        numCh, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);

    oversampler2x->initProcessing(static_cast<size_t>(maxBlockSize));
    oversampler4x->initProcessing(static_cast<size_t>(maxBlockSize));

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = hostSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(maxBlockSize);
    spec.numChannels = static_cast<juce::uint32>(numCh);

    dryDelayLine.prepare(spec);
    dryDelayLine.setMaximumDelayInSamples(2048);
    dryBuffer.setSize(2, maxBlockSize);

    smoothedInGain.reset(hostSampleRate, 0.015);
    smoothedOutGain.reset(hostSampleRate, 0.015);
    smoothedGlobalMix.reset(hostSampleRate, 0.015);

    const int osIdx = static_cast<int>(apvts.getRawParameterValue("oversampling")->load());
    activeOversamplingIdx = -1;
    updateOversamplingLatency(osIdx);
}

void Vox76660AudioProcessor::prepareChainForRate(double effectiveRate, bool enableDeEsserLookahead)
{
    cleanupEQ.prepare(effectiveRate);
    vocalPreamp.prepare(effectiveRate);
    deEsser1.prepare(effectiveRate, true, enableDeEsserLookahead);
    fet1176.prepare(effectiveRate);
    fairchild660.prepare(effectiveRate);
    pultecMEQ5.prepare(effectiveRate);
    pultecEQP1A.prepare(effectiveRate);
    deEsser2.prepare(effectiveRate, false, enableDeEsserLookahead);
}

void Vox76660AudioProcessor::updateOversamplingLatency(int osIndex)
{
    osIndex = std::clamp(osIndex, 0, 2);
    if (osIndex == activeOversamplingIdx)
        return;

    activeOversamplingIdx = osIndex;

    double mult = 1.0;
    float latencyF = 0.0f;
    if (osIndex == 1 && oversampler2x != nullptr)
    {
        mult = 2.0;
        oversampler2x->reset();
        latencyF = oversampler2x->getLatencyInSamples();
    }
    else if (osIndex == 2 && oversampler4x != nullptr)
    {
        mult = 4.0;
        oversampler4x->reset();
        latencyF = oversampler4x->getLatencyInSamples();
    }

    const bool useLookahead = (osIndex > 0);
    prepareChainForRate(hostSampleRate * mult, useLookahead);

    const float deEssLatHost = static_cast<float>(deEsser1.getLatencySamples() + deEsser2.getLatencySamples()) / static_cast<float>(mult);
    const float totalLatF = latencyF + deEssLatHost;

    currentLatencySamples = static_cast<int>(std::round(totalLatF));
    dryDelayLine.reset();
    dryDelayLine.setDelay(totalLatF);
    setLatencySamples(currentLatencySamples);
}

void Vox76660AudioProcessor::releaseResources()
{
}

void Vox76660AudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused(midi);
    // Maintain PDC delay compensation when host bypasses plugin
    const int numCh = std::min(buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    if (currentLatencySamples > 0)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < numCh; ++ch)
            {
                float* ptr = buffer.getWritePointer(ch);
                dryDelayLine.pushSample(ch, ptr[i]);
                ptr[i] = dryDelayLine.popSample(ch);
            }
        }
    }
}

void Vox76660AudioProcessor::runVocalChain(float* const* channelPtrs, int numChannels, int numSamples)
{
    // 1. Cleanup EQ
    voxdsp::CleanupEQ::Params cleanP;
    cleanP.bypass       = apvts.getRawParameterValue("clean_bypass")->load() > 0.5f;
    cleanP.lowCutChoice = static_cast<int>(apvts.getRawParameterValue("clean_lowcut")->load());
    cleanP.mudFreqHz    = apvts.getRawParameterValue("clean_mud_freq")->load();
    cleanP.mudCutDb     = apvts.getRawParameterValue("clean_mud_cut")->load();
    cleanP.boxFreqHz    = apvts.getRawParameterValue("clean_box_freq")->load();
    cleanP.boxThreshDb  = apvts.getRawParameterValue("clean_box_thresh")->load();
    cleanP.boxMaxCutDb  = apvts.getRawParameterValue("clean_box_cut")->load();
    cleanupEQ.process(channelPtrs, numChannels, numSamples, cleanP);

    // 2. Vocal Preamp (Post-Cleanup so sub-bass rumble never muddies the tube/transformer!)
    voxdsp::VocalPreamp::Params preP;
    preP.bypass  = apvts.getRawParameterValue("pre_bypass")->load() > 0.5f;
    preP.mode    = static_cast<int>(apvts.getRawParameterValue("pre_mode")->load());
    preP.driveDb = apvts.getRawParameterValue("pre_drive")->load();
    preP.tone    = apvts.getRawParameterValue("pre_tone")->load();
    preP.trimDb  = apvts.getRawParameterValue("pre_trim")->load();
    vocalPreamp.process(channelPtrs, numChannels, numSamples, preP);

    // 3. Pre-Comp De-Esser (Gentle)
    voxdsp::VocalDeEsser::Params ds1P;
    ds1P.bypass      = apvts.getRawParameterValue("ds1_bypass")->load() > 0.5f;
    ds1P.freqHz      = apvts.getRawParameterValue("ds1_freq")->load();
    ds1P.thresholdDb = apvts.getRawParameterValue("ds1_thresh")->load();
    ds1P.maxRangeDb  = apvts.getRawParameterValue("ds1_range")->load();
    ds1P.filterShape = 0; // Focused Bell pre-comp
    ds1P.listenSolo  = apvts.getRawParameterValue("ds1_listen")->load() > 0.5f;
    deEsser1.process(channelPtrs, numChannels, numSamples, ds1P);

    // If S-Listen is soloed on De-Esser 1, skip downstream stages so user hears exact sibilance band
    if (ds1P.listenSolo && !ds1P.bypass)
        return;

    // 4. FET 1176 Compressor
    voxdsp::Fet1176Compressor::Params fetP;
    fetP.bypass      = apvts.getRawParameterValue("fet_bypass")->load() > 0.5f;
    fetP.revision    = static_cast<int>(apvts.getRawParameterValue("fet_rev")->load());
    fetP.ratioIndex  = static_cast<int>(apvts.getRawParameterValue("fet_ratio")->load());
    fetP.inputDb     = apvts.getRawParameterValue("fet_input")->load();
    fetP.outputDb    = apvts.getRawParameterValue("fet_output")->load();
    fetP.attackDial  = apvts.getRawParameterValue("fet_attack")->load();
    fetP.releaseDial = apvts.getRawParameterValue("fet_release")->load();
    fetP.scHpfChoice = static_cast<int>(apvts.getRawParameterValue("fet_schpf")->load());
    fetP.mix         = apvts.getRawParameterValue("fet_mix")->load() * 0.01f;
    fet1176.process(channelPtrs, numChannels, numSamples, fetP);

    // 5. Fairchild 660 Tube Limiter
    voxdsp::Fairchild660Compressor::Params fcP;
    fcP.bypass       = apvts.getRawParameterValue("fc_bypass")->load() > 0.5f;
    fcP.inputGainDb  = apvts.getRawParameterValue("fc_input")->load();
    fcP.threshold    = apvts.getRawParameterValue("fc_thresh")->load();
    fcP.timeConstant = static_cast<int>(apvts.getRawParameterValue("fc_tc")->load());
    fcP.dcBias       = apvts.getRawParameterValue("fc_bias")->load();
    fcP.makeupDb     = apvts.getRawParameterValue("fc_makeup")->load();
    fairchild660.process(channelPtrs, numChannels, numSamples, fcP);

    // 6. Pultec MEQ-5
    voxdsp::PultecMEQ5::Params meqP;
    meqP.bypass          = apvts.getRawParameterValue("meq_bypass")->load() > 0.5f;
    meqP.lowPeakFreqIdx  = static_cast<int>(apvts.getRawParameterValue("meq_lp_freq")->load());
    meqP.lowPeakDial     = apvts.getRawParameterValue("meq_lp_gain")->load();
    meqP.midDipFreqIdx   = static_cast<int>(apvts.getRawParameterValue("meq_dip_freq")->load());
    meqP.midDipDial      = apvts.getRawParameterValue("meq_dip_gain")->load();
    meqP.highPeakFreqIdx = static_cast<int>(apvts.getRawParameterValue("meq_hp_freq")->load());
    meqP.highPeakDial    = apvts.getRawParameterValue("meq_hp_gain")->load();
    pultecMEQ5.process(channelPtrs, numChannels, numSamples, meqP);

    // 7. Pultec EQP-1A
    voxdsp::PultecEQP1A::Params eqpP;
    eqpP.bypass           = apvts.getRawParameterValue("eqp_bypass")->load() > 0.5f;
    eqpP.lowFreqIdx       = static_cast<int>(apvts.getRawParameterValue("eqp_lf_freq")->load());
    eqpP.lowBoostDial     = apvts.getRawParameterValue("eqp_lf_boost")->load();
    eqpP.lowAttenDial     = apvts.getRawParameterValue("eqp_lf_atten")->load();
    eqpP.highFreqIdx      = static_cast<int>(apvts.getRawParameterValue("eqp_hf_freq")->load());
    eqpP.highBoostDial    = apvts.getRawParameterValue("eqp_hf_boost")->load();
    eqpP.bandwidthDial    = apvts.getRawParameterValue("eqp_hf_bw")->load();
    eqpP.highAttenFreqIdx = static_cast<int>(apvts.getRawParameterValue("eqp_ha_freq")->load());
    eqpP.highAttenDial    = apvts.getRawParameterValue("eqp_ha_atten")->load();
    pultecEQP1A.process(channelPtrs, numChannels, numSamples, eqpP);

    // 8. Final Polish De-Esser
    voxdsp::VocalDeEsser::Params ds2P;
    ds2P.bypass      = apvts.getRawParameterValue("ds2_bypass")->load() > 0.5f;
    ds2P.filterShape = static_cast<int>(apvts.getRawParameterValue("ds2_shape")->load());
    ds2P.freqHz      = apvts.getRawParameterValue("ds2_freq")->load();
    ds2P.thresholdDb = apvts.getRawParameterValue("ds2_thresh")->load();
    ds2P.maxRangeDb  = apvts.getRawParameterValue("ds2_range")->load();
    ds2P.listenSolo  = apvts.getRawParameterValue("ds2_listen")->load() > 0.5f;
    deEsser2.process(channelPtrs, numChannels, numSamples, ds2P);
}

void Vox76660AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int i = totalIn; i < totalOut; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int totalSamples = buffer.getNumSamples();
    if (numChannels <= 0 || totalSamples <= 0)
        return;

    // Check Oversampling setting
    const int osIdx = static_cast<int>(apvts.getRawParameterValue("oversampling")->load());
    updateOversamplingLatency(osIdx);

    // Real-time safe sub-block chunking for variable FL Studio buffer sizes!
    const int chunkMax = std::max(1, maxBlockSize);
    int offset = 0;
    while (offset < totalSamples)
    {
        const int chunkLen = std::min(chunkMax, totalSamples - offset);
        float* ptrs[2] = {
            buffer.getWritePointer(0) + offset,
            numChannels > 1 ? (buffer.getWritePointer(1) + offset) : nullptr
        };
        juce::AudioBuffer<float> subView(ptrs, numChannels, chunkLen);
        processSingleChunk(subView, numChannels);
        offset += chunkLen;
    }
}

void Vox76660AudioProcessor::processSingleChunk(juce::AudioBuffer<float>& buffer, int numChannels)
{
    const int numSamples = buffer.getNumSamples();

    // Capture dry input (with oversampling latency alignment) & measure Input Peak
    float inPeak = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* src = buffer.getReadPointer(ch);
        float* dryDst = dryBuffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const float s = src[i];
            inPeak = std::max(inPeak, std::abs(s));
            if (currentLatencySamples > 0)
            {
                dryDelayLine.pushSample(ch, s);
                dryDst[i] = dryDelayLine.popSample(ch);
            }
            else
            {
                dryDst[i] = s;
            }
        }
    }
    meterInDb.store(voxdsp::linToDbF(inPeak), std::memory_order_relaxed);

    const bool globalBypass = apvts.getRawParameterValue("global_bypass")->load() > 0.5f;
    if (globalBypass)
    {
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.copyFrom(ch, 0, dryBuffer, ch, 0, numSamples);
        meterOutDb.store(voxdsp::linToDbF(inPeak), std::memory_order_relaxed);
        return;
    }

    // Apply smoothed Input Gain
    smoothedInGain.setTargetValue(voxdsp::dbToLinF(apvts.getRawParameterValue("in_gain")->load()));
    smoothedOutGain.setTargetValue(voxdsp::dbToLinF(apvts.getRawParameterValue("out_gain")->load()));
    smoothedGlobalMix.setTargetValue(apvts.getRawParameterValue("global_mix")->load() * 0.01f);

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = smoothedInGain.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer(ch)[i] *= g;
    }

    // Process 8-stage Vocal Chain at 1x, 2x, or 4x sample rate
    juce::dsp::AudioBlock<float> mainBlock(buffer);
    auto activeBlock = mainBlock.getSubsetChannelBlock(0, static_cast<size_t>(numChannels));

    if (activeOversamplingIdx == 1 && oversampler2x != nullptr)
    {
        auto upBlock = oversampler2x->processSamplesUp(activeBlock);
        float* chPtrs[2] = { upBlock.getChannelPointer(0), numChannels > 1 ? upBlock.getChannelPointer(1) : nullptr };
        runVocalChain(chPtrs, numChannels, static_cast<int>(upBlock.getNumSamples()));
        oversampler2x->processSamplesDown(activeBlock);
    }
    else if (activeOversamplingIdx == 2 && oversampler4x != nullptr)
    {
        auto upBlock = oversampler4x->processSamplesUp(activeBlock);
        float* chPtrs[2] = { upBlock.getChannelPointer(0), numChannels > 1 ? upBlock.getChannelPointer(1) : nullptr };
        runVocalChain(chPtrs, numChannels, static_cast<int>(upBlock.getNumSamples()));
        oversampler4x->processSamplesDown(activeBlock);
    }
    else
    {
        float* chPtrs[2] = { buffer.getWritePointer(0), numChannels > 1 ? buffer.getWritePointer(1) : nullptr };
        runVocalChain(chPtrs, numChannels, numSamples);
    }

    // Apply Output Gain, Phase-Aligned Global Dry/Wet Mix, Safety Guard & Output Metering
    const bool soloActive = (! (apvts.getRawParameterValue("ds1_bypass")->load() > 0.5f) && apvts.getRawParameterValue("ds1_listen")->load() > 0.5f)
                         || (! (apvts.getRawParameterValue("ds2_bypass")->load() > 0.5f) && apvts.getRawParameterValue("ds2_listen")->load() > 0.5f);

    float outPeak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float outG = smoothedOutGain.getNextValue();
        const float wet = soloActive ? 1.0f : smoothedGlobalMix.getNextValue();
        const float dry = 1.0f - wet;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float wetSample = buffer.getWritePointer(ch)[i] * outG;
            if (!std::isfinite(wetSample))
                wetSample = 0.0f;
            // Transparent safety rail at +12 dBFS (4.0 linear)
            wetSample = std::clamp(wetSample, -4.0f, 4.0f);

            const float finalSample = dry * dryBuffer.getReadPointer(ch)[i] + wet * wetSample;
            buffer.getWritePointer(ch)[i] = finalSample;
            outPeak = std::max(outPeak, std::abs(finalSample));
        }
    }

    meterOutDb.store(voxdsp::linToDbF(outPeak), std::memory_order_relaxed);
}

int Vox76660AudioProcessor::getNumPrograms()
{
    return kNumFactoryPresets;
}

const juce::String Vox76660AudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < kNumFactoryPresets)
        return kFactoryPresets[index].name;
    return {};
}

void Vox76660AudioProcessor::changeProgramName(int, const juce::String&)
{
}

void Vox76660AudioProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= kNumFactoryPresets)
        return;

    currentPresetIndex = index;
    isUpdatingLinkedGain.store(true, std::memory_order_relaxed);

    for (const auto& [paramId, plainValue] : kFactoryPresets[index].values)
    {
        if (auto* param = apvts.getParameter(paramId))
            param->setValueNotifyingHost(param->convertTo0to1(plainValue));
    }

    lastInputGainDb = apvts.getRawParameterValue("in_gain")->load();
    isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
}

void Vox76660AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetIndex", currentPresetIndex, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void Vox76660AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
        auto tree = juce::ValueTree::fromXml(*xmlState);
        currentPresetIndex = tree.getProperty("presetIndex", 0);
        apvts.replaceState(tree);
        lastInputGainDb = apvts.getRawParameterValue("in_gain")->load();
        isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* Vox76660AudioProcessor::createEditor()
{
    return new Vox76660AudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Vox76660AudioProcessor();
}
