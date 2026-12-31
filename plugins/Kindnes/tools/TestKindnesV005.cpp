#include <iostream>
#include <iomanip>
#include <vector>
#include <array>
#include <cmath>
#include <string>
#include "../Source/DSP/KindnesEngine.h"

namespace
{

float computeRms(const float* buf, int startSample, int count)
{
    if (count <= 0)
        return 0.0f;
    double sumSq = 0.0;
    for (int i = 0; i < count; ++i)
    {
        const double v = buf[startSample + i];
        sumSq += v * v;
    }
    return static_cast<float>(std::sqrt(sumSq / static_cast<double>(count)));
}

float computeMaxAbs(const float* buf, int startSample, int count)
{
    float m = 0.0f;
    for (int i = 0; i < count; ++i)
        m = std::max(m, std::abs(buf[startSample + i]));
    return m;
}

int countPositiveZeroCrossings(const float* buf, int startSample, int count)
{
    int crossings = 0;
    for (int i = 1; i < count; ++i)
    {
        if (buf[startSample + i - 1] <= 0.0f && buf[startSample + i] > 0.0f)
            ++crossings;
    }
    return crossings;
}

} // namespace

int main()
{
    std::cout << "=========================================================\n";
    std::cout << "  KINDNES v0.0.5 MULTI-OUT, NES LFO & 2-OSC ECHO TESTS   \n";
    std::cout << "=========================================================\n";

    constexpr double kSr = 44100.0;
    int failures = 0;

    auto check = [&](bool cond, const std::string& name) {
        std::cout << "  " << std::left << std::setw(54) << name
                  << (cond ? "[PASS]" : "[FAIL]") << "\n";
        if (!cond)
            ++failures;
    };

    // =========================================================================
    // TEST 1: Strict 5-Voice Multi-Timbral MIDI Ch 1..5 & Multi-Out Auto-Removal
    // =========================================================================
    std::cout << "\n[1] 5-Voice Multi-Timbral (Ch 1-5) & Multi-Out Stem Routing:\n";
    {
        KindnesDSP::KindnesEngine engine;
        engine.setSampleRate(kSr);
        engine.setPlayMode(KindnesDSP::KindnesEngine::PlayMode::Nes5VoiceModule);
        engine.setNesHardwareMode(true);
        engine.setPulse1Volume(15);
        engine.setPulse2Volume(14);
        engine.setTriangleVolume(15);
        engine.setNoiseVolume(14);
        engine.setDPCMParameters(0, false, 2, 15, false, false, 15);

        constexpr int kBlock = 4096;
        std::vector<float> mainL(kBlock, 0.0f), mainR(kBlock, 0.0f);
        std::array<std::vector<float>, 5> auxL, auxR;
        for (int v = 0; v < 5; ++v)
        {
            auxL[static_cast<size_t>(v)].assign(kBlock, 0.0f);
            auxR[static_cast<size_t>(v)].assign(kBlock, 0.0f);
        }

        auto makeOuts = [&](bool c0, bool c1, bool c2, bool c3, bool c4) {
            std::fill(mainL.begin(), mainL.end(), 0.0f);
            std::fill(mainR.begin(), mainR.end(), 0.0f);
            for (int v = 0; v < 5; ++v)
            {
                std::fill(auxL[static_cast<size_t>(v)].begin(), auxL[static_cast<size_t>(v)].end(), 0.0f);
                std::fill(auxR[static_cast<size_t>(v)].begin(), auxR[static_cast<size_t>(v)].end(), 0.0f);
            }
            KindnesDSP::KindnesEngine::MultiOutBuffers outs;
            outs.mainL = mainL.data();
            outs.mainR = mainR.data();
            const std::array<bool, 5> flags{ c0, c1, c2, c3, c4 };
            for (size_t v = 0; v < 5; ++v)
            {
                outs.auxConnected[v] = flags[v];
                outs.auxL[v] = flags[v] ? auxL[v].data() : nullptr;
                outs.auxR[v] = flags[v] ? auxR[v].data() : nullptr;
            }
            return outs;
        };

        // Test each MIDI channel 1..5 in isolation with all 5 Aux buses enabled
        for (int ch = 1; ch <= 5; ++ch)
        {
            engine.reset();
            engine.setPlayMode(KindnesDSP::KindnesEngine::PlayMode::Nes5VoiceModule);
            engine.setNesHardwareMode(true);
            auto outs = makeOuts(true, true, true, true, true);

            engine.noteOn(ch, 60, 0.9f);
            engine.processBlockMultiOut(nullptr, nullptr, outs, kBlock);

            const float targetAuxRms = computeRms(auxL[static_cast<size_t>(ch - 1)].data(), 0, kBlock);
            const float mainPeak = computeMaxAbs(mainL.data(), 0, kBlock);
            float otherAuxPeak = 0.0f;
            for (int other = 0; other < 5; ++other)
            {
                if (other != (ch - 1))
                    otherAuxPeak = std::max(otherAuxPeak, computeMaxAbs(auxL[static_cast<size_t>(other)].data(), 0, kBlock));
            }

            check(targetAuxRms > 0.015f && mainPeak < 1e-6f && otherAuxPeak < 1e-6f,
                  "MIDI Ch " + std::to_string(ch) + " -> Aux " + std::to_string(ch + 1) + " isolated & auto-removed from Main");
        }

        // Verify MIDI Ch 6 is strictly ignored in 5-Voice NES Module mode
        {
            engine.reset();
            engine.setPlayMode(KindnesDSP::KindnesEngine::PlayMode::Nes5VoiceModule);
            engine.setNesHardwareMode(true);
            auto outs = makeOuts(true, true, true, true, true);
            engine.noteOn(6, 60, 1.0f);
            engine.processBlockMultiOut(nullptr, nullptr, outs, kBlock);

            float anyPeak = computeMaxAbs(mainL.data(), 0, kBlock);
            for (size_t v = 0; v < 5; ++v)
                anyPeak = std::max(anyPeak, computeMaxAbs(auxL[v].data(), 0, kBlock));
            check(anyPeak < 1e-6f, "MIDI Ch 6 strictly ignored in 5-Voice NES Mode");
        }

        // Verify disabling Aux 1 automatically restores Pulse 1 back to Main Out
        {
            engine.reset();
            engine.setPlayMode(KindnesDSP::KindnesEngine::PlayMode::Nes5VoiceModule);
            engine.setNesHardwareMode(true);
            auto outs = makeOuts(false, true, true, true, true); // Aux 0 (Pulse 1) disconnected!
            engine.noteOn(1, 60, 0.9f);
            engine.processBlockMultiOut(nullptr, nullptr, outs, kBlock);

            const float mainRms = computeRms(mainL.data(), 0, kBlock);
            check(mainRms > 0.015f, "Disconnecting Aux 2 restores Pulse 1 to Main Out");
        }
    }

    // =========================================================================
    // TEST 2: 2-Oscillator Artificial Echo (Tempo Sync 1/8 & Free Milliseconds)
    // =========================================================================
    std::cout << "\n[2] 2-Oscillator Artificial Echo (Pulse 1 -> Pulse 2):\n";
    {
        KindnesDSP::KindnesEngine engine;
        engine.setSampleRate(kSr);
        engine.setPlayMode(KindnesDSP::KindnesEngine::PlayMode::ClassicAPU);
        engine.setTriangleVolume(0);
        engine.setNoiseVolume(0);
        engine.setPulse1Volume(15);
        engine.setPulse2Volume(0); // Even when P2 knob is 0, 2-Osc Echo mirrors P1 cleanly!
        engine.setAdsrParameters(false, 1.0f, 50.0f, 1.0f, 10.0f);

        // Tempo Sync: 1/8 note (div index 7) at 120 BPM = 250.0 ms = 11025 samples
        engine.setTwoOscEchoParameters(true, 0, 7, 180.0f, 120.0, 0.60f, 2, 1, 0, 3.0f);

        constexpr int kTotal = 44100; // 1.0 second
        std::vector<float> mainL(kTotal, 0.0f), mainR(kTotal, 0.0f);
        std::vector<float> p1L(kTotal, 0.0f), p1R(kTotal, 0.0f);
        std::vector<float> p2L(kTotal, 0.0f), p2R(kTotal, 0.0f);

        KindnesDSP::KindnesEngine::MultiOutBuffers outs;
        outs.mainL = mainL.data();
        outs.mainR = mainR.data();
        outs.auxConnected[0] = true; outs.auxL[0] = p1L.data(); outs.auxR[0] = p1R.data();
        outs.auxConnected[1] = true; outs.auxL[1] = p2L.data(); outs.auxR[1] = p2R.data();

        auto sliceOuts = [&](int offset) {
            auto s = outs;
            s.mainL += offset; s.mainR += offset;
            s.auxL[0] += offset; s.auxR[0] += offset;
            s.auxL[1] += offset; s.auxR[1] += offset;
            return s;
        };

        // Play 100 ms staccato C4 (0..4410 samples), then release!
        engine.noteOn(1, 60, 0.9f);
        engine.processBlockMultiOut(nullptr, nullptr, sliceOuts(0), 4410);
        engine.noteOff(1, 60);
        engine.processBlockMultiOut(nullptr, nullptr, sliceOuts(4410), kTotal - 4410);

        const float p1DuringNote  = computeRms(p1L.data(), 200, 4000);
        const float p2DuringNote  = computeMaxAbs(p2L.data(), 0, 10800);  // Before 250ms
        const float p2Tap1        = computeRms(p2L.data(), 11200, 3800);  // 254ms..340ms (Tap 1)
        const float p2GapBetween  = computeRms(p2L.data(), 16500, 4500);  // 374ms..476ms (Staccato release gap!)
        const float p2Tap2        = computeRms(p2L.data(), 22300, 3800);  // 505ms..591ms (Tap 2)

        check(p1DuringNote > 0.02f && p2DuringNote < 1e-6f,
              "Pulse 2 stays silent before 1/8 tempo-synced delay (250 ms)");
        check(p2Tap1 > 0.01f && p2GapBetween < 0.003f,
              "Pulse 2 triggers Tap 1 at 250 ms and honors staccato NoteOff");
        check(p2Tap2 > 0.004f && p2Tap2 < p2Tap1,
              "Pulse 2 triggers attenuated Tap 2 at 500 ms");
    }

    // =========================================================================
    // TEST 3: Independent Square & Triangle NES-Style LFOs
    // =========================================================================
    std::cout << "\n[3] Independent Square vs. Triangle NES-Style LFOs:\n";
    {
        KindnesDSP::KindnesEngine engine;
        engine.setSampleRate(kSr);
        engine.setPlayMode(KindnesDSP::KindnesEngine::PlayMode::ClassicAPU);
        engine.setPulse1Volume(15);
        engine.setPulse2Volume(0);
        engine.setTriangleVolume(15);
        engine.setAdsrParameters(false, 1.0f, 50.0f, 1.0f, 10.0f);

        // Square LFO: SquareTrillPos (wave=1), FreeHz 5.0 Hz (200 ms cycle -> 0..100ms base, 100..200ms +1200c octave!), Triangle LFO = 0
        engine.setSquareLfoParameters(1, 0, 5.0f, 1200.0f, 0.0f, 0.0f, 0, 120.0);
        engine.setTriangleLfoParameters(0, 0, 5.0f, 0.0f, 0.0f, 120.0);

        constexpr int kSamples = 8820; // 200 ms (1 full LFO cycle at 5 Hz)
        std::vector<float> mainL(kSamples, 0.0f), mainR(kSamples, 0.0f);
        std::vector<float> p1L(kSamples, 0.0f), p1R(kSamples, 0.0f);
        std::vector<float> triL(kSamples, 0.0f), triR(kSamples, 0.0f);

        KindnesDSP::KindnesEngine::MultiOutBuffers outs;
        outs.mainL = mainL.data(); outs.mainR = mainR.data();
        outs.auxConnected[0] = true; outs.auxL[0] = p1L.data();  outs.auxR[0] = p1R.data();
        outs.auxConnected[2] = true; outs.auxL[2] = triL.data(); outs.auxR[2] = triR.data();

        engine.noteOn(1, 60, 0.9f); // C4 (~261.63 Hz)
        engine.processBlockMultiOut(nullptr, nullptr, outs, kSamples);

        const int p1ZcFirstHalf   = countPositiveZeroCrossings(p1L.data(), 400, 3600);
        const int p1ZcSecondHalf  = countPositiveZeroCrossings(p1L.data(), 4810, 3600);
        const int triZcFirstHalf  = countPositiveZeroCrossings(triL.data(), 400, 3600);
        const int triZcSecondHalf = countPositiveZeroCrossings(triL.data(), 4810, 3600);

        const float p1Ratio  = static_cast<float>(p1ZcSecondHalf) / std::max(1.0f, static_cast<float>(p1ZcFirstHalf));
        const float triRatio = static_cast<float>(triZcSecondHalf) / std::max(1.0f, static_cast<float>(triZcFirstHalf));

        check(p1Ratio > 1.85f && p1Ratio < 2.15f && std::abs(triRatio - 1.0f) < 0.06f,
              "Square LFO octave trill modulates Pulse 1 while Triangle stays steady");
    }

    // =========================================================================
    // TEST 4: Console Strip Per-Voice Mute & Solo
    // =========================================================================
    std::cout << "\n[4] Console Strip Per-Voice Mute & Solo:\n";
    {
        KindnesDSP::KindnesEngine engine;
        engine.setSampleRate(kSr);
        engine.setPlayMode(KindnesDSP::KindnesEngine::PlayMode::Nes5VoiceModule);
        engine.setNesHardwareMode(true);

        constexpr int kBlock = 2048;
        std::vector<float> p1(kBlock, 0.0f), p2(kBlock, 0.0f), mainL(kBlock, 0.0f), mainR(kBlock, 0.0f);
        KindnesDSP::KindnesEngine::MultiOutBuffers outs;
        outs.mainL = mainL.data(); outs.mainR = mainR.data();
        outs.auxConnected[0] = true; outs.auxL[0] = p1.data(); outs.auxR[0] = p1.data();
        outs.auxConnected[1] = true; outs.auxL[1] = p2.data(); outs.auxR[1] = p2.data();

        engine.noteOn(1, 60, 0.9f);
        engine.noteOn(2, 64, 0.9f);

        // Solo Voice 1 (Pulse 2) -> Pulse 1 must be muted!
        engine.setVoiceSoloed(1, true);
        engine.processBlockMultiOut(nullptr, nullptr, outs, kBlock);

        const float p1SoloedOut = computeMaxAbs(p1.data(), 0, kBlock);
        const float p2SoloedIn  = computeRms(p2.data(), 0, kBlock);
        check(p1SoloedOut < 1e-6f && p2SoloedIn > 0.015f,
              "Soloing Pulse 2 silences Pulse 1 cleanly");
    }

    std::cout << "---------------------------------------------------------\n";
    if (failures == 0)
    {
        std::cout << ">>> ALL KINDNES v0.0.5 UNIT TESTS PASSED! <<<\n";
        return 0;
    }
    std::cerr << ">>> KINDNES v0.0.5 UNIT TESTS FAILED (" << failures << " failures)! <<<\n";
    return 1;
}
