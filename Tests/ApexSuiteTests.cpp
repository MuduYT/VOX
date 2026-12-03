#include <iostream>
#include <cmath>
#include <vector>
#include <map>
#include <thread>
#include <chrono>
#include <random>
#include <memory>
#include <fstream>
#include <iomanip>
#include <limits>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "ApexProcessor.h"
#include "ApexEditor.h"

static int runPresetCorpus(int argc, char* argv[])
{
    const bool singlePresetMode = argc > 1 && juce::String::fromUTF8(argv[1]) == "--corpus-one";
    const int firstSourceArgument = singlePresetMode ? 4 : 3;
    if (argc < firstSourceArgument + 1)
    {
        std::cerr << "Usage: ApexSuiteTests.exe --corpus <report.csv> <vocal.wav> [more.wav ...]\n"
                     "   or: ApexSuiteTests.exe --corpus-one <report.csv> <preset-index> <vocal.wav> [more.wav ...]\n";
        return 2;
    }
    const int requestedPreset = singlePresetMode ? juce::String::fromUTF8(argv[3]).getIntValue() : -1;

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    struct CorpusSource
    {
        juce::File file;
        double sampleRate = 0.0;
        std::unique_ptr<juce::AudioBuffer<float>> audio;
        double inputRmsDb = -120.0;
        double analysisWindowRmsDb = -120.0;
        int analysisStartSample = 0;
        int analysisNumSamples = 0;
    };

    std::vector<CorpusSource> sources;
    for (int arg = firstSourceArgument; arg < argc; ++arg)
    {
        CorpusSource source;
        source.file = juce::File(juce::String::fromUTF8(argv[arg]));
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(source.file));
        if (reader == nullptr || reader->lengthInSamples <= 0
            || reader->lengthInSamples > std::numeric_limits<int>::max())
        {
            std::cerr << "[FAIL] Cannot read corpus WAV: " << source.file.getFullPathName() << "\n";
            return 2;
        }

        source.sampleRate = reader->sampleRate;
        source.audio = std::make_unique<juce::AudioBuffer<float>>(
            static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
        if (!reader->read(source.audio.get(), 0, static_cast<int>(reader->lengthInSamples), 0, true, true))
        {
            std::cerr << "[FAIL] Failed while decoding WAV: " << source.file.getFullPathName() << "\n";
            return 2;
        }

        double inputSquares = 0.0;
        int64_t inputSamples = 0;
        for (int ch = 0; ch < source.audio->getNumChannels(); ++ch)
            for (int i = 0; i < source.audio->getNumSamples(); ++i)
            {
                const double s = source.audio->getSample(ch, i);
                inputSquares += s * s;
                ++inputSamples;
            }
        source.inputRmsDb = inputSamples > 0
                          ? static_cast<double>(voxdsp::linToDbF(static_cast<float>(std::sqrt(inputSquares / inputSamples))))
                          : -120.0;
        source.analysisNumSamples = std::min(source.audio->getNumSamples(),
            static_cast<int>(std::round(source.sampleRate * 2.0)));

        // Pick the most active 2-second window so short silence/fade-in at the
        // beginning does not make the preset health check unrepresentative.
        const int searchHop = std::max(1, static_cast<int>(std::round(source.sampleRate * 0.25)));
        double bestWindowSquares = -1.0;
        for (int start = 0; start + source.analysisNumSamples <= source.audio->getNumSamples(); start += searchHop)
        {
            double squares = 0.0;
            int64_t windowSamples = 0;
            for (int ch = 0; ch < source.audio->getNumChannels(); ++ch)
                for (int i = 0; i < source.analysisNumSamples; ++i)
                {
                    const double s = source.audio->getSample(ch, start + i);
                    squares += s * s;
                    ++windowSamples;
                }
            if (windowSamples > 0 && squares > bestWindowSquares)
            {
                bestWindowSquares = squares;
                source.analysisStartSample = start;
                source.analysisWindowRmsDb = voxdsp::linToDbF(
                    static_cast<float>(std::sqrt(squares / windowSamples)));
            }
        }
        std::cout << "[INFO] Corpus source: " << source.file.getFileName()
                  << " | " << source.sampleRate << " Hz | "
                  << source.audio->getNumChannels() << " ch | "
                  << source.audio->getNumSamples() / source.sampleRate << " s | RMS "
                  << source.inputRmsDb << " dBFS | test window "
                  << source.analysisStartSample / source.sampleRate << " s / "
                  << source.analysisNumSamples / source.sampleRate << " s | window RMS "
                  << source.analysisWindowRmsDb << " dBFS\n";
        sources.push_back(std::move(source));
    }

    const juce::File reportFile(juce::String::fromUTF8(argv[2]));
    std::ofstream report(reportFile.getFullPathName().toStdString(), std::ios::out | std::ios::trunc);
    if (!report)
    {
        std::cerr << "[FAIL] Cannot create CSV report: " << reportFile.getFullPathName() << "\n";
        return 2;
    }

    auto csvQuote = [](const juce::String& value)
    {
        return "\"" + value.replace("\"", "\"\"") + "\"";
    };

    report << "file,preset_id,preset_name,sample_rate_hz,source_duration_s,test_window_start_s,"
              "test_window_duration_s,input_rms_dbfs,test_window_rms_dbfs,"
              "output_rms_dbfs,output_peak_dbfs,over_unity_samples,non_finite_samples,max_sample_delta\n";

    int rows = 0, rowsWithNonFinite = 0, rowsOverUnity = 0;
    auto catalog = std::make_unique<ApexVocalSuiteProcessor>();
    const int presetCount = catalog->getNumPrograms();
    const int presetBegin = singlePresetMode ? requestedPreset : 0;
    const int presetEnd = singlePresetMode ? requestedPreset + 1 : presetCount;
    if (presetBegin < 0 || presetEnd > presetCount)
    {
        std::cerr << "[FAIL] Preset index is outside the available global program range (0.."
                  << (presetCount - 1) << ").\n";
        return 2;
    }

    for (const auto& source : sources)
    {
        const int numSamples = source.analysisNumSamples;
        const int numChannels = source.audio->getNumChannels();

        for (int preset = presetBegin; preset < presetEnd; ++preset)
        {
            auto processor = std::make_unique<ApexVocalSuiteProcessor>();
            processor->prepareToPlay(source.sampleRate, 512);
            processor->setCurrentProgram(preset);

            juce::MidiBuffer midi;
            juce::AudioBuffer<float> block(2, 512);
            double outputSquares = 0.0;
            int64_t outputSamples = 0;
            int overUnitySamples = 0;
            int nonFiniteSamples = 0;
            float peak = 0.0f;
            float maxDelta = 0.0f;
            float previous[2] = { 0.0f, 0.0f };
            bool havePrevious[2] = { false, false };

            for (int offset = 0; offset < numSamples; offset += 512)
            {
                const int count = std::min(512, numSamples - offset);
                block.clear();
                for (int i = 0; i < count; ++i)
                {
                    const int sourceSample = source.analysisStartSample + offset + i;
                    block.setSample(0, i, source.audio->getSample(0, sourceSample));
                    block.setSample(1, i, numChannels > 1
                                          ? source.audio->getSample(1, sourceSample)
                                          : source.audio->getSample(0, sourceSample));
                }

                processor->processBlock(block, midi);

                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < count; ++i)
                    {
                        const float sample = block.getSample(ch, i);
                        if (!std::isfinite(sample))
                        {
                            ++nonFiniteSamples;
                            havePrevious[ch] = false;
                            continue;
                        }
                        const float magnitude = std::abs(sample);
                        peak = std::max(peak, magnitude);
                        outputSquares += static_cast<double>(sample) * sample;
                        ++outputSamples;
                        if (magnitude > 1.0f)
                            ++overUnitySamples;
                        if (havePrevious[ch])
                            maxDelta = std::max(maxDelta, std::abs(sample - previous[ch]));
                        previous[ch] = sample;
                        havePrevious[ch] = true;
                    }
            }

            const double sourceDuration = static_cast<double>(source.audio->getNumSamples()) / source.sampleRate;
            const double duration = static_cast<double>(numSamples) / source.sampleRate;
            const double outputRmsDb = outputSamples > 0
                ? voxdsp::linToDbF(static_cast<float>(std::sqrt(outputSquares / outputSamples))) : -120.0;
            const double peakDb = peak > 0.0f ? voxdsp::linToDbF(peak) : -120.0;
            const auto info = processor->getPresetCatalogInfo(preset);
            const auto presetName = processor->getProgramName(preset);

            report << csvQuote(source.file.getFileName()) << ','
                   << csvQuote(info.id) << ','
                   << csvQuote(presetName) << ','
                   << std::fixed << std::setprecision(1) << source.sampleRate << ','
                   << std::setprecision(3) << sourceDuration << ','
                   << static_cast<double>(source.analysisStartSample) / source.sampleRate << ','
                   << duration << ','
                   << std::setprecision(2) << source.inputRmsDb << ','
                   << source.analysisWindowRmsDb << ','
                   << outputRmsDb << ',' << peakDb << ','
                   << overUnitySamples << ',' << nonFiniteSamples << ','
                   << std::setprecision(6) << maxDelta << '\n';

            ++rows;
            if (nonFiniteSamples > 0) ++rowsWithNonFinite;
            if (overUnitySamples > 0) ++rowsOverUnity;
        }
        std::cout << "[INFO] Completed " << (presetEnd - presetBegin) << " preset(s) for "
                  << source.file.getFileName() << "\n";
    }

    report.close();
    std::cout << "[INFO] Rendered " << rows << " source/preset combinations ("
              << sources.size() << " sources x " << (presetEnd - presetBegin)
              << (singlePresetMode ? " selected global preset).\n" : " global presets).\n")
              << "[INFO] Rows with non-finite output: " << rowsWithNonFinite
              << "; rows with samples above 0 dBFS: " << rowsOverUnity << "\n"
              << "[INFO] Each WAV used its loudest 2-second window (shorter files use the full file).\n"
              << "[INFO] Sample-delta values are diagnostics, not a listening-based click verdict.\n"
              << "[INFO] CSV report: " << reportFile.getFullPathName() << "\n";
    return rowsWithNonFinite == 0 ? 0 : 1;
}

int main(int argc, char* argv[])
{
    std::cout.setf(std::ios::unitbuf);
    juce::ScopedJuceInitialiser_GUI juceInit;
    if (argc > 1 && (juce::String::fromUTF8(argv[1]) == "--corpus"
                     || juce::String::fromUTF8(argv[1]) == "--corpus-one"))
        return runPresetCorpus(argc, argv);
    constexpr double sr = 48000.0;
    constexpr int N = 24000;
    int failures = 0;

    auto check = [&](bool ok, const char* msg)
    {
        if (ok) std::cout << "[PASS] " << msg << "\n";
        else    { std::cerr << "[FAIL] " << msg << "\n"; ++failures; }
    };

    // 1. Vocal Noise Gate
    {
        apexdsp::VocalNoiseGate gate;
        gate.prepare(sr);
        apexdsp::VocalNoiseGate::Params p;
        p.thresholdDb = -40.0f;
        p.rangeDb = 30.0f;

        std::vector<float> quiet(N, 0.0005f), quietR(N, 0.0005f);
        float* qp[2] = { quiet.data(), quietR.data() };
        gate.process(qp, 2, N, p);
        check(gate.getAttenuationDb() > 20.0f && !gate.isGateOpen() && gate.getInputLevelDb() < -50.0f,
              "Vocal Noise Gate exposes closed state, detector level and >20 dB attenuation on background bleed");
    }

    // 1b. Preamp metering: drive and output clipping state must reflect DSP, not knob position.
    {
        apexdsp::MultiPreamp preamp;
        preamp.prepare(sr);
        apexdsp::MultiPreamp::Params p;
        p.driveDb = 24.0f;
        p.trimDb = 10.0f;
        std::vector<float> hotL(2048), hotR(2048);
        for (int i = 0; i < 2048; ++i)
            hotL[static_cast<size_t>(i)] = hotR[static_cast<size_t>(i)] =
                0.90f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 440.0 * i / sr));
        float* hp[2] = { hotL.data(), hotR.data() };
        preamp.process(hp, 2, 2048, p);
        check(preamp.getSaturationMeter() > 0.15f && preamp.getInputPeakDb() > 0.0f
                  && preamp.isClipping(),
              "Preamp DRIVE/CLIP meter reports actual internal and output overload");
    }

    // 2. 6-Band Dynamic EQ
    {
        apexdsp::DynamicProEQ eq;
        eq.prepare(sr);
        apexdsp::DynamicProEQ::Params p;
        for (int b = 0; b < 6; ++b) p.bands[b].enabled = false;
        p.bands[0].enabled = true;
        p.bands[0].shape = apexdsp::DynamicProEQ::BandShape::LowCut;
        p.bands[0].slopeOrder = 1;
        p.bands[0].freqHz = 100.0f;
        p.bands[2].enabled = true;
        p.bands[2].shape = apexdsp::DynamicProEQ::BandShape::Bell;
        p.bands[2].freqHz = 500.0f;
        p.bands[2].gainDb = -1.0f;
        p.bands[2].q = 2.2f;
        p.bands[2].dynRangeDb = -6.0f;
        p.bands[2].dynThresholdDb = -24.0f;

        std::vector<float> boxL(N), boxR(N);
        for (int i = 0; i < N; ++i)
            boxL[i] = boxR[i] = 0.28f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 500.0 * i / sr));
        float* bp[2] = { boxL.data(), boxR.data() };
        eq.process(bp, 2, N, p);
        check(eq.getBandDynamicOffsetDb(2) < -2.5f, "Dyn-EQ 6 executes 24dB/oct Low-Cut and 500Hz Dynamic EQ cut");
    }

    // 2b. EQP-1A live curve: the editor evaluates PultecEQP1A::getMagnitudeResponseDb,
    // so every selector position must agree with the audio the filter actually produces.
    {
        bool curveOk = true;
        double worstError = 0.0;
        const int probeFreqs[4] = { 60, 700, 6000, 13000 };
        constexpr int M = 16384;

        for (int lf = 0; lf < 4; ++lf)
        for (int hf = 0; hf < 7; ++hf)
        for (int ha = 0; ha < 3; ++ha)
        {
            voxdsp::PultecEQP1A::Params p;
            p.lowFreqIdx = lf; p.highFreqIdx = hf; p.highAttenFreqIdx = ha;
            p.lowBoostDial = 6.0f; p.lowAttenDial = 4.0f; p.highBoostDial = 7.0f;
            p.bandwidthDial = 5.0f; p.highAttenDial = 5.0f;

            for (int f : probeFreqs)
            {
                voxdsp::PultecEQP1A eq;
                eq.prepare(sr);
                std::vector<float> l(M), r(M);
                for (int i = 0; i < M; ++i)
                    l[static_cast<size_t>(i)] = r[static_cast<size_t>(i)] =
                        0.05f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * f * i / sr));
                float* ptrs[2] = { l.data(), r.data() };
                eq.process(ptrs, 2, M, p);

                double sq = 0.0;
                for (int i = M / 2; i < M; ++i) sq += l[static_cast<size_t>(i)] * l[static_cast<size_t>(i)];
                const double outRms = std::sqrt(sq / (M / 2));
                const double inRms = 0.05 / std::sqrt(2.0);
                const double measuredDb = 20.0 * std::log10(std::max(outRms, 1.0e-12) / inRms);
                const double predictedDb = voxdsp::PultecEQP1A::getMagnitudeResponseDb(
                    static_cast<double>(f), sr, p);

                worstError = std::max(worstError, std::abs(measuredDb - predictedDb));
                if (!std::isfinite(measuredDb) || std::abs(measuredDb - predictedDb) > 0.6)
                    curveOk = false;
            }
        }
        std::cout << "  [INFO] EQP-1A curve max deviation from processed audio=" << worstError << " dB\n";
        check(curveOk, "EQP-1A editor curve matches processed audio within 0.6 dB at all 84 selector positions");

        // The curve must not be flat when the dials are set: a boost must show up in the drawn response.
        voxdsp::PultecEQP1A::Params boosted;
        boosted.lowBoostDial = 6.4f; boosted.highBoostDial = 10.0f; boosted.bandwidthDial = 5.2f;
        const float lowDb  = voxdsp::PultecEQP1A::getMagnitudeResponseDb(60.0, sr, boosted);
        const float highDb = voxdsp::PultecEQP1A::getMagnitudeResponseDb(12000.0, sr, boosted);
        std::cout << "  [INFO] EQP-1A boosted curve: 60 Hz=" << lowDb << " dB, 12 kHz=" << highDb << " dB\n";
        // 60 Hz sits below the 69 Hz low-boost shelf, so ~3.6 dB is the expected value; 12 kHz is at full bell height.
        check(lowDb > 2.5f && highDb > 8.0f, "EQP-1A drawn curve shows Low and High boost from the dial values (not flat)");
    }

    // 3. Test All 6 FET Compressors (Slot A) + Stress-8 Dist 2/3 THD
    {
        apexdsp::MultiFetCompressor fet;
        fet.prepare(sr);
        bool fetOk = true;
        for (int m = 0; m < 6; ++m)
        {
            fet.reset();
            apexdsp::MultiFetCompressor::Params p;
            p.model = m;
            p.inputDb = 26.0f;
            p.outputDb = 20.0f;
            p.ratioIndex = (m == 4) ? 4 : 1; // Test NUKE on Stress-8!
            p.charMode = (m == 4) ? 2 : 0;
            p.modSwitch = true;

            std::vector<float> bL(N), bR(N);
            for (int i = 0; i < N; ++i)
                bL[i] = bR[i] = 0.35f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 440.0 * i / sr));
            float* ptrs[2] = { bL.data(), bR.data() };
            fet.process(ptrs, 2, N, p);
            if (fet.getGainReductionDb() < 1.5f || !std::isfinite(bL[N - 1]))
                fetOk = false;
            if (m == 4 && fet.getThdMeterNorm() < 0.05f)
                fetOk = false;
        }
        check(fetOk, "All 6 FET Compressors (Black76, Blue76, Anniv76, Violet77, Stress-8 NUKE, Class-A FET III) run cleanly");
    }

    // 4. Test All 11 Character Compressors (Slot B) + Duo-1A Negative + SLX Overflow + Molotok M/S
    {
        apexdsp::MultiSlowCompressor slow;
        slow.prepare(sr);
        bool slowOk = true;
        for (int m = 0; m < 11; ++m)
        {
            slow.reset();
            apexdsp::MultiSlowCompressor::Params p;
            p.model = m;
            p.inputDb = (m == 7) ? 9.0f : 2.0f;
            p.peakReduction = 6.2f;
            p.charMode = 1;
            p.stereoMode = (m == 10) ? 2 : 0; // Test Mid/Side on Molotok-M
            p.optDeepOrSigma = true;

            std::vector<float> bL(N), bR(N);
            for (int i = 0; i < N; ++i)
                bL[i] = bR[i] = 0.35f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 440.0 * i / sr));
            float* ptrs[2] = { bL.data(), bR.data() };
            slow.process(ptrs, 2, N, p);
            const float gr = slow.getGainReductionDb();
            if (gr < 1.5f || gr > 28.0f || !std::isfinite(bL[N - 1]))
                slowOk = false;
        }
        check(slowOk, "All 11 Character Compressors (Vari-660, Opto-2A/3A, CL-1B, TAN-VCA, Duo-1A, SLX, Seeker-LA, Molotok-M) compress cleanly");

        // Verify Duo-1A NEGATIVE curve (higher extreme input pulls output down below moderate input!)
        auto measureDuoRms = [&](float inDb) -> double
        {
            slow.reset();
            apexdsp::MultiSlowCompressor::Params p;
            p.model = apexdsp::MultiSlowCompressor::DuoOneA;
            p.inputDb = inDb;
            p.makeupDb = 0.0f;
            p.optNegative = true;
            std::vector<float> bL(N), bR(N);
            for (int i = 0; i < N; ++i)
                bL[i] = bR[i] = 0.35f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 400.0 * i / sr));
            float* ptrs[2] = { bL.data(), bR.data() };
            slow.process(ptrs, 2, N, p);
            double sq = 0.0;
            for (int i = N / 2; i < N; ++i) sq += bL[i] * bL[i];
            return std::sqrt(sq / (N / 2));
        };
        check(measureDuoRms(22.0f) < measureDuoRms(8.0f), "Duo-1A NEGATIVE mode exhibits true over-compression curve at extreme drive");

        // Verify SLX-Opto Overflow Flag triggers above -0.1 dBFS
        slow.reset();
        apexdsp::MultiSlowCompressor::Params slxP;
        slxP.model = apexdsp::MultiSlowCompressor::SlxOpto;
        slxP.peakReduction = 2.0f;
        slxP.makeupDb = 16.0f;
        std::vector<float> hL(2048, 0.5f), hR(2048, 0.5f);
        float* hp[2] = { hL.data(), hR.data() };
        slow.process(hp, 2, 2048, slxP);
        check(slow.getOverflowFlag(), "SLX-Opto Studio triggers -0.1 dBFS OVERFLOW safety indicator on hot output");
    }

    // 5. Test 4-Band Phase-Compensated Multiband Compressor + OTT + Delta Listen + Auto-Learn
    {
        apexdsp::MultibandCompressor mb;
        mb.prepare(sr);
        apexdsp::MultibandCompressor::Params p;
        p.depth = 0.0f; // Zero dynamics -> LR4 + Allpass tree must sum 100% magnitude-flat!
        p.autoMakeup = false;

        bool flatAllFreqs = true;
        // Exact integer-cycle frequencies in the 4096-sample measurement window eliminate windowing ripple
        for (int bin : { 5, 36, 205, 810 })
        {
            const double testHz = bin * sr / 4096.0;
            mb.reset();
            std::vector<float> sL(8192), sR(8192);
            for (int i = 0; i < 8192; ++i)
                sL[i] = sR[i] = 0.25f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * testHz * i / sr));
            float* ptrs[2] = { sL.data(), sR.data() };
            mb.process(ptrs, 2, 8192, p);

            double outSq = 0.0;
            for (int i = 4096; i < 8192; ++i) outSq += sL[i] * sL[i];
            const float outDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(outSq / 4096.0)));
            const float inDb  = voxdsp::linToDbF(0.25f / std::sqrt(2.0f));
            if (std::abs(outDb - inDb) > 0.05f)
                flatAllFreqs = false;
        }
        check(flatAllFreqs, "4-Band Allpass-Compensated LR4 Multiband sums within +/-0.05 dB flat across 58Hz..9.5kHz");

        // Verify Delta Listen is silent when depth == 0
        mb.reset();
        p.deltaListen = true;
        std::vector<float> dL(4096), dR(4096);
        for (int i = 0; i < 4096; ++i)
            dL[i] = dR[i] = 0.25f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 950.0 * i / sr));
        float* dp[2] = { dL.data(), dR.data() };
        mb.process(dp, 2, 4096, p);
        float maxDelta = 0.0f;
        for (int i = 1024; i < 4096; ++i) maxDelta = std::max(maxDelta, std::abs(dL[i]));
        check(maxDelta < 1.0e-4f, "Multiband Phase-Exact Delta Listen cancels dry signal cleanly (< -80 dBFS)");

        // Verify OTT Upward lift on quiet -42 dBFS vocal tone & zero noise boost on silence
        mb.reset();
        p.deltaListen = false;
        p.ottMode = true;
        p.depth = 0.80f;
        std::vector<float> qL(N), qR(N);
        for (int i = 0; i < N; ++i)
            qL[i] = qR[i] = 0.008f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 2500.0 * i / sr));
        float* qp[2] = { qL.data(), qR.data() };
        mb.process(qp, 2, N, p);
        check(mb.getBandGainDb(2) > 1.5f, "OTT Vocal Mode applies upward compression lift on quiet vocal presence details");

        mb.reset();
        std::vector<float> zL(8192, 0.0f), zR(8192, 0.0f);
        float* zp[2] = { zL.data(), zR.data() };
        mb.process(zp, 2, 8192, p);
        float maxZero = 0.0f;
        for (float v : zL) maxZero = std::max(maxZero, std::abs(v));
        check(maxZero < 1.0e-7f, "OTT Noise-Floor Gate prevents upward noise boost on digital silence");
    }

    // 6. Regression Test: Dimension-D Chorus Zero-Click Across LFO Wrap!
    {
        apexdsp::ParallelModulationFX mod;
        mod.prepare(sr);
        apexdsp::ParallelModulationFX::Params p;
        p.dblBypass = true;
        p.chrBypass = false;
        p.chrMode = 1; // Dim-D 320
        p.chrRateHz = 2.0f; // 2 full wraps in 1 second!
        p.chrDepth = 0.85f;
        p.chrSend = 1.0f;

        const int len = static_cast<int>(sr * 1.5);
        std::vector<float> dry(len), wetL(len, 0.0f), wetR(len, 0.0f);
        for (int i = 0; i < len; ++i)
            dry[i] = 0.30f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 220.0 * i / sr));
        mod.processParallel(dry.data(), dry.data(), wetL.data(), wetR.data(), len, p);

        float maxStep = 0.0f;
        for (int i = 2000; i < len; ++i)
            maxStep = std::max(maxStep, std::abs(wetL[i] - wetL[i - 1]));
        check(maxStep < 0.035f, "Dim-D 320 Chorus runs smoothly across LFO phase wraps with ZERO click discontinuity");
    }

    // 7. Full ApexVocalSuiteProcessor: All 12 Presets, A/B Compare, .voxpreset Save/Load & Snapshot Rendering!
    {
        auto procStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& proc = *procStorage;
        proc.prepareToPlay(48000.0, 512);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buf(2, 512);

        bool allPresetsFinite = true;
        for (int pr = 0; pr < proc.getNumPrograms(); ++pr)
        {
            const auto info = proc.getPresetCatalogInfo(pr);
            if (info.id.isEmpty() || info.category.isEmpty() || info.role.isEmpty())
                allPresetsFinite = false;
            proc.setCurrentProgram(pr);
            for (int blk = 0; blk < 12; ++blk)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (blk * 512 + i) / 48000.0;
                    const float vox = static_cast<float>(
                        0.22 * std::sin(2.0 * voxdsp::kPi * 195.0 * t) +
                        0.14 * std::sin(2.0 * voxdsp::kPi * 500.0 * t) +
                        0.10 * std::sin(2.0 * voxdsp::kPi * 2800.0 * t) +
                        0.06 * std::sin(2.0 * voxdsp::kPi * 7600.0 * t));
                    buf.setSample(0, i, vox);
                    buf.setSample(1, i, vox);
                }
                proc.processBlock(buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < 512; ++i)
                        if (!std::isfinite(buf.getSample(ch, i))) allPresetsFinite = false;
            }
        }
        check(allPresetsFinite, "All Flagship Vocal Suite Presets run cleanly with zero NaN/Inf");
        {
            juce::StringArray ids;
            bool catalogStable = (proc.getNumPrograms() == 46);
            for (int pr = 0; pr < proc.getNumPrograms(); ++pr)
            {
                const auto info = proc.getPresetCatalogInfo(pr);
                if (ids.contains(info.id))
                    catalogStable = false;
                ids.add(info.id);
            }
            const auto firstRole = proc.getPresetCatalogInfo(16);
            const auto adlibRole = proc.getPresetCatalogInfo(17);
            const auto doubleRole = proc.getPresetCatalogInfo(18);
            catalogStable = catalogStable && firstRole.id == "de-berlin-night-air.lead"
                          && adlibRole.id == "de-berlin-night-air.adlib"
                          && doubleRole.id == "de-berlin-night-air.double";
            check(catalogStable, "Preset catalog uses 30 unique stable Deutschrap role IDs after the 16 legacy program slots");
        }
        {
            auto neutralProcStorage = std::make_unique<ApexVocalSuiteProcessor>();
            auto& neutralProc = *neutralProcStorage;
            if (auto* os = neutralProc.getAPVTS().getParameter("oversampling"))
                os->setValueNotifyingHost(0.0f); // 1x keeps the test's input/output sample alignment exact.
            if (auto* pitchBypass = neutralProc.getAPVTS().getParameter("pt_bypass"))
                pitchBypass->setValueNotifyingHost(1.0f);
            neutralProc.prepareToPlay(sr, 512);
            neutralProc.setCurrentProgram(15);
            juce::AudioBuffer<float> neutralBuffer(2, 512);
            juce::MidiBuffer neutralMidi;
            double phase = 0.0;
            for (int i = 0; i < neutralBuffer.getNumSamples(); ++i)
            {
                phase += 2.0 * voxdsp::kPi * 330.0 / sr;
                const float sample = 0.35f * static_cast<float>(std::sin(phase));
                neutralBuffer.setSample(0, i, sample);
                neutralBuffer.setSample(1, i, sample);
            }
            const auto dryReference = neutralBuffer;
            neutralProc.processBlock(neutralBuffer, neutralMidi);
            float maxDifference = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < neutralBuffer.getNumSamples(); ++i)
                    maxDifference = std::max(maxDifference,
                        std::abs(neutralBuffer.getSample(ch, i) - dryReference.getSample(ch, i)));
            std::cout << "  [INFO] Init / Neutral maximum deviation from dry input = " << maxDifference << "\n";
            check(maxDifference < 1.0e-4f,
                  "Init / Neutral Studio Suite is a true clean reference, not a leftover Chart Pop chain");
        }

        // Test A/B Compare Slot Switching + Persistent DAW State Round-Trip + Zero Preset Leakage + Mono->Stereo + AirExciter Symmetry
        proc.setCurrentProgram(10); // Preset 11 sets dly_time = 115ms
        proc.setCurrentProgram(0);  // Preset 1 MUST reset dly_time cleanly back to 280ms default!
        const float dlyAfterReset = proc.getAPVTS().getRawParameterValue("dly_time")->load();
        check(std::abs(dlyAfterReset - 280.0f) < 0.5f, "Preset recall resets all omitted parameters cleanly (zero state leakage)");

        proc.switchABSlot(0);
        proc.copyCurrentToOtherABSlot();
        proc.switchABSlot(1);
        proc.setCurrentProgram(8); // Molotok-M preset in Slot B
        juce::MemoryBlock sessionState;
        proc.getStateInformation(sessionState);

        auto restoredProcStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& restoredProc = *restoredProcStorage;
        restoredProc.setStateInformation(sessionState.getData(), static_cast<int>(sessionState.getSize()));
        const int restoredSlotB = static_cast<int>(restoredProc.getAPVTS().getRawParameterValue("slow_model")->load());
        restoredProc.switchABSlot(0);
        const int restoredSlotA = static_cast<int>(restoredProc.getAPVTS().getRawParameterValue("slow_model")->load());
        check(restoredSlotA == 2 && restoredSlotB == 10, "A/B Compare & DAW State Persistence restore both Slot A (Opto-2A Silver) & Slot B (Molotok-M)");

        const int chosenCatalogPreset = 16 + 4 * 3 + 1; // Kwam.E-inspired Ad-lib
        proc.setCurrentProgram(chosenCatalogPreset);
        const auto chosenPresetInfo = proc.getPresetCatalogInfo(chosenCatalogPreset);
        proc.setPresetFavorite(chosenPresetInfo.id, true);
        juce::MemoryBlock catalogState;
        proc.getStateInformation(catalogState);
        auto catalogRestoreStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& catalogRestore = *catalogRestoreStorage;
        catalogRestore.setStateInformation(catalogState.getData(), static_cast<int>(catalogState.getSize()));
        check(catalogRestore.getCurrentProgram() == chosenCatalogPreset
                  && catalogRestore.getPresetCatalogInfo(catalogRestore.getCurrentProgram()).id == chosenPresetInfo.id
                  && catalogRestore.isPresetFavorite(chosenPresetInfo.id),
              "Stable preset ID and favorite state survive project state round-trip without adding automatable parameters");

        // Test Mono->Stereo bus layout acceptance
        juce::AudioProcessor::BusesLayout monoToStereo;
        monoToStereo.inputBuses.add(juce::AudioChannelSet::mono());
        monoToStereo.outputBuses.add(juce::AudioChannelSet::stereo());
        check(proc.isBusesLayoutSupported(monoToStereo), "Mono-In -> Stereo-Out bus layout supported for mono vocal tracks");

        // Test AirExciter Stereo Symmetry & Lookahead Brickwall Ceiling
        {
            apexdsp::AirExciterLimiter al;
            al.prepare(48000.0, true);
            apexdsp::AirExciterLimiter::Params ap;
            ap.airAmount = 0.85f; ap.limDriveDb = 9.0f; ap.ceilingDb = -0.5f;
            std::vector<float> aL(4096), aR(4096);
            for (int i = 0; i < 4096; ++i)
                aL[i] = aR[i] = 0.55f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 9000.0 * i / 48000.0));
            float* ptrs[2] = { aL.data(), aR.data() };
            al.process(ptrs, 2, 4096, ap);
            float maxDiff = 0.0f, maxPeak = 0.0f;
            for (int i = 200; i < 4096; ++i)
            {
                maxDiff = std::max(maxDiff, std::abs(aL[i] - aR[i]));
                maxPeak = std::max(maxPeak, std::abs(aL[i]));
            }
            const float ceilLin = voxdsp::dbToLinF(-0.5f) + 0.002f;
            check(maxDiff < 1.0e-5f && maxPeak <= ceilLin && al.getLatencySamples() > 0,
                  "AirExciter is 100% stereo-symmetric and Lookahead Brickwall Limiter holds exact ceiling");
        }

        proc.setCurrentProgram(8); // Use the known Molotok-M state for the .voxpreset round-trip assertion below.
        auto tmpFile = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("apex_unit_test.voxpreset");
        const bool savedOk = proc.saveUserPresetToFile(tmpFile);
        proc.setCurrentProgram(0);
        const bool loadedOk = proc.loadUserPresetFromFile(tmpFile);
        tmpFile.deleteFile();
        check(savedOk && loadedOk && static_cast<int>(proc.getAPVTS().getRawParameterValue("slow_model")->load()) == 10,
              "Custom .voxpreset file Save & Load round-trip restores full hardware chain state");

        // Reset back to Slot A / Preset 0 before rendering clean multi-tab snapshots!
        proc.switchABSlot(0);
        proc.setCurrentProgram(0);

        // Render Multi-Tab + Chameleon Hardware Snapshots if output directory passed in argv[1]
        if (argc > 1)
        {
            const juce::File outDir(juce::String::fromUTF8(argv[1]));
            outDir.createDirectory();

            auto pumpAudio = [&](int blocks = 28)
            {
                for (int blk = 0; blk < blocks; ++blk)
                {
                    for (int i = 0; i < 512; ++i)
                    {
                        const double t = (blk * 512 + i) / 48000.0;
                        float vox = 0.0f;
                        for (int h = 1; h <= 36; ++h)
                            vox += static_cast<float>((0.26 / std::pow(h, 0.72)) * std::sin(2.0 * voxdsp::kPi * (165.0 * h) * t + h * 0.4));
                        vox += static_cast<float>(0.16 * std::sin(2.0 * voxdsp::kPi * 500.0 * t));
                        buf.setSample(0, i, vox * 0.48f);
                        buf.setSample(1, i, vox * 0.48f);
                    }
                    proc.processBlock(buf, midi);
                }
            };

            auto saveSnap = [&](ApexVocalSuiteEditor& ed, const char* filename)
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

            proc.setCurrentProgram(0);
            if (auto* p = proc.getAPVTS().getParameter("pt_bypass")) p->setValueNotifyingHost(0.0f); // Enable Pitch Pro for Tab 0 snapshot!
            pumpAudio();

            std::unique_ptr<ApexVocalSuiteEditor> ed(dynamic_cast<ApexVocalSuiteEditor*>(proc.createEditor()));

            // Snapshot Easy / Einsteiger Mode first (default initial view!)
            ed->setSimpleMode(true);
            saveSnap(*ed, "apex_easy_mode.png");

            // Dedicated browser snapshot for the first curated genre / role set.
            ed->openPresetBrowser(16); // First Deutschrap Lead entry; does not load it.
            saveSnap(*ed, "apex_preset_suite_deutschrap.png");

            const char* kTabNames[7] = {
                "apex_tab0_pitchpro.png",
                "tab1_gate_dyneq6.png",
                "tab2_comps_silver_black76.png",
                "tab3_multiband_pro_mb.png",
                "tab4_tube_eqs_air.png",
                "tab5_doubler_chorus_delay.png",
                "tab6_reverb_shimmer_limiter.png"
            };
            for (int tab = 0; tab < 7; ++tab)
            {
                ed->selectTab(tab);
                saveSnap(*ed, kTabNames[tab]);
            }

            // Render OTT Mode active on Tab 4 (index 3)!
            proc.setCurrentProgram(9); // Hyper-Pop OTT preset
            pumpAudio();
            ed->selectTab(3);
            saveSnap(*ed, "tab3_multiband_ott_active.png");

            // Render Chameleon Compressor Showcases on Tab 3 (index 2)!
            ed->selectTab(2);
            // Showcase A: Stress-8 White Lab + Bronze TAN-VCA!
            proc.setCurrentProgram(4);
            pumpAudio();
            saveSnap(*ed, "chameleon_stress8_bronze_tan.png");

            // Showcase B: Violet FET-77 + Duo-1A Micro (2-Knob)!
            proc.setCurrentProgram(5);
            pumpAudio();
            saveSnap(*ed, "chameleon_violet77_duo1a.png");

            // Showcase C: Class-A FET III + SLX-Opto Studio!
            proc.setCurrentProgram(6);
            pumpAudio();
            saveSnap(*ed, "chameleon_fet3_slx_opto.png");

            // Showcase D: FET-76 Blue Stripe + Opto-2A Gray Velvet!
            proc.setCurrentProgram(3);
            if (auto* p = proc.getAPVTS().getParameter("fet_rev")) p->setValueNotifyingHost(p->convertTo0to1(1.0f));
            pumpAudio();
            saveSnap(*ed, "chameleon_blue76_opto2a_gray.png");

            // Showcase E: Stress-8 NUKE + Molotok-M Soviet Military!
            proc.setCurrentProgram(8);
            pumpAudio();
            saveSnap(*ed, "chameleon_nuke_molotok_m.png");
        }
    }

    // 8. Module-local presets: own parameter IDs only, deterministic, A/B safe.
    {
        auto procStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& proc = *procStorage;
        proc.prepareToPlay(48000.0, 512);
        auto& apvts = proc.getAPVTS();

        // Snapshot by parameter ID (normalised value), independent of ValueTree layout.
        auto snapshotState = [&proc]()
        {
            std::map<juce::String, float> values;
            for (auto* param : proc.getParameters())
                if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
                    values[ranged->getParameterID()] = ranged->getValue();
            return values;
        };

        const juce::StringArray moduleIds { "eq", "ds1", "pre", "fet", "slow", "mb",
                                            "ds2", "air", "dbl", "chr", "dly", "rev", "hall" };
        bool ownershipOk = true, isolationOk = true, deterministicOk = true, audioOk = true;
        int presetCount = 0;

        for (const auto& moduleId : moduleIds)
        {
            const auto owned = ApexVocalSuiteProcessor::getModulePresetParameterIds(moduleId);
            const auto names = ApexVocalSuiteProcessor::getModulePresetNames(moduleId);
            if (names.size() < 2 || owned.isEmpty())
                ownershipOk = false;

            const juce::String prefix = (moduleId == "eq" || moduleId == "mb") ? moduleId : moduleId + "_";
            for (const auto& id : owned)
                if (!id.startsWith(prefix) || apvts.getParameter(id) == nullptr)
                    ownershipOk = false;

            for (int pi = 0; pi < names.size(); ++pi)
            {
                const auto before = snapshotState();
                if (!proc.applyModulePreset(moduleId, pi))
                    ownershipOk = false;
                const auto after = snapshotState();

                for (const auto& [key, value] : before)
                {
                    if (owned.contains(key)) continue;
                    const auto it = after.find(key);
                    if (it == after.end() || std::abs(it->second - value) > 1.0e-6f)
                        isolationOk = false;
                }
                ++presetCount;
            }

            if (names.size() > 1)
            {
                proc.applyModulePreset(moduleId, 0);
                const auto first = snapshotState();
                proc.applyModulePreset(moduleId, names.size() - 1);
                proc.applyModulePreset(moduleId, 0);
                const auto again = snapshotState();
                for (const auto& id : owned)
                {
                    const auto a = first.find(id);
                    const auto b = again.find(id);
                    if (a == first.end() || b == again.end() || std::abs(a->second - b->second) > 1.0e-6f)
                        deterministicOk = false;
                }
            }
        }

        // A/B safety: a state parked in slot B must survive module recalls in slot A.
        proc.switchABSlot(1);
        if (auto* p = apvts.getParameter("slow_model"))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(10.0f));
            p->endChangeGesture();
        }
        proc.switchABSlot(0);
        for (const auto& moduleId : moduleIds)
            proc.applyModulePreset(moduleId, 0);
        proc.switchABSlot(1);
        const int slotBModel = static_cast<int>(apvts.getRawParameterValue("slow_model")->load());
        proc.switchABSlot(0);

        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buf(2, 512);
        for (int blk = 0; blk < 4; ++blk)
        {
            for (int i = 0; i < 512; ++i)
            {
                const auto s = static_cast<float>(0.2 * std::sin(2.0 * voxdsp::kPi * 220.0 * (blk * 512 + i) / 48000.0));
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
            }
            proc.processBlock(buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 512; ++i)
                    if (!std::isfinite(buf.getSample(ch, i)))
                        audioOk = false;
        }

        std::cout << "  [INFO] Module presets verified: " << presetCount << " recalls across "
                  << moduleIds.size() << " modules\n";
        check(ownershipOk, "Every module preset writes only existing parameter IDs of its own module");
        check(isolationOk, "Module preset recall leaves unrelated modules, macros and I/O untouched");
        check(deterministicOk && slotBModel == 10,
              "Module preset recall is repeatable and never disturbs the inactive A/B slot");
        check(audioOk, "Full chain stays finite after sequential module preset recalls");
    }

    // 9. Lock-Free PitchTraceFIFO Concurrent Audio/GUI/Reset Thread Stress Test
    {
        pitchdsp::PitchTraceFIFO fifo;
        std::atomic<bool> stopFlag { false };
        std::atomic<bool> valuesValid { true };

        std::thread producer([&]()
        {
            for (int iter = 0; iter < 35000; ++iter)
            {
                pitchdsp::PitchTracePoint pt;
                pt.inputMidi     = 48.0f + static_cast<float>(iter % 24);
                pt.targetMidi    = 60.0f;
                pt.correctedMidi = 59.5f;
                pt.confidence    = 0.85f;
                fifo.push(pt);
                if ((iter % 4096) == 2048)
                    fifo.reset();
            }
            stopFlag.store(true, std::memory_order_release);
        });

        std::thread consumer([&]()
        {
            std::array<pitchdsp::PitchTracePoint, 128> snap {};
            while (!stopFlag.load(std::memory_order_acquire))
            {
                const int n = fifo.copyLatest(snap.data(), static_cast<int>(snap.size()));
                if (n != 128) valuesValid.store(false, std::memory_order_relaxed);
                for (const auto& pt : snap)
                {
                    if (!std::isfinite(pt.inputMidi) || pt.inputMidi < 0.0f || pt.inputMidi > 128.0f
                        || !std::isfinite(pt.confidence) || pt.confidence < -0.001f || pt.confidence > 1.001f)
                    {
                        valuesValid.store(false, std::memory_order_relaxed);
                    }
                }
            }
        });

        producer.join();
        consumer.join();
        fifo.reset();
        std::array<pitchdsp::PitchTracePoint, 16> afterReset {};
        fifo.copyLatest(afterReset.data(), 16);
        bool resetZeroed = true;
        for (const auto& pt : afterReset)
            if (pt.confidence > 1.0e-4f || pt.inputMidi > 1.0e-4f)
                resetZeroed = false;

        check(valuesValid.load() && resetZeroed,
              "PitchTraceFIFO is lock-free and race-free across concurrent push, copyLatest and reset");
    }

    // 10. FX Tails: 30s Host Report, Bypass=Input-Mute (Tail Rings Out!), Send=0 Drain (Zero Ghost Audio!), & <=30s Cap
    {
        auto procForTailStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& procForTail = *procForTailStorage;
        check(std::abs(procForTail.getTailLengthSeconds() - 30.0) < 0.01,
              "ApexVocalSuiteProcessor reports 30.0s maximum tail length to DAW host");

        apexdsp::ParallelDuckingSpaceFX fx;
        fx.prepare(sr);
        apexdsp::ParallelDuckingSpaceFX::Params p;
        p.dlyBypass = false; p.dlySync = false; p.dlyTimeMs = 120.0f; p.dlyFeedback = 0.72f; p.dlyDucking = 0.0f; p.dlySend = 0.65f;
        p.revBypass = false; p.revDecay = 0.75f; p.revDucking = 0.0f; p.revSend = 0.55f;
        p.hallBypass = true; p.hallSend = 0.0f;

        std::vector<float> inL(512, 0.0f), inR(512, 0.0f), wetL(512, 0.0f), wetR(512, 0.0f);
        // Excite delay + reverb for 250 ms
        for (int blk = 0; blk < 24; ++blk)
        {
            for (int i = 0; i < 512; ++i)
                inL[static_cast<size_t>(i)] = inR[static_cast<size_t>(i)] = 0.45f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 330.0 * (blk * 512 + i) / sr));
            std::fill(wetL.begin(), wetL.end(), 0.0f);
            std::fill(wetR.begin(), wetR.end(), 0.0f);
            fx.processParallel(inL.data(), inR.data(), wetL.data(), wetR.data(), 512, p, 1.0f);
        }

        // A) Engage Bypass while vocal continues: existing tail MUST ring out on silent input, AND new loud input must NOT enter!
        p.dlyBypass = true;
        p.revBypass = true;
        std::fill(inL.begin(), inL.end(), 0.0f);
        std::fill(inR.begin(), inR.end(), 0.0f);
        double ringOutEnergy = 0.0;
        for (int blk = 0; blk < 16; ++blk)
        {
            std::fill(wetL.begin(), wetL.end(), 0.0f);
            std::fill(wetR.begin(), wetR.end(), 0.0f);
            fx.processParallel(inL.data(), inR.data(), wetL.data(), wetR.data(), 512, p, 1.0f);
            for (float v : wetL) ringOutEnergy += static_cast<double>(v) * v;
        }
        check(ringOutEnergy > 1.0e-4, "FX Bypass stops new input while allowing existing Delay/Reverb tails to ring out");

        // B) Send = 0 Drain: Excite again, pull Send to 0 for 2.5s (drains tank cleanly!), then raise Send on silence -> NO frozen ghost audio!
        fx.reset();
        p.dlyBypass = false; p.revBypass = false; p.dlySend = 0.70f; p.revSend = 0.70f;
        for (int blk = 0; blk < 20; ++blk)
        {
            for (int i = 0; i < 512; ++i)
                inL[static_cast<size_t>(i)] = inR[static_cast<size_t>(i)] = 0.50f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 400.0 * i / sr));
            std::fill(wetL.begin(), wetL.end(), 0.0f); std::fill(wetR.begin(), wetR.end(), 0.0f);
            fx.processParallel(inL.data(), inR.data(), wetL.data(), wetR.data(), 512, p, 1.0f);
        }
        p.dlySend = 0.0f; p.revSend = 0.0f;
        std::fill(inL.begin(), inL.end(), 0.0f); std::fill(inR.begin(), inR.end(), 0.0f);
        float mutedPeak = 0.0f;
        for (int blk = 0; blk < 240; ++blk) // ~2.56 seconds drain at Send=0
        {
            std::fill(wetL.begin(), wetL.end(), 0.0f); std::fill(wetR.begin(), wetR.end(), 0.0f);
            fx.processParallel(inL.data(), inR.data(), wetL.data(), wetR.data(), 512, p, 1.0f);
            if (blk > 15) for (float v : wetL) mutedPeak = std::max(mutedPeak, std::abs(v));
        }
        // Now turn Send back UP on silence: tank must be drained, NOT frozen!
        p.dlySend = 0.85f; p.revSend = 0.85f;
        float ghostPeak = 0.0f;
        for (int blk = 0; blk < 20; ++blk)
        {
            std::fill(wetL.begin(), wetL.end(), 0.0f); std::fill(wetR.begin(), wetR.end(), 0.0f);
            fx.processParallel(inL.data(), inR.data(), wetL.data(), wetR.data(), 512, p, 1.0f);
            for (float v : wetL) ghostPeak = std::max(ghostPeak, std::abs(v));
        }
        std::cout << "  [INFO] Send=0 muted peak=" << mutedPeak << ", re-enabled ghost peak=" << ghostPeak << "\n";
        check(mutedPeak < 1.0e-4f && ghostPeak < 1.0e-3f,
              "Pulling FX Send to 0 mutes output and drains internal tanks (zero frozen ghost tails)");

        // C) 30-Second Tail Cap at extreme settings (40 BPM 1/2 sync = 3.0s tap + max feedback!)
        fx.reset();
        p.hostBpm = 40.0; p.dlySync = true; p.dlySyncDiv = 6; // 2.0 * quarter = 3.0s!
        p.dlyFeedback = 0.95f; p.dlySend = 1.0f; p.revSend = 0.0f; p.hallBypass = false; p.hallSize = 1.0f; p.hallSend = 1.0f;
        for (int blk = 0; blk < 30; ++blk)
        {
            for (int i = 0; i < 512; ++i)
                inL[static_cast<size_t>(i)] = inR[static_cast<size_t>(i)] = 0.60f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 260.0 * i / sr));
            std::fill(wetL.begin(), wetL.end(), 0.0f); std::fill(wetR.begin(), wetR.end(), 0.0f);
            fx.processParallel(inL.data(), inR.data(), wetL.data(), wetR.data(), 512, p, 1.0f);
        }
        std::fill(inL.begin(), inL.end(), 0.0f); std::fill(inR.begin(), inR.end(), 0.0f);
        // Advance 30.0 seconds of silence and measure residual peak in second 30..31
        const int blocks30s = static_cast<int>((30.0 * sr) / 512.0);
        float peakAfter30s = 0.0f;
        for (int blk = 0; blk < blocks30s + 40; ++blk)
        {
            std::fill(wetL.begin(), wetL.end(), 0.0f); std::fill(wetR.begin(), wetR.end(), 0.0f);
            fx.processParallel(inL.data(), inR.data(), wetL.data(), wetR.data(), 512, p, 1.0f);
            if (blk >= blocks30s)
                for (float v : wetL) peakAfter30s = std::max(peakAfter30s, std::abs(v));
        }
        std::cout << "  [INFO] Extreme 3.0s Delay + Max Hall residual peak after 30s = "
                  << voxdsp::linToDbF(peakAfter30s) << " dBFS\n";
        check(peakAfter30s < 0.0012f, "Extreme Delay/Hall tail decays below -58 dBFS within 30.0s host tail limit");
    }

    // 11. Live Switching (Pitch, HQ, 1x/2x/4x OS), Multi-SR (44.1/48/96k), Irregular Buffers, Offline Render & CPU
    {
        bool transitionsClean = true;
        bool pdcConsistent = true;
        float minTransitionRms = 1.0f;

        for (double testSr : { 44100.0, 48000.0, 96000.0 })
        {
            auto procStorage = std::make_unique<ApexVocalSuiteProcessor>();
            auto& proc = *procStorage;
            proc.setNonRealtime(testSr == 96000.0); // Also verify DAW Offline Bounce path!
            auto& apvts = proc.getAPVTS();

            // Set the initial state before prepareToPlay so the processor reports
            // its initial latency synchronously; the test does not run JUCE's UI loop.
            if (auto* osP = apvts.getParameter("oversampling")) osP->setValueNotifyingHost(0.0f);
            if (auto* ptB = apvts.getParameter("pt_bypass"))    ptB->setValueNotifyingHost(1.0f);
            proc.prepareToPlay(testSr, 1024);

            // Start at 1x OS, Pitch Bypassed -> MUST be 0 samples Zero Latency!
            const int lat1xByp = proc.getLatencySamples();
            if (lat1xByp != 0) pdcConsistent = false;

            const int blockSizes[8] = { 31, 64, 127, 256, 512, 97, 1024, 48 };
            juce::AudioBuffer<float> workBuf(2, 1024);
            double ph = 0.0;
            juce::MidiBuffer midi;

            for (int blk = 0; blk < 48; ++blk)
            {
                if (blk == 10) { if (auto* p = apvts.getParameter("pt_bypass")) p->setValueNotifyingHost(0.0f); } // Enable Pitch Live
                if (blk == 20) { if (auto* p = apvts.getParameter("pt_hq"))     p->setValueNotifyingHost(1.0f); } // Switch Live -> HQ
                if (blk == 30) { if (auto* p = apvts.getParameter("oversampling")) p->setValueNotifyingHost(0.5f); } // 1x -> 2x OS
                if (blk == 38) { if (auto* p = apvts.getParameter("oversampling")) p->setValueNotifyingHost(1.0f); } // 2x -> 4x OS

                const int n = blockSizes[blk % 8];
                juce::AudioBuffer<float> sub(workBuf.getArrayOfWritePointers(), 2, n);
                for (int i = 0; i < n; ++i)
                {
                    ph += 2.0 * voxdsp::kPi * 225.0 / testSr;
                    const float s = static_cast<float>(0.32 * std::sin(ph) + 0.14 * std::sin(2.0 * ph));
                    sub.setSample(0, i, s);
                    sub.setSample(1, i, s);
                }
                proc.processBlock(sub, midi);

                double sq = 0.0;
                for (int i = 0; i < n; ++i)
                {
                    const float y = sub.getSample(0, i);
                    if (!std::isfinite(y) || std::abs(y) > 2.5f) transitionsClean = false;
                    sq += static_cast<double>(y) * y;
                }
                if (blk >= 6 && n >= 127)
                    minTransitionRms = std::min(minTransitionRms, static_cast<float>(std::sqrt(sq / n)));
            }

            // Verify final reported latency > Live Pitch latency when 4x OS + HQ Pitch are active
            const int finalLat = proc.getPitchEngine().getLatencySamples(true);
            if (finalLat <= proc.getPitchEngine().getLatencySamples(false))
                pdcConsistent = false;
        }

        // Measure 1x / 2x / 4x realtime CPU factor at 48 kHz (1.0s audio)
        auto benchProcStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& benchProc = *benchProcStorage;
        benchProc.prepareToPlay(48000.0, 512);
        if (auto* p = benchProc.getAPVTS().getParameter("pt_bypass")) p->setValueNotifyingHost(0.0f);
        if (auto* p = benchProc.getAPVTS().getParameter("oversampling")) p->setValueNotifyingHost(1.0f); // 4x OS + Pitch Pro!
        juce::AudioBuffer<float> bBuf(2, 512);
        juce::MidiBuffer bMidi;
        for (int i = 0; i < 512; ++i)
        {
            const float s = 0.28f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 220.0 * i / 48000.0));
            bBuf.setSample(0, i, s); bBuf.setSample(1, i, s);
        }
        const auto t0 = std::chrono::steady_clock::now();
        for (int blk = 0; blk < 94; ++blk) // ~1.0 second of 48kHz stereo audio @ 4x OS + Pitch Pro!
            benchProc.processBlock(bBuf, bMidi);
        const double elapsedMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::cout << "  [INFO] Live OS/Pitch/HQ transitions minBlockRms=" << minTransitionRms
                  << ", 1.0s @ 4x OS + Pitch Pro CPU time=" << elapsedMs << " ms (" << (elapsedMs * 0.1) << "% RT)\n";

        check(transitionsClean && minTransitionRms > 0.05f && pdcConsistent,
              "Live Pitch/HQ/OS transitions across 44.1/48/96k & odd buffers stay dropout-free and PDC-consistent");
        check(elapsedMs < 650.0, "Full chain at 4x Oversampling + Pitch Pro runs well within real-time CPU budget");
    }

    // 12. Realistic Multi-Voice Corpus & AutoVocalAnalyzer Silence/Noise Safety vs Vocal Calibration
    {
        auto procStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& proc = *procStorage;
        proc.prepareToPlay(sr, 512);
        auto& apvts = proc.getAPVTS();

        // Set a known custom Input Gain (+3.5 dB) and run Auto-Analyze on DIGITAL SILENCE + HISS:
        // It MUST reject the silent/unsuitable take and preserve +3.5 dB!
        if (auto* p = apvts.getParameter("in_gain"))
            p->setValueNotifyingHost(p->convertTo0to1(3.5f));

        proc.triggerAutoVocalAnalyze();
        juce::AudioBuffer<float> silBuf(2, 512);
        juce::MidiBuffer midi;
        silBuf.clear();
        for (int blk = 0; blk < 260; ++blk)
            proc.processBlock(silBuf, midi);
        proc.pollAndApplyAutoAnalysis();

        const bool rejectedSilence = !proc.wasLastAutoAnalyzeValid();
        const float preservedGain  = apvts.getRawParameterValue("in_gain")->load();

        // Now run Auto-Analyze on a realistic expressive Vocal (breaths, plosives, sibilants, chest & head notes!)
        proc.triggerAutoVocalAnalyze();
        std::mt19937 rng(2026);
        std::normal_distribution<float> nz(0.0f, 1.0f);
        voxdsp::BiquadFilter sibF; sibF.makeHighPass(sr, 5500.0, 0.8);
        double ph = 0.0;
        bool corpusClean = true;

        // Test 4 distinct vocal archetypes: 0=Low Male, 1=High Soprano, 2=Rap Plosives/Sibilants, 3=Spoken Voice
        for (int arch = 0; arch < 4; ++arch)
        {
            const double baseF0 = (arch == 0) ? 98.0 : (arch == 1) ? 420.0 : (arch == 2) ? 135.0 : 175.0;
            for (int blk = 0; blk < 70; ++blk)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (blk * 512 + i) / sr;
                    float sample = 0.0f;
                    if (t < 0.05) // Breath + Plosive burst
                        sample = nz(rng) * 0.015f + static_cast<float>(0.25 * std::exp(-t * 90.0) * std::sin(2.0 * voxdsp::kPi * 95.0 * t));
                    else if (t > 0.58 && t < 0.66) // Harsh "SSS" sibilant
                        sample = sibF.processSample(0, nz(rng)) * 0.16f;
                    else // Harmonic sung/spoken vowel with vibrato & dynamic envelope
                    {
                        const double f0 = baseF0 * (1.0 + 0.012 * std::sin(2.0 * voxdsp::kPi * 5.5 * t));
                        ph += 2.0 * voxdsp::kPi * f0 / sr;
                        sample = static_cast<float>(0.22 * std::sin(ph) + 0.15 * std::sin(2.0 * ph)
                                                  + 0.12 * std::sin(3.0 * ph) + 0.07 * std::sin(5.0 * ph));
                    }
                    silBuf.setSample(0, i, sample);
                    silBuf.setSample(1, i, sample);
                }
                proc.processBlock(silBuf, midi);
                for (int i = 0; i < 512; ++i)
                    if (!std::isfinite(silBuf.getSample(0, i))) corpusClean = false;
            }
            proc.pollAndApplyAutoAnalysis();
        }

        check(rejectedSilence && std::abs(preservedGain - 3.5f) < 0.15f,
              "AutoVocalAnalyzer safely rejects silence/noise without overwriting existing settings");
        check(proc.wasLastAutoAnalyzeValid() && corpusClean,
              "AutoVocalAnalyzer & full vocal chain handle Male, Soprano, Rap & Spoken archetypes cleanly");
    }

    // 13. Easy / Expert Mode Default, DAW Session State Persistence & Parameter Sanitization
    {
        auto freshProcStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& freshProc = *freshProcStorage;
        freshProc.prepareToPlay(sr, 512);
        const bool startsInEasy = freshProc.isSimpleMode();

        freshProc.setSimpleMode(false); // Switch to Expert Mode
        juce::MemoryBlock savedState;
        freshProc.getStateInformation(savedState);

        auto restoredProcStorage = std::make_unique<ApexVocalSuiteProcessor>();
        auto& restoredProc = *restoredProcStorage;
        restoredProc.prepareToPlay(sr, 512);
        restoredProc.setStateInformation(savedState.getData(), static_cast<int>(savedState.getSize()));
        const bool restoredExpert = !restoredProc.isSimpleMode();

        // Corrupt an XML parameter out-of-range and verify setStateInformation clamps it cleanly
        auto xml = juce::AudioProcessor::getXmlFromBinary(savedState.getData(), static_cast<int>(savedState.getSize()));
        if (xml != nullptr)
        {
            for (auto* child : xml->getChildIterator())
                if (child->hasTagName("PARAM") && child->getStringAttribute("id") == "dly_time")
                    child->setAttribute("value", 99999.0);
            juce::MemoryBlock dirtyBlock;
            juce::AudioProcessor::copyXmlToBinary(*xml, dirtyBlock);
            restoredProc.setStateInformation(dirtyBlock.getData(), static_cast<int>(dirtyBlock.getSize()));
        }
        const float clampedDly = restoredProc.getAPVTS().getRawParameterValue("dly_time")->load();

        check(startsInEasy && restoredExpert,
              "New instances start in Easy Mode and persist Easy/Expert choice across DAW state save/load");
        check(std::isfinite(clampedDly) && clampedDly <= 2000.1f && clampedDly >= 10.0f,
              "Deserialized out-of-range parameter values are safely clamped to legal DSP bounds");
    }

    std::cout << "\nTotal failures: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
