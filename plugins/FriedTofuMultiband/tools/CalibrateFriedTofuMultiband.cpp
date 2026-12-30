#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include "DSP/FriedTofuMBPresets.h"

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

double computeRmsDb(const std::vector<float>& buf, size_t skip = 0)
{
    double sumSq = 0.0;
    size_t count = 0;
    for (size_t i = skip; i < buf.size(); ++i)
    {
        sumSq += static_cast<double>(buf[i]) * static_cast<double>(buf[i]);
        ++count;
    }
    return 10.0 * std::log10(std::max(sumSq / static_cast<double>(std::max<size_t>(1, count)), 1e-18));
}
} // namespace

int main()
{
    std::cout << "====================================================================================\n";
    std::cout << " FRIED TOFU MULTIBAND v1.2.0 - CROSSOVER NULL, CALIBRATION & 96 kHz SUITE\n";
    std::cout << "====================================================================================\n\n";

    bool allPassed = true;

    // ------------------------------------------------------------------------
    // TEST 1: Exact Complementary Linear-Phase FIR Null Test (44.1 / 48 / 96 kHz)
    // ------------------------------------------------------------------------
    std::cout << "[TEST 1] Complementary Linear-Phase 3-Band Null Residual (Target <= -120 dB)\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        FriedTofuDSP::LinearPhaseCrossover3Band xover;
        xover.prepare(sr);
        xover.setCrossoverFrequencies(250.0, 3000.0);
        const int lat = xover.getLatencySamples();

        const auto inSig = generateLogSineSweep(sr, 0.5);
        double maxErr = 0.0;
        for (size_t i = 0; i < inSig.size(); ++i)
        {
            float lo = 0.0f, mid = 0.0f, hi = 0.0f;
            xover.processSample(0, inSig[i], lo, mid, hi);
            xover.advanceWriteIndex();
            if (static_cast<int>(i) >= lat)
            {
                const float ref = inSig[i - static_cast<size_t>(lat)];
                const double err = std::abs(static_cast<double>((lo + mid + hi) - ref));
                maxErr = std::max(maxErr, err);
            }
        }
        const double errDb = 20.0 * std::log10(std::max(maxErr, 1e-12));
        const bool ok = (errDb <= -120.0);
        if (!ok) allPassed = false;
        std::cout << "SR=" << std::setw(6) << static_cast<int>(sr) << " Hz | Taps=" << xover.getNumTaps()
                  << " | PDC=" << std::setw(3) << lat << " smp | Max Null Residual: "
                  << std::fixed << std::setprecision(2) << errDb << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 2: All 16 Factory Presets at 0.0 dB Master Trim + Program Loudness
    // ------------------------------------------------------------------------
    const double fs48 = 48000.0;
    const auto prog48 = generateMusicalProgram(fs48, 1.5);
    const double refRmsDb = computeRmsDb(prog48, 2400);

    std::cout << "\n[TEST 2] 20 Factory Presets Unity-Trim & Program Loudness (Ref: "
              << std::fixed << std::setprecision(2) << refRmsDb << " dBFS)\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(36) << "Preset Name"
              << std::setw(12) << "M.Trim(dB)"
              << std::setw(14) << "Out RMS(dB)"
              << std::setw(14) << "Delta(dB)"
              << "Status\n";
    std::cout << "------------------------------------------------------------------------------------\n";

    for (const auto& preset : FriedTofuDSP::getMBFactoryPresets())
    {
        if (std::abs(preset.params.masterTrimDb) > 1e-5f)
        {
            std::cout << "FAIL: Non-zero masterTrimDb on " << preset.name << "\n";
            allPassed = false;
        }
        FriedTofuDSP::MultibandEngine eng;
        eng.prepare(fs48);
        eng.setTargets(preset.params, false);

        std::vector<float> outL(prog48.size(), 0.0f);
        bool fin = true;
        for (size_t i = 0; i < prog48.size(); ++i)
        {
            float r = 0.0f;
            eng.processStereoSample(prog48[i], prog48[i], outL[i], r);
            if (!std::isfinite(outL[i]) || !std::isfinite(r)) fin = false;
        }
        const double outRms = computeRmsDb(outL, 2400);
        const double delta  = outRms - refRmsDb;
        const bool ok = fin && (std::abs(delta) <= 1.25);
        if (!ok) allPassed = false;

        std::cout << std::left << std::setw(36) << preset.name
                  << std::setw(12) << preset.params.masterTrimDb
                  << std::setw(14) << outRms
                  << std::setw(14) << delta
                  << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 3: 44.1 kHz vs 96.0 kHz Multiband Sample-Rate Invariance
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 3] 44.1 kHz vs 96.0 kHz Sample-Rate Invariance (Target <= 0.20 dB)\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    const auto p44  = generateMusicalProgram(44100.0, 1.5);
    const auto p96  = generateMusicalProgram(96000.0, 1.5);
    const auto sw44 = generateLogSineSweep(44100.0, 1.5);
    const auto sw96 = generateLogSineSweep(96000.0, 1.5);

    for (int idx : { 0, 4, 12 })
    {
        const auto& preset = FriedTofuDSP::getMBFactoryPresets()[static_cast<size_t>(idx)];
        auto run = [&](double sr, const std::vector<float>& inBuf) -> double
        {
            FriedTofuDSP::MultibandEngine eng;
            eng.prepare(sr);
            eng.setTargets(preset.params, false);
            std::vector<float> out(inBuf.size(), 0.0f);
            for (size_t i = 0; i < inBuf.size(); ++i)
            {
                float r = 0.0f;
                eng.processStereoSample(inBuf[i], inBuf[i], out[i], r);
                if (!std::isfinite(out[i])) allPassed = false;
            }
            return computeRmsDb(out, static_cast<size_t>(sr * 0.1));
        };
        const double pd = std::abs(run(44100.0, p44)  - run(96000.0, p96));
        const double sd = std::abs(run(44100.0, sw44) - run(96000.0, sw96));
        const bool ok = (pd <= 0.20) && (sd <= 0.20);
        if (!ok) allPassed = false;
        std::cout << std::left << std::setw(30) << preset.name
                  << " Program Delta: " << std::setw(7) << std::setprecision(4) << pd
                  << " dB | 96k Sweep Delta: " << std::setw(7) << sd << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 4: Minimum-Phase LR4 Zero-Latency Magnitude Flatness & New Features
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 4] Minimum-Phase LR4 Crossover Flatness (0-Latency) & v1.2 Features\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    {
        FriedTofuDSP::LinearPhaseCrossover3Band mpXover;
        mpXover.prepare(48000.0);
        mpXover.setMode(FriedTofuDSP::kCrossoverMinimumPhase);
        mpXover.setCrossoverFrequencies(250.0, 3000.0);
        const int lat = mpXover.getLatencySamples();
        const auto sw = generateLogSineSweep(48000.0, 1.0);
        double inSq = 0.0, sumSq = 0.0;
        for (size_t i = 0; i < sw.size(); ++i)
        {
            float lo = 0.0f, mid = 0.0f, hi = 0.0f;
            mpXover.processSample(0, sw[i], lo, mid, hi);
            if (i > 4800)
            {
                const double s = static_cast<double>(lo + mid + hi);
                inSq  += static_cast<double>(sw[i]) * static_cast<double>(sw[i]);
                sumSq += s * s;
            }
        }
        const double magErrDb = std::abs(10.0 * std::log10(sumSq / std::max(1e-18, inSq)));

        // Also verify Minimum-Phase Delta Null when all 3 bands are bypassed (proves AP-matched dry alignment!)
        FriedTofuDSP::MultibandParams mpP;
        mpP.crossoverMode = FriedTofuDSP::kCrossoverMinimumPhase;
        mpP.oversample    = FriedTofuDSP::kOversample4x;
        mpP.deltaMode     = true;
        mpP.bands[0].bypass = mpP.bands[1].bypass = mpP.bands[2].bypass = true;
        mpP.bands[0].widthPct = mpP.bands[1].widthPct = mpP.bands[2].widthPct = 100.0f;
        FriedTofuDSP::MultibandEngine mpEng;
        mpEng.prepare(48000.0);
        mpEng.setTargets(mpP, false);
        double maxDeltaNull = 0.0;
        for (size_t i = 0; i < sw.size(); ++i)
        {
            float oL = 0.0f, oR = 0.0f;
            mpEng.processStereoSample(sw[i], sw[i], oL, oR);
            if (i > 2400) maxDeltaNull = std::max(maxDeltaNull, static_cast<double>(std::abs(oL)));
        }
        const double deltaNullDb = 20.0 * std::log10(std::max(1e-12, maxDeltaNull));
        const bool ok = (lat == 0 && magErrDb < 0.05 && deltaNullDb <= -110.0);
        if (!ok) allPassed = false;
        std::cout << "Min-Phase LR4 Latency: " << lat << " smp | Mag Error: "
                  << std::setprecision(5) << magErrDb << " dB | Bypassed Delta Null: "
                  << std::setprecision(2) << deltaNullDb << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    std::cout << "\n====================================================================================\n";
    std::cout << (allPassed ? " ALL FRIED TOFU MULTIBAND v1.2.0 VERIFICATION GATES PASSED!\n"
                            : " SOME VERIFICATION GATES FAILED!\n");
    std::cout << "====================================================================================\n";
    std::cout.flush();
    return allPassed ? 0 : 1;
}
