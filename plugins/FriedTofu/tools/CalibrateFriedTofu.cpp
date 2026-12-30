#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include "DSP/FriedTofuPresets.h"

namespace
{
constexpr double kPi = 3.14159265358979323846;

std::vector<float> generateMusicalProgram(double fs, double durationSec)
{
    const size_t N = static_cast<size_t>(fs * durationSec);
    std::vector<float> sig(N, 0.0f);
    for (size_t i = 0; i < N; ++i)
    {
        const double t = static_cast<double>(i) / fs;
        const double phrase = 0.38 + 0.62 * std::pow(0.5 * (1.0 + std::sin(2.0 * kPi * 1.5 * t)), 2.0);
        const double transient = (std::fmod(t, 0.5) < 0.035) ? 1.55 : 0.78;
        double s = 0.44 * std::sin(2.0 * kPi * 110.0 * t)
                 + 0.34 * std::sin(2.0 * kPi * 220.0 * t + 0.4)
                 + 0.25 * std::sin(2.0 * kPi * 440.0 * t + 1.1)
                 + 0.18 * std::sin(2.0 * kPi * 1250.0 * t + 2.0)
                 + 0.11 * std::sin(2.0 * kPi * 3600.0 * t + 0.7);
        sig[i] = static_cast<float>(s * phrase * transient * 0.70);
    }
    return sig;
}

std::vector<float> generateLogSineSweep(double fs, double durationSec, double f0 = 20.0, double f1 = 18000.0)
{
    const size_t N = static_cast<size_t>(fs * durationSec);
    std::vector<float> sig(N, 0.0f);
    const double k = std::log(f1 / f0) / durationSec;
    for (size_t i = 0; i < N; ++i)
    {
        const double t = static_cast<double>(i) / fs;
        const double phase = 2.0 * kPi * f0 * (std::exp(k * t) - 1.0) / k;
        sig[i] = static_cast<float>(0.45 * std::sin(phase));
    }
    return sig;
}

double computeRmsDb(const std::vector<float>& bufL, const std::vector<float>& bufR, size_t skip = 0)
{
    double sumSq = 0.0;
    size_t count = 0;
    for (size_t i = skip; i < bufL.size(); ++i)
    {
        sumSq += 0.5 * (static_cast<double>(bufL[i]) * static_cast<double>(bufL[i])
                      + static_cast<double>(bufR[i]) * static_cast<double>(bufR[i]));
        ++count;
    }
    return 10.0 * std::log10(std::max(sumSq / static_cast<double>(std::max<size_t>(1, count)), 1e-15));
}
} // namespace

int main()
{
    std::cout << "====================================================================================\n";
    std::cout << " FRIED TOFU v1.2.0 - REACTIVE WDF CALIBRATION, PDC & 96 kHz INVARIANCE SUITE\n";
    std::cout << "====================================================================================\n\n";

    bool allPassed = true;

    // ------------------------------------------------------------------------
    // TEST 1: All 16 Factory Presets at 0.0 dB Unity Trim + Program Loudness
    // ------------------------------------------------------------------------
    const double fs48 = 48000.0;
    const auto progL = generateMusicalProgram(fs48, 2.0);
    // Stereo decorrelated Right channel so Side-Only M/S preset has realistic stereo width
    std::vector<float> progR(progL.size(), 0.0f);
    for (size_t i = 0; i < progL.size(); ++i)
        progR[i] = (i >= 14) ? (0.88f * progL[i - 14] + 0.12f * progL[i]) : progL[i];

    const double refRmsDb = computeRmsDb(progL, progR, 2400);
    std::cout << "[TEST 1] 20 Factory Presets Unity-Trim & Program Loudness (Ref Input: "
              << std::fixed << std::setprecision(2) << refRmsDb << " dBFS)\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(36) << "Preset Name"
              << std::setw(12) << "Trim(dB)"
              << std::setw(14) << "Out RMS(dB)"
              << std::setw(14) << "Delta(dB)"
              << "Status\n";
    std::cout << "------------------------------------------------------------------------------------\n";

    for (const auto& preset : FriedTofuDSP::getFactoryPresets())
    {
        if (std::abs(preset.params.trimDb) > 1e-5f)
        {
            std::cout << "FAIL: Non-zero trim on " << preset.name << "\n";
            allPassed = false;
        }

        FriedTofuDSP::FriedTofuEngine eng;
        eng.prepare(fs48);
        eng.setTargets(preset.params, false);

        std::vector<float> outL(progL.size(), 0.0f), outR(progR.size(), 0.0f);
        bool finiteOk = true;
        for (size_t i = 0; i < progL.size(); ++i)
        {
            eng.processStereoSample(progL[i], progR[i], outL[i], outR[i]);
            if (!std::isfinite(outL[i]) || !std::isfinite(outR[i]))
                finiteOk = false;
        }

        const double outRms = computeRmsDb(outL, outR, 2400);
        const double delta  = outRms - refRmsDb;
        const bool ok = finiteOk && (std::abs(delta) <= 1.15);
        if (!ok) allPassed = false;

        std::cout << std::left << std::setw(36) << preset.name
                  << std::setw(12) << preset.params.trimDb
                  << std::setw(14) << outRms
                  << std::setw(14) << delta
                  << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 2: 44.1 kHz vs 96.0 kHz Reactive WDF Sample-Rate Invariance
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 2] 44.1 kHz vs 96.0 kHz Reactive WDF Sample-Rate Invariance (<= 0.20 dB)\n";
    std::cout << "------------------------------------------------------------------------------------\n";

    const auto p44  = generateMusicalProgram(44100.0, 2.0);
    const auto p96  = generateMusicalProgram(96000.0, 2.0);
    const auto sw44 = generateLogSineSweep(44100.0, 2.0);
    const auto sw96 = generateLogSineSweep(96000.0, 2.0);

    for (int d = 0; d < FriedTofuDSP::NumDiodeTypes; ++d)
    {
        FriedTofuDSP::FriedTofuParams p = FriedTofuDSP::getFactoryPresets()[0].params;
        p.diodeA = d;
        p.diodeB = (d + 1) % FriedTofuDSP::NumDiodeTypes;
        p.driveDb = 20.0f;
        p.networkZ = 2200.0f;
        p.capPf = 1500.0f; // Explicitly exercise reactive WDF capacitor C_p!
        p.tightHz = 85.0f;
        p.toneHz = 12000.0f;
        p.oversample = FriedTofuDSP::kOversample4x;

        auto runMono = [&](double sr, const std::vector<float>& inBuf) -> double
        {
            FriedTofuDSP::FriedTofuEngine eng;
            eng.prepare(sr);
            eng.setTargets(p, false);
            std::vector<float> outL(inBuf.size(), 0.0f), outR(inBuf.size(), 0.0f);
            for (size_t i = 0; i < inBuf.size(); ++i)
            {
                eng.processStereoSample(inBuf[i], inBuf[i], outL[i], outR[i]);
                if (!std::isfinite(outL[i])) allPassed = false;
            }
            return computeRmsDb(outL, outR, static_cast<size_t>(sr * 0.1));
        };

        const double progDiff  = std::abs(runMono(44100.0, p44)  - runMono(96000.0, p96));
        const double sweepDiff = std::abs(runMono(44100.0, sw44) - runMono(96000.0, sw96));
        const bool ok = (progDiff <= 0.20) && (sweepDiff <= 0.20);
        if (!ok) allPassed = false;

        std::cout << "Diode [" << std::left << std::setw(18) << FriedTofuDSP::AvailableDiodes[d].name
                  << "] Program 44.1/96k Delta: " << std::setw(7) << std::setprecision(4) << progDiff
                  << " dB | 96k Sweep Delta: " << std::setw(7) << sweepDiff
                  << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 3: Parallel Mix = 50% Phase Coherence (Zero Comb-Filtering Cancellation)
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 3] Parallel Mix (50%) PDC Phase Coherence @ 10 kHz\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    {
        FriedTofuDSP::FriedTofuParams p;
        p.driveDb = -12.0f; // Near-linear small-signal region
        p.diodeA = 3; p.diodeB = 3; // High-headroom Red LED (pure linear passband at -12 dB)
        p.toneHz = 20000.0f;
        p.tightHz = 20.0f;
        p.capPf = 0.0f;
        p.autoGain = false;
        p.mixPercent = 50.0f;
        p.oversample = FriedTofuDSP::kOversample4x;

        FriedTofuDSP::FriedTofuEngine eng;
        eng.prepare(48000.0);
        eng.setTargets(p, false);

        // At -12 dB drive (0.251x) + 100% dry (0.5) + 100% wet (0.5 * 0.251) = 0.6255x if in-phase!
        // If PDC were misaligned by 19 samples at 10 kHz (~4 cycles), phase error would cancel!
        double peakOut = 0.0;
        for (int n = 0; n < 4096; ++n)
        {
            const float x = 0.4f * static_cast<float>(std::sin(2.0 * kPi * 10000.0 * static_cast<double>(n) / 48000.0));
            float yL = 0.0f, yR = 0.0f;
            eng.processStereoSample(x, x, yL, yR);
            if (n > 1024)
                peakOut = std::max(peakOut, static_cast<double>(std::abs(yL)));
        }
        const double expectedInPhasePeak = 0.4 * (0.5 * 1.0 + 0.5 * std::pow(10.0, -12.0 / 20.0));
        const double errDb = std::abs(20.0 * std::log10(peakOut / expectedInPhasePeak));
        const bool ok = (errDb < 0.25);
        if (!ok) allPassed = false;
        std::cout << "10 kHz 50% Mix Peak Phase Error: " << std::setprecision(4) << errDb
                  << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 4: All 8 Diode Models (96 kHz), Dynamic Env & Delta Audition
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 4] 8 Diode Models @ 96 kHz, Dynamic Env & Delta Audition\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    for (int d = 0; d < FriedTofuDSP::NumDiodeTypes; ++d)
    {
        FriedTofuDSP::FriedTofuParams p;
        p.diodeA = d; p.diodeB = d;
        p.driveDb = 18.0f;
        p.dynEnv = (d % 2 == 0) ? 75.0f : -60.0f;
        p.deltaMode = false;
        FriedTofuDSP::FriedTofuEngine eng;
        eng.prepare(96000.0);
        eng.setTargets(p, false);
        double maxAbs = 0.0;
        for (int n = 0; n < 4096; ++n)
        {
            const float x = 0.5f * static_cast<float>(std::sin(2.0 * kPi * 440.0 * n / 96000.0));
            float yL = 0.0f, yR = 0.0f;
            eng.processStereoSample(x, x, yL, yR);
            if (!std::isfinite(yL) || !std::isfinite(yR)) allPassed = false;
            maxAbs = std::max(maxAbs, static_cast<double>(std::abs(yL)));
        }
        p.deltaMode = true;
        eng.setTargets(p, false);
        double deltaRms = 0.0;
        for (int n = 0; n < 2048; ++n)
        {
            const float x = 0.5f * static_cast<float>(std::sin(2.0 * kPi * 440.0 * n / 96000.0));
            float yL = 0.0f, yR = 0.0f;
            eng.processStereoSample(x, x, yL, yR);
            if (!std::isfinite(yL)) allPassed = false;
            if (n > 512) deltaRms += static_cast<double>(yL) * static_cast<double>(yL);
        }
        const bool ok = (maxAbs > 0.01 && deltaRms > 1e-6);
        if (!ok) allPassed = false;
        std::cout << "Diode " << d << " (" << std::setw(18) << std::left << FriedTofuDSP::AvailableDiodes[d].name << std::right
                  << ") | Peak=" << std::setprecision(3) << maxAbs << " | DeltaRMS>0 -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    std::cout << "\n====================================================================================\n";
    std::cout << (allPassed ? " ALL FRIED TOFU v1.2.0 VERIFICATION GATES PASSED!\n"
                            : " SOME VERIFICATION GATES FAILED!\n");
    std::cout << "====================================================================================\n";
    std::cout.flush();
    return allPassed ? 0 : 1;
}
