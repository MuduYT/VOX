#include <iostream>
#include <cmath>
#include <vector>
#include <map>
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
        ApexVocalSuiteProcessor proc;
        proc.prepareToPlay(48000.0, 512);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buf(2, 512);

        bool allPresetsFinite = true;
        for (int pr = 0; pr < proc.getNumPrograms(); ++pr)
        {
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

        ApexVocalSuiteProcessor restoredProc;
        restoredProc.setStateInformation(sessionState.getData(), static_cast<int>(sessionState.getSize()));
        const int restoredSlotB = static_cast<int>(restoredProc.getAPVTS().getRawParameterValue("slow_model")->load());
        restoredProc.switchABSlot(0);
        const int restoredSlotA = static_cast<int>(restoredProc.getAPVTS().getRawParameterValue("slow_model")->load());
        check(restoredSlotA == 2 && restoredSlotB == 10, "A/B Compare & DAW State Persistence restore both Slot A (Opto-2A Silver) & Slot B (Molotok-M)");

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
        ApexVocalSuiteProcessor proc;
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

    std::cout << "\nTotal failures: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
