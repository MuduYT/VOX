# VOX – VoxCraft Audio Vocal Plugins (VST3 & Standalone)

All-in-one analog-modeled vocal mixing & mastering VST3 plugins built with **C++20** and **JUCE 8** for **FL Studio** and other VST3 DAWs.

## Included Plugins

### 1. VoxCraft Apex Vocal Suite (`SuiteSource/`)
Flagship all-in-one vocal chain with Vintage Hardware styling, Syrup-style Super-Macros, and an interactive FabFilter Pro-Q 4 style graphical dynamic EQ:
- **Auto-Vocal-Analyze** smart input & threshold calibration
- **Studio Vocal Noise Gate** (breath-safe hysteresis)
- **Graphical 6-Band Dynamic Pro-EQ 4** (Pre/Post real-time FFT, draggable nodes, 12–48 dB/oct Low-Cut, 200–300 Hz Mud & 500 Hz Dynamic Anti-Box)
- **4-Circuit Vocal Preamp** (`1073 Class-A Iron`, `UA 610 Tube`, `Telefunken V76`, `API 512c`)
- **Pre-Comp Gentle De-Esser** + **Final Polish De-Esser** (with `S-Listen`)
- **FET 1176 Fast Peak Catcher** (`Rev E Blackface`, `Rev A Blue Stripe`, `ALL` British Mode + Analog VU Meter)
- **6-Model Slow Vocal Glue Leveler** (`Fairchild 660`, `LA-2A Tube`, `LA-2A Silver`, `LA-2A Gray`, `UREI LA-3A`, `Tube-Tech CL 1B` + Analog VU Meter)
- **Pultec MEQ-5** & **Pultec EQP-1A**
- **Internal Parallel Send FX Bus with Automatic Vocal Ducking**: H3000 Studio Doubler, 4-Mode Vintage Chorus (`Juno-60 BBD`, `Dimension D`, `Boss CE-1`, `Tri-Chorus`), BPM-Synced Tape/Ping-Pong Delay, EMT 140 Plate / 80s Gated Reverb, and Lexicon 224 / Shimmer Vocal Hall
- **Dolby-Style Air Shimmer** + **Velvet Soft-Clip & Brickwall Limiter**
- **1x (Zero Latency) / 2x / 4x Oversampling** + **I/O Auto-Link**

### 2. Vox76-660 Master Strip (`Source/`)
Compact single-view vintage rack channel strip (`Cleanup EQ -> 1073/610 Preamp -> Pre De-Esser -> FET 1176 -> Fairchild 660 -> Pultec MEQ-5 -> Pultec EQP-1A -> Final De-Esser`).

## Build Instructions (Windows x64)

1. Clone JUCE 8.0.6 into `external/JUCE`:
   ```bash
   git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git external/JUCE
   ```
2. Run `build.bat` (builds both plugins) or `build_suite.bat` (builds Apex Vocal Suite + tests) using Visual Studio C++ Build Tools & Ninja.
3. Run `Install_VST3_FL_Studio.bat` to install the compiled `.vst3` bundles into `C:\Program Files\Common Files\VST3`.
