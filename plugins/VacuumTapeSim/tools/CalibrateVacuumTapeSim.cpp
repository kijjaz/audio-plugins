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
    std::cout << "========================================================================================\n";
    std::cout << " VACUUM TAPE SIM v1.2.0 - 9-GATE MASTERING, MIX-BUS, LUFS, TRUE-PEAK & 96 kHz SUITE\n";
    std::cout << "========================================================================================\n\n";

    bool allPassed = true;

    // ------------------------------------------------------------------------
    // TEST 1: All 20 Factory Presets at 0.0 dB Unity Trim + Program Loudness
    // ------------------------------------------------------------------------
    const double fs48 = 48000.0;
    const auto prog48 = generateMusicalProgram(fs48, 2.0);
    const double refRmsDb = computeRmsDb(prog48, 2400);
    std::cout << "[TEST 1] 20 Factory Presets Unity-Trim & Program Loudness (Ref Input: "
              << std::fixed << std::setprecision(2) << refRmsDb << " dBFS)\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(36) << "Preset Name"
              << std::setw(12) << "Output(dB)"
              << std::setw(14) << "Out RMS(dB)"
              << std::setw(14) << "Delta(dB)"
              << "Status\n";
    std::cout << "----------------------------------------------------------------------------------------\n";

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
            // Slight natural stereo spread for M/S presets verification
            const float inL = prog48[i];
            const float inR = (i >= 11) ? prog48[i - 11] * 0.96f + prog48[i] * 0.04f : prog48[i];
            eng.processStereoSample(inL, inR, outL[i], outR[i]);
            if (!std::isfinite(outL[i]) || !std::isfinite(outR[i]))
                finiteOk = false;
        }

        const double outRms = 0.5 * (computeRmsDb(outL, 2400) + computeRmsDb(outR, 2400));
        const double delta = outRms - refRmsDb;
        const bool ok = finiteOk && (std::abs(delta) <= 0.95);
        if (!ok) allPassed = false;

        std::cout << std::left << std::setw(36) << preset.name
                  << std::setw(12) << preset.params.outputDb
                  << std::setw(14) << outRms
                  << std::setw(14) << delta
                  << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 2: 44.1 kHz vs 96.0 kHz Sample-Rate Invariance (Oxides + Iron Modes)
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 2] 44.1 kHz vs 96.0 kHz Sample-Rate Invariance (Target <= 0.20 dB)\n";
    std::cout << "----------------------------------------------------------------------------------------\n";

    const auto prog44 = generateMusicalProgram(44100.0, 2.0);
    const auto prog96 = generateMusicalProgram(96000.0, 2.0);
    const auto sweep44 = generateLogSineSweep(44100.0, 2.0);
    const auto sweep96 = generateLogSineSweep(96000.0, 2.0);

    for (int f = 0; f < vts::kNumFormulas; ++f)
    {
        vts::TapeParams p = vts::getFactoryPresets()[0].params;
        p.formula = f;
        p.ironMode = (f % 3); // Exercise Servo Direct, Steel Bus, and Nickel Master!
        p.ironDrive = 60.0f;
        p.sagScHpfHz = 110.0f;
        p.hfReproDb = 1.2f;
        p.drive = 2.4f;
        p.sag = 0.50f;
        p.headBumpPct = 140.0f;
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
                  << " + " << std::setw(13) << vts::getIronName(p.ironMode)
                  << "] Prog: " << std::setw(7) << std::setprecision(4) << progDiff
                  << " dB | 96k Sweep: " << std::setw(7) << sweepDiff
                  << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 3: Exact Integer PDC Alignment (1x/2x/4x/8x + TP LIMIT Lookahead)
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 3] Oversampler & True-Peak Limiter Integer PDC Alignment\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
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
        std::cout << "OS " << vts::IntegerPdcOversampler::getFactor(os) << "x: Expected PDC = "
                  << std::setw(3) << expectedLat << " samples | Measured Peak = " << std::setw(3) << peakIdx
                  << " (DC gain=" << std::setprecision(5) << dcSum << ") -> " << (ok ? "PASS" : "FAIL") << "\n";
    }
    {
        vts::TruePeakFinalizer tpFin;
        tpFin.prepare(48000.0);
        const int expTpLat = tpFin.getLatencySamples(vts::kTpLimit);
        int peakIdx = -1;
        for (int n = 0; n < 256; ++n)
        {
            float l = (n == 0) ? 0.25f : 0.0f, r = l;
            tpFin.processStereo(l, r, vts::kTpLimit, 0.89125f);
            if (std::abs(l) > 0.20f) peakIdx = n;
        }
        const bool ok = (peakIdx == expTpLat);
        if (!ok) allPassed = false;
        std::cout << "TP LIMIT @ 48k: Expected Lookahead PDC = " << std::setw(3) << expTpLat
                  << " samples | Measured Peak = " << std::setw(3) << peakIdx
                  << " -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 4: Click-Free Live Topology, Matrix, Oxide, EQ & OS Switch Test
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 4] Click-Free Live Topology, M/S Matrix, Oxide, EQ & OS Switch Test\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    {
        vts::StereoTapeEngine eng;
        eng.prepare(48000.0, 256);
        vts::TapeParams p = vts::getFactoryPresets()[0].params;
        eng.setTargets(p, false);

        float prevL = 0.0f;
        float maxStep = 0.0f;
        const size_t N = 56000;
        for (size_t i = 0; i < N; ++i)
        {
            if (i == 10000) { p.drive = 7.5f; p.formula = vts::kFormulaCassette; p.ironMode = vts::kIronSteelBus; p.ironDrive = 80.0f; eng.setTargets(p, false); }
            if (i == 20000) { p.oversample = vts::kOversample8x; p.matrixMode = vts::kMatrixMidSide; p.sideDriveDb = 4.0f; eng.setTargets(p, false); }
            if (i == 30000) { p.drive = 0.8f; p.formula = vts::kFormulaGP9Modern; p.ironMode = vts::kIronNickelMaster; p.eqMode = vts::kEqFlat; eng.setTargets(p, false); }
            if (i == 40000) { p.tpMode = vts::kTpLimit; p.tpCeilingDb = -1.0f; eng.setTargets(p, false); }
            if (i == 48000) { p.softBypass = true; eng.setTargets(p, false); }

            const float in = 0.35f * static_cast<float>(std::sin(2.0 * kPi * 220.0 * static_cast<double>(i) / 48000.0));
            float outL = 0.0f, outR = 0.0f;
            eng.processStereoSample(in, in, outL, outR);
            if (i > 32)
                maxStep = std::max(maxStep, std::abs(outL - prevL));
            prevL = outL;
        }
        const bool ok = (maxStep < 0.08f);
        if (!ok) allPassed = false;
        std::cout << "Max sample-to-sample derivative across topology/M-S/oxide/OS/TP jumps: "
                  << std::setprecision(5) << maxStep << " -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 5: Causal Hermite Sub-Sample Delay Guard (0.00 -> 3.00 samples)
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 5] Causal Hermite Sub-Sample Wrap Guard (Stale Poisoned Ring Buffer)\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    {
        const int bufLen = 128;
        std::vector<float> poisoned(static_cast<size_t>(bufLen), 999.0f);
        int writeIdx = 0;
        float maxStep = 0.0f;
        float prevY = 0.0f;
        bool poisonedRead = false;

        for (int n = 0; n < 400; ++n)
        {
            const float x = static_cast<float>(std::sin(2.0 * kPi * 1000.0 * static_cast<double>(n) / 48000.0));
            poisoned[static_cast<size_t>(writeIdx)] = x;
            if (n >= 6)
            {
                const double delay = 3.0 * (static_cast<double>(n - 6) / 394.0);
                const float y = vts::readCausalHermite(poisoned, writeIdx, bufLen, delay);
                if (std::abs(y) > 2.0f || !std::isfinite(y))
                    poisonedRead = true;
                if (n > 7)
                    maxStep = std::max(maxStep, std::abs(y - prevY));
                prevY = y;
            }
            writeIdx = (writeIdx + 1) % bufLen;
        }
        const bool ok = !poisonedRead && (maxStep < 0.16f);
        if (!ok) allPassed = false;
        std::cout << "Poisoned-buffer leak = " << (poisonedRead ? "YES (FAIL)" : "NONE")
                  << " | Max step across 0..3 smp sweep = " << std::setprecision(5) << maxStep
                  << " -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 6: Inertial Capstan Tape-Stop Halt & Spin-Up Recovery
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 6] Inertial Capstan Tape-Stop Halt & Spin-Up Recovery\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    {
        vts::StereoTapeEngine eng;
        eng.prepare(48000.0, 256);
        vts::TapeParams p = vts::getFactoryPresets()[0].params;
        eng.setTargets(p, false);

        auto feed = [&](int samples, double& outEndRmsDb)
        {
            std::vector<float> seg(static_cast<size_t>(samples), 0.0f);
            for (int i = 0; i < samples; ++i)
            {
                const float x = 0.35f * static_cast<float>(std::sin(2.0 * kPi * 330.0 * static_cast<double>(i) / 48000.0));
                float r = 0.0f;
                eng.processStereoSample(x, x, seg[static_cast<size_t>(i)], r);
                if (!std::isfinite(seg[static_cast<size_t>(i)])) allPassed = false;
            }
            outEndRmsDb = computeRmsDb(seg, static_cast<size_t>(samples * 3 / 4));
        };

        double runDb = 0.0, haltedDb = 0.0, recoveredDb = 0.0;
        feed(12000, runDb);
        p.tapeStop = true;  eng.setTargets(p, false);
        feed(36000, haltedDb);
        p.tapeStop = false; eng.setTargets(p, false);
        feed(36000, recoveredDb);

        const bool ok = (haltedDb < -90.0) && (std::abs(recoveredDb - runDb) < 0.25);
        if (!ok) allPassed = false;
        std::cout << "Running RMS: " << std::setprecision(2) << runDb
                  << " dB | Halted RMS: " << haltedDb
                  << " dB | Spin-Up Recovered RMS: " << recoveredDb
                  << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 7: M/S Matrix Center Identity & Elliptical Mono-Bass Transparency
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 7] Mastering M/S Center Identity & Elliptical Mono-Bass Filter\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    {
        auto measureBass = [&](int matrixMode, float monoBassHz, bool outOfPhaseInput) -> std::pair<double, double>
        {
            vts::StereoTapeEngine eng;
            eng.prepare(48000.0, 256);
            vts::TapeParams p = vts::getFactoryPresets()[0].params;
            p.wow = 0.0f; p.flutter = 0.0f; p.scrape = 0.0f; p.crosstalk = 0.0f;
            p.matrixMode = matrixMode;
            p.monoBassHz = monoBassHz;
            eng.setTargets(p, false);

            std::vector<float> midOut(24000, 0.0f), sideOut(24000, 0.0f);
            for (size_t i = 0; i < 24000; ++i)
            {
                const float s = 0.30f * static_cast<float>(std::sin(2.0 * kPi * 40.0 * static_cast<double>(i) / 48000.0));
                float oL = 0.0f, oR = 0.0f;
                eng.processStereoSample(s, outOfPhaseInput ? -s : s, oL, oR);
                midOut[i]  = 0.5f * (oL + oR);
                sideOut[i] = 0.5f * (oL - oR);
            }
            return { computeRmsDb(midOut, 4800), computeRmsDb(sideOut, 4800) };
        };

        const auto lrCenter = measureBass(vts::kMatrixStereoLR, 20.0f, false);
        const auto msCenter = measureBass(vts::kMatrixMidSide, 180.0f, false);
        const auto sideOff  = measureBass(vts::kMatrixMidSide, 20.0f,  true);
        const auto sideMono = measureBass(vts::kMatrixMidSide, 180.0f, true);

        const double centerDiffDb = std::abs(lrCenter.first - msCenter.first);
        const double sideCutDb    = sideOff.second - sideMono.second;
        const bool ok = (centerDiffDb < 0.02) && (sideCutDb > 11.0);
        if (!ok) allPassed = false;
        std::cout << "Center 40 Hz L/R vs M/S(180Hz Mono-Bass) Delta: " << std::setprecision(4) << centerDiffDb
                  << " dB | 40 Hz Side Attenuation: " << std::setprecision(2) << sideCutDb
                  << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 8: Mix-Bus B+ SAG HPF Bass-Thrust & Offline-Bounce Audition Guard
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 8] Mix-Bus SAG HPF Bass-Thrust & Offline-Bounce Audition Safety Guard\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    {
        auto runSubSag = [&](float sagHpfHz) -> float
        {
            vts::StereoTapeEngine eng;
            eng.prepare(48000.0, 256);
            vts::TapeParams p = vts::getFactoryPresets()[4].params; // Drum Bus Fat Sag
            p.sag = 0.95f;
            p.sagScHpfHz = sagHpfHz;
            eng.setTargets(p, false);
            for (int i = 0; i < 24000; ++i)
            {
                const float sub = 0.85f * static_cast<float>(std::sin(2.0 * kPi * 42.0 * static_cast<double>(i) / 48000.0));
                float oL = 0.0f, oR = 0.0f;
                eng.processStereoSample(sub, sub, oL, oR);
            }
            return eng.getLiveSagDb();
        };

        const float sagFull = runSubSag(20.0f);
        const float sagThrust = runSubSag(220.0f);

        // Offline bounce safety guard: set SIDE solo on mono center input;
        // in realtime it cancels to silence (<-90 dB), in offline bounce it must match normal stereo!
        auto runMonitorGuard = [](bool offlineRender) -> double
        {
            vts::StereoTapeEngine eng;
            eng.prepare(48000.0, 256);
            vts::TapeParams pGuard = vts::getFactoryPresets()[0].params;
            pGuard.wow = 0.0f; pGuard.flutter = 0.0f; pGuard.scrape = 0.0f;
            pGuard.monitorMode = vts::kMonSide;
            pGuard.deltaListen = false;
            eng.setTargets(pGuard, offlineRender);
            std::vector<float> buf(12000, 0.0f);
            for (size_t i = 0; i < 12000; ++i)
            {
                const float x = 0.40f * static_cast<float>(std::sin(2.0 * kPi * 440.0 * static_cast<double>(i) / 48000.0));
                float oR = 0.0f;
                eng.processStereoSample(x, x, buf[i], oR);
            }
            return computeRmsDb(buf, 2400);
        };
        const double rtSideSoloDb = runMonitorGuard(false);
        const double offlineDb    = runMonitorGuard(true);
        const bool ok = (sagFull < -1.2f) && (sagThrust > sagFull + 1.0f)
                     && (rtSideSoloDb < -90.0) && (offlineDb > -18.0);
        if (!ok) allPassed = false;
        std::cout << "42 Hz Sub Sag (20 Hz SC): " << std::setprecision(2) << sagFull
                  << " dB vs (220 Hz Thrust): " << sagThrust
                  << " dB | RT Side-Solo: " << rtSideSoloDb
                  << " dB vs Offline Guard: " << offlineDb
                  << " dB -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    // ------------------------------------------------------------------------
    // TEST 9: ITU-R BS.1770-4 LUFS Accuracy & 4x Inter-Sample True-Peak Ceiling
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 9] ITU-R BS.1770-4 LUFS Accuracy & 4x Inter-Sample True-Peak Limiter\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    {
        auto measureSineLufs = [](double sr) -> float
        {
            vts::KWeightedLufsMeter meter;
            meter.prepare(sr);
            const double amp = std::pow(10.0, -14.0 / 20.0); // Stereo -14.00 dBFS peak 997 Hz sine -> -14.00 LUFS!
            const int total = static_cast<int>(sr * 3.4);
            for (int n = 0; n < total; ++n)
            {
                const float s = static_cast<float>(amp * std::sin(2.0 * kPi * 997.0 * static_cast<double>(n) / sr));
                meter.processStereo(s, s);
            }
            return meter.getShortTermLufs();
        };

        const float lufs44 = measureSineLufs(44100.0);
        const float lufs96 = measureSineLufs(96000.0);

        // Worst-case +3.01 dB inter-sample overshoot signal: 45-deg phase fs/4 cosine driven at +3.5 dBFS!
        vts::TruePeakFinalizer lim;
        lim.prepare(48000.0);
        vts::TruePeakDetector4x verifyDet;
        const float ceilDb = -1.0f;
        const float ceilLin = std::pow(10.0f, ceilDb / 20.0f);
        float maxPostTp = 0.0f;
        for (int n = 0; n < 24000; ++n)
        {
            const float x = 1.50f * static_cast<float>(std::cos(0.5 * kPi * static_cast<double>(n) + 0.25 * kPi));
            float l = x, r = x;
            lim.processStereo(l, r, vts::kTpLimit, ceilLin);
            float tpL = 0.0f, tpR = 0.0f;
            verifyDet.processStereo(l, r, tpL, tpR);
            if (n > 2000)
                maxPostTp = std::max(maxPostTp, std::max(tpL, tpR));
        }
        const float maxPostDbtp = 20.0f * std::log10(std::max(1e-6f, maxPostTp));

        const bool lufsOk = (std::abs(lufs44 - (-14.0f)) <= 0.12f) && (std::abs(lufs96 - (-14.0f)) <= 0.12f);
        const bool tpOk   = (maxPostDbtp <= ceilDb + 0.05f) && (maxPostDbtp >= ceilDb - 0.35f);
        const bool ok     = lufsOk && tpOk;
        if (!ok) allPassed = false;

        std::cout << "BS.1770-4 997 Hz (-14.00 LUFS ref): 44.1k=" << std::setprecision(2) << lufs44
                  << " LUFS, 96k=" << lufs96
                  << " LUFS | fs/4 +6.5 dBTP Torture -> Clamped Peak=" << maxPostDbtp
                  << " dBTP (Ceil -1.00) -> " << (ok ? "PASS" : "FAIL") << "\n";
    }

    std::cout << "\n========================================================================================\n";
    std::cout << (allPassed ? " ALL VACUUM TAPE SIM v1.2.0 (9/9) VERIFICATION GATES PASSED!\n"
                            : " SOME VERIFICATION GATES FAILED!\n");
    std::cout << "========================================================================================\n";
    std::cout.flush();
    return allPassed ? 0 : 1;
}
