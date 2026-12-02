#pragma once
#include "../../Source/DSP/BiquadFilter.h"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace pitchdsp
{

// Lock-free scrolling pitch telemetry frame for the real-time Pitch Graph UI
struct PitchTracePoint
{
    float inputMidi     = 0.0f; // Continuous MIDI note (e.g. 60.23 = C4 +23 cents)
    float targetMidi    = 0.0f; // Quantized target MIDI note
    float correctedMidi = 0.0f; // Actual applied pitch after Retune/Flex/Humanize/Vibrato
    float confidence    = 0.0f; // 0 = unvoiced/silence, 1 = strong voiced pitch
};

class PitchTraceFIFO
{
public:
    static constexpr int kCapacity = 512;

    void reset() noexcept
    {
        writeIdx.store(0, std::memory_order_relaxed);
        for (auto& pt : ring) pt = {};
    }

    void push(const PitchTracePoint& pt) noexcept
    {
        const int w = writeIdx.load(std::memory_order_relaxed);
        ring[static_cast<size_t>(w % kCapacity)] = pt;
        writeIdx.store(w + 1, std::memory_order_release);
    }

    // Copies the most recent `count` points in chronological order (oldest -> newest)
    int copyLatest(PitchTracePoint* dst, int count) const noexcept
    {
        const int w = writeIdx.load(std::memory_order_acquire);
        const int avail = std::min(w, std::min(count, kCapacity));
        const int start = w - avail;
        for (int i = 0; i < avail; ++i)
            dst[i] = ring[static_cast<size_t>((start + i) % kCapacity)];
        return avail;
    }

private:
    std::array<PitchTracePoint, kCapacity> ring {};
    std::atomic<int> writeIdx { 0 };
};

// ============================================================================
// VoxCraft Pitch Pro Engine
// Pro Real-Time Vocal Pitch Correction, Formant & Throat Modeling + 2-Voice Harmony
// - YIN Pitch Detector with parabolic sub-cent interpolation & octave-jump guard
// - Voiced / Unvoiced consonant protection (sibilants/plosives pass clean without warble!)
// - Dual Latency Mode: Live Mode (~10.7 ms @48k) & Studio HQ Mode (~21.3 ms @48k)
// - TD-PSOLA pitch-synchronous synthesis:
//     * Natural Formant Preservation (zero chipmunk/monster artifacts!)
//     * Independent Formant Shift (-12..+12 st) & Throat Length (50%..200%)
//     * Classic Mode (iconic hard-stepped formant-coupled 2000s pitch lock)
// - Retune Speed (0..400 ms), Flex-Tune, Humanize, Natural Vibrato & LFO Vibrato
// - 12 Keys x 10 Scales + 12-bit Custom Note Mask + MIDI Note Target + Auto-Key Detector
// - 2-Voice Scale-Aware Diatonic Harmony / Octave Layer with Stereo Spread
// - ZERO heap allocations in audio processing (100% real-time safe!)
// ============================================================================
class VoxPitchProEngine
{
public:
    enum VoiceType
    {
        Soprano   = 0,
        AltoTenor = 1,
        LowMale   = 2,
        FullRange = 3
    };

    enum ScaleType
    {
        Chromatic = 0,
        Major,
        NaturalMinor,
        HarmonicMinor,
        MelodicMinor,
        PentatonicMaj,
        PentatonicMin,
        Blues,
        Dorian,
        Mixolydian
    };

    // Harmony interval selector indices
    // 0=Off, 1=-12st, 2=-7st(5th dn), 3=-5st(4th dn), 4=-3rd(scale), 5=+3rd(scale), 6=+4th(scale), 7=+5th(scale), 8=+12st
    struct Params
    {
        bool  bypass        = false;
        bool  hqMode        = false; // false = Live Low-Latency (~11ms), true = Studio HQ (~21ms)
        int   voiceType     = AltoTenor;

        int   keyRoot       = 0;     // 0=C .. 11=B
        int   scaleType     = Major; // 0..9
        uint16_t customNoteMask = 0x0FFF; // Bit 0=C .. Bit 11=B (1=allowed, 0=bypassed/removed)
        bool  useCustomMask = false; // If true, intersects/overrides scale with customNoteMask

        float retuneSpeedMs = 20.0f; // 0..400 ms (0 = instant hard-tune)
        float flexTune      = 0.25f; // 0..1 relaxes pull during expressive slides/scoops
        float humanize      = 0.20f; // 0..1 preserves natural pitch drift on sustained notes
        bool  classicMode   = false; // Hard-stepped 2000s pitch-lock + formant-coupled retro timbre

        float transposeSemi = 0.0f;  // -12..+12 semitones
        float detuneCents   = 0.0f;  // -50..+50 cents

        bool  formantPreserve = true;
        float formantShiftSt  = 0.0f; // -12..+12 semitones independent vocal formant shift
        float throatLengthPct = 100.0f;// 50..200% vocal tract length (100% = neutral, >100% = deeper throat)

        float naturalVibrato  = 0.0f; // -1.0 (flatten singer vibrato) .. 0 (preserve) .. +1.0 (exaggerate)
        float vibRateHz       = 5.4f; // 2.0..9.0 Hz synth vibrato LFO
        float vibDepthCents   = 0.0f; // 0..100 cents synth vibrato depth
        float vibOnsetMs      = 220.0f;// 0..1000 ms vibrato delay on sustained notes

        bool  midiTargetMode  = false; // Follow incoming MIDI notes as pitch target
        int   harm1Interval   = 0;     // 0..8
        int   harm2Interval   = 0;     // 0..8
        float harmMix         = 0.0f;  // 0..1 parallel harmony mix
        float harmSpread      = 0.85f; // 0..1 stereo width of harmony voices

        float mix             = 1.0f;  // 0..1 dry/wet
        float outputDb        = 0.0f;  // -12..+12 dB
    };

    static uint16_t getScaleMask(int root, int scaleType) noexcept
    {
        static constexpr uint16_t kBaseMasks[10] = {
            0x0FFF, // Chromatic:      all 12
            0x0AB5, // Major:          0,2,4,5,7,9,11
            0x05AD, // Natural Minor:  0,2,3,5,7,8,10
            0x09AD, // Harmonic Minor: 0,2,3,5,7,8,11
            0x0AAD, // Melodic Minor:  0,2,3,5,7,9,11
            0x0295, // Pentatonic Maj: 0,2,4,7,9
            0x04A9, // Pentatonic Min: 0,3,5,7,10
            0x04E9, // Blues:          0,3,5,6,7,10
            0x06AD, // Dorian:         0,2,3,5,7,9,10
            0x06B5  // Mixolydian:     0,2,4,5,7,9,10
        };
        const uint16_t base = kBaseMasks[std::clamp(scaleType, 0, 9)];
        const int r = ((root % 12) + 12) % 12;
        uint16_t rotated = 0;
        for (int i = 0; i < 12; ++i)
            if ((base >> i) & 1u)
                rotated |= static_cast<uint16_t>(1u << ((i + r) % 12));
        return rotated;
    }

    void prepare(double newSampleRate) noexcept
    {
        sampleRate = std::max(newSampleRate, 8000.0);
        // Live mode ~10.7 ms, HQ mode ~21.3 ms (capped to fixed ring size)
        liveLatencySamples = std::clamp(static_cast<int>(std::round(0.0110 * sampleRate)), 256, 2048);
        hqLatencySamples   = std::clamp(static_cast<int>(std::round(0.0220 * sampleRate)), 512, 4096);

        preHpf.makeHighPass(sampleRate, 60.0, 0.707);
        preLpf.makeLowPass(sampleRate, 1300.0, 0.707);
        smoothCoeff = static_cast<float>(std::exp(-1.0 / (0.008 * sampleRate)));
        // A short equal-power-style hand-off prevents a discontinuity when the
        // voiced gate, a correction target or bypass changes at block edges.
        // This is deliberately independent from Retune Speed: hard tune may be
        // fast, but the renderer must never jump from dry to an empty grain.
        renderBlendCoeff = static_cast<float>(std::exp(-1.0 / (0.012 * sampleRate)));
        vibSlowSmooth = static_cast<float>(std::exp(-1.0 / (0.085 * sampleRate))); // ~2 Hz trend for Natural Vibrato!
        throatFilter.reset();

        reset();
    }

    int getLatencySamples(bool hqMode) const noexcept
    {
        return hqMode ? hqLatencySamples : liveLatencySamples;
    }

    void reset() noexcept
    {
        inRing[0].fill(0.0f);
        inRing[1].fill(0.0f);
        detRing.fill(0.0f);
        writePos = 0;
        totalSamples = 0;
        nextEpochPos = 0.0;
        pitchMarks.fill(0.0);
        pmWriteIdx = 0;
        pmCount = 0;
        hopCounter = 0;
        traceCounter = 0;

        for (int v = 0; v < 3; ++v)
        {
            voices[v].reset();
        }

        preHpf.reset();
        preLpf.reset();
        throatFilter.reset();
        cachedThroat = -1.0f;

        detectedFreqHz = 220.0f;
        detectedMidi   = 57.0f;
        targetMidi     = 57.0f;
        smoothedOutMidi = 57.0f;
        slowTrendMidi  = 57.0f;
        lastTargetNoteInt = 57;
        noteHoldSec    = 0.0f;
        voicedConfidence = 0.0f;
        smoothedVoiced = 0.0f;
        vibPhase = 0.0;
        activeMidiNote = -1;
        smoothedOutLin = 1.0f;
        smoothedMix    = 1.0f;
        smoothedPsolaBlend = 0.0f;
        smoothedBypassBlend = 1.0f;

        meterInputMidi.store(0.0f, std::memory_order_relaxed);
        meterTargetMidi.store(0.0f, std::memory_order_relaxed);
        meterCorrectionCents.store(0.0f, std::memory_order_relaxed);
        meterVoiced.store(0.0f, std::memory_order_relaxed);
        traceFifo.reset();

        keyDetectReq.store(false, std::memory_order_relaxed);
        keyDetecting.store(false, std::memory_order_relaxed);
        keyDetectReady.store(false, std::memory_order_relaxed);
        keyDetectProgress.store(0.0f, std::memory_order_relaxed);
        resetKeyDetectState();
    }

    // Feed MIDI notes on the audio thread (monophonic last-note priority)
    void handleMidiNoteOn(int midiNote) noexcept
    {
        if (midiNote >= 24 && midiNote <= 108)
        {
            heldMidiNotes[static_cast<size_t>(midiNote)] = true;
            activeMidiNote = midiNote;
        }
    }

    void handleMidiNoteOff(int midiNote) noexcept
    {
        if (midiNote >= 24 && midiNote <= 108)
        {
            heldMidiNotes[static_cast<size_t>(midiNote)] = false;
            if (activeMidiNote == midiNote)
            {
                activeMidiNote = -1;
                for (int n = 108; n >= 24; --n)
                {
                    if (heldMidiNotes[static_cast<size_t>(n)])
                    {
                        activeMidiNote = n;
                        break;
                    }
                }
            }
        }
    }

    void clearMidiNotes() noexcept
    {
        heldMidiNotes.fill(false);
        activeMidiNote = -1;
    }

    // Lock-free Auto-Key Detector API (GUI triggers atomic flag, audio thread analyzes ~3.5s)
    void startAutoKeyDetect() noexcept
    {
        keyDetectReady.store(false, std::memory_order_relaxed);
        keyDetectProgress.store(0.01f, std::memory_order_relaxed);
        keyDetecting.store(true, std::memory_order_relaxed);
        keyDetectReq.store(true, std::memory_order_release);
    }

    bool isAutoKeyDetecting() const noexcept { return keyDetecting.load(std::memory_order_relaxed); }
    float getAutoKeyProgress() const noexcept { return keyDetectProgress.load(std::memory_order_relaxed); }

    bool popDetectedKey(int& outRoot, int& outScaleType) noexcept
    {
        if (!keyDetectReady.exchange(false, std::memory_order_acq_rel))
            return false;
        outRoot      = detectedKeyRoot;
        outScaleType = detectedKeyScale;
        return true;
    }

    // Live UI Metering & Graph Accessors
    float getInputMidi() const noexcept       { return meterInputMidi.load(std::memory_order_relaxed); }
    float getTargetMidi() const noexcept      { return meterTargetMidi.load(std::memory_order_relaxed); }
    int   getTargetMidiNote() const noexcept  { return static_cast<int>(std::round(meterTargetMidi.load(std::memory_order_relaxed))); }
    float getDetectedHz() const noexcept      { const float m = getInputMidi(); return m > 1.0f ? 440.0f * std::pow(2.0f, (m - 69.0f) / 12.0f) : 0.0f; }
    float getCorrectionCents() const noexcept { return meterCorrectionCents.load(std::memory_order_relaxed); }
    float getVoicedLevel() const noexcept     { return meterVoiced.load(std::memory_order_relaxed); }
    PitchTraceFIFO& getTraceFifo() noexcept   { return traceFifo; }

    void process(float* left, float* right, int numSamples, const Params& p) noexcept
    {
        float* ptrs[2] = { left, right };
        process(ptrs, right != nullptr ? 2 : 1, numSamples, p);
    }

    void process(float* const* channels, int numChannels, int numSamples, const Params& p) noexcept
    {
        if (numChannels <= 0 || numSamples <= 0)
            return;

        const int chCount = std::min(numChannels, 2);
        const int latency = getLatencySamples(p.hqMode);

        if (keyDetectReq.exchange(false, std::memory_order_acq_rel))
        {
            resetKeyDetectState();
            keyDetecting.store(true, std::memory_order_release);
        }

        // Update subtle vocal-tract throat resonance filter only when Throat Length changes
        const float clampedThroat = std::clamp(p.throatLengthPct, 50.0f, 200.0f);
        if (std::abs(clampedThroat - cachedThroat) > 0.5f)
        {
            cachedThroat = clampedThroat;
            const double throatNorm = (static_cast<double>(clampedThroat) - 100.0) / 100.0; // -0.5..+1.0
            if (std::abs(throatNorm) > 0.02)
                throatFilter.makePeak(sampleRate, 950.0 / (1.0 + 0.35 * throatNorm), 1.1, throatNorm * 2.8);
            else
                throatFilter.setBypass();
        }

        const uint16_t activeMask = p.useCustomMask
            ? (p.customNoteMask != 0 ? p.customNoteMask : static_cast<uint16_t>(0x0FFF))
            : getScaleMask(p.keyRoot, p.scaleType);

        const float targetOutLin = voxdsp::dbToLinF(p.outputDb);
        const float targetMix    = std::clamp(p.mix, 0.0f, 1.0f);
        const int analysisHop    = p.hqMode ? 128 : 96;
        const int traceHop       = std::max(128, static_cast<int>(sampleRate / 55.0));

        // Compute formant playback rate inside each TD-PSOLA grain
        // Classic Mode couples formants directly to pitch ratio (retro 2000s sound!);
        // Normal Formant-Preserving mode keeps grain read rate = 1.0 * formantShift / throatScale!
        const float throatScale = clampedThroat * 0.01f; // 0.5..2.0
        const float baseFormantRate = std::clamp(
            std::pow(2.0f, p.formantShiftSt / 12.0f) / throatScale, 0.45f, 2.25f);

        const float retuneSec = std::max(0.0005f, p.retuneSpeedMs * 0.001f);
        const double vibInc   = std::clamp(static_cast<double>(p.vibRateHz), 1.5, 10.0) / sampleRate;
        const float dtSec     = 1.0f / static_cast<float>(sampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = channels[0][i];
            const float inR = (chCount > 1) ? channels[1][i] : inL;
            const float mono = 0.5f * (inL + inR);

            // Store audio into circular input ring buffers
            inRing[0][static_cast<size_t>(writePos)] = inL;
            inRing[1][static_cast<size_t>(writePos)] = inR;

            // Band-limited mono stream for ultra-clean YIN pitch detection (60 Hz .. 1300 Hz)
            const float detSample = preLpf.processSample(0, preHpf.processSample(0, mono));
            detRing[static_cast<size_t>(writePos)] = detSample;

            // Latency-aligned dry signal (for seamless bypass & unvoiced consonant pass-through!)
            const int dryIdx = (writePos - latency + kRingSize) & kRingMask;
            const float dryL = inRing[0][static_cast<size_t>(dryIdx)];
            const float dryR = inRing[1][static_cast<size_t>(dryIdx)];

            // 1. Periodic YIN Pitch Analysis
            if (++hopCounter >= analysisHop)
            {
                hopCounter = 0;
                runYinPitchAnalysis(p.voiceType, p.hqMode);

                // Accumulate voiced pitch class into Auto-Key histogram when active
                if (keyDetecting.load(std::memory_order_acquire))
                    accumulateAutoKey(analysisHop);
            }

            // 2. Smooth Voicing Gate & Target Pitch Computation
            const float vCoeff = (voicedConfidence > smoothedVoiced) ? 0.96f : 0.992f;
            smoothedVoiced = vCoeff * smoothedVoiced + (1.0f - vCoeff) * voicedConfidence;

            float desiredTargetMidi = detectedMidi;
            if (p.midiTargetMode && activeMidiNote >= 0)
            {
                desiredTargetMidi = static_cast<float>(activeMidiNote);
            }
            else if (voicedConfidence > 0.25f)
            {
                desiredTargetMidi = quantizeMidiToMask(detectedMidi, activeMask);
            }
            targetMidi = desiredTargetMidi;

            // Track how long singer stays on the same target note (for Humanize & Vibrato Onset!)
            const int tgtInt = static_cast<int>(std::round(targetMidi));
            if (tgtInt == lastTargetNoteInt && smoothedVoiced > 0.35f)
                noteHoldSec = std::min(5.0f, noteHoldSec + dtSec);
            else
            {
                lastTargetNoteInt = tgtInt;
                noteHoldSec = 0.0f;
            }

            // Extract Natural Singer Vibrato component (deviation around ~2 Hz trend)
            slowTrendMidi = vibSlowSmooth * slowTrendMidi + (1.0f - vibSlowSmooth) * detectedMidi;
            const float naturalVibDelta = std::clamp(detectedMidi - slowTrendMidi, -1.5f, 1.5f);

            // Flex-Tune & Humanize speed modulation (disabled in Classic Hard-Tune Mode!)
            float effRetuneSec = p.classicMode ? (retuneSec * 0.25f) : retuneSec;
            if (!p.classicMode)
            {
                const float distSemi = std::abs(detectedMidi - targetMidi);
                // Flex-Tune: larger pitch slides/scoops get gentler pull so vocal inflection survives!
                if (p.flexTune > 0.01f && distSemi > 0.28f)
                    effRetuneSec *= (1.0f + p.flexTune * std::min(3.5f, distSemi * 2.2f));
                // Humanize: sustained notes relax slightly after 160 ms
                if (p.humanize > 0.01f && noteHoldSec > 0.16f)
                {
                    const float hRamp = std::min(1.0f, (noteHoldSec - 0.16f) / 0.35f);
                    effRetuneSec *= (1.0f + p.humanize * 3.8f * hRamp);
                }
            }

            const float retuneAlpha = (p.retuneSpeedMs <= 0.5f && p.classicMode)
                ? 0.0f
                : static_cast<float>(std::exp(-1.0 / std::max(1.0, static_cast<double>(effRetuneSec) * sampleRate)));

            // Apply Retune Speed smoothing toward Target + Natural Vibrato + Transpose + Detune + LFO Vibrato
            if (smoothedVoiced > 0.25f)
                smoothedOutMidi = retuneAlpha * smoothedOutMidi + (1.0f - retuneAlpha) * targetMidi;
            else
                smoothedOutMidi = detectedMidi;

            // LFO Synth Vibrato with smooth onset ramp
            vibPhase += vibInc;
            if (vibPhase >= 1.0) vibPhase -= 1.0;
            float lfoVibSemi = 0.0f;
            if (p.vibDepthCents > 0.2f && smoothedVoiced > 0.3f)
            {
                const float onsetSec = std::max(0.01f, p.vibOnsetMs * 0.001f);
                const float onsetEnv = std::clamp((noteHoldSec - onsetSec * 0.4f) / onsetSec, 0.0f, 1.0f);
                lfoVibSemi = (p.vibDepthCents * 0.01f) * onsetEnv * static_cast<float>(std::sin(2.0 * voxdsp::kPi * vibPhase));
            }

            // Natural Vibrato scaling: 0 = untouched if Retune slow, +1 = adds natural vibrato back onto tuned note!
            const float natVibAdd = p.classicMode ? 0.0f : (p.naturalVibrato * 0.65f * naturalVibDelta);
            const float finalMidi = smoothedOutMidi + natVibAdd + lfoVibSemi + p.transposeSemi + (p.detuneCents * 0.01f);

            // Pitch Shift Ratio: blended smoothly to 1.0 on unvoiced consonants (S/T/P/K) so diction stays crystal clear!
            const float rawRatio = std::clamp(std::pow(2.0f, (finalMidi - detectedMidi) / 12.0f), 0.45f, 2.25f);
            const float voiceRatio = 1.0f + smoothedVoiced * (rawRatio - 1.0f);

            // Formant read rate inside TD-PSOLA grains
            const float grainReadRate = (p.classicMode || !p.formantPreserve)
                ? std::clamp(voiceRatio * baseFormantRate, 0.45f, 2.25f)
                : baseFormantRate;

            const float inputPeriod = std::clamp(static_cast<float>(sampleRate / std::max(55.0f, detectedFreqHz)), 28.0f, 920.0f);

            // 2b. Pitch-Synchronous Glottal Epoch / Pitch-Mark Tracker
            // Locks onto the local positive peak of the band-limited vocal fundamental so every
            // TD-PSOLA grain is centered at the exact same glottal phase (0 degrees)!
            {
                const double curAbs = static_cast<double>(totalSamples);
                if (nextEpochPos <= 0.0 || (curAbs - nextEpochPos) > 2.5 * static_cast<double>(inputPeriod))
                    nextEpochPos = curAbs - static_cast<double>(inputPeriod) * 0.5;

                const double searchRad = std::max(4.0, static_cast<double>(inputPeriod) * 0.25);
                if (curAbs >= nextEpochPos + searchRad + 2.0)
                {
                    const int64_t cIdx = static_cast<int64_t>(std::llround(nextEpochPos));
                    const int radI = static_cast<int>(searchRad);
                    int64_t bestIdx = cIdx;
                    float bestVal = -1e9f;
                    for (int d = -radI; d <= radI; ++d)
                    {
                        const int64_t idx = cIdx + d;
                        if (idx < 0 || idx > totalSamples) continue;
                        const float v = detRing[static_cast<size_t>(idx & kRingMask)];
                        if (v > bestVal)
                        {
                            bestVal = v;
                            bestIdx = idx;
                        }
                    }
                    pitchMarks[static_cast<size_t>(pmWriteIdx & 31)] = static_cast<double>(bestIdx);
                    ++pmWriteIdx;
                    if (pmCount < 32) ++pmCount;
                    nextEpochPos = static_cast<double>(bestIdx) + static_cast<double>(inputPeriod);
                }
            }

            // 3. Lead Voice TD-PSOLA Synthesis
            float leadL = 0.0f, leadR = 0.0f;
            voices[0].processSample(inRing, totalSamples, pitchMarks, pmCount, latency, chCount, inputPeriod, voiceRatio, grainReadRate, leadL, leadR);

            // Apply subtle vocal-tract throat resonance eq
            leadL = throatFilter.processSample(0, leadL);
            if (chCount > 1) leadR = throatFilter.processSample(1, leadR);
            else             leadR = leadL;

            // Blend with latency-aligned dry on purely unvoiced consonants for zero-artifact articulation
            const float voicedWet = std::clamp(smoothedVoiced * 1.45f, 0.0f, 1.0f);
            const bool anyFormantOrPitch = (std::abs(voiceRatio - 1.0f) > 0.002f)
                                        || (std::abs(grainReadRate - 1.0f) > 0.008f);
            const float psolaBlend = anyFormantOrPitch ? voicedWet : 0.0f;
            smoothedPsolaBlend = renderBlendCoeff * smoothedPsolaBlend
                               + (1.0f - renderBlendCoeff) * psolaBlend;

            float wetL = dryL * (1.0f - smoothedPsolaBlend) + leadL * smoothedPsolaBlend;
            float wetR = dryR * (1.0f - smoothedPsolaBlend) + leadR * smoothedPsolaBlend;

            // 4. Optional 2-Voice Diatonic Harmony / Octave Layer
            if (p.harmMix > 0.005f && (p.harm1Interval > 0 || p.harm2Interval > 0))
            {
                float hSumL = 0.0f, hSumR = 0.0f;
                const float spread = std::clamp(p.harmSpread, 0.0f, 1.0f);

                if (p.harm1Interval > 0)
                {
                    const float h1Semi = computeHarmonySemi(finalMidi, p.harm1Interval, activeMask);
                    const float h1Ratio = std::clamp(std::pow(2.0f, (h1Semi - detectedMidi) / 12.0f), 0.45f, 2.25f);
                    float hl = 0.0f, hr = 0.0f;
                    voices[1].processSample(inRing, totalSamples, pitchMarks, pmCount, latency, chCount, inputPeriod, h1Ratio, baseFormantRate, hl, hr);
                    const float m = 0.5f * (hl + hr) * voicedWet;
                    hSumL += m * (0.5f + 0.45f * spread);
                    hSumR += m * (0.5f - 0.35f * spread);
                }
                if (p.harm2Interval > 0)
                {
                    const float h2Semi = computeHarmonySemi(finalMidi, p.harm2Interval, activeMask);
                    const float h2Ratio = std::clamp(std::pow(2.0f, (h2Semi - detectedMidi) / 12.0f), 0.45f, 2.25f);
                    float hl = 0.0f, hr = 0.0f;
                    voices[2].processSample(inRing, totalSamples, pitchMarks, pmCount, latency, chCount, inputPeriod, h2Ratio, baseFormantRate, hl, hr);
                    const float m = 0.5f * (hl + hr) * voicedWet;
                    hSumL += m * (0.5f - 0.35f * spread);
                    hSumR += m * (0.5f + 0.45f * spread);
                }
                wetL += hSumL * p.harmMix * 0.72f;
                wetR += hSumR * p.harmMix * 0.72f;
            }

            // 5. Final Dry/Wet Mix & Output Trim
            smoothedOutLin = smoothCoeff * smoothedOutLin + (1.0f - smoothCoeff) * targetOutLin;
            smoothedMix    = smoothCoeff * smoothedMix    + (1.0f - smoothCoeff) * targetMix;

            const float processedL = ((1.0f - smoothedMix) * dryL + smoothedMix * wetL) * smoothedOutLin;
            const float processedR = ((1.0f - smoothedMix) * dryR + smoothedMix * wetR) * smoothedOutLin;
            const float bypassTarget = p.bypass ? 1.0f : 0.0f;
            smoothedBypassBlend = renderBlendCoeff * smoothedBypassBlend
                                + (1.0f - renderBlendCoeff) * bypassTarget;
            float outL = dryL * smoothedBypassBlend + processedL * (1.0f - smoothedBypassBlend);
            float outR = dryR * smoothedBypassBlend + processedR * (1.0f - smoothedBypassBlend);
            if (!std::isfinite(outL)) outL = 0.0f;
            if (!std::isfinite(outR)) outR = 0.0f;

            channels[0][i] = outL;
            if (chCount > 1) channels[1][i] = outR;

            // Push live trace frame to GUI scrolling pitch graph (~55 Hz)
            if (++traceCounter >= traceHop)
            {
                traceCounter = 0;
                PitchTracePoint pt;
                pt.inputMidi     = detectedMidi;
                pt.targetMidi    = targetMidi + p.transposeSemi;
                pt.correctedMidi = finalMidi;
                pt.confidence    = smoothedVoiced;
                traceFifo.push(pt);

                meterInputMidi.store(detectedMidi, std::memory_order_relaxed);
                meterTargetMidi.store(targetMidi + p.transposeSemi, std::memory_order_relaxed);
                meterCorrectionCents.store((finalMidi - detectedMidi) * 100.0f, std::memory_order_relaxed);
                meterVoiced.store(smoothedVoiced, std::memory_order_relaxed);
            }

            writePos = (writePos + 1) & kRingMask;
            ++totalSamples;
        }
    }

private:
    static constexpr int kRingSize = 16384; // Power of 2 -> fast bitmask wrap
    static constexpr int kRingMask = kRingSize - 1;

    // 6-Overlap Pitch-Synchronous Overlap-Add (TD-PSOLA) Voice Engine (Zero Heap Allocations!)
    struct PsolaVoice
    {
        static constexpr int kMaxGrains = 6;

        struct Grain
        {
            bool  active     = false;
            float readStart  = 0.0f; // Wrapped ring index where grain starts
            float readRate   = 1.0f; // Independent formant playback speed!
            float age        = 0.0f; // Current sample index in grain
            float length     = 256.0f; // 2 * T_in Hann window length
        };

        std::array<Grain, kMaxGrains> grains {};
        float triggerCountdown = 0.0f;

        void reset() noexcept
        {
            for (auto& g : grains) g.active = false;
            triggerCountdown = 0.0f;
        }

        inline void processSample(const std::array<std::array<float, kRingSize>, 2>& ring,
                                  int64_t totalSamples,
                                  const std::array<double, 32>& marks, int markCount,
                                  int latency, int chCount,
                                  float inPeriod, float pitchRatio, float formantRate,
                                  float& outL, float& outR) noexcept
        {
            const float outPeriod = std::clamp(inPeriod / std::max(0.45f, pitchRatio), 20.0f, 1200.0f);

            triggerCountdown -= 1.0f;
            if (triggerCountdown <= 0.0f)
            {
                triggerCountdown += outPeriod;
                if (triggerCountdown < 0.0f) triggerCountdown = outPeriod * 0.5f;

                int slot = 0;
                float maxAgeRatio = -1.0f;
                for (int k = 0; k < kMaxGrains; ++k)
                {
                    if (!grains[static_cast<size_t>(k)].active) { slot = k; break; }
                    const float ar = grains[static_cast<size_t>(k)].age / std::max(1.0f, grains[static_cast<size_t>(k)].length);
                    if (ar > maxAgeRatio) { maxAgeRatio = ar; slot = k; }
                }

                auto& g = grains[static_cast<size_t>(slot)];
                g.active   = true;
                g.age      = 0.0f;
                g.length   = std::clamp(2.0f * inPeriod, 48.0f, static_cast<float>(latency) * 1.85f);
                g.readRate = std::clamp(formantRate, 0.45f, 2.25f);

                // Select the glottal pitch-mark epoch closest to targetCenter that never reads past totalSamples!
                const double halfSpan = 0.5 * static_cast<double>(g.length * g.readRate);
                const double curAbs = static_cast<double>(totalSamples);
                const double maxCenter = curAbs - halfSpan - 4.0;
                const double targetCenter = curAbs - std::max(halfSpan + 8.0, static_cast<double>(latency) * 0.72);

                double chosenCenter = targetCenter;
                if (markCount > 0)
                {
                    double bestDist = 1e18;
                    for (int k = 0; k < markCount; ++k)
                    {
                        const double m = marks[static_cast<size_t>(k)];
                        if (m > maxCenter) continue;
                        const double dist = std::abs(m - targetCenter);
                        if (dist < bestDist)
                        {
                            bestDist = dist;
                            chosenCenter = m;
                        }
                    }
                }

                const double startAbs = chosenCenter - halfSpan;
                const double startFloor = std::floor(startAbs);
                const int64_t wrappedI = static_cast<int64_t>(startFloor) & kRingMask;
                g.readStart = static_cast<float>(wrappedI) + static_cast<float>(startAbs - startFloor);
            }

            float accL = 0.0f, accR = 0.0f, winSum = 0.0f;
            for (auto& g : grains)
            {
                if (!g.active) continue;

                const float u = g.age / g.length;
                if (u >= 1.0f)
                {
                    g.active = false;
                    continue;
                }

                // Exact Hann window (sums to constant 1.0 at 50% overlap!)
                const float win = 0.5f - 0.5f * static_cast<float>(std::cos(2.0 * voxdsp::kPi * static_cast<double>(u)));
                const float rPosF = g.readStart + g.age * g.readRate;

                accL += readLinearRing(ring[0], rPosF) * win;
                if (chCount > 1)
                    accR += readLinearRing(ring[1], rPosF) * win;
                winSum += win;

                g.age += 1.0f;
            }

            const float norm = (winSum > 0.15f) ? (1.0f / std::max(0.75f, winSum)) : 1.0f;
            outL = accL * norm;
            outR = (chCount > 1) ? (accR * norm) : outL;
        }

        static inline float readLinearRing(const std::array<float, kRingSize>& buf, float posF) noexcept
        {
            const float fIdx = std::floor(posF);
            const float frac = posF - fIdx;
            const int i0 = static_cast<int>(fIdx) & kRingMask;
            const int i1 = (i0 + 1) & kRingMask;
            return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
        }
    };

    // High-Precision YIN Pitch Detector (CMND + Parabolic Interpolation + Octave Continuity)
    void runYinPitchAnalysis(int voiceType, bool hqMode) noexcept
    {
        float minHz = 90.0f, maxHz = 800.0f;
        switch (voiceType)
        {
            case Soprano:   minHz = 165.0f; maxHz = 1150.0f; break;
            case LowMale:   minHz = 62.0f;  maxHz = 460.0f;  break;
            case FullRange: minHz = 55.0f;  maxHz = 1250.0f; break;
            case AltoTenor:
            default:        minHz = 95.0f;  maxHz = 780.0f;  break;
        }

        const int minLag = std::clamp(static_cast<int>(sampleRate / maxHz), 20, 400);
        const int maxLag = std::clamp(static_cast<int>(sampleRate / minHz), minLag + 8, kMaxYinLag - 2);
        const int W      = hqMode ? std::min(768, maxLag) : std::min(448, maxLag);
        const int base   = (writePos - (W + maxLag + 4) + kRingSize) & kRingMask;

        // 1. Check signal RMS energy (silence gate at -52 dBFS)
        double energy = 0.0;
        for (int j = 0; j < W; ++j)
        {
            const float x = detRing[static_cast<size_t>((base + j) & kRingMask)];
            energy += static_cast<double>(x) * static_cast<double>(x);
        }
        const float rms = static_cast<float>(std::sqrt(energy / std::max(1, W)));
        if (rms < 0.0025f)
        {
            voicedConfidence = 0.0f;
            return;
        }

        // 2. YIN Difference Function & Cumulative Mean Normalized Difference (CMND)
        double runningSum = 0.0;
        yinCmnd[0] = 1.0f;
        const int stride = hqMode ? 1 : 2; // Live mode sub-samples sum by 2x for ultra-low CPU!

        for (int tau = 1; tau <= maxLag; ++tau)
        {
            double diffSum = 0.0;
            for (int j = 0; j < W; j += stride)
            {
                const float a = detRing[static_cast<size_t>((base + j) & kRingMask)];
                const float b = detRing[static_cast<size_t>((base + j + tau) & kRingMask)];
                const float d = a - b;
                diffSum += static_cast<double>(d) * static_cast<double>(d);
            }
            runningSum += diffSum;
            yinCmnd[static_cast<size_t>(tau)] = (runningSum > 1.0e-12)
                ? static_cast<float>(diffSum * static_cast<double>(tau) / runningSum)
                : 1.0f;
        }

        // 3. Absolute Threshold Search (0.16) for fundamental lag (prevents sub-harmonic octave errors!)
        constexpr float kYinThresh = 0.16f;
        int bestLag = -1;
        float bestVal = 1.0f;

        for (int tau = minLag; tau <= maxLag; ++tau)
        {
            const float v = yinCmnd[static_cast<size_t>(tau)];
            if (v < kYinThresh)
            {
                while (tau + 1 <= maxLag && yinCmnd[static_cast<size_t>(tau + 1)] < yinCmnd[static_cast<size_t>(tau)])
                    ++tau;
                bestLag = tau;
                bestVal = yinCmnd[static_cast<size_t>(tau)];
                break;
            }
        }

        // Fallback to global minimum if no valley crossed strict threshold
        if (bestLag < 0)
        {
            for (int tau = minLag; tau <= maxLag; ++tau)
            {
                if (yinCmnd[static_cast<size_t>(tau)] < bestVal)
                {
                    bestVal = yinCmnd[static_cast<size_t>(tau)];
                    bestLag = tau;
                }
            }
        }

        if (bestLag < minLag || bestVal > 0.34f)
        {
            voicedConfidence = 0.0f;
            return;
        }

        // 4. Parabolic Interpolation around bestLag for sub-cent precision!
        float refinedLag = static_cast<float>(bestLag);
        if (bestLag > minLag && bestLag < maxLag)
        {
            const float y0 = yinCmnd[static_cast<size_t>(bestLag - 1)];
            const float y1 = yinCmnd[static_cast<size_t>(bestLag)];
            const float y2 = yinCmnd[static_cast<size_t>(bestLag + 1)];
            const float denom = 2.0f * (y0 - 2.0f * y1 + y2);
            if (std::abs(denom) > 1.0e-7f)
                refinedLag += std::clamp((y0 - y2) / denom, -0.5f, 0.5f);
        }

        const float candFreq = static_cast<float>(sampleRate) / std::max(10.0f, refinedLag);
        const float candMidi = 69.0f + 12.0f * std::log2(std::max(20.0f, candFreq) / 440.0f);
        const float candConf = std::clamp(1.0f - bestVal * 2.4f, 0.0f, 1.0f);

        // Octave-jump continuity guard
        if (voicedConfidence > 0.45f && std::abs(candMidi - detectedMidi) > 10.5f && candConf < 0.82f)
        {
            voicedConfidence *= 0.85f;
            return;
        }

        detectedFreqHz   = candFreq;
        detectedMidi     = candMidi;
        voicedConfidence = candConf;
    }

    static float quantizeMidiToMask(float midi, uint16_t mask) noexcept
    {
        if (mask == 0 || mask == 0x0FFF)
            return std::round(midi);

        const int center = static_cast<int>(std::round(midi));
        float bestNote = static_cast<float>(center);
        float bestDist = 999.0f;

        for (int delta = -6; delta <= 6; ++delta)
        {
            const int cand = center + delta;
            const int pc = ((cand % 12) + 12) % 12;
            if ((mask >> pc) & 1u)
            {
                const float d = std::abs(static_cast<float>(cand) - midi);
                if (d < bestDist)
                {
                    bestDist = d;
                    bestNote = static_cast<float>(cand);
                }
            }
        }
        return bestNote;
    }

    // Computes scale-aware diatonic harmony note (e.g., +3rd snaps to Major or Minor 3rd in current key!)
    static float computeHarmonySemi(float baseMidi, int intervalIdx, uint16_t mask) noexcept
    {
        switch (intervalIdx)
        {
            case 1: return baseMidi - 12.0f; // Octave Down
            case 2: return baseMidi - 7.0f;  // 5th Down
            case 3: return baseMidi - 5.0f;  // 4th Down
            case 4: return quantizeMidiToMask(baseMidi - 3.5f, mask); // Diatonic 3rd Down
            case 5: return quantizeMidiToMask(baseMidi + 3.5f, mask); // Diatonic 3rd Up
            case 6: return quantizeMidiToMask(baseMidi + 5.0f, mask); // Diatonic 4th Up
            case 7: return quantizeMidiToMask(baseMidi + 7.0f, mask); // Diatonic 5th Up
            case 8: return baseMidi + 12.0f; // Octave Up
            default: return baseMidi;
        }
    }

    void resetKeyDetectState() noexcept
    {
        pitchClassHist.fill(0.0);
        keyDetectSamples = 0;
        keyVoicedFrames = 0;
    }

    void accumulateAutoKey(int hopSamples) noexcept
    {
        keyDetectSamples += hopSamples;
        if (voicedConfidence > 0.45f)
        {
            const int pc = ((static_cast<int>(std::round(detectedMidi)) % 12) + 12) % 12;
            pitchClassHist[static_cast<size_t>(pc)] += static_cast<double>(voicedConfidence);
            ++keyVoicedFrames;
        }

        const int targetSamples = static_cast<int>(sampleRate * 3.2);
        keyDetectProgress.store(std::clamp(static_cast<float>(keyDetectSamples) / std::max(1, targetSamples), 0.0f, 1.0f),
                                std::memory_order_relaxed);

        if (keyDetectSamples >= targetSamples)
        {
            // Krumhansl-Schmuckler Major & Natural Minor key profile correlation
            static constexpr double kMajProf[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
            static constexpr double kMinProf[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };

            int bestRoot = 0;
            int bestScale = Major;
            double bestScore = -1.0e9;

            if (keyVoicedFrames >= 12)
            {
                for (int r = 0; r < 12; ++r)
                {
                    double scMaj = 0.0, scMin = 0.0;
                    for (int i = 0; i < 12; ++i)
                    {
                        const double h = pitchClassHist[static_cast<size_t>((i + r) % 12)];
                        scMaj += h * kMajProf[i];
                        scMin += h * kMinProf[i];
                    }
                    if (scMaj > bestScore) { bestScore = scMaj; bestRoot = r; bestScale = Major; }
                    if (scMin > bestScore) { bestScore = scMin; bestRoot = r; bestScale = NaturalMinor; }
                }
            }

            detectedKeyRoot  = bestRoot;
            detectedKeyScale = bestScale;
            keyDetecting.store(false, std::memory_order_release);
            keyDetectProgress.store(0.0f, std::memory_order_relaxed);
            keyDetectReady.store(true, std::memory_order_release);
        }
    }

    static constexpr int kMaxYinLag = 1024;

    double sampleRate = 48000.0;
    int liveLatencySamples = 528;
    int hqLatencySamples   = 1056;
    int writePos = 0;
    int64_t totalSamples = 0;
    double nextEpochPos = 0.0;
    std::array<double, 32> pitchMarks {};
    int pmWriteIdx = 0;
    int pmCount = 0;
    int hopCounter = 0;
    int traceCounter = 0;

    std::array<std::array<float, kRingSize>, 2> inRing {};
    std::array<float, kRingSize> detRing {};
    std::array<float, kMaxYinLag + 4> yinCmnd {};
    std::array<PsolaVoice, 3> voices {};

    voxdsp::BiquadFilter preHpf, preLpf, throatFilter;
    float cachedThroat = -1.0f;

    float detectedFreqHz = 220.0f;
    float detectedMidi = 57.0f;
    float targetMidi = 57.0f;
    float smoothedOutMidi = 57.0f;
    float slowTrendMidi = 57.0f;
    int   lastTargetNoteInt = 57;
    float noteHoldSec = 0.0f;
    float voicedConfidence = 0.0f;
    float smoothedVoiced = 0.0f;
    float smoothCoeff = 0.995f;
    float renderBlendCoeff = 0.998f;
    float vibSlowSmooth = 0.9995f;
    float smoothedOutLin = 1.0f;
    float smoothedMix = 1.0f;
    float smoothedPsolaBlend = 0.0f;
    float smoothedBypassBlend = 1.0f;
    double vibPhase = 0.0;

    std::array<bool, 128> heldMidiNotes {};
    int activeMidiNote = -1;

    std::atomic<float> meterInputMidi { 0.0f };
    std::atomic<float> meterTargetMidi { 0.0f };
    std::atomic<float> meterCorrectionCents { 0.0f };
    std::atomic<float> meterVoiced { 0.0f };
    PitchTraceFIFO traceFifo;

    // Auto-Key Detection state
    std::array<double, 12> pitchClassHist {};
    int keyDetectSamples = 0;
    int keyVoicedFrames = 0;
    int detectedKeyRoot = 0;
    int detectedKeyScale = Major;
    std::atomic<bool> keyDetectReq { false };
    std::atomic<bool> keyDetecting { false };
    std::atomic<bool> keyDetectReady { false };
    std::atomic<float> keyDetectProgress { 0.0f };
};

} // namespace pitchdsp
