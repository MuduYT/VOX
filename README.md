# VOX – VoxCraft Audio Vocal Plugins (Windows VST3 & Standalone)

All-in-one analog-modeled & dynamic vocal lead production plugins built with **C++20** and **JUCE 8** for **Windows x64** (**VST3** & **Standalone**). FL Studio, Ableton Live, and Reaper are target hosts; interactive host validation is still pending.

---

## Included Plugins

### 1. VoxCraft Apex Vocal Suite (`SuiteSource/`)
Flagship all-in-one vocal lead suite featuring an instant **Easy / Expert Mode Switcher** (`EASY` 1-screen vocal command center for fast results + `EXPERT` 7-tab hardware rack), **integrated VoxCraft Pitch Pro**, **17 Chameleon Hardware Compressors**, **4-Band Phase-Compensated Multiband + OTT**, **6-Band Surgical Dyn-EQ**, **6 Super-Macros**, **A/B Compare**, and **`.voxpreset` User/Module Presets**:

- **Easy / Expert Dual Workflow**:
  - **Easy Mode (Default on new instances, persisted in DAW project state)**: Streamlined 3-step view with Preset Browser, 1-Click `Auto Analyze Vocal` (with silence/noise safety protection), Pitch Key/Scale + `Auto Key` + Retune Strength, Live 5-Stage Signal Chain Telemetry, I/O Meters, PDC Readout, and plain-language Super-Macro Guide.
  - **Expert Mode**: Full 7-tab hardware signal chain with every deep parameter and per-module preset menus.
- **APEX Preset Suite (in progress)**: Search/filter browser with stable preset IDs, favorites saved in project state, and ten Deutschrap style cores in Lead / Ad-lib / Double variants. The 16 original factory-program positions are retained. Hip-Hop, Trap, R&B, Emo-Rap, Hyperpop, Rage and Drill collections remain to be curated. Development artist references are not endorsements and require a commercial naming review.
- **0. Integrated VoxCraft Pitch Pro** (Tab 1, runs at host sample rate with dynamic PDC & zero-latency bypass):
  - Sub-cent YIN pitch detector + sibilant guard + Schmitt-trigger scale hysteresis + 12-grain COLA/TD-PSOLA glottal correlation engine, Formant Lock/Shift, Dual-Cavity Throat Length (50–200%), Natural & LFO Vibrato, Auto-Key, MIDI Target, and 2-Voice Diatonic Harmony.
- **1. Studio Vocal Noise Gate** (breath-safe hysteresis + live **Gate Detector & Open/Hold/Closed Trajectory Scope**).
- **2. Graphical 6-Band Surgical Dyn-EQ 6** (Pre/Post real-time FFT, draggable nodes, 12–48 dB/oct Low-Cut).
- **3. 4-Circuit Vocal Preamp** (`Brit-73 Class-A Iron`, `Velvet-610 Tube`, `German V76 Tube`, `Console 512 Discrete` + live **Input/Output Peak-Hold & Latching CLIP Monitor**).
- **4 & 9. Dual Stage De-Essers (Pre-Comp & Final Polish)** — **both** equipped with a live DSP-driven **De-Esser Detector Scope** (sibilance vs vowel-body reference, threshold, active log-frequency zone, rolling GR history & lookahead-aligned `S-Listen`).
- **5A. Slot A – 6-Model Fast FET Peak Compressor** (dynamic faceplate & meter morphing):
  - `FET-76 Black (LN)`, `FET-76 Blue Stripe`, `FET-76 Anniversary (AE)`, `Violet FET-77`, `Stress-8 Lab` (`NUKE`, `Dist 2 / Dist 3`), `Class-A FET III`.
- **5B. Slot B – 11-Model Character / Opto / Vari-Mu / VCA Leveler** (dynamic faceplate & VU morphing):
  - `Vari-660 Tube`, `Opto-2A Classic`, `Opto-2A Silver`, `Opto-2A Gray`, `Opto-3A Solid`, `Nordic CL-1B`, `Bronze TAN-VCA`, `Duo-1A Micro`, `SLX-Opto Studio`, `Seeker-LA mkI`, `Molotok-M`.
- **6. 4-Band Phase-Compensated Multiband Compressor + Vocal OTT** (`24 dB/oct` Allpass-Compensated Linkwitz-Riley, Upward + Downward dynamics, `OTT Vocal` mode, `Auto Learn`, phase-exact `Delta Listen`, always-visible per-band live dB readouts & Style Presets).
- **7 & 8. Mid-LC EQ-5 & Tube Program EQ-1A** (with exact biquad coefficient magnitude response display).
- **Parallel Send FX Bus with Automatic Vocal Ducking & True Tail Decay (<= 30s bounded)**:
  - Studio Micro-Doubler, 4-Mode Vintage Chorus (`BBD-60`, `Dim-D 320`, `Analog CE`, `Tri-Chorus`), BPM-Synced Ducking Delay, 8-Comb Plate / 80s Gated Reverb, and Concert / Octave Shimmer Hall.
- **10. Air-A Shimmer Exciter + Final Velvet Soft-Clip & True-Ceiling Lookahead Limiter**.
- **42 Module-Local Presets (13 modules)** + **1x / 2x / 4x Oversampling** + **I/O Auto-Link** + **A/B Compare**.

### 2. VoxCraft Pitch Pro (`PitchProSource/`)
Dedicated standalone/VST3 real-time vocal pitch, formant, throat & 2-voice harmony plugin (`Live ~11 ms` / `Studio HQ ~22 ms`).

### 3. Vox76-660 Master Strip (`Source/`)
Compact single-view vintage rack vocal channel strip.

---

## Build & Automated Test Instructions (Windows x64)

Build scripts automatically discover any installed Visual Studio C++ x64 toolchain (`VS 2022` / `VS 2026` / `BuildTools`), `CMake`, `CTest`, and `Ninja` via `vswhere.exe` or `PATH` (`setup_vs_env.bat`):

1. Ensure JUCE 8.0.6 is cloned in `external/JUCE`.
2. Run **`build_all.bat`** to configure, build all 3 plugins (`VST3` + `Standalone`), and execute all automated `CTest` suites (`Vox76660Tests`, `PitchProTests`, `ApexSuiteTests`).
   - Use `build_fast.bat` for incremental builds or `ctest --test-dir build -C Release --output-on-failure` to re-run tests.
3. Run **`Install_VST3_FL_Studio.bat`** to copy all 3 compiled `.vst3` bundles from `Release_VST3/` into `C:\Program Files\Common Files\VST3`.
