#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <cmath>
#include "../Source/DSP/FluxHarpEngine.h"
#include "../Source/Audio/FluxHarpPresets.h"

static float computeRmsDiffDb(const std::vector<float>& a, const std::vector<float>& b)
{
    double diffSq = 0.0;
    double refSq  = 0.0;
    for (size_t i = 0; i < a.size(); ++i)
    {
        double d = static_cast<double>(a[i] - b[i]);
        diffSq += d * d;
        refSq  += static_cast<double>(a[i] * a[i]);
    }
    return 10.0f * std::log10(static_cast<float>((diffSq + 1e-12) / (refSq + 1e-12)));
}

int main()
{
    std::cout << "=================================================================\n";
    std::cout << "  FLUXHARP PRESET LOUDNESS, UNITY-TRIM & BLOOM CALIBRATION AUDIT \n";
    std::cout << "=================================================================\n";

    FluxHarpDSP::FluxHarpEngine engine;
    const auto& presets = FluxHarpAudio::getFactoryPresets();

    constexpr double kSampleRate = 44100.0;
    constexpr int kNumSamples = 44100 * 2; // 2.0 seconds
    engine.setSampleRate(kSampleRate);

    std::vector<float> bufL(kNumSamples, 0.0f);
    std::vector<float> bufR(kNumSamples, 0.0f);

    std::cout << std::left << std::setw(46) << "Preset Name"
              << std::setw(11) << "Trim(dB)"
              << std::setw(12) << "Peak(dBFS)"
              << std::setw(12) << "RMS(dBFS)"
              << std::setw(12) << "Bloom(pp/mf)"
              << "Status\n";
    std::cout << std::string(98, '-') << "\n";

    bool allPassed = true;

    for (const auto& p : presets)
    {
        auto applyPreset = [&]() {
            engine.reset();
            engine.setTransducerModel(p.model);
            engine.setPickupDistance(p.pickupDistance);
            engine.setPickupSymmetry(p.pickupSymmetry);
            engine.setCoilInductance(p.coilInductance);
            engine.setKeyWoodLevel(p.keyWoodLevel);
            engine.setHammerHardness(p.hammerHardness);
            engine.setUnevenness(p.unevenness);
            engine.setTonebarSustain(p.tonebarSustain);
            engine.setBloomThreshold(p.bloomThreshold);
            engine.setDamperNoiseLevel(p.damperNoiseLevel);
            engine.setPreampDrive(p.preampDrive);
            engine.setToneControls(p.bassBoost, p.bellTreble);
            engine.setVibrato(p.vibRateHz, p.vibDepth, p.vibStereo);
            engine.setRoomMix(p.roomMix);
            engine.setMasterTrimDb(p.masterTrimDb);
        };

        // 1. Test feather-light velocity (pp = 0.16) to verify thin-touch regime
        applyPreset();
        std::fill(bufL.begin(), bufL.end(), 0.0f);
        std::fill(bufR.begin(), bufR.end(), 0.0f);
        engine.noteOn(60, 0.16f);
        engine.processBlock(bufL.data(), bufR.data(), 4096);
        float bloomPP = engine.getLastBloom();

        // 2. Test sweet-spot musical chord (C3, G3, E4, B4 at mf = 0.78)
        applyPreset();
        std::fill(bufL.begin(), bufL.end(), 0.0f);
        std::fill(bufR.begin(), bufR.end(), 0.0f);

        engine.noteOn(48, 0.76f);
        engine.noteOn(55, 0.78f);
        engine.noteOn(64, 0.80f);
        engine.noteOn(71, 0.75f);

        engine.processBlock(bufL.data(), bufR.data(), kNumSamples);
        float bloomMF = engine.getLastBloom();

        float maxPeak = 0.0f;
        double sumSq = 0.0;
        for (int i = 0; i < kNumSamples; ++i)
        {
            float val = 0.5f * (std::abs(bufL[i]) + std::abs(bufR[i]));
            if (val > maxPeak)
                maxPeak = val;
            sumSq += static_cast<double>(val * val);
        }

        float peakDb = (maxPeak > 0.00001f) ? 20.0f * std::log10(maxPeak) : -100.0f;
        float rmsDb  = 20.0f * std::log10(static_cast<float>(std::sqrt(sumSq / kNumSamples)) + 1e-9f);

        bool trimValid  = (std::abs(p.masterTrimDb - 0.0f) < 0.001f);
        bool levelValid = (peakDb <= -3.0f && rmsDb > -30.0f && rmsDb < -12.0f);
        bool bloomValid = (bloomMF > bloomPP + 0.25f);

        bool pass = trimValid && levelValid && bloomValid;
        if (!pass)
            allPassed = false;

        std::ostringstream bloomStr;
        bloomStr << static_cast<int>(bloomPP * 100.0f) << "%->" << static_cast<int>(bloomMF * 100.0f) << "%";

        std::cout << std::left << std::setw(46) << p.name
                  << std::setw(11) << std::fixed << std::setprecision(1) << p.masterTrimDb
                  << std::setw(12) << peakDb
                  << std::setw(12) << rmsDb
                  << std::setw(12) << bloomStr.str()
                  << (pass ? "[PASS]" : "[FAIL]") << "\n";
    }

    std::cout << "\n=================================================================\n";
    std::cout << "  PARAMETER SENSITIVITY & REAL-TIME RESPONSIVENESS AUDIT         \n";
    std::cout << "=================================================================\n";

    auto renderWithMod = [&](auto modifierFn) -> std::vector<float> {
        engine.reset();
        const auto& p = presets[0];
        engine.setTransducerModel(p.model);
        engine.setPickupDistance(p.pickupDistance);
        engine.setPickupSymmetry(p.pickupSymmetry);
        engine.setCoilInductance(p.coilInductance);
        engine.setKeyWoodLevel(p.keyWoodLevel);
        engine.setHammerHardness(p.hammerHardness);
        engine.setUnevenness(p.unevenness);
        engine.setTonebarSustain(p.tonebarSustain);
        engine.setBloomThreshold(p.bloomThreshold);
        engine.setDamperNoiseLevel(p.damperNoiseLevel);
        engine.setPreampDrive(p.preampDrive);
        engine.setToneControls(p.bassBoost, p.bellTreble);
        engine.setVibrato(p.vibRateHz, p.vibDepth, p.vibStereo);
        engine.setRoomMix(p.roomMix);
        engine.setMasterTrimDb(0.0f);

        modifierFn(engine);

        std::vector<float> outL(44100, 0.0f), outR(44100, 0.0f);
        engine.noteOn(60, 0.72f);
        engine.noteOn(65, 0.42f);
        engine.processBlock(outL.data(), outR.data(), 22050);
        engine.noteOff(60);
        engine.processBlock(outL.data() + 22050, outR.data() + 22050, 22050);
        return outL;
    };

    auto checkParam = [&](const char* label, auto minFn, auto maxFn) {
        auto a = renderWithMod(minFn);
        auto b = renderWithMod(maxFn);
        float diffDb = computeRmsDiffDb(a, b);
        bool active = (diffDb > -28.0f);
        if (!active) allPassed = false;
        std::cout << std::left << std::setw(34) << label
                  << " | Min->Max Waveform Delta: " << std::fixed << std::setprecision(1) << diffDb << " dB "
                  << (active ? "[ACTIVE]" : "[INACTIVE!]") << "\n";
    };

    checkParam("1. Pickup Gap (Bark)",      [](auto& e){ e.setPickupDistance(0.0f); },   [](auto& e){ e.setPickupDistance(1.0f); });
    checkParam("2. Pole Voicing Offset",    [](auto& e){ e.setPickupSymmetry(0.0f); },   [](auto& e){ e.setPickupSymmetry(1.0f); });
    checkParam("3. HF Damping (Warmth)",    [](auto& e){ e.setCoilInductance(0.0f); },   [](auto& e){ e.setCoilInductance(1.0f); });
    checkParam("4. Tonebar Sustain",        [](auto& e){ e.setTonebarSustain(0.0f); },   [](auto& e){ e.setTonebarSustain(1.0f); });
    checkParam("5. Pine Key & Harp Thud",   [](auto& e){ e.setKeyWoodLevel(0.0f); },     [](auto& e){ e.setKeyWoodLevel(1.0f); });
    checkParam("6. Hammer Durometer",       [](auto& e){ e.setHammerHardness(0.0f); },   [](auto& e){ e.setHammerHardness(1.0f); });
    checkParam("7. Body Emergence (Bloom)", [](auto& e){ e.setBloomThreshold(0.0f); },   [](auto& e){ e.setBloomThreshold(1.0f); });
    checkParam("8. Sympathetic Harp & Damp",[](auto& e){ e.setDamperNoiseLevel(0.0f); }, [](auto& e){ e.setDamperNoiseLevel(1.0f); });
    checkParam("9. 88-Key Unevenness",      [](auto& e){ e.setUnevenness(0.0f); },       [](auto& e){ e.setUnevenness(1.0f); });
    checkParam("10. Preamp Saturation",     [](auto& e){ e.setPreampDrive(0.0f); },      [](auto& e){ e.setPreampDrive(1.0f); });
    checkParam("11. Bass Boost (115Hz)",    [](auto& e){ e.setToneControls(-1.0f, 0.0f); }, [](auto& e){ e.setToneControls(1.0f, 0.0f); });
    checkParam("12. Bell Air (2.8kHz)",     [](auto& e){ e.setToneControls(0.0f, -1.0f); }, [](auto& e){ e.setToneControls(0.0f, 1.0f); });
    checkParam("13. Lamp Stereo Vibrato",   [](auto& e){ e.setVibrato(4.0f, 0.0f, 1.0f); }, [](auto& e){ e.setVibrato(4.0f, 1.0f, 1.0f); });
    checkParam("14. Studio Spring / Room",  [](auto& e){ e.setRoomMix(0.0f); },          [](auto& e){ e.setRoomMix(1.0f); });

    std::cout << std::string(98, '-') << "\n";
    return allPassed ? 0 : 1;
}
