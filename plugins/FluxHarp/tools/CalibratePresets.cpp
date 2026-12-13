#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <cmath>
#include <algorithm>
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

static void applyFullPreset(FluxHarpDSP::FluxHarpEngine& engine, const FluxHarpAudio::FluxHarpPreset& p)
{
    engine.reset();
    engine.setTransducerModel(p.model);
    engine.setPickupModel(p.pickupModel);
    engine.setVelocityCurve(p.velCurve);
    engine.setPickupDistance(p.pickupDistance);
    engine.setPickupSymmetry(p.pickupSymmetry);
    engine.setCoilInductance(p.coilInductance);
    engine.setChimeLevel(p.chimeLevel);
    engine.setBellDecay(p.bellDecay);
    engine.setInharmonicity(p.inharmonicity);
    engine.setStrikePosition(p.strikePosition);
    engine.setKeyWoodLevel(p.keyWoodLevel);
    engine.setHammerHardness(p.hammerHardness);
    engine.setUnevenness(p.unevenness);
    engine.setStrikeJitter(p.strikeJitter);
    engine.setReedRandomSeed(p.reedSeed, p.reedStyle);
    engine.setTonebarSustain(p.tonebarSustain);
    engine.setReleaseTime(p.releaseTime);
    engine.setBloomThreshold(p.bloomThreshold);
    engine.setDamperNoiseLevel(p.damperNoiseLevel);
    engine.setAcousticMic(p.micLevel, p.micMovements, p.micAir, p.micStereo, p.micTone);
    engine.setPreampModel(p.preampModel);
    engine.setPreampDrive(p.preampDrive);
    engine.setPhaserMix(p.phaserMix);
    engine.setToneControls(p.bassBoost, p.bellTreble, p.midEq);
    engine.setVibrato(p.vibRateHz, p.vibDepth, p.vibStereo);
    engine.setChorusMix(p.chorusMix);
    engine.setRoomMix(p.roomMix);
    engine.setStereoWidth(p.stereoWidth);
    engine.setMasterTrimDb(p.masterTrimDb);
    engine.setInharmAlgo(p.inharmAlgo);
    engine.setPmMix(p.pmMix);
    engine.setPmRatio(p.pmRatio);
    engine.setPmIndex(p.pmIndex);
    engine.setVelToLevel(p.velToLevel);
    engine.setVelToTone(p.velToTone);
    engine.setVelToBell(p.velToBell);
    engine.setVelToAction(p.velToAction);
    engine.setPedalNoiseLevel(p.pedalNoiseLevel);
    engine.setA4TuningHz(440.0f);
    engine.setOutputSoftClip(false); // Test 100% transparent floating-point output (no tanh limiter)!
}

int main()
{
    std::cout << "=================================================================\n";
    std::cout << "  FLUXHARP v0.6.2 PRESET LOUDNESS, CLUSTER HEADROOM & BLOOM AUDIT\n";
    std::cout << "=================================================================\n";

    FluxHarpDSP::FluxHarpEngine engine;
    const auto& presets = FluxHarpAudio::getFactoryPresets();

    constexpr double kSampleRate = 44100.0;
    constexpr int kNumSamples = 44100 * 2; // 2.0 seconds
    engine.setSampleRate(kSampleRate);

    std::vector<float> bufL(kNumSamples, 0.0f);
    std::vector<float> bufR(kNumSamples, 0.0f);

    std::cout << std::left << std::setw(46) << "Preset Name"
              << std::setw(7)  << "Trim"
              << std::setw(10) << "Peak(dB)"
              << std::setw(11) << "Clust10FF"
              << std::setw(10) << "MidRMS"
              << std::setw(10) << "HiC7_RMS"
              << std::setw(11) << "Bloom"
              << "Status\n";
    std::cout << std::string(113, '-') << "\n";

    bool allPassed = true;

    for (const auto& p : presets)
    {
        // 1. Test feather-light velocity (pp = 0.14) to verify thin-touch regime
        applyFullPreset(engine, p);
        std::fill(bufL.begin(), bufL.end(), 0.0f);
        std::fill(bufR.begin(), bufR.end(), 0.0f);
        engine.noteOn(60, 0.14f);
        engine.processBlock(bufL.data(), bufR.data(), 4096);
        float bloomPP = engine.getLastBloom();

        // 2. Test High Register (C7 = MIDI 96, E7 = MIDI 100 at mf = 0.78 over first 0.6s singing window)
        applyFullPreset(engine, p);
        constexpr int kHiWindow = 26460; // 0.60 s
        std::vector<float> hiL(kHiWindow, 0.0f), hiR(kHiWindow, 0.0f);
        engine.noteOn(96,  0.78f);
        engine.noteOn(100, 0.78f);
        engine.processBlock(hiL.data(), hiR.data(), kHiWindow);
        double hiSq = 0.0;
        for (int i = 0; i < kHiWindow; ++i)
        {
            float v = 0.5f * (std::abs(hiL[static_cast<size_t>(i)]) + std::abs(hiR[static_cast<size_t>(i)]));
            hiSq += static_cast<double>(v * v);
        }
        float hiRmsDb = 20.0f * std::log10(static_cast<float>(std::sqrt(hiSq / kHiWindow)) + 1e-9f);

        // 3. Test sweet-spot musical chord (C3, G3, E4, B4 at mf = 0.78)
        applyFullPreset(engine, p);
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
            float val = std::max(std::abs(bufL[i]), std::abs(bufR[i]));
            if (val > maxPeak)
                maxPeak = val;
            float avg = 0.5f * (std::abs(bufL[i]) + std::abs(bufR[i]));
            sumSq += static_cast<double>(avg * avg);
        }

        float peakDb = (maxPeak > 0.00001f) ? 20.0f * std::log10(maxPeak) : -100.0f;
        float rmsDb  = 20.0f * std::log10(static_cast<float>(std::sqrt(sumSq / kNumSamples)) + 1e-9f);

        // 4. Strong Two-Handed 10-Note ff Cluster Chord (Transparent Linear Output, outputSoftClip = OFF!)
        // Must NEVER exceed 0.0 dBFS (< 1.0f linear on BOTH L and R channels) during normal 0.0 dB trim playing!
        applyFullPreset(engine, p);
        constexpr int kClusterSamples = 44100; // 1.0 s covers full attack transient + body bloom + resonator swell
        std::vector<float> clL(kClusterSamples, 0.0f), clR(kClusterSamples, 0.0f);
        const int clusterNotes[10]  = { 36, 43, 48, 55, 60, 62, 64, 65, 67, 72 };
        const float clusterVels[10] = { 0.99f, 0.97f, 1.00f, 0.98f, 1.00f, 0.96f, 0.99f, 0.97f, 1.00f, 0.98f };
        for (int cn = 0; cn < 10; ++cn)
            engine.noteOn(clusterNotes[cn], clusterVels[cn]);
        engine.processBlock(clL.data(), clR.data(), kClusterSamples);
        float maxClusterPeak = 0.0f;
        for (int i = 0; i < kClusterSamples; ++i)
            maxClusterPeak = std::max(maxClusterPeak, std::max(std::abs(clL[static_cast<size_t>(i)]),
                                                               std::abs(clR[static_cast<size_t>(i)])));
        float clusterPeakDb = (maxClusterPeak > 0.00001f) ? 20.0f * std::log10(maxClusterPeak) : -100.0f;

        bool trimValid    = (std::abs(p.masterTrimDb - 0.0f) < 0.001f);
        bool levelValid   = (peakDb <= -2.5f && rmsDb > -30.0f && rmsDb < -12.0f);
        bool clusterValid = (maxClusterPeak < 0.995f); // Strictly < 0.0 dBFS with NO tanh limiting!
        bool hiValid      = (hiRmsDb > -31.0f);
        bool bloomValid   = (p.velToTone < 0.50f) || (bloomMF > bloomPP + 0.20f);

        bool pass = trimValid && levelValid && clusterValid && hiValid && bloomValid;
        if (!pass)
            allPassed = false;

        std::ostringstream bloomStr;
        bloomStr << static_cast<int>(bloomPP * 100.0f) << "%->" << static_cast<int>(bloomMF * 100.0f) << "%";

        std::cout << std::left << std::setw(46) << p.name
                  << std::setw(7)  << std::fixed << std::setprecision(1) << p.masterTrimDb
                  << std::setw(10) << peakDb
                  << std::setw(11) << clusterPeakDb
                  << std::setw(10) << rmsDb
                  << std::setw(10) << hiRmsDb
                  << std::setw(11) << bloomStr.str()
                  << (pass ? "[PASS]" : "[FAIL]") << "\n";
    }

    std::cout << "\n=================================================================\n";
    std::cout << "  KEY-OFF REED ENERGY & KEY-ON VELOCITY CURVE AUDIT              \n";
    std::cout << "=================================================================\n";
    {
        // A. Key-Off Reed Energy Audit (using Preset 50 Close ASMR Mono Mic)
        auto measureKeyOffTailRms = [&](float noteVel, int holdSamples) -> float {
            applyFullPreset(engine, presets[49]); // Preset 50: Felt & Wood ASMR Mechanics
            engine.setRoomMix(0.0f);              // Dry so we measure pure key-off sound without reverb tail
            std::vector<float> preL(static_cast<size_t>(holdSamples), 0.0f), preR(static_cast<size_t>(holdSamples), 0.0f);
            engine.noteOn(60, noteVel);
            engine.processBlock(preL.data(), preR.data(), holdSamples);
            // Wait 8ms after noteOff for reed damper mute to settle, or measure post-release mechanical burst
            engine.noteOff(60);
            std::vector<float> relL(4410, 0.0f), relR(4410, 0.0f); // 100 ms release window
            engine.processBlock(relL.data(), relR.data(), 4410);
            double sq = 0.0;
            // Measure 35ms..100ms after noteOff (after vibrating reed itself is damped, capturing pure key-off thud!)
            for (int i = 1543; i < 4410; ++i)
                sq += static_cast<double>(relL[static_cast<size_t>(i)] * relL[static_cast<size_t>(i)]);
            return 20.0f * std::log10(static_cast<float>(std::sqrt(sq / (4410 - 1543))) + 1e-9f);
        };

        // 1) Decayed note (held 7 seconds with short sustain = 0.0 -> reed energy == 0 at key-off!)
        float keyOffDecayedDb = 0.0f;
        {
            applyFullPreset(engine, presets[12]);
            engine.setRoomMix(0.0f);
            engine.setTonebarSustain(0.0f);
            std::vector<float> waitL(44100 * 4, 0.0f), waitR(44100 * 4, 0.0f);
            engine.noteOn(60, 0.50f);
            engine.processBlock(waitL.data(), waitR.data(), static_cast<int>(waitL.size()));
            engine.noteOff(60);
            std::vector<float> relL(4410, 0.0f), relR(4410, 0.0f);
            engine.processBlock(relL.data(), relR.data(), 4410);
            float pk = 0.0f;
            for (float s : relL) pk = std::max(pk, std::abs(s));
            keyOffDecayedDb = 20.0f * std::log10(pk + 1e-9f);
        }

        float keyOffSoftDb = measureKeyOffTailRms(0.18f, 6000);
        float keyOffHardDb = measureKeyOffTailRms(0.95f, 6000);

        bool keyOffPass = (keyOffDecayedDb < -70.0f && keyOffHardDb > keyOffSoftDb + 8.0f && keyOffHardDb < -34.0f);
        if (!keyOffPass)
            allPassed = false;

        std::cout << "Key-Off Sound vs Reed Energy: Decayed=" << std::fixed << std::setprecision(1) << keyOffDecayedDb
                  << " dBFS | SoftRing=" << keyOffSoftDb << " dBFS | LoudRing=" << keyOffHardDb << " dBFS -> "
                  << (keyOffPass ? "[PASS: Quiet & Energy-Proportional]" : "[FAIL]") << "\n";

        // B. Key-On Mechanical Noise vs Velocity & User Velocity Curve Audit
        auto measurePureKeyOnNoiseDb = [&](float vel, int velCurve) -> float {
            applyFullPreset(engine, presets[49]);
            engine.setRoomMix(0.0f);
            engine.setVelocityCurve(velCurve);
            // Isolate pure mechanical key-on movements in the Acoustic Mic (Faint Reed = 0%, Mic = 100%)
            engine.setAcousticMic(1.0f, 1.0f, 0.0f, false);
            std::vector<float> l(4410, 0.0f), r(4410, 0.0f);
            engine.noteOn(60, vel);
            engine.processBlock(l.data(), r.data(), 4410);
            double sq = 0.0;
            for (float s : l) sq += static_cast<double>(s * s);
            return 20.0f * std::log10(static_cast<float>(std::sqrt(sq / l.size())) + 1e-9f);
        };

        float keyOnPP   = measurePureKeyOnNoiseDb(0.14f, 1); // Natural curve, pp
        float keyOnFF   = measurePureKeyOnNoiseDb(0.96f, 1); // Natural curve, ff
        float curveDelicate = measurePureKeyOnNoiseDb(0.32f, 3); // Delicate pp curve at vel=0.32
        float curveNatural  = measurePureKeyOnNoiseDb(0.32f, 1); // Natural curve at vel=0.32
        float curveFirm     = measurePureKeyOnNoiseDb(0.32f, 4); // Firm Punchy curve at vel=0.32

        bool keyOnPass = ((keyOnFF - keyOnPP) > 16.0f && curveDelicate < curveNatural - 3.5f && curveFirm > curveNatural + 3.5f);
        if (!keyOnPass)
            allPassed = false;

        std::cout << "Key-On Noise (pp=" << keyOnPP << " dB -> ff=" << keyOnFF << " dB, span=" << (keyOnFF - keyOnPP) << " dB)\n"
                  << "Key-On Curve @ vel=0.32 (Delicate=" << curveDelicate << " dB < Natural=" << curveNatural
                  << " dB < Firm=" << curveFirm << " dB) -> "
                  << (keyOnPass ? "[PASS: Velocity & Curve Locked]" : "[FAIL]") << "\n";
    }

    std::cout << "\n=================================================================\n";
    std::cout << "  MOVING-REED SOFT-HIT ABSORPTION vs HARD-HIT ADDITION AUDIT     \n";
    std::cout << "=================================================================\n";
    {
        auto measureWindowRmsDb = [](const std::vector<float>& l, const std::vector<float>& r, int startIdx, int count) {
            double sq = 0.0;
            for (int i = 0; i < count; ++i)
            {
                float v = 0.5f * (std::abs(l[static_cast<size_t>(startIdx + i)]) + std::abs(r[static_cast<size_t>(startIdx + i)]));
                sq += static_cast<double>(v * v);
            }
            return 20.0f * std::log10(static_cast<float>(std::sqrt(sq / std::max(1, count))) + 1e-9f);
        };

        for (int pmCase = 0; pmCase < 2; ++pmCase)
        {
            float pmMixVal = (pmCase == 0) ? 0.0f : 0.80f;
            const char* caseLabel = (pmCase == 0) ? "Physical Tine (0% PM)" : "Hybrid PM Bell (80% PM)";

            // Reference 1: Fresh pp=0.14 strike from silence
            applyFullPreset(engine, presets[0]);
            engine.setPmMix(pmMixVal);
            engine.setRoomMix(0.0f);
            engine.setVibrato(3.6f, 0.0f, 0.0f);
            std::vector<float> freshL(8820, 0.0f), freshR(8820, 0.0f);
            engine.noteOn(60, 0.14f);
            engine.processBlock(freshL.data(), freshR.data(), 8820);
            float freshSoftDb = measureWindowRmsDb(freshL, freshR, 800, 5292); // 120 ms window

            // Average across 12 oscillation phase angles for Loud(0.95)->Soft(0.14) and Soft(0.16)->Hard(0.95)
            float sumUntouchedLoudDb = 0.0f, sumPostSoftAbsorbDb = 0.0f;
            float sumUntouchedSoftDb = 0.0f, sumPostHardAddDb = 0.0f;
            float worstSoftDropDb = 0.0f;

            for (int ph = 0; ph < 12; ++ph)
            {
                int preN = 4410 + ph * 14; // ~100 ms + phase sweep across full 261.6 Hz cycle
                int postN = 6200;

                // Control: Loud 0.95 left ringing untouched
                applyFullPreset(engine, presets[0]);
                engine.setPmMix(pmMixVal);
                engine.setRoomMix(0.0f);
                engine.setVibrato(3.6f, 0.0f, 0.0f);
                engine.setSustainPedal(true);
                std::vector<float> ctrlL(static_cast<size_t>(preN + postN), 0.0f), ctrlR(static_cast<size_t>(preN + postN), 0.0f);
                engine.noteOn(60, 0.95f);
                engine.processBlock(ctrlL.data(), ctrlR.data(), preN + postN);
                float ctrlDb = measureWindowRmsDb(ctrlL, ctrlR, preN + 600, 5292);
                sumUntouchedLoudDb += ctrlDb;

                // Test A: Loud 0.95 grazed by Soft 0.14 noteOn
                applyFullPreset(engine, presets[0]);
                engine.setPmMix(pmMixVal);
                engine.setRoomMix(0.0f);
                engine.setVibrato(3.6f, 0.0f, 0.0f);
                engine.setSustainPedal(true);
                std::vector<float> softHitL(static_cast<size_t>(preN + postN), 0.0f), softHitR(static_cast<size_t>(preN + postN), 0.0f);
                engine.noteOn(60, 0.95f);
                engine.processBlock(softHitL.data(), softHitR.data(), preN);
                engine.noteOn(60, 0.14f);
                engine.processBlock(softHitL.data() + preN, softHitR.data() + preN, postN);
                float postSoftDb = measureWindowRmsDb(softHitL, softHitR, preN + 600, 5292);
                sumPostSoftAbsorbDb += postSoftDb;
                worstSoftDropDb = std::max(worstSoftDropDb, ctrlDb - postSoftDb);

                // Test B: Soft 0.16 struck by Hard 0.95 noteOn
                applyFullPreset(engine, presets[0]);
                engine.setPmMix(pmMixVal);
                engine.setRoomMix(0.0f);
                engine.setVibrato(3.6f, 0.0f, 0.0f);
                engine.setSustainPedal(true);
                std::vector<float> ctrlSoftL(static_cast<size_t>(preN + postN), 0.0f), ctrlSoftR(static_cast<size_t>(preN + postN), 0.0f);
                engine.noteOn(60, 0.16f);
                engine.processBlock(ctrlSoftL.data(), ctrlSoftR.data(), preN + postN);
                sumUntouchedSoftDb += measureWindowRmsDb(ctrlSoftL, ctrlSoftR, preN + 600, 5292);

                applyFullPreset(engine, presets[0]);
                engine.setPmMix(pmMixVal);
                engine.setRoomMix(0.0f);
                engine.setVibrato(3.6f, 0.0f, 0.0f);
                engine.setSustainPedal(true);
                std::vector<float> hardHitL(static_cast<size_t>(preN + postN), 0.0f), hardHitR(static_cast<size_t>(preN + postN), 0.0f);
                engine.noteOn(60, 0.16f);
                engine.processBlock(hardHitL.data(), hardHitR.data(), preN);
                engine.noteOn(60, 0.95f);
                engine.processBlock(hardHitL.data() + preN, hardHitR.data() + preN, postN);
                sumPostHardAddDb += measureWindowRmsDb(hardHitL, hardHitR, preN + 600, 5292);
            }

            float avgUntouchedLoud = sumUntouchedLoudDb / 12.0f;
            float avgPostSoft      = sumPostSoftAbsorbDb / 12.0f;
            float avgAbsorbedDb    = avgUntouchedLoud - avgPostSoft; // Desired: ~1.2 .. 4.8 dB gentle felt absorption!
            float avgUntouchedSoft = sumUntouchedSoftDb / 12.0f;
            float avgPostHard      = sumPostHardAddDb / 12.0f;
            float avgAddedDb       = avgPostHard - avgUntouchedSoft; // Desired: > +8.0 dB strong energy addition!

            bool absorbPass = (avgAbsorbedDb >= 0.8f && avgAbsorbedDb <= 5.2f
                            && worstSoftDropDb <= 6.2f && avgPostSoft > freshSoftDb + 7.5f);
            bool addPass    = (avgAddedDb >= 8.0f);
            if (!absorbPass || !addPass)
                allPassed = false;

            std::cout << caseLabel << ":\n"
                      << "  Loud(0.95)->Soft(0.14): Untouched=" << std::fixed << std::setprecision(2) << avgUntouchedLoud
                      << " dB -> PostSoft=" << avgPostSoft << " dB (Absorbed=" << avgAbsorbedDb
                      << " dB, WorstPhaseDrop=" << worstSoftDropDb << " dB, FreshPP=" << freshSoftDb << " dB) "
                      << (absorbPass ? "[PASS: Absorbs Smoothly, No Sudden Mute]" : "[FAIL]") << "\n"
                      << "  Soft(0.16)->Hard(0.95): Untouched=" << avgUntouchedSoft
                      << " dB -> PostHard=" << avgPostHard << " dB (Added=+" << avgAddedDb << " dB) "
                      << (addPass ? "[PASS: Adds Energy]" : "[FAIL]") << "\n";
        }
    }

    std::cout << "\n=================================================================\n";
    std::cout << "  MOVING-REED RETRIGGER CLICK & PHASE CONTINUITY AUDIT (16 MODELS)\n";
    std::cout << "=================================================================\n";

    const char* reedNames[16] = {
        "0. Iron Fork",
        "1. Bell Dyno",
        "2. Amber Reed",
        "3. Velvet Reed",
        "4. Dual Flux",
        "5. Sticky Pad",
        "6. Clav-Tine",
        "7. Glass Celeste",
        "8. Electric Grand",
        "9. Crystal FM-Flux",
        "10. Kalimba Lamella",
        "11. Magnetic Bow",
        "12. Vibraphone Bar",
        "13. Rosewood Marimba",
        "14. Clavinet String",
        "15. Glass Harmonica"
    };

    for (int m = 0; m < 16; ++m)
    {
        float worstStepJump = 0.0f;

        // Sweep 20 different re-strike timings across the reed's oscillation phase (both loud->soft and loud->loud)
        for (int phaseIdx = 0; phaseIdx < 20; ++phaseIdx)
        {
            applyFullPreset(engine, presets[0]);
            engine.setTransducerModel(m);
            engine.setPickupModel(0);
            engine.setAcousticMic(0.35f, 0.65f, 0.65f, true);
            engine.setSustainPedal(true);

            const int preSamples = 1800 + phaseIdx * 11; // Hits every phase angle of C4 (261.6 Hz, period ~168.5 samples)
            const int postSamples = 1200;
            std::vector<float> sigL(static_cast<size_t>(preSamples + postSamples), 0.0f);
            std::vector<float> sigR(static_cast<size_t>(preSamples + postSamples), 0.0f);

            engine.noteOn(60, 0.92f);
            engine.processBlock(sigL.data(), sigR.data(), preSamples);

            // Re-strike the ALREADY MOVING reed (alternating feather-light 0.16 and hard 0.95!)
            float restrikeVel = ((phaseIdx & 1) == 0) ? 0.16f : 0.95f;
            engine.noteOff(60);
            engine.noteOn(60, restrikeVel);
            engine.processBlock(sigL.data() + preSamples, sigR.data() + preSamples, postSamples);

            // Inspect sample-to-sample derivative across the re-press boundary and hammer collision window
            for (int n = preSamples - 4; n < preSamples + 600; ++n)
            {
                float dL = std::abs(sigL[static_cast<size_t>(n)] - sigL[static_cast<size_t>(n - 1)]);
                float dR = std::abs(sigR[static_cast<size_t>(n)] - sigR[static_cast<size_t>(n - 1)]);
                worstStepJump = std::max(worstStepJump, std::max(dL, dR));
            }
        }

        bool clickFree = (worstStepJump < 0.085f);
        if (!clickFree)
            allPassed = false;

        std::cout << std::left << std::setw(22) << reedNames[m]
                  << " | Max Sample-to-Sample Step Across 20 Phase Retriggers: "
                  << std::fixed << std::setprecision(4) << worstStepJump
                  << (clickFree ? "  [ZERO-CLICK PASS]" : "  [CLICK DETECTED!]") << "\n";
    }

    std::cout << "\n=================================================================\n";
    std::cout << "  ACOUSTIC PIANO MICROPHONE MONO vs STEREO & PARAMETER AUDIT     \n";
    std::cout << "=================================================================\n";

    // Verify Mono vs Stereo Acoustic Microphone imaging
    {
        auto testMicImage = [&](bool stereoMode) -> float {
            applyFullPreset(engine, presets[48]); // 49. Unplugged Midnight Harp
            engine.setVibrato(3.0f, 0.0f, 0.0f);
            engine.setChorusMix(0.0f);
            engine.setRoomMix(0.0f);
            engine.setAcousticMic(1.0f, 0.85f, 0.90f, stereoMode);
            std::vector<float> l(22050, 0.0f), r(22050, 0.0f);
            engine.noteOn(40, 0.82f); // Bass E2 (left side of harp)
            engine.processBlock(l.data(), r.data(), 22050);
            double diffSq = 0.0;
            for (size_t i = 0; i < l.size(); ++i)
            {
                double d = static_cast<double>(l[i] - r[i]);
                diffSq += d * d;
            }
            return static_cast<float>(std::sqrt(diffSq / l.size()));
        };

        float sideRmsMono   = testMicImage(false);
        float sideRmsStereo = testMicImage(true);
        bool stereoWider = (sideRmsStereo > sideRmsMono * 1.45f);
        if (!stereoWider)
            allPassed = false;
        std::cout << "Acoustic Mic Side-Channel RMS (Mono=" << std::fixed << std::setprecision(5) << sideRmsMono
                  << " vs Stereo=" << sideRmsStereo << ") -> "
                  << (stereoWider ? "[PASS: Distinct Mono/Stereo]" : "[FAIL]") << "\n";
    }

    auto renderWithMod = [&](auto modifierFn) -> std::vector<float> {
        applyFullPreset(engine, presets[0]);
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

    checkParam("1. Pickup Sensor Model",    [](auto& e){ e.setPickupModel(1); },         [](auto& e){ e.setPickupModel(5); });
    checkParam("2. Pickup Gap (Bark)",      [](auto& e){ e.setPickupDistance(0.0f); },   [](auto& e){ e.setPickupDistance(1.0f); });
    checkParam("3. Pole Body Offset",       [](auto& e){ e.setPickupSymmetry(0.0f); },   [](auto& e){ e.setPickupSymmetry(1.0f); });
    checkParam("4. Warmth (HF Damping)",    [](auto& e){ e.setCoilInductance(0.0f); },   [](auto& e){ e.setCoilInductance(1.0f); });
    checkParam("5. Overtone Bell Chime",    [](auto& e){ e.setChimeLevel(0.0f); },       [](auto& e){ e.setChimeLevel(1.0f); });
    checkParam("5b. Bell Decay Time",       [](auto& e){ e.setChimeLevel(0.8f); e.setBellDecay(0.0f); }, [](auto& e){ e.setChimeLevel(0.8f); e.setBellDecay(1.0f); });
    checkParam("5c. Inharmonicity Stretch", [](auto& e){ e.setChimeLevel(0.75f); e.setInharmonicity(0.0f); }, [](auto& e){ e.setChimeLevel(0.75f); e.setInharmonicity(1.0f); });
    checkParam("5e. Inharmonic Algorithm",  [](auto& e){ e.setChimeLevel(0.8f); e.setInharmAlgo(0); }, [](auto& e){ e.setChimeLevel(0.8f); e.setInharmAlgo(5); });
    checkParam("5f. PM Bell Mix (0->100%)", [](auto& e){ e.setPmMix(0.0f); }, [](auto& e){ e.setPmMix(1.0f); });
    checkParam("5g. PM Modulator Ratio",    [](auto& e){ e.setPmMix(0.75f); e.setPmRatio(0); }, [](auto& e){ e.setPmMix(0.75f); e.setPmRatio(6); });
    checkParam("5h. PM Bite / Index",       [](auto& e){ e.setPmMix(0.75f); e.setPmIndex(0.0f); }, [](auto& e){ e.setPmMix(0.75f); e.setPmIndex(1.0f); });
    checkParam("5i. Velocity -> Level",     [](auto& e){ e.setVelToLevel(0.0f); }, [](auto& e){ e.setVelToLevel(1.0f); });
    checkParam("5j. Velocity -> Tone/PM",   [](auto& e){ e.setPmMix(0.5f); e.setVelToTone(0.0f); }, [](auto& e){ e.setPmMix(0.5f); e.setVelToTone(1.0f); });
    checkParam("5k. Velocity -> Bell",      [](auto& e){ e.setChimeLevel(0.85f); e.setVelToBell(0.0f); }, [](auto& e){ e.setChimeLevel(0.85f); e.setVelToBell(1.0f); });
    checkParam("5l. Velocity -> Action",    [](auto& e){ e.setKeyWoodLevel(0.9f); e.setVelToAction(0.0f); }, [](auto& e){ e.setKeyWoodLevel(0.9f); e.setVelToAction(1.0f); });
    checkParam("5d. Strike Position",       [](auto& e){ e.setStrikePosition(0.0f); },   [](auto& e){ e.setStrikePosition(1.0f); });
    checkParam("6. Tonebar Sustain",        [](auto& e){ e.setTonebarSustain(0.0f); },   [](auto& e){ e.setTonebarSustain(1.0f); });
    checkParam("6b. Key-Off Release Time",  [](auto& e){ e.setReleaseTime(0.0f); },      [](auto& e){ e.setReleaseTime(1.0f); });
    checkParam("7. Wood Key Thud",          [](auto& e){ e.setKeyWoodLevel(0.0f); },     [](auto& e){ e.setKeyWoodLevel(1.0f); });
    checkParam("8. Hammer Tip Hardness",    [](auto& e){ e.setHammerHardness(0.0f); },   [](auto& e){ e.setHammerHardness(1.0f); });
    checkParam("9. Touch Bloom",            [](auto& e){ e.setBloomThreshold(0.0f); },   [](auto& e){ e.setBloomThreshold(1.0f); });
    checkParam("10. Damper & Harp Halo",    [](auto& e){ e.setDamperNoiseLevel(0.0f); }, [](auto& e){ e.setDamperNoiseLevel(1.0f); });
    checkParam("11. Vintage 88-Key Age",    [](auto& e){ e.setUnevenness(0.0f); },       [](auto& e){ e.setUnevenness(1.0f); });
    checkParam("11b. Reed Random Seed",     [](auto& e){ e.setReedRandomSeed(1973, 0); }, [](auto& e){ e.setReedRandomSeed(8842, 0); });
    checkParam("11c. Reed Variance Style",  [](auto& e){ e.setReedRandomSeed(1973, 3); }, [](auto& e){ e.setReedRandomSeed(1973, 2); });
    checkParam("11d. Per-Strike Reed Var",  [](auto& e){ e.setStrikeJitter(0.0f); },     [](auto& e){ e.setStrikeJitter(1.0f); });

    // Verify 100% Bit-Exact Seed Reproducibility (Same Seed == Identical DAW Bounce!)
    {
        auto runA = renderWithMod([](auto& e){ e.setReedRandomSeed(4821, 1); e.setStrikeJitter(0.65f); });
        auto runB = renderWithMod([](auto& e){ e.setReedRandomSeed(4821, 1); e.setStrikeJitter(0.65f); });
        float maxBitDiff = 0.0f;
        for (size_t i = 0; i < runA.size(); ++i)
            maxBitDiff = std::max(maxBitDiff, std::abs(runA[i] - runB[i]));
        bool deterministic = (maxBitDiff == 0.0f);
        if (!deterministic)
            allPassed = false;
        std::cout << "Seed #4821 Bit-Exact Reproducibility Error: " << std::fixed << std::setprecision(8)
                  << maxBitDiff << (deterministic ? " [PASS: 100% Deterministic]" : " [FAIL]") << "\n";
    }
    checkParam("12. Acoustic Mic Level",    [](auto& e){ e.setAcousticMic(0.0f, 0.7f, 0.7f, true); }, [](auto& e){ e.setAcousticMic(1.0f, 0.7f, 0.7f, true); });
    checkParam("13. Mic Key Movements",     [](auto& e){ e.setAcousticMic(0.8f, 0.0f, 0.3f, true); }, [](auto& e){ e.setAcousticMic(0.8f, 1.0f, 0.3f, true); });
    checkParam("14. Mic Faint Reed Air",    [](auto& e){ e.setAcousticMic(0.8f, 0.3f, 0.0f, true); }, [](auto& e){ e.setAcousticMic(0.8f, 0.3f, 1.0f, true); });
    checkParam("14b. Mic Lid / Air Tone",   [](auto& e){ e.setAcousticMic(0.8f, 0.5f, 0.7f, true, -1.0f); }, [](auto& e){ e.setAcousticMic(0.8f, 0.5f, 0.7f, true, 1.0f); });
    checkParam("15a. Preamp Circuit Model", [](auto& e){ e.setPreampModel(1); e.setPreampDrive(0.45f); }, [](auto& e){ e.setPreampModel(3); e.setPreampDrive(0.45f); });
    checkParam("15. Tube Preamp Drive",     [](auto& e){ e.setPreampDrive(0.0f); },      [](auto& e){ e.setPreampDrive(1.0f); });
    checkParam("15b. 70s Optical Phaser",   [](auto& e){ e.setPhaserMix(0.0f); },        [](auto& e){ e.setPhaserMix(1.0f); });
    checkParam("16. Bass EQ (115Hz)",       [](auto& e){ e.setToneControls(-1.0f, 0.0f, 0.0f); }, [](auto& e){ e.setToneControls(1.0f, 0.0f, 0.0f); });
    checkParam("17. Mid Bite EQ (850Hz)",   [](auto& e){ e.setToneControls(0.0f, 0.0f, -1.0f); }, [](auto& e){ e.setToneControls(0.0f, 0.0f, 1.0f); });
    checkParam("18. Bell Treble (2.8kHz)",  [](auto& e){ e.setToneControls(0.0f, -1.0f, 0.0f); }, [](auto& e){ e.setToneControls(0.0f, 1.0f, 0.0f); });
    checkParam("19. Analog BBD Chorus",     [](auto& e){ e.setChorusMix(0.0f); },        [](auto& e){ e.setChorusMix(1.0f); });
    checkParam("20. Studio Spring / Room",  [](auto& e){ e.setRoomMix(0.0f); },          [](auto& e){ e.setRoomMix(1.0f); });
    checkParam("21. A4 Reference Tuning",   [](auto& e){ e.setA4TuningHz(415.0f); },     [](auto& e){ e.setA4TuningHz(466.0f); });

    // Verify Transparent > 0 dBFS DAW Floating-Point Output (CLIP: OFF) vs Soft Ceiling (CLIP: SOFT)
    {
        auto measureBoostedPeak = [&](bool softClipOn) -> float {
            applyFullPreset(engine, presets[21]); // Preset 22: CP-80 Electric Grand
            engine.setOutputSoftClip(softClipOn);
            engine.setMasterTrimDb(12.0f); // +12 dB user DAW boost
            std::vector<float> l(8820, 0.0f), r(8820, 0.0f);
            engine.noteOn(48, 0.95f);
            engine.noteOn(55, 0.95f);
            engine.noteOn(64, 0.95f);
            engine.noteOn(72, 0.95f);
            engine.processBlock(l.data(), r.data(), 8820);
            float pk = 0.0f;
            for (int i = 0; i < 8820; ++i)
                pk = std::max(pk, std::max(std::abs(l[static_cast<size_t>(i)]), std::abs(r[static_cast<size_t>(i)])));
            return pk;
        };
        float pkLinear = measureBoostedPeak(false);
        float pkSoft   = measureBoostedPeak(true);
        bool floatPass = (pkLinear > 1.25f && pkSoft <= 0.951f);
        if (!floatPass) allPassed = false;
        std::cout << "Output Ceiling @ +12 dB Trim: CLIP:OFF Peak=" << std::setprecision(3) << pkLinear
                  << " (+" << std::setprecision(1) << (20.0f * std::log10(pkLinear))
                  << " dBFS Unclipped Float) vs CLIP:SOFT Peak=" << std::setprecision(3) << pkSoft
                  << " -> " << (floatPass ? "[PASS: True Linear Float & Optional Soft Limit]" : "[FAIL]") << "\n";
    }

    std::cout << "\n=================================================================\n";
    std::cout << "  v0.6.1 PEDAL NOISE & ACOUSTIC INSTRUMENT REALISM AUDIT         \n";
    std::cout << "=================================================================\n";
    {
        // 1. Sustain Pedal Noise Audit (0% == completely silent, 100% == audible push-rod + 88-felt whoosh)
        auto measurePedalPumpRms = [&](float pedalLvl, float& outMaxSample) -> float {
            applyFullPreset(engine, presets[49]); // Preset 50: Felt, Wood & Pedal ASMR
            engine.setRoomMix(0.0f);
            engine.setPedalNoiseLevel(pedalLvl);
            std::vector<float> l(16000, 0.0f), r(16000, 0.0f);
            engine.setSustainPedal(true);
            engine.processBlock(l.data(), r.data(), 8000);
            engine.setSustainPedal(false);
            engine.processBlock(l.data() + 8000, r.data() + 8000, 8000);
            outMaxSample = 0.0f;
            double sq = 0.0;
            for (size_t i = 0; i < l.size(); ++i)
            {
                float v = 0.5f * (std::abs(l[i]) + std::abs(r[i]));
                outMaxSample = std::max(outMaxSample, v);
                sq += static_cast<double>(v * v);
            }
            return 20.0f * std::log10(static_cast<float>(std::sqrt(sq / l.size())) + 1e-12f);
        };

        float maxAtZero = 1.0f, maxAtFull = 0.0f;
        float pedalZeroDb = measurePedalPumpRms(0.0f, maxAtZero);
        float pedalFullDb = measurePedalPumpRms(1.0f, maxAtFull);
        bool pedalPass = (maxAtZero == 0.0f && pedalFullDb > -58.0f);
        if (!pedalPass) allPassed = false;
        std::cout << "Sustain Pedal Noise (0% Peak=" << std::scientific << std::setprecision(2) << maxAtZero
                  << std::fixed << std::setprecision(1) << " [" << pedalZeroDb << " dB] -> 100% RMS=" << pedalFullDb
                  << " dBFS) -> " << (pedalPass ? "[PASS: 0% Silent & 100% Active]" : "[FAIL]") << "\n";

        // 2. Glass Harmonica Zero-Impact Swell Audit (Preset 41 = presets[40])
        {
            applyFullPreset(engine, presets[40]);
            engine.setRoomMix(0.0f);
            constexpr int kSwellN = 22050; // 500 ms
            std::vector<float> gl(kSwellN, 0.0f), gr(kSwellN, 0.0f);
            engine.noteOn(67, 0.80f); // G4 crystal bowl
            engine.processBlock(gl.data(), gr.data(), kSwellN);
            float pk8ms = 0.0f, pk350ms = 0.0f;
            for (int i = 0; i < 353; ++i) // First 8 ms
                pk8ms = std::max(pk8ms, 0.5f * (std::abs(gl[static_cast<size_t>(i)]) + std::abs(gr[static_cast<size_t>(i)])));
            for (int i = 14000; i < 18000; ++i) // ~317..408 ms sustained singing bowl
                pk350ms = std::max(pk350ms, 0.5f * (std::abs(gl[static_cast<size_t>(i)]) + std::abs(gr[static_cast<size_t>(i)])));
            float ratio = (pk350ms > 1e-6f) ? (pk8ms / pk350ms) : 1.0f;
            bool glassPass = (pk350ms > 0.02f && ratio < 0.15f);
            if (!glassPass) allPassed = false;
            std::cout << "Glass Harmonica Swell (0..8ms Peak=" << std::setprecision(4) << pk8ms
                      << " vs 350ms Singing Peak=" << pk350ms << ", Ratio=" << std::setprecision(1) << (ratio * 100.0f)
                      << "%) -> " << (glassPass ? "[PASS: Pure Zero-Clank Friction Swell]" : "[FAIL]") << "\n";
        }

        // 3. Hohner Clavinet D6 Out-of-Phase (C-D) vs Dual-Coil (C+D) Comb Filter Activity
        {
            auto renderClavSym = [&](float sym) -> std::vector<float> {
                applyFullPreset(engine, presets[17]); // Preset 18: Hohner D6 Out-of-Phase Funk
                engine.setRoomMix(0.0f);
                engine.setPickupSymmetry(sym);
                std::vector<float> l(22050, 0.0f), r(22050, 0.0f);
                engine.noteOn(48, 0.82f);
                engine.noteOn(60, 0.80f);
                engine.processBlock(l.data(), r.data(), 22050);
                return l;
            };
            auto clavOutPhase = renderClavSym(0.02f);
            auto clavInPhase  = renderClavSym(0.92f);
            float clavCombDeltaDb = computeRmsDiffDb(clavOutPhase, clavInPhase);
            bool clavPass = (clavCombDeltaDb > -15.0f);
            if (!clavPass) allPassed = false;
            std::cout << "Clavinet D6 Dual-Pickup Comb (C-D Out-of-Phase vs C+D In-Phase Delta: "
                      << clavCombDeltaDb << " dB) -> "
                      << (clavPass ? "[PASS: Authentic Dual-Coil Phasing]" : "[FAIL]") << "\n";
        }
    }

    std::cout << std::string(100, '-') << "\n";
    return allPassed ? 0 : 1;
}
