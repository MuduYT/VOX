#include <iostream>
#include <cmath>
#include <cassert>
#include <vector>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
float generateSineRmsThroughModule(double sr, float freqHz, float ampLin, int numSamples,
                                   const std::function<void(float* const*, int, int)>& fn)
{
    std::vector<float> ch0(static_cast<size_t>(numSamples), 0.0f);
    std::vector<float> ch1(static_cast<size_t>(numSamples), 0.0f);
    for (int i = 0; i < numSamples; ++i)
    {
        const float s = ampLin * static_cast<float>(std::sin(2.0 * voxdsp::kPi * freqHz * i / sr));
        ch0[static_cast<size_t>(i)] = s;
        ch1[static_cast<size_t>(i)] = s;
    }

    float* ptrs[2] = { ch0.data(), ch1.data() };
    fn(ptrs, 2, numSamples);

    // Measure steady-state RMS in second half of buffer
    double sumSq = 0.0;
    const int start = numSamples / 2;
    for (int i = start; i < numSamples; ++i)
    {
        const double v = ch0[static_cast<size_t>(i)];
        if (!std::isfinite(v))
            return -999.0f;
        sumSq += v * v;
    }
    const float rms = static_cast<float>(std::sqrt(sumSq / std::max(1, numSamples - start)));
    return voxdsp::linToDbF(rms);
}
} // namespace

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    constexpr double sr = 48000.0;
    constexpr int N = 24000; // 0.5 sec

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

    // 1. Test Cleanup EQ: 100 Hz Low-Cut + 250 Hz Mud Cut + 500 Hz Dynamic Boxy Cut
    {
        voxdsp::CleanupEQ eq;
        eq.prepare(sr);
        voxdsp::CleanupEQ::Params p;
        p.lowCutChoice = 3; // 100 Hz 24dB/oct
        p.mudFreqHz = 250.0f;
        p.mudCutDb = 6.0f;
        p.boxFreqHz = 500.0f;
        p.boxThreshDb = -24.0f;
        p.boxMaxCutDb = 6.0f;

        const float refDb = voxdsp::linToDbF(0.25f / std::sqrt(2.0f));
        eq.reset();
        const float sub40Db = generateSineRmsThroughModule(sr, 40.0f, 0.25f, N, [&](float* const* c, int ch, int n) { eq.process(c, ch, n, p); });
        eq.reset();
        const float mud250Db = generateSineRmsThroughModule(sr, 250.0f, 0.25f, N, [&](float* const* c, int ch, int n) { eq.process(c, ch, n, p); });
        eq.reset();
        const float box500LoudDb = generateSineRmsThroughModule(sr, 500.0f, 0.25f, N, [&](float* const* c, int ch, int n) { eq.process(c, ch, n, p); });
        const float dynCutMeasured = eq.getDynamicCutDb();
        eq.reset();
        const float clear2kDb = generateSineRmsThroughModule(sr, 2000.0f, 0.25f, N, [&](float* const* c, int ch, int n) { eq.process(c, ch, n, p); });

        check((refDb - sub40Db) > 20.0f, "Cleanup EQ 100Hz 24dB/oct Low-Cut attenuates 40Hz rumble by >20 dB");
        check((refDb - mud250Db) > 4.5f && (refDb - mud250Db) < 7.5f, "Cleanup EQ 250Hz Mud Cut reduces mud accurately (~6 dB)");
        check(dynCutMeasured > 2.5f && (refDb - box500LoudDb) > 2.5f, "Cleanup EQ 500Hz Dynamic Anti-Boxy EQ dynamically attenuates boxy 500Hz energy");
        check(std::abs(refDb - clear2kDb) < 0.6f, "Cleanup EQ leaves vocal 2kHz clarity untouched");
    }

    // 2. Test Vocal Preamp: 1073 Transformer & 610 Tube saturation + DC cleanliness
    {
        voxdsp::VocalPreamp pre;
        pre.prepare(sr);
        voxdsp::VocalPreamp::Params p;
        p.mode = 0; // 1073
        p.driveDb = 12.0f;
        const float out1073 = generateSineRmsThroughModule(sr, 440.0f, 0.3f, N, [&](float* const* c, int ch, int n) { pre.process(c, ch, n, p); });
        const float sat1073 = pre.getSaturationMeter();

        p.mode = 1; // 610 Tube
        pre.reset();
        const float out610 = generateSineRmsThroughModule(sr, 440.0f, 0.3f, N, [&](float* const* c, int ch, int n) { pre.process(c, ch, n, p); });
        const float sat610 = pre.getSaturationMeter();

        check(out1073 > -20.0f && out1073 < 0.0f && sat1073 > 0.02f, "1073 Transformer Preamp generates compensated harmonics");
        check(out610 > -20.0f && out610 < 0.0f && sat610 > 0.02f, "610 Tube Preamp generates warm compensated triode harmonics");
    }

    // 3. Test Vocal De-Esser: Attenuates 7.5 kHz sibilance while preserving 400 Hz vocal fundamental
    {
        voxdsp::VocalDeEsser ds;
        ds.prepare(sr, false);
        voxdsp::VocalDeEsser::Params p;
        p.freqHz = 7500.0f;
        p.thresholdDb = -26.0f;
        p.maxRangeDb = 8.0f;
        p.filterShape = 1; // High-shelf

        const float refDb = voxdsp::linToDbF(0.25f / std::sqrt(2.0f));
        const float vowelDb = generateSineRmsThroughModule(sr, 400.0f, 0.25f, N, [&](float* const* c, int ch, int n) { ds.process(c, ch, n, p); });
        const float vowelGr = ds.getGainReductionDb();

        ds.reset();
        const float sibDb = generateSineRmsThroughModule(sr, 7500.0f, 0.25f, N, [&](float* const* c, int ch, int n) { ds.process(c, ch, n, p); });
        const float sibGr = ds.getGainReductionDb();

        check(vowelGr < 0.5f && std::abs(refDb - vowelDb) < 0.3f, "De-Esser ignores 400Hz open vocal vowel completely");
        check(sibGr > 3.5f && (refDb - sibDb) > 3.0f, "De-Esser smoothly attenuates 7.5kHz harsh sibilance");
    }

    // 4. Test FET 1176 (Rev E, Rev A Blue Stripe & All-Buttons-In)
    {
        voxdsp::Fet1176Compressor fet;
        fet.prepare(sr);
        voxdsp::Fet1176Compressor::Params p;
        p.inputDb = 26.0f;
        p.outputDb = 18.0f;
        p.ratioIndex = 0; // 4:1
        p.revision = 0;   // Blackface
        generateSineRmsThroughModule(sr, 1000.0f, 0.35f, N, [&](float* const* c, int ch, int n) { fet.process(c, ch, n, p); });
        const float grRevE = fet.getGainReductionDb();

        fet.reset();
        p.revision = 1;   // Blue Stripe
        p.ratioIndex = 4; // ALL-Buttons-In
        generateSineRmsThroughModule(sr, 1000.0f, 0.35f, N, [&](float* const* c, int ch, int n) { fet.process(c, ch, n, p); });
        const float grAll = fet.getGainReductionDb();

        check(grRevE > 3.0f && grRevE < 16.0f, "FET 1176 Rev E 4:1 delivers musical vocal gain reduction");
        check(grAll > grRevE, "FET 1176 Rev A + All-Buttons-In delivers stronger British-mode compression");
    }

    // 5. Test Fairchild 660 Vari-Mu Tube Limiter
    {
        voxdsp::Fairchild660Compressor fc;
        fc.prepare(sr);
        voxdsp::Fairchild660Compressor::Params p;
        p.threshold = 6.5f;
        p.timeConstant = 1; // TC 2
        p.makeupDb = 0.0f;
        generateSineRmsThroughModule(sr, 500.0f, 0.35f, N, [&](float* const* c, int ch, int n) { fc.process(c, ch, n, p); });
        const float gr660 = fc.getGainReductionDb();
        check(gr660 > 2.0f && gr660 < 15.0f, "Fairchild 660 Vari-Mu TC-2 delivers smooth tube gain reduction");
    }

    // 6. Test Pultec MEQ-5 & EQP-1A curves
    {
        voxdsp::PultecMEQ5 meq;
        meq.prepare(sr);
        voxdsp::PultecMEQ5::Params mp;
        mp.midDipFreqIdx = 3; // 700 Hz dip
        mp.midDipDial = 6.0f;
        mp.highPeakFreqIdx = 2; // 3 kHz boost
        mp.highPeakDial = 5.0f;

        const float refDb = voxdsp::linToDbF(0.15f / std::sqrt(2.0f));
        const float d700 = generateSineRmsThroughModule(sr, 700.0f, 0.15f, N, [&](float* const* c, int ch, int n) { meq.process(c, ch, n, mp); });
        meq.reset();
        const float b3k = generateSineRmsThroughModule(sr, 3000.0f, 0.15f, N, [&](float* const* c, int ch, int n) { meq.process(c, ch, n, mp); });
        check(d700 < refDb - 3.5f && b3k > refDb + 3.5f, "Pultec MEQ-5 simultaneously dips 700Hz nasality and boosts 3kHz vocal presence");

        voxdsp::PultecEQP1A eqp;
        eqp.prepare(sr);
        voxdsp::PultecEQP1A::Params ep;
        ep.lowFreqIdx = 2; // 60 Hz
        ep.lowBoostDial = 5.0f;
        ep.lowAttenDial = 4.0f;
        ep.highFreqIdx = 5; // 12 kHz
        ep.highBoostDial = 6.0f;
        const float air12k = generateSineRmsThroughModule(sr, 12000.0f, 0.15f, N, [&](float* const* c, int ch, int n) { eqp.process(c, ch, n, ep); });
        check(air12k > refDb + 5.0f, "Pultec EQP-1A delivers silky 12kHz high-frequency air boost");
    }

    // 7. Full Vox76660AudioProcessor End-to-End Chain, Presets, Oversampling, I/O Link & GUI Render
    {
        Vox76660AudioProcessor proc;
        proc.prepareToPlay(48000.0, 512);

        // Test I/O Auto-Link
        auto* inParam = proc.getAPVTS().getParameter("in_gain");
        inParam->setValueNotifyingHost(inParam->convertTo0to1(6.0f));
        const float linkedOut = proc.getAPVTS().getRawParameterValue("out_gain")->load();
        check(std::abs(linkedOut - (-6.0f)) < 0.25f, "I/O Auto-Link automatically compensates Output Gain (-6 dB for +6 dB Input)");
        inParam->setValueNotifyingHost(inParam->convertTo0to1(0.0f));

        // Process multi-tone vocal-like signal across all 6 Factory Presets & Oversampling modes
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buf(2, 512);
        bool allFinite = true;

        for (int preset = 0; preset < proc.getNumPrograms(); ++preset)
        {
            proc.setCurrentProgram(preset);
            auto* osParam = proc.getAPVTS().getParameter("oversampling");
            osParam->setValueNotifyingHost(osParam->convertTo0to1(static_cast<float>(preset % 3)));

            for (int block = 0; block < 20; ++block)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (block * 512 + i) / 48000.0;
                    const float voxSim = static_cast<float>(
                        0.22 * std::sin(2.0 * voxdsp::kPi * 220.0 * t) +
                        0.14 * std::sin(2.0 * voxdsp::kPi * 500.0 * t) +
                        0.10 * std::sin(2.0 * voxdsp::kPi * 3200.0 * t) +
                        0.08 * std::sin(2.0 * voxdsp::kPi * 7400.0 * t));
                    buf.setSample(0, i, voxSim);
                    buf.setSample(1, i, voxSim);
                }
                proc.processBlock(buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < 512; ++i)
                        if (!std::isfinite(buf.getSample(ch, i)))
                            allFinite = false;
            }
        }
        check(allFinite, "Full 8-stage processor runs cleanly across all 6 Vocal Presets & 1x/2x/4x Oversampling without NaN/Inf");

        // Save GUI preview screenshot if output path passed in argv[1]
        if (argc > 1)
        {
            proc.setCurrentProgram(0); // Lead Vocal Gold
            // Drive a strong block so VU needles show realistic vocal Gain Reduction in the preview!
            for (int block = 0; block < 25; ++block)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const double t = (block * 512 + i) / 48000.0;
                    const float voxSim = static_cast<float>(
                        0.32 * std::sin(2.0 * voxdsp::kPi * 240.0 * t) +
                        0.18 * std::sin(2.0 * voxdsp::kPi * 500.0 * t) +
                        0.15 * std::sin(2.0 * voxdsp::kPi * 7200.0 * t));
                    buf.setSample(0, i, voxSim);
                    buf.setSample(1, i, voxSim);
                }
                proc.processBlock(buf, midi);
            }

            std::unique_ptr<Vox76660AudioProcessorEditor> editor(
                dynamic_cast<Vox76660AudioProcessorEditor*>(proc.createEditor()));
            for (int tick = 0; tick < 8; ++tick)
                editor->refreshMetersForSnapshot();
            auto img = editor->createComponentSnapshot(editor->getLocalBounds());
            juce::File outFile(juce::String::fromUTF8(argv[1]));
            outFile.deleteFile();
            juce::FileOutputStream stream(outFile);
            if (stream.openedOk())
            {
                juce::PNGImageFormat png;
                png.writeImageToStream(img, stream);
                std::cout << "[INFO] Saved GUI snapshot to " << outFile.getFullPathName() << "\n";
            }
        }
    }

    std::cout << "\nTotal failures: " << failures << "\n";
    return failures == 0 ? 0 : 1;
}
