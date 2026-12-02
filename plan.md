# VoxCraft implementation roadmap

## Delivered

### Signal handling & metering (earlier iteration)
- Pitch Pro: smoothed dry/processed and bypass hand-offs; regression test for
  sample-step clicks on retune and bypass transitions.
- Gate: open/closed state and detector level next to attenuation.
- Preamp: separate drive/output peak metering plus clip indication.
- De-essers: sibilance detector level in addition to gain reduction.
- Four extra vocal-chain factory presets and two extra multiband styles.
- Macro knobs carry tooltips describing what they scale.
- Delay, reverb and hall ducking meters show the current reduction in dB.

### EQP-1A curve, de-esser scope, module presets (this iteration)
- EQP-1A: the editor curve is now evaluated from the actual DSP coefficients
  (`BiquadFilter::getMagnitudeDb` via `PultecEQP1A::getMagnitudeResponseDb`).
  The previous approximation used a wrong 5/10/12 kHz attenuator table and
  Gaussian bells; the display now matches the audio at every selector position
  (verified within 0.07 dB across all 84 low/high/atten combinations).
- Final de-esser: dedicated live scope showing sibilance detector level against
  threshold, vowel-body reference, the active filter zone on a log frequency
  axis, a rolling gain-reduction history with peak hold and the S-Listen state.
  All values come from DSP meters, not from knob positions.
- Per-module preset menus for Dyn-EQ 6, both de-essers, preamp, FET and
  character compressors, multiband/OTT, Air-A, doubler, chorus, delay, reverb
  and hall (42 presets). Recall uses host gestures, writes only that module's
  parameter IDs, and is covered by isolation, determinism and A/B tests.

## Next iterations

1. **Pitch Pro validation in a host**
   - Reproduce the reported clicks in a DAW across sample rates, buffer sizes
     and fast note changes. Correct only after a concrete reproduction and keep
     latency/PDC reporting intact.
   - Extend tests beyond the synthetic crossfade case: pitch changes,
     consonants/noise, HQ toggling and longer signals.

2. **De-esser completion**
   - Add the same detector scope to the pre-de-esser module; its current panel
     width has no free area, so it needs a layout change first.
   - Add listening-based DSP tests for sibilants, vowels, S-Listen and
     mode/frequency switches on both stages.

3. **Preset library**
   - Extend and audition the module and full-chain libraries with recorded male,
     female, rap, sung and spoken material; verify every recall is reproducible.
   - Optional: user-saveable module presets (currently factory-only).

4. **Readability of existing displays**
   - Gate: threshold and hold markers plus an open/close trajectory.
   - Preamp: emphasise the clip lamp and add peak hold.
   - Macros: expandable mapping of affected modules with effective values.
   - Multiband: check whether band GR/OTT state can be read without switching
     between the band and global controls.

5. **Air-A and parallel FX**
   - Define the requested Air-A controls and signal flow before adding
     parameters with stable IDs.
   - Add doubler/chorus, delay, reverb and hall presets without altering the
     existing DSP; cover stereo symmetry, peaks, clicks and bypass.

## Acceptance criteria

- Pitch Pro produces finite audio and no discontinuity above the defined test
  threshold during retune, voiced/unvoiced and bypass transitions.
- Meters and curves describe the actual DSP state, never a requested parameter
  value.
- Factory recall, A/B and user presets remain deterministic and DAW-safe.
- Module presets never touch parameters outside their own module and never
  modify the inactive A/B slot.
- No parameter ID changes for existing DAW sessions; the audio thread stays free
  of allocations, locks and GUI calls.
