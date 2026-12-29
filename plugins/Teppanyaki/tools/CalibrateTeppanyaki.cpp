#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

#include "DSP/TeppanyakiEngine.h"
#include "DSP/TeppanyakiPresets.h"

/**
 * Automated Verification Harness for Teppanyaki v0.0.3 (AGENTS.md Rules 2 & 3):
 * 1. Verifies all 24 factory presets have Master Trim == 0.0 dB (Unity) and balanced loudness
 *    (within +-0.50 dB of reference input) on nominal musical program audio (~ -14.4 dBFS RMS).
 * 2. Verifies 44.1 kHz vs 96.0 kHz Sample-Rate Invariance (<= 0.20 dB RMS delta, zero NaN/Inf).
 * 3. Verifies v0.0.3 Maxwell-Debye Bidirectional Bass Multiplier (<1.0x tight vs >1.0x bloom),
 *    V54 Tube / 162 FET Preamp gain parity, Cryogenic FREEZE sustain stability, Sidechain DUCK
 *    attenuation, Mechanical Damper Brake choke, and L1-resident Real-Time CPU + Auto-Sleep.
 */
static void generateMusicalProgramStereo(double fs, double durationSec, std::vector<float>& outL, std::vector<float>& outR)
{
    const size_t N = static_cast<size_t>(fs * durationSec);
    outL.assign(N, 0.0f);
    outR.assign(N, 0.0f);

    uint32_t seedL = 0x1402401u;
    uint32_t seedR = 0x7E99A21u;
    auto nextWhite = [](uint32_t& s) -> double
    {
        s = s * 1664525u + 1013904223u;
        return (static_cast<double>(s >> 8) / 8388608.0) - 1.0;
    };

    double b0L = 0, b1L = 0, b2L = 0, lpL = 0, hpL = 0;
    double b0R = 0, b1R = 0, b2R = 0, lpR = 0, hpR = 0;
    const double hpAlpha = std::exp(-2.0 * M_PI * 75.0 / fs);
    const double lpAlpha = std::exp(-2.0 * M_PI * 7500.0 / fs);

    double ph1 = 0.0, ph2 = 0.0, ph3 = 0.0;

    for (size_t i = 0; i < N; ++i)
    {
        const double t = static_cast<double>(i) / fs;
        const double wL = nextWhite(seedL);
        const double wR = nextWhite(seedR);

        b0L = 0.99765 * b0L + wL * 0.0990460;
        b1L = 0.96300 * b1L + wL * 0.2965164;
        b2L = 0.57000 * b2L + wL * 1.0526913;
        const double pinkL = (b0L + b1L + b2L + wL * 0.1848) * 0.18;

        b0R = 0.99765 * b0R + wR * 0.0990460;
        b1R = 0.96300 * b1R + wR * 0.2965164;
        b2R = 0.57000 * b2R + wR * 1.0526913;
        const double pinkR = (b0R + b1R + b2R + wR * 0.1848) * 0.18;

        hpL = hpAlpha * hpL + (1.0 - hpAlpha) * pinkL;
        lpL = lpAlpha * lpL + (1.0 - lpAlpha) * (pinkL - hpL);
        hpR = hpAlpha * hpR + (1.0 - hpAlpha) * pinkR;
        lpR = lpAlpha * lpR + (1.0 - lpAlpha) * (pinkR - hpR);

        const double barPhase = std::fmod(t, 0.60);
        const double snareEnv = (barPhase < 0.055) ? (2.40 * std::exp(-barPhase / 0.020)) : 0.65;

        const double vib = 1.0 + 0.018 * std::sin(2.0 * M_PI * 5.4 * t) + 0.025 * std::sin(2.0 * M_PI * 0.7 * t);
        ph1 += 2.0 * M_PI * (196.0 * vib) / fs;
        ph2 += 2.0 * M_PI * (293.66 * vib) / fs;
        ph3 += 2.0 * M_PI * (440.0 * vib) / fs;
        const double music = 0.11 * (std::sin(ph1) + 0.75 * std::sin(ph2) + 0.55 * std::sin(ph3));

        outL[i] = static_cast<float>(lpL * snareEnv + music);
        outR[i] = static_cast<float>(lpR * snareEnv + music * 0.97);
    }

    double sumSq = 0.0;
    for (size_t i = 0; i < N; ++i)
        sumSq += 0.5 * (static_cast<double>(outL[i]) * outL[i] + static_cast<double>(outR[i]) * outR[i]);
    const double curRms = std::sqrt(sumSq / static_cast<double>(N));
    const float targetRms = static_cast<float>(std::pow(10.0, -14.40 / 20.0));
    const float scale = targetRms / static_cast<float>(std::max(1e-9, curRms));
    for (size_t i = 0; i < N; ++i)
    {
        outL[i] *= scale;
        outR[i] *= scale;
    }
}

static std::vector<float> generateLogSineSweep(double fs, double durationSec, double fStart = 20.0, double fEnd = 20000.0)
{
    const size_t N = static_cast<size_t>(fs * durationSec);
    std::vector<float> sig(N, 0.0f);
    const double k = std::log(fEnd / fStart) / durationSec;
    for (size_t i = 0; i < N; ++i)
    {
        const double t = static_cast<double>(i) / fs;
        const double phase = 2.0 * M_PI * fStart * (std::exp(k * t) - 1.0) / k;
        sig[i] = static_cast<float>(0.35 * std::sin(phase));
    }
    return sig;
}

static double computeStereoRmsDb(const std::vector<float>& L, const std::vector<float>& R, size_t skipSamples = 0, size_t endSample = 0)
{
    const size_t stop = (endSample == 0 || endSample > L.size()) ? L.size() : endSample;
    double sumSq = 0.0;
    size_t count = 0;
    for (size_t i = skipSamples; i < stop; ++i)
    {
        sumSq += 0.5 * (static_cast<double>(L[i]) * L[i] + static_cast<double>(R[i]) * R[i]);
        ++count;
    }
    return 10.0 * std::log10(std::max(sumSq / static_cast<double>(std::max<size_t>(1, count)), 1e-15));
}

int main()
{
    std::cout << std::unitbuf;
    std::cout << "========================================================================================\n";
    std::cout << " TEPPANYAKI v0.0.3 -- 24-PRESET CALIBRATION, 96 kHz INVARIANCE & MAXWELL-DEBYE SUITE\n";
    std::cout << "========================================================================================\n\n";

    const double fs48 = 48000.0;
    std::vector<float> inL, inR;
    generateMusicalProgramStereo(fs48, 3.0, inL, inR);
    const size_t skip48 = static_cast<size_t>(0.35 * fs48);
    const double refRmsDb = computeStereoRmsDb(inL, inR, skip48);
    std::cout << "Reference Input Musical Program RMS: " << std::fixed << std::setprecision(2) << refRmsDb << " dBFS\n\n";

    std::cout << std::left << std::setw(36) << "Factory Preset"
              << std::setw(11) << "Trim(dB)"
              << std::setw(13) << "OutRMS(dB)"
              << std::setw(12) << "Delta(dB)"
              << std::setw(12) << "Strain(%)"
              << "Status\n";
    std::cout << "----------------------------------------------------------------------------------------\n";

    const auto& presets = TeppanyakiDSP::getFactoryPresets();
    bool allPassed = true;

    for (const auto& preset : presets)
    {
        TeppanyakiDSP::TeppanyakiEngine eng;
        eng.prepare(fs48, 256);
        eng.setParameters(preset.params);

        std::vector<float> outL(inL.size(), 0.0f);
        std::vector<float> outR(inR.size(), 0.0f);

        float peakStrainPct = 0.0f;
        TeppanyakiDSP::WavefieldSnapshot snap;

        for (size_t offset = 0; offset < inL.size(); offset += 256)
        {
            const int blk = static_cast<int>(std::min<size_t>(256, inL.size() - offset));
            eng.processBlock(inL.data() + offset, inR.data() + offset,
                             outL.data() + offset, outR.data() + offset, blk);
            eng.captureWavefieldSnapshot(snap);
            peakStrainPct = std::max(peakStrainPct, snap.strainPct);
        }

        bool finiteOk = true;
        for (size_t i = 0; i < outL.size(); ++i)
        {
            if (!std::isfinite(outL[i]) || !std::isfinite(outR[i]))
            {
                finiteOk = false;
                break;
            }
        }

        const double outRmsDb = computeStereoRmsDb(outL, outR, skip48);
        const double deltaDb  = outRmsDb - refRmsDb;
        const bool unityOk    = (std::abs(preset.params.trimDb) < 1e-5f);
        const bool levelOk    = (std::abs(deltaDb) <= 0.50);
        const bool ok         = finiteOk && unityOk && levelOk;

        if (!ok)
            allPassed = false;

        std::cout << std::left << std::setw(36) << preset.name
                  << std::setw(11) << std::setprecision(2) << preset.params.trimDb
                  << std::setw(13) << std::setprecision(2) << outRmsDb
                  << std::setw(12) << std::showpos << deltaDb << std::noshowpos
                  << std::setw(12) << std::setprecision(1) << peakStrainPct
                  << (ok ? "PASS" : "FAIL") << "\n";
    }

    // -------------------------------------------------------------------------
    // Test 2: 44.1 kHz vs 96.0 kHz Sample-Rate Invariance (AGENTS.md Rule 3)
    // -------------------------------------------------------------------------
    std::cout << "\n----------------------------------------------------------------------------------------\n";
    std::cout << " 44.1 kHz vs 96.0 kHz SAMPLE-RATE INVARIANCE & SINE SWEEP STABILITY (AGENTS.md Rule 3)\n";
    std::cout << "----------------------------------------------------------------------------------------\n";

    for (int tier = 0; tier <= 3; ++tier)
    {
        const char* tierNames[4] = { "Eco (12k L1)", "Studio (16k L1)", "Ultra (24k)", "Supreme (48k Full)" };

        auto runSweepAtRate = [&](double fs, bool& finiteOut) -> double
        {
            const auto sweep = generateLogSineSweep(fs, 1.8, 20.0, 20000.0);
            TeppanyakiDSP::TeppanyakiParameters p = presets[8].params; // 09. Teppanyaki Hot Iron Sizzle (V54 + Tilt + Sizzle + Bass x < 1)
            p.quality = tier;
            p.mix = 1.0f;

            TeppanyakiDSP::TeppanyakiEngine eng;
            eng.prepare(fs, 256);
            eng.setParameters(p);

            std::vector<float> outL(sweep.size(), 0.0f), outR(sweep.size(), 0.0f);
            eng.processBlock(sweep.data(), sweep.data(), outL.data(), outR.data(), static_cast<int>(sweep.size()));

            finiteOut = true;
            for (size_t i = 0; i < outL.size(); ++i)
            {
                if (!std::isfinite(outL[i]) || !std::isfinite(outR[i]))
                {
                    finiteOut = false;
                    break;
                }
            }
            return computeStereoRmsDb(outL, outR, static_cast<size_t>(0.15 * fs));
        };

        bool fin44 = false, fin96 = false;
        const double rms44 = runSweepAtRate(44100.0, fin44);
        const double rms96 = runSweepAtRate(96000.0, fin96);
        const double diff  = std::abs(rms96 - rms44);
        const bool srOk    = fin44 && fin96 && (diff <= 0.20);
        if (!srOk)
            allPassed = false;

        std::cout << std::left << std::setw(24) << tierNames[tier]
                  << "44.1k: " << std::fixed << std::setprecision(2) << rms44 << " dB | "
                  << "96.0k: " << rms96 << " dB | "
                  << "Delta: " << std::setprecision(3) << diff << " dB  -> "
                  << (srOk ? "PASS (<= 0.20 dB)" : "FAIL") << "\n";
    }

    // -------------------------------------------------------------------------
    // Test 3: v0.0.3 Physics Suite (Maxwell-Debye Bass Mult, Preamps, Freeze, Duck, Brake)
    // -------------------------------------------------------------------------
    std::cout << "\n----------------------------------------------------------------------------------------\n";
    std::cout << " v0.0.3 MAXWELL-DEBYE BASS FIELD, V54/162 PREAMP, CRYO FREEZE, DUCK & BRAKE VERIFICATION\n";
    std::cout << "----------------------------------------------------------------------------------------\n";

    // 3A. Bidirectional Maxwell-Debye Bass Decay Multiplier (115 Hz tail @ 0.40x vs 1.85x)
    {
        auto measureBassTailDrop = [&](float bassMult) -> double
        {
            TeppanyakiDSP::TeppanyakiParameters p = presets[0].params;
            p.mix = 1.0f;
            p.lowCutHz = 25.0f;
            p.sizzleDrive = 0.0f;
            p.decayTime = 2.40f;
            p.bassMult = bassMult;

            TeppanyakiDSP::TeppanyakiEngine eng;
            eng.prepare(fs48, 256);
            eng.setParameters(p);

            std::vector<float> burst(12000, 0.0f), bOutL(12000, 0.0f), bOutR(12000, 0.0f);
            for (size_t i = 0; i < burst.size(); ++i)
                burst[i] = 0.35f * static_cast<float>(std::sin(2.0 * M_PI * 115.0 * static_cast<double>(i) / fs48));
            eng.processBlock(burst.data(), burst.data(), bOutL.data(), bOutR.data(), static_cast<int>(burst.size()));

            std::vector<float> sil(48000, 0.0f), tOutL(48000, 0.0f), tOutR(48000, 0.0f);
            eng.processBlock(sil.data(), sil.data(), tOutL.data(), tOutR.data(), static_cast<int>(sil.size()));

            const double earlyDb = computeStereoRmsDb(tOutL, tOutR, 1000, 8000);
            const double lateDb  = computeStereoRmsDb(tOutL, tOutR, 36000, 47500);
            return earlyDb - lateDb;
        };

        const double dropTight = measureBassTailDrop(0.38f);
        const double dropBloom = measureBassTailDrop(1.85f);
        const bool bassOk = (dropTight > dropBloom + 6.0);
        if (!bassOk)
            allPassed = false;

        std::cout << "Maxwell-Debye 115 Hz 0.8s Decay Drop | Tight (0.38x): "
                  << std::setprecision(1) << dropTight << " dB vs Bloom (1.85x): "
                  << dropBloom << " dB -> " << (bassOk ? "PASS" : "FAIL") << "\n";
    }

    // 3B. Preamp Gain Parity (Clean vs V54 Tube vs 162 FET)
    {
        double preDb[3] = { 0.0, 0.0, 0.0 };
        for (int m = 0; m < 3; ++m)
        {
            TeppanyakiDSP::TeppanyakiParameters p = presets[0].params;
            p.mix = 1.0f;
            p.preampModel = m;
            TeppanyakiDSP::TeppanyakiEngine eng;
            eng.prepare(fs48, 256);
            eng.setParameters(p);
            std::vector<float> oL(inL.size(), 0.0f), oR(inR.size(), 0.0f);
            eng.processBlock(inL.data(), inR.data(), oL.data(), oR.data(), static_cast<int>(inL.size()));
            preDb[m] = computeStereoRmsDb(oL, oR, skip48);
        }
        const double maxPreDiff = std::max(std::abs(preDb[1] - preDb[0]), std::abs(preDb[2] - preDb[0]));
        const bool preOk = (maxPreDiff <= 0.45);
        if (!preOk)
            allPassed = false;

        std::cout << "EMT Preamp Unity Parity              | Clean: " << std::setprecision(2) << preDb[0]
                  << " dB | V54: " << preDb[1] << " dB | 162: " << preDb[2]
                  << " dB (Max Delta " << maxPreDiff << " dB) -> " << (preOk ? "PASS" : "FAIL") << "\n";
    }

    // 3C. Cryogenic FREEZE Sustain Stability (2.0 s zero-loss hold)
    {
        TeppanyakiDSP::TeppanyakiParameters p = presets[0].params;
        p.mix = 1.0f;
        p.decayTime = 1.10f;
        TeppanyakiDSP::TeppanyakiEngine eng;
        eng.prepare(fs48, 256);
        eng.setParameters(p);

        std::vector<float> tmpL(24000, 0.0f), tmpR(24000, 0.0f);
        eng.processBlock(inL.data(), inR.data(), tmpL.data(), tmpR.data(), 24000);

        p.freeze = true;
        eng.setParameters(p);
        std::vector<float> sil(96000, 0.0f), frzL(96000, 0.0f), frzR(96000, 0.0f);
        eng.processBlock(sil.data(), sil.data(), frzL.data(), frzR.data(), 96000);

        const double frzStartDb = computeStereoRmsDb(frzL, frzR, 4000, 24000);
        const double frzEndDb   = computeStereoRmsDb(frzL, frzR, 76000, 95500);
        const double frzDrift   = std::abs(frzEndDb - frzStartDb);
        const bool frzOk = std::isfinite(frzEndDb) && (frzDrift <= 1.25) && !eng.isSleeping();
        if (!frzOk)
            allPassed = false;

        std::cout << "Cryogenic FREEZE 2.0s Sustain Hold   | Start: " << std::setprecision(2) << frzStartDb
                  << " dB -> 2.0s Later: " << frzEndDb << " dB (Drift " << frzDrift << " dB) -> "
                  << (frzOk ? "PASS" : "FAIL") << "\n";
    }

    // 3D. Input-Sidechain Wet Tail Auto-Ducker Verification
    {
        std::vector<float> burstL(24000, 0.0f), burstR(24000, 0.0f);
        for (size_t i = 0; i < burstL.size(); ++i)
            burstL[i] = burstR[i] = 0.55f * static_cast<float>(std::sin(2.0 * M_PI * 260.0 * static_cast<double>(i) / fs48));

        auto runDuckTest = [&](float duckAmt, float& maxGrOut) -> double
        {
            TeppanyakiDSP::TeppanyakiParameters p = presets[0].params;
            p.mix = 1.0f;
            p.duck = duckAmt;
            TeppanyakiDSP::TeppanyakiEngine eng;
            eng.prepare(fs48, 256);
            eng.setParameters(p);
            std::vector<float> oL(burstL.size(), 0.0f), oR(burstR.size(), 0.0f);
            maxGrOut = 0.0f;
            TeppanyakiDSP::WavefieldSnapshot snap;
            for (size_t pos = 0; pos < burstL.size(); pos += 256)
            {
                const int blk = static_cast<int>(std::min<size_t>(256, burstL.size() - pos));
                eng.processBlock(burstL.data() + pos, burstR.data() + pos, oL.data() + pos, oR.data() + pos, blk);
                eng.captureWavefieldSnapshot(snap);
                maxGrOut = std::max(maxGrOut, snap.duckReductionDb);
            }
            return computeStereoRmsDb(oL, oR, 4000);
        };

        float gr0 = 0.0f, gr1 = 0.0f;
        const double wetNoDuck = runDuckTest(0.0f, gr0);
        const double wetDucked = runDuckTest(0.85f, gr1);
        const bool duckOk = ((wetNoDuck - wetDucked) >= 4.0) && (gr1 >= 4.0f);
        if (!duckOk)
            allPassed = false;

        std::cout << "Sidechain Auto-Ducker (85% DUCK)     | Wet Attenuation: " << std::setprecision(2)
                  << (wetNoDuck - wetDucked) << " dB (Meter GR -" << gr1 << " dB) -> "
                  << (duckOk ? "PASS" : "FAIL") << "\n";
    }

    // 3E. Mechanical Damper Brake Verification
    {
        TeppanyakiDSP::TeppanyakiParameters p = presets[3].params; // 6.4s Cathedral Plate
        p.mix = 1.0f;
        TeppanyakiDSP::TeppanyakiEngine eng;
        eng.prepare(48000.0, 256);
        eng.setParameters(p);

        std::vector<float> burst(12000, 0.0f), outL(12000, 0.0f), outR(12000, 0.0f);
        for (size_t i = 0; i < burst.size(); ++i)
            burst[i] = 0.5f * static_cast<float>(std::sin(2.0 * M_PI * 330.0 * static_cast<double>(i) / 48000.0));
        eng.processBlock(burst.data(), burst.data(), outL.data(), outR.data(), static_cast<int>(burst.size()));
        const double activeDb = computeStereoRmsDb(outL, outR, 4000);

        p.damperBrake = true;
        eng.setParameters(p);
        std::vector<float> silence(12000, 0.0f), tailL(12000, 0.0f), tailR(12000, 0.0f);
        eng.processBlock(silence.data(), silence.data(), tailL.data(), tailR.data(), static_cast<int>(silence.size()));
        const double chokedDb = computeStereoRmsDb(tailL, tailR, 9600);
        const bool brakeOk = (activeDb - chokedDb >= 35.0);
        if (!brakeOk)
            allPassed = false;

        std::cout << "Mechanical Damper Brake (250 ms)     | Choke Attenuation: "
                  << std::setprecision(1) << (activeDb - chokedDb) << " dB -> "
                  << (brakeOk ? "PASS" : "FAIL") << "\n";
    }

    // -------------------------------------------------------------------------
    // Test 4: Real-Time CPU Performance & Smart Tail Auto-Sleep Benchmark
    // -------------------------------------------------------------------------
    std::cout << "\n----------------------------------------------------------------------------------------\n";
    std::cout << " REAL-TIME CPU BENCHMARK (48 kHz, 128-sample DAW blocks, Sizzle + Maxwell-Debye + V54 ON)\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    {
        std::vector<float> benchInL, benchInR;
        generateMusicalProgramStereo(fs48, 3.0, benchInL, benchInR);

        const char* tierNames[4] = { "Eco (12k L1)", "Studio (16k L1 Default)", "Ultra (24k)", "Supreme (48k Bounce)" };
        const double maxAllowedCpu[4] = { 25.0, 35.0, 120.0, 400.0 };

        for (int tier = 0; tier <= 3; ++tier)
        {
            TeppanyakiDSP::TeppanyakiParameters p = presets[8].params; // Hot Iron Sizzle (Sizzle ON + BassMult 0.90 + V54 Tube + Tilt!)
            p.quality = tier;

            TeppanyakiDSP::TeppanyakiEngine eng;
            eng.prepare(fs48, 128);
            eng.setParameters(p);

            std::vector<float> outL(benchInL.size()), outR(benchInR.size());
            eng.processBlock(benchInL.data(), benchInR.data(), outL.data(), outR.data(), 1024);

            const auto t0 = std::chrono::high_resolution_clock::now();
            for (size_t pos = 0; pos < benchInL.size(); pos += 128)
            {
                const int blk = static_cast<int>(std::min<size_t>(128, benchInL.size() - pos));
                eng.setParameters(p);
                eng.processBlock(benchInL.data() + pos, benchInR.data() + pos, outL.data() + pos, outR.data() + pos, blk);
            }
            const auto t1 = std::chrono::high_resolution_clock::now();
            const double sec = std::chrono::duration<double>(t1 - t0).count();
            const double audioDur = static_cast<double>(benchInL.size()) / fs48;
            const double rtCpuPct = (sec / audioDur) * 100.0;
            const bool cpuOk = (rtCpuPct <= maxAllowedCpu[tier]);
            if (!cpuOk)
                allPassed = false;

            TeppanyakiDSP::WavefieldSnapshot snap;
            eng.captureWavefieldSnapshot(snap);

            std::cout << std::left << std::setw(26) << tierNames[tier]
                      << "Grid: " << std::setw(4) << snap.gridNx << "x" << std::setw(3) << snap.gridNy
                      << " (" << std::setw(5) << (snap.gridNx * snap.gridNy) << " cells) | "
                      << "RT CPU: " << std::fixed << std::setprecision(2) << std::setw(6) << rtCpuPct << "%  "
                      << "(~" << std::setprecision(1) << (100.0 / std::max(0.01, rtCpuPct)) << " plugins/core) -> "
                      << (cpuOk ? "PASS" : "FAIL") << "\n";
        }

        // Verify Smart Tail Auto-Sleep engagement on silence
        TeppanyakiDSP::TeppanyakiParameters p = presets[13].params; // Tight Felt Snare Plate (1.05s)
        TeppanyakiDSP::TeppanyakiEngine eng;
        eng.prepare(fs48, 128);
        eng.setParameters(p);

        std::vector<float> tmpL(4096, 0.0f), tmpR(4096, 0.0f);
        eng.processBlock(benchInL.data(), benchInR.data(), tmpL.data(), tmpR.data(), 4096);
        std::vector<float> sil(static_cast<size_t>(3.5 * fs48), 0.0f), sOutL(sil.size()), sOutR(sil.size());
        eng.processBlock(sil.data(), sil.data(), sOutL.data(), sOutR.data(), static_cast<int>(sil.size()));

        const bool enteredSleep = eng.isSleeping();
        const auto ts0 = std::chrono::high_resolution_clock::now();
        for (size_t pos = 0; pos < sil.size(); pos += 128)
        {
            const int blk = static_cast<int>(std::min<size_t>(128, sil.size() - pos));
            eng.processBlock(sil.data() + pos, sil.data() + pos, sOutL.data() + pos, sOutR.data() + pos, blk);
        }
        const auto ts1 = std::chrono::high_resolution_clock::now();
        const double sleepCpuPct = (std::chrono::duration<double>(ts1 - ts0).count() / 3.5) * 100.0;
        if (!enteredSleep)
            allPassed = false;

        std::cout << std::left << std::setw(26) << "Smart Idle Tail Auto-Sleep"
                  << "Asleep: " << (enteredSleep ? "YES" : "NO ") << "                | "
                  << "RT CPU: " << std::fixed << std::setprecision(3) << sleepCpuPct << "%  -> "
                  << (enteredSleep ? "PASS" : "FAIL") << "\n";
    }

    // -------------------------------------------------------------------------
    // Test 5: v0.0.4 Dynamic Knob-Sweep Click / Pop / Zipper Continuity Audit
    // -------------------------------------------------------------------------
    std::cout << "\n----------------------------------------------------------------------------------------\n";
    std::cout << " DYNAMIC KNOB-SWEEP CLICK / POP / ZIPPER CONTINUITY AUDIT (48 kHz, 256-sample blocks)\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    {
        constexpr int kBlk = 256;
        constexpr int kNumBlocks = 140; // ~0.75 s per stress scenario
        std::vector<float> chordL(kBlk * kNumBlocks), chordR(kBlk * kNumBlocks);
        for (size_t n = 0; n < chordL.size(); ++n)
        {
            const double t = static_cast<double>(n) / fs48;
            const double sL = 0.22 * std::sin(2.0 * M_PI * 220.0 * t)
                            + 0.16 * std::sin(2.0 * M_PI * 329.63 * t)
                            + 0.10 * std::sin(2.0 * M_PI * 554.37 * t);
            const double sR = 0.22 * std::sin(2.0 * M_PI * 220.5 * t + 0.4)
                            + 0.16 * std::sin(2.0 * M_PI * 330.2 * t + 0.9)
                            + 0.10 * std::sin(2.0 * M_PI * 555.0 * t + 1.3);
            chordL[n] = static_cast<float>(sL);
            chordR[n] = static_cast<float>(sR);
        }

        auto measureContinuity = [&](const char* label,
                                     auto&& mutateBlock,
                                     float maxAllowedAccel,
                                     bool checkNoDropout = false)
        {
            TeppanyakiDSP::TeppanyakiParameters p = presets[0].params;
            p.mix = 1.0f;
            p.sizzleDrive = 0.65f;
            TeppanyakiDSP::TeppanyakiEngine eng;
            eng.prepare(fs48, kBlk);
            eng.setParameters(p);

            // Prime plate for 20 blocks so wavefield & FDN are fully energized
            std::vector<float> warmL(kBlk), warmR(kBlk);
            for (int b = 0; b < 20; ++b)
            {
                const size_t off = static_cast<size_t>(b * kBlk);
                eng.processBlock(chordL.data() + off, chordR.data() + off, warmL.data(), warmR.data(), kBlk);
            }

            std::vector<float> outL(chordL.size(), 0.0f), outR(chordR.size(), 0.0f);
            double minBlkRmsDb = 0.0;
            bool finiteOk = true;

            for (int b = 0; b < kNumBlocks; ++b)
            {
                const float norm = static_cast<float>(b) / static_cast<float>(kNumBlocks - 1);
                mutateBlock(p, b, norm);
                eng.setParameters(p);

                const size_t off = static_cast<size_t>(b * kBlk);
                const float* srcL = p.freeze ? nullptr : (chordL.data() + off);
                std::array<float, 256> zeroBlk{};
                const float* inPtrL = (srcL != nullptr) ? srcL : zeroBlk.data();
                const float* inPtrR = p.freeze ? zeroBlk.data() : (chordR.data() + off);

                eng.processBlock(inPtrL, inPtrR, outL.data() + off, outR.data() + off, kBlk);

                double sumSq = 0.0;
                for (int i = 0; i < kBlk; ++i)
                {
                    const float yl = outL[off + static_cast<size_t>(i)];
                    const float yr = outR[off + static_cast<size_t>(i)];
                    if (!std::isfinite(yl) || !std::isfinite(yr))
                        finiteOk = false;
                    sumSq += 0.5 * (static_cast<double>(yl) * yl + static_cast<double>(yr) * yr);
                }
                const double blkDb = 10.0 * std::log10(std::max(1.0e-12, sumSq / kBlk));
                if (b == 0 || blkDb < minBlkRmsDb)
                    minBlkRmsDb = blkDb;
            }

            float maxJump1 = 0.0f;
            float maxAccel2 = 0.0f;
            for (size_t n = 2; n < outL.size(); ++n)
            {
                const float d1L = std::abs(outL[n] - outL[n - 1]);
                const float d1R = std::abs(outR[n] - outR[n - 1]);
                const float d2L = std::abs(outL[n] - 2.0f * outL[n - 1] + outL[n - 2]);
                const float d2R = std::abs(outR[n] - 2.0f * outR[n - 1] + outR[n - 2]);
                maxJump1  = std::max({ maxJump1, d1L, d1R });
                maxAccel2 = std::max({ maxAccel2, d2L, d2R });
            }

            const bool dropOk = (!checkNoDropout) || (minBlkRmsDb > -30.0);
            const bool pass = finiteOk && (maxAccel2 <= maxAllowedAccel) && dropOk;
            if (!pass)
                allPassed = false;

            std::cout << std::left << std::setw(38) << label
                      << "Max |d1|: " << std::fixed << std::setprecision(4) << maxJump1
                      << " | Max |d2|: " << maxAccel2
                      << " | MinRMS: " << std::setprecision(1) << std::setw(5) << minBlkRmsDb << " dB -> "
                      << (pass ? "PASS" : "FAIL") << "\n";
        };

        // 5A. Rapid 3-Band Decay, BASS x crossing 1.00x, Sizzle & Air sweeps
        measureContinuity("Decay + Bass x (1.0x cross) + Air",
            [](TeppanyakiDSP::TeppanyakiParameters& p, int /*b*/, float t)
            {
                const float wave = std::sin(2.0f * static_cast<float>(M_PI) * 2.0f * t);
                p.decayTime   = 0.25f + 16.0f * t;
                p.bassMult    = 1.00f + 0.65f * wave; // crosses 1.00x 4 times!
                p.highDamp    = 0.5f + 0.48f * wave;
                p.sizzleDrive = 0.1f + 1.8f * std::abs(wave);
                p.airShimmer  = 0.1f + 0.85f * t;
            }, 0.085f, true);

        // 5B. Tone Strip (Low Cut, Tilt, High Cut, Bloom) + Hard Preamp Model Switches
        measureContinuity("Tone Strip + Clean/V54/162 Switch",
            [](TeppanyakiDSP::TeppanyakiParameters& p, int b, float t)
            {
                p.lowCutHz    = 25.0f + 720.0f * std::abs(std::sin(3.14159f * t));
                p.toneTiltDb  = -6.0f + 12.0f * t;
                p.highCutHz   = 19000.0f - 16500.0f * std::abs(std::sin(3.14159f * t));
                p.bloom       = t;
                p.preampModel = (b / 28) % 3; // switches Clean -> V54 -> 162 -> Clean -> V54 mid-tail!
            }, 0.085f, true);

        // 5C. Large Pre-Delay Jumps, BPM Sync Toggle & Mono <-> Dual-Stereo Coil Toggle
        measureContinuity("Pre-Delay Jumps + Sync + Dual Coil",
            [](TeppanyakiDSP::TeppanyakiParameters& p, int b, float /*t*/)
            {
                if (b == 25) { p.preDelayMs = 340.0f; }
                if (b == 55) { p.preDelaySync = true; p.preDelayDiv = 8; }
                if (b == 85) { p.preDelayDiv = 1; p.trueStereo = true; }
                if (b == 112){ p.preDelaySync = false; p.preDelayMs = 12.0f; p.trueStereo = false; }
            }, 0.085f, false);

        // 5D. Cryo Freeze Pickup & Driver Scanning Across Live Standing Waves
        measureContinuity("Cryo Freeze L/R Pickup XY Dragging",
            [](TeppanyakiDSP::TeppanyakiParameters& p, int /*b*/, float t)
            {
                p.freeze   = true;
                p.pickupLX = 0.16f + 0.68f * t;
                p.pickupLY = 0.20f + 0.58f * std::sin(3.14159f * t);
                p.pickupRX = 0.84f - 0.68f * t;
                p.pickupRY = 0.80f - 0.55f * t;
            }, 0.075f, true);

        // 5E. Live In-Place Spring Tension Sweep + Warm-Seeded Size/Thick & Tier Crossfade
        measureContinuity("In-Place Tension + Size/Tier Xfade",
            [](TeppanyakiDSP::TeppanyakiParameters& p, int b, float t)
            {
                p.tensionScale = 0.30f + 2.10f * std::abs(std::sin(3.14159f * t));
                if (b == 45) { p.sizeScale = 1.28f; p.thicknessScale = 0.78f; }
                if (b == 95) { p.quality = 2; } // live switch Studio (16k) -> Ultra (24k)!
            }, 0.095f, true);
    }

    std::cout << "\n========================================================================================\n";
    std::cout << " OVERALL VERIFICATION RESULT: " << (allPassed ? "ALL TESTS PASSED" : "FAILURE DETECTED") << "\n";
    std::cout << "========================================================================================\n" << std::flush;

    return allPassed ? 0 : 1;
}
