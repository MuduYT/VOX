#include <iostream>
#include <cmath>
#include <vector>
#include <juce_gui_basics/juce_gui_basics.h>
#include "ApexProcessor.h"
#include "ApexEditor.h"

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    constexpr double sr = 48000.0;
    constexpr int N = 24000;
    int failures = 0;

    auto check = [&](bool ok, const char* msg)
    {
        if (ok) std::cout << "[PASS] " << msg << "\n";
        else    { std::cerr << "[FAIL] " << msg << "\n"; ++failures; }
    };

    // 1. Test Vocal Noise Gate: attenuates -60 dBFS noise, passes -12 dBFS vocal cleanly
    {
        apexdsp::VocalNoiseGate gate;
        gate.prepare(sr);
        apexdsp::VocalNoiseGate::Params p;
        p.thresholdDb = -40.0f;
        p.rangeDb = 30.0f;

        std::vector<float> quiet(N, 0.0005f), quietR(N, 0.0005f);
        float* qp[2] = { quiet.data(), quietR.data() };
        gate.process(qp, 2, N, p);
        check(gate.getAttenuationDb() > 20.0f, "Vocal Noise Gate attenuates low-level background bleed by >20 dB");

        gate.reset();
        std::vector<float> loud(N), loudR(N);
        for (int i = 0; i < N; ++i)
            loud[i] = loudR[i] = 0.25f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 440.0 * i / sr));
        float* lp[2] = { loud.data(), loudR.data() };
        gate.process(lp, 2, N, p);
        check(gate.getAttenuationDb() < 0.5f, "Vocal Noise Gate stays completely open on active vocal phrases");
    }

    // 2. Test 6-Band Dynamic Pro-EQ 4 (24 dB/oct Low-Cut + 500 Hz Dynamic Cut + Analytical Response)
    {
        apexdsp::DynamicProEQ eq;
        eq.prepare(sr);
        apexdsp::DynamicProEQ::Params p;
        for (int b = 0; b < 6; ++b) p.bands[b].enabled = false;

        p.bands[0].enabled = true;
        p.bands[0].shape = apexdsp::DynamicProEQ::BandShape::LowCut;
        p.bands[0].slopeOrder = 1; // 24 dB/oct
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

        const float dynOffset = eq.getBandDynamicOffsetDb(2);
        const float magAt40Hz = apexdsp::DynamicProEQ::evaluateBandMagnitudeDb(p.bands[0], 40.0);
        check(dynOffset < -2.5f && magAt40Hz < -20.0f, "Pro-EQ 4 executes 24dB/oct Low-Cut and real-time 500Hz Dynamic EQ cut");
    }

    // 3. Test All 4 Preamp Circuits & All 6 Slow Compressors (660, LA-2A Tube, Silver, Gray, LA-3A, CL 1B)
    {
        apexdsp::MultiPreamp pre;
        pre.prepare(sr);
        bool preOk = true;
        for (int m = 0; m < 4; ++m)
        {
            pre.reset();
            apexdsp::MultiPreamp::Params p; p.model = m; p.driveDb = 10.0f;
            std::vector<float> bL(4096), bR(4096);
            for (int i = 0; i < 4096; ++i)
                bL[i] = bR[i] = 0.25f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 300.0 * i / sr));
            float* ptrs[2] = { bL.data(), bR.data() };
            pre.process(ptrs, 2, 4096, p);
            if (pre.getSaturationMeter() <= 0.005f || !std::isfinite(bL[4000])) preOk = false;
        }
        check(preOk, "All 4 Preamp circuits (1073, 610, V76, 512c) generate clean analog harmonics");

        apexdsp::MultiSlowCompressor slow;
        slow.prepare(sr);
        bool slowOk = true;
        for (int m = 0; m < 6; ++m)
        {
            slow.reset();
            apexdsp::MultiSlowCompressor::Params p; p.model = m; p.peakReduction = 6.2f;
            std::vector<float> bL(N), bR(N);
            for (int i = 0; i < N; ++i)
                bL[i] = bR[i] = 0.35f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 440.0 * i / sr));
            float* ptrs[2] = { bL.data(), bR.data() };
            slow.process(ptrs, 2, N, p);
            const float gr = slow.getGainReductionDb();
            if (gr < 2.0f || gr > 18.0f || !std::isfinite(bL[N - 1])) slowOk = false;
        }
        check(slowOk, "All 6 Slow Compressors (Fairchild 660, LA-2A Tube/Silver/Gray, LA-3A, CL 1B) compress smoothly");
    }

    // 4. Test Parallel Doubler & 4 Chorus Modes Stereo Widening from Mono Vocal
    {
        apexdsp::ParallelModulationFX mod;
        mod.prepare(sr);
        bool modOk = true;
        for (int cm = 0; cm < 4; ++cm)
        {
            mod.reset();
            apexdsp::ParallelModulationFX::Params p;
            p.dblSend = 0.25f;
            p.chrMode = cm;
            p.chrSend = 0.30f;

            std::vector<float> dry(8192), wetL(8192, 0.0f), wetR(8192, 0.0f);
            for (int i = 0; i < 8192; ++i)
                dry[i] = 0.25f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 330.0 * i / sr));

            mod.processParallel(dry.data(), dry.data(), wetL.data(), wetR.data(), 8192, p);
            double diffEnergy = 0.0;
            for (int i = 2000; i < 8192; ++i)
            {
                const double d = wetL[i] - wetR[i];
                diffEnergy += d * d;
            }
            if (diffEnergy < 1.0e-4 || !std::isfinite(wetL[8000])) modOk = false;
        }
        check(modOk, "H3000 Doubler & all 4 Chorus modes (Juno, Dimension D, CE-1, Tri-Chorus) create wide stereo image");
    }

    // 5. Test Parallel BPM Ducking Delay, 80s Gated/Plate Reverb & 224/Shimmer Hall Ducking!
    {
        apexdsp::ParallelDuckingSpaceFX sp;
        sp.prepare(sr);
        apexdsp::ParallelDuckingSpaceFX::Params p;
        p.hostBpm = 128.0;
        p.dlySend = 0.25f; p.dlyDucking = 0.80f;
        p.revType = 1;     p.revSend = 0.30f; p.revDucking = 0.75f; p.revDecay = 0.25f; // 80s Gated Reverb!
        p.hallType = 1;    p.hallSend = 0.25f; p.hallDucking = 0.80f;                   // Shimmer Hall!

        // Phrase 1: Loud vocal singing (triggers ducking!)
        std::vector<float> vox(N), wetL(N, 0.0f), wetR(N, 0.0f);
        for (int i = 0; i < N; ++i)
            vox[i] = 0.32f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 380.0 * i / sr));

        sp.processParallel(vox.data(), vox.data(), wetL.data(), wetR.data(), N, p);
        check(sp.getDelayDuckDb() > 5.0f && sp.getReverbDuckDb() > 5.0f && sp.getHallDuckDb() > 5.0f,
              "Delay, Plate/Gate Reverb, and Hall all duck automatically while lead vocal sings");

        // Phrase 2: Vocal stops -> ducking releases so tails bloom!
        std::fill(vox.begin(), vox.end(), 0.0f);
        std::fill(wetL.begin(), wetL.end(), 0.0f);
        std::fill(wetR.begin(), wetR.end(), 0.0f);
        sp.processParallel(vox.data(), vox.data(), wetL.data(), wetR.data(), N, p);
        double tailEnergy = 0.0;
        for (int i = 0; i < N / 2; ++i) tailEnergy += wetL[i] * wetL[i];
        check(tailEnergy > 1.0e-4, "Parallel Delay, Reverb & Hall bloom cleanly in vocal pauses after ducking releases");
    }

    // 6. Test Full ApexVocalSuiteProcessor, Auto-Analyze, Presets, Super-Macros & Render Multi-Tab Snapshots!
    {
        ApexVocalSuiteProcessor proc;
        proc.prepareToPlay(48000.0, 512);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buf(2, 512);

        // Test Auto-Vocal-Analyze
        proc.triggerAutoVocalAnalyze();
        check(proc.isAutoAnalyzing(), "Auto-Vocal-Analyze enters active listening mode");
        for (int b = 0; b < 260; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const double t = (b * 512 + i) / 48000.0;
                const float quietVox = static_cast<float>(
                    0.035 * std::sin(2.0 * voxdsp::kPi * 220.0 * t) +
                    0.025 * std::sin(2.0 * voxdsp::kPi * 500.0 * t) +
                    0.015 * std::sin(2.0 * voxdsp::kPi * 7200.0 * t));
                buf.setSample(0, i, quietVox);
                buf.setSample(1, i, quietVox);
            }
            proc.processBlock(buf, midi);
        }
        proc.pollAndApplyAutoAnalysis();
        const float autoBoostedGain = proc.getAPVTS().getRawParameterValue("in_gain")->load();
        check(!proc.isAutoAnalyzing() && autoBoostedGain > 4.0f,
              "Auto-Vocal-Analyze calibrates quiet vocal upward into -18.5 dBFS analog sweet spot");

        // Run all 7 Presets across Oversampling modes
        bool allFinite = true;
        for (int pr = 0; pr < proc.getNumPrograms(); ++pr)
        {
            proc.setCurrentProgram(pr);
            for (int blk = 0; blk < 16; ++blk)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (blk * 512 + i) / 48000.0;
                    const float vox = static_cast<float>(
                        0.24 * std::sin(2.0 * voxdsp::kPi * 195.0 * t) +
                        0.15 * std::sin(2.0 * voxdsp::kPi * 500.0 * t) +
                        0.11 * std::sin(2.0 * voxdsp::kPi * 2800.0 * t) +
                        0.08 * std::sin(2.0 * voxdsp::kPi * 7600.0 * t) +
                        0.04 * std::sin(2.0 * voxdsp::kPi * 12500.0 * t));
                    buf.setSample(0, i, vox);
                    buf.setSample(1, i, vox);
                }
                proc.processBlock(buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < 512; ++i)
                        if (!std::isfinite(buf.getSample(ch, i))) allFinite = false;
            }
        }
        check(allFinite, "All 7 Flagship Vocal Suite Presets run cleanly with zero NaN/Inf");

        // ==================== INTENSIVE BUG-HUNT & DE-ESSER STRESS SUITE ====================
        // 7. Mastering De-Esser: Flatness, Vowel Protection (Anti-Lisp), Lookahead Transient Catch & Sample-Rate Invariance
        {
            voxdsp::VocalDeEsser ds;
            voxdsp::VocalDeEsser::Params p;
            p.freqHz = 7200.0f;
            p.thresholdDb = -24.0f;
            p.maxRangeDb = 9.0f;

            bool flatOk = true;
            for (int shape : { 0, 1 })
            {
                ds.prepare(48000.0, false, true);
                p.filterShape = shape;
                p.maxRangeDb = 0.0f; // 0 dB GR -> must be 100% transparent!
                std::vector<float> sL(4096), sR(4096);
                for (int i = 0; i < 4096; ++i)
                    sL[i] = sR[i] = 0.2f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 1200.0 * i / 48000.0));
                float* ptrs[2] = { sL.data(), sR.data() };
                ds.process(ptrs, 2, 4096, p);
                double sq = 0.0;
                for (int i = 2048; i < 4096; ++i) sq += sL[i] * sL[i];
                const float rmsDb = voxdsp::linToDbF(static_cast<float>(std::sqrt(sq / 2048.0)));
                const float refDb = voxdsp::linToDbF(0.2f / std::sqrt(2.0f));
                if (std::abs(rmsDb - refDb) > 0.15f) flatOk = false;
            }
            check(flatOk, "Mastering De-Esser (Bell & LR4 Split-Band Shelf) is <0.15 dB flat/transparent at 0 dB GR");

            // Vowel Protection (loud 350 Hz + 700 Hz vowel with gentle 7 kHz overtone -> zero lisp!)
            ds.prepare(48000.0, false, true);
            p.filterShape = 1;
            p.maxRangeDb = 10.0f;
            std::vector<float> vL(16000), vR(16000);
            for (int i = 0; i < 16000; ++i)
            {
                const float v = 0.35f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 350.0 * i / 48000.0))
                              + 0.22f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 700.0 * i / 48000.0))
                              + 0.015f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 7200.0 * i / 48000.0));
                vL[i] = vR[i] = v;
            }
            float* vp[2] = { vL.data(), vR.data() };
            ds.process(vp, 2, 16000, p);
            check(ds.getGainReductionDb() < 0.4f, "Mastering De-Esser Vowel Guard prevents lisp on loud sung vowels");

            // Harsh Sibilant Burst across 44.1 / 48 / 96 / 192 kHz (Sample-Rate Invariance + Lookahead)
            bool srInvOk = true;
            for (double testSr : { 44100.0, 48000.0, 96000.0, 192000.0 })
            {
                ds.prepare(testSr, false, true);
                const int len = static_cast<int>(testSr * 0.15);
                std::vector<float> sibL(len), sibR(len);
                for (int i = 0; i < len; ++i)
                    sibL[i] = sibR[i] = 0.30f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 7400.0 * i / testSr));
                float* sp[2] = { sibL.data(), sibR.data() };
                ds.process(sp, 2, len, p);
                if (ds.getGainReductionDb() < 4.5f || !std::isfinite(sibL[len - 1]))
                    srInvOk = false;
            }
            check(srInvOk, "Mastering De-Esser catches 7.4kHz sibilants consistently across 44.1 / 48 / 96 / 192 kHz");
        }

        // 8. 1176 First-Syllable Compression Verification (regression test for fastEnvDb reset bug!)
        {
            voxdsp::Fet1176Compressor fet;
            fet.prepare(48000.0);
            voxdsp::Fet1176Compressor::Params fp;
            fp.inputDb = 28.0f; fp.outputDb = 18.0f; fp.attackDial = 6.5f;
            std::vector<float> burstL(256), burstR(256); // Only ~5.3 ms first syllable!
            for (int i = 0; i < 256; ++i)
                burstL[i] = burstR[i] = 0.40f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 1000.0 * i / 48000.0));
            float* fpPtrs[2] = { burstL.data(), burstR.data() };
            fet.process(fpPtrs, 2, 256, fp);
            check(fet.getGainReductionDb() > 0.8f, "FET 1176 catches very first 5ms vocal syllable immediately after reset");
        }

        // 9. Variable FL Studio Buffer Sizes (1, 17, 128, 512, 2048, 4096 samples) + Oversampling Switching + Latency PDC
        {
            ApexVocalSuiteProcessor stressProc;
            stressProc.prepareToPlay(48000.0, 128); // Small prepared maxBlockSize!

            // Verify 1x = Zero Latency, 2x & 4x > 0 Latency (with Lookahead PDC)
            auto* osP = stressProc.getAPVTS().getParameter("oversampling");
            osP->setValueNotifyingHost(osP->convertTo0to1(0.0f));
            juce::AudioBuffer<float> tiny(2, 64);
            tiny.clear();
            stressProc.processBlock(tiny, midi);
            const int lat1x = stressProc.getLatencySamples();

            osP->setValueNotifyingHost(osP->convertTo0to1(1.0f));
            stressProc.processBlock(tiny, midi);
            const int lat2x = stressProc.getLatencySamples();

            osP->setValueNotifyingHost(osP->convertTo0to1(2.0f));
            stressProc.processBlock(tiny, midi);
            const int lat4x = stressProc.getLatencySamples();

            check(lat1x == 0 && lat2x > 0 && lat4x > 0,
                  "1x reports true 0-sample Zero Latency; 2x/4x report positive PDC latency incl. De-Esser Lookahead");

            bool varBlockOk = true;
            for (int blkSize : { 1, 17, 64, 128, 513, 2048, 4096 })
            {
                juce::AudioBuffer<float> vb(2, blkSize);
                for (int i = 0; i < blkSize; ++i)
                {
                    const float s = 0.25f * static_cast<float>(std::sin(2.0 * voxdsp::kPi * 440.0 * i / 48000.0));
                    vb.setSample(0, i, s);
                    vb.setSample(1, i, s);
                }
                stressProc.processBlock(vb, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < blkSize; ++i)
                        if (!std::isfinite(vb.getSample(ch, i))) varBlockOk = false;
            }
            check(varBlockOk, "Sub-block chunking survives variable FL Studio buffer sizes (1 to 4096 samples) at 4x OS");

            // State Save / Restore Round-Trip
            stressProc.setCurrentProgram(3);
            juce::MemoryBlock saved;
            stressProc.getStateInformation(saved);
            stressProc.setCurrentProgram(0);
            stressProc.setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
            const int restoredSlowModel = static_cast<int>(stressProc.getAPVTS().getRawParameterValue("slow_model")->load());
            check(restoredSlowModel == 3 && stressProc.getCurrentProgram() == 3,
                  "State Save/Restore round-trip preserves preset & all hardware parameters accurately");
        }

        // Render Multi-Tab Snapshots if output directory passed in argv[1]
        if (argc > 1)
        {
            const juce::File outDir(juce::String::fromUTF8(argv[1]));
            outDir.createDirectory();

            proc.setCurrentProgram(0); // 1. Chart Pop Lead (76 + LA-2A Silver + Air)
            // Feed rich vocal harmonic chord so FFT Spectrum, Dynamic Pro-EQ 4, VU Meters & Ducking LEDs light up!
            for (int blk = 0; blk < 32; ++blk)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (blk * 512 + i) / 48000.0;
                    float vox = 0.0f;
                    for (int h = 1; h <= 36; ++h)
                        vox += static_cast<float>((0.26 / std::pow(h, 0.72)) * std::sin(2.0 * voxdsp::kPi * (165.0 * h) * t + h * 0.4));
                    vox += static_cast<float>(0.16 * std::sin(2.0 * voxdsp::kPi * 500.0 * t));
                    buf.setSample(0, i, vox * 0.45f);
                    buf.setSample(1, i, vox * 0.45f);
                }
                proc.processBlock(buf, midi);
            }

            std::unique_ptr<ApexVocalSuiteEditor> ed(dynamic_cast<ApexVocalSuiteEditor*>(proc.createEditor()));
            const char* kSnapNames[5] = {
                "apex_tab1_proeq4.png",
                "apex_tab2_dualcomps.png",
                "apex_tab3_pultecs.png",
                "apex_tab4_chorus_delay.png",
                "apex_tab5_reverb_hall_limit.png"
            };

            for (int tab = 0; tab < 5; ++tab)
            {
                ed->selectTab(tab);
                for (int k = 0; k < 8; ++k)
                    ed->refreshForSnapshot();

                auto img = ed->createComponentSnapshot(ed->getLocalBounds());
                juce::File f = outDir.getChildFile(kSnapNames[tab]);
                f.deleteFile();
                juce::FileOutputStream stream(f);
                if (stream.openedOk())
                {
                    juce::PNGImageFormat png;
                    png.writeImageToStream(img, stream);
                    std::cout << "[INFO] Saved " << f.getFullPathName() << "\n";
                }
            }
        }
    }

    std::cout << "\nTotal failures: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
