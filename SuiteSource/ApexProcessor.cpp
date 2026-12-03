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
        "1. Chart Pop Lead (FET-76 + Opto-2A Silver + MB)",
        {
            { "in_gain", 0.0f }, { "out_gain", 0.0f }, { "io_link", 1.0f }, { "global_mix", 100.0f },
            { "mac_cleanup", 50.0f }, { "mac_warmth", 50.0f }, { "mac_comp", 50.0f },
            { "mac_air", 50.0f }, { "mac_width", 50.0f }, { "mac_space", 50.0f },
            { "gate_bypass", 0.0f }, { "gate_thresh", -46.0f }, { "gate_range", 24.0f }, { "gate_rel", 140.0f },
            { "eq_bypass", 0.0f },
            { "eq0_en", 1.0f }, { "eq0_shape", 0.0f }, { "eq0_slope", 1.0f }, { "eq0_freq", 85.0f },
            { "eq1_en", 1.0f }, { "eq1_shape", 2.0f }, { "eq1_freq", 245.0f }, { "eq1_gain", -2.4f }, { "eq1_q", 1.4f }, { "eq1_dyn", -1.5f },
            { "eq2_en", 1.0f }, { "eq2_shape", 2.0f }, { "eq2_freq", 500.0f }, { "eq2_gain", -1.0f }, { "eq2_q", 2.1f }, { "eq2_dyn", -4.2f }, { "eq2_thresh", -22.0f },
            { "eq3_en", 1.0f }, { "eq3_shape", 2.0f }, { "eq3_freq", 950.0f }, { "eq3_gain", 0.0f },  { "eq3_q", 1.5f }, { "eq3_dyn", 0.0f },
            { "eq4_en", 1.0f }, { "eq4_shape", 2.0f }, { "eq4_freq", 3800.0f },{ "eq4_gain", 0.8f },  { "eq4_q", 1.2f }, { "eq4_dyn", -2.5f }, { "eq4_thresh", -20.0f },
            { "eq5_en", 1.0f }, { "eq5_shape", 3.0f }, { "eq5_freq", 11000.0f},{ "eq5_gain", 1.5f },  { "eq5_q", 0.7f }, { "eq5_dyn", 0.0f },
            { "pre_bypass", 0.0f }, { "pre_model", 0.0f }, { "pre_drive", 5.5f }, { "pre_tone", 0.25f }, { "pre_trim", 0.0f },
            { "ds1_bypass", 0.0f }, { "ds1_freq", 6700.0f }, { "ds1_thresh", -23.0f }, { "ds1_range", 3.5f },
            { "fet_bypass", 0.0f }, { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 21.5f }, { "fet_output", 20.5f },
            { "fet_attack", 4.4f }, { "fet_release", 6.6f }, { "fet_schpf", 1.0f }, { "fet_char", 0.0f }, { "fet_mod", 0.0f }, { "fet_mix", 100.0f },
            { "slow_bypass", 0.0f }, { "slow_model", 2.0f }, { "slow_in", 0.0f }, { "slow_pr", 5.0f }, { "slow_tc", 1.0f },
            { "slow_knee", 0.25f }, { "slow_emph", 0.25f }, { "slow_makeup", 2.4f }, { "slow_mix", 100.0f },
            { "mb_bypass", 0.0f }, { "mb_ott", 0.0f }, { "mb_depth", 45.0f }, { "mb_time", 100.0f }, { "mb_automk", 1.0f },
            { "meq_bypass", 0.0f }, { "meq_lp_freq", 1.0f }, { "meq_lp_gain", 1.0f }, { "meq_dip_freq", 3.0f }, { "meq_dip_gain", 1.5f }, { "meq_hp_freq", 2.0f }, { "meq_hp_gain", 2.0f },
            { "eqp_bypass", 0.0f }, { "eqp_lf_freq", 2.0f }, { "eqp_lf_boost", 1.8f }, { "eqp_lf_atten", 1.3f }, { "eqp_hf_freq", 6.0f }, { "eqp_hf_boost", 3.6f }, { "eqp_hf_bw", 6.8f },
            { "ds2_bypass", 0.0f }, { "ds2_shape", 1.0f }, { "ds2_freq", 7600.0f }, { "ds2_thresh", -21.0f }, { "ds2_range", 5.2f },
            { "dbl_bypass", 0.0f }, { "dbl_send", 16.0f }, { "dbl_detune", 42.0f }, { "dbl_delay", 14.0f },
            { "chr_bypass", 0.0f }, { "chr_mode", 1.0f },  { "chr_send", 12.0f }, { "chr_rate", 0.55f }, { "chr_depth", 45.0f },
            { "dly_bypass", 0.0f }, { "dly_mode", 1.0f },  { "dly_sync", 1.0f },  { "dly_div", 4.0f }, { "dly_fb", 30.0f }, { "dly_duck", 60.0f }, { "dly_send", 14.0f },
            { "rev_bypass", 0.0f }, { "rev_type", 0.0f },  { "rev_decay", 42.0f },{ "rev_duck", 55.0f }, { "rev_send", 15.0f },
            { "hall_bypass",0.0f }, { "hall_type", 0.0f }, { "hall_size", 60.0f },{ "hall_duck", 65.0f }, { "hall_send", 11.0f },
            { "air_bypass", 0.0f }, { "air_amt", 28.0f },  { "lim_bypass", 0.0f }, { "lim_drive", 1.2f }, { "lim_clip", 20.0f }, { "lim_ceil", -0.3f }
        }
    },
    {
        "2. Classic Gold (FET-76 + Vari-660 + Tube EQs)",
        {
            { "mac_warmth", 55.0f }, { "mac_width", 35.0f }, { "mac_space", 42.0f },
            { "eq0_freq", 80.0f }, { "eq1_freq", 250.0f }, { "eq1_gain", -2.5f }, { "eq2_freq", 500.0f }, { "eq2_dyn", -4.0f },
            { "pre_model", 0.0f }, { "pre_drive", 6.0f },
            { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 21.0f }, { "fet_release", 6.5f },
            { "slow_model", 0.0f }, { "slow_pr", 4.8f }, { "slow_tc", 1.0f }, { "slow_knee", 0.42f }, { "slow_makeup", 2.2f },
            { "mb_depth", 30.0f },
            { "eqp_lf_freq", 2.0f }, { "eqp_lf_boost", 2.0f }, { "eqp_lf_atten", 1.2f }, { "eqp_hf_freq", 5.0f }, { "eqp_hf_boost", 3.2f },
            { "dbl_send", 10.0f }, { "chr_send", 8.0f }, { "dly_send", 10.0f }, { "rev_type", 0.0f }, { "rev_send", 16.0f }, { "hall_send", 8.0f },
            { "air_amt", 22.0f }
        }
    },
    {
        "3. Melodic Rap / Trap (512 + Blue Stripe + Nordic CL-1B)",
        {
            { "mac_cleanup", 55.0f }, { "mac_comp", 58.0f }, { "mac_air", 55.0f }, { "mac_width", 45.0f }, { "mac_space", 55.0f },
            { "eq0_freq", 100.0f }, { "eq1_freq", 255.0f }, { "eq1_gain", -3.2f }, { "eq2_freq", 510.0f }, { "eq2_dyn", -5.0f },
            { "pre_model", 3.0f }, { "pre_drive", 8.0f }, { "pre_tone", 0.30f },
            { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 23.0f }, { "fet_attack", 4.0f }, { "fet_release", 6.8f },
            { "slow_model", 5.0f }, { "slow_pr", 5.4f }, { "slow_tc", 1.0f }, { "slow_knee", 0.35f }, { "slow_makeup", 2.6f },
            { "mb_ott", 1.0f }, { "mb_depth", 24.0f },
            { "eqp_hf_freq", 6.0f }, { "eqp_hf_boost", 4.0f },
            { "dbl_send", 18.0f }, { "chr_mode", 0.0f }, { "chr_send", 10.0f },
            { "dly_mode", 1.0f }, { "dly_div", 2.0f }, { "dly_duck", 68.0f }, { "dly_send", 20.0f },
            { "rev_type", 0.0f }, { "rev_send", 12.0f }, { "hall_type", 1.0f }, { "hall_duck", 70.0f }, { "hall_send", 16.0f },
            { "air_amt", 34.0f }, { "lim_clip", 32.0f }
        }
    },
    {
        "4. Velvet R&B / Soul (610 Tube + Opto-2A Gray + Hall)",
        {
            { "mac_cleanup", 48.0f }, { "mac_warmth", 62.0f }, { "mac_air", 48.0f }, { "mac_width", 52.0f }, { "mac_space", 58.0f },
            { "eq0_freq", 65.0f }, { "eq1_freq", 240.0f }, { "eq1_gain", -2.0f }, { "eq2_freq", 490.0f }, { "eq2_dyn", -3.5f },
            { "pre_model", 1.0f }, { "pre_drive", 8.5f }, { "pre_tone", -0.10f },
            { "fet_rev", 2.0f }, { "fet_ratio", 0.0f }, { "fet_mod", 1.0f }, { "fet_input", 20.0f }, { "fet_release", 5.8f },
            { "slow_model", 3.0f }, { "slow_pr", 5.5f }, { "slow_tc", 2.0f }, { "slow_knee", 0.20f }, { "slow_makeup", 2.8f },
            { "eqp_lf_freq", 3.0f }, { "eqp_lf_boost", 2.4f }, { "eqp_lf_atten", 1.2f }, { "eqp_hf_freq", 4.0f }, { "eqp_hf_boost", 3.0f },
            { "dbl_send", 14.0f }, { "chr_mode", 2.0f }, { "chr_send", 16.0f },
            { "dly_mode", 0.0f }, { "dly_div", 4.0f }, { "dly_duck", 62.0f }, { "dly_send", 15.0f },
            { "rev_type", 2.0f }, { "rev_send", 12.0f }, { "hall_type", 0.0f }, { "hall_size", 72.0f }, { "hall_duck", 60.0f }, { "hall_send", 22.0f },
            { "air_amt", 24.0f }
        }
    },
    {
        "5. Stress-8 + Bronze TAN-VCA Modern Punch",
        {
            { "eq0_freq", 90.0f }, { "pre_model", 3.0f }, { "pre_drive", 7.0f },
            { "fet_rev", 4.0f }, { "fet_ratio", 2.0f }, { "fet_char", 1.0f }, { "fet_schpf", 3.0f }, { "fet_input", 22.5f }, { "fet_attack", 3.8f }, { "fet_release", 6.2f },
            { "slow_model", 6.0f }, { "slow_pr", 5.2f }, { "slow_knee", 0.40f }, { "slow_shape", 35.0f }, { "slow_opt_deep", 1.0f }, { "slow_char", 1.0f }, { "slow_makeup", 2.5f },
            { "mb_depth", 55.0f }, { "air_amt", 30.0f }
        }
    },
    {
        "6. Duo-1A Punchy Vocal Magic (Violet-77 + Duo-1A)",
        {
            { "eq0_freq", 85.0f }, { "pre_model", 0.0f }, { "pre_drive", 6.0f },
            { "fet_rev", 3.0f }, { "fet_ratio", 0.0f }, { "fet_input", 21.0f },
            { "slow_model", 7.0f }, { "slow_in", 6.5f }, { "slow_makeup", 2.0f }, { "slow_opt_deep", 1.0f }, { "slow_opt_rel", 1.0f }, { "slow_opt_neg", 0.0f },
            { "mb_depth", 40.0f }, { "air_amt", 26.0f }
        }
    },
    {
        "7. SLX-Opto Fat-1 + Class-A FET III Silk",
        {
            { "pre_model", 2.0f }, { "pre_drive", 6.5f },
            { "fet_rev", 5.0f }, { "fet_ratio", 1.0f }, { "fet_mod", 1.0f }, { "fet_input", 21.5f },
            { "slow_model", 8.0f }, { "slow_pr", 5.4f }, { "slow_char", 1.0f }, { "slow_emph", 0.35f }, { "slow_makeup", 2.4f },
            { "mb_depth", 42.0f }, { "air_amt", 32.0f }
        }
    },
    {
        "8. Seeker-LA mkI Iron Mojo + Anniversary 2:1",
        {
            { "pre_model", 1.0f }, { "pre_drive", 7.5f },
            { "fet_rev", 2.0f }, { "fet_ratio", 0.0f }, { "fet_mod", 1.0f }, { "fet_input", 21.0f },
            { "slow_model", 9.0f }, { "slow_in", 4.5f }, { "slow_pr", 5.2f }, { "slow_shape", 68.0f }, { "slow_char", 2.0f }, { "slow_emph", 0.30f }, { "slow_makeup", 2.6f },
            { "air_amt", 25.0f }
        }
    },
    {
        "9. Molotok-M Sigma Rock/Rap Attitude (NUKE Parallel)",
        {
            { "eq0_freq", 95.0f }, { "pre_model", 3.0f }, { "pre_drive", 9.0f },
            { "fet_rev", 4.0f }, { "fet_ratio", 4.0f }, { "fet_char", 2.0f }, { "fet_input", 24.5f }, { "fet_mix", 45.0f },
            { "slow_model", 10.0f }, { "slow_pr", 5.6f }, { "slow_knee", 0.55f }, { "slow_shape", 45.0f }, { "slow_opt_deep", 1.0f }, { "slow_char", 1.0f }, { "slow_makeup", 3.0f },
            { "mb_depth", 50.0f }, { "lim_clip", 38.0f }
        }
    },
    {
        "10. Hyper-Pop OTT Vocal Sheen (OTT 45% + Shimmer)",
        {
            { "mac_air", 62.0f }, { "mac_width", 65.0f }, { "mac_space", 58.0f },
            { "eq0_freq", 110.0f }, { "pre_model", 2.0f }, { "pre_drive", 5.0f },
            { "fet_rev", 0.0f }, { "fet_input", 22.5f }, { "slow_model", 2.0f }, { "slow_pr", 5.4f },
            { "mb_bypass", 0.0f }, { "mb_ott", 1.0f }, { "mb_depth", 45.0f }, { "mb_time", 90.0f }, { "mb_automk", 1.0f },
            { "dbl_send", 24.0f }, { "chr_mode", 3.0f }, { "chr_send", 20.0f },
            { "hall_type", 1.0f }, { "hall_size", 74.0f }, { "hall_send", 22.0f },
            { "air_amt", 40.0f }
        }
    },
    {
        "11. 80s Gated Reverb + BBD Chorus + Opto-3A",
        {
            { "mac_width", 65.0f }, { "mac_space", 62.0f },
            { "eq0_freq", 80.0f }, { "pre_model", 2.0f }, { "pre_drive", 6.5f },
            { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 22.0f },
            { "slow_model", 4.0f }, { "slow_pr", 5.2f }, { "slow_makeup", 2.5f },
            { "dbl_send", 20.0f }, { "chr_mode", 0.0f }, { "chr_send", 26.0f }, { "chr_depth", 58.0f },
            { "dly_mode", 2.0f }, { "dly_sync", 0.0f }, { "dly_time", 115.0f }, { "dly_send", 18.0f },
            { "rev_type", 1.0f }, { "rev_decay", 52.0f }, { "rev_duck", 35.0f }, { "rev_send", 32.0f },
            { "hall_send", 10.0f }, { "air_amt", 30.0f }
        }
    },
    {
        "12. Airy Female Pop Lead (610 + Silver Opto)",
        {
            { "mac_cleanup", 46.0f }, { "mac_warmth", 52.0f }, { "mac_air", 64.0f }, { "mac_width", 54.0f }, { "mac_space", 55.0f },
            { "gate_thresh", -50.0f }, { "eq0_freq", 95.0f }, { "eq1_freq", 270.0f }, { "eq1_gain", -2.2f }, { "eq4_freq", 5200.0f }, { "eq4_dyn", -3.0f }, { "eq5_gain", 2.0f },
            { "pre_model", 1.0f }, { "pre_drive", 5.5f }, { "pre_tone", 0.28f }, { "ds1_freq", 7600.0f }, { "ds1_thresh", -25.0f },
            { "fet_rev", 2.0f }, { "fet_ratio", 0.0f }, { "fet_input", 20.0f }, { "fet_attack", 5.4f }, { "fet_release", 6.1f },
            { "slow_model", 2.0f }, { "slow_pr", 4.6f }, { "slow_makeup", 2.0f }, { "mb_depth", 35.0f },
            { "eqp_hf_freq", 6.0f }, { "eqp_hf_boost", 4.4f }, { "ds2_shape", 0.0f }, { "ds2_freq", 8200.0f }, { "ds2_range", 4.0f },
            { "dbl_send", 18.0f }, { "chr_send", 10.0f }, { "dly_div", 4.0f }, { "dly_duck", 72.0f }, { "dly_send", 16.0f }, { "hall_send", 18.0f }, { "air_amt", 38.0f }
        }
    },
    {
        "13. Deep Baritone / Voiceover (V76 + Vari-Mu)",
        {
            { "mac_cleanup", 58.0f }, { "mac_warmth", 44.0f }, { "mac_comp", 54.0f }, { "mac_air", 40.0f }, { "mac_width", 20.0f }, { "mac_space", 18.0f },
            { "gate_thresh", -42.0f }, { "gate_range", 18.0f }, { "eq0_freq", 65.0f }, { "eq1_freq", 235.0f }, { "eq1_gain", -3.0f }, { "eq2_freq", 430.0f }, { "eq2_dyn", -4.5f }, { "eq5_gain", 0.5f },
            { "pre_model", 2.0f }, { "pre_drive", 4.5f }, { "pre_tone", -0.12f }, { "ds1_freq", 5900.0f }, { "ds1_range", 2.5f },
            { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 19.5f }, { "slow_model", 0.0f }, { "slow_pr", 4.0f }, { "slow_tc", 3.0f }, { "slow_makeup", 1.4f },
            { "mb_depth", 38.0f }, { "eqp_lf_freq", 1.0f }, { "eqp_lf_boost", 1.0f }, { "eqp_hf_freq", 4.0f }, { "eqp_hf_boost", 1.5f }, { "ds2_freq", 6200.0f }, { "ds2_range", 2.8f }, { "air_amt", 14.0f }
        }
    },
    {
        "14. Dry Rap / Forward Trap (512 + CL-1B)",
        {
            { "mac_cleanup", 62.0f }, { "mac_warmth", 48.0f }, { "mac_comp", 64.0f }, { "mac_air", 54.0f }, { "mac_width", 25.0f }, { "mac_space", 28.0f },
            { "gate_thresh", -43.0f }, { "eq0_freq", 100.0f }, { "eq1_freq", 280.0f }, { "eq1_gain", -3.8f }, { "eq2_freq", 650.0f }, { "eq2_dyn", -5.0f }, { "eq4_freq", 3300.0f }, { "eq4_gain", 1.5f },
            { "pre_model", 3.0f }, { "pre_drive", 7.0f }, { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 23.5f }, { "fet_attack", 4.5f }, { "fet_release", 7.0f },
            { "slow_model", 5.0f }, { "slow_pr", 5.0f }, { "slow_makeup", 2.0f }, { "mb_depth", 48.0f }, { "dly_div", 2.0f }, { "dly_duck", 78.0f }, { "dly_send", 10.0f }, { "rev_send", 7.0f }, { "air_amt", 28.0f }
        }
    },
    {
        "15. Intimate Acoustic / R&B (Tube + Gentle OTT)",
        {
            { "mac_cleanup", 44.0f }, { "mac_warmth", 60.0f }, { "mac_comp", 42.0f }, { "mac_air", 46.0f }, { "mac_width", 40.0f }, { "mac_space", 62.0f },
            { "gate_thresh", -52.0f }, { "eq0_freq", 70.0f }, { "eq1_freq", 230.0f }, { "eq1_gain", -1.8f }, { "eq2_dyn", -2.5f },
            { "pre_model", 1.0f }, { "pre_drive", 7.5f }, { "pre_tone", -0.15f }, { "fet_rev", 2.0f }, { "fet_input", 19.0f }, { "slow_model", 3.0f }, { "slow_pr", 4.8f }, { "slow_tc", 2.0f },
            { "mb_ott", 1.0f }, { "mb_depth", 20.0f }, { "mb_time", 112.0f }, { "eqp_hf_boost", 2.5f }, { "ds2_shape", 1.0f }, { "ds2_range", 3.5f },
            { "dbl_send", 12.0f }, { "chr_mode", 2.0f }, { "chr_send", 10.0f }, { "dly_div", 4.0f }, { "dly_duck", 65.0f }, { "dly_send", 14.0f }, { "hall_send", 20.0f }, { "air_amt", 22.0f }
        }
    },
    {
        "16. Init / Neutral Studio Suite",
        {
            { "gate_bypass", 1.0f }, { "eq_bypass", 1.0f }, { "pre_bypass", 1.0f },
            { "ds1_bypass", 1.0f }, { "fet_bypass", 1.0f }, { "slow_bypass", 1.0f }, { "mb_bypass", 1.0f },
            { "meq_bypass", 1.0f }, { "eqp_bypass", 1.0f }, { "ds2_bypass", 1.0f },
            { "dbl_bypass", 1.0f }, { "chr_bypass", 1.0f }, { "dly_bypass", 1.0f },
            { "rev_bypass", 1.0f }, { "hall_bypass", 1.0f }, { "air_bypass", 1.0f }, { "lim_bypass", 0.0f },
            { "gate_range", 0.0f },
            { "eq0_en", 0.0f }, { "eq1_gain", 0.0f }, { "eq1_dyn", 0.0f }, { "eq2_gain", 0.0f }, { "eq2_dyn", 0.0f },
            { "eq3_gain", 0.0f }, { "eq3_dyn", 0.0f }, { "eq4_gain", 0.0f }, { "eq4_dyn", 0.0f }, { "eq5_gain", 0.0f }, { "eq5_dyn", 0.0f },
            { "pre_drive", 0.0f }, { "pre_tone", 0.0f }, { "ds1_range", 0.0f },
            { "fet_input", 18.0f }, { "fet_output", 18.0f }, { "slow_in", 0.0f }, { "slow_pr", 0.0f }, { "slow_makeup", 0.0f },
            { "mb_ott", 0.0f }, { "mb_depth", 0.0f },
            { "meq_lp_gain", 0.0f }, { "meq_dip_gain", 0.0f }, { "meq_hp_gain", 0.0f },
            { "eqp_lf_boost", 0.0f }, { "eqp_lf_atten", 0.0f }, { "eqp_hf_boost", 0.0f }, { "eqp_ha_atten", 0.0f },
            { "ds2_range", 0.0f },
            { "dbl_send", 0.0f }, { "chr_send", 0.0f }, { "dly_send", 0.0f }, { "rev_send", 0.0f }, { "hall_send", 0.0f },
            // Keep the clean true-ceiling safety limiter active; no drive or soft-clip coloration.
            { "air_amt", 0.0f }, { "lim_drive", 0.0f }, { "lim_clip", 0.0f }, { "lim_ceil", -0.1f }
        }
    }
};

struct PresetCatalogMetadata
{
    const char* id;
    const char* category;
    const char* description;
    const char* references;
    const char* tags;
};

// Keep this parallel to kSuitePresets: the first 16 host program indices are
// legacy project data and must never be reordered.
static constexpr PresetCatalogMetadata kLegacyPresetMetadata[] =
{
    { "factory.chart-pop",       "Hip-Hop",   "Balanced, bright lead chain with controlled low-mid cleanup.", "Chart-pop vocal", "clean, polished, forward" },
    { "factory.classic-gold",    "Hip-Hop",   "Classic hardware-style weight with restrained tube-EQ air.", "Classic studio vocals", "warm, smooth, balanced" },
    { "factory.melodic-trap",    "Trap",      "Melodic rap starting point with firm tuning and a spacious tail.", "Melodic trap", "tuned, wide, atmospheric" },
    { "factory.velvet-rnb",      "R&B",       "Soft tube warmth, opto leveling and a wide but tucked space.", "Contemporary R&B", "warm, soft, lush" },
    { "factory.modern-punch",    "Hip-Hop",   "Forward transient control with a dense modern center.", "Modern punch vocals", "punchy, dense, forward" },
    { "factory.duo-punch",       "Emo-Rap",   "Punchy FET character and a smooth leveler for expressive leads.", "Alternative rap", "punchy, expressive" },
    { "factory.slx-silk",        "R&B",       "Silky top and gentle opto-style leveling.", "Smooth vocal leads", "silky, smooth, bright" },
    { "factory.seeker-iron",     "Hip-Hop",   "Iron-colored drive and measured vocal leveling.", "Character rap", "gritty, warm, focused" },
    { "factory.molotok-attitude","Rage",      "Aggressive parallel FET energy with dense modern control.", "Aggressive rap", "aggressive, dense, distorted" },
    { "factory.hyperpop-ott",    "Hyperpop",  "Bright OTT lift, stereo motion and a long shimmer space.", "Hyperpop vocals", "bright, wide, shiny" },
    { "factory.80s-gated",       "Hip-Hop",   "Gated reverb and chorus for an intentionally retro vocal.", "Retro vocal effects", "gated, chorus, retro" },
    { "factory.airy-female-pop", "R&B",       "Air-forward vocal chain with gentle sibilance control.", "Airy pop leads", "airy, smooth, polished" },
    { "factory.deep-baritone",   "Hip-Hop",   "Low-voice cleanup and restrained top-end processing.", "Baritone / voiceover", "deep, dry, controlled" },
    { "factory.dry-rap",         "Hip-Hop",   "Dry, close and forward rap chain with restrained space.", "Dry rap vocals", "dry, close, forward" },
    { "factory.intimate-rnb",    "R&B",       "Intimate tube tone, gentle dynamics and soft space.", "Acoustic / intimate R&B", "intimate, warm, gentle" },
    { "factory.init",            "Studio / Legacy", "Neutral starting point with processing mostly reduced.", "Neutral starting point", "neutral, init, clean" }
};

struct DeutschrapCorePreset
{
    const char* id;
    const char* name;
    const char* references;
    const char* description;
    const char* tags;
    std::initializer_list<std::pair<const char*, float>> values;
};

// Development reference names are intentionally visible per the user's request.
// They are inspirations only and do not imply endorsement or exact artist matching.
static const DeutschrapCorePreset kDeutschrapPresets[] =
{
    { "de-berlin-night-air", "Berlin Night Air", "Ufo 361",
      "Wide, glossy melodic lead with a controlled center and a soft high shelf.",
      "Berlin, melodic, airy, wide",
      {
          { "pt_bypass", 0.0f }, { "pt_scale", 0.0f }, { "pt_retune", 8.0f }, { "pt_flex", 12.0f }, { "pt_human", 8.0f },
          { "mac_cleanup", 54.0f }, { "mac_comp", 56.0f }, { "mac_air", 62.0f }, { "mac_width", 58.0f }, { "mac_space", 54.0f },
          { "pre_model", 1.0f }, { "pre_drive", 5.5f }, { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 22.0f },
          { "slow_model", 2.0f }, { "slow_pr", 4.8f }, { "eqp_hf_boost", 4.0f },
          { "dbl_send", 16.0f }, { "dly_send", 16.0f }, { "dly_duck", 68.0f }, { "hall_type", 1.0f }, { "hall_send", 15.0f }
      } },
    { "de-heartbreak-cloud", "Heartbreak Cloud", "T-Low, Lil Peep",
      "Softer tuning movement, darker tone and a long, tucked emotional tail.",
      "emotional, dark, melodic, soft",
      {
          { "pt_bypass", 0.0f }, { "pt_scale", 0.0f }, { "pt_retune", 22.0f }, { "pt_flex", 34.0f }, { "pt_human", 42.0f },
          { "mac_cleanup", 48.0f }, { "mac_warmth", 58.0f }, { "mac_comp", 46.0f }, { "mac_air", 42.0f }, { "mac_width", 50.0f }, { "mac_space", 62.0f },
          { "pre_model", 1.0f }, { "pre_drive", 6.5f }, { "fet_ratio", 0.0f }, { "fet_input", 20.0f },
          { "slow_model", 2.0f }, { "slow_pr", 4.6f }, { "eqp_hf_boost", 2.0f }, { "ds2_range", 4.0f },
          { "dly_send", 14.0f }, { "dly_duck", 72.0f }, { "rev_send", 16.0f }, { "hall_send", 20.0f }
      } },
    { "de-psychedelic-wide", "Psychedelic Wide Lead", "Travis Scott",
      "Harder pitch lock, saturated midrange and clearly ducked stereo throws.",
      "hard-tuned, saturated, wide, delay",
      {
          { "pt_bypass", 0.0f }, { "pt_scale", 0.0f }, { "pt_retune", 2.0f }, { "pt_flex", 0.0f }, { "pt_classic", 1.0f },
          { "mac_cleanup", 56.0f }, { "mac_warmth", 62.0f }, { "mac_comp", 62.0f }, { "mac_air", 55.0f }, { "mac_width", 72.0f }, { "mac_space", 68.0f },
          { "pre_model", 3.0f }, { "pre_drive", 9.0f }, { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 23.0f },
          { "slow_model", 5.0f }, { "slow_pr", 5.3f }, { "mb_depth", 46.0f },
          { "dbl_send", 22.0f }, { "dly_mode", 1.0f }, { "dly_div", 2.0f }, { "dly_send", 22.0f }, { "dly_duck", 75.0f },
          { "hall_type", 1.0f }, { "hall_send", 20.0f }, { "air_amt", 34.0f }
      } },
    { "de-makko-warm-bounce", "Warm Night Ride", "Makko",
      "Relaxed tuning, warm preamp drive and a steady, close vocal image.",
      "warm, relaxed, close, bounce",
      {
          { "pt_bypass", 0.0f }, { "pt_scale", 0.0f }, { "pt_retune", 28.0f }, { "pt_flex", 46.0f }, { "pt_human", 38.0f },
          { "mac_cleanup", 46.0f }, { "mac_warmth", 64.0f }, { "mac_comp", 48.0f }, { "mac_air", 45.0f }, { "mac_width", 38.0f }, { "mac_space", 38.0f },
          { "pre_model", 1.0f }, { "pre_drive", 8.0f }, { "fet_rev", 2.0f }, { "fet_input", 20.5f },
          { "slow_model", 3.0f }, { "slow_pr", 4.8f }, { "slow_makeup", 2.2f },
          { "eqp_lf_boost", 2.2f }, { "dly_send", 10.0f }, { "rev_send", 8.0f }, { "air_amt", 22.0f }
      } },
    { "de-kwame-dry-forward", "Dry Forward Rap", "Kwam.E",
      "Low-space, dry and articulate with restrained brightness and clear compression.",
      "dry, articulate, close, forward",
      {
          { "pt_bypass", 1.0f }, { "mac_cleanup", 60.0f }, { "mac_warmth", 48.0f }, { "mac_comp", 64.0f },
          { "mac_air", 50.0f }, { "mac_width", 24.0f }, { "mac_space", 18.0f },
          { "gate_thresh", -43.0f }, { "gate_range", 18.0f }, { "eq1_gain", -2.8f }, { "eq2_dyn", -4.5f },
          { "pre_model", 3.0f }, { "pre_drive", 6.0f }, { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 23.0f },
          { "slow_model", 5.0f }, { "slow_pr", 5.0f }, { "mb_depth", 36.0f },
          { "dbl_send", 4.0f }, { "chr_send", 0.0f }, { "dly_send", 3.0f }, { "rev_send", 2.0f }, { "hall_send", 0.0f }
      } },
    { "de-lugatti-dusty-room", "Dusty Room Flow", "Lugatti",
      "Gently driven, slightly dark and centered, with just enough room to breathe.",
      "dusty, dark, intimate, textured",
      {
          { "pt_bypass", 1.0f }, { "mac_cleanup", 55.0f }, { "mac_warmth", 61.0f }, { "mac_comp", 54.0f },
          { "mac_air", 39.0f }, { "mac_width", 34.0f }, { "mac_space", 32.0f },
          { "gate_thresh", -48.0f }, { "pre_model", 3.0f }, { "pre_drive", 8.5f }, { "pre_tone", -0.15f },
          { "fet_rev", 0.0f }, { "fet_input", 22.0f }, { "slow_model", 0.0f }, { "slow_pr", 4.8f },
          { "eqp_hf_boost", 1.2f }, { "air_amt", 12.0f }, { "dbl_send", 8.0f }, { "dly_send", 8.0f },
          { "dly_duck", 62.0f }, { "rev_send", 10.0f }, { "hall_send", 4.0f }
      } },
    { "de-nibor-cold-melody", "Cold Melodic Rap", "Nibor",
      "A clear melodic lead with a cool top, moderate correction and a short stereo halo.",
      "cold, melodic, clear, modern",
      {
          { "pt_bypass", 0.0f }, { "pt_scale", 0.0f }, { "pt_retune", 13.0f }, { "pt_flex", 20.0f }, { "pt_human", 20.0f },
          { "mac_cleanup", 52.0f }, { "mac_warmth", 46.0f }, { "mac_comp", 56.0f }, { "mac_air", 57.0f }, { "mac_width", 54.0f }, { "mac_space", 48.0f },
          { "pre_model", 0.0f }, { "pre_drive", 4.0f }, { "fet_ratio", 1.0f }, { "fet_input", 21.0f },
          { "slow_model", 2.0f }, { "slow_pr", 4.8f }, { "eqp_hf_boost", 3.2f },
          { "dbl_send", 14.0f }, { "dly_send", 12.0f }, { "dly_duck", 72.0f }, { "hall_send", 11.0f }
      } },
    { "de-souly-indie-air", "Indie Air Lead", "Souly",
      "More natural pitch movement, a gentle leveler and a soft, airy space.",
      "indie, natural, airy, expressive",
      {
          { "pt_bypass", 0.0f }, { "pt_scale", 0.0f }, { "pt_retune", 42.0f }, { "pt_flex", 62.0f }, { "pt_human", 58.0f },
          { "mac_cleanup", 45.0f }, { "mac_warmth", 53.0f }, { "mac_comp", 42.0f }, { "mac_air", 58.0f }, { "mac_width", 46.0f }, { "mac_space", 52.0f },
          { "pre_model", 0.0f }, { "pre_drive", 3.0f }, { "fet_input", 19.5f }, { "slow_model", 2.0f }, { "slow_pr", 4.4f },
          { "ds1_range", 2.8f }, { "ds2_range", 3.5f }, { "eqp_hf_boost", 3.0f },
          { "dbl_send", 10.0f }, { "dly_send", 8.0f }, { "rev_send", 10.0f }, { "hall_send", 11.0f }
      } },
    { "de-bedroom-confession", "Bedroom Confession", "Neji.mp3, absent",
      "Intimate, restrained and forgiving for close or rough demo vocals.",
      "bedroom, intimate, demo, soft",
      {
          { "pt_bypass", 1.0f }, { "mac_cleanup", 47.0f }, { "mac_warmth", 57.0f }, { "mac_comp", 46.0f },
          { "mac_air", 38.0f }, { "mac_width", 26.0f }, { "mac_space", 30.0f },
          { "gate_thresh", -54.0f }, { "gate_range", 12.0f }, { "pre_model", 1.0f }, { "pre_drive", 4.0f },
          { "fet_input", 19.0f }, { "slow_model", 2.0f }, { "slow_pr", 4.3f },
          { "ds1_range", 2.5f }, { "ds2_range", 3.0f }, { "dbl_send", 4.0f }, { "dly_send", 5.0f },
          { "rev_send", 8.0f }, { "hall_send", 3.0f }, { "air_amt", 10.0f }
      } },
    { "de-underground-bounce", "Underground Bounce", "Wurms, Cuzy",
      "A punchier, slightly rougher center with limited width and a short ducked delay.",
      "underground, rough, punchy, bounce",
      {
          { "pt_bypass", 0.0f }, { "pt_scale", 0.0f }, { "pt_retune", 18.0f }, { "pt_flex", 24.0f },
          { "mac_cleanup", 56.0f }, { "mac_warmth", 59.0f }, { "mac_comp", 65.0f },
          { "mac_air", 46.0f }, { "mac_width", 35.0f }, { "mac_space", 34.0f },
          { "pre_model", 3.0f }, { "pre_drive", 8.0f }, { "fet_rev", 4.0f }, { "fet_ratio", 1.0f }, { "fet_input", 23.0f },
          { "slow_model", 10.0f }, { "slow_pr", 5.2f }, { "slow_knee", 0.48f }, { "mb_depth", 42.0f },
          { "dly_mode", 2.0f }, { "dly_sync", 0.0f }, { "dly_time", 115.0f }, { "dly_send", 12.0f }, { "dly_duck", 70.0f },
          { "rev_send", 5.0f }, { "hall_send", 0.0f }, { "lim_clip", 28.0f }
      } }
};

constexpr int kNumSuitePresets = static_cast<int>(std::size(kSuitePresets));
constexpr int kNumDeutschrapCorePresets = static_cast<int>(std::size(kDeutschrapPresets));
constexpr int kNumDeutschrapRoles = 3;
constexpr int kFirstDeutschrapProgram = kNumSuitePresets;
constexpr int kNumDeutschrapPrograms = kNumDeutschrapCorePresets * kNumDeutschrapRoles;
constexpr int kNumAllSuitePresets = kNumSuitePresets + kNumDeutschrapPrograms;

// ============================================================================
// Module-local presets. Each bank writes only its own module's parameter IDs,
// so a recall never disturbs other modules, macros, I/O or the A/B slots.
// ============================================================================
struct ModulePreset
{
    const char* name;
    std::initializer_list<std::pair<const char*, float>> values;
};

struct ModulePresetBank
{
    const char* id;
    std::initializer_list<ModulePreset> presets;
};

static const ModulePresetBank kModulePresetBanks[] =
{
    {
        "eq",
        {
            { "Vocal Cleanup & De-Box",
              {
                  { "eq_bypass", 0.0f },
                  { "eq0_en", 1.0f }, { "eq0_shape", 0.0f }, { "eq0_slope", 1.0f }, { "eq0_freq", 90.0f }, { "eq0_gain", 0.0f }, { "eq0_q", 0.71f }, { "eq0_dyn", 0.0f }, { "eq0_thresh", -22.0f },
                  { "eq1_en", 1.0f }, { "eq1_shape", 2.0f }, { "eq1_slope", 1.0f }, { "eq1_freq", 250.0f }, { "eq1_gain", -2.4f }, { "eq1_q", 1.4f }, { "eq1_dyn", -1.5f }, { "eq1_thresh", -24.0f },
                  { "eq2_en", 1.0f }, { "eq2_shape", 2.0f }, { "eq2_slope", 1.0f }, { "eq2_freq", 520.0f }, { "eq2_gain", -1.2f }, { "eq2_q", 2.0f }, { "eq2_dyn", -3.5f }, { "eq2_thresh", -24.0f },
                  { "eq3_en", 0.0f }, { "eq3_shape", 2.0f }, { "eq3_slope", 1.0f }, { "eq3_freq", 950.0f }, { "eq3_gain", 0.0f }, { "eq3_q", 1.5f }, { "eq3_dyn", 0.0f }, { "eq3_thresh", -22.0f },
                  { "eq4_en", 1.0f }, { "eq4_shape", 2.0f }, { "eq4_slope", 1.0f }, { "eq4_freq", 3800.0f }, { "eq4_gain", 0.8f }, { "eq4_q", 1.2f }, { "eq4_dyn", -2.0f }, { "eq4_thresh", -20.0f },
                  { "eq5_en", 0.0f }, { "eq5_shape", 3.0f }, { "eq5_slope", 1.0f }, { "eq5_freq", 11000.0f }, { "eq5_gain", 0.0f }, { "eq5_q", 0.7f }, { "eq5_dyn", 0.0f }, { "eq5_thresh", -22.0f }
              } },
            { "Presence & Air Lift",
              {
                  { "eq_bypass", 0.0f },
                  { "eq0_en", 1.0f }, { "eq0_shape", 0.0f }, { "eq0_slope", 1.0f }, { "eq0_freq", 80.0f }, { "eq0_gain", 0.0f }, { "eq0_q", 0.71f }, { "eq0_dyn", 0.0f }, { "eq0_thresh", -22.0f },
                  { "eq1_en", 1.0f }, { "eq1_shape", 2.0f }, { "eq1_slope", 1.0f }, { "eq1_freq", 300.0f }, { "eq1_gain", -1.5f }, { "eq1_q", 1.3f }, { "eq1_dyn", -1.0f }, { "eq1_thresh", -24.0f },
                  { "eq2_en", 1.0f }, { "eq2_shape", 2.0f }, { "eq2_slope", 1.0f }, { "eq2_freq", 600.0f }, { "eq2_gain", -0.5f }, { "eq2_q", 2.0f }, { "eq2_dyn", -2.0f }, { "eq2_thresh", -24.0f },
                  { "eq3_en", 0.0f }, { "eq3_shape", 2.0f }, { "eq3_slope", 1.0f }, { "eq3_freq", 950.0f }, { "eq3_gain", 0.0f }, { "eq3_q", 1.5f }, { "eq3_dyn", 0.0f }, { "eq3_thresh", -22.0f },
                  { "eq4_en", 1.0f }, { "eq4_shape", 2.0f }, { "eq4_slope", 1.0f }, { "eq4_freq", 3500.0f }, { "eq4_gain", 1.5f }, { "eq4_q", 1.1f }, { "eq4_dyn", -2.0f }, { "eq4_thresh", -20.0f },
                  { "eq5_en", 1.0f }, { "eq5_shape", 3.0f }, { "eq5_slope", 1.0f }, { "eq5_freq", 11000.0f }, { "eq5_gain", 2.5f }, { "eq5_q", 0.7f }, { "eq5_dyn", 0.0f }, { "eq5_thresh", -22.0f }
              } },
            { "Dynamic Sibilance Tamer",
              {
                  { "eq_bypass", 0.0f },
                  { "eq0_en", 1.0f }, { "eq0_shape", 0.0f }, { "eq0_slope", 1.0f }, { "eq0_freq", 95.0f }, { "eq0_gain", 0.0f }, { "eq0_q", 0.71f }, { "eq0_dyn", 0.0f }, { "eq0_thresh", -22.0f },
                  { "eq1_en", 1.0f }, { "eq1_shape", 2.0f }, { "eq1_slope", 1.0f }, { "eq1_freq", 260.0f }, { "eq1_gain", -2.0f }, { "eq1_q", 1.4f }, { "eq1_dyn", -1.0f }, { "eq1_thresh", -24.0f },
                  { "eq2_en", 0.0f }, { "eq2_shape", 2.0f }, { "eq2_slope", 1.0f }, { "eq2_freq", 500.0f }, { "eq2_gain", 0.0f }, { "eq2_q", 2.0f }, { "eq2_dyn", 0.0f }, { "eq2_thresh", -22.0f },
                  { "eq3_en", 0.0f }, { "eq3_shape", 2.0f }, { "eq3_slope", 1.0f }, { "eq3_freq", 950.0f }, { "eq3_gain", 0.0f }, { "eq3_q", 1.5f }, { "eq3_dyn", 0.0f }, { "eq3_thresh", -22.0f },
                  { "eq4_en", 1.0f }, { "eq4_shape", 2.0f }, { "eq4_slope", 1.0f }, { "eq4_freq", 4300.0f }, { "eq4_gain", 0.0f }, { "eq4_q", 1.4f }, { "eq4_dyn", -4.0f }, { "eq4_thresh", -26.0f },
                  { "eq5_en", 1.0f }, { "eq5_shape", 3.0f }, { "eq5_slope", 1.0f }, { "eq5_freq", 9500.0f }, { "eq5_gain", 0.0f }, { "eq5_q", 0.7f }, { "eq5_dyn", -3.0f }, { "eq5_thresh", -26.0f }
              } },
            { "Flat / Neutral EQ",
              {
                  { "eq_bypass", 0.0f },
                  { "eq0_en", 0.0f }, { "eq0_shape", 0.0f }, { "eq0_slope", 1.0f }, { "eq0_freq", 90.0f }, { "eq0_gain", 0.0f }, { "eq0_q", 0.71f }, { "eq0_dyn", 0.0f }, { "eq0_thresh", -22.0f },
                  { "eq1_en", 0.0f }, { "eq1_shape", 2.0f }, { "eq1_slope", 1.0f }, { "eq1_freq", 245.0f }, { "eq1_gain", 0.0f }, { "eq1_q", 1.4f }, { "eq1_dyn", 0.0f }, { "eq1_thresh", -22.0f },
                  { "eq2_en", 0.0f }, { "eq2_shape", 2.0f }, { "eq2_slope", 1.0f }, { "eq2_freq", 500.0f }, { "eq2_gain", 0.0f }, { "eq2_q", 2.0f }, { "eq2_dyn", 0.0f }, { "eq2_thresh", -22.0f },
                  { "eq3_en", 0.0f }, { "eq3_shape", 2.0f }, { "eq3_slope", 1.0f }, { "eq3_freq", 950.0f }, { "eq3_gain", 0.0f }, { "eq3_q", 1.5f }, { "eq3_dyn", 0.0f }, { "eq3_thresh", -22.0f },
                  { "eq4_en", 0.0f }, { "eq4_shape", 2.0f }, { "eq4_slope", 1.0f }, { "eq4_freq", 3800.0f }, { "eq4_gain", 0.0f }, { "eq4_q", 1.2f }, { "eq4_dyn", 0.0f }, { "eq4_thresh", -22.0f },
                  { "eq5_en", 0.0f }, { "eq5_shape", 3.0f }, { "eq5_slope", 1.0f }, { "eq5_freq", 11000.0f }, { "eq5_gain", 0.0f }, { "eq5_q", 0.7f }, { "eq5_dyn", 0.0f }, { "eq5_thresh", -22.0f }
              } }
        }
    },
    {
        "ds1",
        {
            { "Gentle Pre-Comp Tame",
              { { "ds1_bypass", 0.0f }, { "ds1_listen", 0.0f }, { "ds1_freq", 6800.0f }, { "ds1_thresh", -26.0f }, { "ds1_range", 2.5f } } },
            { "Tight Sibilance",
              { { "ds1_bypass", 0.0f }, { "ds1_listen", 0.0f }, { "ds1_freq", 7400.0f }, { "ds1_thresh", -30.0f }, { "ds1_range", 4.5f } } },
            { "Broadcast / Voiceover",
              { { "ds1_bypass", 0.0f }, { "ds1_listen", 0.0f }, { "ds1_freq", 5900.0f }, { "ds1_thresh", -34.0f }, { "ds1_range", 3.0f } } }
        }
    },
    {
        "pre",
        {
            { "Clean Warm (Brit-73)",
              { { "pre_bypass", 0.0f }, { "pre_model", 0.0f }, { "pre_drive", 4.0f }, { "pre_tone", 0.20f }, { "pre_trim", 0.0f } } },
            { "Vocal Drive (610 Tube)",
              { { "pre_bypass", 0.0f }, { "pre_model", 1.0f }, { "pre_drive", 8.0f }, { "pre_tone", -0.10f }, { "pre_trim", -1.0f } } },
            { "Gravel (512 Discrete)",
              { { "pre_bypass", 0.0f }, { "pre_model", 3.0f }, { "pre_drive", 10.0f }, { "pre_tone", 0.35f }, { "pre_trim", -2.0f } } }
        }
    },
    {
        "fet",
        {
            { "FET-76 Black Vocal 4:1",
              { { "fet_bypass", 0.0f }, { "fet_rev", 0.0f }, { "fet_ratio", 0.0f }, { "fet_input", 21.5f }, { "fet_output", 20.5f }, { "fet_attack", 4.4f }, { "fet_release", 6.6f }, { "fet_schpf", 1.0f }, { "fet_char", 0.0f }, { "fet_mod", 0.0f }, { "fet_mix", 100.0f } } },
            { "Blue Stripe Bite",
              { { "fet_bypass", 0.0f }, { "fet_rev", 1.0f }, { "fet_ratio", 1.0f }, { "fet_input", 23.0f }, { "fet_output", 19.0f }, { "fet_attack", 4.0f }, { "fet_release", 6.4f }, { "fet_schpf", 1.0f }, { "fet_char", 1.0f }, { "fet_mod", 0.0f }, { "fet_mix", 100.0f } } },
            { "Stress-8 NUKE Parallel",
              { { "fet_bypass", 0.0f }, { "fet_rev", 4.0f }, { "fet_ratio", 4.0f }, { "fet_input", 24.5f }, { "fet_output", 20.0f }, { "fet_attack", 3.6f }, { "fet_release", 6.2f }, { "fet_schpf", 3.0f }, { "fet_char", 2.0f }, { "fet_mod", 1.0f }, { "fet_mix", 45.0f } } },
            { "Class-A FET III Silk",
              { { "fet_bypass", 0.0f }, { "fet_rev", 5.0f }, { "fet_ratio", 1.0f }, { "fet_input", 21.5f }, { "fet_output", 21.0f }, { "fet_attack", 4.6f }, { "fet_release", 6.0f }, { "fet_schpf", 0.0f }, { "fet_char", 0.0f }, { "fet_mod", 1.0f }, { "fet_mix", 100.0f } } }
        }
    },
    {
        "slow",
        {
            { "Vari-660 Glue",
              { { "slow_bypass", 0.0f }, { "slow_model", 0.0f }, { "slow_in", 0.0f }, { "slow_pr", 4.8f }, { "slow_tc", 1.0f }, { "slow_knee", 0.42f }, { "slow_emph", 0.25f }, { "slow_makeup", 2.0f }, { "slow_mix", 100.0f }, { "slow_char", 0.0f }, { "slow_shape", 50.0f }, { "slow_stereo", 0.0f }, { "slow_opt_deep", 0.0f }, { "slow_opt_neg", 0.0f }, { "slow_opt_rel", 0.0f } } },
            { "Opto-2A Silver Pop",
              { { "slow_bypass", 0.0f }, { "slow_model", 2.0f }, { "slow_in", 0.0f }, { "slow_pr", 5.0f }, { "slow_tc", 1.0f }, { "slow_knee", 0.25f }, { "slow_emph", 0.25f }, { "slow_makeup", 2.4f }, { "slow_mix", 100.0f }, { "slow_char", 0.0f }, { "slow_shape", 50.0f }, { "slow_stereo", 0.0f }, { "slow_opt_deep", 0.0f }, { "slow_opt_neg", 0.0f }, { "slow_opt_rel", 0.0f } } },
            { "CL-1B Smooth Level",
              { { "slow_bypass", 0.0f }, { "slow_model", 5.0f }, { "slow_in", 1.0f }, { "slow_pr", 5.2f }, { "slow_tc", 2.0f }, { "slow_knee", 0.35f }, { "slow_emph", 0.25f }, { "slow_makeup", 2.6f }, { "slow_mix", 100.0f }, { "slow_char", 0.0f }, { "slow_shape", 50.0f }, { "slow_stereo", 0.0f }, { "slow_opt_deep", 0.0f }, { "slow_opt_neg", 0.0f }, { "slow_opt_rel", 0.0f } } },
            { "Molotok-M Attitude",
              { { "slow_bypass", 0.0f }, { "slow_model", 10.0f }, { "slow_in", 2.0f }, { "slow_pr", 5.6f }, { "slow_tc", 1.0f }, { "slow_knee", 0.55f }, { "slow_emph", 0.30f }, { "slow_makeup", 3.0f }, { "slow_mix", 100.0f }, { "slow_char", 1.0f }, { "slow_shape", 45.0f }, { "slow_stereo", 2.0f }, { "slow_opt_deep", 1.0f }, { "slow_opt_neg", 0.0f }, { "slow_opt_rel", 0.0f } } }
        }
    },
    {
        "mb",
        {
            { "Vocal Tonal Balance",
              {
                  { "mb_bypass", 0.0f }, { "mb_delta", 0.0f }, { "mb_ott", 0.0f }, { "mb_depth", 50.0f }, { "mb_time", 100.0f },
                  { "mb_link", 85.0f }, { "mb_automk", 1.0f }, { "mb_out", 0.0f }, { "mb_mix", 100.0f },
                  { "mb_x0", 145.0f }, { "mb_x1", 950.0f }, { "mb_x2", 5200.0f },
                  { "mb0_en", 1.0f }, { "mb0_solo", 0.0f }, { "mb0_thresh", -23.0f }, { "mb0_ratio", 3.0f }, { "mb0_range", 7.5f }, { "mb0_up", 10.0f }, { "mb0_att", 14.0f }, { "mb0_rel", 160.0f }, { "mb0_gain", 0.0f },
                  { "mb1_en", 1.0f }, { "mb1_solo", 0.0f }, { "mb1_thresh", -24.0f }, { "mb1_ratio", 3.5f }, { "mb1_range", 8.5f }, { "mb1_up", 5.0f }, { "mb1_att", 10.0f }, { "mb1_rel", 130.0f }, { "mb1_gain", 0.0f },
                  { "mb2_en", 1.0f }, { "mb2_solo", 0.0f }, { "mb2_thresh", -22.0f }, { "mb2_ratio", 2.8f }, { "mb2_range", 6.5f }, { "mb2_up", 15.0f }, { "mb2_att", 6.0f }, { "mb2_rel", 95.0f }, { "mb2_gain", 0.0f },
                  { "mb3_en", 1.0f }, { "mb3_solo", 0.0f }, { "mb3_thresh", -25.0f }, { "mb3_ratio", 3.6f }, { "mb3_range", 7.5f }, { "mb3_up", 20.0f }, { "mb3_att", 3.0f }, { "mb3_rel", 70.0f }, { "mb3_gain", 0.0f }
              } },
            { "OTT Pop Sheen (28%)",
              {
                  { "mb_bypass", 0.0f }, { "mb_delta", 0.0f }, { "mb_ott", 1.0f }, { "mb_depth", 28.0f }, { "mb_time", 105.0f },
                  { "mb_link", 85.0f }, { "mb_automk", 1.0f }, { "mb_out", 0.0f }, { "mb_mix", 100.0f },
                  { "mb_x0", 120.0f }, { "mb_x1", 1200.0f }, { "mb_x2", 5800.0f },
                  { "mb0_en", 1.0f }, { "mb0_solo", 0.0f }, { "mb0_thresh", -23.0f }, { "mb0_ratio", 2.8f }, { "mb0_range", 7.0f }, { "mb0_up", 55.0f }, { "mb0_att", 14.0f }, { "mb0_rel", 160.0f }, { "mb0_gain", 0.0f },
                  { "mb1_en", 1.0f }, { "mb1_solo", 0.0f }, { "mb1_thresh", -24.0f }, { "mb1_ratio", 3.2f }, { "mb1_range", 8.0f }, { "mb1_up", 40.0f }, { "mb1_att", 10.0f }, { "mb1_rel", 130.0f }, { "mb1_gain", 0.0f },
                  { "mb2_en", 1.0f }, { "mb2_solo", 0.0f }, { "mb2_thresh", -22.0f }, { "mb2_ratio", 2.8f }, { "mb2_range", 6.5f }, { "mb2_up", 60.0f }, { "mb2_att", 6.0f }, { "mb2_rel", 95.0f }, { "mb2_gain", 0.0f },
                  { "mb3_en", 1.0f }, { "mb3_solo", 0.0f }, { "mb3_thresh", -25.0f }, { "mb3_ratio", 3.5f }, { "mb3_range", 7.5f }, { "mb3_up", 65.0f }, { "mb3_att", 3.0f }, { "mb3_rel", 70.0f }, { "mb3_gain", 0.0f }
              } },
            { "Broadcast Voice Stability",
              {
                  { "mb_bypass", 0.0f }, { "mb_delta", 0.0f }, { "mb_ott", 0.0f }, { "mb_depth", 42.0f }, { "mb_time", 118.0f },
                  { "mb_link", 85.0f }, { "mb_automk", 1.0f }, { "mb_out", 0.0f }, { "mb_mix", 100.0f },
                  { "mb_x0", 130.0f }, { "mb_x1", 900.0f }, { "mb_x2", 4800.0f },
                  { "mb0_en", 1.0f }, { "mb0_solo", 0.0f }, { "mb0_thresh", -22.0f }, { "mb0_ratio", 2.5f }, { "mb0_range", 6.0f }, { "mb0_up", 0.0f }, { "mb0_att", 16.0f }, { "mb0_rel", 180.0f }, { "mb0_gain", 0.0f },
                  { "mb1_en", 1.0f }, { "mb1_solo", 0.0f }, { "mb1_thresh", -23.0f }, { "mb1_ratio", 2.8f }, { "mb1_range", 6.0f }, { "mb1_up", 4.0f }, { "mb1_att", 12.0f }, { "mb1_rel", 150.0f }, { "mb1_gain", 0.0f },
                  { "mb2_en", 1.0f }, { "mb2_solo", 0.0f }, { "mb2_thresh", -21.0f }, { "mb2_ratio", 2.4f }, { "mb2_range", 5.0f }, { "mb2_up", 6.0f }, { "mb2_att", 8.0f }, { "mb2_rel", 110.0f }, { "mb2_gain", 0.0f },
                  { "mb3_en", 1.0f }, { "mb3_solo", 0.0f }, { "mb3_thresh", -22.0f }, { "mb3_ratio", 2.5f }, { "mb3_range", 5.0f }, { "mb3_up", 3.0f }, { "mb3_att", 4.0f }, { "mb3_rel", 80.0f }, { "mb3_gain", 0.0f }
              } }
        }
    },
    {
        "ds2",
        {
            { "Focused Bell 7.6k",
              { { "ds2_bypass", 0.0f }, { "ds2_listen", 0.0f }, { "ds2_shape", 0.0f }, { "ds2_freq", 7600.0f }, { "ds2_thresh", -22.0f }, { "ds2_range", 4.0f } } },
            { "Smooth Shelf Air Tamer",
              { { "ds2_bypass", 0.0f }, { "ds2_listen", 0.0f }, { "ds2_shape", 1.0f }, { "ds2_freq", 8200.0f }, { "ds2_thresh", -25.0f }, { "ds2_range", 5.5f } } },
            { "Body-Safe 6.2k",
              { { "ds2_bypass", 0.0f }, { "ds2_listen", 0.0f }, { "ds2_shape", 0.0f }, { "ds2_freq", 6200.0f }, { "ds2_thresh", -20.0f }, { "ds2_range", 3.0f } } }
        }
    },
    {
        "air",
        {
            { "Silk Air 8.5k",
              { { "air_bypass", 0.0f }, { "air_amt", 30.0f }, { "air_freq", 8500.0f } } },
            { "Sparkle 11k",
              { { "air_bypass", 0.0f }, { "air_amt", 45.0f }, { "air_freq", 11000.0f } } },
            { "Warm Top 6.5k",
              { { "air_bypass", 0.0f }, { "air_amt", 18.0f }, { "air_freq", 6500.0f } } }
        }
    },
    {
        "dbl",
        {
            { "Natural Double",
              { { "dbl_bypass", 0.0f }, { "dbl_send", 16.0f }, { "dbl_detune", 42.0f }, { "dbl_delay", 14.0f }, { "dbl_width", 90.0f } } },
            { "Wide Stack",
              { { "dbl_bypass", 0.0f }, { "dbl_send", 28.0f }, { "dbl_detune", 55.0f }, { "dbl_delay", 21.0f }, { "dbl_width", 100.0f } } },
            { "Tight Slap",
              { { "dbl_bypass", 0.0f }, { "dbl_send", 10.0f }, { "dbl_detune", 25.0f }, { "dbl_delay", 8.0f }, { "dbl_width", 60.0f } } }
        }
    },
    {
        "chr",
        {
            { "BBD-60 Lush",
              { { "chr_bypass", 0.0f }, { "chr_mode", 0.0f }, { "chr_send", 16.0f }, { "chr_rate", 0.45f }, { "chr_depth", 50.0f }, { "chr_warmth", 60.0f }, { "chr_width", 100.0f } } },
            { "Dim-D Widener",
              { { "chr_bypass", 0.0f }, { "chr_mode", 1.0f }, { "chr_send", 12.0f }, { "chr_rate", 0.55f }, { "chr_depth", 45.0f }, { "chr_warmth", 45.0f }, { "chr_width", 100.0f } } },
            { "Analog CE Lush",
              { { "chr_bypass", 0.0f }, { "chr_mode", 2.0f }, { "chr_send", 18.0f }, { "chr_rate", 0.80f }, { "chr_depth", 55.0f }, { "chr_warmth", 50.0f }, { "chr_width", 100.0f } } },
            { "Tri-Chorus Ensemble",
              { { "chr_bypass", 0.0f }, { "chr_mode", 3.0f }, { "chr_send", 22.0f }, { "chr_rate", 0.35f }, { "chr_depth", 65.0f }, { "chr_warmth", 40.0f }, { "chr_width", 100.0f } } }
        }
    },
    {
        "dly",
        {
            { "1/4 Ducking Echo",
              { { "dly_bypass", 0.0f }, { "dly_mode", 1.0f }, { "dly_sync", 1.0f }, { "dly_div", 4.0f }, { "dly_time", 280.0f }, { "dly_fb", 30.0f }, { "dly_hcut", 4200.0f }, { "dly_duck", 60.0f }, { "dly_send", 14.0f } } },
            { "Ping-Pong 1/8 Dotted",
              { { "dly_bypass", 0.0f }, { "dly_mode", 1.0f }, { "dly_sync", 1.0f }, { "dly_div", 1.0f }, { "dly_time", 280.0f }, { "dly_fb", 38.0f }, { "dly_hcut", 4200.0f }, { "dly_duck", 68.0f }, { "dly_send", 16.0f } } },
            { "Slapback 115 ms",
              { { "dly_bypass", 0.0f }, { "dly_mode", 2.0f }, { "dly_sync", 0.0f }, { "dly_div", 2.0f }, { "dly_time", 115.0f }, { "dly_fb", 12.0f }, { "dly_hcut", 4800.0f }, { "dly_duck", 40.0f }, { "dly_send", 12.0f } } }
        }
    },
    {
        "rev",
        {
            { "Gold Studio Plate",
              { { "rev_bypass", 0.0f }, { "rev_type", 0.0f }, { "rev_pre", 22.0f }, { "rev_decay", 42.0f }, { "rev_damp", 38.0f }, { "rev_duck", 55.0f }, { "rev_send", 15.0f } } },
            { "80s Gated Reverb",
              { { "rev_bypass", 0.0f }, { "rev_type", 1.0f }, { "rev_pre", 12.0f }, { "rev_decay", 52.0f }, { "rev_damp", 45.0f }, { "rev_duck", 35.0f }, { "rev_send", 22.0f } } },
            { "Vocal Chamber",
              { { "rev_bypass", 0.0f }, { "rev_type", 2.0f }, { "rev_pre", 30.0f }, { "rev_decay", 58.0f }, { "rev_damp", 30.0f }, { "rev_duck", 60.0f }, { "rev_send", 18.0f } } }
        }
    },
    {
        "hall",
        {
            { "Concert Vocal Hall",
              { { "hall_bypass", 0.0f }, { "hall_type", 0.0f }, { "hall_pre", 38.0f }, { "hall_size", 60.0f }, { "hall_lcut", 260.0f }, { "hall_duck", 65.0f }, { "hall_send", 11.0f } } },
            { "Octave Shimmer Hall",
              { { "hall_bypass", 0.0f }, { "hall_type", 1.0f }, { "hall_pre", 44.0f }, { "hall_size", 74.0f }, { "hall_lcut", 220.0f }, { "hall_duck", 70.0f }, { "hall_send", 18.0f } } }
        }
    }
};

static const ModulePresetBank* findModulePresetBank(const juce::String& moduleId) noexcept
{
    for (const auto& bank : kModulePresetBanks)
        if (moduleId == bank.id)
            return &bank;
    return nullptr;
}

} // namespace

ApexVocalSuiteProcessor::ApexVocalSuiteProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "APEX_SUITE_PARAMS", createParameterLayout())
{
    cacheParameterPointers();
    lastInputGainDb.store(cp.inGain->load(std::memory_order_relaxed), std::memory_order_relaxed);
    apvts.addParameterListener("in_gain", this);
    abSnapshots[0] = apvts.copyState();
    abSnapshots[1] = apvts.copyState();
    abInitialized = true;
}

ApexVocalSuiteProcessor::~ApexVocalSuiteProcessor()
{
    cancelPendingUpdate();
    apvts.removeParameterListener("in_gain", this);
}

void ApexVocalSuiteProcessor::cacheParameterPointers()
{
    auto get = [this](const juce::String& id) { return apvts.getRawParameterValue(id); };

    cp.inGain = get("in_gain"); cp.outGain = get("out_gain"); cp.ioLink = get("io_link");
    cp.oversampling = get("oversampling"); cp.globalMix = get("global_mix"); cp.globalBypass = get("global_bypass");

    cp.macCleanup = get("mac_cleanup"); cp.macWarmth = get("mac_warmth"); cp.macComp = get("mac_comp");
    cp.macAir = get("mac_air"); cp.macWidth = get("mac_width"); cp.macSpace = get("mac_space");

    cp.gateBypass = get("gate_bypass"); cp.gateThresh = get("gate_thresh"); cp.gateRange = get("gate_range");
    cp.gateAtt = get("gate_att"); cp.gateHold = get("gate_hold"); cp.gateRel = get("gate_rel");

    cp.eqBypass = get("eq_bypass");
    for (int b = 0; b < 6; ++b)
    {
        const juce::String pre = "eq" + juce::String(b) + "_";
        auto& e = cp.eq[static_cast<size_t>(b)];
        e.en = get(pre + "en"); e.shape = get(pre + "shape"); e.slope = get(pre + "slope");
        e.freq = get(pre + "freq"); e.gain = get(pre + "gain"); e.q = get(pre + "q");
        e.dyn = get(pre + "dyn"); e.thresh = get(pre + "thresh");
    }

    cp.preBypass = get("pre_bypass"); cp.preModel = get("pre_model"); cp.preDrive = get("pre_drive");
    cp.preTone = get("pre_tone"); cp.preTrim = get("pre_trim");

    cp.ds1Bypass = get("ds1_bypass"); cp.ds1Freq = get("ds1_freq"); cp.ds1Thresh = get("ds1_thresh");
    cp.ds1Range = get("ds1_range"); cp.ds1Listen = get("ds1_listen");

    cp.fetBypass = get("fet_bypass"); cp.fetRev = get("fet_rev"); cp.fetRatio = get("fet_ratio");
    cp.fetInput = get("fet_input"); cp.fetOutput = get("fet_output"); cp.fetAttack = get("fet_attack");
    cp.fetRelease = get("fet_release"); cp.fetScHpf = get("fet_schpf"); cp.fetChar = get("fet_char");
    cp.fetMod = get("fet_mod"); cp.fetMix = get("fet_mix");

    cp.slowBypass = get("slow_bypass"); cp.slowModel = get("slow_model"); cp.slowIn = get("slow_in");
    cp.slowPr = get("slow_pr"); cp.slowTc = get("slow_tc"); cp.slowKnee = get("slow_knee");
    cp.slowEmph = get("slow_emph"); cp.slowMakeup = get("slow_makeup"); cp.slowMix = get("slow_mix");
    cp.slowChar = get("slow_char"); cp.slowShape = get("slow_shape"); cp.slowStereo = get("slow_stereo");
    cp.slowOptDeep = get("slow_opt_deep"); cp.slowOptNeg = get("slow_opt_neg"); cp.slowOptRel = get("slow_opt_rel");

    cp.mbBypass = get("mb_bypass"); cp.mbOtt = get("mb_ott"); cp.mbDepth = get("mb_depth");
    cp.mbTime = get("mb_time"); cp.mbLink = get("mb_link"); cp.mbAutoMk = get("mb_automk");
    cp.mbDelta = get("mb_delta"); cp.mbOut = get("mb_out"); cp.mbMix = get("mb_mix");
    cp.mbXover[0] = get("mb_x0"); cp.mbXover[1] = get("mb_x1"); cp.mbXover[2] = get("mb_x2");
    for (int b = 0; b < 4; ++b)
    {
        const juce::String pre = "mb" + juce::String(b) + "_";
        auto& m = cp.mb[static_cast<size_t>(b)];
        m.en = get(pre + "en"); m.solo = get(pre + "solo"); m.thresh = get(pre + "thresh");
        m.ratio = get(pre + "ratio"); m.range = get(pre + "range"); m.up = get(pre + "up");
        m.att = get(pre + "att"); m.rel = get(pre + "rel"); m.gain = get(pre + "gain");
    }

    cp.meqBypass = get("meq_bypass"); cp.meqLpFreq = get("meq_lp_freq"); cp.meqLpGain = get("meq_lp_gain");
    cp.meqDipFreq = get("meq_dip_freq"); cp.meqDipGain = get("meq_dip_gain"); cp.meqHpFreq = get("meq_hp_freq"); cp.meqHpGain = get("meq_hp_gain");

    cp.eqpBypass = get("eqp_bypass"); cp.eqpLfFreq = get("eqp_lf_freq"); cp.eqpLfBoost = get("eqp_lf_boost");
    cp.eqpLfAtten = get("eqp_lf_atten"); cp.eqpHfFreq = get("eqp_hf_freq"); cp.eqpHfBoost = get("eqp_hf_boost");
    cp.eqpHfBw = get("eqp_hf_bw"); cp.eqpHaFreq = get("eqp_ha_freq"); cp.eqpHaAtten = get("eqp_ha_atten");

    cp.ds2Bypass = get("ds2_bypass"); cp.ds2Shape = get("ds2_shape"); cp.ds2Freq = get("ds2_freq");
    cp.ds2Thresh = get("ds2_thresh"); cp.ds2Range = get("ds2_range"); cp.ds2Listen = get("ds2_listen");

    cp.dblBypass = get("dbl_bypass"); cp.dblSend = get("dbl_send"); cp.dblDetune = get("dbl_detune");
    cp.dblDelay = get("dbl_delay"); cp.dblWidth = get("dbl_width");

    cp.chrBypass = get("chr_bypass"); cp.chrMode = get("chr_mode"); cp.chrSend = get("chr_send");
    cp.chrRate = get("chr_rate"); cp.chrDepth = get("chr_depth"); cp.chrWarmth = get("chr_warmth"); cp.chrWidth = get("chr_width");

    cp.dlyBypass = get("dly_bypass"); cp.dlyMode = get("dly_mode"); cp.dlySync = get("dly_sync");
    cp.dlyDiv = get("dly_div"); cp.dlyTime = get("dly_time"); cp.dlyFb = get("dly_fb");
    cp.dlyHcut = get("dly_hcut"); cp.dlyDuck = get("dly_duck"); cp.dlySend = get("dly_send");

    cp.revBypass = get("rev_bypass"); cp.revType = get("rev_type"); cp.revPre = get("rev_pre");
    cp.revDecay = get("rev_decay"); cp.revDamp = get("rev_damp"); cp.revDuck = get("rev_duck"); cp.revSend = get("rev_send");

    cp.hallBypass = get("hall_bypass"); cp.hallType = get("hall_type"); cp.hallPre = get("hall_pre");
    cp.hallSize = get("hall_size"); cp.hallLcut = get("hall_lcut"); cp.hallDuck = get("hall_duck"); cp.hallSend = get("hall_send");

    cp.airBypass = get("air_bypass"); cp.airAmt = get("air_amt"); cp.airFreq = get("air_freq");
    cp.limBypass = get("lim_bypass"); cp.limDrive = get("lim_drive"); cp.limClip = get("lim_clip"); cp.limCeil = get("lim_ceil");

    pitchCp.cacheFrom(apvts);
}

juce::AudioProcessorValueTreeState::ParameterLayout ApexVocalSuiteProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto linR  = [](float a, float b, float s = 0.1f) { return juce::NormalisableRange<float>(a, b, s); };
    auto freqR = [](float a, float b) { return juce::NormalisableRange<float>(a, b, 1.0f, 0.32f); };

    auto dbAttr  = []() { return juce::AudioParameterFloatAttributes().withLabel("dB"); };
    auto pctAttr = []() { return juce::AudioParameterFloatAttributes().withLabel("%"); };
    auto msAttr  = []() { return juce::AudioParameterFloatAttributes().withLabel("ms"); };
    auto hzAttr  = []() {
        return juce::AudioParameterFloatAttributes()
            .withLabel("Hz")
            .withStringFromValueFunction([](float v, int) {
                return (v >= 1000.0f) ? (juce::String(v * 0.001f, 2) + " kHz")
                                      : (juce::String(static_cast<int>(std::round(v))) + " Hz");
            });
    };
    auto ratAttr = []() {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int) { return juce::String(v, 1) + ":1"; });
    };

    // ==================== GLOBAL & 6 SUPER MACROS ====================
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"in_gain",1}, "Input Gain", linR(-24.f, 24.f), 0.f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"out_gain",1}, "Output Gain", linR(-24.f, 24.f), 0.f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"io_link",1}, "I/O Auto-Link", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"oversampling",1}, "Oversampling",
        juce::StringArray{ "1x (Zero Latency)", "2x Oversampling", "4x Oversampling" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"global_mix",1}, "Global Dry/Wet", linR(0.f, 100.f, 0.5f), 100.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"global_bypass",1}, "Global Bypass", false));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_cleanup",1}, "Macro: Cleanup", linR(0.f, 100.f, 0.5f), 50.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_warmth",1},  "Macro: Warmth",  linR(0.f, 100.f, 0.5f), 50.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_comp",1},    "Macro: Comp Glue",linR(0.f, 100.f, 0.5f), 50.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_air",1},     "Macro: Silk Air", linR(0.f, 100.f, 0.5f), 50.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_width",1},   "Macro: Chorus/Width", linR(0.f, 100.f, 0.5f), 50.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mac_space",1},   "Macro: Ducking Space", linR(0.f, 100.f, 0.5f), 50.f, pctAttr()));

    // ==================== 0. VOXCRAFT PITCH PRO (TAB 1, DEFAULT BYPASSED FOR ZERO-LATENCY) ====================
    pitchdsp::addPitchProParameters(p, true);

    // ==================== 1. VOCAL NOISE GATE ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"gate_bypass",1}, "Gate Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_thresh",1}, "Gate Threshold", linR(-72.f, -15.f), -46.f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_range",1},  "Gate Floor Range", linR(0.f, 60.f), 24.f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_att",1},    "Gate Attack", linR(0.2f, 25.f, 0.1f), 1.5f, msAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_hold",1},   "Gate Hold", linR(5.f, 300.f, 1.f), 45.f, msAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"gate_rel",1},    "Gate Release", linR(20.f, 600.f, 1.f), 140.f, msAttr()));

    // ==================== 2. SURGICAL DYN-EQ 6 ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"eq_bypass",1}, "Dyn-EQ Bypass", false));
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
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "freq", 1}, lbl + "Freq", freqR(20.f, 20000.f), kDefFreqs[b], hzAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "gain", 1}, lbl + "Gain", linR(-18.f, 18.f), kDefGains[b], dbAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "q", 1},    lbl + "Q", juce::NormalisableRange<float>(0.25f, 10.f, 0.01f, 0.5f), kDefQs[b]));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "dyn", 1},  lbl + "Dyn Range", linR(-15.f, 15.f), kDefDyns[b], dbAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "thresh", 1}, lbl + "Dyn Thresh", linR(-48.f, 0.f), -22.f, dbAttr()));
    }

    // ==================== 3. 4-MODEL VOCAL PREAMP ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"pre_bypass",1}, "Preamp Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"pre_model",1}, "Preamp Circuit",
        juce::StringArray{ "Brit-73 Class-A Iron", "Velvet-610 Tube", "German V76 Tube", "Console 512 Discrete" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pre_drive",1}, "Preamp Drive", linR(0.f, 24.f), 5.5f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pre_tone",1},  "Preamp Tone", linR(-1.f, 1.f, 0.01f), 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pre_trim",1},  "Preamp Trim", linR(-12.f, 12.f), 0.f, dbAttr()));

    // ==================== 4. PRE DE-ESSER ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ds1_bypass",1}, "Pre DS Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds1_freq",1},   "Pre DS Freq", freqR(4000.f, 11000.f), 6700.f, hzAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds1_thresh",1}, "Pre DS Thresh", linR(-48.f, 0.f), -23.f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds1_range",1},  "Pre DS Amount", linR(0.f, 10.f), 3.5f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ds1_listen",1},  "Pre DS S-Listen", false));

    // ==================== 5A. 6-MODEL FAST FET COMPRESSOR (SLOT A) ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"fet_bypass",1}, "FET Comp Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"fet_rev",1}, "FET Hardware Model",
        juce::StringArray{
            "FET-76 Black (LN)",
            "FET-76 Blue Stripe",
            "FET-76 Anniversary (AE)",
            "Violet FET-77",
            "Stress-8 Lab",
            "Class-A FET III"
        }, 0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"fet_ratio",1}, "FET Ratio",
        juce::StringArray{ "4:1", "8:1", "12:1", "20:1", "ALL / NUKE" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_input",1},   "FET Input", linR(0.f, 48.f), 21.5f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_output",1},  "FET Output", linR(0.f, 48.f), 20.5f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_attack",1},  "FET Attack", linR(1.f, 7.f, 0.05f), 4.4f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_release",1}, "FET Release", linR(1.f, 7.f, 0.05f), 6.6f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"fet_schpf",1},  "FET Detector Filter",
        juce::StringArray{ "Off", "90 Hz HPF", "150 Hz HPF", "6 kHz Band Emph" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"fet_char",1},   "FET Distortion Mode",
        juce::StringArray{ "Clean", "Dist 2 (Tube 2nd)", "Dist 3 (Tape 3rd)" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"fet_mod",1},      "FET Special Mod", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"fet_mix",1},     "FET Mix", linR(0.f, 100.f, 0.5f), 100.f, pctAttr()));

    // ==================== 5B. 11-MODEL CHARACTER / GLUE LEVELER (SLOT B) ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"slow_bypass",1}, "Character Comp Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"slow_model",1}, "Character Comp Hardware",
        juce::StringArray{
            "Vari-660 Tube (Vari-Mu)",
            "Opto-2A Classic (Tube)",
            "Opto-2A Silver (Fast Pop)",
            "Opto-2A Gray (Velvet R&B)",
            "Opto-3A Solid (Autoformer)",
            "Nordic CL-1B (Smooth)",
            "Bronze TAN-VCA (SHMod)",
            "Duo-1A Micro (2-Knob)",
            "SLX-Opto Studio (Fat)",
            "Seeker-LA mkI (Feedback)",
            "Molotok-M (Sigma Hammer)"
        }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_in",1},     "Char Input / Drive", linR(-12.f, 24.f), 0.f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_pr",1},     "Peak Red / Thresh", linR(0.f, 10.f, 0.05f), 5.0f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"slow_tc",1},    "Time Constant / Speed",
        juce::StringArray{ "TC 1 / Fast", "TC 2 / Vocal Gold", "TC 3 / Smooth", "TC 4 / Ballad", "TC 5 / Dual Prog", "TC 6 / Auto" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_knee",1},   "Comp/Lim / Ratio", linR(0.f, 1.f, 0.01f), 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_emph",1},   "HF Emph / SC HPF", linR(0.f, 1.f, 0.01f), 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_makeup",1}, "Char Make-Up", linR(-12.f, 24.f), 2.4f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_mix",1},    "Char Comp Mix", linR(0.f, 100.f, 0.5f), 100.f, pctAttr()));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"slow_char",1},   "Char Color / Mojo",
        juce::StringArray{ "Clean / Flat", "Fat 1 / Tube / Grit", "Fat 2 / Iron / Crush" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"slow_shape",1},   "SHMod / Range / Knee", linR(0.f, 100.f, 0.5f), 50.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"slow_stereo",1}, "Char Stereo Mode",
        juce::StringArray{ "Stereo Linked", "Dual Mono", "Mid / Side" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"slow_opt_deep",1}, "Char Deep / Sigma / Auto", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"slow_opt_neg",1},  "Char Negative Curve", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"slow_opt_rel",1},  "Char Relaxed Mode", false));

    // ==================== 6. 4-BAND MULTIBAND COMPRESSOR + OTT ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"mb_bypass",1}, "Multiband Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"mb_ott",1},    "Multiband OTT Vocal Mode", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mb_depth",1}, "Multiband Depth", linR(0.f, 100.f, 0.5f), 45.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mb_time",1},  "Multiband Time Scale", linR(20.f, 250.f, 1.f), 100.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mb_link",1},  "Multiband Stereo Link", linR(0.f, 100.f, 1.f), 85.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"mb_automk",1}, "Multiband Auto Make-Up", true));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"mb_delta",1},  "Multiband Delta Listen", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mb_out",1},   "Multiband Output", linR(-12.f, 12.f), 0.f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mb_mix",1},   "Multiband Mix", linR(0.f, 100.f, 0.5f), 100.f, pctAttr()));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mb_x0",1}, "MB Crossover Low",  freqR(40.f, 600.f), 145.f, hzAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mb_x1",1}, "MB Crossover Mid",  freqR(200.f, 4500.f), 950.f, hzAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"mb_x2",1}, "MB Crossover High", freqR(1500.f, 16000.f), 5200.f, hzAttr()));

    static constexpr float kMbThr[4] = { -23.f, -24.f, -22.f, -25.f };
    static constexpr float kMbRat[4] = { 2.8f,  3.2f,  2.8f,  3.5f  };
    static constexpr float kMbRng[4] = { 7.0f,  8.0f,  6.5f,  7.5f  };
    static constexpr float kMbUp[4]  = { 10.f,  5.f,   15.f,  20.f  };
    static constexpr float kMbAtt[4] = { 14.f,  10.f,  6.f,   3.f   };
    static constexpr float kMbRel[4] = { 160.f, 130.f, 95.f,  70.f  };

    for (int b = 0; b < 4; ++b)
    {
        const juce::String pre = "mb" + juce::String(b) + "_";
        const juce::String lbl = "MB Band " + juce::String(b + 1) + " ";
        p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{pre + "en", 1},    lbl + "Enable", true));
        p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{pre + "solo", 1},  lbl + "Solo", false));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "thresh",1},lbl + "Thresh", linR(-54.f, 0.f), kMbThr[b], dbAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "ratio", 1},lbl + "Ratio", juce::NormalisableRange<float>(1.f, 20.f, 0.1f, 0.5f), kMbRat[b], ratAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "range", 1},lbl + "Range", linR(0.f, 24.f), kMbRng[b], dbAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "up", 1},   lbl + "Upward", linR(0.f, 100.f, 1.f), kMbUp[b], pctAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "att", 1},  lbl + "Attack", juce::NormalisableRange<float>(0.2f, 150.f, 0.1f, 0.4f), kMbAtt[b], msAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "rel", 1},  lbl + "Release", juce::NormalisableRange<float>(15.f, 1200.f, 1.f, 0.45f), kMbRel[b], msAttr()));
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pre + "gain", 1}, lbl + "Trim", linR(-12.f, 12.f), 0.f, dbAttr()));
    }

    // ==================== 7. PASSIVE MID-LC & TUBE PROGRAM EQs ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"meq_bypass",1}, "Mid-LC EQ Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"meq_lp_freq",1}, "Mid-LC Low Freq",
        juce::StringArray{ "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1000 Hz" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"meq_lp_gain",1}, "Mid-LC Low Peak", linR(0.f, 10.f), 1.0f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"meq_dip_freq",1}, "Mid-LC Dip Freq",
        juce::StringArray{ "200 Hz", "300 Hz", "500 Hz", "700 Hz", "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz", "7 kHz" }, 3));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"meq_dip_gain",1}, "Mid-LC Dip", linR(0.f, 10.f), 1.5f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"meq_hp_freq",1}, "Mid-LC High Freq",
        juce::StringArray{ "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"meq_hp_gain",1}, "Mid-LC High Peak", linR(0.f, 10.f), 2.0f));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"eqp_bypass",1}, "Program EQ Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"eqp_lf_freq",1}, "Program Low Freq",
        juce::StringArray{ "20 Hz", "30 Hz", "60 Hz", "100 Hz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_lf_boost",1}, "Program Low Boost", linR(0.f, 10.f), 1.8f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_lf_atten",1}, "Program Low Atten", linR(0.f, 10.f), 1.3f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"eqp_hf_freq",1}, "Program High Freq",
        juce::StringArray{ "3 kHz", "4 kHz", "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" }, 6));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_hf_boost",1}, "Program High Boost", linR(0.f, 10.f), 3.6f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_hf_bw",1},    "Program Bandwidth", linR(0.f, 10.f), 6.8f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"eqp_ha_freq",1}, "Program Atten Sel",
        juce::StringArray{ "5 kHz", "10 kHz", "20 kHz" }, 2));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqp_ha_atten",1}, "Program High Atten", linR(0.f, 10.f), 0.5f));

    // ==================== 8. FINAL POLISH DE-ESSER ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ds2_bypass",1}, "Final DS Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"ds2_shape",1}, "Final DS Shape",
        juce::StringArray{ "Focused Bell", "Smooth High-Shelf" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds2_freq",1},   "Final DS Freq", freqR(4000.f, 14000.f), 7600.f, hzAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds2_thresh",1}, "Final DS Thresh", linR(-48.f, 0.f), -21.f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"ds2_range",1},  "Final DS Range", linR(0.f, 14.f), 5.2f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ds2_listen",1},  "Final DS S-Listen", false));

    // ==================== 9. PARALLEL DOUBLER & 4-MODE CHORUS ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"dbl_bypass",1}, "Doubler Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dbl_send",1},   "Doubler Level", linR(0.f, 100.f, 0.5f), 16.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dbl_detune",1}, "Doubler Detune", linR(0.f, 100.f, 0.5f), 42.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dbl_delay",1},  "Doubler Haas ms", linR(5.f, 35.f, 0.5f), 14.f, msAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dbl_width",1},  "Doubler Width", linR(0.f, 100.f, 0.5f), 90.f, pctAttr()));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"chr_bypass",1}, "Chorus Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"chr_mode",1}, "Chorus Circuit",
        juce::StringArray{ "BBD-60 I+II", "Dim-D 320 Widener", "Analog CE Lush", "Tri-Chorus Ensemble" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_send",1},   "Chorus Level", linR(0.f, 100.f, 0.5f), 12.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_rate",1},   "Chorus Rate", linR(0.1f, 5.0f, 0.02f), 0.55f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_depth",1},  "Chorus Depth", linR(0.f, 100.f, 0.5f), 45.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_warmth",1}, "Chorus Warmth", linR(0.f, 100.f, 0.5f), 45.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"chr_width",1},  "Chorus Width", linR(0.f, 100.f, 0.5f), 100.f, pctAttr()));

    // ==================== 10. PARALLEL DUCKING DELAY, REVERB & HALL ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"dly_bypass",1}, "Delay Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"dly_mode",1}, "Delay Mode",
        juce::StringArray{ "Tape Echo", "Stereo Ping-Pong", "Vintage Slapback" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"dly_sync",1},   "Delay BPM Sync", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"dly_div",1},  "Delay Sync Note",
        juce::StringArray{ "1/16", "1/8 Dotted", "1/8", "1/4 Triplet", "1/4", "1/4 Dotted", "1/2" }, 4));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_time",1},  "Delay Free ms", linR(35.f, 1200.f, 1.f), 280.f, msAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_fb",1},    "Delay Feedback", linR(0.f, 88.f, 0.5f), 30.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_hcut",1},  "Delay High-Cut", freqR(1200.f, 14000.f), 4200.f, hzAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_duck",1},  "Delay Ducking", linR(0.f, 100.f, 0.5f), 60.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dly_send",1},  "Delay Send", linR(0.f, 100.f, 0.5f), 14.f, pctAttr()));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"rev_bypass",1}, "Reverb Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"rev_type",1}, "Reverb Mode",
        juce::StringArray{ "Gold Studio Plate", "80s Gated Reverb", "Vocal Chamber" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_pre",1},   "Reverb Pre-Delay", linR(0.f, 120.f, 1.f), 22.f, msAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_decay",1}, "Decay / Gate Hold", linR(10.f, 100.f, 0.5f), 42.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_damp",1},  "Reverb Damping", linR(0.f, 100.f, 0.5f), 38.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_duck",1},  "Reverb Ducking", linR(0.f, 100.f, 0.5f), 55.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"rev_send",1},  "Reverb Send", linR(0.f, 100.f, 0.5f), 15.f, pctAttr()));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"hall_bypass",1}, "Hall Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"hall_type",1}, "Hall Mode",
        juce::StringArray{ "Concert Vocal Hall", "Octave Shimmer Hall" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_pre",1},  "Hall Pre-Delay", linR(0.f, 150.f, 1.f), 38.f, msAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_size",1}, "Hall Size / Decay", linR(10.f, 100.f, 0.5f), 60.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_lcut",1}, "Hall Low-Cut", freqR(80.f, 600.f), 260.f, hzAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_duck",1}, "Hall Ducking", linR(0.f, 100.f, 0.5f), 65.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"hall_send",1}, "Hall Send", linR(0.f, 100.f, 0.5f), 11.f, pctAttr()));

    // ==================== 11. AIR-A EXCITER + FINAL LIMITER ====================
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"air_bypass",1}, "Air Exciter Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"air_amt",1},   "Air Shimmer", linR(0.f, 100.f, 0.5f), 28.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"air_freq",1},  "Air Band Freq", freqR(6000.f, 14000.f), 8500.f, hzAttr()));

    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"lim_bypass",1}, "Limiter Bypass", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"lim_drive",1}, "Limiter Gain", linR(0.f, 12.f, 0.1f), 1.2f, dbAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"lim_clip",1},  "Velvet Soft-Clip", linR(0.f, 100.f, 0.5f), 20.f, pctAttr()));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"lim_ceil",1},  "Output Ceiling", linR(-6.f, 0.f, 0.1f), -0.3f, dbAttr()));

    return { p.begin(), p.end() };
}

void ApexVocalSuiteProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == "in_gain")
    {
        const float prev = lastInputGainDb.exchange(newValue, std::memory_order_relaxed);
        const float deltaDb = newValue - prev;
        const bool linked = cp.ioLink->load(std::memory_order_relaxed) > 0.5f;
        if (linked && !isUpdatingLinkedGain.load(std::memory_order_relaxed) && std::abs(deltaDb) > 0.0001f)
        {
            // Lock-free atomic accumulation -> applied safely on Message Thread in handleAsyncUpdate()!
            float old = pendingLinkedOutDeltaDb.load(std::memory_order_relaxed);
            while (!pendingLinkedOutDeltaDb.compare_exchange_weak(old, old - deltaDb, std::memory_order_acq_rel)) {}
            triggerAsyncUpdate();
        }
    }
}

void ApexVocalSuiteProcessor::handleAsyncUpdate()
{
    // 1. Apply deferred I/O Auto-Link output compensation safely on the Message Thread
    const float delta = pendingLinkedOutDeltaDb.exchange(0.0f, std::memory_order_acq_rel);
    if (std::abs(delta) > 0.0001f)
    {
        isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
        if (auto* outParam = apvts.getParameter("out_gain"))
        {
            const float curOut = cp.outGain->load(std::memory_order_relaxed);
            outParam->beginChangeGesture();
            outParam->setValueNotifyingHost(outParam->convertTo0to1(std::clamp(curOut + delta, -24.f, 24.f)));
            outParam->endChangeGesture();
        }
        isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
    }

    // 2. Report updated oversampling/lookahead latency safely on the Message Thread
    const int lat = pendingLatencyReport.exchange(-1, std::memory_order_acq_rel);
    if (lat >= 0)
        setLatencySamples(lat);
}

void ApexVocalSuiteProcessor::pollAndApplyAutoAnalysis()
{
    apexdsp::AutoVocalAnalyzer::SuggestedSettings s;
    if (!autoAnalyzer.popCompletedSettings(s))
        return;

    if (!s.valid)
    {
        autoAnalyzeLastValid  = false;
        autoAnalyzeStatusText = "NO VOCAL DETECTED - SAFE SETTINGS KEPT";
        return;
    }

    autoAnalyzeLastValid  = true;
    autoAnalyzeStatusText = "CALIBRATED (" + juce::String(s.detectedRmsDb, 1) + " dBFS -> -18.5 dB)";

    undoManager.beginNewTransaction("Auto Vocal Analyze");
    auto setPlain = [this](const char* id, float val)
    {
        if (auto* param = apvts.getParameter(id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(val));
            param->endChangeGesture();
        }
    };

    isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
    setPlain("in_gain", s.inputGainDb);
    lastInputGainDb.store(s.inputGainDb, std::memory_order_relaxed);
    isUpdatingLinkedGain.store(false, std::memory_order_relaxed);

    setPlain("gate_thresh", s.gateThreshDb);
    setPlain("eq1_gain", s.mudCutDb);
    setPlain("eq2_dyn", s.boxDynRangeDb);
    setPlain("ds1_thresh", s.deEssThreshDb);
    setPlain("fet_input", s.fetInputDb);
    setPlain("slow_pr", s.slowPeakRed);
}

void ApexVocalSuiteProcessor::sanitizeLoadedParameters()
{
    for (auto* param : getParameters())
    {
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(param))
        {
            const auto& range = rp->getNormalisableRange();
            const float norm  = rp->getValue();
            if (!std::isfinite(norm) || norm < 0.0f || norm > 1.0f)
            {
                rp->setValueNotifyingHost(rp->getDefaultValue());
                continue;
            }
            const float plain = rp->convertFrom0to1(norm);
            const float legal = range.snapToLegalValue(std::clamp(plain, range.start, range.end));
            if (!std::isfinite(plain) || std::abs(legal - plain) > 1.0e-4f)
                rp->setValueNotifyingHost(rp->convertTo0to1(legal));
        }
    }
}

void ApexVocalSuiteProcessor::pollAndApplyMultibandLearn()
{
    std::array<float, 4> thr {};
    if (!multibandComp.popLearnedThresholds(thr))
        return;

    undoManager.beginNewTransaction("Multiband Auto Learn");
    for (int b = 0; b < 4; ++b)
    {
        const juce::String id = "mb" + juce::String(b) + "_thresh";
        if (auto* param = apvts.getParameter(id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(thr[static_cast<size_t>(b)]));
            param->endChangeGesture();
        }
    }
}

void ApexVocalSuiteProcessor::applyMultibandStylePreset(int styleIndex)
{
    activeMbStylePreset = styleIndex;
    undoManager.beginNewTransaction("Multiband Style Preset");
    auto setP = [this](const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(v));
            p->endChangeGesture();
        }
    };

    setP("mb_bypass", 0.0f);
    setP("mb_delta", 0.0f);
    for (int b = 0; b < 4; ++b)
    {
        setP("mb" + juce::String(b) + "_en", 1.0f);
        setP("mb" + juce::String(b) + "_solo", 0.0f);
        setP("mb" + juce::String(b) + "_gain", 0.0f);
    }

    switch (styleIndex)
    {
        case 0: // Vocal Tonal Balance
            setP("mb_ott", 0.0f); setP("mb_depth", 50.0f); setP("mb_time", 100.0f); setP("mb_automk", 1.0f);
            setP("mb_x0", 145.0f); setP("mb_x1", 950.0f); setP("mb_x2", 5200.0f);
            setP("mb0_thresh", -23.f); setP("mb0_ratio", 3.0f); setP("mb0_range", 7.5f); setP("mb0_up", 10.f);
            setP("mb1_thresh", -24.f); setP("mb1_ratio", 3.5f); setP("mb1_range", 8.5f); setP("mb1_up", 5.f);
            setP("mb2_thresh", -22.f); setP("mb2_ratio", 2.8f); setP("mb2_range", 6.5f); setP("mb2_up", 15.f);
            setP("mb3_thresh", -25.f); setP("mb3_ratio", 3.6f); setP("mb3_range", 7.5f); setP("mb3_up", 20.f);
            break;
        case 1: // De-Boom & Presence Lock
            setP("mb_ott", 0.0f); setP("mb_depth", 72.0f); setP("mb_time", 85.0f); setP("mb_automk", 1.0f);
            setP("mb_x0", 180.0f); setP("mb_x1", 800.0f); setP("mb_x2", 4600.0f);
            setP("mb0_thresh", -25.f); setP("mb0_ratio", 4.5f); setP("mb0_range", 10.f); setP("mb0_up", 0.f);
            setP("mb1_thresh", -26.f); setP("mb1_ratio", 4.2f); setP("mb1_range", 10.f); setP("mb1_up", 0.f);
            setP("mb2_thresh", -21.f); setP("mb2_ratio", 3.2f); setP("mb2_range", 7.0f); setP("mb2_up", 18.f);
            setP("mb3_thresh", -24.f); setP("mb3_ratio", 5.0f); setP("mb3_range", 9.5f); setP("mb3_up", 10.f);
            break;
        case 2: // OTT Subtle Pop Sheen (28%)
            setP("mb_ott", 1.0f); setP("mb_depth", 28.0f); setP("mb_time", 105.0f); setP("mb_automk", 1.0f);
            setP("mb_x0", 120.0f); setP("mb_x1", 1200.0f); setP("mb_x2", 5800.0f);
            setP("mb0_up", 55.f); setP("mb1_up", 40.f); setP("mb2_up", 60.f); setP("mb3_up", 65.f);
            break;
        case 3: // OTT Hyper-Pop Crisp (60%)
            setP("mb_ott", 1.0f); setP("mb_depth", 60.0f); setP("mb_time", 80.0f); setP("mb_automk", 1.0f);
            setP("mb_x0", 110.0f); setP("mb_x1", 1350.0f); setP("mb_x2", 6200.0f);
            setP("mb0_up", 65.f); setP("mb1_up", 50.f); setP("mb2_up", 75.f); setP("mb3_up", 80.f);
            break;
        case 4: // Intimate Upward Whisper Lift
            setP("mb_ott", 0.0f); setP("mb_depth", 65.0f); setP("mb_time", 115.0f); setP("mb_automk", 0.0f);
            setP("mb0_ratio", 1.8f); setP("mb0_up", 45.f);
            setP("mb1_ratio", 2.2f); setP("mb1_up", 25.f);
            setP("mb2_ratio", 2.0f); setP("mb2_up", 65.f);
            setP("mb3_ratio", 2.4f); setP("mb3_up", 75.f);
            break;
        case 5: // Rock / Dense Vocal Control
            setP("mb_ott", 0.0f); setP("mb_depth", 76.0f); setP("mb_time", 72.0f); setP("mb_automk", 1.0f);
            setP("mb_x0", 150.0f); setP("mb_x1", 1050.0f); setP("mb_x2", 5000.0f);
            setP("mb0_thresh", -24.f); setP("mb0_ratio", 4.8f); setP("mb0_range", 11.f); setP("mb0_up", 0.f);
            setP("mb1_thresh", -25.f); setP("mb1_ratio", 4.0f); setP("mb1_range", 9.f); setP("mb1_up", 5.f);
            setP("mb2_thresh", -22.f); setP("mb2_ratio", 3.6f); setP("mb2_range", 8.f); setP("mb2_up", 10.f);
            setP("mb3_thresh", -23.f); setP("mb3_ratio", 4.2f); setP("mb3_range", 8.f); setP("mb3_up", 8.f);
            break;
        case 6: // Broadcast / Voiceover Stability
            setP("mb_ott", 0.0f); setP("mb_depth", 42.0f); setP("mb_time", 118.0f); setP("mb_automk", 1.0f);
            setP("mb_x0", 130.0f); setP("mb_x1", 900.0f); setP("mb_x2", 4800.0f);
            setP("mb0_thresh", -22.f); setP("mb0_ratio", 2.5f); setP("mb0_range", 6.f); setP("mb0_up", 0.f);
            setP("mb1_thresh", -23.f); setP("mb1_ratio", 2.8f); setP("mb1_range", 6.f); setP("mb1_up", 4.f);
            setP("mb2_thresh", -21.f); setP("mb2_ratio", 2.4f); setP("mb2_range", 5.f); setP("mb2_up", 6.f);
            setP("mb3_thresh", -22.f); setP("mb3_ratio", 2.5f); setP("mb3_range", 5.f); setP("mb3_up", 3.f);
            break;
        case 7: // Flat / Neutral
        default:
            setP("mb_ott", 0.0f); setP("mb_depth", 0.0f);
            break;
    }
}

juce::StringArray ApexVocalSuiteProcessor::getModulePresetNames(const juce::String& moduleId)
{
    juce::StringArray names;
    if (auto* bank = findModulePresetBank(moduleId))
        for (const auto& preset : bank->presets)
            names.add(preset.name);
    return names;
}

juce::StringArray ApexVocalSuiteProcessor::getModulePresetParameterIds(const juce::String& moduleId)
{
    juce::StringArray ids;
    if (auto* bank = findModulePresetBank(moduleId))
        for (const auto& preset : bank->presets)
            for (const auto& [id, value] : preset.values)
            {
                juce::ignoreUnused(value);
                ids.addIfNotAlreadyThere(id);
            }
    return ids;
}

bool ApexVocalSuiteProcessor::applyModulePreset(const juce::String& moduleId, int presetIndex)
{
    auto* bank = findModulePresetBank(moduleId);
    if (bank == nullptr || presetIndex < 0)
        return false;

    const ModulePreset* selected = nullptr;
    int index = 0;
    for (const auto& preset : bank->presets)
        if (index++ == presetIndex)
        {
            selected = &preset;
            break;
        }

    if (selected == nullptr)
        return false;

    undoManager.beginNewTransaction("Module Preset: " + juce::String(selected->name));
    isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
    for (const auto& [id, value] : selected->values)
        if (auto* param = apvts.getParameter(id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(value));
            param->endChangeGesture();
        }
    isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
    lastInputGainDb.store(cp.inGain->load(std::memory_order_relaxed), std::memory_order_relaxed);
    return true;
}

juce::File ApexVocalSuiteProcessor::getDefaultUserPresetsFolder() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                   .getChildFile("VoxCraft Audio")
                   .getChildFile("Apex Vocal Suite Presets");
    dir.createDirectory();
    return dir;
}

bool ApexVocalSuiteProcessor::saveUserPresetToFile(const juce::File& file)
{
    auto state = apvts.copyState();
    state.setProperty("presetName", file.getFileNameWithoutExtension(), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml == nullptr)
        return false;
    if (xml->writeTo(file))
    {
        customPresetName = file.getFileNameWithoutExtension();
        return true;
    }
    return false;
}

bool ApexVocalSuiteProcessor::loadUserPresetFromFile(const juce::File& file)
{
    std::unique_ptr<juce::XmlElement> xml = juce::XmlDocument::parse(file);
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
        return false;

    isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
    auto tree = juce::ValueTree::fromXml(*xml);
    apvts.replaceState(tree);
    sanitizeLoadedParameters();
    customPresetName = file.getFileNameWithoutExtension();
    activeMbStylePreset = -1;
    lastInputGainDb.store(cp.inGain->load(std::memory_order_relaxed), std::memory_order_relaxed);
    isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
    return true;
}

void ApexVocalSuiteProcessor::switchABSlot(int targetSlot)
{
    targetSlot = std::clamp(targetSlot, 0, 1);
    if (!abInitialized)
    {
        abSnapshots[0] = apvts.copyState();
        abSnapshots[1] = apvts.copyState();
        abPresetIndices[0] = abPresetIndices[1] = currentPresetIndex;
        abCustomNames[0] = abCustomNames[1] = customPresetName;
        abInitialized = true;
    }
    if (targetSlot == activeABSlot)
        return;

    abSnapshots[activeABSlot]     = apvts.copyState();
    abPresetIndices[activeABSlot] = currentPresetIndex;
    abCustomNames[activeABSlot]   = customPresetName;

    activeABSlot = targetSlot;

    if (abSnapshots[activeABSlot].isValid())
    {
        isUpdatingLinkedGain.store(true, std::memory_order_relaxed);
        apvts.replaceState(abSnapshots[activeABSlot].createCopy());
        currentPresetIndex = abPresetIndices[activeABSlot];
        customPresetName   = abCustomNames[activeABSlot];
        lastInputGainDb.store(cp.inGain->load(std::memory_order_relaxed), std::memory_order_relaxed);
        isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
    }
}

void ApexVocalSuiteProcessor::copyCurrentToOtherABSlot()
{
    const int other = 1 - activeABSlot;
    abSnapshots[activeABSlot]     = apvts.copyState();
    abSnapshots[other]            = apvts.copyState();
    abPresetIndices[activeABSlot] = currentPresetIndex;
    abPresetIndices[other]        = currentPresetIndex;
    abCustomNames[activeABSlot]   = customPresetName;
    abCustomNames[other]          = customPresetName;
    abInitialized = true;
}

bool ApexVocalSuiteProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto inSet  = layouts.getMainInputChannelSet();
    const auto outSet = layouts.getMainOutputChannelSet();

    // Support Mono->Mono, Stereo->Stereo, AND Mono->Stereo (industry-standard mono vocal -> stereo FX chain!)
    if (inSet == juce::AudioChannelSet::mono() && outSet == juce::AudioChannelSet::mono())
        return true;
    if (inSet == juce::AudioChannelSet::stereo() && outSet == juce::AudioChannelSet::stereo())
        return true;
    if (inSet == juce::AudioChannelSet::mono() && outSet == juce::AudioChannelSet::stereo())
        return true;

    return false;
}

void ApexVocalSuiteProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    hostSampleRate = std::max(sampleRate, 8000.0);
    maxBlockSize   = std::max(samplesPerBlock, 32);
    const size_t numOutCh = static_cast<size_t>(std::clamp(getTotalNumOutputChannels(), 1, 2));

    oversampler2x = std::make_unique<juce::dsp::Oversampling<float>>(
        numOutCh, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampler4x = std::make_unique<juce::dsp::Oversampling<float>>(
        numOutCh, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampler2x->initProcessing(static_cast<size_t>(maxBlockSize));
    oversampler4x->initProcessing(static_cast<size_t>(maxBlockSize));

    juce::dsp::ProcessSpec spec { hostSampleRate, static_cast<juce::uint32>(maxBlockSize), static_cast<juce::uint32>(numOutCh) };
    dryDelayLine.prepare(spec);
    dryDelayLine.setMaximumDelayInSamples(8192);

    dryBuffer.setSize(2, maxBlockSize);
    parallelWetBus.setSize(2, maxBlockSize);

    pitchEngine.prepare(hostSampleRate);
    autoAnalyzer.prepare(hostSampleRate);
    modFX.prepare(hostSampleRate);
    spaceFX.prepare(hostSampleRate);

    osFadeTotalSamples = std::max(64, static_cast<int>(hostSampleRate * 0.006));
    osFadeRemaining = 0;

    smoothedInGain.reset(hostSampleRate, 0.015);
    smoothedOutGain.reset(hostSampleRate, 0.015);
    smoothedGlobalMix.reset(hostSampleRate, 0.015);

    activeOversamplingIdx = -1;
    activePitchLatMode = -1;
    updateOversamplingLatency(static_cast<int>(cp.oversampling->load(std::memory_order_relaxed)), true);
}

void ApexVocalSuiteProcessor::prepareChainForRate(double effectiveRate, bool enableLookahead)
{
    noiseGate.prepare(effectiveRate);
    proEq.prepare(effectiveRate);
    multiPreamp.prepare(effectiveRate);
    deEsser1.prepare(effectiveRate, true, enableLookahead);
    fetComp.prepare(effectiveRate);
    slowComp.prepare(effectiveRate);
    multibandComp.prepare(effectiveRate);
    pultecMEQ5.prepare(effectiveRate);
    pultecEQP1A.prepare(effectiveRate);
    deEsser2.prepare(effectiveRate, false, enableLookahead);
    airLimiter.prepare(hostSampleRate, enableLookahead);
}

void ApexVocalSuiteProcessor::updateOversamplingLatency(int osIndex, bool syncHostReport)
{
    osIndex = std::clamp(osIndex, 0, 2);
    const bool ptBypass = (pitchCp.bypass == nullptr) || (pitchCp.bypass->load(std::memory_order_relaxed) > 0.5f);
    const bool ptHq     = (pitchCp.hqMode != nullptr) && (pitchCp.hqMode->load(std::memory_order_relaxed) > 0.5f);
    const int pitchMode = ptBypass ? 0 : (ptHq ? 2 : 1);

    if (osIndex == activeOversamplingIdx && pitchMode == activePitchLatMode)
        return;

    const bool wasInitialized = (activeOversamplingIdx >= 0);
    const bool osChanged      = (osIndex != activeOversamplingIdx);
    activeOversamplingIdx = osIndex;
    activePitchLatMode    = pitchMode;

    double mult = 1.0;
    float latF = 0.0f;
    if (osIndex == 1 && oversampler2x != nullptr) { mult = 2.0; if (osChanged) oversampler2x->reset(); latF = oversampler2x->getLatencyInSamples(); }
    else if (osIndex == 2 && oversampler4x != nullptr) { mult = 4.0; if (osChanged) oversampler4x->reset(); latF = oversampler4x->getLatencyInSamples(); }

    if (osChanged)
    {
        const bool useLookahead = (osIndex > 0);
        prepareChainForRate(hostSampleRate * mult, useLookahead);
    }

    const float deEssLatHost = static_cast<float>(deEsser1.getLatencySamples() + deEsser2.getLatencySamples()) / static_cast<float>(mult);
    const float limLatHost   = static_cast<float>(airLimiter.getLatencySamples());
    const float pitchLatHost = ptBypass ? 0.0f : static_cast<float>(pitchEngine.getLatencySamples(ptHq));
    const float totalLatF    = latF + deEssLatHost + limLatHost + pitchLatHost;

    if (!wasInitialized)
    {
        previousLatencyFloat       = totalLatF;
        currentLatencyFloat        = totalLatF;
        currentLatencySamples      = static_cast<int>(std::round(totalLatF));
        latencyTransitionTotal     = 0;
        latencyTransitionRemaining = 0;
        osFadeRemaining            = 0;
        dryDelayLine.reset();
        dryDelayLine.setDelay(totalLatF);
    }
    else
    {
        // Live playback transition: NEVER zero dryDelayLine! Smoothly dual-tap crossfade old->new delay
        // and crossfade wet over dryBuffer so OS / Pitch / HQ switches have ZERO dropout & ZERO click!
        previousLatencyFloat       = currentLatencyFloat;
        currentLatencyFloat        = totalLatF;
        currentLatencySamples      = static_cast<int>(std::round(totalLatF));
        latencyTransitionTotal     = osFadeTotalSamples;
        latencyTransitionRemaining = osFadeTotalSamples;
        dryDelayLine.setDelay(totalLatF);
        if (osChanged)
            osFadeRemaining = osFadeTotalSamples;
    }

    if (syncHostReport)
    {
        setLatencySamples(currentLatencySamples);
    }
    else
    {
        pendingLatencyReport.store(currentLatencySamples, std::memory_order_release);
        triggerAsyncUpdate();
    }
}

void ApexVocalSuiteProcessor::releaseResources() {}

void ApexVocalSuiteProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    if (totalIn == 1 && totalOut >= 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, n);

    const int numCh = std::min(totalOut, 2);
    if (currentLatencyFloat > 0.01f)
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
    eqP.bypass = cp.eqBypass->load(std::memory_order_relaxed) > 0.5f;
    for (int b = 0; b < 6; ++b)
    {
        const auto& src = cp.eq[static_cast<size_t>(b)];
        auto& bp = eqP.bands[static_cast<size_t>(b)];
        bp.enabled        = src.en->load(std::memory_order_relaxed) > 0.5f;
        bp.shape          = static_cast<apexdsp::DynamicProEQ::BandShape>(static_cast<int>(src.shape->load(std::memory_order_relaxed)));
        bp.slopeOrder     = static_cast<int>(src.slope->load(std::memory_order_relaxed));
        bp.freqHz         = src.freq->load(std::memory_order_relaxed);
        const float rawG  = src.gain->load(std::memory_order_relaxed);
        const float rawD  = src.dyn->load(std::memory_order_relaxed);
        bp.gainDb         = (rawG < 0.0f) ? (rawG * cleanupMacroScale) : rawG;
        bp.q              = src.q->load(std::memory_order_relaxed);
        bp.dynRangeDb     = (rawD < 0.0f) ? (rawD * cleanupMacroScale) : rawD;
        bp.dynThresholdDb = src.thresh->load(std::memory_order_relaxed);
    }
    return eqP;
}

apexdsp::MultibandCompressor::Params ApexVocalSuiteProcessor::buildCurrentMultibandParams(float compMacroScale) const noexcept
{
    apexdsp::MultibandCompressor::Params mbP;
    mbP.bypass      = cp.mbBypass->load(std::memory_order_relaxed) > 0.5f;
    mbP.ottMode     = cp.mbOtt->load(std::memory_order_relaxed) > 0.5f;
    mbP.depth       = std::clamp(cp.mbDepth->load(std::memory_order_relaxed) * 0.01f * compMacroScale, 0.0f, 1.25f);
    mbP.timeScale   = cp.mbTime->load(std::memory_order_relaxed) * 0.01f;
    mbP.stereoLink  = cp.mbLink->load(std::memory_order_relaxed) * 0.01f;
    mbP.autoMakeup  = cp.mbAutoMk->load(std::memory_order_relaxed) > 0.5f;
    mbP.deltaListen = cp.mbDelta->load(std::memory_order_relaxed) > 0.5f;
    mbP.outputDb    = cp.mbOut->load(std::memory_order_relaxed);
    mbP.mix         = cp.mbMix->load(std::memory_order_relaxed) * 0.01f;

    mbP.xoverHz[0] = cp.mbXover[0]->load(std::memory_order_relaxed);
    mbP.xoverHz[1] = cp.mbXover[1]->load(std::memory_order_relaxed);
    mbP.xoverHz[2] = cp.mbXover[2]->load(std::memory_order_relaxed);

    for (int b = 0; b < 4; ++b)
    {
        const auto& src = cp.mb[static_cast<size_t>(b)];
        auto& bp = mbP.bands[static_cast<size_t>(b)];
        bp.enabled   = src.en->load(std::memory_order_relaxed) > 0.5f;
        bp.solo      = src.solo->load(std::memory_order_relaxed) > 0.5f;
        bp.threshDb  = src.thresh->load(std::memory_order_relaxed);
        bp.ratio     = src.ratio->load(std::memory_order_relaxed);
        bp.rangeDb   = src.range->load(std::memory_order_relaxed);
        bp.upwardAmt = src.up->load(std::memory_order_relaxed) * 0.01f;
        bp.attackMs  = src.att->load(std::memory_order_relaxed);
        bp.releaseMs = src.rel->load(std::memory_order_relaxed);
        bp.makeupDb  = src.gain->load(std::memory_order_relaxed);
    }
    return mbP;
}

void ApexVocalSuiteProcessor::runCoreInsertChain(float* const* channelPtrs, int numChannels, int numSamples, int fftDecimStep)
{
    auto macroMul = [](std::atomic<float>* ptr) noexcept -> float
    {
        const float v = ptr->load(std::memory_order_relaxed);
        return (v <= 50.0f) ? (v / 50.0f) : (1.0f + ((v - 50.0f) / 50.0f) * 0.80f);
    };

    const float mClean  = macroMul(cp.macCleanup);
    const float mWarmth = macroMul(cp.macWarmth);
    const float mComp   = macroMul(cp.macComp);
    const float mAir    = macroMul(cp.macAir);

    // 1. Vocal Noise Gate
    apexdsp::VocalNoiseGate::Params gateP;
    gateP.bypass      = cp.gateBypass->load(std::memory_order_relaxed) > 0.5f;
    gateP.thresholdDb = cp.gateThresh->load(std::memory_order_relaxed);
    gateP.rangeDb     = cp.gateRange->load(std::memory_order_relaxed) * mClean;
    gateP.attackMs    = cp.gateAtt->load(std::memory_order_relaxed);
    gateP.holdMs      = cp.gateHold->load(std::memory_order_relaxed);
    gateP.releaseMs   = cp.gateRel->load(std::memory_order_relaxed);
    noiseGate.process(channelPtrs, numChannels, numSamples, gateP);

    if (fftDecimStep > 0)
        preEqFifo.pushSamples(channelPtrs[0], numChannels > 1 ? channelPtrs[1] : nullptr, numSamples, fftDecimStep);

    // 2. Surgical 6-Band Dynamic EQ
    const auto eqP = buildCurrentProEqParams(mClean);
    proEq.process(channelPtrs, numChannels, numSamples, eqP);

    if (fftDecimStep > 0)
        postEqFifo.pushSamples(channelPtrs[0], numChannels > 1 ? channelPtrs[1] : nullptr, numSamples, fftDecimStep);

    // 3. 4-Circuit Vintage Preamp
    apexdsp::MultiPreamp::Params preP;
    preP.bypass  = cp.preBypass->load(std::memory_order_relaxed) > 0.5f;
    preP.model   = static_cast<int>(cp.preModel->load(std::memory_order_relaxed));
    preP.driveDb = std::clamp(cp.preDrive->load(std::memory_order_relaxed) * mWarmth, 0.0f, 24.0f);
    preP.tone    = cp.preTone->load(std::memory_order_relaxed);
    preP.trimDb  = cp.preTrim->load(std::memory_order_relaxed);
    multiPreamp.process(channelPtrs, numChannels, numSamples, preP);

    // 4. Pre De-Esser
    voxdsp::VocalDeEsser::Params ds1P;
    ds1P.bypass      = cp.ds1Bypass->load(std::memory_order_relaxed) > 0.5f;
    ds1P.freqHz      = cp.ds1Freq->load(std::memory_order_relaxed);
    ds1P.thresholdDb = cp.ds1Thresh->load(std::memory_order_relaxed);
    ds1P.maxRangeDb  = cp.ds1Range->load(std::memory_order_relaxed) * mClean;
    ds1P.filterShape = 0;
    ds1P.listenSolo  = cp.ds1Listen->load(std::memory_order_relaxed) > 0.5f;
    deEsser1.process(channelPtrs, numChannels, numSamples, ds1P);
    if (ds1P.listenSolo && !ds1P.bypass)
        return;

    // 5A. 6-Model Fast FET Compressor (Slot A)
    apexdsp::MultiFetCompressor::Params fetP;
    fetP.bypass      = cp.fetBypass->load(std::memory_order_relaxed) > 0.5f;
    fetP.model       = static_cast<int>(cp.fetRev->load(std::memory_order_relaxed));
    fetP.ratioIndex  = static_cast<int>(cp.fetRatio->load(std::memory_order_relaxed));
    const float baseFetDrive = cp.fetInput->load(std::memory_order_relaxed) - 18.0f;
    fetP.inputDb     = std::clamp(18.0f + baseFetDrive * mComp + (mComp - 1.0f) * 4.5f, 0.0f, 48.0f);
    fetP.outputDb    = cp.fetOutput->load(std::memory_order_relaxed);
    fetP.attackDial  = cp.fetAttack->load(std::memory_order_relaxed);
    fetP.releaseDial = cp.fetRelease->load(std::memory_order_relaxed);
    fetP.scMode      = static_cast<int>(cp.fetScHpf->load(std::memory_order_relaxed));
    fetP.charMode    = static_cast<int>(cp.fetChar->load(std::memory_order_relaxed));
    fetP.modSwitch   = cp.fetMod->load(std::memory_order_relaxed) > 0.5f;
    fetP.mix         = std::clamp(cp.fetMix->load(std::memory_order_relaxed) * 0.01f * std::min(1.0f, mComp + 0.2f), 0.0f, 1.0f);
    fetComp.process(channelPtrs, numChannels, numSamples, fetP);

    // 5B. 11-Model Character / Opto / Vari-Mu / VCA Leveler (Slot B)
    apexdsp::MultiSlowCompressor::Params slowP;
    slowP.bypass         = cp.slowBypass->load(std::memory_order_relaxed) > 0.5f;
    slowP.model          = static_cast<int>(cp.slowModel->load(std::memory_order_relaxed));
    slowP.inputDb        = cp.slowIn->load(std::memory_order_relaxed) * (slowP.model == 7 ? mComp : 1.0f);
    slowP.peakReduction  = std::clamp(cp.slowPr->load(std::memory_order_relaxed) * mComp, 0.0f, 10.0f);
    slowP.timeMode       = static_cast<int>(cp.slowTc->load(std::memory_order_relaxed));
    slowP.kneeOrLimit    = cp.slowKnee->load(std::memory_order_relaxed);
    slowP.emphasis       = cp.slowEmph->load(std::memory_order_relaxed);
    slowP.makeupDb       = cp.slowMakeup->load(std::memory_order_relaxed) * std::min(1.2f, mComp);
    slowP.mix            = cp.slowMix->load(std::memory_order_relaxed) * 0.01f;
    slowP.charMode       = static_cast<int>(cp.slowChar->load(std::memory_order_relaxed));
    slowP.shapeParam     = cp.slowShape->load(std::memory_order_relaxed) * 0.01f;
    slowP.stereoMode     = static_cast<int>(cp.slowStereo->load(std::memory_order_relaxed));
    slowP.optDeepOrSigma = cp.slowOptDeep->load(std::memory_order_relaxed) > 0.5f;
    slowP.optNegative    = cp.slowOptNeg->load(std::memory_order_relaxed) > 0.5f;
    slowP.optRelaxed     = cp.slowOptRel->load(std::memory_order_relaxed) > 0.5f;
    slowComp.process(channelPtrs, numChannels, numSamples, slowP);

    // 6. 4-Band Phase-Compensated Multiband Compressor + OTT
    const auto mbP = buildCurrentMultibandParams(mComp);
    multibandComp.process(channelPtrs, numChannels, numSamples, mbP);

    if (fftDecimStep > 0)
        mbFifo.pushSamples(channelPtrs[0], numChannels > 1 ? channelPtrs[1] : nullptr, numSamples, fftDecimStep);

    if (mbP.deltaListen && !mbP.bypass)
        return;

    // 7A. Passive Mid-LC Sculptor
    voxdsp::PultecMEQ5::Params meqP;
    meqP.bypass          = cp.meqBypass->load(std::memory_order_relaxed) > 0.5f;
    meqP.lowPeakFreqIdx  = static_cast<int>(cp.meqLpFreq->load(std::memory_order_relaxed));
    meqP.lowPeakDial     = std::clamp(cp.meqLpGain->load(std::memory_order_relaxed) * mWarmth, 0.0f, 10.0f);
    meqP.midDipFreqIdx   = static_cast<int>(cp.meqDipFreq->load(std::memory_order_relaxed));
    meqP.midDipDial      = std::clamp(cp.meqDipGain->load(std::memory_order_relaxed) * mClean, 0.0f, 10.0f);
    meqP.highPeakFreqIdx = static_cast<int>(cp.meqHpFreq->load(std::memory_order_relaxed));
    meqP.highPeakDial    = std::clamp(cp.meqHpGain->load(std::memory_order_relaxed) * mAir, 0.0f, 10.0f);
    pultecMEQ5.process(channelPtrs, numChannels, numSamples, meqP);

    // 7B. Tube Program EQ
    voxdsp::PultecEQP1A::Params eqpP;
    eqpP.bypass           = cp.eqpBypass->load(std::memory_order_relaxed) > 0.5f;
    eqpP.lowFreqIdx       = static_cast<int>(cp.eqpLfFreq->load(std::memory_order_relaxed));
    eqpP.lowBoostDial     = std::clamp(cp.eqpLfBoost->load(std::memory_order_relaxed) * mWarmth, 0.0f, 10.0f);
    eqpP.lowAttenDial     = cp.eqpLfAtten->load(std::memory_order_relaxed);
    eqpP.highFreqIdx      = static_cast<int>(cp.eqpHfFreq->load(std::memory_order_relaxed));
    eqpP.highBoostDial    = std::clamp(cp.eqpHfBoost->load(std::memory_order_relaxed) * mAir, 0.0f, 10.0f);
    eqpP.bandwidthDial    = cp.eqpHfBw->load(std::memory_order_relaxed);
    eqpP.highAttenFreqIdx = static_cast<int>(cp.eqpHaFreq->load(std::memory_order_relaxed));
    eqpP.highAttenDial    = cp.eqpHaAtten->load(std::memory_order_relaxed);
    pultecEQP1A.process(channelPtrs, numChannels, numSamples, eqpP);

    // 8. Final Polish De-Esser
    voxdsp::VocalDeEsser::Params ds2P;
    ds2P.bypass      = cp.ds2Bypass->load(std::memory_order_relaxed) > 0.5f;
    ds2P.filterShape = static_cast<int>(cp.ds2Shape->load(std::memory_order_relaxed));
    ds2P.freqHz      = cp.ds2Freq->load(std::memory_order_relaxed);
    ds2P.thresholdDb = cp.ds2Thresh->load(std::memory_order_relaxed);
    ds2P.maxRangeDb  = cp.ds2Range->load(std::memory_order_relaxed);
    ds2P.listenSolo  = cp.ds2Listen->load(std::memory_order_relaxed) > 0.5f;
    deEsser2.process(channelPtrs, numChannels, numSamples, ds2P);
}

void ApexVocalSuiteProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // Feed MIDI Note-On / Note-Off to VoxCraft Pitch Pro engine (for MIDI Target Mode)
    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            pitchEngine.handleMidiNoteOn(msg.getNoteNumber());
        else if (msg.isNoteOff())
            pitchEngine.handleMidiNoteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            pitchEngine.clearMidiNotes();
    }

    if (auto* ph = getPlayHead())
    {
        if (const auto pos = ph->getPosition())
            if (const auto bpmOpt = pos->getBpm())
                if (*bpmOpt > 20.0)
                    currentBpm.store(*bpmOpt, std::memory_order_relaxed);
    }

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int totalSamples = buffer.getNumSamples();

    // True Mono-to-Stereo Vocal Routing: duplicate Mono vocal track to R channel before Stereo FX!
    if (totalIn == 1 && totalOut >= 2)
    {
        buffer.copyFrom(1, 0, buffer, 0, 0, totalSamples);
        for (int i = 2; i < totalOut; ++i)
            buffer.clear(i, 0, totalSamples);
    }
    else
    {
        for (int i = totalIn; i < totalOut; ++i)
            buffer.clear(i, 0, totalSamples);
    }

    const int numChannels = std::min(totalOut, 2);
    if (numChannels <= 0 || totalSamples <= 0)
        return;

    updateOversamplingLatency(static_cast<int>(cp.oversampling->load(std::memory_order_relaxed)), false);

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

void ApexVocalSuiteProcessor::processSingleChunk(juce::AudioBuffer<float>& buffer, int numChannels)
{
    const int numSamples = buffer.getNumSamples();

    if (autoAnalyzer.isAnalyzing())
    {
        autoAnalyzer.feedInputBlock(buffer.getReadPointer(0),
                                    numChannels > 1 ? buffer.getReadPointer(1) : nullptr,
                                    numSamples);
    }

    float inPeak = 0.0f;
    const bool needDelayLine = (currentLatencyFloat > 0.01f) || (latencyTransitionRemaining > 0) || (previousLatencyFloat > 0.01f);
    for (int i = 0; i < numSamples; ++i)
    {
        float latBlend = 1.0f;
        if (latencyTransitionRemaining > 0 && latencyTransitionTotal > 0)
        {
            latBlend = 1.0f - static_cast<float>(latencyTransitionRemaining) / static_cast<float>(latencyTransitionTotal);
            --latencyTransitionRemaining;
        }

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float s = buffer.getReadPointer(ch)[i];
            inPeak = std::max(inPeak, std::abs(s));
            // Always push into dryDelayLine so live 1x -> 2x/Pitch transitions already have continuous history!
            dryDelayLine.pushSample(ch, s);
            if (needDelayLine)
            {
                if (latBlend < 0.9999f)
                {
                    const float oldTap = dryDelayLine.popSample(ch, previousLatencyFloat, false);
                    const float newTap = dryDelayLine.popSample(ch, currentLatencyFloat, true);
                    dryBuffer.getWritePointer(ch)[i] = (1.0f - latBlend) * oldTap + latBlend * newTap;
                }
                else
                {
                    dryBuffer.getWritePointer(ch)[i] = dryDelayLine.popSample(ch, currentLatencyFloat, true);
                }
            }
            else
            {
                (void)dryDelayLine.popSample(ch, 0.0f, true);
                dryBuffer.getWritePointer(ch)[i] = s;
            }
        }
    }
    meterInDb.store(voxdsp::linToDbF(inPeak), std::memory_order_relaxed);

    if (cp.globalBypass->load(std::memory_order_relaxed) > 0.5f)
    {
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.copyFrom(ch, 0, dryBuffer, ch, 0, numSamples);
        meterOutDb.store(voxdsp::linToDbF(inPeak), std::memory_order_relaxed);
        return;
    }

    smoothedInGain.setTargetValue(voxdsp::dbToLinF(cp.inGain->load(std::memory_order_relaxed)));
    smoothedOutGain.setTargetValue(voxdsp::dbToLinF(cp.outGain->load(std::memory_order_relaxed)));
    smoothedGlobalMix.setTargetValue(cp.globalMix->load(std::memory_order_relaxed) * 0.01f);

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = smoothedInGain.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer(ch)[i] *= g;
    }

    // 0. VoxCraft Pitch Pro (runs at host sample rate before oversampling for crisp pitch tracking & exact latency)
    const auto pitchParams = pitchCp.readParams();
    if (!pitchParams.bypass)
    {
        pitchEngine.process(buffer.getWritePointer(0),
                            numChannels > 1 ? buffer.getWritePointer(1) : nullptr,
                            numSamples, pitchParams);
    }
    else
    {
        // Keep ring buffer primed at 0 samples latency so enabling Pitch Pro mid-vocal never clicks or drops out!
        pitchEngine.feedBypassedBlock(buffer.getReadPointer(0),
                                      numChannels > 1 ? buffer.getReadPointer(1) : nullptr,
                                      numSamples);
    }

    juce::dsp::AudioBlock<float> mainBlock(buffer);
    auto activeBlock = mainBlock.getSubsetChannelBlock(0, static_cast<size_t>(numChannels));

    if (activeOversamplingIdx == 1 && oversampler2x != nullptr)
    {
        auto upBlock = oversampler2x->processSamplesUp(activeBlock);
        float* ptrs[2] = { upBlock.getChannelPointer(0), numChannels > 1 ? upBlock.getChannelPointer(1) : nullptr };
        runCoreInsertChain(ptrs, numChannels, static_cast<int>(upBlock.getNumSamples()), 2);
        oversampler2x->processSamplesDown(activeBlock);
    }
    else if (activeOversamplingIdx == 2 && oversampler4x != nullptr)
    {
        auto upBlock = oversampler4x->processSamplesUp(activeBlock);
        float* ptrs[2] = { upBlock.getChannelPointer(0), numChannels > 1 ? upBlock.getChannelPointer(1) : nullptr };
        runCoreInsertChain(ptrs, numChannels, static_cast<int>(upBlock.getNumSamples()), 4);
        oversampler4x->processSamplesDown(activeBlock);
    }
    else
    {
        float* ptrs[2] = { buffer.getWritePointer(0), numChannels > 1 ? buffer.getWritePointer(1) : nullptr };
        runCoreInsertChain(ptrs, numChannels, numSamples, 1);
    }

    const bool soloActive = (!(cp.ds1Bypass->load(std::memory_order_relaxed) > 0.5f) && cp.ds1Listen->load(std::memory_order_relaxed) > 0.5f)
                         || (!(cp.ds2Bypass->load(std::memory_order_relaxed) > 0.5f) && cp.ds2Listen->load(std::memory_order_relaxed) > 0.5f)
                         || (!(cp.mbBypass->load(std::memory_order_relaxed) > 0.5f)  && cp.mbDelta->load(std::memory_order_relaxed) > 0.5f);

    if (!soloActive)
    {
        parallelWetBus.clear(0, 0, numSamples);
        parallelWetBus.clear(1, 0, numSamples);

        auto macroMul = [](std::atomic<float>* ptr) noexcept -> float
        {
            const float v = ptr->load(std::memory_order_relaxed);
            return (v <= 50.0f) ? (v / 50.0f) : (1.0f + ((v - 50.0f) / 50.0f) * 0.90f);
        };
        const float mWidth = macroMul(cp.macWidth);
        const float mSpace = macroMul(cp.macSpace);
        const float mAir   = macroMul(cp.macAir);

        apexdsp::ParallelModulationFX::Params modP;
        modP.dblBypass = cp.dblBypass->load(std::memory_order_relaxed) > 0.5f;
        modP.dblSend   = cp.dblSend->load(std::memory_order_relaxed) * 0.01f;
        modP.dblDetune = cp.dblDetune->load(std::memory_order_relaxed) * 0.01f;
        modP.dblDelayMs= cp.dblDelay->load(std::memory_order_relaxed);
        modP.dblWidth  = cp.dblWidth->load(std::memory_order_relaxed) * 0.01f;

        modP.chrBypass = cp.chrBypass->load(std::memory_order_relaxed) > 0.5f;
        modP.chrMode   = static_cast<int>(cp.chrMode->load(std::memory_order_relaxed));
        modP.chrSend   = cp.chrSend->load(std::memory_order_relaxed) * 0.01f;
        modP.chrRateHz = cp.chrRate->load(std::memory_order_relaxed);
        modP.chrDepth  = cp.chrDepth->load(std::memory_order_relaxed) * 0.01f;
        modP.chrWarmth = cp.chrWarmth->load(std::memory_order_relaxed) * 0.01f;
        modP.chrWidth  = cp.chrWidth->load(std::memory_order_relaxed) * 0.01f;

        modFX.processParallel(buffer.getReadPointer(0),
                              numChannels > 1 ? buffer.getReadPointer(1) : buffer.getReadPointer(0),
                              parallelWetBus.getWritePointer(0),
                              parallelWetBus.getWritePointer(1),
                              numSamples, modP, mWidth);

        apexdsp::ParallelDuckingSpaceFX::Params spP;
        spP.hostBpm      = currentBpm.load(std::memory_order_relaxed);
        spP.dlyBypass    = cp.dlyBypass->load(std::memory_order_relaxed) > 0.5f;
        spP.dlyMode      = static_cast<int>(cp.dlyMode->load(std::memory_order_relaxed));
        spP.dlySync      = cp.dlySync->load(std::memory_order_relaxed) > 0.5f;
        spP.dlySyncDiv   = static_cast<int>(cp.dlyDiv->load(std::memory_order_relaxed));
        spP.dlyTimeMs    = cp.dlyTime->load(std::memory_order_relaxed);
        spP.dlyFeedback  = cp.dlyFb->load(std::memory_order_relaxed) * 0.01f;
        spP.dlyHighCutHz = cp.dlyHcut->load(std::memory_order_relaxed);
        spP.dlyDucking   = cp.dlyDuck->load(std::memory_order_relaxed) * 0.01f;
        spP.dlySend      = cp.dlySend->load(std::memory_order_relaxed) * 0.01f;

        spP.revBypass     = cp.revBypass->load(std::memory_order_relaxed) > 0.5f;
        spP.revType       = static_cast<int>(cp.revType->load(std::memory_order_relaxed));
        spP.revPreDelayMs = cp.revPre->load(std::memory_order_relaxed);
        spP.revDecay      = cp.revDecay->load(std::memory_order_relaxed) * 0.01f;
        spP.revDamping    = cp.revDamp->load(std::memory_order_relaxed) * 0.01f;
        spP.revDucking    = cp.revDuck->load(std::memory_order_relaxed) * 0.01f;
        spP.revSend       = cp.revSend->load(std::memory_order_relaxed) * 0.01f;

        spP.hallBypass     = cp.hallBypass->load(std::memory_order_relaxed) > 0.5f;
        spP.hallType       = static_cast<int>(cp.hallType->load(std::memory_order_relaxed));
        spP.hallPreDelayMs = cp.hallPre->load(std::memory_order_relaxed);
        spP.hallSize       = cp.hallSize->load(std::memory_order_relaxed) * 0.01f;
        spP.hallLowCutHz   = cp.hallLcut->load(std::memory_order_relaxed);
        spP.hallDucking    = cp.hallDuck->load(std::memory_order_relaxed) * 0.01f;
        spP.hallSend       = cp.hallSend->load(std::memory_order_relaxed) * 0.01f;

        spaceFX.processParallel(buffer.getReadPointer(0),
                                numChannels > 1 ? buffer.getReadPointer(1) : buffer.getReadPointer(0),
                                parallelWetBus.getWritePointer(0),
                                parallelWetBus.getWritePointer(1),
                                numSamples, spP, mSpace);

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

        apexdsp::AirExciterLimiter::Params airP;
        airP.airBypass  = cp.airBypass->load(std::memory_order_relaxed) > 0.5f;
        airP.airAmount  = std::clamp(cp.airAmt->load(std::memory_order_relaxed) * 0.01f * mAir, 0.0f, 1.0f);
        airP.airFreqHz  = cp.airFreq->load(std::memory_order_relaxed);
        airP.limBypass  = cp.limBypass->load(std::memory_order_relaxed) > 0.5f;
        airP.limDriveDb = cp.limDrive->load(std::memory_order_relaxed);
        airP.softClip   = cp.limClip->load(std::memory_order_relaxed) * 0.01f;
        airP.ceilingDb  = cp.limCeil->load(std::memory_order_relaxed);

        float* finPtrs[2] = { buffer.getWritePointer(0), numChannels > 1 ? buffer.getWritePointer(1) : nullptr };
        airLimiter.process(finPtrs, numChannels, numSamples, airP);
    }

    float outPeak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float outG = smoothedOutGain.getNextValue();
        const float wet = soloActive ? 1.0f : smoothedGlobalMix.getNextValue();
        const float dry = 1.0f - wet;

        float fadeGain = 1.0f;
        const bool inOsCrossfade = (osFadeRemaining > 0);
        if (inOsCrossfade)
        {
            fadeGain = 1.0f - static_cast<float>(osFadeRemaining) / static_cast<float>(osFadeTotalSamples);
            --osFadeRemaining;
        }

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float drySample = dryBuffer.getReadPointer(ch)[i];
            float w = buffer.getWritePointer(ch)[i] * outG;
            if (!std::isfinite(w)) w = 0.0f;
            w = std::clamp(w, -4.0f, 4.0f);
            const float targetMixed = dry * drySample + wet * w;
            // Crossfade from continuous drySample into settled oversampled wet stream (ZERO mute dropout!)
            const float f = inOsCrossfade ? ((1.0f - fadeGain) * drySample + fadeGain * targetMixed) : targetMixed;
            buffer.getWritePointer(ch)[i] = f;
            outPeak = std::max(outPeak, std::abs(f));
        }
    }
    meterOutDb.store(voxdsp::linToDbF(outPeak), std::memory_order_relaxed);
}

int ApexVocalSuiteProcessor::getNumPrograms() { return kNumAllSuitePresets; }

const juce::String ApexVocalSuiteProcessor::getProgramName(int index)
{
    if (index >= 0 && index < kNumSuitePresets)
        return kSuitePresets[index].name;
    if (index >= kFirstDeutschrapProgram && index < kNumAllSuitePresets)
    {
        const int relative = index - kFirstDeutschrapProgram;
        const int coreIndex = relative / kNumDeutschrapRoles;
        const int roleIndex = relative % kNumDeutschrapRoles;
        static constexpr const char* kRoleNames[kNumDeutschrapRoles] = { "Lead", "Ad-lib", "Double" };
        return juce::String(kDeutschrapPresets[coreIndex].name) + " — " + kRoleNames[roleIndex];
    }
    return {};
}

juce::StringArray ApexVocalSuiteProcessor::getPresetCategories()
{
    return { "Hip-Hop", "Trap", "R&B", "Emo-Rap", "Deutschrap", "Hyperpop", "Rage", "Drill", "Studio / Legacy" };
}

ApexVocalSuiteProcessor::PresetCatalogInfo ApexVocalSuiteProcessor::getPresetCatalogInfo(int programIndex) const
{
    if (programIndex >= 0 && programIndex < kNumSuitePresets)
    {
        const auto& m = kLegacyPresetMetadata[programIndex];
        return { m.id, m.category, m.description, m.references, m.tags, "Full Chain" };
    }

    if (programIndex >= kFirstDeutschrapProgram && programIndex < kNumAllSuitePresets)
    {
        const int relative = programIndex - kFirstDeutschrapProgram;
        const int coreIndex = relative / kNumDeutschrapRoles;
        const int roleIndex = relative % kNumDeutschrapRoles;
        static constexpr const char* kRoleIds[kNumDeutschrapRoles] = { "lead", "adlib", "double" };
        static constexpr const char* kRoleNames[kNumDeutschrapRoles] = { "Lead", "Ad-lib", "Double" };
        const auto& p = kDeutschrapPresets[coreIndex];
        return { juce::String(p.id) + "." + kRoleIds[roleIndex], "Deutschrap",
                 p.description, p.references, p.tags, kRoleNames[roleIndex] };
    }

    return {};
}

bool ApexVocalSuiteProcessor::isPresetFavorite(const juce::String& presetId) const
{
    if (presetId.isEmpty())
        return false;
    const juce::ScopedLock lock(presetFavoriteLock);
    return favoritePresetIds.contains(presetId);
}

void ApexVocalSuiteProcessor::setPresetFavorite(const juce::String& presetId, bool shouldBeFavorite)
{
    if (presetId.isEmpty())
        return;

    const juce::ScopedLock lock(presetFavoriteLock);
    if (shouldBeFavorite)
        favoritePresetIds.addIfNotAlreadyThere(presetId);
    else
        favoritePresetIds.removeString(presetId);
}

void ApexVocalSuiteProcessor::changeProgramName(int, const juce::String&) {}

void ApexVocalSuiteProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= kNumAllSuitePresets)
        return;

    currentPresetIndex = index;
    customPresetName.clear();
    activeMbStylePreset = -1;
    undoManager.beginNewTransaction("Load Factory Preset");
    isUpdatingLinkedGain.store(true, std::memory_order_relaxed);

    // 1. Reset EVERY parameter (except oversampling quality preference) to its exact APVTS default -> ZERO state leakage!
    const float keepOs = cp.oversampling->load(std::memory_order_relaxed);
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*>(param))
            if (rp->getParameterID() != "oversampling")
                rp->setValueNotifyingHost(rp->getDefaultValue());
    if (auto* osP = apvts.getParameter("oversampling"))
        osP->setValueNotifyingHost(osP->convertTo0to1(keepOs));

    // 2. Most factory sounds inherit the authored Chart Pop starting chain.
    // Init / Neutral is intentionally exempt: it must begin from true APVTS
    // defaults so the name corresponds to a clean reference state.
    if (index != 15)
        for (const auto& [id, val] : kSuitePresets[0].values)
            if (auto* p = apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(val));

    if (index > 0 && index < kNumSuitePresets)
    {
        for (const auto& [id, val] : kSuitePresets[index].values)
            if (auto* p = apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(val));
    }
    else if (index >= kFirstDeutschrapProgram)
    {
        const int relative = index - kFirstDeutschrapProgram;
        const int coreIndex = relative / kNumDeutschrapRoles;
        const int roleIndex = relative % kNumDeutschrapRoles;
        const auto& core = kDeutschrapPresets[coreIndex];
        for (const auto& [id, val] : core.values)
            if (auto* p = apvts.getParameter(id))
                p->setValueNotifyingHost(p->convertTo0to1(val));

        auto current = [this](const char* id) noexcept
        {
            const auto* value = apvts.getRawParameterValue(id);
            return value != nullptr ? value->load(std::memory_order_relaxed) : 0.0f;
        };
        auto setValue = [this](const char* id, float value)
        {
            if (auto* p = apvts.getParameter(id))
            {
                p->beginChangeGesture();
                p->setValueNotifyingHost(p->convertTo0to1(value));
                p->endChangeGesture();
            }
        };

        // Role variants are intentional bounded mixes, not random perturbations.
        // Lead uses the authored base. Ad-libs add controlled throws and width;
        // doubles favor short stereo thickening while reducing long ambience.
        if (roleIndex == 1)
        {
            setValue("mac_width", 76.0f);
            setValue("mac_space", 72.0f);
            setValue("dbl_send", std::min(48.0f, current("dbl_send") + 10.0f));
            setValue("chr_send", std::min(35.0f, current("chr_send") + 5.0f));
            setValue("dly_send", std::min(48.0f, current("dly_send") + 8.0f));
            setValue("dly_duck", std::max(68.0f, current("dly_duck")));
            setValue("rev_send", std::min(42.0f, current("rev_send") + 6.0f));
            setValue("hall_send", std::min(42.0f, current("hall_send") + 8.0f));
        }
        else if (roleIndex == 2)
        {
            setValue("mac_width", 80.0f);
            setValue("mac_space", 32.0f);
            setValue("dbl_send", std::max(26.0f, current("dbl_send")));
            setValue("dbl_detune", std::max(48.0f, current("dbl_detune")));
            setValue("dbl_delay", std::max(18.0f, current("dbl_delay")));
            setValue("dbl_width", 100.0f);
            setValue("chr_send", std::min(24.0f, current("chr_send") + 4.0f));
            setValue("fet_mix", std::min(85.0f, current("fet_mix")));
            setValue("slow_mix", std::min(85.0f, current("slow_mix")));
            setValue("rev_send", current("rev_send") * 0.60f);
            setValue("hall_send", current("hall_send") * 0.50f);
        }
    }

    lastInputGainDb.store(cp.inGain->load(std::memory_order_relaxed), std::memory_order_relaxed);
    pendingLinkedOutDeltaDb.store(0.0f, std::memory_order_relaxed);
    isUpdatingLinkedGain.store(false, std::memory_order_relaxed);
}

void ApexVocalSuiteProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Sync active A/B snapshot before saving session
    abSnapshots[activeABSlot]     = apvts.copyState();
    abPresetIndices[activeABSlot] = currentPresetIndex;
    abCustomNames[activeABSlot]   = customPresetName;

    auto state = apvts.copyState();
    state.setProperty("presetIndex", currentPresetIndex, nullptr);
    state.setProperty("currentPresetId", getPresetCatalogInfo(currentPresetIndex).id, nullptr);
    state.setProperty("customPresetName", customPresetName, nullptr);
    state.setProperty("activeABSlot", activeABSlot, nullptr);
    state.setProperty("uiSimpleMode", isSimpleMode(), nullptr);
    {
        const juce::ScopedLock lock(presetFavoriteLock);
        state.setProperty("presetFavorites", favoritePresetIds.joinIntoString("\n"), nullptr);
    }

    // Persist both A/B compare snapshots inside DAW session state!
    for (int s = 0; s < 2; ++s)
    {
        if (abSnapshots[s].isValid())
        {
            juce::ValueTree slotNode("AB_SLOT_" + juce::String(s));
            slotNode.setProperty("presetIndex", abPresetIndices[s], nullptr);
            slotNode.setProperty("presetId", getPresetCatalogInfo(abPresetIndices[s]).id, nullptr);
            slotNode.setProperty("customName", abCustomNames[s], nullptr);
            slotNode.appendChild(abSnapshots[s].createCopy(), nullptr);
            state.appendChild(slotNode, nullptr);
        }
    }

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
        auto resolvePresetIndex = [this](const juce::var& legacyIndex, const juce::var& stableId) noexcept
        {
            const auto id = stableId.toString();
            if (id.isNotEmpty())
                for (int i = 0; i < getNumPrograms(); ++i)
                    if (getPresetCatalogInfo(i).id == id)
                        return i;
            return std::clamp(static_cast<int>(legacyIndex), 0, getNumPrograms() - 1);
        };
        currentPresetIndex = resolvePresetIndex(tree.getProperty("presetIndex", 0),
                                                tree.getProperty("currentPresetId", ""));
        customPresetName   = tree.getProperty("customPresetName", "").toString();
        activeABSlot       = std::clamp(static_cast<int>(tree.getProperty("activeABSlot", 0)), 0, 1);
        auto restoredFavorites = tree.hasProperty("presetFavorites")
                               ? juce::StringArray::fromLines(tree.getProperty("presetFavorites").toString())
                               : juce::StringArray {};
        {
            const juce::ScopedLock lock(presetFavoriteLock);
            favoritePresetIds = std::move(restoredFavorites);
        }
        if (tree.hasProperty("uiSimpleMode"))
            setSimpleMode(static_cast<bool>(tree.getProperty("uiSimpleMode")));

        // Extract and strip persisted A/B child nodes before replacing APVTS state
        bool restoredAB = false;
        for (int s = 0; s < 2; ++s)
        {
            const juce::Identifier tag("AB_SLOT_" + juce::String(s));
            auto slotNode = tree.getChildWithName(tag);
            if (slotNode.isValid() && slotNode.getNumChildren() > 0)
            {
                abPresetIndices[s] = resolvePresetIndex(slotNode.getProperty("presetIndex", 0),
                                                       slotNode.getProperty("presetId", ""));
                abCustomNames[s]   = slotNode.getProperty("customName", "").toString();
                abSnapshots[s]     = slotNode.getChild(0).createCopy();
                tree.removeChild(slotNode, nullptr);
                restoredAB = true;
            }
        }

        apvts.replaceState(tree);
        sanitizeLoadedParameters();
        if (!restoredAB)
        {
            abSnapshots[0] = apvts.copyState();
            abSnapshots[1] = apvts.copyState();
            abPresetIndices[0] = abPresetIndices[1] = currentPresetIndex;
            abCustomNames[0] = abCustomNames[1] = customPresetName;
        }
        abInitialized = true;
        lastInputGainDb.store(cp.inGain->load(std::memory_order_relaxed), std::memory_order_relaxed);
        pendingLinkedOutDeltaDb.store(0.0f, std::memory_order_relaxed);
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
