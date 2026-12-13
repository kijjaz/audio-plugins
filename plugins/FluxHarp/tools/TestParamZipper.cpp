#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <algorithm>
#include <functional>
#include "../Source/DSP/FluxHarpEngine.h"
#include "../Source/Audio/FluxHarpPresets.h"

static void applyPreset(FluxHarpDSP::FluxHarpEngine& engine, const FluxHarpAudio::FluxHarpPreset& p)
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
    engine.setOutputSoftClip(false);
}

struct ParamTestResult
{
    std::string name;
    float baselineStep;
    float stepJumpMax;   // Worst sample-to-sample derivative during instantaneous min->max / max->min step
    float sweepJumpMax;  // Worst sample-to-sample derivative during fast 128-sample knob drag sweep
    float maxPeak;
    bool  hasNaN;
    bool  pass;
};

static ParamTestResult testContinuousParam(
    const std::string& name,
    const FluxHarpAudio::FluxHarpPreset& basePreset,
    std::function<void(FluxHarpDSP::FluxHarpEngine&, float)> setter,
    float minVal,
    float maxVal,
    std::function<void(FluxHarpDSP::FluxHarpEngine&)> extraSetup = nullptr)
{
    FluxHarpDSP::FluxHarpEngine eng;
    eng.setSampleRate(44100.0);

    auto measureBaselineAt = [&](float testVal) -> float {
        applyPreset(eng, basePreset);
        if (extraSetup) extraSetup(eng);
        setter(eng, testVal);
        eng.setSustainPedal(true);
        eng.noteOn(48, 0.78f);
        eng.noteOn(55, 0.78f);
        eng.noteOn(64, 0.80f);
        eng.noteOn(71, 0.76f);

        std::vector<float> l(22050, 0.0f), r(22050, 0.0f);
        eng.processBlock(l.data(), r.data(), 22050);

        float maxStep = 0.0f;
        for (int i = 8820; i < 22050; ++i)
        {
            maxStep = std::max(maxStep, std::abs(l[static_cast<size_t>(i)] - l[static_cast<size_t>(i - 1)]));
            maxStep = std::max(maxStep, std::abs(r[static_cast<size_t>(i)] - r[static_cast<size_t>(i - 1)]));
        }
        return maxStep;
    };

    float baseStep = measureBaselineAt(0.5f * (minVal + maxVal));
    float baseMax  = measureBaselineAt(maxVal);
    float worstStepJump = 0.0f;
    float worstSweepJump = 0.0f;
    float maxPeak = 0.0f;
    bool hasNaN = false;

    // 1. Hard Automation Jump Test (both min->max AND max->min across 4 different phase instants!)
    for (int dir = 0; dir < 2; ++dir)
    {
        float vStart = (dir == 0) ? minVal : maxVal;
        float vEnd   = (dir == 0) ? maxVal : minVal;

        for (int phase = 0; phase < 4; ++phase)
        {
            applyPreset(eng, basePreset);
            if (extraSetup) extraSetup(eng);
            setter(eng, vStart);
            eng.setSustainPedal(true);
            eng.noteOn(48, 0.78f);
            eng.noteOn(55, 0.78f);
            eng.noteOn(64, 0.80f);
            eng.noteOn(71, 0.76f);

            int preN = 9000 + phase * 37;
            int postN = 4096;
            std::vector<float> l(static_cast<size_t>(preN + postN), 0.0f);
            std::vector<float> r(static_cast<size_t>(preN + postN), 0.0f);
            eng.processBlock(l.data(), r.data(), preN);

            setter(eng, vEnd);
            eng.processBlock(l.data() + preN, r.data() + preN, postN);

            for (int i = preN - 4; i < preN + 1024; ++i)
            {
                float sl = l[static_cast<size_t>(i)], sr = r[static_cast<size_t>(i)];
                if (std::isnan(sl) || std::isinf(sl) || std::isnan(sr) || std::isinf(sr))
                    hasNaN = true;
                maxPeak = std::max(maxPeak, std::max(std::abs(sl), std::abs(sr)));
                float dl = std::abs(sl - l[static_cast<size_t>(i - 1)]);
                float dr = std::abs(sr - r[static_cast<size_t>(i - 1)]);
                worstStepJump = std::max(worstStepJump, std::max(dl, dr));
            }
        }
    }

    // 2. Fast Knob Drag Sweep Test (64-sample blocks sweeping min -> max -> min)
    {
        applyPreset(eng, basePreset);
        if (extraSetup) extraSetup(eng);
        setter(eng, minVal);
        eng.setSustainPedal(true);
        eng.noteOn(48, 0.78f);
        eng.noteOn(55, 0.78f);
        eng.noteOn(64, 0.80f);
        eng.noteOn(71, 0.76f);

        constexpr int preN = 9000;
        constexpr int block = 64;
        constexpr int numBlocks = 80;
        std::vector<float> l(static_cast<size_t>(preN + block * numBlocks), 0.0f);
        std::vector<float> r(static_cast<size_t>(preN + block * numBlocks), 0.0f);
        eng.processBlock(l.data(), r.data(), preN);

        for (int b = 0; b < numBlocks; ++b)
        {
            float t = (b < numBlocks / 2)
                ? (static_cast<float>(b) / static_cast<float>(numBlocks / 2))
                : (1.0f - static_cast<float>(b - numBlocks / 2) / static_cast<float>(numBlocks / 2));
            setter(eng, minVal + t * (maxVal - minVal));
            int off = preN + b * block;
            eng.processBlock(l.data() + off, r.data() + off, block);
        }

        for (int i = preN; i < preN + block * numBlocks; ++i)
        {
            float sl = l[static_cast<size_t>(i)], sr = r[static_cast<size_t>(i)];
            if (std::isnan(sl) || std::isinf(sl) || std::isnan(sr) || std::isinf(sr))
                hasNaN = true;
            maxPeak = std::max(maxPeak, std::max(std::abs(sl), std::abs(sr)));
            float dl = std::abs(sl - l[static_cast<size_t>(i - 1)]);
            float dr = std::abs(sr - r[static_cast<size_t>(i - 1)]);
            worstSweepJump = std::max(worstSweepJump, std::max(dl, dr));
        }
    }

    // Strict zero-click threshold: sample-to-sample jump during automation must stay <= max(0.032, 2.5x mid baseline, 1.30x steady-state maxVal slope)
    float allowed = std::max({ 0.032f, baseStep * 2.5f, baseMax * 1.30f });
    bool pass = !hasNaN && (worstStepJump <= allowed) && (worstSweepJump <= allowed) && (maxPeak <= 0.99f);
    return { name, baseStep, worstStepJump, worstSweepJump, maxPeak, hasNaN, pass };
}

int main()
{
    const auto& presets = FluxHarpAudio::getFactoryPresets();
    const auto& p0 = presets[0];

    std::vector<ParamTestResult> results;

    // Continuous knobs
    results.push_back(testContinuousParam("pickupDistance (Gap)",    p0, [](auto& e, float v){ e.setPickupDistance(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("pickupSymmetry (Body/Oct)",p0,[](auto& e, float v){ e.setPickupSymmetry(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("coilInductance (Warmth)", p0, [](auto& e, float v){ e.setCoilInductance(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("chimeLevel (Bell Chime)", p0, [](auto& e, float v){ e.setChimeLevel(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("bellDecay (Bell T60)",    p0, [](auto& e, float v){ e.setBellDecay(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("inharmonicity (Stretch)", p0, [](auto& e, float v){ e.setInharmonicity(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("pmMix (PM Bell 0..100%)", p0, [](auto& e, float v){ e.setPmMix(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("pmIndex (PM Bite)",       p0, [](auto& e, float v){ e.setPmIndex(v); }, 0.0f, 1.0f,
                                          [](auto& e){ e.setPmMix(0.75f); e.setPmRatio(4); }));
    results.push_back(testContinuousParam("velToLevel",              p0, [](auto& e, float v){ e.setVelToLevel(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("velToTone",               p0, [](auto& e, float v){ e.setVelToTone(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("velToBell",               p0, [](auto& e, float v){ e.setVelToBell(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("velToAction",             p0, [](auto& e, float v){ e.setVelToAction(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("strikePosition (Root/Node)",p0,[](auto& e, float v){ e.setStrikePosition(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("hammerHardness",          p0, [](auto& e, float v){ e.setHammerHardness(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("bloomThreshold",          p0, [](auto& e, float v){ e.setBloomThreshold(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("tonebarSustain",          p0, [](auto& e, float v){ e.setTonebarSustain(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("releaseTime",             p0, [](auto& e, float v){ e.setReleaseTime(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("keyWoodLevel",            p0, [](auto& e, float v){ e.setKeyWoodLevel(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("damperNoise",             p0, [](auto& e, float v){ e.setDamperNoiseLevel(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("pedalNoise",              p0, [](auto& e, float v){ e.setPedalNoiseLevel(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("unevenness (Reed Spread)",p0, [](auto& e, float v){ e.setUnevenness(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("micLevel (Acoustic Mic)", p0, [](auto& e, float v){ e.setAcousticMic(v, 0.7f, 0.8f, true, 0.0f); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("micMovements",            p0, [](auto& e, float v){ e.setAcousticMic(0.8f, v, 0.7f, true, 0.0f); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("micAir (Faint Reed)",     p0, [](auto& e, float v){ e.setAcousticMic(0.8f, 0.5f, v, true, 0.0f); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("micTone (Wood<->Air)",    p0, [](auto& e, float v){ e.setAcousticMic(0.8f, 0.5f, 0.8f, true, v); }, -1.0f, 1.0f));
    results.push_back(testContinuousParam("preampDrive",             p0, [](auto& e, float v){ e.setPreampDrive(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("phaserMix (70s Phaser)",  p0, [](auto& e, float v){ e.setPhaserMix(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("bassBoost (115Hz EQ)",    p0, [](auto& e, float v){ e.setToneControls(v, 0.0f, 0.0f); }, -1.0f, 1.0f));
    results.push_back(testContinuousParam("midEq (850Hz EQ)",        p0, [](auto& e, float v){ e.setToneControls(0.0f, 0.0f, v); }, -1.0f, 1.0f));
    results.push_back(testContinuousParam("bellTreble (1.45kHz EQ)", p0, [](auto& e, float v){ e.setToneControls(0.0f, v, 0.0f); }, -1.0f, 1.0f));
    results.push_back(testContinuousParam("vibRate (0.2..14Hz)",     p0, [](auto& e, float v){ e.setVibrato(v, 0.65f, 0.9f); }, 0.2f, 14.0f));
    results.push_back(testContinuousParam("vibDepth (0..100%)",      p0, [](auto& e, float v){ e.setVibrato(4.5f, v, 0.9f); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("vibStereo (Mono<->Pan)",  p0, [](auto& e, float v){ e.setVibrato(4.5f, 0.65f, v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("chorusMix (BBD Chorus)",  p0, [](auto& e, float v){ e.setChorusMix(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("roomMix (Hadamard FDN)",  p0, [](auto& e, float v){ e.setRoomMix(v); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("stereoWidth (0..150%)",   p0, [](auto& e, float v){ e.setStereoWidth(v); }, 0.0f, 1.5f));
    results.push_back(testContinuousParam("masterTrim (-12..+12dB)", p0, [](auto& e, float v){ e.setMasterTrimDb(v); }, -12.0f, 12.0f));
    results.push_back(testContinuousParam("a4Tuning (415..466Hz)",   p0, [](auto& e, float v){ e.setA4TuningHz(v); }, 415.0f, 466.0f));

    // Discrete mode & selector switches while notes are actively ringing!
    results.push_back(testContinuousParam("SWITCH: model (0->9 FM)", p0,
        [](auto& e, float v){ e.setTransducerModel(v < 0.5f ? 0 : 9); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("SWITCH: pickup (1->5)",   p0,
        [](auto& e, float v){ e.setPickupModel(v < 0.5f ? 1 : 5); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("SWITCH: preamp (0->3 Tape)", p0,
        [](auto& e, float v){ e.setPreampModel(v < 0.5f ? 0 : 3); e.setPreampDrive(0.45f); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("SWITCH: micStereo (M<->S)", p0,
        [](auto& e, float v){ e.setAcousticMic(0.85f, 0.7f, 0.85f, v >= 0.5f, 0.0f); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("SWITCH: reedSeed (1973->8842)", p0,
        [](auto& e, float v){ e.setReedRandomSeed(v < 0.5f ? 1973 : 8842, 2); e.setUnevenness(0.9f); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("SWITCH: inharmAlgo (0->3)", p0,
        [](auto& e, float v){ e.setInharmAlgo(v < 0.5f ? 0 : 3); e.setChimeLevel(0.8f); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("SWITCH: pmRatio (4->1)", p0,
        [](auto& e, float v){ e.setPmRatio(v < 0.5f ? 4 : 1); }, 0.0f, 1.0f,
        [](auto& e){ e.setPmMix(0.85f); e.setPmIndex(0.65f); }));
    results.push_back(testContinuousParam("SWITCH: model (0->12 Vibe)", p0,
        [](auto& e, float v){ e.setTransducerModel(v < 0.5f ? 0 : 12); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("SWITCH: model (0->15 Glass)", p0,
        [](auto& e, float v){ e.setTransducerModel(v < 0.5f ? 0 : 15); }, 0.0f, 1.0f));
    results.push_back(testContinuousParam("SWITCH: outputClip (Off<->On)", p0,
        [](auto& e, float v){ e.setOutputSoftClip(v >= 0.5f); }, 0.0f, 1.0f));

    std::cout << "=================================================================================================\n";
    std::cout << "  FLUXHARP v0.6.2 LIVE PARAMETER CHANGE CLICK / POP / ZIPPER AUDIT                               \n";
    std::cout << "=================================================================================================\n";
    std::cout << std::left << std::setw(32) << "Parameter"
              << std::setw(11) << "BaseStep"
              << std::setw(12) << "HardJump"
              << std::setw(12) << "DragSweep"
              << std::setw(10) << "MaxPeak"
              << "Status\n";
    std::cout << std::string(97, '-') << "\n";

    int failCount = 0;
    for (const auto& r : results)
    {
        if (!r.pass) ++failCount;
        std::cout << std::left << std::setw(32) << r.name
                  << std::fixed << std::setprecision(4)
                  << std::setw(11) << r.baselineStep
                  << std::setw(12) << r.stepJumpMax
                  << std::setw(12) << r.sweepJumpMax
                  << std::setw(10) << r.maxPeak
                  << (r.pass ? "[PASS]" : "[POP / SPIKE!]") << "\n";
    }
    std::cout << std::string(97, '-') << "\n";
    std::cout << "Total Parameters Audited: " << results.size() << " | Pop/Spike Failures: " << failCount << "\n";
    return (failCount == 0) ? 0 : 1;
}
