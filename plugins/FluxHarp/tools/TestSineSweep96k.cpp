#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include "../Source/DSP/FluxHarpEngine.h"

int main()
{
    std::cout << "=================================================================\n";
    std::cout << "  FLUXHARP v0.6.0 96 kHz SAMPLE-RATE INVARIANCE & STABILITY AUDIT\n";
    std::cout << "=================================================================\n";

    bool allPassed = true;
    const char* modelNames[16] = {
        "0. Iron Fork (Stage Tine)",
        "1. Bell Dyno (Hardened Tine)",
        "2. Amber Reed (200A Solder)",
        "3. Velvet Reed (140B Tube)",
        "4. Dual Flux (Studio Billet)",
        "5. Sticky Pad (Plucked Reed)",
        "6. Clav-Tine (Tangential Bar)",
        "7. Glass Celeste (Alloy Bar)",
        "8. Electric Grand (CP Wire)",
        "9. Crystal FM-Flux (DX Tine)",
        "10. Kalimba Lamella (Gourd)",
        "11. Magnetic Bow (E-Flux Pad)",
        "12. Vibraphone Bar (Motor)",
        "13. Rosewood Marimba (Tube)",
        "14. Clavinet String (D6)",
        "15. Glass Harmonica (Bowls)"
    };

    for (int m = 0; m < 16; ++m)
    {
        FluxHarpDSP::FluxHarpEngine eng44;
        FluxHarpDSP::FluxHarpEngine eng96;

        eng44.setSampleRate(44100.0);
        eng96.setSampleRate(96000.0);

        auto configure = [m](FluxHarpDSP::FluxHarpEngine& e) {
            e.setTransducerModel(m);
            e.setPickupModel(0); // Matched signature pickup
            e.setBellDecay(0.65f);
            e.setInharmonicity((m == 8) ? 0.15f : ((m == 7) ? 0.85f : 0.50f));
            e.setStrikePosition((m == 6) ? 0.20f : 0.50f);
            e.setAcousticMic(0.38f, 0.65f, 0.70f, (m & 1) == 0);
            e.setPreampModel((m == 3) ? 3 : 0);
            e.setPhaserMix((m == 0) ? 0.45f : 0.0f);
            e.setInharmAlgo(m % 6);
            e.setPmMix((m % 3 == 1) ? 0.55f : 0.0f);
            e.setPmRatio(m % 8);
            e.setPmIndex(0.62f);
            e.setChorusMix(0.25f);
            e.setToneControls(0.18f, 0.08f, 0.12f);
        };
        configure(eng44);
        configure(eng96);

        constexpr int kSamples44 = 44100;
        constexpr int kSamples96 = 96000;

        std::vector<float> buf44L(kSamples44, 0.0f), buf44R(kSamples44, 0.0f);
        std::vector<float> buf96L(kSamples96, 0.0f), buf96R(kSamples96, 0.0f);

        // Trigger bass (A1=33), mid (C4=60), and treble (C6=84), plus a moving-reed retrigger at 0.25s!
        eng44.setSustainPedal(true);
        eng44.noteOn(33, 0.65f);
        eng44.noteOn(60, 0.85f);
        eng44.noteOn(84, 0.92f);
        eng44.processBlock(buf44L.data(), buf44R.data(), kSamples44 / 4);
        eng44.noteOn(60, 0.78f); // Re-strike moving reed!
        eng44.processBlock(buf44L.data() + kSamples44 / 4, buf44R.data() + kSamples44 / 4, kSamples44 - (kSamples44 / 4));

        eng96.setSustainPedal(true);
        eng96.noteOn(33, 0.65f);
        eng96.noteOn(60, 0.85f);
        eng96.noteOn(84, 0.92f);
        eng96.processBlock(buf96L.data(), buf96R.data(), kSamples96 / 4);
        eng96.noteOn(60, 0.78f); // Re-strike moving reed!
        eng96.processBlock(buf96L.data() + kSamples96 / 4, buf96R.data() + kSamples96 / 4, kSamples96 - (kSamples96 / 4));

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

        std::cout << std::left << std::setw(30) << modelNames[m]
                  << " | 44.1k RMS: " << std::fixed << std::setprecision(2) << rms44Db << " dB"
                  << " | 96.0k RMS: " << rms96Db << " dB"
                  << " | Delta: " << deltaDb << " dB "
                  << (pass ? "[PASS]" : "[WARN]") << "\n";
    }

    std::cout << std::string(98, '-') << "\n";
    if (allPassed)
    {
        std::cout << ">>> 96 kHz SAMPLE-RATE INVARIANCE PASSED across all 16 Models + PM Layer + Phaser/Tape + Mic (Delta <= 0.20 dB)! <<<\n";
        return 0;
    }
    return 1;
}
