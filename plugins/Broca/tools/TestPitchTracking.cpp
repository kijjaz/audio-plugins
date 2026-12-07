#include <iostream>
#include <iomanip>
#include <fstream>
#include <vector>
#include <cmath>
#include <cstdint>
#include <string>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "../Source/DSP/BrocaEngine.h"
#include "../Source/Audio/BrocaPresets.h"

static void writeWav16(const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    const uint32_t nFrames = static_cast<uint32_t>(L.size());
    const uint16_t nCh = 2;
    const uint16_t bits = 16;
    const uint32_t byteRate = sr * nCh * (bits / 8);
    const uint16_t blockAlign = nCh * (bits / 8);
    const uint32_t dataBytes = nFrames * blockAlign;
    const uint32_t riffSize = 36 + dataBytes;

    std::ofstream f(path, std::ios::binary);
    f.write("RIFF", 4);
    f.write(reinterpret_cast<const char*>(&riffSize), 4);
    f.write("WAVEfmt ", 8);
    uint32_t fmtSize = 16;
    uint16_t audioFmt = 1;
    uint32_t sampleRate = static_cast<uint32_t>(sr);
    f.write(reinterpret_cast<const char*>(&fmtSize), 4);
    f.write(reinterpret_cast<const char*>(&audioFmt), 2);
    f.write(reinterpret_cast<const char*>(&nCh), 2);
    f.write(reinterpret_cast<const char*>(&sampleRate), 4);
    f.write(reinterpret_cast<const char*>(&byteRate), 4);
    f.write(reinterpret_cast<const char*>(&blockAlign), 2);
    f.write(reinterpret_cast<const char*>(&bits), 2);
    f.write("data", 4);
    f.write(reinterpret_cast<const char*>(&dataBytes), 4);

    for (size_t i = 0; i < nFrames; ++i)
    {
        int16_t sL = static_cast<int16_t>(std::clamp(L[i], -1.0f, 1.0f) * 32767.0f);
        int16_t sR = static_cast<int16_t>(std::clamp(R[i], -1.0f, 1.0f) * 32767.0f);
        f.write(reinterpret_cast<const char*>(&sL), 2);
        f.write(reinterpret_cast<const char*>(&sR), 2);
    }
}

struct PitchCase
{
    const char* name;
    float freqHz;
    int waveformType; // 0 = Sawtooth, 1 = Missing Fundamental (H2+H3+H4 only!), 2 = Asymmetric Pulse
};

int main(int argc, char** argv)
{
    std::cout << "====================================================================================\n";
    std::cout << "  BROCA v0.1.0 — REAL-TIME YIN PITCH TRACKING ACCURACY AUDIT (44.1 kHz & 96.0 kHz)  \n";
    std::cout << "====================================================================================\n\n";

    constexpr PitchCase kCases[] = {
        { "A1  Bass Saw",         55.00f,  0 },
        { "E2  Guitar MissingF0", 82.41f,  1 },
        { "C3  Baritone Pulse",  130.81f,  2 },
        { "A3  Tenor Saw",       220.00f,  0 },
        { "E4  Lead MissingF0",  329.63f,  1 },
        { "A4  Concert 440 Saw", 440.00f,  0 },
        { "C5  Soprano Pulse",   523.25f,  2 },
        { "A5  High Lead Saw",   880.00f,  0 }
    };

    std::cout << std::left << std::setw(22) << "Test Note / Timbre"
              << std::setw(11) << "TargetHz"
              << std::setw(12) << "44.1k Hz"
              << std::setw(12) << "Err(cents)"
              << std::setw(12) << "96.0k Hz"
              << std::setw(10) << "Conf"
              << "Status\n";
    std::cout << std::string(86, '-') << "\n";

    bool allPassed = true;

    for (const auto& tc : kCases)
    {
        auto runRate = [&](double sr, float& outConf) -> float
        {
            BrocaDSP::YinPitchTracker tracker;
            tracker.setSampleRate(sr);
            tracker.reset();

            const int numSamples = static_cast<int>(sr * 0.25); // 250 ms note
            BrocaDSP::YinPitchTracker::Result res;
            for (int i = 0; i < numSamples; ++i)
            {
                double t = static_cast<double>(i) / sr;
                double s = 0.0;
                if (tc.waveformType == 0)
                {
                    for (int h = 1; h <= 10 && tc.freqHz * h < 10000.0f; ++h)
                        s += std::sin(2.0 * M_PI * tc.freqHz * h * t) / h;
                }
                else if (tc.waveformType == 1)
                {
                    // Missing fundamental! Zero energy at 1*f0, strong H2, H3, H4, H5
                    s = 0.55 * std::sin(2.0 * M_PI * (2.0 * tc.freqHz) * t)
                      + 0.45 * std::sin(2.0 * M_PI * (3.0 * tc.freqHz) * t + 0.4)
                      + 0.30 * std::sin(2.0 * M_PI * (4.0 * tc.freqHz) * t + 1.1)
                      + 0.20 * std::sin(2.0 * M_PI * (5.0 * tc.freqHz) * t + 1.7);
                }
                else
                {
                    for (int h = 1; h <= 12 && tc.freqHz * h < 10000.0f; ++h)
                        s += std::cos(2.0 * M_PI * tc.freqHz * h * t) * std::exp(-0.18 * h);
                }
                res = tracker.processSample(static_cast<float>(s * 0.25), 132.0f);
            }
            outConf = res.confidence;
            return res.pitchHz;
        };

        float conf44 = 0.0f, conf96 = 0.0f;
        float hz44 = runRate(44100.0, conf44);
        float hz96 = runRate(96000.0, conf96);

        float cents44 = 1200.0f * std::log2(hz44 / tc.freqHz);
        float cents96 = 1200.0f * std::log2(hz96 / tc.freqHz);
        bool ok = (std::abs(cents44) <= 5.0f) && (std::abs(cents96) <= 5.0f) && (conf44 >= 0.80f);
        if (!ok) allPassed = false;

        std::cout << std::left << std::setw(22) << tc.name
                  << std::setw(11) << std::fixed << std::setprecision(2) << tc.freqHz
                  << std::setw(12) << std::fixed << std::setprecision(2) << hz44
                  << std::setw(12) << std::showpos << std::fixed << std::setprecision(2) << cents44 << std::noshowpos
                  << std::setw(12) << std::fixed << std::setprecision(2) << hz96
                  << std::setw(10) << std::fixed << std::setprecision(2) << conf44
                  << (ok ? "PASS" : "FAIL") << "\n";
    }

    std::cout << std::string(86, '-') << "\n";

    // Optional: Render melodic singing WAV demos when output directory argument is provided
    if (argc > 1)
    {
        std::string outDir = argv[1];
        constexpr int sr = 44100;
        const int nSamples = sr * 5; // 5-second expressive melody

        // Lyrical 8-note melody (A3 -> C4 -> D4 -> E4 -> G4 -> F4 -> E4 -> A3)
        const float notesHz[8] = { 220.00f, 261.63f, 293.66f, 329.63f, 392.00f, 349.23f, 329.63f, 220.00f };
        const float noteDur = 5.0f / 8.0f;

        std::vector<float> dryL(nSamples, 0.0f), dryR(nSamples, 0.0f);
        double phase = 0.0;
        BrocaDSP::TptSvf leadTone;
        leadTone.setCoeffs(1400.0f, 1.8f, sr);

        for (int i = 0; i < nSamples; ++i)
        {
            float t = static_cast<float>(i) / sr;
            int idx = std::min(7, static_cast<int>(t / noteDur));
            float nt = t - idx * noteDur;
            // Articulated breath envelope between notes + sweeping filter brightness so vowels change per note!
            float attack  = 1.0f - std::exp(-nt * 55.0f);
            float release = (nt > noteDur - 0.06f) ? std::exp(-(nt - (noteDur - 0.06f)) * 45.0f) : 1.0f;
            float env = attack * release;

            float f0 = notesHz[idx];
            phase += f0 / sr;
            if (phase >= 1.0) phase -= 1.0;

            // Rich sawtooth/pulse solo lead
            float raw = 0.0f;
            for (int h = 1; h <= 14 && f0 * h < 10000.0f; ++h)
                raw += static_cast<float>(std::sin(2.0 * M_PI * h * phase) / std::pow(h, 0.85));

            // Vary spectral brightness across notes so Broca articulates distinct vowels on each melody note
            float brightHz = 700.0f + 2400.0f * (0.5f + 0.5f * std::sin(idx * 1.3f + nt * 3.0f));
            if ((i & 15) == 0) leadTone.setCoeffs(brightHz, 1.7f, sr);
            float lp, bp, hp;
            leadTone.process(raw * 0.22f, lp, bp, hp);
            float s = (0.65f * lp + 0.35f * bp) * env;
            dryL[static_cast<size_t>(i)] = s;
            dryR[static_cast<size_t>(i)] = s;
        }
        writeWav16(outDir + "/melody_dry_lead.wav", dryL, dryR, sr);

        const auto& voices = BrocaDSP::getFactoryVoiceModels();

        auto renderSinger = [&](const BrocaDSP::BrocaModel& voice, float z4Knob, float fShift, const std::string& fname)
        {
            BrocaDSP::BrocaEngine eng;
            eng.setSampleRate(sr);
            eng.reset();
            eng.setModel(voice);
            std::array<float, 8> z = { 0.25f, 0.20f, 0.0f, 0.15f, z4Knob, 0.05f, 0.0f, 0.0f };
            // 100% SOURCE MORPH -> Pure synthetic glottal speech singing the tracked YIN pitch!
            eng.setParameters(2.0f, 1.20f, 1.00f, 0.65f, fShift, 0.55f, z, false, false, false, 1.0f, 0.0f);
            std::vector<float> bL = dryL, bR = dryR;
            eng.processBlock(bL.data(), bR.data(), nSamples);
            writeWav16(outDir + "/" + fname, bL, bR, sr);
            std::cout << "Rendered Singing Demo: " << fname << "\n";
        };

        renderSinger(voices[0],  0.0f,  0.0f, "melody_broca_libri_singer.wav");
        renderSinger(voices[2],  0.0f,  1.0f, "melody_broca_soprano_singer.wav");
        renderSinger(voices[1], -3.0f, -2.0f, "melody_broca_baritone_octave_down.wav");
    }

    if (!allPassed)
    {
        std::cerr << ">>> YIN PITCH TRACKING AUDIT FAILED <<<\n";
        return 1;
    }
    std::cout << ">>> ALL NOTES PASSED YIN PITCH TRACKING AUDIT (<= 5 CENTS, INCLUDING MISSING F0)! <<<\n";
    return 0;
}
