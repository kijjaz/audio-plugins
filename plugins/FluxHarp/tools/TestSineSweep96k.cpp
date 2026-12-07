#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include "../Source/DSP/FluxHarpEngine.h"

int main()
{
    std::cout << "=================================================================\n";
    std::cout << "  FLUXHARP 96 kHz SAMPLE-RATE INVARIANCE & STABILITY AUDIT       \n";
    std::cout << "=================================================================\n";

    bool allPassed = true;
    const char* modelNames[5] = {
        "Iron Fork (Inductive Tine)",
        "Bell Dyno (FET Tine)",
        "Amber Reed (200A Comb)",
        "Velvet Reed (140B Tube)",
        "Dual Flux (Fork + Comb)"
    };

    for (int m = 0; m < 5; ++m)
    {
        FluxHarpDSP::FluxHarpEngine eng44;
        FluxHarpDSP::FluxHarpEngine eng96;

        eng44.setSampleRate(44100.0);
        eng96.setSampleRate(96000.0);

        eng44.setTransducerModel(m);
        eng96.setTransducerModel(m);

        constexpr int kSamples44 = 44100;
        constexpr int kSamples96 = 96000;

        std::vector<float> buf44L(kSamples44, 0.0f), buf44R(kSamples44, 0.0f);
        std::vector<float> buf96L(kSamples96, 0.0f), buf96R(kSamples96, 0.0f);

        // Trigger bass (A1=33), mid (C4=60), and treble (C6=84) across velocities
        eng44.noteOn(33, 0.65f);
        eng44.noteOn(60, 0.85f);
        eng44.noteOn(84, 0.92f);

        eng96.noteOn(33, 0.65f);
        eng96.noteOn(60, 0.85f);
        eng96.noteOn(84, 0.92f);

        eng44.processBlock(buf44L.data(), buf44R.data(), kSamples44);
        eng96.processBlock(buf96L.data(), buf96R.data(), kSamples96);

        bool hasNaN = false;
        for (int i = 0; i < kSamples96; ++i)
        {
            if (std::isnan(buf96L[i]) || std::isinf(buf96L[i]) || std::isnan(buf96R[i]) || std::isinf(buf96R[i]))
            {
                hasNaN = true;
                break;
            }
        }

        if (hasNaN)
        {
            std::cerr << "FAILED: NaN or Inf detected at 96 kHz in model " << modelNames[m] << "!\n";
            return 1;
        }

        double sumSq44 = 0.0;
        for (int i = 0; i < kSamples44; ++i)
        {
            float v = 0.5f * (std::abs(buf44L[i]) + std::abs(buf44R[i]));
            sumSq44 += static_cast<double>(v * v);
        }
        float rms44Db = 20.0f * std::log10(static_cast<float>(std::sqrt(sumSq44 / kSamples44)) + 1e-9f);

        double sumSq96 = 0.0;
        for (int i = 0; i < kSamples96; ++i)
        {
            float v = 0.5f * (std::abs(buf96L[i]) + std::abs(buf96R[i]));
            sumSq96 += static_cast<double>(v * v);
        }
        float rms96Db = 20.0f * std::log10(static_cast<float>(std::sqrt(sumSq96 / kSamples96)) + 1e-9f);

        float deltaDb = std::abs(rms44Db - rms96Db);
        bool pass = (deltaDb <= 0.20f);
        if (!pass)
            allPassed = false;

        std::cout << std::left << std::setw(28) << modelNames[m]
                  << " | 44.1k RMS: " << std::fixed << std::setprecision(2) << rms44Db << " dB"
                  << " | 96.0k RMS: " << rms96Db << " dB"
                  << " | Delta: " << deltaDb << " dB "
                  << (pass ? "[PASS]" : "[WARN]") << "\n";
    }

    std::cout << std::string(98, '-') << "\n";
    if (allPassed)
    {
        std::cout << ">>> 96 kHz SAMPLE-RATE INVARIANCE PASSED across all 5 Transducer Models (Delta <= 0.20 dB)! <<<\n";
        return 0;
    }
    return 1;
}

