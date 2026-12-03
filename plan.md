# VOX APEX – Roadmap & Verification Status

## Implemented & Automated Verification Complete

### 1. Core Stability, Thread-Safety, Tail Semantics & Click-Free Transitions
- **Pitch Pro v2.0 Click-Free DSP (`VoxPitchProEngine.h`)**:
  - 12-grain COLA + center-to-center glottal waveform correlation TD-PSOLA (`alignCenterPhaseCorr`), fundamental-isolated epoch tracker (`~1.48 * f0`), 3-point median filter, sibilant HF guard, Schmitt-trigger scale hysteresis (`+-13 ct`), 4-point Hermite cubic resampling, and continuous sibilant-preserving unity path. Synthetic tests cover pitch offsets, note-boundary jitter, consonant/noise phrases, HQ changes and irregular blocks; this does not establish sound quality on real singers.
- **Lock-Free `PitchTraceFIFO`**:
  - Packed 64-bit `std::atomic<uint64_t>` slots with monotonic single-producer `writeCount` and atomic `clearSeq` epoch reset (`static_assert(is_always_lock_free)`). Verified by multi-threaded producer/consumer/reset stress test.
- **Parallel FX Tail Ring-Out, Send=0 Drain & 30s Host Bound (`ParallelDuckingSpaceFX.h`, `ParallelModulationFX.h`)**:
  - `Bypass` stops new input feed while letting existing Delay/Reverb/Hall tails ring out naturally.
  - `Send = 0` mutes output smoothly while draining internal tanks to true zero (prevents frozen ghost audio when raising Send later).
  - Delay buffer expanded to `3.1s` with dynamic `RT60 <= 28s` feedback cap matching `ApexVocalSuiteProcessor::getTailLengthSeconds() == 30.0s`.
- **Dropout-Free Live Switching & PDC Consistency (`ApexProcessor.cpp`)**:
  - Dual-tap fractional `dryDelayLine` crossfade + continuous `drySample` crossfade during `Oversampling (1x/2x/4x)`, `Pitch Bypass`, and `Live/HQ` switches; synthetic tests exercise multi-rate and irregular-block transitions. DAW-reported PDC during live automation remains a host-QA item.
  - Out-of-range deserialized parameter values clamped safely via `sanitizeLoadedParameters()`.

### 2. Vocal Telemetry Scopes, Auto-Analyze Hardening & Readability
- **`AutoVocalAnalyzer` Safety (`AutoVocalAnalyzer.h`)**:
  - Validates active duration, level (`> -54 dBFS`), and vocal core band (`145-3500 Hz`) plus crest factor. Rejects digital silence, hiss, and sub-rumble without overwriting user settings, displaying clear status feedback.
- **Pre-De-Esser & Final De-Esser Live Scopes (`DeEsserScopeComponent.h`)**:
  - Both Stage 4 (`PRE DE-ESSER`) and Stage 9 (`FINAL DE-ESSER`) now feature live DSP-driven sibilance vs body reference, threshold, log-frequency zone, rolling GR history, and `S-Listen` indicator.
- **Gate & Preamp Telemetry (`StageTelemetryScopes.h`)**:
  - `GateScopeComponent`: live `OPEN / HOLD / CLOSED` state badge, detector vs open/hysteresis markers, and rolling attenuation trajectory.
  - `PreampTelemetryComponent`: input/output peak-hold bars (`dB pk`), harmonic THD bar, and prominent latching `! CLIP !` indicator (click to clear).
- **Visible Macro Mapping & Multiband Live Status**:
  - Bottom Super-Macros console displays target modules and live effective multiplier (`0.00x .. 1.90x`) beneath all 6 knobs.
  - `MultibandCompComponent` displays live per-band dB gain on all 4 band buttons plus a live 4-band dB + `OTT %` summary pill in the top bar.

### 3. Easy / Expert Dual Mode (`SimpleVocalViewComponent.h`)
- Header `EASY | EXPERT` switcher using identical APVTS parameters and DSP engine.
- Non-automatable mode flag (`isSimpleMode()` / `setSimpleMode()`), defaulting to **Easy Mode** on new instances and persisted in DAW session state (`uiSimpleMode`).
- Easy Mode combines Style/Preset selection, 1-click `Auto Analyze` with status banner, 5-stage live chain telemetry, Pitch Pro Key/Scale + `Auto Key` + live Note/Cents tuner + Retune/Flex/Throat controls, I/O gain + PDC readout, and a plain-language 6-Macro guide.

### 4. Automated CTest Pipeline & Portable Windows Delivery
- `CMakeLists.txt` registers `Vox76660Tests` (`Tests/DSPTests.cpp`), `PitchProTests`, and `ApexSuiteTests` via `enable_testing()` / `CTest`.
- `setup_vs_env.bat` decouples all `.bat` build scripts from hardcoded Visual Studio paths via `vswhere.exe` + `PATH` discovery; `build_all.bat` compiles all targets and runs `CTest` automatically.
- `README.md` scoped accurately to Windows x64 VST3 & Standalone (FL Studio, Ableton Live, Reaper).

### 5. Preset Suite – Phase 1
- Added a full-canvas searchable browser with genre, role, artist-reference/tag filters, favorites, and save/import/listing for user `.voxpreset` files.
- Preserved legacy factory program indices 0–15 and added 10 Deutschrap style cores with Lead / Ad-lib / Double variants (program indices 16–45).
- Added stable string IDs and project-persisted favorites without adding automatable parameters. Existing APVTS parameter IDs remain unchanged.
- Artist names are development-only sound references at the user's request; commercial naming/rights review remains a release requirement.

## Remaining Manual / Host QA Items
- Interactive live-listening, mouse/popup checks and project/automation roundtrips inside FL Studio, Ableton Live, and Reaper remain outstanding. The user's project vocal takes and Looperman acapella have now been rendered through all 46 global presets using each file's loudest two-second window; this is a technical check, not a full-length listening judgment or DAW offline-render test.
- The provided test material is the stitched-take FL project (current takes recorded on the budget USB mic) plus the user-identified Looperman clip. The user's NT1-A is unavailable for this round; confirm the Looperman license before any distribution or public demo.
- Remaining preset-library work: add ten core presets each for Hip-Hop, Trap, R&B, Emo-Rap, Hyperpop, Rage and Drill, then tune the full library against approved real-vocal references.
- The EQP-1A response test compares DSP and curve values at all 84 selector combinations, but actual interactive selector changes in a plugin window still need manual verification. PitchTraceFIFO stress tests passed; no ThreadSanitizer run or DAW-level race audit was performed.
- No allocator/lock instrumentation has been run on the audio callback. The current evidence is code inspection plus DSP tests, not a hard real-time audit.
- Optional future expansion: user-saveable per-module presets and macOS AU/VST3 build once a macOS runner/signing setup is added.

## Verification Log (2026-12-03)
- Windows x64 Release build (`build_all.bat`, Visual Studio 2026 + Ninja): all three plugin families built for VST3 and Standalone, and all test executables compiled.
- CTest: `Vox76660Tests`, `ApexSuiteTests`, and `PitchProTests` passed (3/3).
- `ApexSuiteTests` additionally passed direct execution with 15 UI PNG snapshots rendered under `%LOCALAPPDATA%\Temp\opencode\apex-preset-suite-final`; representative Easy, Preset Suite, Gate, Compressor and OTT views were inspected.
- Vocal corpus run: 230 WAV/preset combinations (46 global presets × four best-sung user takes + Looperman acapella), loudest 2-second window per WAV. No non-finite samples or samples above 0 dBFS. Report: `%LOCALAPPDATA%\Temp\opencode\rudererraw-preset-corpus.csv`.
- Corpus review found the old `Init / Neutral` program inherited the Chart Pop baseline and attenuated vocals by about 12 dB. It now resets to defaults, bypasses the tonal/dynamics/effects modules and keeps only the clean true-ceiling limiter active. Its 5-source rerun had no non-finite or over-unity samples; the 1x unity-path regression test passes.
- VST3 bundles were copied from the verified build outputs into `Release_VST3`; SHA-256 hashes of all three plugin binaries matched their build outputs.
- `git diff --check` passed (Git emitted only line-ending conversion warnings).
- During verification, the Apex test's large stack frame was fixed by heap-allocating test processor instances. A JUCE-8-incompatible message-loop call was removed by setting initial parameters before `prepareToPlay`. The FX Send=0 assertion now measures after its intentional smoothing ramp; observed settled mute peak was 0 and re-enabled ghost peak was `3.75e-5`.
