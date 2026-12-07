#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <cstdint>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "../Source/DSP/BrocaEngine.h"
#include "../Source/Audio/BrocaPresets.h"

/**
 * Automated Loudness & Unity-Trim (0.0 dB) Calibration Harness for Broca v0.1.0.
 * Synthesizes a dynamic musical + syllabic + unvoiced transient program signal at -14.40 dBFS RMS
 * and verifies that every factory preset sits at 0.0 dB master trim and within +/- 0.50 dB of target.
 */
int main()
{
    std::cout << "==============================================================================\n";
    std::cout << "  BROCA v0.1.0 — PRESET LOUDNESS & UNITY-TRIM (0.0 dB) CALIBRATION AUDIT      \n";
    std::cout << "==============================================================================\n";

    BrocaDSP::BrocaEngine engine;
    const auto& presets = BrocaAudio::getFactoryPresets();

    constexpr double kSampleRate = 44100.0;
    constexpr int kNumSamples = 44100 * 4; // 4 seconds of musical/dialogue rhythmic phrases

    std::vector<float> stimL(kNumSamples, 0.0f);
    std::vector<float> stimR(kNumSamples, 0.0f);

    uint32_t rng = 0x13579BDFu;
    double rawSq = 0.0;
    for (int i = 0; i < kNumSamples; ++i)
    {
        double t = static_cast<double>(i) / kSampleRate;
        // Syllabic phrase envelope (~3.2 Hz cadence + crisp transient attacks every 0.3125s)
        double beat = std::fmod(t, 0.3125);
        double env = (1.0 - std::exp(-beat * 180.0)) * std::exp(-beat * 5.2);
        double f0 = 125.0 + 22.0 * std::sin(2.0 * M_PI * 1.1 * t);

        double harmonic = 0.50 * std::sin(2.0 * M_PI * f0 * t)
                        + 0.36 * std::sin(2.0 * M_PI * 2.0 * f0 * t + 0.4)
                        + 0.25 * std::sin(2.0 * M_PI * 3.0 * f0 * t + 0.9)
                        + 0.18 * std::sin(2.0 * M_PI * 5.0 * f0 * t + 1.5)
                        + 0.12 * std::sin(2.0 * M_PI * 9.0 * f0 * t + 2.1);

        // Short unvoiced consonant burst at start of alternate beats
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        double noise = static_cast<double>(static_cast<int32_t>(rng)) / 2147483648.0;
        double burstEnv = (beat < 0.035) ? std::exp(-beat * 90.0) * 0.35 : 0.0;

        float s = static_cast<float>(harmonic * env + noise * burstEnv);
        stimL[i] = s;
        rawSq += static_cast<double>(s) * static_cast<double>(s);
    }

    // Normalize stimulus to exact -14.40 dBFS RMS
    const double targetRms = std::pow(10.0, -14.40 / 20.0);
    const double curRms = std::sqrt(rawSq / kNumSamples);
    const float scale = static_cast<float>(targetRms / curRms);
    for (int i = 0; i < kNumSamples; ++i)
    {
        stimL[i] *= scale;
        stimR[i] = stimL[i];
    }

    const float stimRmsDb = -14.40f;
    std::cout << "Reference Program Stimulus RMS: " << std::fixed << std::setprecision(2)
              << stimRmsDb << " dBFS\n\n";

    std::cout << std::left << std::setw(28) << "Preset Name"
              << std::setw(11) << "Trim(dB)"
              << std::setw(13) << "Peak(dBFS)"
              << std::setw(13) << "RMS(dBFS)"
              << std::setw(12) << "IdealScalar"
              << "Status\n";
    std::cout << std::string(86, '-') << "\n";

    bool allPassed = true;
    engine.setSampleRate(kSampleRate);

    for (const auto& pr : presets)
    {
        engine.reset();
        engine.setModel(pr.model);
        engine.setParameters(pr.driveDb,
                             pr.reactivity,
                             pr.sourceMorph,
                             pr.consonantCrisp,
                             pr.formantShift,
                             pr.stereoWidth,
                             pr.latents,
                             false,
                             pr.ecoMode,
                             false,
                             pr.dryWetMix,
                             pr.masterTrimDb);

        std::vector<float> bufL = stimL;
        std::vector<float> bufR = stimR;
        engine.processBlock(bufL.data(), bufR.data(), kNumSamples);

        float maxPeak = 0.0f;
        double sumSq = 0.0;
        for (int i = 0; i < kNumSamples; ++i)
        {
            float pk = std::max(std::abs(bufL[i]), std::abs(bufR[i]));
            if (pk > maxPeak) maxPeak = pk;
            sumSq += 0.5 * (static_cast<double>(bufL[i]) * bufL[i] + static_cast<double>(bufR[i]) * bufR[i]);
        }

        float peakDb = 20.0f * std::log10(maxPeak + 1e-9f);
        float rmsDb  = 20.0f * std::log10(static_cast<float>(std::sqrt(sumSq / kNumSamples)) + 1e-9f);
        float diffDb = stimRmsDb - rmsDb;
        float suggestedScalar = pr.model.internalCalibrationScalar * std::pow(10.0f, diffDb / 20.0f);

        bool trimOk = (std::abs(pr.masterTrimDb - 0.0f) < 0.001f);
        bool rmsOk  = (std::abs(rmsDb - stimRmsDb) <= 0.50f) && (peakDb <= -0.1f);
        bool pass = trimOk && rmsOk;
        if (!pass) allPassed = false;

        std::cout << std::left << std::setw(28) << pr.name
                  << std::setw(11) << std::fixed << std::setprecision(1) << pr.masterTrimDb
                  << std::setw(13) << std::fixed << std::setprecision(2) << peakDb
                  << std::setw(13) << std::fixed << std::setprecision(2) << rmsDb
                  << std::setw(12) << std::fixed << std::setprecision(3) << suggestedScalar
                  << (pass ? "PASS [Unity 0.0 dB]" : "TUNE") << "\n";
    }

    std::cout << std::string(86, '-') << "\n";
    if (allPassed)
    {
        std::cout << ">>> ALL BROCA v0.1.0 PRESETS PASSED LOUDNESS & UNITY TRIM AUDIT! <<<\n";
        return 0;
    }

    std::cerr << ">>> CALIBRATION NEEDS SCALAR UPDATE ABOVE <<<\n";
    return 1;
}
