#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PitchProProcessor.h"
#include "PitchProEditor.h"
#include <cmath>
#include <iostream>
#include <random>

namespace
{
constexpr double kPi = 3.14159265358979323846;

bool isFiniteBuffer(const juce::AudioBuffer<float>& b)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (!std::isfinite(b.getSample(ch, i))) return false;
    return true;
}

float bufferRms(const juce::AudioBuffer<float>& b, int ch)
{
    double sum = 0.0;
    const int n = b.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float s = b.getSample(ch, i);
        sum += static_cast<double>(s) * static_cast<double>(s);
    }
    return static_cast<float>(std::sqrt(sum / std::max(1, n)));
}

// Simple autocorrelation pitch estimator for verifying corrected output pitch!
float estimateOutputFreqHz(const std::vector<float>& mono, double sr, float minHz = 120.f, float maxHz = 900.f)
{
    const int n = static_cast<int>(mono.size());
    const int minLag = std::max(8, static_cast<int>(sr / maxHz));
    const int maxLag = std::min(n / 2 - 2, static_cast<int>(sr / minHz));
    double bestCorr = -1e18;
    int bestLag = minLag;
    const int win = n / 2;

    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double num = 0.0, e1 = 0.0, e2 = 0.0;
        for (int i = 0; i < win; ++i)
        {
            const double a = mono[static_cast<size_t>(i)];
            const double b = mono[static_cast<size_t>(i + lag)];
            num += a * b;
            e1 += a * a;
            e2 += b * b;
        }
        const double corr = num / std::sqrt(e1 * e2 + 1e-18);
        if (corr > bestCorr)
        {
            bestCorr = corr;
            bestLag = lag;
        }
    }
    return static_cast<float>(sr / static_cast<double>(bestLag));
}
} // namespace

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    int failures = 0;

    auto check = [&](bool cond, const char* msg)
    {
        if (cond)
            std::cout << "[PASS] " << msg << "\n";
        else
        {
            std::cerr << "[FAIL] " << msg << "\n";
            ++failures;
        }
    };

    const double sr = 48000.0;

    // -----------------------------------------------------------------------
    // 1. YIN Pitch Detector Sub-Cent Accuracy (220 Hz, 330 Hz, 440 Hz)
    // -----------------------------------------------------------------------
    {
        pitchdsp::VoxPitchProEngine eng;
        eng.prepare(sr);
        pitchdsp::VoxPitchProEngine::Params p;
        p.bypass = false;
        p.retuneSpeedMs = 400.0f; // minimal correction so we inspect detection
        p.voiceType = 3; // Full Range

        bool allAccurate = true;
        for (float testHz : { 220.0f, 329.6276f, 440.0f })
        {
            eng.reset();
            std::vector<float> bufL(512), bufR(512);
            double ph = 0.0;
            const double inc = 2.0 * kPi * testHz / sr;
            for (int blk = 0; blk < 16; ++blk)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const float s = static_cast<float>(0.45 * std::sin(ph) + 0.18 * std::sin(2.0 * ph) + 0.08 * std::sin(3.0 * ph));
                    bufL[static_cast<size_t>(i)] = s;
                    bufR[static_cast<size_t>(i)] = s;
                    ph += inc;
                }
                eng.process(bufL.data(), bufR.data(), 512, p);
            }
            const float detHz = eng.getDetectedHz();
            const float errCents = std::abs(1200.0f * std::log2(std::max(1.0f, detHz) / testHz));
            std::cout << "  [INFO] YIN target=" << testHz << " Hz -> detected=" << detHz
                      << " Hz (err=" << errCents << " cents, voiced=" << eng.getVoicedLevel() << ")\n";
            if (errCents > 6.0f || eng.getVoicedLevel() < 0.7f)
                allAccurate = false;
        }
        check(allAccurate, "YIN pitch detector tracks 220/330/440 Hz harmonic vocals within < 6 cents");
    }

    // -----------------------------------------------------------------------
    // 2. Retune Pitch Correction: Off-pitch 456 Hz (+62 cents sharp) -> 440 Hz (A4)!
    // -----------------------------------------------------------------------
    {
        pitchdsp::VoxPitchProEngine eng;
        eng.prepare(sr);
        pitchdsp::VoxPitchProEngine::Params p;
        p.bypass = false;
        p.keyRoot = 0;      // C
        p.scaleType = 1;    // Major (contains A4 = 440 Hz, MIDI 69)
        p.retuneSpeedMs = 0.0f;
        p.flexTune = 0.0f;
        p.humanize = 0.0f;
        p.formantPreserve = true;

        const float inputHz = 456.0f; // sharp A4 (+61.8 cents)
        double ph = 0.0;
        const double inc = 2.0 * kPi * inputHz / sr;
        std::vector<float> bufL(512), bufR(512);
        std::vector<float> tailMono;
        tailMono.reserve(4096);

        for (int blk = 0; blk < 28; ++blk)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = static_cast<float>(0.42 * std::sin(ph) + 0.16 * std::sin(2.0 * ph));
                bufL[static_cast<size_t>(i)] = s;
                bufR[static_cast<size_t>(i)] = s;
                ph += inc;
            }
            eng.process(bufL.data(), bufR.data(), 512, p);
            if (blk >= 20)
                tailMono.insert(tailMono.end(), bufL.begin(), bufL.end());
        }

        const float outHz = estimateOutputFreqHz(tailMono, sr, 300.f, 600.f);
        const float errToA4 = std::abs(1200.0f * std::log2(outHz / 440.0f));
        std::cout << "  [INFO] Retune 456 Hz -> measured output=" << outHz << " Hz (err to A4 440 Hz: " << errToA4 << " cents)\n";
        check(errToA4 < 25.0f && eng.getTargetMidiNote() == 69,
              "TD-PSOLA Retune snaps off-pitch 456 Hz vocal cleanly to A4 (440 Hz)");
    }

    // -----------------------------------------------------------------------
    // 3. Unvoiced Consonant Protection (Noise / Sibilants stay unvoiced & clean)
    // -----------------------------------------------------------------------
    {
        pitchdsp::VoxPitchProEngine eng;
        eng.prepare(sr);
        pitchdsp::VoxPitchProEngine::Params p;
        p.retuneSpeedMs = 0.0f;

        std::mt19937 rng(42);
        std::uniform_real_distribution<float> dist(-0.25f, 0.25f);
        std::vector<float> bufL(512), bufR(512);
        bool finiteOk = true;
        for (int blk = 0; blk < 12; ++blk)
        {
            for (int i = 0; i < 512; ++i)
                bufL[static_cast<size_t>(i)] = bufR[static_cast<size_t>(i)] = dist(rng);
            eng.process(bufL.data(), bufR.data(), 512, p);
            for (float v : bufL) if (!std::isfinite(v)) finiteOk = false;
        }
        std::cout << "  [INFO] Unvoiced white-noise voicedLevel=" << eng.getVoicedLevel() << "\n";
        check(finiteOk && eng.getVoicedLevel() < 0.25f,
              "Unvoiced consonant/breath noise passes cleanly without false pitch lock");
    }

    // -----------------------------------------------------------------------
    // 4. Formant Shift, Throat Length (60% / 170%), Classic Mode & 2-Voice Harmony
    // -----------------------------------------------------------------------
    {
        pitchdsp::VoxPitchProEngine eng;
        eng.prepare(sr);
        bool allFinite = true;
        bool stereoHarmonyWidth = false;

        struct TestCfg { float fShift; float throat; bool classic; int h1; int h2; float hMix; };
        const TestCfg cfgs[] = {
            { -5.0f, 165.0f, false, 0, 0, 0.0f },
            { +4.5f,  68.0f, false, 0, 0, 0.0f },
            {  0.0f, 100.0f, true,  0, 0, 0.0f },
            {  0.0f, 100.0f, false, 5, 7, 0.55f } // +3rd & +5th stereo harmony
        };

        for (int c = 0; c < 4; ++c)
        {
            eng.reset();
            pitchdsp::VoxPitchProEngine::Params p;
            p.formantShiftSt = cfgs[c].fShift;
            p.throatLengthPct = cfgs[c].throat;
            p.classicMode = cfgs[c].classic;
            p.harm1Interval = cfgs[c].h1;
            p.harm2Interval = cfgs[c].h2;
            p.harmMix = cfgs[c].hMix;
            p.harmSpread = 0.90f;
            p.retuneSpeedMs = 10.0f;

            std::vector<float> bufL(512), bufR(512);
            double ph = 0.0;
            const double inc = 2.0 * kPi * 261.63 / sr; // C4
            double lrDiffSum = 0.0;
            for (int blk = 0; blk < 16; ++blk)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const float s = static_cast<float>(0.40 * std::sin(ph) + 0.15 * std::sin(2.0 * ph));
                    bufL[static_cast<size_t>(i)] = s;
                    bufR[static_cast<size_t>(i)] = s;
                    ph += inc;
                }
                eng.process(bufL.data(), bufR.data(), 512, p);
                for (int i = 0; i < 512; ++i)
                {
                    if (!std::isfinite(bufL[static_cast<size_t>(i)]) || !std::isfinite(bufR[static_cast<size_t>(i)]))
                        allFinite = false;
                    if (blk >= 10)
                        lrDiffSum += std::abs(bufL[static_cast<size_t>(i)] - bufR[static_cast<size_t>(i)]);
                }
            }
            if (c == 3 && lrDiffSum > 5.0)
                stereoHarmonyWidth = true;
        }
        check(allFinite, "Formant Shift, Throat Length (68-165%), Classic Mode & Harmony remain 100% finite");
        check(stereoHarmonyWidth, "2-Voice Diatonic Harmony + Spread produces genuine stereo width from mono vocal");
    }

    // -----------------------------------------------------------------------
    // 5. MIDI Note Target Mode (Holding MIDI 64 E4 pulls 440 Hz vocal to E4!)
    // -----------------------------------------------------------------------
    {
        pitchdsp::VoxPitchProEngine eng;
        eng.prepare(sr);
        eng.handleMidiNoteOn(64); // E4 = 329.63 Hz
        pitchdsp::VoxPitchProEngine::Params p;
        p.midiTargetMode = true;
        p.retuneSpeedMs = 0.0f;
        p.flexTune = 0.0f;
        p.humanize = 0.0f;

        std::vector<float> bufL(512), bufR(512);
        double ph = 0.0;
        const double inc = 2.0 * kPi * 440.0 / sr;
        for (int blk = 0; blk < 16; ++blk)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = static_cast<float>(0.42 * std::sin(ph) + 0.15 * std::sin(2.0 * ph));
                bufL[static_cast<size_t>(i)] = bufR[static_cast<size_t>(i)] = s;
                ph += inc;
            }
            eng.process(bufL.data(), bufR.data(), 512, p);
        }
        check(eng.getTargetMidiNote() == 64, "MIDI Target Mode locks pitch target to held MIDI note (E4 = MIDI 64)");
        eng.handleMidiNoteOff(64);
    }

    // -----------------------------------------------------------------------
    // 6. Regression: Retune and bypass hand-offs must not create a click.
    // -----------------------------------------------------------------------
    {
        pitchdsp::VoxPitchProEngine eng;
        eng.prepare(sr);
        pitchdsp::VoxPitchProEngine::Params p;
        p.keyRoot = 0; p.scaleType = 1;
        p.retuneSpeedMs = 0.0f; p.flexTune = 0.0f; p.humanize = 0.0f;

        std::vector<float> l(256), r(256);
        double ph = 0.0;
        const double inc = 2.0 * kPi * 456.0 / sr;
        float previous = 0.0f;
        float maxStep = 0.0f;
        for (int blk = 0; blk < 42; ++blk)
        {
            if (blk == 26) p.bypass = true;
            if (blk == 34) p.bypass = false;
            for (int i = 0; i < 256; ++i)
            {
                const float s = static_cast<float>(0.42 * std::sin(ph) + 0.16 * std::sin(2.0 * ph));
                l[static_cast<size_t>(i)] = r[static_cast<size_t>(i)] = s;
                ph += inc;
            }
            eng.process(l.data(), r.data(), 256, p);
            if (blk > 12)
                for (float s : l)
                {
                    maxStep = std::max(maxStep, std::abs(s - previous));
                    previous = s;
                }
            else
                previous = l.back();
        }
        std::cout << "  [INFO] Pitch retune/bypass max sample step=" << maxStep << "\n";
        check(maxStep < 0.18f, "Pitch Pro crossfades retune and bypass transitions without click-sized sample steps");
    }

    // -----------------------------------------------------------------------
    // 6b. Real-World Torture Suite: Formant-Heavy Low Male Vowel (98 Hz G2 where F1 > 3x f0!),
    //     Downward Pitch Shift (-12st COLA), Note-Boundary Hovering (0ms Classic Hysteresis),
    //     Live<->HQ Switch, & FL Studio Irregular Variable Buffer Sizes across 44.1k/48k/96k!
    // -----------------------------------------------------------------------
    {
        // Torture A: Formant-dominant low male baritone (103 Hz, sharp G2 -> 98 Hz) where harmonics 5,6,7
        // (~515..720 Hz F1 vowel peak) are MUCH louder than f0, processed with FL-Studio irregular block sizes!
        bool formantMaleClean = true;
        float worstCurvature = 0.0f;
        float minRmsEnvelope = 1.0f;

        for (double testSr : { 44100.0, 48000.0, 96000.0 })
        {
            pitchdsp::VoxPitchProEngine eng;
            eng.prepare(testSr);
            pitchdsp::VoxPitchProEngine::Params p;
            p.voiceType = pitchdsp::VoxPitchProEngine::LowMale;
            p.keyRoot = 7;   // G
            p.scaleType = 1; // Major
            p.retuneSpeedMs = 0.0f;
            p.classicMode = true; // 0ms Hard-Tune!
            p.formantPreserve = true;

            const int blockSizes[7] = { 19, 64, 137, 256, 43, 128, 311 }; // FL Studio variable buffer torture
            std::vector<float> bufL(512), bufR(512);
            double ph = 0.0;
            float yPrev1 = 0.0f, yPrev2 = 0.0f;
            int totalProcessed = 0;
            double envSqAcc = 0.0;
            int envSamplesAcc = 0;
            const int envWindowSamples = static_cast<int>(testSr * 0.025); // 25 ms (~2.5 glottal cycles @ 100 Hz)

            for (int blk = 0; blk < 95; ++blk)
            {
                const int n = blockSizes[blk % 7];
                if (blk == 55) p.hqMode = true; // toggle Live -> HQ mid-note!
                for (int i = 0; i < n; ++i)
                {
                    const double t = static_cast<double>(totalProcessed + i) / testSr;
                    // Realistic glottal vowel: weak f0 (0.08), HUGE F1 harmonics 5..7 (0.24, 0.28, 0.18)!
                    const double f0 = 103.5 + 1.8 * std::sin(2.0 * kPi * 5.2 * t);
                    ph += 2.0 * kPi * f0 / testSr;
                    const float vox = static_cast<float>(
                        0.08 * std::sin(ph)
                      + 0.10 * std::sin(2.0 * ph + 0.3)
                      + 0.12 * std::sin(3.0 * ph + 0.7)
                      + 0.24 * std::sin(5.0 * ph + 1.1)
                      + 0.28 * std::sin(6.0 * ph + 0.4)
                      + 0.16 * std::sin(7.0 * ph + 1.9));
                    bufL[static_cast<size_t>(i)] = bufR[static_cast<size_t>(i)] = vox * 0.55f;
                }
                eng.process(bufL.data(), bufR.data(), n, p);

                if (totalProcessed > static_cast<int>(testSr * 0.08))
                {
                    for (int i = 0; i < n; ++i)
                    {
                        const float y = bufL[static_cast<size_t>(i)];
                        if (!std::isfinite(y)) formantMaleClean = false;
                        const float d2 = std::abs(y - 2.0f * yPrev1 + yPrev2) * static_cast<float>(testSr / 48000.0);
                        worstCurvature = std::max(worstCurvature, d2);
                        yPrev2 = yPrev1;
                        yPrev1 = y;
                        envSqAcc += static_cast<double>(y) * static_cast<double>(y);
                        if (++envSamplesAcc >= envWindowSamples)
                        {
                            minRmsEnvelope = std::min(minRmsEnvelope, static_cast<float>(std::sqrt(envSqAcc / envSamplesAcc)));
                            envSqAcc = 0.0;
                            envSamplesAcc = 0;
                        }
                    }
                }
                else
                {
                    yPrev2 = (n >= 2) ? bufL[static_cast<size_t>(n - 2)] : yPrev1;
                    yPrev1 = bufL[static_cast<size_t>(n - 1)];
                }
                totalProcessed += n;
            }
        }
        std::cout << "  [INFO] Formant-heavy 103Hz Male 0ms Hard-Tune: maxCurvature=" << worstCurvature
                  << ", minBlockRms=" << minRmsEnvelope << "\n";
        check(formantMaleClean && worstCurvature < 0.16f && minRmsEnvelope > 0.08f,
              "Formant-dominant low male vocal (44.1/48/96k + irregular FL buffers + HQ switch) has ZERO clicks or dropouts");

        // Torture B: -12 Semitone Octave-Down Shift (verifies COLA overlap never starves or buzzes!)
        {
            pitchdsp::VoxPitchProEngine eng;
            eng.prepare(sr);
            pitchdsp::VoxPitchProEngine::Params p;
            p.transposeSemi = -12.0f;
            p.retuneSpeedMs = 5.0f;
            p.formantPreserve = true;

            std::vector<float> bufL(256), bufR(256);
            double ph = 0.0;
            float prev = 0.0f, maxStepDown = 0.0f, minBlockRms = 1.0f;
            for (int blk = 0; blk < 45; ++blk)
            {
                for (int i = 0; i < 256; ++i)
                {
                    ph += 2.0 * kPi * 240.0 / sr;
                    const float s = static_cast<float>(0.40 * std::sin(ph) + 0.18 * std::sin(2.0 * ph) + 0.09 * std::sin(3.0 * ph));
                    bufL[static_cast<size_t>(i)] = bufR[static_cast<size_t>(i)] = s;
                }
                eng.process(bufL.data(), bufR.data(), 256, p);
                if (blk > 10)
                {
                    double sq = 0.0;
                    for (float y : bufL)
                    {
                        maxStepDown = std::max(maxStepDown, std::abs(y - prev));
                        prev = y;
                        sq += static_cast<double>(y) * static_cast<double>(y);
                    }
                    minBlockRms = std::min(minBlockRms, static_cast<float>(std::sqrt(sq / 256.0)));
                }
                else prev = bufL.back();
            }
            std::cout << "  [INFO] -12st Octave-Down COLA: maxStep=" << maxStepDown << ", minBlockRms=" << minBlockRms << "\n";
            check(maxStepDown < 0.09f && minBlockRms > 0.18f,
                  "-12st Octave-Down COLA overlap stays smooth with zero window-starvation dropouts");
        }

        // Torture C: Note-Boundary Hovering (C4 + 49..51 cents micro-jitter in Chromatic 0ms Classic Mode!)
        // Without Schmitt-trigger hysteresis, targetMidi chatters C4<->C#4 every 2ms!
        {
            pitchdsp::VoxPitchProEngine eng;
            eng.prepare(sr);
            pitchdsp::VoxPitchProEngine::Params p;
            p.scaleType = pitchdsp::VoxPitchProEngine::Chromatic;
            p.retuneSpeedMs = 0.0f;
            p.classicMode = true;

            std::vector<float> bufL(128), bufR(128);
            double ph = 0.0;
            int targetFlips = 0;
            int prevTarget = -1;
            for (int blk = 0; blk < 60; ++blk)
            {
                for (int i = 0; i < 128; ++i)
                {
                    const double t = (blk * 128 + i) / sr;
                    // Hover right at MIDI 60.50 +- 0.06 semitones (boundary between C4 and C#4!)
                    const double hoverMidi = 60.48 + 0.06 * std::sin(2.0 * kPi * 7.5 * t);
                    const double hz = 440.0 * std::pow(2.0, (hoverMidi - 69.0) / 12.0);
                    ph += 2.0 * kPi * hz / sr;
                    bufL[static_cast<size_t>(i)] = bufR[static_cast<size_t>(i)] = static_cast<float>(0.42 * std::sin(ph));
                }
                eng.process(bufL.data(), bufR.data(), 128, p);
                if (blk > 12)
                {
                    const int curT = eng.getTargetMidiNote();
                    if (prevTarget >= 0 && curT != prevTarget) ++targetFlips;
                    prevTarget = curT;
                }
            }
            std::cout << "  [INFO] Note-boundary +-6ct jitter target flips=" << targetFlips << "\n";
            check(targetFlips == 0, "Schmitt-Trigger Scale Hysteresis eliminates note-boundary chatter (0 flips)");
        }

        // Torture D: Full Syllabic Vocal Phrase (Silence -> Sibilant "SSS" -> Chest Vowel 148Hz ->
        //            Falsetto Jump 315Hz -> Sibilant "SH" -> Silence) with 0ms Hard-Tune + Harmony + Throat!
        {
            pitchdsp::VoxPitchProEngine eng;
            eng.prepare(sr);
            pitchdsp::VoxPitchProEngine::Params p;
            p.voiceType = pitchdsp::VoxPitchProEngine::FullRange;
            p.keyRoot = 0; p.scaleType = 1;
            p.retuneSpeedMs = 0.0f;
            p.classicMode = false;
            p.throatLengthPct = 128.0f;
            p.formantShiftSt = -1.5f;
            p.harm1Interval = 5; // +3rd
            p.harm2Interval = 7; // +5th
            p.harmMix = 0.35f;

            std::mt19937 sRng(1337);
            std::normal_distribution<float> white(0.0f, 1.0f);
            voxdsp::BiquadFilter sibHpf;
            sibHpf.makeHighPass(sr, 4800.0, 0.8);

            const int totalSmp = static_cast<int>(sr * 1.10);
            std::vector<float> l(97), r(97); // prime-number FL Studio buffer size 97!
            double ph = 0.0;
            float prevL = 0.0f, maxVowelStep = 0.0f;
            bool finitePhrase = true;
            int idx = 0;

            while (idx < totalSmp)
            {
                const int chunk = std::min(97, totalSmp - idx);
                for (int i = 0; i < chunk; ++i)
                {
                    const double t = static_cast<double>(idx + i) / sr;
                    float s = 0.0f;
                    if (t >= 0.08 && t < 0.20)
                    {
                        // Unvoiced "SSS" sibilant (~5..12 kHz) with smooth 10ms attack/release
                        const float env = static_cast<float>(std::sin(kPi * (t - 0.08) / 0.12));
                        s = sibHpf.processSample(0, white(sRng)) * 0.18f * env;
                    }
                    else if (t >= 0.20 && t < 0.85)
                    {
                        // Voiced vowel with sudden chest (148 Hz) -> falsetto (315 Hz) jump at t=0.52s!
                        const double f0 = (t < 0.52) ? 148.0 : 315.0;
                        const float env = (t < 0.22) ? static_cast<float>((t - 0.20) / 0.02)
                                        : (t > 0.82) ? static_cast<float>((0.85 - t) / 0.03) : 1.0f;
                        ph += 2.0 * kPi * f0 / sr;
                        s = env * static_cast<float>(0.34 * std::sin(ph) + 0.22 * std::sin(2.0 * ph) + 0.14 * std::sin(4.0 * ph));
                    }
                    else if (t >= 0.85 && t < 0.96)
                    {
                        const float env = static_cast<float>(std::sin(kPi * (t - 0.85) / 0.11));
                        s = sibHpf.processSample(0, white(sRng)) * 0.15f * env;
                    }
                    l[static_cast<size_t>(i)] = r[static_cast<size_t>(i)] = s;
                }
                eng.process(l.data(), r.data(), chunk, p);
                for (int i = 0; i < chunk; ++i)
                {
                    const float y = l[static_cast<size_t>(i)];
                    if (!std::isfinite(y)) finitePhrase = false;
                    const double tOut = static_cast<double>(idx + i - eng.getLatencySamples(false)) / sr;
                    if (tOut >= 0.24 && tOut <= 0.80)
                        maxVowelStep = std::max(maxVowelStep, std::abs(y - prevL));
                    prevL = y;
                }
                idx += chunk;
            }
            std::cout << "  [INFO] Syllabic Phrase (SSS -> 148Hz -> 315Hz -> SH, 97-smp blocks) maxVowelStep=" << maxVowelStep << "\n";
            check(finitePhrase && maxVowelStep < 0.22f,
                  "Full syllabic phrase (sibilants + octave jump + harmony + throat + 97-smp blocks) is click-free");
        }
    }

    // -----------------------------------------------------------------------
    // 7. Auto-Key Detector (C Major arpeggio C4-E4-G4-A4-C5 -> C Major / A Minor)
    // -----------------------------------------------------------------------
    {
        pitchdsp::VoxPitchProEngine eng;
        eng.prepare(sr);
        eng.startAutoKeyDetect();
        pitchdsp::VoxPitchProEngine::Params p;
        p.retuneSpeedMs = 100.0f;

        const float arpHz[5] = { 261.63f, 329.63f, 392.00f, 440.00f, 523.25f }; // C4 E4 G4 A4 C5
        std::vector<float> bufL(512), bufR(512);
        double ph = 0.0;
        int detKey = -1, detScale = -1;
        bool popped = false;
        for (int rep = 0; rep < 6 && !popped; ++rep)
        {
            for (int noteIdx = 0; noteIdx < 5 && !popped; ++noteIdx)
            {
                const double inc = 2.0 * kPi * arpHz[noteIdx] / sr;
                for (int blk = 0; blk < 14; ++blk)
                {
                    for (int i = 0; i < 512; ++i)
                    {
                        const float s = static_cast<float>(0.42 * std::sin(ph) + 0.15 * std::sin(2.0 * ph));
                        bufL[static_cast<size_t>(i)] = bufR[static_cast<size_t>(i)] = s;
                        ph += inc;
                    }
                    eng.process(bufL.data(), bufR.data(), 512, p);
                    if (eng.popDetectedKey(detKey, detScale))
                    {
                        popped = true;
                        break;
                    }
                }
            }
        }
        std::cout << "  [INFO] Auto-Key popped=" << popped << " key=" << detKey << " scale=" << detScale << "\n";
        // C Major (key=0, scale=1) or relative A Natural Minor (key=9, scale=2) share the exact same 7 notes
        const bool matchCMaj = (detKey == 0 && detScale == 1) || (detKey == 9 && detScale == 2);
        check(popped && matchCMaj, "Auto-Key Detector identifies C Major / A Minor vocal melody");
    }

    // -----------------------------------------------------------------------
    // 8. Standalone Processor: Dual Latency, 8 Presets, A/B, .voxpreset & UI Snapshots
    // -----------------------------------------------------------------------
    {
        VoxCraftPitchProProcessor proc;
        proc.prepareToPlay(sr, 512);

        // Live vs Studio HQ latency check
        if (auto* p = proc.getAPVTS().getParameter("pt_hq")) p->setValueNotifyingHost(0.0f);
        const int liveLat = proc.getEngine().getLatencySamples(false);
        const int hqLat   = proc.getEngine().getLatencySamples(true);
        std::cout << "  [INFO] Latency: Live=" << liveLat << " smp (" << (liveLat * 1000.0 / sr)
                  << " ms), Studio HQ=" << hqLat << " smp (" << (hqLat * 1000.0 / sr) << " ms)\n";
        check(liveLat > 0 && hqLat > liveLat && liveLat < 700,
              "Dual Latency Mode reports valid Live (~11ms) < Studio HQ (~21ms) samples");

        // All 8 Factory Presets run cleanly
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        bool presetsOk = (proc.getNumPrograms() == 8);
        for (int pr = 0; pr < proc.getNumPrograms(); ++pr)
        {
            proc.setCurrentProgram(pr);
            for (int blk = 0; blk < 6; ++blk)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (blk * 512 + i) / sr;
                    const float s = static_cast<float>(0.38 * std::sin(2.0 * kPi * 315.0 * t) + 0.14 * std::sin(2.0 * kPi * 630.0 * t));
                    buf.setSample(0, i, s);
                    buf.setSample(1, i, s);
                }
                proc.processBlock(buf, midi);
                if (!isFiniteBuffer(buf)) presetsOk = false;
            }
        }
        check(presetsOk && bufferRms(buf, 0) > 0.05f, "All 8 Factory Presets process audio cleanly with zero NaN/Inf");

        // Persistent A/B Compare + .voxpreset Save/Load
        proc.setCurrentProgram(0);
        proc.switchABSlot(1);
        proc.setCurrentProgram(4); // Bright Pop Formant Chop (+4st)
        const float slotBFormant = proc.getAPVTS().getRawParameterValue("pt_fshift")->load();
        proc.switchABSlot(0);
        const float slotAFormant = proc.getAPVTS().getRawParameterValue("pt_fshift")->load();
        check(std::abs(slotBFormant - 4.0f) < 0.2f && std::abs(slotAFormant) < 0.2f,
              "A/B Compare maintains independent Formant/Throat states");

        auto tmpFile = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("test_pitchpro.voxpreset");
        proc.switchABSlot(1);
        const bool saved = proc.saveUserPresetToFile(tmpFile);
        proc.setCurrentProgram(0);
        const bool loaded = proc.loadUserPresetFromFile(tmpFile);
        const float restoredFormant = proc.getAPVTS().getRawParameterValue("pt_fshift")->load();
        tmpFile.deleteFile();
        check(saved && loaded && std::abs(restoredFormant - 4.0f) < 0.2f,
              "Custom .voxpreset Save/Load round-trip restores Pitch Pro state");

        // Render UI Screenshots if output directory provided
        if (argc > 1)
        {
            const juce::File outDir(juce::String::fromUTF8(argv[1]));
            outDir.createDirectory();

            auto pumpExpressiveVocal = [&](int blocks = 42)
            {
                double ph = 0.0;
                for (int blk = 0; blk < blocks; ++blk)
                {
                    for (int i = 0; i < 512; ++i)
                    {
                        const double t = (blk * 512 + i) / sr;
                        // Expressive vocal melody with slight vibrato & pitch drift so the pitch graph looks alive!
                        const double melodyHz = (t < 0.14) ? 266.0 : (t < 0.28) ? 335.0 : 398.0;
                        const double vib = 1.0 + 0.015 * std::sin(2.0 * kPi * 5.8 * t);
                        ph += 2.0 * kPi * (melodyHz * vib) / sr;
                        const float s = static_cast<float>(0.42 * std::sin(ph) + 0.18 * std::sin(2.0 * ph) + 0.08 * std::sin(3.0 * ph));
                        buf.setSample(0, i, s);
                        buf.setSample(1, i, s);
                    }
                    proc.processBlock(buf, midi);
                }
            };

            auto saveSnap = [&](VoxCraftPitchProEditor& ed, const char* filename)
            {
                for (int k = 0; k < 8; ++k) ed.refreshForSnapshot();
                auto img = ed.createComponentSnapshot(ed.getLocalBounds());
                juce::File f = outDir.getChildFile(filename);
                f.deleteFile();
                juce::FileOutputStream stream(f);
                if (stream.openedOk())
                {
                    juce::PNGImageFormat png;
                    png.writeImageToStream(img, stream);
                    std::cout << "[INFO] Saved " << f.getFullPathName() << "\n";
                }
            };

            std::unique_ptr<VoxCraftPitchProEditor> ed(dynamic_cast<VoxCraftPitchProEditor*>(proc.createEditor()));

            // Snapshot 1: Modern Pop Polish (18ms)
            proc.setCurrentProgram(0);
            pumpExpressiveVocal(42);
            saveSnap(*ed, "pitchpro_main.png");

            // Snapshot 2: Lush 3rd + 5th Vocal Harmony + Studio HQ
            proc.setCurrentProgram(5);
            pumpExpressiveVocal(42);
            saveSnap(*ed, "pitchpro_harmony_hq.png");
        }
    }

    std::cout << "\nPitchProTests total failures: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
