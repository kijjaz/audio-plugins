#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "../Source/DSP/BrocaEngine.h"
#include "../Source/Audio/BrocaPresets.h"

struct SweepStats
{
    bool finiteOk = true;
    float peakDb = -120.0f;
    float rmsDb = -120.0f;
};

static SweepStats runLogSweep(const BrocaAudio::BrocaPreset& preset, double sampleRate)
{
    constexpr double kDurationSec = 3.0;
    const int numSamples = static_cast<int>(sampleRate * kDurationSec);

    std::vector<float> bufL(static_cast<size_t>(numSamples), 0.0f);
    std::vector<float> bufR(static_cast<size_t>(numSamples), 0.0f);

    // Logarithmic sine sweep 20 Hz -> 20,000 Hz at -14.4 dBFS
    const double f1 = 20.0;
    const double f2 = 20000.0;
    const double k = kDurationSec / std::log(f2 / f1);
    const float amp = std::pow(10.0f, -14.4f / 20.0f) * static_cast<float>(std::sqrt(2.0));

    for (int i = 0; i < numSamples; ++i)
    {
        double t = static_cast<double>(i) / sampleRate;
        double phase = 2.0 * M_PI * f1 * k * (std::exp(t / k) - 1.0);
        float s = amp * static_cast<float>(std::sin(phase));
        bufL[static_cast<size_t>(i)] = s;
        bufR[static_cast<size_t>(i)] = s;
    }

    BrocaDSP::BrocaEngine engine;
    engine.setSampleRate(sampleRate);
    engine.reset();
    engine.setModel(preset.model);
    engine.setParameters(preset.driveDb,
                         preset.reactivity,
                         preset.sourceMorph,
                         preset.consonantCrisp,
                         preset.formantShift,
                         preset.stereoWidth,
                         preset.latents,
                         false,
                         preset.ecoMode,
                         false,
                         preset.dryWetMix,
                         preset.masterTrimDb);

    engine.processBlock(bufL.data(), bufR.data(), numSamples);

    SweepStats st;
    float maxPk = 0.0f;
    double sumSq = 0.0;
    for (int i = 0; i < numSamples; ++i)
    {
        float l = bufL[static_cast<size_t>(i)];
        float r = bufR[static_cast<size_t>(i)];
        if (!std::isfinite(l) || !std::isfinite(r))
        {
            st.finiteOk = false;
            return st;
        }
        maxPk = std::max({ maxPk, std::abs(l), std::abs(r) });
        sumSq += 0.5 * (static_cast<double>(l) * l + static_cast<double>(r) * r);
    }

    st.peakDb = 20.0f * std::log10(maxPk + 1e-9f);
    st.rmsDb  = 20.0f * std::log10(static_cast<float>(std::sqrt(sumSq / numSamples)) + 1e-9f);
    return st;
}

int main()
{
    std::cout << "==============================================================================\n";
    std::cout << "  BROCA v0.1.0 — 96 kHz SINE SWEEP STABILITY & SAMPLE-RATE INVARIANCE TEST    \n";
    std::cout << "==============================================================================\n\n";

    std::cout << std::left << std::setw(28) << "Preset Name"
              << std::setw(13) << "44.1k RMS"
              << std::setw(13) << "96.0k RMS"
              << std::setw(12) << "Delta(dB)"
              << std::setw(12) << "96k Peak"
              << "Status\n";
    std::cout << std::string(86, '-') << "\n";

    bool allPassed = true;
    for (const auto& pr : BrocaAudio::getFactoryPresets())
    {
        SweepStats s44 = runLogSweep(pr, 44100.0);
        SweepStats s96 = runLogSweep(pr, 96000.0);

        float delta = std::abs(s44.rmsDb - s96.rmsDb);
        bool ok = s44.finiteOk && s96.finiteOk && (delta <= 0.20f) && (s96.peakDb < 3.0f);
        if (!ok) allPassed = false;

        std::cout << std::left << std::setw(28) << pr.name
                  << std::setw(13) << std::fixed << std::setprecision(2) << s44.rmsDb
                  << std::setw(13) << std::fixed << std::setprecision(2) << s96.rmsDb
                  << std::setw(12) << std::fixed << std::setprecision(3) << delta
                  << std::setw(12) << std::fixed << std::setprecision(2) << s96.peakDb
                  << (ok ? "PASS [<= 0.20 dB]" : "FAIL") << "\n";
    }

    std::cout << std::string(86, '-') << "\n";
    if (allPassed)
    {
        std::cout << ">>> ALL PRESETS PASSED 96 kHz STABILITY & SAMPLE-RATE PARITY (<= 0.2 dB)! <<<\n";
        return 0;
    }

    std::cerr << ">>> 96 kHz INVARIANCE TEST FAILED <<<\n";
    return 1;
}
