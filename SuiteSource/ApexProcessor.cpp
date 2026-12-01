#include "ApexProcessor.h"
#include "ApexEditor.h"

namespace
{
struct SuitePreset
{
    const char* name;
    std::initializer_list<std::pair<const char*, float>> values;
};

static const SuitePreset kSuitePresets[] =
{
    {
        "1. Chart Pop Lead (76 + LA-2A Silver + Air)",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 1.0f }, { "global_mix", 100.0f },
            { "mac_cleanup", 50.0f }, { "mac_warmth", 50.0f }, { "mac_comp", 50.0f },
            { "mac_air", 50.0f }, { "mac_width", 50.0f }, { "mac_space", 50.0f },
            // Gate
            { "gate_bypass", 0.0f }, { "gate_thresh", -46.0f }, { "gate_range", 24.0f }, { "gate_rel", 140.0f },
            // Pro-EQ 4
            { "eq_bypass", 0.0f },
            { "eq0_en", 1.0f }, { "eq0_shape", 0.0f }, { "eq0_slope", 1.0f }, { "eq0_freq", 85.0f },
            { "eq1_en", 1.0f }, { "eq1_shape", 2.0f }, { "eq1_freq", 245.0f }, { "eq1_gain", -2.4f }, { "eq1_q", 1.4f }, { "eq1_dyn", -1.5f },
            { "eq2_en", 1.0f }, { "eq2_shape", 2.0f }, { "eq2_freq", 500.0f }, { "eq2_gain", -1.0f }, { "eq2_q", 2.1f }, { "eq2_dyn", -4.2f }, { "eq2_thresh", -22.0f },
            { "eq3_en", 1.0f }, { "eq3_shape", 2.0f }, { "eq3_freq", 950.0f }, { "eq3_gain", 0.0f },  { "eq3_q", 1.5f }, { "eq3_dyn", 0.0f },
            { "eq4_en", 1.0f }, { "eq4_shape", 2.0f }, { "eq4_freq", 3800.0f },{ "eq4_gain", 0.8f },  { "eq4_q", 1.2f }, { "eq4_dyn", -2.5f }, { "eq4_thresh", -20.0f },
            { "eq5_en", 1.0f }, { "eq5_shape", 3.0f }, { "eq5_freq", 11000.0f},{ "eq5_gain", 1.5f },  { "eq5_q", 0.7f }, { "eq5_dyn", 0.0f },
            // Preamp (1073) & DS1
            { "pre_bypass", 0.0f }, { "pre_model", 0.0f }, { "pre_drive", 5.5f }, { "pre_tone", 0.25f }, { "pre_trim", 0.0f },
            { "ds1_bypass", 0.0f }, { "ds1_freq", 6700.0f }, { "ds1_thresh", -23.0f }, { "ds1_range", 3.5f },
            // 1176 + Slow Comp (LA-2A Silver = 2)
            { "fet_bypass", 0.0f }, { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 21.5f }, { "fet_output", 20.5f }, { "fet_attack", 4.4f }, { "fet_release", 6.6f }, { "fet_mix", 100.0f },
            { "slow_bypass", 0.0f }, { "slow_model", 2.0f }, { "slow_in", 0.0f }, { "slow_pr", 5.0f }, { "slow_tc", 1.0f }, { "slow_knee", 0.25f }, { "slow_makeup", 2.4f }, { "slow_mix", 100.0f },
            // Pultecs + DS2
            { "meq_bypass", 0.0f }, { "meq_lp_freq", 1.0f }, { "meq_lp_gain", 1.0f }, { "meq_dip_freq", 3.0f }, { "meq_dip_gain", 1.5f }, { "meq_hp_freq", 2.0f }, { "meq_hp_gain", 2.0f },
            { "eqp_bypass", 0.0f }, { "eqp_lf_freq", 2.0f }, { "eqp_lf_boost", 1.8f }, { "eqp_lf_atten", 1.3f }, { "eqp_hf_freq", 6.0f }, { "eqp_hf_boost", 3.6f }, { "eqp_hf_bw", 6.8f },
            { "ds2_bypass", 0.0f }, { "ds2_shape", 1.0f }, { "ds2_freq", 7600.0f }, { "ds2_thresh", -21.0f }, { "ds2_range", 5.2f },
            // Parallel Mod & Space FX
            { "dbl_bypass", 0.0f }, { "dbl_send", 16.0f }, { "dbl_detune", 42.0f }, { "dbl_delay", 14.0f },
            { "chr_bypass", 0.0f }, { "chr_mode", 1.0f },  { "chr_send", 12.0f }, { "chr_rate", 0.55f }, { "chr_depth", 45.0f },
            { "dly_bypass", 0.0f }, { "dly_mode", 1.0f },  { "dly_sync", 1.0f },  { "dly_div", 4.0f }, { "dly_fb", 30.0f }, { "dly_duck", 60.0f }, { "dly_send", 14.0f },
            { "rev_bypass", 0.0f }, { "rev_type", 0.0f },  { "rev_decay", 42.0f },{ "rev_duck", 55.0f }, { "rev_send", 15.0f },
            { "hall_bypass",0.0f }, { "hall_type", 0.0f }, { "hall_size", 60.0f },{ "hall_duck", 65.0f }, { "hall_send", 11.0f },
            // Air + Limiter
            { "air_bypass", 0.0f }, { "air_amt", 28.0f },  { "lim_bypass", 0.0f }, { "lim_drive", 1.2f }, { "lim_clip", 20.0f }, { "lim_ceil", -0.3f }
        }
    },
    {
        "2. Classic Gold (76 + Fairchild 660 + Pultecs)",
        {
            { "mac_cleanup", 50.0f }, { "mac_warmth", 55.0f }, { "mac_comp", 50.0f }, { "mac_air", 50.0f }, { "mac_width", 35.0f }, { "mac_space", 42.0f },
            { "eq0_freq", 80.0f }, { "eq1_freq", 250.0f }, { "eq1_gain", -2.5f }, { "eq2_freq", 500.0f }, { "eq2_dyn", -4.0f },
            { "pre_model", 0.0f }, { "pre_drive", 6.0f },
            { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 21.0f }, { "fet_release", 6.5f },
            { "slow_model", 0.0f }, { "slow_pr", 4.8f }, { "slow_tc", 1.0f }, { "slow_knee", 0.42f }, { "slow_makeup", 2.2f },
            { "eqp_lf_freq", 2.0f }, { "eqp_lf_boost", 2.0f }, { "eqp_lf_atten", 1.2f }, { "eqp_hf_freq", 5.0f }, { "eqp_hf_boost", 3.2f },
            { "dbl_send", 10.0f }, { "chr_send", 8.0f }, { "dly_send", 10.0f }, { "rev_type", 0.0f }, { "rev_send", 16.0f }, { "hall_send", 8.0f },
            { "air_amt", 22.0f }
        }
    },
    {
        "3. Melodic Rap / Trap (512c + Blue Stripe + CL 1B)",
        {
            { "mac_cleanup", 55.0f }, { "mac_warmth", 50.0f }, { "mac_comp", 58.0f }, { "mac_air", 55.0f }, { "mac_width", 45.0f }, { "mac_space", 55.0f },
            { "eq0_freq", 100.0f }, { "eq1_freq", 255.0f }, { "eq1_gain", -3.2f }, { "eq2_freq", 510.0f }, { "eq2_dyn", -5.0f },
            { "pre_model", 3.0f }, { "pre_drive", 8.0f }, { "pre_tone", 0.30f },
            { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 23.0f }, { "fet_attack", 4.0f }, { "fet_release", 6.8f },
            { "slow_model", 5.0f }, { "slow_pr", 5.4f }, { "slow_tc", 1.0f }, { "slow_knee", 0.35f }, { "slow_makeup", 2.6f },
            { "eqp_hf_freq", 6.0f }, { "eqp_hf_boost", 4.0f },
            { "dbl_send", 18.0f }, { "chr_mode", 0.0f }, { "chr_send", 10.0f },
            { "dly_mode", 1.0f }, { "dly_div", 2.0f }, { "dly_duck", 68.0f }, { "dly_send", 20.0f },
            { "rev_type", 0.0f }, { "rev_send", 12.0f }, { "hall_type", 1.0f }, { "hall_duck", 70.0f }, { "hall_send", 16.0f },
            { "air_amt", 34.0f }, { "lim_clip", 32.0f }
        }
    },
    {
        "4. Velvet R&B / Soul (610 Tube + LA-2A Gray + 224 Hall)",
        {
            { "mac_cleanup", 48.0f }, { "mac_warmth", 62.0f }, { "mac_comp", 50.0f }, { "mac_air", 48.0f }, { "mac_width", 52.0f }, { "mac_space", 58.0f },
            { "eq0_freq", 65.0f }, { "eq1_freq", 240.0f }, { "eq1_gain", -2.0f }, { "eq2_freq", 490.0f }, { "eq2_dyn", -3.5f },
            { "pre_model", 1.0f }, { "pre_drive", 8.5f }, { "pre_tone", -0.10f },
            { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 20.0f }, { "fet_release", 5.8f },
            { "slow_model", 3.0f }, { "slow_pr", 5.5f }, { "slow_tc", 2.0f }, { "slow_knee", 0.20f }, { "slow_makeup", 2.8f },
            { "eqp_lf_freq", 3.0f }, { "eqp_lf_boost", 2.4f }, { "eqp_lf_atten", 1.2f }, { "eqp_hf_freq", 4.0f }, { "eqp_hf_boost", 3.0f },
            { "dbl_send", 14.0f }, { "chr_mode", 2.0f }, { "chr_send", 16.0f },
            { "dly_mode", 0.0f }, { "dly_div", 4.0f }, { "dly_duck", 62.0f }, { "dly_send", 15.0f },
            { "rev_type", 2.0f }, { "rev_send", 12.0f }, { "hall_type", 0.0f }, { "hall_size", 72.0f }, { "hall_duck", 60.0f }, { "hall_send", 22.0f },
            { "air_amt", 24.0f }
        }
    },
    {
        "5. 80s Gated Reverb + Juno Chorus + LA-3A",
        {
            { "mac_cleanup", 50.0f }, { "mac_warmth", 52.0f }, { "mac_comp", 54.0f }, { "mac_air", 54.0f }, { "mac_width", 65.0f }, { "mac_space", 62.0f },
            { "eq0_freq", 80.0f },
            { "pre_model", 2.0f }, { "pre_drive", 6.5f }, { "pre_tone", 0.25f },
            { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 22.0f },
            { "slow_model", 4.0f }, { "slow_pr", 5.2f }, { "slow_makeup", 2.5f },
            { "dbl_send", 20.0f }, { "chr_mode", 0.0f }, { "chr_send", 26.0f }, { "chr_depth", 58.0f },
            { "dly_mode", 2.0f }, { "dly_sync", 0.0f }, { "dly_time", 115.0f }, { "dly_send", 18.0f },
            { "rev_type", 1.0f }, { "rev_decay", 52.0f }, { "rev_duck", 35.0f }, { "rev_send", 32.0f },
            { "hall_send", 10.0f }, { "air_amt", 30.0f }
        }
    },
    {
        "6. Wide Hook Monster (Tri-Chorus + Shimmer Hall)",
        {
            { "mac_cleanup", 52.0f }, { "mac_warmth", 50.0f }, { "mac_comp", 55.0f }, { "mac_air", 60.0f }, { "mac_width", 72.0f }, { "mac_space", 65.0f },
            { "eq0_freq", 100.0f }, { "pre_model", 0.0f }, { "pre_drive", 7.0f },
            { "fet_rev", 0.0f }, { "fet_ratio", 4.0f }, { "fet_input", 24.0f }, { "fet_mix", 55.0f },
            { "slow_model", 1.0f }, { "slow_pr", 5.2f }, { "slow_makeup", 2.6f },
            { "dbl_send", 26.0f }, { "chr_mode", 3.0f }, { "chr_send", 24.0f },
            { "dly_mode", 1.0f }, { "dly_div", 1.0f }, { "dly_duck", 65.0f }, { "dly_send", 20.0f },
            { "rev_type", 0.0f }, { "rev_send", 16.0f },
            { "hall_type", 1.0f }, { "hall_size", 76.0f }, { "hall_duck", 68.0f }, { "hall_send", 24.0f },
            { "air_amt", 38.0f }
        }
    },
    {
        "7. Init / Neutral Hardware Suite",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 1.0f }, { "global_mix", 100.0f },
            { "mac_cleanup", 50.0f }, { "mac_warmth", 50.0f }, { "mac_comp", 50.0f },
            { "mac_air", 50.0f }, { "mac_width", 50.0f }, { "mac_space", 50.0f },
            { "gate_range", 0.0f },
            { "eq0_en", 0.0f }, { "eq1_gain", 0.0f }, { "eq1_dyn", 0.0f }, { "eq2_gain", 0.0f }, { "eq2_dyn", 0.0f },
            { "eq3_gain", 0.0f }, { "eq3_dyn", 0.0f }, { "eq4_gain", 0.0f }, { "eq4_dyn", 0.0f }, { "eq5_gain", 0.0f }, { "eq5_dyn", 0.0f },
            { "pre_drive", 0.0f }, { "pre_tone", 0.0f }, { "ds1_range", 0.0f },
            { "fet_input", 18.0f }, { "fet_output", 18.0f }, { "slow_pr", 0.0f }, { "slow_makeup", 0.0f },
            { "meq_lp_gain", 0.0f }, { "meq_dip_gain", 0.0f }, { "meq_hp_gain", 0.0f },
            { "eqp_lf_boost", 0.0f }, { "eqp_lf_atten", 0.0f }, { "eqp_hf_boost", 0.0f }, { "eqp_ha_atten", 0.0f },
            { "ds2_range", 0.0f },
            { "dbl_send", 0.0f }, { "chr_send", 0.0f }, { "dly_send", 0.0f }, { "rev_send", 0.0f }, { "hall_send", 0.0f },
            { "air_amt", 0.0f }, { "lim_drive", 0.0f }, { "lim_clip", 0.0f }, { "lim_ceil", -0.1f }
        }
    }
};

constexpr int kNumSuitePresets = static_cast<int>(std::size(kSuitePresets));
} // namespace

ApexVocalSuiteProcessor::ApexVocalSuiteProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "APEX_SUITE_PARAMS", createParameterLayout())
{
    lastInputGainDb = apvts.getRawParameterValue("in_gain")->load();
    apvts.addParameterListener("in_gain", this);
}

ApexVocalSuiteProcessor::~ApexVocalSuiteProcessor()
{
    apvts.removeParameterListener("in_gain", this);
}

juce::AudioProcessorValueTreeState::ParameterLayout ApexVocalSuiteProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto linR = [](float a, float b, float s = 0.1f) { return juce::NormalisableRange<float>(a, b, s); };
    auto freqR = [](float a, float b) { return juce::NormalisableRange<float>(a, b, 1.0f, 0.32f); };

    // ==================== GLOBAL & 6 SYRUP-STYLE SUPER MACROS ====================
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"in_gain",1}, "Input Gain", linR(-24.f, 24.f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"out_gain",1}, "Output Gain", linR(-24.f, 24.f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"io_link",1}, "I/O Auto-Link", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"oversampling",1}, "Oversampling",
        juce::StringArray{ "1x (Zero Latency)", "2x Oversampling", "4x Oversampling" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"global_mix",1}, "Global Dry/Wet", linR(0.f, 100.f, 0.5f), 100.f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"global_bypass",1}, "Global Bypass", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_cleanup",1}, "Macro: Cleanup", linR(0.f, 100.f, 0.5f), 50.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_warmth",1},  "Macro: Warmth",  linR(0.f, 100.f, 0.5f), 50.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_comp",1},    "Macro: Comp Glue",linR(0.f, 100.f, 0.5f), 50.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_air",1},     "Macro: Silk Air", linR(0.f, 100.f, 0.5f), 50.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_width",1},   "Macro: Chorus/Width", linR(0.f, 100.f, 0.5f), 50.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_space",1},   "Macro: Ducking Space", linR(0.f, 100.f, 0.5f), 50.f));

    // ==================== 1. VOCAL NOISE GATE ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"gate_bypass",1}, "Gate Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_thresh",1}, "Gate Threshold", linR(-72.f, -15.f), -46.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_range",1},  "Gate Floor Range", linR(0.f, 60.f), 24.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_att",1},    "Gate Attack", linR(0.2f, 25.f, 0.1f), 1.5f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_hold",1},   "Gate Hold", linR(5.f, 300.f, 1.f), 45.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_rel",1},    "Gate Release", linR(20.f, 600.f, 1.f), 140.f));

    // ==================== 2. GRAPHICAL DYNAMIC PRO-EQ 4 (6 BANDS) ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"eq_bypass",1}, "Pro-EQ Bypass", false));
    static constexpr float kDefFreqs[6]  = { 85.f, 245.f, 500.f, 950.f, 3800.f, 11000.f };
    static constexpr int   kDefShapes[6] = { 0,    2,     2,     2,     2,      3 };
    static constexpr float kDefGains[6]  = { 0.f,  -2.4f, -1.0f, 0.0f,  0.8f,   1.5f };
    static constexpr float kDefQs[6]     = { 0.71f,1.4f,  2.1f,  1.5f,  1.2f,   0.7f };
    static constexpr float kDefDyns[6]   = { 0.f,  -1.5f, -4.2f, 0.0f,  -2.5f,  0.0f };

    for (int b = 0; b < 6; ++b)
    {
        const juce::String pre = "eq" + juce::String(b) + "_";
        const juce::String lbl = "EQ Band " + juce::String(b + 1) + " ";
        p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{pre + "en", 1}, lbl + "Enable", true));
        p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{pre + "shape", 1}, lbl + "Shape",
            juce::StringArray{ "Low-Cut", "Low-Shelf", "Bell", "High-Shelf", "High-Cut" }, kDefShapes[b]));
        p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{pre + "slope", 1}, lbl + "Slope",
            juce::StringArray{ "12 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct" }, 1));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "freq", 1}, lbl + "Freq", freqR(20.f, 20000.f), kDefFreqs[b]));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "gain", 1}, lbl + "Gain", linR(-18.f, 18.f), kDefGains[b]));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "q", 1},    lbl + "Q", juce::NormalisableRange<float>(0.25f, 10.f, 0.01f, 0.5f), kDefQs[b]));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "dyn", 1},  lbl + "Dyn Range", linR(-15.f, 15.f), kDefDyns[b]));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "thresh", 1}, lbl + "Dyn Thresh", linR(-48.f, 0.f), -22.f));
    }

    // ==================== 3. 4-MODEL VOCAL PREAMP ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pre_bypass",1}, "Preamp Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"pre_model",1}, "Preamp Circuit",
        juce::StringArray{ "1073 Class-A Iron", "UA 610 Tube", "Telefunken V76 Tube", "API 512c Discrete" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pre_drive",1}, "Preamp Drive", linR(0.f, 24.f), 5.5f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pre_tone",1},  "Preamp Tone", linR(-1.f, 1.f, 0.01f), 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pre_trim",1},  "Preamp Trim", linR(-12.f, 12.f), 0.f));

    // ==================== 4. PRE DE-ESSER ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ds1_bypass",1}, "Pre DS Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds1_freq",1},   "Pre DS Freq", freqR(4000.f, 11000.f), 6700.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds1_thresh",1}, "Pre DS Thresh", linR(-48.f, 0.f), -23.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds1_range",1},  "Pre DS Amount", linR(0.f, 10.f), 3.5f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ds1_listen",1},  "Pre DS S-Listen", false));

    // ==================== 5. FET 1176 FAST PEAK COMPRESSOR ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"fet_bypass",1}, "1176 Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"fet_rev",1}, "1176 Revision",
        juce::StringArray{ "Rev E (Blackface LN)", "Rev A (Blue Stripe)" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"fet_ratio",1}, "1176 Ratio",
        juce::StringArray{ "4:1", "8:1", "12:1", "20:1", "ALL" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_input",1},   "1176 Input", linR(0.f, 48.f), 21.5f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_output",1},  "1176 Output", linR(0.f, 48.f), 20.5f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_attack",1},  "1176 Attack", linR(1.f, 7.f, 0.05f), 4.4f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_release",1}, "1176 Release", linR(1.f, 7.f, 0.05f), 6.6f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"fet_schpf",1},  "1176 SC HPF",
        juce::StringArray{ "Off", "90 Hz", "150 Hz" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_mix",1}, "1176 Mix", linR(0.f, 100.f, 0.5f), 100.f));

    // ==================== 6. 6-MODEL SLOW LEVELER / GLUE COMP ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"slow_bypass",1}, "Slow Comp Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"slow_model",1}, "Slow Comp Hardware",
        juce::StringArray{
            "Fairchild 660 (Vari-Mu)",
            "LA-2A Tube (Classic)",
            "LA-2A Silver (Fast Pop)",
            "LA-2A Gray (Velvet R&B)",
            "UREI LA-3A (Solid-State)",
            "Tube-Tech CL 1B (Modern)"
        }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_in",1},     "Slow Input", linR(-12.f, 18.f), 0.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_pr",1},     "Peak Reduction", linR(0.f, 10.f, 0.05f), 5.0f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"slow_tc",1},    "Time Constant / Speed",
        juce::StringArray{ "TC 1 / Fast", "TC 2 / Vocal Gold", "TC 3 / Smooth", "TC 4 / Ballad", "TC 5 / Dual Prog", "TC 6 / Sustain" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_knee",1},   "Comp / Limit Bias", linR(0.f, 1.f, 0.01f), 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_emph",1},   "HF Emphasis (R37)", linR(0.f, 1.f, 0.01f), 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_makeup",1}, "Slow Make-Up", linR(-12.f, 18.f), 2.4f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_mix",1},    "Slow Comp Mix", linR(0.f, 100.f, 0.5f), 100.f));

    // ==================== 7. PULTEC MEQ-5 & EQP-1A ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"meq_bypass",1}, "MEQ-5 Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"meq_lp_freq",1}, "MEQ Low Freq",
        juce::StringArray{ "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1000 Hz" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"meq_lp_gain",1}, "MEQ Low Peak", linR(0.f, 10.f), 1.0f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"meq_dip_freq",1}, "MEQ Dip Freq",
        juce::StringArray{ "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz", "7 kHz" }, 3));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"meq_dip_gain",1}, "MEQ Mid Dip", linR(0.f, 10.f), 1.5f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"meq_hp_freq",1}, "MEQ High Freq",
        juce::StringArray{ "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"meq_hp_gain",1}, "MEQ High Peak", linR(0.f, 10.f), 2.0f));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"eqp_bypass",1}, "EQP-1A Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"eqp_lf_freq",1}, "EQP Low Freq",
        juce::StringArray{ "20 Hz", "30 Hz", "60 Hz", "100 Hz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_lf_boost",1}, "EQP Low Boost", linR(0.f, 10.f), 1.8f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_lf_atten",1}, "EQP Low Atten", linR(0.f, 10.f), 1.3f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"eqp_hf_freq",1}, "EQP High Freq",
        juce::StringArray{ "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" }, 6));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_hf_boost",1}, "EQP High Boost", linR(0.f, 10.f), 3.6f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_hf_bw",1},    "EQP Bandwidth", linR(0.f, 10.f), 6.8f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"eqp_ha_freq",1}, "EQP Atten Sel",
        juce::StringArray{ "5 kHz", "10 kHz", "20 kHz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_ha_atten",1}, "EQP High Atten", linR(0.f, 10.f), 0.5f));

    // ==================== 8. FINAL POLISH DE-ESSER ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ds2_bypass",1}, "Final DS Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"ds2_shape",1}, "Final DS Shape",
        juce::StringArray{ "Focused Bell", "Smooth High-Shelf" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds2_freq",1},   "Final DS Freq", freqR(4000.f, 14000.f), 7600.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds2_thresh",1}, "Final DS Thresh", linR(-48.f, 0.f), -21.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds2_range",1},  "Final DS Range", linR(0.f, 14.f), 5.2f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ds2_listen",1},  "Final DS S-Listen", false));

    // ==================== 9. PARALLEL DOUBLER & 4-MODE CHORUS ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"dbl_bypass",1}, "Doubler Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dbl_send",1},   "Doubler Level", linR(0.f, 100.f, 0.5f), 16.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dbl_detune",1}, "Doubler Detune", linR(0.f, 100.f, 0.5f), 42.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dbl_delay",1},  "Doubler Haas ms", linR(5.f, 35.f, 0.5f), 14.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dbl_width",1},  "Doubler Width", linR(0.f, 100.f, 0.5f), 90.f));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"chr_bypass",1}, "Chorus Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"chr_mode",1}, "Chorus Circuit",
        juce::StringArray{ "Juno-60 BBD I+II", "SDD-320 Dimension D", "Boss CE-1 Lush", "Tri-Chorus Ensemble" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_send",1},   "Chorus Level", linR(0.f, 100.f, 0.5f), 12.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_rate",1},   "Chorus Rate", linR(0.1f, 5.0f, 0.02f), 0.55f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_depth",1},  "Chorus Depth", linR(0.f, 100.f, 0.5f), 45.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_warmth",1}, "Chorus Warmth", linR(0.f, 100.f, 0.5f), 45.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_width",1},  "Chorus Width", linR(0.f, 100.f, 0.5f), 100.f));

    // ==================== 10. PARALLEL DUCKING DELAY, REVERB & HALL ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"dly_bypass",1}, "Delay Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"dly_mode",1}, "Delay Mode",
        juce::StringArray{ "Tape Space Echo", "Stereo Ping-Pong", "Vintage Slapback" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"dly_sync",1},   "Delay BPM Sync", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"dly_div",1},  "Delay Sync Note",
        juce::StringArray{ "1/16", "1/8 Dotted", "1/8", "1/4 Triplet", "1/4", "1/4 Dotted", "1/2" }, 4));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_time",1},  "Delay Free ms", linR(35.f, 1200.f, 1.f), 280.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_fb",1},    "Delay Feedback", linR(0.f, 88.f, 0.5f), 30.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_hcut",1},  "Delay High-Cut", freqR(1200.f, 14000.f), 4200.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_duck",1},  "Delay Ducking", linR(0.f, 100.f, 0.5f), 60.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_send",1},  "Delay Send", linR(0.f, 100.f, 0.5f), 14.f));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"rev_bypass",1}, "Reverb Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"rev_type",1}, "Reverb Mode",
        juce::StringArray{ "EMT 140 Gold Plate", "80s Gated Reverb", "Vocal Studio Chamber" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_pre",1},   "Reverb Pre-Delay", linR(0.f, 120.f, 1.f), 22.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_decay",1}, "Decay / Gate Hold", linR(10.f, 100.f, 0.5f), 42.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_damp",1},  "Reverb Damping", linR(0.f, 100.f, 0.5f), 38.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_duck",1},  "Reverb Ducking", linR(0.f, 100.f, 0.5f), 55.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_send",1},  "Reverb Send", linR(0.f, 100.f, 0.5f), 15.f));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"hall_bypass",1}, "Hall Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"hall_type",1}, "Hall Mode",
        juce::StringArray{ "224 Lush Vocal Hall", "Shimmer Air Hall" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_pre",1},  "Hall Pre-Delay", linR(0.f, 150.f, 1.f), 38.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_size",1}, "Hall Size / Decay", linR(10.f, 100.f, 0.5f), 60.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_lcut",1}, "Hall Low-Cut", freqR(80.f, 600.f), 260.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_duck",1}, "Hall Ducking", linR(0.f, 100.f, 0.5f), 65.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_send",1}, "Hall Send", linR(0.f, 100.f, 0.5f), 11.f));

    // ==================== 11. DOLBY-STYLE AIR EXCITER + FINAL LIMITER ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"air_bypass",1}, "Air Exciter Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"air_amt",1},   "Dolby Air Shimmer", linR(0.f, 100.f, 0.5f), 28.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"air_freq",1},  "Air Band Freq", freqR(6000.f, 14000.f), 8500.f));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"lim_bypass",1}, "Limiter Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"lim_drive",1}, "Limiter Gain", linR(0.f, 12.f, 0.1f), 1.2f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"lim_clip",1},  "Velvet Soft-Clip", linR(0.f, 100.f, 0.5f), 20.f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"lim_ceil",1},  "Output Ceiling", linR(-6.f, 0.f, 0.1f), -0.3f));

    return { p.begin(), p.end() };
}

void ApexVocalSuiteProcessor::parameterChanged(const juce::String& parameterID, float newValue)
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
                const float curOut = apvts.getRawParameterValue("out_gain")->load();
                outParam->setValueNotifyingHost(outParam->convertTo0to1(std::clamp(curOut - deltaDb, -24.f, 24.f)));
            }
            isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
        }
    }
}

void ApexVocalSuiteProcessor::pollAndApplyAutoAnalysis()
{
    apexdsp::AutoVocalAnalyzer::SuggestedSettings s;
    if (!autoAnalyzer.popCompletedSettings(s))
        return;

    auto setPlain = [this](const char* id, float val)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(val));
    };

    isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
    setPlain("in_gain", s.inputGainDb);
    lastInputGainDb = s.inputGainDb;
    isUpdatingLinkedGain.store(false, std::memory_order_relaxed);

    setPlain("gate_thresh", s.gateThreshDb);
    setPlain("eq1_gain", s.mudCutDb);
    setPlain("eq2_dyn", s.boxDynRangeDb);
    setPlain("ds1_thresh", s.deEssThreshDb);
    setPlain("fet_input", s.fetInputDb);
    setPlain("slow_pr", s.slowPeakRed);
}

bool ApexVocalSuiteProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto inSet = layouts.getMainInputChannelSet();
    const auto outSet = layouts.getMainOutputChannelSet();
    if (inSet != outSet)
        return false;
    return (inSet == juce::AudioChannelSet::mono() || inSet == juce::AudioChannelSet::stereo());
}

void ApexVocalSuiteProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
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

    juce::dsp::ProcessSpec spec { hostSampleRate, static_cast<juce::uint32>(maxBlockSize), static_cast<juce::uint32>(numCh) };
    dryDelayLine.prepare(spec);
    dryDelayLine.setMaximumDelayInSamples(512);

    dryBuffer.setSize(2, maxBlockSize);
    parallelWetBus.setSize(2, maxBlockSize);

    autoAnalyzer.prepare(hostSampleRate);
    modFX.prepare(hostSampleRate);
    spaceFX.prepare(hostSampleRate);
    airLimiter.prepare(hostSampleRate);

    smoothedInGain.reset(hostSampleRate, 0.015);
    smoothedOutGain.reset(hostSampleRate, 0.015);
    smoothedGlobalMix.reset(hostSampleRate, 0.015);

    activeOversamplingIdx = -1;
    updateOversamplingLatency(static_cast<int>(apvts.getRawParameterValue("oversampling")->load()));
}

void ApexVocalSuiteProcessor::prepareChainForRate(double effectiveRate)
{
    noiseGate.prepare(effectiveRate);
    proEq.prepare(effectiveRate);
    multiPreamp.prepare(effectiveRate);
    deEsser1.prepare(effectiveRate, true);
    fet1176.prepare(effectiveRate);
    slowComp.prepare(effectiveRate);
    pultecMEQ5.prepare(effectiveRate);
    pultecEQP1A.prepare(effectiveRate);
    deEsser2.prepare(effectiveRate, false);
}

void ApexVocalSuiteProcessor::updateOversamplingLatency(int osIndex)
{
    osIndex = std::clamp(osIndex, 0, 2);
    if (osIndex == activeOversamplingIdx)
        return;
    activeOversamplingIdx = osIndex;

    double mult = 1.0;
    float latF = 0.0f;
    if (osIndex == 1 && oversampler2x != nullptr) { mult = 2.0; oversampler2x->reset(); latF = oversampler2x->getLatencyInSamples(); }
    else if (osIndex == 2 && oversampler4x != nullptr) { mult = 4.0; oversampler4x->reset(); latF = oversampler4x->getLatencyInSamples(); }

    prepareChainForRate(hostSampleRate * mult);
    currentLatencySamples = static_cast<int>(std::round(latF));
    dryDelayLine.reset();
    dryDelayLine.setDelay(latF);
    setLatencySamples(currentLatencySamples);
}

void ApexVocalSuiteProcessor::releaseResources() {}

void ApexVocalSuiteProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const int numCh = std::min(buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();
    if (currentLatencySamples > 0)
    {
        for (int i = 0; i < n; ++i)
            for (int ch = 0; ch < numCh; ++ch)
            {
                float* p = buffer.getWritePointer(ch);
                dryDelayLine.pushSample(ch, p[i]);
                p[i] = dryDelayLine.popSample(ch);
            }
    }
}

apexdsp::DynamicProEQ::Params ApexVocalSuiteProcessor::buildCurrentProEqParams(float cleanupMacroScale) const noexcept
{
    apexdsp::DynamicProEQ::Params eqP;
    eqP.bypass = apvts.getRawParameterValue("eq_bypass")->load() > 0.5f;
    for (int b = 0; b < 6; ++b)
    {
        const juce::String pre = "eq" + juce::String(b) + "_";
        auto& bp = eqP.bands[static_cast<size_t>(b)];
        bp.enabled        = apvts.getRawParameterValue(pre + "en")->load() > 0.5f;
        bp.shape          = static_cast<apexdsp::DynamicProEQ::BandShape>(static_cast<int>(apvts.getRawParameterValue(pre + "shape")->load()));
        bp.slopeOrder     = static_cast<int>(apvts.getRawParameterValue(pre + "slope")->load());
        bp.freqHz         = apvts.getRawParameterValue(pre + "freq")->load();
        const float rawG  = apvts.getRawParameterValue(pre + "gain")->load();
        const float rawD  = apvts.getRawParameterValue(pre + "dyn")->load();
        // Cleanup macro scales negative surgical cuts smoothly!
        bp.gainDb         = (rawG < 0.0f) ? (rawG * cleanupMacroScale) : rawG;
        bp.q              = apvts.getRawParameterValue(pre + "q")->load();
        bp.dynRangeDb     = (rawD < 0.0f) ? (rawD * cleanupMacroScale) : rawD;
        bp.dynThresholdDb = apvts.getRawParameterValue(pre + "thresh")->load();
    }
    return eqP;
}

void ApexVocalSuiteProcessor::runCoreInsertChain(float* const* channelPtrs, int numChannels, int numSamples, bool pushFft)
{
    // Map 50% -> 1.0x neutral, 0% -> 0.0x, 100% -> 1.8x
    auto macroMul = [this](const char* id) noexcept -> float
    {
        const float v = apvts.getRawParameterValue(id)->load();
        return (v <= 50.0f) ? (v / 50.0f) : (1.0f + ((v - 50.0f) / 50.0f) * 0.80f);
    };

    const float mClean  = macroMul("mac_cleanup");
    const float mWarmth = macroMul("mac_warmth");
    const float mComp   = macroMul("mac_comp");
    const float mAir    = macroMul("mac_air");

    // 1. Vocal Noise Gate
    apexdsp::VocalNoiseGate::Params gateP;
    gateP.bypass      = apvts.getRawParameterValue("gate_bypass")->load() > 0.5f;
    gateP.thresholdDb = apvts.getRawParameterValue("gate_thresh")->load();
    gateP.rangeDb     = apvts.getRawParameterValue("gate_range")->load() * mClean;
    gateP.attackMs    = apvts.getRawParameterValue("gate_att")->load();
    gateP.holdMs      = apvts.getRawParameterValue("gate_hold")->load();
    gateP.releaseMs   = apvts.getRawParameterValue("gate_rel")->load();
    noiseGate.process(channelPtrs, numChannels, numSamples, gateP);

    if (pushFft)
        preEqFifo.pushSamples(channelPtrs[0], numChannels > 1 ? channelPtrs[1] : nullptr, numSamples);

    // 2. Graphical 6-Band Dynamic Pro-EQ 4
    const auto eqP = buildCurrentProEqParams(mClean);
    proEq.process(channelPtrs, numChannels, numSamples, eqP);

    if (pushFft)
        postEqFifo.pushSamples(channelPtrs[0], numChannels > 1 ? channelPtrs[1] : nullptr, numSamples);

    // 3. 4-Circuit Vintage Preamp
    apexdsp::MultiPreamp::Params preP;
    preP.bypass  = apvts.getRawParameterValue("pre_bypass")->load() > 0.5f;
    preP.model   = static_cast<int>(apvts.getRawParameterValue("pre_model")->load());
    preP.driveDb = std::clamp(apvts.getRawParameterValue("pre_drive")->load() * mWarmth, 0.0f, 24.0f);
    preP.tone    = apvts.getRawParameterValue("pre_tone")->load();
    preP.trimDb  = apvts.getRawParameterValue("pre_trim")->load();
    multiPreamp.process(channelPtrs, numChannels, numSamples, preP);

    // 4. Pre De-Esser
    voxdsp::VocalDeEsser::Params ds1P;
    ds1P.bypass      = apvts.getRawParameterValue("ds1_bypass")->load() > 0.5f;
    ds1P.freqHz      = apvts.getRawParameterValue("ds1_freq")->load();
    ds1P.thresholdDb = apvts.getRawParameterValue("ds1_thresh")->load();
    ds1P.maxRangeDb  = apvts.getRawParameterValue("ds1_range")->load() * mClean;
    ds1P.filterShape = 0;
    ds1P.listenSolo  = apvts.getRawParameterValue("ds1_listen")->load() > 0.5f;
    deEsser1.process(channelPtrs, numChannels, numSamples, ds1P);
    if (ds1P.listenSolo && !ds1P.bypass)
        return;

    // 5. FET 1176 Fast Peak Compressor
    voxdsp::Fet1176Compressor::Params fetP;
    fetP.bypass      = apvts.getRawParameterValue("fet_bypass")->load() > 0.5f;
    fetP.revision    = static_cast<int>(apvts.getRawParameterValue("fet_rev")->load());
    fetP.ratioIndex  = static_cast<int>(apvts.getRawParameterValue("fet_ratio")->load());
    const float baseFetDrive = apvts.getRawParameterValue("fet_input")->load() - 18.0f;
    fetP.inputDb     = std::clamp(18.0f + baseFetDrive * mComp + (mComp - 1.0f) * 4.5f, 0.0f, 48.0f);
    fetP.outputDb    = apvts.getRawParameterValue("fet_output")->load();
    fetP.attackDial  = apvts.getRawParameterValue("fet_attack")->load();
    fetP.releaseDial = apvts.getRawParameterValue("fet_release")->load();
    fetP.scHpfChoice = static_cast<int>(apvts.getRawParameterValue("fet_schpf")->load());
    fetP.mix         = std::clamp(apvts.getRawParameterValue("fet_mix")->load() * 0.01f * std::min(1.0f, mComp + 0.2f), 0.0f, 1.0f);
    fet1176.process(channelPtrs, numChannels, numSamples, fetP);

    // 6. 6-Model Slow Vocal Leveler (660 / LA-2A Tube / Silver / Gray / LA-3A / CL 1B)
    apexdsp::MultiSlowCompressor::Params slowP;
    slowP.bypass        = apvts.getRawParameterValue("slow_bypass")->load() > 0.5f;
    slowP.model         = static_cast<int>(apvts.getRawParameterValue("slow_model")->load());
    slowP.inputDb       = apvts.getRawParameterValue("slow_in")->load();
    slowP.peakReduction = std::clamp(apvts.getRawParameterValue("slow_pr")->load() * mComp, 0.0f, 10.0f);
    slowP.timeMode      = static_cast<int>(apvts.getRawParameterValue("slow_tc")->load());
    slowP.kneeOrLimit   = apvts.getRawParameterValue("slow_knee")->load();
    slowP.emphasis      = apvts.getRawParameterValue("slow_emph")->load();
    slowP.makeupDb      = apvts.getRawParameterValue("slow_makeup")->load() * std::min(1.2f, mComp);
    slowP.mix           = apvts.getRawParameterValue("slow_mix")->load() * 0.01f;
    slowComp.process(channelPtrs, numChannels, numSamples, slowP);

    // 7A. Pultec MEQ-5
    voxdsp::PultecMEQ5::Params meqP;
    meqP.bypass          = apvts.getRawParameterValue("meq_bypass")->load() > 0.5f;
    meqP.lowPeakFreqIdx  = static_cast<int>(apvts.getRawParameterValue("meq_lp_freq")->load());
    meqP.lowPeakDial     = std::clamp(apvts.getRawParameterValue("meq_lp_gain")->load() * mWarmth, 0.0f, 10.0f);
    meqP.midDipFreqIdx   = static_cast<int>(apvts.getRawParameterValue("meq_dip_freq")->load());
    meqP.midDipDial      = std::clamp(apvts.getRawParameterValue("meq_dip_gain")->load() * mClean, 0.0f, 10.0f);
    meqP.highPeakFreqIdx = static_cast<int>(apvts.getRawParameterValue("meq_hp_freq")->load());
    meqP.highPeakDial    = std::clamp(apvts.getRawParameterValue("meq_hp_gain")->load() * mAir, 0.0f, 10.0f);
    pultecMEQ5.process(channelPtrs, numChannels, numSamples, meqP);

    // 7B. Pultec EQP-1A
    voxdsp::PultecEQP1A::Params eqpP;
    eqpP.bypass           = apvts.getRawParameterValue("eqp_bypass")->load() > 0.5f;
    eqpP.lowFreqIdx       = static_cast<int>(apvts.getRawParameterValue("eqp_lf_freq")->load());
    eqpP.lowBoostDial     = std::clamp(apvts.getRawParameterValue("eqp_lf_boost")->load() * mWarmth, 0.0f, 10.0f);
    eqpP.lowAttenDial     = apvts.getRawParameterValue("eqp_lf_atten")->load();
    eqpP.highFreqIdx      = static_cast<int>(apvts.getRawParameterValue("eqp_hf_freq")->load());
    eqpP.highBoostDial    = std::clamp(apvts.getRawParameterValue("eqp_hf_boost")->load() * mAir, 0.0f, 10.0f);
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

void ApexVocalSuiteProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused(midi);
    juce::ScopedNoDenormals noDenormals;

    // Query FL Studio host BPM for Delay Sync
    if (auto* ph = getPlayHead())
    {
        if (const auto pos = ph->getPosition())
            if (const auto bpmOpt = pos->getBpm())
                if (*bpmOpt > 20.0)
                    currentBpm.store(*bpmOpt, std::memory_order_relaxed);
    }

    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int i = totalIn; i < totalOut; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    updateOversamplingLatency(static_cast<int>(apvts.getRawParameterValue("oversampling")->load()));

    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize(2, numSamples, false, false, true);
    if (parallelWetBus.getNumSamples() < numSamples)
        parallelWetBus.setSize(2, numSamples, false, false, true);

    // Feed raw input to Auto-Vocal-Analyzer when active
    if (autoAnalyzer.isAnalyzing())
    {
        autoAnalyzer.feedInputBlock(buffer.getReadPointer(0),
                                    numChannels > 1 ? buffer.getReadPointer(1) : nullptr,
                                    numSamples);
    }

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

    if (apvts.getRawParameterValue("global_bypass")->load() > 0.5f)
    {
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.copyFrom(ch, 0, dryBuffer, ch, 0, numSamples);
        meterOutDb.store(voxdsp::linToDbF(inPeak), std::memory_order_relaxed);
        return;
    }

    smoothedInGain.setTargetValue(voxdsp::dbToLinF(apvts.getRawParameterValue("in_gain")->load()));
    smoothedOutGain.setTargetValue(voxdsp::dbToLinF(apvts.getRawParameterValue("out_gain")->load()));
    smoothedGlobalMix.setTargetValue(apvts.getRawParameterValue("global_mix")->load() * 0.01f);

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = smoothedInGain.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer(ch)[i] *= g;
    }

    // Run Core Analog Insert Chain (1x, 2x, or 4x Oversampled)
    juce::dsp::AudioBlock<float> mainBlock(buffer);
    auto activeBlock = mainBlock.getSubsetChannelBlock(0, static_cast<size_t>(numChannels));

    if (activeOversamplingIdx == 1 && oversampler2x != nullptr)
    {
        // Push pre-OS input to Pre-EQ FIFO? Even cleaner: push base-rate inside 1x or downsample:
        // Actually pushing inside runCoreInsertChain at 2x/4x works too, or we push base-rate before/after!
        // Pushing inside runCoreInsertChain at 1x or pushing Pre/Post at base rate? Wait: FFT bin frequencies
        // assume `hostSampleRate`! So if OS is 2x/4x, let's only push inside runCoreInsertChain when OS==0,
        // and when OS>0 let's push base-rate before OS (approx pre-EQ) & after OS? Wait: even simpler —
        // decimate by `mult` when pushing to FIFO! Wait: `hostSampleRate * mult` is trivially handled if editor
        // knows `effectiveFftSampleRate()`, OR decimate every `mult`th sample! Passing `getEffectiveFftRate()`
        // or decimating every `1<<activeOversamplingIdx` sample in a 3-line loop is 100% exact!
        auto upBlock = oversampler2x->processSamplesUp(activeBlock);
        float* ptrs[2] = { upBlock.getChannelPointer(0), numChannels > 1 ? upBlock.getChannelPointer(1) : nullptr };
        runCoreInsertChain(ptrs, numChannels, static_cast<int>(upBlock.getNumSamples()), false);
        oversampler2x->processSamplesDown(activeBlock);
        postEqFifo.pushSamples(buffer.getReadPointer(0), numChannels > 1 ? buffer.getReadPointer(1) : nullptr, numSamples);
        preEqFifo.pushSamples(dryBuffer.getReadPointer(0), numChannels > 1 ? dryBuffer.getReadPointer(1) : nullptr, numSamples);
    }
    else if (activeOversamplingIdx == 2 && oversampler4x != nullptr)
    {
        auto upBlock = oversampler4x->processSamplesUp(activeBlock);
        float* ptrs[2] = { upBlock.getChannelPointer(0), numChannels > 1 ? upBlock.getChannelPointer(1) : nullptr };
        runCoreInsertChain(ptrs, numChannels, static_cast<int>(upBlock.getNumSamples()), false);
        oversampler4x->processSamplesDown(activeBlock);
        postEqFifo.pushSamples(buffer.getReadPointer(0), numChannels > 1 ? buffer.getReadPointer(1) : nullptr, numSamples);
        preEqFifo.pushSamples(dryBuffer.getReadPointer(0), numChannels > 1 ? dryBuffer.getReadPointer(1) : nullptr, numSamples);
    }
    else
    {
        float* ptrs[2] = { buffer.getWritePointer(0), numChannels > 1 ? buffer.getWritePointer(1) : nullptr };
        runCoreInsertChain(ptrs, numChannels, numSamples, true);
    }

    const bool soloActive = (!(apvts.getRawParameterValue("ds1_bypass")->load() > 0.5f) && apvts.getRawParameterValue("ds1_listen")->load() > 0.5f)
                         || (!(apvts.getRawParameterValue("ds2_bypass")->load() > 0.5f) && apvts.getRawParameterValue("ds2_listen")->load() > 0.5f);

    if (!soloActive)
    {
        // ==================== INTERNAL PARALLEL SEND FX BUS ====================
        parallelWetBus.clear(0, 0, numSamples);
        parallelWetBus.clear(1, 0, numSamples);

        auto macroMul = [this](const char* id) noexcept -> float
        {
            const float v = apvts.getRawParameterValue(id)->load();
            return (v <= 50.0f) ? (v / 50.0f) : (1.0f + ((v - 50.0f) / 50.0f) * 0.90f);
        };
        const float mWidth = macroMul("mac_width");
        const float mSpace = macroMul("mac_space");
        const float mAir   = macroMul("mac_air");

        apexdsp::ParallelModulationFX::Params modP;
        modP.dblBypass = apvts.getRawParameterValue("dbl_bypass")->load() > 0.5f;
        modP.dblSend   = apvts.getRawParameterValue("dbl_send")->load() * 0.01f;
        modP.dblDetune = apvts.getRawParameterValue("dbl_detune")->load() * 0.01f;
        modP.dblDelayMs= apvts.getRawParameterValue("dbl_delay")->load();
        modP.dblWidth  = apvts.getRawParameterValue("dbl_width")->load() * 0.01f;

        modP.chrBypass = apvts.getRawParameterValue("chr_bypass")->load() > 0.5f;
        modP.chrMode   = static_cast<int>(apvts.getRawParameterValue("chr_mode")->load());
        modP.chrSend   = apvts.getRawParameterValue("chr_send")->load() * 0.01f;
        modP.chrRateHz = apvts.getRawParameterValue("chr_rate")->load();
        modP.chrDepth  = apvts.getRawParameterValue("chr_depth")->load() * 0.01f;
        modP.chrWarmth = apvts.getRawParameterValue("chr_warmth")->load() * 0.01f;
        modP.chrWidth  = apvts.getRawParameterValue("chr_width")->load() * 0.01f;

        modFX.processParallel(buffer.getReadPointer(0),
                              numChannels > 1 ? buffer.getReadPointer(1) : buffer.getReadPointer(0),
                              parallelWetBus.getWritePointer(0),
                              parallelWetBus.getWritePointer(1),
                              numSamples, modP, mWidth);

        apexdsp::ParallelDuckingSpaceFX::Params spP;
        spP.hostBpm      = currentBpm.load(std::memory_order_relaxed);
        spP.dlyBypass    = apvts.getRawParameterValue("dly_bypass")->load() > 0.5f;
        spP.dlyMode      = static_cast<int>(apvts.getRawParameterValue("dly_mode")->load());
        spP.dlySync      = apvts.getRawParameterValue("dly_sync")->load() > 0.5f;
        spP.dlySyncDiv   = static_cast<int>(apvts.getRawParameterValue("dly_div")->load());
        spP.dlyTimeMs    = apvts.getRawParameterValue("dly_time")->load();
        spP.dlyFeedback  = apvts.getRawParameterValue("dly_fb")->load() * 0.01f;
        spP.dlyHighCutHz = apvts.getRawParameterValue("dly_hcut")->load();
        spP.dlyDucking   = apvts.getRawParameterValue("dly_duck")->load() * 0.01f;
        spP.dlySend      = apvts.getRawParameterValue("dly_send")->load() * 0.01f;

        spP.revBypass     = apvts.getRawParameterValue("rev_bypass")->load() > 0.5f;
        spP.revType       = static_cast<int>(apvts.getRawParameterValue("rev_type")->load());
        spP.revPreDelayMs = apvts.getRawParameterValue("rev_pre")->load();
        spP.revDecay      = apvts.getRawParameterValue("rev_decay")->load() * 0.01f;
        spP.revDamping    = apvts.getRawParameterValue("rev_damp")->load() * 0.01f;
        spP.revDucking    = apvts.getRawParameterValue("rev_duck")->load() * 0.01f;
        spP.revSend       = apvts.getRawParameterValue("rev_send")->load() * 0.01f;

        spP.hallBypass     = apvts.getRawParameterValue("hall_bypass")->load() > 0.5f;
        spP.hallType       = static_cast<int>(apvts.getRawParameterValue("hall_type")->load());
        spP.hallPreDelayMs = apvts.getRawParameterValue("hall_pre")->load();
        spP.hallSize       = apvts.getRawParameterValue("hall_size")->load() * 0.01f;
        spP.hallLowCutHz   = apvts.getRawParameterValue("hall_lcut")->load();
        spP.hallDucking    = apvts.getRawParameterValue("hall_duck")->load() * 0.01f;
        spP.hallSend       = apvts.getRawParameterValue("hall_send")->load() * 0.01f;

        spaceFX.processParallel(buffer.getReadPointer(0),
                                numChannels > 1 ? buffer.getReadPointer(1) : buffer.getReadPointer(0),
                                parallelWetBus.getWritePointer(0),
                                parallelWetBus.getWritePointer(1),
                                numSamples, spP, mSpace);

        // Sum Parallel FX Bus into Main Lead Vocal!
        if (numChannels == 1)
        {
            float* dst = buffer.getWritePointer(0);
            const float* wL = parallelWetBus.getReadPointer(0);
            const float* wR = parallelWetBus.getReadPointer(1);
            for (int i = 0; i < numSamples; ++i)
                dst[i] += 0.5f * (wL[i] + wR[i]);
        }
        else
        {
            buffer.addFrom(0, 0, parallelWetBus, 0, 0, numSamples);
            buffer.addFrom(1, 0, parallelWetBus, 1, 0, numSamples);
        }

        // ==================== DOLBY AIR EXCITER + FINAL VOCAL LIMITER ====================
        apexdsp::AirExciterLimiter::Params airP;
        airP.airBypass  = apvts.getRawParameterValue("air_bypass")->load() > 0.5f;
        airP.airAmount  = std::clamp(apvts.getRawParameterValue("air_amt")->load() * 0.01f * mAir, 0.0f, 1.0f);
        airP.airFreqHz  = apvts.getRawParameterValue("air_freq")->load();
        airP.limBypass  = apvts.getRawParameterValue("lim_bypass")->load() > 0.5f;
        airP.limDriveDb = apvts.getRawParameterValue("lim_drive")->load();
        airP.softClip   = apvts.getRawParameterValue("lim_clip")->load() * 0.01f;
        airP.ceilingDb  = apvts.getRawParameterValue("lim_ceil")->load();

        float* finPtrs[2] = { buffer.getWritePointer(0), numChannels > 1 ? buffer.getWritePointer(1) : nullptr };
        airLimiter.process(finPtrs, numChannels, numSamples, airP);
    }

    float outPeak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float outG = smoothedOutGain.getNextValue();
        const float wet = soloActive ? 1.0f : smoothedGlobalMix.getNextValue();
        const float dry = 1.0f - wet;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float w = buffer.getWritePointer(ch)[i] * outG;
            if (!std::isfinite(w)) w = 0.0f;
            w = std::clamp(w, -4.0f, 4.0f);
            const float f = dry * dryBuffer.getReadPointer(ch)[i] + wet * w;
            buffer.getWritePointer(ch)[i] = f;
            outPeak = std::max(outPeak, std::abs(f));
        }
    }
    meterOutDb.store(voxdsp::linToDbF(outPeak), std::memory_order_relaxed);
}

int ApexVocalSuiteProcessor::getNumPrograms() { return kNumSuitePresets; }

const juce::String ApexVocalSuiteProcessor::getProgramName(int index)
{
    if (index >= 0 && index < kNumSuitePresets)
        return kSuitePresets[index].name;
    return {};
}

void ApexVocalSuiteProcessor::changeProgramName(int, const juce::String&) {}

void ApexVocalSuiteProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= kNumSuitePresets)
        return;

    currentPresetIndex = index;
    isUpdatingLinkedGain.store(true, std::memory_order_relaxed);

    // First load baseline defaults from Preset 0 so sparse presets always start from a complete state!
    for (const auto& [id, val] : kSuitePresets[0].values)
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(val));

    if (index != 0)
    {
        for (const auto& [id, val] : kSuitePresets[index].values)
            if (auto* p = apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(val));
    }

    lastInputGainDb = apvts.getRawParameterValue("in_gain")->load();
    isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
}

void ApexVocalSuiteProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetIndex", currentPresetIndex, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ApexVocalSuiteProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
    {
        isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
        auto tree = juce::ValueTree::fromXml(*xml);
        currentPresetIndex = tree.getProperty("presetIndex", 0);
        apvts.replaceState(tree);
        lastInputGainDb = apvts.getRawParameterValue("in_gain")->load();
        isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* ApexVocalSuiteProcessor::createEditor()
{
    return new ApexVocalSuiteEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ApexVocalSuiteProcessor();
}
