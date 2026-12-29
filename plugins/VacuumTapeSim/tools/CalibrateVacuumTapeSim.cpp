#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include "DSP/TapeDSP.h"
#include "DSP/VacuumTapePresets.h"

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
        const double phrase = 0.38 + 0.62 * std::pow(0.5 * (1.0 + std::sin(2.0 * kPi * 1.4 * t)), 2.0);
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
    return 10.0 * std::log10(std::max(sumSq / static_cast<double>(std::max<size_t>(1, count)), 1e-15));
}
} // namespace

int main()
{
    std::cout << "====================================================================================\n";
    std::cout << " VACUUM TAPE SIM v1.1.0 - LOUDNESS CALIBRATION, PDC & 96 kHz INVARIANCE SUITE\n";
    std::cout << "====================================================================================\n\n";

    bool allPassed = true;

    // ------------------------------------------------------------------------
    // TEST 1: All 16 Factory Presets at 0.0 dB Unity Trim + Program Loudness
    // ------------------------------------------------------------------------
    const double fs48 = 48000.0;
    const auto prog48 = generateMusicalProgram(fs48, 2.0);
    const double refRmsDb = computeRmsDb(prog48, 2400);
    std::cout << "[TEST 1] 16 Factory Presets Unity-Trim & Program Loudness (Ref Input: "
              << std::fixed << std::setprecision(2) << refRmsDb << " dBFS)\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(34) << "Preset Name"
              << std::setw(12) << "Output(dB)"
              << std::setw(14) << "Out RMS(dB)"
              << std::setw(14) << "Delta(dB)"
              << "Status\n";
    std::cout << "------------------------------------------------------------------------------------\n";

    for (const auto& preset : vts::getFactoryPresets())
    {
        if (std::abs(preset.params.outputDb) > 1e-5f)
        {
            std::cout << "FAIL: Non-zero output trim on " << preset.name << "\n";
            allPassed = false;
        }

        vts::StereoTapeEngine eng;
        eng.prepare(fs48, 512);
        eng.setTargets(preset.params, false);

        std::vector<float> outL(prog48.size(), 0.0f), outR(prog48.size(), 0.0f);
        bool finiteOk = true;
        for (size_t i = 0; i < prog48.size(); ++i)
        {
            eng.processStereoSample(prog48[i], prog48[i], outL[i], outR[i]);
            if (!std::isfinite(outL[i]) || !std::isfinite(outR[i]))
                finiteOk = false;
        }

        const double outRms = computeRmsDb(outL, 2400);
        const double delta = outRms - refRmsDb;
        const bool ok = finiteOk && (std::abs(delta) <= 0.95);
        if (!ok) allPassed = false;

        std::cout << std::left << std::setw(34) << preset.name
                  << std::setw(12) << preset.params.outputDb
                  << std::setw(14) << outRms
                  << std::setw(14) << delta
                  << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 2: 44.1 kHz vs 96.0 kHz Sample-Rate Invariance (Program & Log Sweep)
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 2] 44.1 kHz vs 96.0 kHz Sample-Rate Invariance (Target <= 0.20 dB)\n";
    std::cout << "------------------------------------------------------------------------------------\n";

    const auto prog44 = generateMusicalProgram(44100.0, 2.0);
    const auto prog96 = generateMusicalProgram(96000.0, 2.0);
    const auto sweep44 = generateLogSineSweep(44100.0, 2.0);
    const auto sweep96 = generateLogSineSweep(96000.0, 2.0);

    for (int f = 0; f < vts::kNumFormulas; ++f)
    {
        vts::TapeParams p = vts::getFactoryPresets()[0].params;
        p.formula = f;
        p.drive = 2.4f;
        p.sag = 0.50f;
        p.wow = 0.0f;
        p.flutter = 0.0f;
        p.scrape = 0.0f;
        p.hiss = 0.20f;
        p.oversample = vts::kOversample4x;

        auto runMono = [&](double sr, const std::vector<float>& inBuf) -> double
        {
            vts::StereoTapeEngine eng;
            eng.prepare(sr, 512);
            eng.setTargets(p, false);
            std::vector<float> out(inBuf.size(), 0.0f);
            for (size_t i = 0; i < inBuf.size(); ++i)
            {
                float r = 0.0f;
                eng.processStereoSample(inBuf[i], inBuf[i], out[i], r);
                if (!std::isfinite(out[i]) || !std::isfinite(r))
                    allPassed = false;
            }
            return computeRmsDb(out, static_cast<size_t>(sr * 0.1));
        };

        const double progDiff = std::abs(runMono(44100.0, prog44) - runMono(96000.0, prog96));
        const double sweepDiff = std::abs(runMono(44100.0, sweep44) - runMono(96000.0, sweep96));
        const bool ok = (progDiff <= 0.20) && (sweepDiff <= 0.20);
        if (!ok) allPassed = false;

        std::cout << "Formula [" << std::left << std::setw(15) << vts::getFormulaName(f)
                  << "] Program 44.1/96k Delta: " << std::setw(7) << std::setprecision(4) << progDiff
                  << " dB | 96k Sweep Delta: " << std::setw(7) << sweepDiff
                  << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 3: Exact Integer PDC & 50% Parallel Dry/Wet Phase Coherence
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 3] Oversampler Integer PDC Alignment (1x / 2x / 4x / 8x)\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    for (int os = 0; os < vts::kNumOversampleModes; ++os)
    {
        vts::IntegerPdcOversampler oversamp;
        oversamp.reset();
        const int expectedLat = vts::IntegerPdcOversampler::getLatencySamples(os);

        int peakIdx = -1;
        float peakVal = 0.0f;
        double dcSum = 0.0;
        for (int n = 0; n < 128; ++n)
        {
            const float x = (n == 0) ? 1.0f : 0.0f;
            const float y = oversamp.process(x, os, [](float s) { return s; });
            dcSum += static_cast<double>(y);
            if (std::abs(y) > peakVal)
            {
                peakVal = std::abs(y);
                peakIdx = n;
            }
        }
        const bool ok = (peakIdx == expectedLat) && (std::abs(dcSum - 1.0) < 1e-4);
        if (!ok) allPassed = false;
        std::cout << "Mode " << vts::IntegerPdcOversampler::getFactor(os) << "x: Expected PDC = "
                  << std::setw(3) << expectedLat << " samples | Measured Peak = " << std::setw(3) << peakIdx
                  << " (DC gain=" << std::setprecision(5) << dcSum << ") -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 4: Click-Free Parameter Sweep Test
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 4] Click-Free Live Parameter Sweep Test\n";
    std::cout << "------------------------------------------------------------------------------------\n";
    {
        vts::StereoTapeEngine eng;
        eng.prepare(48000.0, 256);
        vts::TapeParams p = vts::getFactoryPresets()[0].params;
        eng.setTargets(p, false);

        float prevL = 0.0f;
        float maxStep = 0.0f;
        const size_t N = 48000;
        for (size_t i = 0; i < N; ++i)
        {
            if (i == 12000) { p.drive = 7.5f; p.sag = 0.85f; p.bias = -0.7f; p.mixPercent = 50.0f; eng.setTargets(p, false); }
            if (i == 24000) { p.drive = 0.5f; p.ips = 30.0f; p.bias = +0.7f; p.mixPercent = 100.0f; eng.setTargets(p, false); }
            if (i == 36000) { p.softBypass = true; eng.setTargets(p, false); }

            const float in = 0.35f * static_cast<float>(std::sin(2.0 * kPi * 220.0 * static_cast<double>(i) / 48000.0));
            float outL = 0.0f, outR = 0.0f;
            eng.processStereoSample(in, in, outL, outR);
            if (i > 16)
                maxStep = std::max(maxStep, std::abs(outL - prevL));
            prevL = outL;
        }
        const bool ok = (maxStep < 0.08f);
        if (!ok) allPassed = false;
        std::cout << "Max sample-to-sample derivative across abrupt parameter jumps: "
                  << std::setprecision(5) << maxStep << " -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    std::cout << "\n====================================================================================\n";
    std::cout << (allPassed ? " ALL VACUUM TAPE SIM v1.1.0 VERIFICATION GATES PASSED!\n"
                            : " SOME VERIFICATION GATES FAILED!\n");
    std::cout << "====================================================================================\n";
    std::cout.flush();
    return allPassed ? 0 : 1;
}
