# VOX – VoxCraft Audio Vocal Plugins (VST3 & Standalone)

All-in-one analog-modeled & dynamic vocal mixing/mastering VST3 plugins built with **C++20** and **JUCE 8** for **FL Studio**, **Ableton Live**, **Logic**, **Reaper**, and other VST3 DAWs.

## Included Plugins

### 1. VoxCraft Apex Vocal Suite (`SuiteSource/`)
Flagship 6-tab all-in-one vocal chain with **Dynamic Hardware Chameleon UI** (faceplate, meter, knobs & switches morph per loaded compressor), **4-Band Phase-Compensated Multiband + OTT**, **Surgical 6-Band Dyn-EQ**, **Super-Macros**, **A/B Compare**, and **Custom `.voxpreset` Bank**:

- **Smart Auto-Vocal-Analyze** (lock-free 2.6s input, gate, EQ, de-esser & compressor calibration)
- **Studio Vocal Noise Gate** (breath-safe hysteresis)
- **Graphical 6-Band Surgical Dyn-EQ 6** (Pre/Post real-time FFT, draggable nodes, automation-gesture safe, 12–48 dB/oct Low-Cut)
- **4-Circuit Vocal Preamp** (`Brit-73 Class-A Iron`, `Velvet-610 Tube`, `German V76 Tube`, `Console 512 Discrete`)
- **Pre-Comp Gentle De-Esser** + **Final Polish De-Esser** (with lookahead-aligned `S-Listen`)
- **Live Final De-Esser Scope** (sibilance detector vs threshold, vowel-body reference, active frequency zone, GR history & `S-Listen` state)
- **Per-Module Preset Menus** for EQ, both de-essers, preamp, both compressors, multiband/OTT, Air-A, doubler/chorus, delay, reverb & hall (module-scoped, automation-safe recall)
- **Slot A – 6-Model Fast FET Peak Compressor** (with per-model faceplate & VU/LED morphing):
  - `FET-76 Black (LN)`, `FET-76 Blue Stripe`, `FET-76 Anniversary (AE)` (`2:1` + `10ms Slow Att`), `Violet FET-77` (`Dual Mono`), `Stress-8 Lab` (`NUKE`, `Dist 2 / Dist 3`, `6kHz Band Emph`, Multi-LED THD Redline), `Class-A FET III` (`1.5:1..10:1` + `Compex Auto-Release`)
- **Slot B – 11-Model Character / Opto / Vari-Mu / VCA Leveler** (with per-model faceplate, controls & VU morphing):
  - `Vari-660 Tube`, `Opto-2A Classic`, `Opto-2A Silver`, `Opto-2A Gray`, `Opto-3A Solid`, `Nordic CL-1B`, `Bronze TAN-VCA` (`SHMod` + `Auto-Rel`), `Duo-1A Micro` (2-Knob + `DEEP / RELAXED / NEGATIVE / DUAL MONO`), `SLX-Opto Studio` (`Flat / Fat 1 / Fat 2` + `OVERFLOW` LED), `Seeker-LA mkI` (Feedback Opto + `Clean / Tube / Iron` Mojo), `Molotok-M` (`Alpha / Sigma` S-Attack + `Mid/Side`)
- **4-Band Phase-Compensated Multiband Compressor + Vocal OTT** (`24 dB/oct` Allpass-Compensated Linkwitz-Riley, Upward + Downward dynamics, `OTT Vocal` mode, `Depth %` & `Time %`, `Auto Learn`, phase-exact `Delta Listen`, Per-Band Solo/Bypass & Style Presets)
- **Mid-LC EQ-5** & **Tube Program EQ-1A**
- **Internal Parallel Send FX Bus with Automatic Vocal Ducking**: Studio Micro-Doubler, 4-Mode Vintage Chorus (`BBD-60`, `Dim-D 320`, `Analog CE`, `Tri-Chorus`), BPM-Synced Ducking Delay, 8-Comb Modulated Gold Plate / 80s Gated Reverb, and Concert / Dual-Grain Octave Shimmer Hall
- **Air-A Shimmer Exciter** + **Velvet Soft-Clip & Brickwall Limiter**
- **1x (Zero Latency) / 2x / 4x Oversampling** + **I/O Auto-Link** + **A/B State Compare** + **Save/Load `.voxpreset`**

### 2. Vox76-660 Master Strip (`Source/`)
Compact single-view vintage rack channel strip.

## Build Instructions (Windows x64)

1. Ensure JUCE 8 is cloned in `external/JUCE`.
2. Run `build.bat` (builds all plugins & tests) or `build_suite.bat` using Visual Studio C++ Build Tools & Ninja.
3. Run `Install_VST3_FL_Studio.bat` to copy the compiled `.vst3` bundles into `C:\Program Files\Common Files\VST3` (or `Release_VST3/`).
