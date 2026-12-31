#pragma once

#include <vector>
#include <array>
#include <memory>
#include <cmath>
#include <atomic>
#include <algorithm>

#include "PulseChannel.h"
#include "TriangleChannel.h"
#include "NoiseChannel.h"
#include "DPCMChannel.h"
#include "NonLinearDAC.h"
#include "AnalogFilter.h"
#include "ArpeggiatorMacro.h"
#include "ExpansionVRC6.h"
#include "FDSChannel.h"
#include "ChiptuneEmbellishments.h"
#include "ADSREnvelope.h"
#include "StateVariableFilter.h"
#include "ModulationLFO.h"
#include "NesChannelLFO.h"
#include "TwoOscEchoEngine.h"

namespace KindnesDSP
{

/**
 * Kindnes Polyphonic Voice with dedicated ADSR envelope and pitch gliding.
 */
struct PolyVoice
{
    PulseChannel pulse1{ true };
    PulseChannel pulse2{ false };
    TriangleChannel triangle;
    ADSREnvelope ampEnv;
    
    bool active{ false };
    int midiNote{ -1 };
    float velocity{ 0.0f };
    float targetFreq{ 440.0f };
    float currentFreq{ 440.0f };
    uint32_t noteAge{ 0 };

    void reset()
    {
        pulse1.reset();
        pulse2.reset();
        triangle.reset();
        ampEnv.reset();
        active = false;
        midiNote = -1;
        velocity = 0.0f;
        noteAge = 0;
    }
};

/**
 * Supercharged Kindnes DSP Engine.
 */
class KindnesEngine
{
public:
    static constexpr int kMaxPolyVoices = 16;
    static constexpr int kNumNesVoices = 5; // 0: Pulse 1, 1: Pulse 2, 2: Triangle, 3: Noise, 4: DPCM

    enum class PlayMode
    {
        ClassicAPU = 0,     // Authentic 1-ch monophonic stack
        Polyphonic = 1,     // 16-voice APU chords
        UnisonStereo = 2,   // Detuned stereo APU lead/pad
        Nes5VoiceModule = 3 // Strict 5-Voice Monophonic Multi-Timbral (MIDI Ch 1-5)
    };

    struct MultiOutBuffers
    {
        float* mainL{ nullptr };
        float* mainR{ nullptr };
        std::array<float*, kNumNesVoices> auxL{ nullptr, nullptr, nullptr, nullptr, nullptr };
        std::array<float*, kNumNesVoices> auxR{ nullptr, nullptr, nullptr, nullptr, nullptr };
        std::array<bool, kNumNesVoices> auxConnected{ false, false, false, false, false };
    };

    KindnesEngine()
    {
        for (int i = 0; i < kNumNesVoices; ++i)
        {
            voiceMuted_[static_cast<size_t>(i)].store(false, std::memory_order_relaxed);
            voiceSoloed_[static_cast<size_t>(i)].store(false, std::memory_order_relaxed);
            voiceLevel4Bit_[static_cast<size_t>(i)].store(0.0f, std::memory_order_relaxed);
            voiceAuxActive_[static_cast<size_t>(i)].store(false, std::memory_order_relaxed);
        }
        setSampleRate(44100.0);
        reset();
    }

    void reset() noexcept
    {
        for (auto& v : voices_)
            v.reset();
        for (auto& mc : monoCh_)
            mc.reset();

        nesP1Osc_.reset();
        nesP2Osc_.reset();
        nesTriOsc_.reset();
        echoP2Osc_.reset();
        echoP2Env_.reset();

        noise_.reset();
        dpcm_.reset();
        fds_.reset();
        analogFilterL_.reset();
        analogFilterR_.reset();
        for (int i = 0; i < kNumNesVoices; ++i)
        {
            auxAnalogL_[static_cast<size_t>(i)].reset();
            auxAnalogR_[static_cast<size_t>(i)].reset();
            auxDcL_[static_cast<size_t>(i)].reset();
            auxDcR_[static_cast<size_t>(i)].reset();
        }
        svFilterL_.reset();
        svFilterR_.reset();
        lfo1_.reset();
        lfo2_.reset();
        squareLfo_.reset();
        triangleLfo_.reset();
        twoOscEcho_.reset();
        arp_.reset();
        vrc6_.reset();

        pitchBendSemitones_ = 0.0f;
        activeKeyCount_ = 0;
        fdsMidiNote_ = -1;
        heldNotes_.clear();
        sustainedNotes_.clear();
        sustainPedal_ = false;
        polyScaleSmooth_ = 1.0f;
        drumNoiseEnv_ = 0.0f;
        drumTriEnv_ = 0.0f;
        drumTriPhase_ = 0.0f;
        drumTriFreq_ = 120.0f;
        keyHeldDrumBeat_ = false;

        apuQuarterFrameAccum_ = 0.0f;
        apuHalfFrameToggle_ = false;
        triKickEnv_ = 0.0f;

        customDrumBodyEnv_ = 0.0f;
        customDrumNoiseEnv_ = 0.0f;
        customDrumTriPhase_ = 0.0f;
        customDrumNoiseTimer_ = 0;
    }

    void setSampleRate(double sampleRate) noexcept
    {
        sampleRate_ = std::max(8000.0, sampleRate);
        rateRatio_ = static_cast<float>(44100.0 / sampleRate_);
        triKickDecayCoeff_ = std::exp(-1.0f / (0.022f * static_cast<float>(sampleRate_)));

        for (auto& v : voices_)
        {
            v.pulse1.setSampleRate(sampleRate_);
            v.pulse2.setSampleRate(sampleRate_);
            v.triangle.setSampleRate(sampleRate_);
            v.ampEnv.setSampleRate(sampleRate_);
        }
        for (auto& mc : monoCh_)
            mc.ampEnv.setSampleRate(sampleRate_);

        nesP1Osc_.setSampleRate(sampleRate_);
        nesP2Osc_.setSampleRate(sampleRate_);
        nesTriOsc_.setSampleRate(sampleRate_);
        echoP2Osc_.setSampleRate(sampleRate_);
        echoP2Env_.setSampleRate(sampleRate_);

        noise_.setSampleRate(sampleRate_);
        dpcm_.setSampleRate(sampleRate_);
        fds_.setSampleRate(sampleRate_);
        embellishments_.setSampleRate(sampleRate_);
        analogFilterL_.setSampleRate(sampleRate_);
        analogFilterR_.setSampleRate(sampleRate_);
        for (int i = 0; i < kNumNesVoices; ++i)
        {
            auxAnalogL_[static_cast<size_t>(i)].setSampleRate(sampleRate_);
            auxAnalogR_[static_cast<size_t>(i)].setSampleRate(sampleRate_);
            auxDcL_[static_cast<size_t>(i)].setSampleRate(sampleRate_);
            auxDcR_[static_cast<size_t>(i)].setSampleRate(sampleRate_);
        }
        svFilterL_.setSampleRate(sampleRate_);
        svFilterR_.setSampleRate(sampleRate_);
        lfo1_.setSampleRate(sampleRate_);
        lfo2_.setSampleRate(sampleRate_);
        squareLfo_.setSampleRate(sampleRate_);
        triangleLfo_.setSampleRate(sampleRate_);
        twoOscEcho_.setSampleRate(sampleRate_);
        arp_.setSampleRate(sampleRate_);
        vrc6_.setSampleRate(sampleRate_);
    }

    // --- Voice & MIDI Control ---
    [[nodiscard]] int getActiveDrumBank() const noexcept
    {
        int idx = dpcm_.getActiveSampleIndex();
        if (idx >= 32)
            return 0;
        return std::clamp(idx / 8, 0, 3);
    }

    int mapMidiNoteToDrumPad(int noteNumber) const noexcept
    {
        int semi = ((noteNumber % 12) + 12) % 12;
        int bankBase = getActiveDrumBank() * 8;
        // Semitones 0..7 (C..G) map to the 8 pads of the active Drum Bank (bankBase + 0..7).
        // Semitones 8..11 (G#..B) map to the 4 bonus percussion sounds from the next bank (VRC6 Kick, 93-Step Snare, Rimshot, Cowbell)!
        if (semi < 8)
            return bankBase + semi;
        int nextBankBase = ((getActiveDrumBank() + 1) & 3) * 8;
        return nextBankBase + (semi - 8);
    }

    [[nodiscard]] bool isPureDrumKitMode() const noexcept
    {
        return dpcmDrumPadMode_
            && p1Vol_ == 0
            && p2Vol_ == 0
            && triVol_ == 0
            && (!fds_.isEnabled() || fds_.getVolume() == 0)
            && (!vrc6_.isEnabled() || vrc6SawVol_ == 0);
    }

    /**
     * Triggers one of the 32 Drum & Percussion voices combining 1-Bit DPCM sample
     * playback with authentic 2A03 Triangle pitch-dive & LFSR Noise hardware transients.
     */
    void triggerHybridDrumPad(int padIndex, float velocity = 1.0f) noexcept
    {
        padIndex = std::clamp(padIndex, 0, 31);
        velocity = std::clamp(velocity, 0.05f, 1.0f);
        dpcm_.triggerPad(padIndex, velocity);

        // Choke Open Hi-Hat noise tail when Closed Hi-Hat (2) is triggered
        if (padIndex == 2 && lastTriggeredDrumPad_ == 3)
            drumNoiseEnv_ *= 0.15f;
        lastTriggeredDrumPad_ = padIndex;

        // Layer authentic 2A03 hardware drum transients (Dn-FamiTracker style) across all 32 voices
        switch (padIndex)
        {
            case 0: // 01. Punch Bass Drum
                drumTriFreq_ = 215.0f; drumTriTargetFreq_ = 47.0f; drumTriEnv_ = velocity;
                drumNoiseEnv_ = 0.45f * velocity; drumNoiseDecay_ = 0.9965f;
                noise_.setMode(0); noise_.setPeriodIndex(3);
                break;
            case 1: // 02. Mega Crisp Snare
                drumTriFreq_ = 190.0f; drumTriTargetFreq_ = 95.0f; drumTriEnv_ = 0.72f * velocity;
                drumNoiseEnv_ = velocity; drumNoiseDecay_ = 0.9990f;
                noise_.setMode(0); noise_.setPeriodIndex(2);
                break;
            case 2: // 03. Closed Hi-Hat
                drumNoiseEnv_ = 0.85f * velocity; drumNoiseDecay_ = 0.9976f;
                noise_.setMode(0); noise_.setPeriodIndex(0);
                break;
            case 3: // 04. Open Hi-Hat
                drumNoiseEnv_ = 0.90f * velocity; drumNoiseDecay_ = 0.99945f;
                noise_.setMode(0); noise_.setPeriodIndex(1);
                break;
            case 4: // 05. 8-Bit Hand Clap
                drumNoiseEnv_ = 0.95f * velocity; drumNoiseDecay_ = 0.9989f;
                noise_.setMode(0); noise_.setPeriodIndex(3);
                break;
            case 5: // 06. High Rack Tom
                drumTriFreq_ = 320.0f; drumTriTargetFreq_ = 92.0f; drumTriEnv_ = 0.95f * velocity;
                break;
            case 6: // 07. Low Floor Tom
                drumTriFreq_ = 210.0f; drumTriTargetFreq_ = 55.0f; drumTriEnv_ = 0.98f * velocity;
                break;
            case 7: // 08. Arcade Crash Cymbal
                drumNoiseEnv_ = 0.95f * velocity; drumNoiseDecay_ = 0.99965f;
                noise_.setMode(0); noise_.setPeriodIndex(2);
                break;
            case 8: // 09. VRC6 Overdriven Synth Kick
                drumTriFreq_ = 300.0f; drumTriTargetFreq_ = 42.0f; drumTriEnv_ = velocity;
                drumNoiseEnv_ = 0.55f * velocity; drumNoiseDecay_ = 0.9970f;
                noise_.setMode(1); noise_.setPeriodIndex(2);
                break;
            case 9: // 10. 93-Step Metallic Robo-Snare
                drumTriFreq_ = 200.0f; drumTriTargetFreq_ = 88.0f; drumTriEnv_ = 0.75f * velocity;
                drumNoiseEnv_ = 0.95f * velocity; drumNoiseDecay_ = 0.9989f;
                noise_.setMode(1); noise_.setPeriodIndex(4);
                break;
            case 10: // 11. Chiptune Rimshot
                drumTriFreq_ = 520.0f; drumTriTargetFreq_ = 240.0f; drumTriEnv_ = 0.85f * velocity;
                drumNoiseEnv_ = 0.6f * velocity; drumNoiseDecay_ = 0.9955f;
                noise_.setMode(1); noise_.setPeriodIndex(1);
                break;
            case 11: // 12. 8-Bit Arcade Cowbell
                drumTriFreq_ = 540.0f; drumTriTargetFreq_ = 540.0f; drumTriEnv_ = 0.65f * velocity;
                drumNoiseEnv_ = 0.35f * velocity; drumNoiseDecay_ = 0.9960f;
                noise_.setMode(1); noise_.setPeriodIndex(3);
                break;
            case 12: // 13. FDS 2C33 FM Simmons Tom
                drumTriFreq_ = 260.0f; drumTriTargetFreq_ = 72.0f; drumTriEnv_ = 0.90f * velocity;
                break;
            case 13: // 14. Gated Boss Battle Snare
                drumTriFreq_ = 210.0f; drumTriTargetFreq_ = 98.0f; drumTriEnv_ = 0.85f * velocity;
                drumNoiseEnv_ = velocity; drumNoiseDecay_ = 0.9993f;
                noise_.setMode(0); noise_.setPeriodIndex(3);
                break;
            case 14: // 15. Chiptune Shaker
                drumNoiseEnv_ = 0.80f * velocity; drumNoiseDecay_ = 0.9982f;
                noise_.setMode(0); noise_.setPeriodIndex(0);
                break;
            case 15: // 16. FDS Metallic Ride Bell
                drumNoiseEnv_ = 0.70f * velocity; drumNoiseDecay_ = 0.9992f;
                noise_.setMode(1); noise_.setPeriodIndex(0);
                break;
            case 20: // 21. Dramatic 1-Bit Timpani
                drumTriFreq_ = 148.0f; drumTriTargetFreq_ = 98.0f; drumTriEnv_ = 0.95f * velocity;
                break;
            case 21: // 22. 2A03 Deep Sub-Boom Kick
                drumTriFreq_ = 165.0f; drumTriTargetFreq_ = 38.0f; drumTriEnv_ = velocity;
                break;
            case 22: // 23. Slope-Overload Fuzz Snare
                drumNoiseEnv_ = 0.95f * velocity; drumNoiseDecay_ = 0.9991f;
                noise_.setMode(1); noise_.setPeriodIndex(5);
                break;
            case 29: // 30. Boss Explosion Rumble
                drumTriFreq_ = 110.0f; drumTriTargetFreq_ = 32.0f; drumTriEnv_ = 0.95f * velocity;
                drumNoiseEnv_ = velocity; drumNoiseDecay_ = 0.9996f;
                noise_.setMode(0); noise_.setPeriodIndex(12);
                break;
            default: // Samples 16..19, 23..28, 30..31: crisp transient accent
                drumNoiseEnv_ = 0.35f * velocity; drumNoiseDecay_ = 0.9975f;
                noise_.setMode(1); noise_.setPeriodIndex(4);
                break;
        }
    }

    struct CustomDrumParams
    {
        int designMode{ 0 }; // 0 = Easy, 1 = Flexible
        int templateId{ 1 };

        // Easy Macros
        float macroPunch{ 0.7f };
        float macroBody{ 0.5f };
        float macroSnappy{ 0.4f };
        float macroGrit{ 0.2f };

        // Flexible / Deep Controls: Tonal Body & Pitch Modulation
        int pitchCurve{ 0 }; // 0=ExponentialDrop, 1=DualStageDrop, 2=LaserLinearSweep, 3=PitchScoopRise, 4=FMChirpModulation
        float pitchTimeMs{ 60.0f };
        float fmRateHz{ 120.0f };
        float fmDepthHz{ 150.0f };

        float bodyStartPitchHz{ 215.0f };
        float bodyEndPitchHz{ 47.0f };
        float bodyDecayMs{ 120.0f };
        int bodyWaveform{ 0 }; // 0=2A03 Triangle, 1=Pure Sine, 2=VRC6 Saw Overdrive, 3=Pulse 25%
        float bodyLevel{ 0.95f };

        // Transient Click Layer
        int clickType{ 0 }; // 0=Off, 1=2A03 Impulse Spike, 2=Square Pop, 3=Noise Snap
        float clickLevel{ 0.4f };

        // Noise Layer
        int noiseMode{ 0 };    // 0=Mode 0 White, 1=Mode 1 Metallic 93-Step
        int noisePeriod{ 3 };  // 0..15 Tone rate
        float noiseDecayMs{ 80.0f };
        int noisePattern{ 0 }; // 0=Single Burst, 1=Multi-Flam Clap, 2=Gated Snare, 3=Low-Rumble Swell, 4=Glitch Stutter
        float noiseLevel{ 0.5f };

        // 1-Bit DPCM Hardware Crusher & Blend
        int dpcmDeltaStep{ 2 };
        int dpcmRateIndex{ 15 };
        float dpcmGrit{ 0.2f };
        float dpcmBlend{ 0.5f };
        int dpcmSampleVoice{ 0 };

        // MIDI DAW Integration
        int midiMode{ 1 }; // 0=Audition Button Only, 1=Trigger on MIDI Note 36 (C1 Kick) & 38 (D1 Snare), 2=Tuned Chromatic Synth
    };

    void setCustomDrumParams(const CustomDrumParams& p) noexcept { customDrum_ = p; }
    [[nodiscard]] const CustomDrumParams& getCustomDrumParams() const noexcept { return customDrum_; }

    void applyCustomDrumTemplate(int templateIdx)
    {
        customDrum_.templateId = templateIdx;
        switch (templateIdx)
        {
            case 1: // 01. Punch Kick (Dual-Stage Click Dive)
                customDrum_.pitchCurve = 1; // DualStageDrop
                customDrum_.pitchTimeMs = 45.0f;
                customDrum_.clickType = 1; // Impulse Spike
                customDrum_.clickLevel = 0.5f;
                customDrum_.bodyStartPitchHz = 240.0f; customDrum_.bodyEndPitchHz = 46.0f; customDrum_.bodyDecayMs = 130.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.98f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 3; customDrum_.noiseDecayMs = 35.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.40f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.25f;
                customDrum_.dpcmBlend = 0.5f; customDrum_.dpcmSampleVoice = 0;
                break;
            case 2: // 02. Mega Snare
                customDrum_.pitchCurve = 0; // ExponentialDrop
                customDrum_.pitchTimeMs = 30.0f;
                customDrum_.clickType = 2; // Square Pop
                customDrum_.clickLevel = 0.4f;
                customDrum_.bodyStartPitchHz = 190.0f; customDrum_.bodyEndPitchHz = 95.0f; customDrum_.bodyDecayMs = 90.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.75f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 2; customDrum_.noiseDecayMs = 180.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.85f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.15f;
                customDrum_.dpcmBlend = 0.5f; customDrum_.dpcmSampleVoice = 1;
                break;
            case 3: // 03. Closed Hi-Hat
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 10.0f;
                customDrum_.clickType = 0;
                customDrum_.clickLevel = 0.0f;
                customDrum_.bodyStartPitchHz = 40.0f; customDrum_.bodyEndPitchHz = 40.0f; customDrum_.bodyDecayMs = 10.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.0f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 0; customDrum_.noiseDecayMs = 35.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.85f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.1f;
                customDrum_.dpcmBlend = 0.6f; customDrum_.dpcmSampleVoice = 2;
                break;
            case 4: // 04. Open Hi-Hat
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 10.0f;
                customDrum_.clickType = 0;
                customDrum_.clickLevel = 0.0f;
                customDrum_.bodyStartPitchHz = 40.0f; customDrum_.bodyEndPitchHz = 40.0f; customDrum_.bodyDecayMs = 10.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.0f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 1; customDrum_.noiseDecayMs = 280.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.90f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.1f;
                customDrum_.dpcmBlend = 0.6f; customDrum_.dpcmSampleVoice = 3;
                break;
            case 5: // 05. 8-Bit Hand Clap
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 20.0f;
                customDrum_.clickType = 0;
                customDrum_.clickLevel = 0.0f;
                customDrum_.bodyStartPitchHz = 120.0f; customDrum_.bodyEndPitchHz = 60.0f; customDrum_.bodyDecayMs = 30.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.2f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 3; customDrum_.noiseDecayMs = 160.0f;
                customDrum_.noisePattern = 1; customDrum_.noiseLevel = 0.95f; // 3-Burst Multi-Flam
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.2f;
                customDrum_.dpcmBlend = 0.5f; customDrum_.dpcmSampleVoice = 4;
                break;
            case 6: // 06. High Rack Tom
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 50.0f;
                customDrum_.clickType = 1;
                customDrum_.clickLevel = 0.3f;
                customDrum_.bodyStartPitchHz = 330.0f; customDrum_.bodyEndPitchHz = 92.0f; customDrum_.bodyDecayMs = 150.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.95f;
                customDrum_.noiseMode = 1; customDrum_.noisePeriod = 4; customDrum_.noiseDecayMs = 25.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.25f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.1f;
                customDrum_.dpcmBlend = 0.4f; customDrum_.dpcmSampleVoice = 5;
                break;
            case 7: // 07. Low Floor Tom
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 70.0f;
                customDrum_.clickType = 1;
                customDrum_.clickLevel = 0.35f;
                customDrum_.bodyStartPitchHz = 210.0f; customDrum_.bodyEndPitchHz = 55.0f; customDrum_.bodyDecayMs = 220.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.98f;
                customDrum_.noiseMode = 1; customDrum_.noisePeriod = 4; customDrum_.noiseDecayMs = 30.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.25f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.1f;
                customDrum_.dpcmBlend = 0.4f; customDrum_.dpcmSampleVoice = 6;
                break;
            case 8: // 08. Arcade Crash Cymbal
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 10.0f;
                customDrum_.clickType = 0;
                customDrum_.clickLevel = 0.0f;
                customDrum_.bodyStartPitchHz = 50.0f; customDrum_.bodyEndPitchHz = 50.0f; customDrum_.bodyDecayMs = 10.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.0f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 2; customDrum_.noiseDecayMs = 650.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.95f;
                customDrum_.dpcmDeltaStep = 3; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.3f;
                customDrum_.dpcmBlend = 0.7f; customDrum_.dpcmSampleVoice = 7;
                break;
            case 9: // 09. VRC6 Overdrive Kick
                customDrum_.pitchCurve = 1; // DualStage
                customDrum_.pitchTimeMs = 45.0f;
                customDrum_.clickType = 2; // Square Pop
                customDrum_.clickLevel = 0.5f;
                customDrum_.bodyStartPitchHz = 320.0f; customDrum_.bodyEndPitchHz = 42.0f; customDrum_.bodyDecayMs = 160.0f;
                customDrum_.bodyWaveform = 2; customDrum_.bodyLevel = 0.98f; // VRC6 Saw Overdrive
                customDrum_.noiseMode = 1; customDrum_.noisePeriod = 2; customDrum_.noiseDecayMs = 40.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.55f;
                customDrum_.dpcmDeltaStep = 3; customDrum_.dpcmRateIndex = 14; customDrum_.dpcmGrit = 0.4f;
                customDrum_.dpcmBlend = 0.6f; customDrum_.dpcmSampleVoice = 8;
                break;
            case 10: // 10. Metallic Robo-Snare
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 30.0f;
                customDrum_.clickType = 3; // Noise Snap
                customDrum_.clickLevel = 0.4f;
                customDrum_.bodyStartPitchHz = 200.0f; customDrum_.bodyEndPitchHz = 88.0f; customDrum_.bodyDecayMs = 100.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.75f;
                customDrum_.noiseMode = 1; customDrum_.noisePeriod = 4; customDrum_.noiseDecayMs = 170.0f; // 93-step metallic
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.95f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.25f;
                customDrum_.dpcmBlend = 0.5f; customDrum_.dpcmSampleVoice = 9;
                break;
            case 11: // 11. Chiptune Rimshot
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 15.0f;
                customDrum_.clickType = 1;
                customDrum_.clickLevel = 0.6f;
                customDrum_.bodyStartPitchHz = 520.0f; customDrum_.bodyEndPitchHz = 240.0f; customDrum_.bodyDecayMs = 35.0f;
                customDrum_.bodyWaveform = 1; customDrum_.bodyLevel = 0.85f; // Saturated Sine click
                customDrum_.noiseMode = 1; customDrum_.noisePeriod = 1; customDrum_.noiseDecayMs = 25.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.60f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.15f;
                customDrum_.dpcmBlend = 0.4f; customDrum_.dpcmSampleVoice = 10;
                break;
            case 12: // 12. Arcade Cowbell
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 10.0f;
                customDrum_.clickType = 0;
                customDrum_.clickLevel = 0.0f;
                customDrum_.bodyStartPitchHz = 540.0f; customDrum_.bodyEndPitchHz = 540.0f; customDrum_.bodyDecayMs = 110.0f;
                customDrum_.bodyWaveform = 3; customDrum_.bodyLevel = 0.75f; // Dual tone / Pulse
                customDrum_.noiseMode = 1; customDrum_.noisePeriod = 3; customDrum_.noiseDecayMs = 30.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.35f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.1f;
                customDrum_.dpcmBlend = 0.5f; customDrum_.dpcmSampleVoice = 11;
                break;
            case 13: // 13. FDS FM Simmons Tom
                customDrum_.pitchCurve = 4; // FM Chirp Modulation
                customDrum_.pitchTimeMs = 70.0f;
                customDrum_.fmRateHz = 180.0f;
                customDrum_.fmDepthHz = 110.0f;
                customDrum_.clickType = 1;
                customDrum_.clickLevel = 0.3f;
                customDrum_.bodyStartPitchHz = 270.0f; customDrum_.bodyEndPitchHz = 78.0f; customDrum_.bodyDecayMs = 220.0f;
                customDrum_.bodyWaveform = 1; customDrum_.bodyLevel = 0.92f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 4; customDrum_.noiseDecayMs = 30.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.20f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.1f;
                customDrum_.dpcmBlend = 0.5f; customDrum_.dpcmSampleVoice = 12;
                break;
            case 14: // 14. Gated Boss Battle Snare
                customDrum_.pitchCurve = 0;
                customDrum_.pitchTimeMs = 35.0f;
                customDrum_.clickType = 2;
                customDrum_.clickLevel = 0.45f;
                customDrum_.bodyStartPitchHz = 210.0f; customDrum_.bodyEndPitchHz = 95.0f; customDrum_.bodyDecayMs = 110.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.80f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 3; customDrum_.noiseDecayMs = 260.0f;
                customDrum_.noisePattern = 2; customDrum_.noiseLevel = 0.95f; // Gated Plateau
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.2f;
                customDrum_.dpcmBlend = 0.5f; customDrum_.dpcmSampleVoice = 13;
                break;
            case 15: // 15. Laser Zapper FX
                customDrum_.pitchCurve = 2; // LaserLinearSweep
                customDrum_.pitchTimeMs = 80.0f;
                customDrum_.clickType = 0;
                customDrum_.clickLevel = 0.0f;
                customDrum_.bodyStartPitchHz = 1800.0f; customDrum_.bodyEndPitchHz = 75.0f; customDrum_.bodyDecayMs = 95.0f;
                customDrum_.bodyWaveform = 3; customDrum_.bodyLevel = 0.95f; // 25% Pulse
                customDrum_.noiseMode = 1; customDrum_.noisePeriod = 0; customDrum_.noiseDecayMs = 20.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.35f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.2f;
                customDrum_.dpcmBlend = 0.3f; customDrum_.dpcmSampleVoice = 26;
                break;
            case 16: // 16. Boss Defeat Cataclysm (2.6s Extended Low Rumble)
                customDrum_.pitchCurve = 1; // DualStage
                customDrum_.pitchTimeMs = 180.0f;
                customDrum_.clickType = 3; // Noise Snap
                customDrum_.clickLevel = 0.6f;
                customDrum_.bodyStartPitchHz = 110.0f; customDrum_.bodyEndPitchHz = 24.0f; customDrum_.bodyDecayMs = 1600.0f;
                customDrum_.bodyWaveform = 0; customDrum_.bodyLevel = 0.98f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 13; customDrum_.noiseDecayMs = 2400.0f;
                customDrum_.noisePattern = 3; customDrum_.noiseLevel = 0.98f; // LowRumbleSwell
                customDrum_.dpcmDeltaStep = 4; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.6f;
                customDrum_.dpcmBlend = 0.7f; customDrum_.dpcmSampleVoice = 21;
                break;
            case 17: // 17. Comic Spring Boing (Rising Pitch Scoop)
                customDrum_.pitchCurve = 3; // PitchScoopRise
                customDrum_.pitchTimeMs = 160.0f;
                customDrum_.clickType = 0;
                customDrum_.clickLevel = 0.0f;
                customDrum_.bodyStartPitchHz = 90.0f; customDrum_.bodyEndPitchHz = 460.0f; customDrum_.bodyDecayMs = 280.0f;
                customDrum_.bodyWaveform = 3; customDrum_.bodyLevel = 0.92f;
                customDrum_.noiseMode = 0; customDrum_.noisePeriod = 2; customDrum_.noiseDecayMs = 15.0f;
                customDrum_.noisePattern = 0; customDrum_.noiseLevel = 0.20f;
                customDrum_.dpcmDeltaStep = 2; customDrum_.dpcmRateIndex = 15; customDrum_.dpcmGrit = 0.1f;
                customDrum_.dpcmBlend = 0.3f; customDrum_.dpcmSampleVoice = 28;
                break;
            default:
                break;
        }
    }

    void triggerCustomDrum(float velocity = 1.0f, float noteFreqMult = 1.0f) noexcept
    {
        velocity = std::clamp(velocity, 0.05f, 1.0f);
        noteFreqMult = std::clamp(noteFreqMult, 0.1f, 10.0f);

        // Apply Easy Macros if in Easy Mode
        float startPitch = customDrum_.bodyStartPitchHz;
        float endPitch = customDrum_.bodyEndPitchHz;
        float bodyDecay = customDrum_.bodyDecayMs;
        float bodyLevel = customDrum_.bodyLevel;
        float noiseLvl = customDrum_.noiseLevel;
        float noiseDecay = customDrum_.noiseDecayMs;
        int deltaStep = customDrum_.dpcmDeltaStep;
        float dpcmGrit = customDrum_.dpcmGrit;

        if (customDrum_.designMode == 0) // Easy Mode
        {
            startPitch = 60.0f + customDrum_.macroPunch * 500.0f;
            endPitch = 30.0f + (1.0f - customDrum_.macroPunch) * 70.0f;
            bodyDecay = 40.0f + customDrum_.macroBody * 360.0f;
            bodyLevel = 0.95f;
            noiseLvl = customDrum_.macroSnappy;
            noiseDecay = 20.0f + customDrum_.macroSnappy * 280.0f;
            deltaStep = 1 + static_cast<int>(customDrum_.macroGrit * 5.0f);
            dpcmGrit = customDrum_.macroGrit;
        }

        // Tonal Body & Pitch State
        customDrumStartPitchFinal_ = startPitch * noteFreqMult;
        customDrumEndPitchFinal_ = endPitch * noteFreqMult;
        customDrumTriFreq_ = customDrumStartPitchFinal_;
        customDrumTriTargetFreq_ = customDrumEndPitchFinal_;

        float bDecaySec = std::max(0.005f, bodyDecay * 0.001f);
        customDrumBodyDecayCoeff_ = std::exp(-1.0f / (bDecaySec * static_cast<float>(sampleRate_)));
        customDrumBodyEnv_ = bodyLevel * velocity;
        customDrumTriPhase_ = 0.0f;

        // Transient Click Initialization
        customDrumClickCountdown_ = 0;
        customDrumClickVal_ = 0.0f;
        if (customDrum_.clickType > 0 && customDrum_.clickLevel > 0.005f)
        {
            if (customDrum_.clickType == 1) // 2A03 Impulse Spike (2 samples)
                customDrumClickCountdown_ = 2;
            else if (customDrum_.clickType == 2) // Square Pop (32 samples)
                customDrumClickCountdown_ = static_cast<int>(0.0005 * sampleRate_);
            else if (customDrum_.clickType == 3) // Noise Snap (48 samples)
                customDrumClickCountdown_ = static_cast<int>(0.0008 * sampleRate_);
        }

        // Noise
        noise_.setMode(customDrum_.noiseMode);
        noise_.setPeriodIndex(customDrum_.noisePeriod);
        float nDecaySec = std::max(0.005f, noiseDecay * 0.001f);
        customDrumNoiseDecayCoeff_ = std::exp(-1.0f / (nDecaySec * static_cast<float>(sampleRate_)));
        customDrumNoiseEnv_ = noiseLvl * velocity;
        customDrumNoiseTimer_ = 0;
        customDrumTimerSamples_ = 0;

        // 1-Bit DPCM Layer
        if (customDrum_.dpcmBlend > 0.01f)
        {
            dpcm_.setDeltaStep(deltaStep);
            dpcm_.setRateIndex(customDrum_.dpcmRateIndex);
            dpcm_.setVelToSlew(dpcmGrit);
            dpcm_.triggerPad(customDrum_.dpcmSampleVoice, velocity * customDrum_.dpcmBlend);
        }
    }

    void noteOn(int noteNumber, float velocity) noexcept
    {
        noteOn(1, noteNumber, velocity);
    }

    void noteOn(int midiChannel, int noteNumber, float velocity) noexcept
    {
        velocity = std::clamp(velocity, 0.0f, 1.0f);
        if (velocity <= 0.0f)
        {
            noteOff(midiChannel, noteNumber);
            return;
        }

        // Strict 5-Voice Multi-Timbral NES Sound Module Mode (MIDI Ch 1..5)
        if (playMode_ == PlayMode::Nes5VoiceModule)
        {
            handle5VoiceModuleNoteOn(midiChannel, noteNumber, velocity);
            return;
        }

        // 0. Custom Drum Designer Direct MIDI Integration
        if (customDrum_.midiMode == 1) // Note 36 (C1 Kick) & Note 38 (D1 Snare)
        {
            if (noteNumber == 36 || noteNumber == 38)
            {
                triggerCustomDrum(velocity, 1.0f);
                return;
            }
        }
        else if (customDrum_.midiMode == 2) // Tuned Chromatic Synth across keyboard
        {
            // Note 60 (C4) is unity tuning (1.0x). Note 36 (C1) = 0.25x for fat 808 sub bass!
            float noteRatio = std::pow(2.0f, static_cast<float>(noteNumber - 60) / 12.0f);
            triggerCustomDrum(velocity, noteRatio);
            return;
        }

        // 1A. Pure Drum Kit Mode: EVERY octave on the keyboard (C..B) plays the 8 Drum Pads!
        if (isPureDrumKitMode())
        {
            int pad = mapMidiNoteToDrumPad(noteNumber);
            triggerHybridDrumPad(pad, velocity);

            auto it = std::find(heldNotes_.begin(), heldNotes_.end(), noteNumber);
            if (it == heldNotes_.end())
                heldNotes_.push_back(noteNumber);

            // When Arpeggiator is enabled on a Drum Kit preset, holding a key runs the 16th-note 8-Bit Beat!
            if (arp_.isEnabled())
            {
                if (!keyHeldDrumBeat_)
                {
                    drumBeatPhase_ = 0.0f;
                    drumBeatStep_ = 1;
                }
                keyHeldDrumBeat_ = true;
            }
            return;
        }

        // 1B. Split Keyboard Drum Mode (when melodic oscillators are active):
        // Notes below C2 (noteNumber < 36, e.g. C1..B1) trigger the 8 Drum Pads exclusively without droning synth notes!
        if (dpcmDrumPadMode_ && noteNumber < 36)
        {
            int pad = mapMidiNoteToDrumPad(noteNumber);
            triggerHybridDrumPad(pad, velocity);
            return;
        }

        // Track held notes stack (most recent at back)
        auto it = std::find(heldNotes_.begin(), heldNotes_.end(), noteNumber);
        if (it != heldNotes_.end())
            heldNotes_.erase(it);
        heldNotes_.push_back(noteNumber);

        // If this note was sustained by pedal, remove it since it's actively held
        auto sit = std::find(sustainedNotes_.begin(), sustainedNotes_.end(), noteNumber);
        if (sit != sustainedNotes_.end())
            sustainedNotes_.erase(sit);

        activeKeyCount_ = static_cast<int>(heldNotes_.size());

        arp_.setHeldNotes(heldNotes_);
        arp_.trigger();

        if (dpcmChromatic_)
        {
            dpcm_.triggerNote(noteNumber, velocity);
        }

        // 2. Chiptune embellishments, Dual NES LFOs, & 2-Oscillator Echo
        embellishments_.noteOn(noteNumber, velocity);
        squareLfo_.triggerNote();
        triangleLfo_.triggerNote();
        if (twoOscEcho_.isEnabled())
            twoOscEcho_.pushNoteOn(noteNumber, velocity, static_cast<int>(pulse1DutyMode_));

        // 3. FDS 2C33 Note Tracking
        if (fds_.isEnabled() && !nesHardwareMode_)
        {
            fdsMidiNote_ = noteNumber;
            fds_.setFrequency(midiToFreq(static_cast<float>(noteNumber) + pitchBendSemitones_));
        }

        const PlayMode effPlayMode = nesHardwareMode_ ? PlayMode::ClassicAPU : playMode_;

        if (arp_.isEnabled())
        {
            // Dedicated Arpeggiator Voice Routing:
            // Voice 0 drives the arpeggiated stream (with pulse 2 unison/detune if enabled).
            auto& v = voices_[0];
            bool wasActive = v.active;
            v.active = true;
            v.midiNote = heldNotes_.front(); // Lowest held note acts as root anchor
            v.velocity = velocity;
            v.targetFreq = midiToFreq(static_cast<float>(v.midiNote));
            if (!wasActive || glideTime_ <= 0.001f)
                v.currentFreq = v.targetFreq;

            updateVoiceFrequencies(v);

            if (!wasActive || v.ampEnv.getState() == ADSREnvelope::State::Release)
            {
                if (p1Vol_ > 0) v.pulse1.triggerEnvelope();
                if (p2Vol_ > 0) v.pulse2.triggerEnvelope();
                if (triVol_ > 0)
                {
                    v.triangle.triggerNote();
                    if (triKickAttack_ > 0.01f)
                        triKickEnv_ = 1.0f;
                }
                v.ampEnv.noteOn();
            }

            if (noiseVol_ > 0)
                noise_.gate(true);
        }
        else if (effPlayMode == PlayMode::ClassicAPU)
        {
            // Mono APU routing with true Legato & Last-Note Priority Stack
            auto& v = voices_[0];
            bool wasActive = v.active;
            v.active = true;
            v.midiNote = noteNumber;
            v.velocity = velocity;
            v.targetFreq = midiToFreq(static_cast<float>(noteNumber));

            // CRITICAL FIX: True legato ONLY when ANOTHER note is currently held down!
            bool isLegato = (heldNotes_.size() > 1) && wasActive && (v.ampEnv.getState() != ADSREnvelope::State::Release);

            if (!isLegato)
            {
                v.currentFreq = v.targetFreq;
                updateVoiceFrequencies(v);
                if (triVol_ > 0)
                {
                    v.triangle.setFrequency(v.currentFreq);
                    v.triangle.triggerNote();
                    if (triKickAttack_ > 0.01f)
                        triKickEnv_ = 1.0f;
                }
                if (p1Vol_ > 0) v.pulse1.triggerEnvelope();
                if (p2Vol_ > 0) v.pulse2.triggerEnvelope();
                v.ampEnv.noteOn();
            }
            else
            {
                // Legato transition: smoothly glide without retriggering envelope
                if (glideTime_ <= 0.001f)
                {
                    v.currentFreq = v.targetFreq;
                    if (p1Vol_ > 0) v.pulse1.triggerEnvelope();
                    if (p2Vol_ > 0) v.pulse2.triggerEnvelope();
                    if (triVol_ > 0) v.triangle.triggerNote();
                }
                updateVoiceFrequencies(v);
                if (v.ampEnv.getState() == ADSREnvelope::State::Release)
                    v.ampEnv.noteOn();
            }

            if (noiseVol_ > 0)
                noise_.gate(true);
        }
        else
        {
            // Polyphonic / Unison allocator
            int voiceIndex = findFreeVoice(noteNumber);
            auto& v = voices_[voiceIndex];
            v.active = true;
            v.midiNote = noteNumber;
            v.velocity = velocity;
            v.noteAge = 0;
            v.targetFreq = midiToFreq(static_cast<float>(noteNumber));
            if (glideTime_ <= 0.001f)
                v.currentFreq = v.targetFreq;

            updateVoiceFrequencies(v);

            v.pulse1.triggerEnvelope();
            v.pulse2.triggerEnvelope();
            v.triangle.triggerNote();
            if (triVol_ > 0 && triKickAttack_ > 0.01f)
                triKickEnv_ = 1.0f;
            v.ampEnv.noteOn();

            if (noiseVol_ > 0)
                noise_.gate(true);
        }
    }

    void noteOff(int noteNumber) noexcept
    {
        noteOff(1, noteNumber);
    }

    void noteOff(int midiChannel, int noteNumber) noexcept
    {
        if (playMode_ == PlayMode::Nes5VoiceModule)
        {
            handle5VoiceModuleNoteOff(midiChannel, noteNumber);
            return;
        }

        if (customDrum_.midiMode == 2 || (customDrum_.midiMode == 1 && (noteNumber == 36 || noteNumber == 38)))
            return;

        if (isPureDrumKitMode())
        {
            auto it = std::find(heldNotes_.begin(), heldNotes_.end(), noteNumber);
            if (it != heldNotes_.end())
                heldNotes_.erase(it);
            if (heldNotes_.empty() && keyHeldDrumBeat_)
            {
                keyHeldDrumBeat_ = false;
                dpcm_.setDemoBeatEnabled(false);
            }
            return;
        }

        if (dpcmDrumPadMode_ && noteNumber < 36)
            return;

        auto it = std::find(heldNotes_.begin(), heldNotes_.end(), noteNumber);
        if (it != heldNotes_.end())
            heldNotes_.erase(it);

        activeKeyCount_ = static_cast<int>(heldNotes_.size());
        arp_.setHeldNotes(heldNotes_);

        // Sustain pedal holds notes sounding until pedal is released
        if (sustainPedal_)
        {
            if (std::find(sustainedNotes_.begin(), sustainedNotes_.end(), noteNumber) == sustainedNotes_.end())
                sustainedNotes_.push_back(noteNumber);
            return;
        }

        releaseNote(noteNumber);
    }

    void releaseNote(int noteNumber) noexcept
    {
        if (twoOscEcho_.isEnabled())
            twoOscEcho_.pushNoteOff(noteNumber);

        const PlayMode effPlayMode = nesHardwareMode_ ? PlayMode::ClassicAPU : playMode_;

        if (arp_.isEnabled())
        {
            if (heldNotes_.empty() && sustainedNotes_.empty())
            {
                voices_[0].ampEnv.noteOff();
                if (!useAdsrEnv_ || nesHardwareMode_)
                {
                    if (!useAdsrEnv_)
                    {
                        voices_[0].active = false;
                        voices_[0].pulse1.setVolume(0);
                        voices_[0].pulse2.setVolume(0);
                    }
                    voices_[0].triangle.setEnabled(false);
                }
                noise_.gate(false);
                embellishments_.noteOff();
                if (fdsMidiNote_ == noteNumber)
                    fdsMidiNote_ = -1;
            }
            else if (!heldNotes_.empty())
            {
                // Continue arpeggiating remaining held notes
                voices_[0].midiNote = heldNotes_.front();
                voices_[0].targetFreq = midiToFreq(static_cast<float>(voices_[0].midiNote));
                if (glideTime_ <= 0.001f)
                    voices_[0].currentFreq = voices_[0].targetFreq;
                updateVoiceFrequencies(voices_[0]);
            }
        }
        else if (effPlayMode == PlayMode::ClassicAPU)
        {
            if (heldNotes_.empty() && sustainedNotes_.empty())
            {
                // All notes released
                voices_[0].ampEnv.noteOff();
                if (!useAdsrEnv_ || nesHardwareMode_)
                {
                    if (!useAdsrEnv_)
                    {
                        voices_[0].active = false;
                        voices_[0].pulse1.setVolume(0);
                        voices_[0].pulse2.setVolume(0);
                    }
                    voices_[0].triangle.setEnabled(false);
                }
                noise_.gate(false);
                embellishments_.noteOff();
                if (fdsMidiNote_ == noteNumber)
                    fdsMidiNote_ = -1;
            }
            else if (!heldNotes_.empty())
            {
                // Fall back to most recently pressed held note (Last Note Priority)!
                int fallbackNote = heldNotes_.back();
                auto& v = voices_[0];
                v.midiNote = fallbackNote;
                v.targetFreq = midiToFreq(static_cast<float>(fallbackNote));
                if (glideTime_ <= 0.001f)
                    v.currentFreq = v.targetFreq;
                updateVoiceFrequencies(v);
                if (triVol_ > 0)
                    v.triangle.setEnabled(true);
                if (v.ampEnv.getState() == ADSREnvelope::State::Release)
                    v.ampEnv.noteOn();
            }
        }
        else
        {
            // Polyphonic voice release
            for (auto& v : voices_)
            {
                if (v.active && v.midiNote == noteNumber)
                {
                    v.ampEnv.noteOff();
                    if (!useAdsrEnv_)
                    {
                        v.active = false;
                        v.pulse1.setVolume(0);
                        v.pulse2.setVolume(0);
                        v.triangle.setEnabled(false);
                    }
                }
            }

            if (heldNotes_.empty() && sustainedNotes_.empty())
            {
                noise_.gate(false);
                embellishments_.noteOff();
                if (fdsMidiNote_ == noteNumber)
                    fdsMidiNote_ = -1;
            }
        }
    }

    void setSustainPedal(bool down) noexcept
    {
        setSustainPedal(1, down);
    }

    void setSustainPedal(int midiChannel, bool down) noexcept
    {
        if (playMode_ == PlayMode::Nes5VoiceModule)
        {
            if (midiChannel >= 1 && midiChannel <= kNumNesVoices)
            {
                auto& mc = monoCh_[static_cast<size_t>(midiChannel - 1)];
                mc.sustainPedal = down;
                if (!down)
                {
                    auto toRelease = mc.sustainedNotes;
                    mc.sustainedNotes.clear();
                    for (int n : toRelease)
                    {
                        if (std::find(mc.heldNotes.begin(), mc.heldNotes.end(), n) == mc.heldNotes.end())
                            release5VoiceChannelNote(midiChannel - 1, n);
                    }
                }
            }
            return;
        }

        sustainPedal_ = down;
        if (!sustainPedal_)
        {
            for (int note : sustainedNotes_)
            {
                if (std::find(heldNotes_.begin(), heldNotes_.end(), note) == heldNotes_.end())
                {
                    releaseNote(note);
                }
            }
            sustainedNotes_.clear();
        }
    }

    void allNotesOff() noexcept
    {
        heldNotes_.clear();
        sustainedNotes_.clear();
        activeKeyCount_ = 0;
        sustainPedal_ = false;
        for (auto& v : voices_)
        {
            v.ampEnv.noteOff();
            if (!useAdsrEnv_)
            {
                v.active = false;
                v.pulse1.setVolume(0);
                v.pulse2.setVolume(0);
                v.triangle.setEnabled(false);
            }
        }
        for (auto& mc : monoCh_)
            mc.reset();
        nesTriOsc_.setEnabled(false);
        echoP2Env_.reset();
        twoOscEcho_.reset();
        noise_.gate(false);
        embellishments_.noteOff();
        fdsMidiNote_ = -1;
    }

    void setPitchBend(float semitones) noexcept
    {
        setPitchBend(1, semitones);
    }

    void setPitchBend(int midiChannel, float semitones) noexcept
    {
        if (playMode_ == PlayMode::Nes5VoiceModule)
        {
            if (midiChannel >= 1 && midiChannel <= kNumNesVoices)
                monoCh_[static_cast<size_t>(midiChannel - 1)].pitchBendSemis = semitones;
            return;
        }

        pitchBendSemitones_ = semitones;
        for (auto& v : voices_)
        {
            if (v.active)
                updateVoiceFrequencies(v);
        }
    }

    // --- Parameter Setters ---
    void setPlayMode(PlayMode mode) noexcept
    {
        if (playMode_ != mode)
        {
            allNotesOff();
            playMode_ = mode;
        }
    }
    [[nodiscard]] PlayMode getPlayMode() const noexcept { return playMode_; }

    void setNesHardwareMode(bool enabled) noexcept
    {
        if (nesHardwareMode_ != enabled)
        {
            nesHardwareMode_ = enabled;
            if (nesHardwareMode_ && playMode_ != PlayMode::Nes5VoiceModule)
            {
                for (size_t i = 1; i < voices_.size(); ++i)
                    voices_[i].reset();
            }
        }
        for (auto& v : voices_)
        {
            v.pulse1.setQuantizeToHardwareTimer(enabled);
            v.pulse2.setQuantizeToHardwareTimer(enabled);
            v.triangle.setQuantizeToHardwareTimer(enabled);
            if (enabled)
                v.triangle.setSteppedDacMode(true);
        }
        nesP1Osc_.setQuantizeToHardwareTimer(enabled);
        nesP2Osc_.setQuantizeToHardwareTimer(enabled);
        nesTriOsc_.setQuantizeToHardwareTimer(enabled);
        echoP2Osc_.setQuantizeToHardwareTimer(enabled);
        if (enabled)
            nesTriOsc_.setSteppedDacMode(true);
        else
        {
            for (auto& v : voices_)
                v.triangle.setSteppedDacMode(authenticDac_);
            nesTriOsc_.setSteppedDacMode(authenticDac_);
        }
    }
    [[nodiscard]] bool isNesHardwareMode() const noexcept { return nesHardwareMode_; }

    void setNesRegionPAL(bool isPal) noexcept
    {
        nesRegionPal_ = isPal;
        for (auto& v : voices_)
        {
            v.pulse1.setRegionPAL(isPal);
            v.pulse2.setRegionPAL(isPal);
            v.triangle.setRegionPAL(isPal);
        }
        nesP1Osc_.setRegionPAL(isPal);
        nesP2Osc_.setRegionPAL(isPal);
        nesTriOsc_.setRegionPAL(isPal);
        echoP2Osc_.setRegionPAL(isPal);
        noise_.setRegionPAL(isPal);
        dpcm_.setRegionPAL(isPal);
    }
    [[nodiscard]] bool isNesRegionPAL() const noexcept { return nesRegionPal_; }

    void setHardwareEnvelopeMode(bool enabled, int decayPeriod = 6, bool loop = false) noexcept
    {
        hwEnvMode_ = enabled;
        hwEnvPeriod_ = std::clamp(decayPeriod, 0, 15);
        hwEnvLoop_ = loop;
        for (auto& v : voices_)
        {
            v.pulse1.setHardwareDecayMode(enabled, loop, hwEnvPeriod_);
            v.pulse2.setHardwareDecayMode(enabled, loop, hwEnvPeriod_);
        }
        nesP1Osc_.setHardwareDecayMode(enabled, loop, hwEnvPeriod_);
        nesP2Osc_.setHardwareDecayMode(enabled, loop, hwEnvPeriod_);
        echoP2Osc_.setHardwareDecayMode(enabled, loop, hwEnvPeriod_);
        noise_.setHardwareDecayMode(enabled, loop, hwEnvPeriod_);
    }

    void setPulse1Sweep(bool enabled, int period, int shift, bool negate) noexcept
    {
        for (auto& v : voices_)
            v.pulse1.setSweepParameters(enabled, period, shift, negate);
        nesP1Osc_.setSweepParameters(enabled, period, shift, negate);
    }

    void setPulse2Sweep(bool enabled, int period, int shift, bool negate) noexcept
    {
        for (auto& v : voices_)
            v.pulse2.setSweepParameters(enabled, period, shift, negate);
        nesP2Osc_.setSweepParameters(enabled, period, shift, negate);
    }

    void setTriangleKickAttack(float amount) noexcept
    {
        triKickAttack_ = std::clamp(amount, 0.0f, 1.0f);
    }

    void setSquareLfoParameters(int wave, int syncMode, float rateHz, float pitchDepthCents,
                                float dutyDepth, float delayMs, int squareTarget, double hostBpm) noexcept
    {
        squareLfo_.setParameters(
            static_cast<NesChannelLFO::Waveform>(std::clamp(wave, 0, 5)),
            static_cast<NesChannelLFO::SyncMode>(std::clamp(syncMode, 0, 10)),
            rateHz, pitchDepthCents, dutyDepth, delayMs, hostBpm,
            nesHardwareMode_, nesRegionPal_);
        squareLfo_.setSquareTarget(static_cast<NesChannelLFO::SquareTarget>(std::clamp(squareTarget, 0, 3)));
    }

    void setTriangleLfoParameters(int wave, int syncMode, float rateHz,
                                  float pitchDepthCents, float delayMs, double hostBpm) noexcept
    {
        triangleLfo_.setParameters(
            static_cast<NesChannelLFO::Waveform>(std::clamp(wave, 0, 5)),
            static_cast<NesChannelLFO::SyncMode>(std::clamp(syncMode, 0, 10)),
            rateHz, pitchDepthCents, 0.0f, delayMs, hostBpm,
            nesHardwareMode_, nesRegionPal_);
    }

    void setTwoOscEchoParameters(bool enabled, int syncMode, int noteDiv, float delayMs,
                                 double hostBpm, float echoVol, int repeats, int echoDuty,
                                 int pitchSemis, float detuneCents) noexcept
    {
        twoOscEchoConfigured_ = true;
        twoOscEcho_.setParameters(
            enabled,
            static_cast<TwoOscEchoEngine::SyncMode>(std::clamp(syncMode, 0, 1)),
            static_cast<TwoOscEchoEngine::NoteDivision>(std::clamp(noteDiv, 0, 10)),
            delayMs, hostBpm, echoVol, repeats,
            static_cast<TwoOscEchoEngine::EchoDutySelect>(std::clamp(echoDuty, 0, 4)),
            pitchSemis, detuneCents,
            nesHardwareMode_, nesRegionPal_);
    }

    [[nodiscard]] TwoOscEchoEngine& getTwoOscEcho() noexcept { return twoOscEcho_; }
    [[nodiscard]] const TwoOscEchoEngine& getTwoOscEcho() const noexcept { return twoOscEcho_; }

    // Per-Voice Mute, Solo & Live Console Strip Telemetry
    void setVoiceMuted(int voiceIdx, bool muted) noexcept
    {
        if (voiceIdx >= 0 && voiceIdx < kNumNesVoices)
            voiceMuted_[static_cast<size_t>(voiceIdx)].store(muted, std::memory_order_relaxed);
    }
    [[nodiscard]] bool isVoiceMuted(int voiceIdx) const noexcept
    {
        if (voiceIdx >= 0 && voiceIdx < kNumNesVoices)
            return voiceMuted_[static_cast<size_t>(voiceIdx)].load(std::memory_order_relaxed);
        return false;
    }

    void setVoiceSoloed(int voiceIdx, bool soloed) noexcept
    {
        if (voiceIdx >= 0 && voiceIdx < kNumNesVoices)
            voiceSoloed_[static_cast<size_t>(voiceIdx)].store(soloed, std::memory_order_relaxed);
    }
    [[nodiscard]] bool isVoiceSoloed(int voiceIdx) const noexcept
    {
        if (voiceIdx >= 0 && voiceIdx < kNumNesVoices)
            return voiceSoloed_[static_cast<size_t>(voiceIdx)].load(std::memory_order_relaxed);
        return false;
    }

    [[nodiscard]] float getVoiceMeterLevel4Bit(int voiceIdx) const noexcept
    {
        if (voiceIdx >= 0 && voiceIdx < kNumNesVoices)
            return voiceLevel4Bit_[static_cast<size_t>(voiceIdx)].load(std::memory_order_relaxed);
        return 0.0f;
    }

    [[nodiscard]] bool isVoiceRoutedToAux(int voiceIdx) const noexcept
    {
        if (voiceIdx >= 0 && voiceIdx < kNumNesVoices)
            return voiceAuxActive_[static_cast<size_t>(voiceIdx)].load(std::memory_order_relaxed);
        return false;
    }

    void setAuthenticDAC(bool authentic) noexcept
    {
        authenticDac_ = authentic;
        const bool effStepped = nesHardwareMode_ ? true : authentic;
        for (auto& v : voices_)
            v.triangle.setSteppedDacMode(effStepped);
        nesTriOsc_.setSteppedDacMode(effStepped);
        fds_.setSteppedDac(effStepped);
    }
    
    // Analog Motherboard Filter
    void setAnalogFilterEnabled(bool enabled) noexcept
    {
        analogFilterEnabled_ = enabled;
        analogFilterL_.setEnabled(enabled);
        analogFilterR_.setEnabled(enabled);
        for (int i = 0; i < kNumNesVoices; ++i)
        {
            auxAnalogL_[static_cast<size_t>(i)].setEnabled(enabled);
            auxAnalogR_[static_cast<size_t>(i)].setEnabled(enabled);
        }
    }
    void setFilterTone(float tone) noexcept
    {
        filterTone_ = tone;
        analogFilterL_.setToneShaping(tone);
        analogFilterR_.setToneShaping(tone);
        for (int i = 0; i < kNumNesVoices; ++i)
        {
            auxAnalogL_[static_cast<size_t>(i)].setToneShaping(tone);
            auxAnalogR_[static_cast<size_t>(i)].setToneShaping(tone);
        }
    }

    // Modern Resonant SVF
    void setSvFilterParameters(int mode, float cutoffHz, float resonance) noexcept
    {
        auto svfMode = static_cast<StateVariableFilter::Mode>(std::clamp(mode, 0, 4));
        svFilterL_.setParameters(svfMode, cutoffHz, resonance);
        svFilterR_.setParameters(svfMode, cutoffHz, resonance);
    }

    // ADSR Envelope
    void setAdsrParameters(bool enabled, float attackMs, float decayMs, float sustain, float releaseMs) noexcept
    {
        useAdsrEnv_ = enabled;
        for (auto& v : voices_)
            v.ampEnv.setParameters(attackMs, decayMs, sustain, releaseMs);
        for (auto& mc : monoCh_)
            mc.ampEnv.setParameters(attackMs, decayMs, sustain, releaseMs);
        echoP2Env_.setParameters(attackMs, decayMs, sustain, releaseMs);
    }

    // Modulation LFOs
    void setLfo1(float rateHz, float vibratoDepthCents, float pwmDepth) noexcept
    {
        lfo1_.setFrequency(rateHz);
        lfo1VibratoCents_ = vibratoDepthCents;
        lfo1PwmDepth_ = pwmDepth;
    }

    void setGlideTime(float glideMs) noexcept
    {
        glideTime_ = std::max(0.0f, glideMs) * 0.001f;
    }

    // DPCM Sampler
    void setDPCMParameters(int sampleIndex, bool chromatic, int deltaStep, int rateIndex, bool loop, bool reverse, int volume)
    {
        dpcm_.selectBuiltinSample(sampleIndex);
        dpcmChromatic_ = chromatic;
        dpcm_.setChromaticTracking(chromatic);
        dpcm_.setDeltaStep(deltaStep);
        dpcm_.setRateIndex(rateIndex);
        dpcm_.setLoop(loop);
        dpcm_.setReverse(reverse);
        dpcm_.setVolume(volume);
    }

    void setDpcmDrumPadMode(bool enabled) noexcept { dpcmDrumPadMode_ = enabled; }
    void setDpcmVelToSlew(float amount) noexcept { dpcm_.setVelToSlew(amount); }
    void setThroughDPCMEnabled(bool enabled) noexcept
    {
        throughDpcm_ = enabled;
        dpcm_.setThroughDPCMEnabled(enabled);
    }

    // Chiptune Embellishments Setters
    void setScoopParameters(float scoopSemitones, float scoopTimeMs) noexcept
    {
        embellishments_.setScoopParameters(scoopSemitones, scoopTimeMs);
    }
    void setDelayedVibrato(float delayMs, float rampMs, float targetCents, float rateHz) noexcept
    {
        embellishments_.setDelayedVibrato(delayMs, rampMs, targetCents, rateHz);
    }
    void setDutyMorph(bool enabled, int attackDuty, int sustainDuty, int holdFrames) noexcept
    {
        embellishments_.setDutyMorph(enabled, attackDuty, sustainDuty, holdFrames);
    }
    void setPseudoEcho(bool enabled, int delayFrames, float echoVol, int echoDuty) noexcept
    {
        embellishments_.setPseudoEcho(enabled, delayFrames, echoVol, echoDuty);
        if (!twoOscEchoConfigured_)
        {
            const float frameHz = nesRegionPal_ ? 50.0070f : 60.0988f;
            const float ms = std::clamp(static_cast<float>(delayFrames) * (1000.0f / frameHz), 10.0f, 1000.0f);
            const int mappedDuty = std::clamp(echoDuty + 1, 1, 4);
            twoOscEcho_.setParameters(
                enabled,
                TwoOscEchoEngine::SyncMode::TimeMs,
                TwoOscEchoEngine::NoteDivision::Div_1_16,
                ms, hostBpm_, echoVol, 1,
                static_cast<TwoOscEchoEngine::EchoDutySelect>(mappedDuty),
                0, 2.0f, nesHardwareMode_, nesRegionPal_);
        }
    }

    // FDS 2C33 Wavetable Setters
    void setFDSEnabled(bool enabled) noexcept { fds_.setEnabled(enabled); }
    void setFDSVolume(int vol) noexcept { fds_.setVolume(vol); }
    void setFDSPresetWave(int waveIndex) { fds_.setPresetWave(waveIndex); }
    void setFDSPresetMod(int modIndex) { fds_.setPresetMod(modIndex); }
    void setFDSModulation(float speedHz, float depth) noexcept { fds_.setModulation(speedHz, depth); }
    void setFDSSteppedDAC(bool stepped) noexcept { fds_.setSteppedDac(stepped); }

    FDSChannel& getFDS() noexcept { return fds_; }
    ChiptuneEmbellishments& getEmbellishments() noexcept { return embellishments_; }

    void setPulse1Duty(int dutyIndex) noexcept
    {
        pulse1DutyMode_ = static_cast<PulseChannel::DutyMode>(std::clamp(dutyIndex, 0, 4));
        for (auto& v : voices_)
            v.pulse1.setDutyMode(pulse1DutyMode_);
        nesP1Osc_.setDutyMode(pulse1DutyMode_);
    }

    void setPulse2Duty(int dutyIndex) noexcept
    {
        pulse2DutyMode_ = static_cast<PulseChannel::DutyMode>(std::clamp(dutyIndex, 0, 4));
        for (auto& v : voices_)
            v.pulse2.setDutyMode(pulse2DutyMode_);
        nesP2Osc_.setDutyMode(pulse2DutyMode_);
    }

    void setPulseContinuousPWM(float pwm) noexcept
    {
        continuousPWM_ = pwm;
        for (auto& v : voices_)
        {
            v.pulse1.setContinuousDuty(continuousPWM_);
            v.pulse2.setContinuousDuty(continuousPWM_);
        }
        nesP1Osc_.setContinuousDuty(continuousPWM_);
        nesP2Osc_.setContinuousDuty(continuousPWM_);
        echoP2Osc_.setContinuousDuty(continuousPWM_);
    }

    void setUnisonDetune(float cents) noexcept { unisonDetuneCents_ = cents; }
    void setStereoSpread(float spread) noexcept { stereoSpread_ = std::clamp(spread, 0.0f, 1.0f); }

    void setNoiseMode(int mode) noexcept
    {
        noiseModeParam_ = (mode != 0) ? 1 : 0;
        noise_.setMode(noiseModeParam_);
    }
    void setNoisePeriod(int period) noexcept
    {
        noisePeriodParam_ = std::clamp(period, 0, 15);
        noise_.setPeriodIndex(noisePeriodParam_);
    }
    void setNoiseVolume(int vol) noexcept { noiseVol_ = std::clamp(vol, 0, 15); }
    void setTriangleVolume(int vol) noexcept { triVol_ = std::clamp(vol, 0, 15); }
    void setPulse1Volume(int vol) noexcept { p1Vol_ = std::clamp(vol, 0, 15); }
    void setPulse2Volume(int vol) noexcept { p2Vol_ = std::clamp(vol, 0, 15); }

    void setArpEnabled(bool enabled) noexcept { arp_.setEnabled(enabled); }
    void setArpRateMode(ArpeggiatorMacro::RateMode mode, double bpm = 120.0) noexcept
    {
        hostBpm_ = std::max(40.0, bpm);
        arp_.setRateMode(mode, bpm);
    }
    void setArpPattern(int patternIndex,
                       const std::vector<int>& pitches,
                       const std::vector<int>& duties = {},
                       const std::vector<int>& volumes = {})
    {
        arp_.setPattern(patternIndex, pitches, duties, volumes);
    }
    void setArpSequence(const std::vector<int>& steps) { arp_.setPitchSequence(steps); }

    void setVRC6Enabled(bool enabled) noexcept { vrc6_.setEnabled(enabled); }
    void setVRC6SawVolume(int vol) noexcept { vrc6SawVol_ = vol; }

    void loadDPCMFile(const float* pcm, int numSamples, float sr)
    {
        dpcm_.encodeAndLoadPCM(pcm, numSamples, sr);
        dpcm_.triggerNote();
    }

    DPCMChannel& getDPCM() noexcept { return dpcm_; }
    const DPCMChannel& getDPCM() const noexcept { return dpcm_; }
    NoiseChannel& getNoise() noexcept { return noise_; }
    const NoiseChannel& getNoise() const noexcept { return noise_; }
    ArpeggiatorMacro& getArp() noexcept { return arp_; }
    const ArpeggiatorMacro& getArp() const noexcept { return arp_; }

    /**
     * Multi-output master audio processing block.
     * Any voice whose dedicated Aux output bus (auxConnected[0..4]) is enabled in the DAW
     * is written to its Aux stem buffer and automatically removed from Main Out!
     */
    void processBlockMultiOut(const float* inL, const float* inR, const MultiOutBuffers& outs, int numSamples) noexcept
    {
        if (numSamples <= 0 || outs.mainL == nullptr || outs.mainR == nullptr)
            return;

        for (int v = 0; v < kNumNesVoices; ++v)
            voiceAuxActive_[static_cast<size_t>(v)].store(outs.auxConnected[static_cast<size_t>(v)], std::memory_order_relaxed);

        const bool effAuthenticDac = nesHardwareMode_ ? true : authenticDac_;
        const bool effAnalogFilter = nesHardwareMode_ ? true : analogFilterEnabled_;
        const bool effUseSvf       = !nesHardwareMode_;
        const bool effFds          = fds_.isEnabled() && !nesHardwareMode_ && (playMode_ != PlayMode::Nes5VoiceModule);
        const bool effVrc6         = vrc6_.isEnabled() && !nesHardwareMode_ && (playMode_ != PlayMode::Nes5VoiceModule);

        analogFilterL_.setEnabled(effAnalogFilter);
        analogFilterR_.setEnabled(effAnalogFilter);
        for (int v = 0; v < kNumNesVoices; ++v)
        {
            auxAnalogL_[static_cast<size_t>(v)].setEnabled(effAnalogFilter);
            auxAnalogR_[static_cast<size_t>(v)].setEnabled(effAnalogFilter);
        }

        const float glideCoeff = (glideTime_ > 0.001f)
            ? (1.0f - std::exp(-1.0f / (glideTime_ * static_cast<float>(sampleRate_))))
            : 1.0f;

        const float quarterFrameHz = nesRegionPal_ ? 200.028f : 240.395f;
        const float quarterFrameStep = quarterFrameHz / static_cast<float>(sampleRate_);

        const bool audP1  = isVoiceAudible(0);
        const bool audP2  = isVoiceAudible(1);
        const bool audTri = isVoiceAudible(2);
        const bool audNoi = isVoiceAudible(3);
        const bool audDmc = isVoiceAudible(4);

        std::array<float, kNumNesVoices> blockPeak4Bit{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };

        for (int i = 0; i < numSamples; ++i)
        {
            // 1. 2A03 / 2A07 Hardware Frame Sequencer (240Hz Quarter-Frame & 120Hz Half-Frame)
            apuQuarterFrameAccum_ += quarterFrameStep;
            if (apuQuarterFrameAccum_ >= 1.0f)
            {
                apuQuarterFrameAccum_ -= 1.0f;
                clockApuQuarterFrame();
                apuHalfFrameToggle_ = !apuHalfFrameToggle_;
                if (apuHalfFrameToggle_)
                    clockApuHalfFrame();
            }

            // 2. Arpeggiator & Tracker Embellishments
            arp_.processSample();
            int arpOffset = arp_.getCurrentPitchOffset();
            bool isRestStep = arp_.isEnabled() && (arp_.isCurrentStepRest() || arpOffset == ArpeggiatorMacro::kRestOffset);
            int arpDuty = arp_.getCurrentDuty();
            int arpVol = isRestStep ? 0 : arp_.getCurrentVolume();
            float arpVolMult = arp_.isEnabled() ? (static_cast<float>(arpVol) / 15.0f) : 1.0f;

            int legacyEchoNote = 60;
            float legacyEchoVel = 0.0f;
            bool legacyEchoTrig = false;
            embellishments_.processSample(legacyEchoNote, legacyEchoVel, legacyEchoTrig);
            float embellishmentPitch = embellishments_.getCurrentPitchOffsetSemitones();

            // 3. Legacy LFO1 + Dedicated Square & Triangle NES LFOs
            float lfo1Val = lfo1_.processSample();
            float vibratoRatio = (lfo1VibratoCents_ > 0.01f)
                ? std::pow(2.0f, (lfo1Val * lfo1VibratoCents_) / 1200.0f) : 1.0f;
            float dynamicPWM = std::clamp(continuousPWM_ + lfo1Val * lfo1PwmDepth_ * 0.45f, 0.02f, 0.98f);

            const float sqLfoVal = squareLfo_.processSample();
            float sqP1Val = 0.0f, sqP2Val = 0.0f;
            squareLfo_.routeSquareValues(sqLfoVal, sqP1Val, sqP2Val);
            const float p1LfoPitchMult = vibratoRatio * squareLfo_.computePitchRatio(sqP1Val);
            const float p2LfoPitchMult = vibratoRatio * squareLfo_.computePitchRatio(sqP2Val);

            const float triLfoVal = triangleLfo_.processSample();
            const float triLfoPitchMult = vibratoRatio * triangleLfo_.computePitchRatio(triLfoVal);

            // 4. 1-Channel Triangle Kick-into-Bass Transient
            float triKickHzOffset = 0.0f;
            if (triKickEnv_ > 0.001f)
            {
                triKickHzOffset = triKickEnv_ * triKickAttack_ * 230.0f;
                triKickEnv_ *= triKickDecayCoeff_;
                if (triKickEnv_ <= 0.001f)
                    triKickEnv_ = 0.0f;
            }

            // 5. Advance 2-Oscillator Echo Queue (Pulse 1 -> Pulse 2)
            const auto& echoState = twoOscEcho_.processSample();
            if (echoState.retriggered)
            {
                echoLatchedActive_ = true;
                echoLatchedNote_ = echoState.midiNote;
                echoLatchedGain_ = echoState.gain;
                echoLatchedDuty_ = echoState.dutyIndex;
                echoLatchedDetune_ = echoState.detuneCents;
                const float echoFreq = midiToFreq(static_cast<float>(echoLatchedNote_))
                                     * std::pow(2.0f, echoLatchedDetune_ / 1200.0f);
                echoP2Osc_.setFrequency(echoFreq);
                echoP2Osc_.triggerEnvelope();
                echoP2Env_.noteOn();
            }
            if (echoState.released)
            {
                echoP2Env_.noteOff();
                if (!useAdsrEnv_ || nesHardwareMode_)
                    echoLatchedActive_ = false;
            }

            float sumP1_L = 0.0f, sumP1_R = 0.0f;
            float sumP2_L = 0.0f, sumP2_R = 0.0f;
            float sumTri = 0.0f;
            float noiseSample = 0.0f;

            int activeVoiceCount = 0;
            float leadBaseFreq = 440.0f;
            float leadEnvGain = 0.0f;

            // =================================================================
            // PATH A: STRICT 5-VOICE MONOPHONIC NES SOUND MODULE (MIDI Ch 1-5)
            // =================================================================
            if (playMode_ == PlayMode::Nes5VoiceModule)
            {
                // --- Voice 1: Pulse 1 (MIDI Ch 1) ---
                auto& mc1 = monoCh_[0];
                if (mc1.active && p1Vol_ > 0)
                {
                    mc1.currentFreq += (mc1.targetFreq - mc1.currentFreq) * glideCoeff;
                    float envGain = 1.0f;
                    if (useAdsrEnv_ && !hwEnvMode_)
                    {
                        envGain = mc1.ampEnv.getNextSample();
                        if (!mc1.ampEnv.isActive())
                            mc1.active = false;
                    }
                    if (mc1.active)
                    {
                        float f1 = mc1.currentFreq
                                 * std::pow(2.0f, (mc1.pitchBendSemis + embellishmentPitch) / 12.0f)
                                 * p1LfoPitchMult;
                        nesP1Osc_.setFrequency(f1);

                        int baseDuty1 = embellishments_.getActiveDuty(static_cast<int>(pulse1DutyMode_));
                        if (pulse1DutyMode_ == PulseChannel::DutyMode::Continuous && !nesHardwareMode_)
                        {
                            nesP1Osc_.setDutyMode(PulseChannel::DutyMode::Continuous);
                            float modPwm = std::clamp(dynamicPWM + sqP1Val * squareLfo_.getDutyDepth() * 0.45f, 0.02f, 0.98f);
                            nesP1Osc_.setContinuousDuty(modPwm);
                        }
                        else
                        {
                            int effDuty1 = squareLfo_.modulateDiscreteDuty(std::clamp(baseDuty1, 0, 3), sqP1Val);
                            nesP1Osc_.setDutyMode(static_cast<PulseChannel::DutyMode>(effDuty1));
                        }

                        if (nesHardwareMode_)
                        {
                            int qVol = std::clamp(static_cast<int>(std::round(static_cast<float>(p1Vol_) * envGain * mc1.velocity)), 0, 15);
                            nesP1Osc_.setVolume(qVol);
                            float s = nesP1Osc_.processSample();
                            sumP1_L = s;
                            sumP1_R = s;
                        }
                        else
                        {
                            nesP1Osc_.setVolume(p1Vol_);
                            float s = nesP1Osc_.processSample() * envGain * mc1.velocity;
                            sumP1_L = s;
                            sumP1_R = s;
                        }
                    }
                }

                // --- Voice 2: Pulse 2 (MIDI Ch 2, or Ch 1 Echo when Ch 2 is free) ---
                auto& mc2 = monoCh_[1];
                bool ch2Overriding = false;
                if (mc2.active && p2Vol_ > 0)
                {
                    mc2.currentFreq += (mc2.targetFreq - mc2.currentFreq) * glideCoeff;
                    float envGain = 1.0f;
                    if (useAdsrEnv_ && !hwEnvMode_)
                    {
                        envGain = mc2.ampEnv.getNextSample();
                        if (!mc2.ampEnv.isActive())
                            mc2.active = false;
                    }
                    if (mc2.active)
                    {
                        ch2Overriding = true;
                        float f2 = mc2.currentFreq
                                 * std::pow(2.0f, mc2.pitchBendSemis / 12.0f)
                                 * p2LfoPitchMult;
                        nesP2Osc_.setFrequency(f2);

                        if (pulse2DutyMode_ == PulseChannel::DutyMode::Continuous && !nesHardwareMode_)
                        {
                            nesP2Osc_.setDutyMode(PulseChannel::DutyMode::Continuous);
                            float modPwm = std::clamp(dynamicPWM + sqP2Val * squareLfo_.getDutyDepth() * 0.45f, 0.02f, 0.98f);
                            nesP2Osc_.setContinuousDuty(modPwm);
                        }
                        else
                        {
                            int effDuty2 = squareLfo_.modulateDiscreteDuty(std::clamp(static_cast<int>(pulse2DutyMode_), 0, 3), sqP2Val);
                            nesP2Osc_.setDutyMode(static_cast<PulseChannel::DutyMode>(effDuty2));
                        }

                        if (nesHardwareMode_)
                        {
                            int qVol = std::clamp(static_cast<int>(std::round(static_cast<float>(p2Vol_) * envGain * mc2.velocity)), 0, 15);
                            nesP2Osc_.setVolume(qVol);
                            float s = nesP2Osc_.processSample();
                            sumP2_L = s;
                            sumP2_R = s;
                        }
                        else
                        {
                            nesP2Osc_.setVolume(p2Vol_);
                            float s = nesP2Osc_.processSample() * envGain * mc2.velocity;
                            sumP2_L = s;
                            sumP2_R = s;
                        }
                    }
                }

                if (!ch2Overriding && twoOscEcho_.isEnabled() && echoLatchedActive_)
                {
                    float echoSample = renderEchoPulse2Sample(mc1.pitchBendSemis, p2LfoPitchMult, sqP2Val, dynamicPWM);
                    sumP2_L = echoSample;
                    sumP2_R = echoSample;
                }

                // --- Voice 3: Triangle (MIDI Ch 3) ---
                auto& mc3 = monoCh_[2];
                if (mc3.active && triVol_ > 0)
                {
                    mc3.currentFreq += (mc3.targetFreq - mc3.currentFreq) * glideCoeff;
                    float envGain = 1.0f;
                    if (!nesHardwareMode_ && useAdsrEnv_)
                    {
                        envGain = mc3.ampEnv.getNextSample();
                        if (!mc3.ampEnv.isActive())
                        {
                            mc3.active = false;
                            nesTriOsc_.setEnabled(false);
                        }
                    }
                    if (mc3.active)
                    {
                        float f3 = mc3.currentFreq
                                 * std::pow(2.0f, mc3.pitchBendSemis / 12.0f)
                                 * triLfoPitchMult
                                 + triKickHzOffset;
                        nesTriOsc_.setFrequency(f3);
                        float triRaw = nesTriOsc_.processSample();
                        sumTri = nesHardwareMode_
                            ? triRaw
                            : (triRaw * (static_cast<float>(triVol_) / 15.0f) * envGain);
                    }
                }
                else if (nesHardwareMode_ && triVol_ > 0)
                {
                    // Authentic 2A03 halted Triangle holds its latched 4-bit DAC step
                    sumTri = nesTriOsc_.processSample();
                }

                // --- Voice 4: Noise (MIDI Ch 4) ---
                auto& mc4 = monoCh_[3];
                if (mc4.active)
                {
                    float envGain = 1.0f;
                    if (useAdsrEnv_ && !hwEnvMode_)
                    {
                        envGain = mc4.ampEnv.getNextSample();
                        if (!mc4.ampEnv.isActive())
                        {
                            mc4.active = false;
                            noise_.gate(false);
                        }
                    }
                    if (mc4.active)
                    {
                        const int baseNoiVol = (noiseVol_ > 0) ? noiseVol_ : 13;
                        if (nesHardwareMode_)
                        {
                            int qVol = std::clamp(static_cast<int>(std::round(static_cast<float>(baseNoiVol) * envGain * mc4.velocity)), 0, 15);
                            noise_.setVolume(qVol);
                            noiseSample = noise_.processSample();
                        }
                        else
                        {
                            noise_.setVolume(baseNoiVol);
                            noiseSample = noise_.processSample() * envGain * mc4.velocity;
                        }
                    }
                }
            }
            // =================================================================
            // PATH B: CLASSIC 1-CH MONO, POLYPHONIC & UNISON STEREO MODES
            // =================================================================
            else
            {
                int baseActiveP1Duty = (arp_.isEnabled() && pulse1DutyMode_ != PulseChannel::DutyMode::Continuous)
                    ? arpDuty
                    : embellishments_.getActiveDuty(static_cast<int>(pulse1DutyMode_));

                for (size_t vIdx = 0; vIdx < voices_.size(); ++vIdx)
                {
                    auto& v = voices_[vIdx];
                    if (!v.active)
                        continue;

                    if ((arp_.isEnabled() || nesHardwareMode_) && vIdx > 0)
                        continue;

                    // Portamento glide
                    v.currentFreq += (v.targetFreq - v.currentFreq) * glideCoeff;

                    float envGain = 1.0f;
                    if (useAdsrEnv_ && !hwEnvMode_)
                    {
                        envGain = v.ampEnv.getNextSample();
                        if (!v.ampEnv.isActive())
                        {
                            v.active = false;
                            continue;
                        }
                    }

                    activeVoiceCount++;
                    v.noteAge++;

                    float baseFreq = v.currentFreq;
                    if (arp_.isEnabled())
                    {
                        int noteToFreq = v.midiNote;
                        if (!isRestStep)
                        {
                            noteToFreq = ArpeggiatorMacro::isFixedNoteValue(arpOffset)
                                ? ArpeggiatorMacro::decodeFixedNoteValue(arpOffset)
                                : (v.midiNote + arpOffset);
                        }
                        baseFreq = midiToFreq(static_cast<float>(noteToFreq) + pitchBendSemitones_ + embellishmentPitch);
                    }
                    else
                    {
                        baseFreq = (v.currentFreq * std::pow(2.0f, (pitchBendSemitones_ + embellishmentPitch) / 12.0f));
                    }

                    if (activeVoiceCount == 1)
                    {
                        leadBaseFreq = baseFreq * p1LfoPitchMult;
                        leadEnvGain = isRestStep ? 0.0f : (envGain * arpVolMult);
                    }

                    v.pulse1.setFrequency(baseFreq * p1LfoPitchMult);
                    float detuneRatio = nesHardwareMode_ ? 1.0f : std::pow(2.0f, unisonDetuneCents_ / 1200.0f);
                    v.pulse2.setFrequency(baseFreq * detuneRatio * p2LfoPitchMult);
                    v.triangle.setFrequency(baseFreq * triLfoPitchMult + triKickHzOffset);

                    if (pulse1DutyMode_ == PulseChannel::DutyMode::Continuous && !nesHardwareMode_)
                    {
                        v.pulse1.setDutyMode(PulseChannel::DutyMode::Continuous);
                        float modPwm1 = std::clamp(dynamicPWM + sqP1Val * squareLfo_.getDutyDepth() * 0.45f, 0.02f, 0.98f);
                        v.pulse1.setContinuousDuty(modPwm1);
                    }
                    else
                    {
                        int effP1Duty = squareLfo_.modulateDiscreteDuty(std::clamp(baseActiveP1Duty, 0, 3), sqP1Val);
                        v.pulse1.setDutyMode(static_cast<PulseChannel::DutyMode>(effP1Duty));
                    }

                    if (pulse2DutyMode_ == PulseChannel::DutyMode::Continuous && !nesHardwareMode_)
                    {
                        v.pulse2.setDutyMode(PulseChannel::DutyMode::Continuous);
                        float modPwm2 = std::clamp(dynamicPWM + sqP2Val * squareLfo_.getDutyDepth() * 0.45f, 0.02f, 0.98f);
                        v.pulse2.setContinuousDuty(modPwm2);
                    }
                    else
                    {
                        int effP2Duty = squareLfo_.modulateDiscreteDuty(std::clamp(static_cast<int>(pulse2DutyMode_), 0, 3), sqP2Val);
                        v.pulse2.setDutyMode(static_cast<PulseChannel::DutyMode>(effP2Duty));
                    }

                    float p1Sample = 0.0f;
                    float p2Sample = 0.0f;
                    float triSample = 0.0f;

                    if (nesHardwareMode_)
                    {
                        const int qP1Vol = isRestStep ? 0 : std::clamp(static_cast<int>(std::round(static_cast<float>(p1Vol_) * envGain * arpVolMult)), 0, 15);
                        const int qP2Vol = isRestStep ? 0 : std::clamp(static_cast<int>(std::round(static_cast<float>(p2Vol_) * envGain * arpVolMult)), 0, 15);
                        v.pulse1.setVolume(qP1Vol);
                        v.pulse2.setVolume(qP2Vol);
                        p1Sample = v.pulse1.processSample();
                        p2Sample = twoOscEcho_.isEnabled() ? 0.0f : v.pulse2.processSample();
                        const bool triGateOpen = !isRestStep && (!heldNotes_.empty() || !sustainedNotes_.empty());
                        v.triangle.setEnabled(triGateOpen);
                        triSample = (triVol_ > 0) ? v.triangle.processSample() : 0.0f;
                    }
                    else
                    {
                        v.pulse1.setVolume(p1Vol_);
                        v.pulse2.setVolume(p2Vol_);
                        float p1Raw = v.pulse1.processSample();
                        float p2Raw = twoOscEcho_.isEnabled() ? 0.0f : v.pulse2.processSample();
                        float triRaw = (triVol_ > 0)
                            ? (v.triangle.processSample() * (static_cast<float>(triVol_) / 15.0f))
                            : 0.0f;

                        p1Sample = isRestStep ? 0.0f : (p1Raw * envGain * arpVolMult);
                        p2Sample = isRestStep ? 0.0f : (p2Raw * envGain * arpVolMult);
                        triSample = isRestStep ? 0.0f : (triRaw * envGain);
                    }

                    if (playMode_ == PlayMode::UnisonStereo && !nesHardwareMode_)
                    {
                        float pan = stereoSpread_ * 0.5f;
                        sumP1_L += p1Sample * (1.0f + pan);
                        sumP1_R += p1Sample * (1.0f - pan);
                        sumP2_L += p2Sample * (1.0f - pan);
                        sumP2_R += p2Sample * (1.0f + pan);
                    }
                    else
                    {
                        sumP1_L += p1Sample;
                        sumP1_R += p1Sample;
                        sumP2_L += p2Sample;
                        sumP2_R += p2Sample;
                    }

                    sumTri += triSample;
                }

                float targetScale = (activeVoiceCount > 1)
                    ? (1.0f / std::sqrt(static_cast<float>(activeVoiceCount)))
                    : 1.0f;
                polyScaleSmooth_ += (targetScale - polyScaleSmooth_) * 0.01f;

                sumP1_L *= polyScaleSmooth_;
                sumP1_R *= polyScaleSmooth_;
                sumP2_L *= polyScaleSmooth_;
                sumP2_R *= polyScaleSmooth_;
                sumTri *= polyScaleSmooth_;

                // Dedicated 2-Oscillator Echo rendering onto Pulse 2
                if (twoOscEcho_.isEnabled() && echoLatchedActive_)
                {
                    float echoSample = renderEchoPulse2Sample(pitchBendSemitones_, p2LfoPitchMult, sqP2Val, dynamicPWM);
                    if (playMode_ == PlayMode::UnisonStereo && !nesHardwareMode_)
                    {
                        float pan = stereoSpread_ * 0.5f;
                        sumP2_L += echoSample * (1.0f - pan);
                        sumP2_R += echoSample * (1.0f + pan);
                    }
                    else
                    {
                        sumP2_L += echoSample;
                        sumP2_R += echoSample;
                    }
                }
            }

            // Built-in 16th-Note Hybrid 8-Bit Drum Beat Sequencer (when Demo Beat or Key-Held Drum Beat is active)
            if (dpcm_.isDemoBeatEnabled() || keyHeldDrumBeat_)
            {
                float stepsPerSec = static_cast<float>(std::max(60.0, hostBpm_) * (4.0 / 60.0)); // 16th notes
                drumBeatPhase_ += stepsPerSec / static_cast<float>(sampleRate_);
                if (drumBeatPhase_ >= 1.0f)
                {
                    drumBeatPhase_ -= 1.0f;
                    int bankBase = getActiveDrumBank() * 8;
                    static constexpr int kPrimaryPadOffset[16] = {
                        0, 2, 2, 3,  1, 2, 0, 2,  0, 2, 0, 3,  1, 5, 6, 4
                    };
                    static constexpr int kLayerPadOffset[16] = {
                        7, -1, -1, -1,  4, -1, 2, -1,  2, -1, 2, -1,  4, -1, 2, -1
                    };
                    int step = drumBeatStep_ & 15;
                    triggerHybridDrumPad(bankBase + kPrimaryPadOffset[step], 0.92f);
                    if (kLayerPadOffset[step] >= 0)
                        dpcm_.triggerPad(bankBase + kLayerPadOffset[step], 0.65f);
                    drumBeatStep_ = (drumBeatStep_ + 1) & 15;
                }
            }

            // Drum & Algorithmic Noise Layers
            float drumNoiseBoost = 0.0f;
            if (drumNoiseEnv_ > 0.001f)
            {
                noise_.gate(true);
                noise_.setVolume(15);
                drumNoiseBoost = noise_.processSample() * drumNoiseEnv_;
                drumNoiseEnv_ *= std::pow(drumNoiseDecay_, rateRatio_);
                if (drumNoiseEnv_ <= 0.001f)
                {
                    drumNoiseEnv_ = 0.0f;
                    if (activeKeyCount_ == 0 && !monoCh_[3].active)
                        noise_.gate(false);
                }
            }

            if (customDrumNoiseEnv_ > 0.001f)
            {
                float patternGain = 1.0f;
                customDrumNoiseTimer_++;
                if (customDrum_.noisePattern == 1)
                {
                    float tMs = (static_cast<float>(customDrumNoiseTimer_) / static_cast<float>(sampleRate_)) * 1000.0f;
                    if (tMs < 14.0f) patternGain = 1.0f - (tMs / 14.0f) * 0.7f;
                    else if (tMs < 28.0f) patternGain = 1.0f - ((tMs - 14.0f) / 14.0f) * 0.7f;
                    else if (tMs < 42.0f) patternGain = 1.0f - ((tMs - 28.0f) / 14.0f) * 0.5f;
                }
                else if (customDrum_.noisePattern == 2)
                {
                    float tMs = (static_cast<float>(customDrumNoiseTimer_) / static_cast<float>(sampleRate_)) * 1000.0f;
                    if (tMs < 45.0f) patternGain = 1.0f;
                    else patternGain = std::exp(-(tMs - 45.0f) * 0.15f);
                }
                else if (customDrum_.noisePattern == 3)
                {
                    float t = static_cast<float>(customDrumNoiseTimer_) / static_cast<float>(sampleRate_);
                    float swell = std::sin(std::min(1.0f, t / 0.15f) * 1.570796f);
                    patternGain = swell * 1.1f;
                }
                else if (customDrum_.noisePattern == 4)
                {
                    float tMs = (static_cast<float>(customDrumNoiseTimer_) / static_cast<float>(sampleRate_)) * 1000.0f;
                    int frame = static_cast<int>(tMs / 18.0f);
                    patternGain = ((frame % 2) == 0) ? 1.0f : 0.18f;
                }
                noise_.gate(true);
                noise_.setVolume(15);
                drumNoiseBoost += noise_.processSample() * (customDrumNoiseEnv_ * patternGain);
                customDrumNoiseEnv_ *= customDrumNoiseDecayCoeff_;
                if (customDrumNoiseEnv_ <= 0.001f)
                {
                    customDrumNoiseEnv_ = 0.0f;
                    if (activeKeyCount_ == 0 && drumNoiseEnv_ <= 0.001f && !monoCh_[3].active)
                        noise_.gate(false);
                }
            }

            if (playMode_ != PlayMode::Nes5VoiceModule)
            {
                noiseSample = drumNoiseBoost;
                if (noiseVol_ > 0 && activeVoiceCount > 0 && drumNoiseEnv_ <= 0.001f && customDrumNoiseEnv_ <= 0.001f)
                {
                    noise_.gate(true);
                    if (nesHardwareMode_)
                    {
                        int qVol = std::clamp(static_cast<int>(std::round(static_cast<float>(noiseVol_) * leadEnvGain)), 0, 15);
                        noise_.setVolume(qVol);
                        noiseSample = noise_.processSample();
                    }
                    else
                    {
                        noise_.setVolume(noiseVol_);
                        noiseSample = noise_.processSample() * leadEnvGain;
                    }
                }
            }
            else if (drumNoiseBoost > 0.0f)
            {
                noiseSample = std::max(noiseSample, drumNoiseBoost);
            }

            // 2A03 Hardware Drum Triangle Pitch-Dive Transient (Kick / Tom / Laser)
            if (drumTriEnv_ > 0.001f)
            {
                drumTriFreq_ += (drumTriTargetFreq_ - drumTriFreq_) * (0.0035f * rateRatio_);
                drumTriPhase_ += drumTriFreq_ / static_cast<float>(sampleRate_);
                if (drumTriPhase_ >= 1.0f)
                    drumTriPhase_ -= std::floor(drumTriPhase_);
                int stepIdx = static_cast<int>(drumTriPhase_ * 32.0f) & 31;
                float triStep = static_cast<float>(TriangleChannel::kTriangleTable[stepIdx]);
                sumTri = std::max(sumTri, triStep * drumTriEnv_);
                drumTriEnv_ *= std::pow(0.9988f, rateRatio_);
                if (drumTriEnv_ <= 0.001f)
                    drumTriEnv_ = 0.0f;
            }

            // Custom Algorithmic Drum Tonal Body (Multi-Curve Pitch Modulation Engine)
            if (customDrumBodyEnv_ > 0.001f)
            {
                customDrumTimerSamples_++;
                float tMs = (static_cast<float>(customDrumTimerSamples_) / static_cast<float>(sampleRate_)) * 1000.0f;

                switch (customDrum_.pitchCurve)
                {
                    case 0:
                    {
                        float factor = std::exp(-tMs / std::max(1.0f, customDrum_.pitchTimeMs));
                        customDrumTriFreq_ = customDrumEndPitchFinal_ + (customDrumStartPitchFinal_ - customDrumEndPitchFinal_) * factor;
                        break;
                    }
                    case 1:
                    {
                        if (tMs < 12.0f)
                        {
                            float factor = std::exp(-tMs / 3.5f);
                            customDrumTriFreq_ = (customDrumStartPitchFinal_ * 0.5f) + (customDrumStartPitchFinal_ * 0.5f) * factor;
                        }
                        else
                        {
                            float factor = std::exp(-(tMs - 12.0f) / std::max(1.0f, customDrum_.pitchTimeMs));
                            customDrumTriFreq_ = customDrumEndPitchFinal_ + ((customDrumStartPitchFinal_ * 0.5f) - customDrumEndPitchFinal_) * factor;
                        }
                        break;
                    }
                    case 2:
                    {
                        float sweepDur = std::max(5.0f, customDrum_.pitchTimeMs);
                        if (tMs < sweepDur)
                        {
                            float alpha = tMs / sweepDur;
                            float sF = std::max(10.0f, customDrumStartPitchFinal_);
                            float eF = std::max(10.0f, customDrumEndPitchFinal_);
                            customDrumTriFreq_ = sF * std::pow(eF / sF, alpha);
                        }
                        else
                        {
                            customDrumTriFreq_ = customDrumEndPitchFinal_;
                        }
                        break;
                    }
                    case 3:
                    {
                        float riseDur = std::max(10.0f, customDrum_.pitchTimeMs);
                        if (tMs < riseDur)
                        {
                            float alpha = tMs / riseDur;
                            customDrumTriFreq_ = customDrumStartPitchFinal_ + (customDrumEndPitchFinal_ - customDrumStartPitchFinal_) * (1.0f - std::exp(-alpha * 3.5f));
                        }
                        else
                        {
                            customDrumTriFreq_ = customDrumEndPitchFinal_;
                        }
                        break;
                    }
                    case 4:
                    {
                        float baseFactor = std::exp(-tMs / std::max(1.0f, customDrum_.pitchTimeMs));
                        float mod = std::sin((tMs * 0.001f) * customDrum_.fmRateHz * 6.2831853f) * customDrum_.fmDepthHz * baseFactor;
                        customDrumTriFreq_ = std::max(20.0f, customDrumEndPitchFinal_ + (customDrumStartPitchFinal_ - customDrumEndPitchFinal_) * baseFactor + mod);
                        break;
                    }
                    default:
                        customDrumTriFreq_ = customDrumEndPitchFinal_;
                        break;
                }

                customDrumTriPhase_ += customDrumTriFreq_ / static_cast<float>(sampleRate_);
                if (customDrumTriPhase_ >= 1.0f)
                    customDrumTriPhase_ -= std::floor(customDrumTriPhase_);

                float waveOut = 0.0f;
                switch (customDrum_.bodyWaveform)
                {
                    case 0:
                    {
                        int stepIdx = static_cast<int>(customDrumTriPhase_ * 32.0f) & 31;
                        waveOut = static_cast<float>(TriangleChannel::kTriangleTable[stepIdx]);
                        break;
                    }
                    case 1:
                        waveOut = (std::tanh(std::sin(customDrumTriPhase_ * 6.2831853f) * 2.2f) * 0.5f + 0.5f) * 15.0f;
                        break;
                    case 2:
                    {
                        int step7 = static_cast<int>(customDrumTriPhase_ * 7.0f) % 7;
                        waveOut = static_cast<float>(((step7 * 50) & 0xFF) >> 3);
                        break;
                    }
                    case 3:
                        waveOut = (customDrumTriPhase_ < 0.25f) ? 15.0f : 0.0f;
                        break;
                }

                float clickSample = 0.0f;
                if (customDrumClickCountdown_ > 0)
                {
                    customDrumClickCountdown_--;
                    if (customDrum_.clickType == 1)
                        clickSample = 15.0f;
                    else if (customDrum_.clickType == 2)
                        clickSample = ((customDrumClickCountdown_ % 4) < 2) ? 15.0f : -15.0f;
                    else if (customDrum_.clickType == 3)
                        clickSample = noise_.processSample() * 15.0f;
                    clickSample *= customDrum_.clickLevel;
                }

                float totalBody = std::clamp(waveOut * customDrumBodyEnv_ + clickSample, -15.0f, 15.0f);
                sumTri = std::max(sumTri, totalBody);
                customDrumBodyEnv_ *= customDrumBodyDecayCoeff_;
                if (customDrumBodyEnv_ <= 0.001f)
                    customDrumBodyEnv_ = 0.0f;
            }

            // DPCM sampler (neutral resting counter = 64.0f)
            float dpcmSample = dpcm_.processSample();

            // Apply Per-Voice Mute / Solo Masks
            if (!audP1)  { sumP1_L = 0.0f; sumP1_R = 0.0f; }
            if (!audP2)  { sumP2_L = 0.0f; sumP2_R = 0.0f; }
            if (!audTri) { sumTri = 0.0f; }
            if (!audNoi) { noiseSample = 0.0f; }
            if (!audDmc) { dpcmSample = 64.0f; }

            // Update block peak telemetry (0..15 scale)
            blockPeak4Bit[0] = std::max(blockPeak4Bit[0], 0.5f * (sumP1_L + sumP1_R));
            blockPeak4Bit[1] = std::max(blockPeak4Bit[1], 0.5f * (sumP2_L + sumP2_R));
            blockPeak4Bit[2] = std::max(blockPeak4Bit[2], sumTri);
            blockPeak4Bit[3] = std::max(blockPeak4Bit[3], noiseSample);
            blockPeak4Bit[4] = std::max(blockPeak4Bit[4], std::abs(dpcmSample - 64.0f) * (15.0f / 63.0f));

            constexpr float kNominalMasterGain = 0.85f;

            // =================================================================
            // MULTI-OUTPUT STEM ROUTING & AUTO-REMOVAL FROM MAIN OUT
            // =================================================================
            auto writeAuxStem = [&](int vIdx, float rawStemL, float rawStemR) noexcept
            {
                const size_t u = static_cast<size_t>(vIdx);
                if (!outs.auxConnected[u] || outs.auxL[u] == nullptr)
                    return;

                float sL = auxDcL_[u].process(rawStemL);
                float sR = auxDcR_[u].process(rawStemR);
                sL = auxAnalogL_[u].processSample(sL) * kNominalMasterGain;
                sR = auxAnalogR_[u].processSample(sR) * kNominalMasterGain;

                outs.auxL[u][i] = sL;
                if (outs.auxR[u] != nullptr && outs.auxR[u] != outs.auxL[u])
                    outs.auxR[u][i] = sR;
            };

            if (outs.auxConnected[0])
                writeAuxStem(0, NonLinearDAC::stemPulse(sumP1_L, effAuthenticDac), NonLinearDAC::stemPulse(sumP1_R, effAuthenticDac));
            if (outs.auxConnected[1])
                writeAuxStem(1, NonLinearDAC::stemPulse(sumP2_L, effAuthenticDac), NonLinearDAC::stemPulse(sumP2_R, effAuthenticDac));
            if (outs.auxConnected[2])
            {
                const float st = NonLinearDAC::stemTriangle(sumTri, effAuthenticDac);
                writeAuxStem(2, st, st);
            }
            if (outs.auxConnected[3])
            {
                const float sn = NonLinearDAC::stemNoise(noiseSample, effAuthenticDac);
                writeAuxStem(3, sn, sn);
            }
            if (outs.auxConnected[4])
            {
                const float sd = NonLinearDAC::stemDpcm(dpcmSample, effAuthenticDac);
                writeAuxStem(4, sd, sd);
            }

            // Auto-remove voices whose Aux output bus is enabled in the DAW from Main Out!
            const float mainP1_L = outs.auxConnected[0] ? 0.0f : sumP1_L;
            const float mainP1_R = outs.auxConnected[0] ? 0.0f : sumP1_R;
            const float mainP2_L = outs.auxConnected[1] ? 0.0f : sumP2_L;
            const float mainP2_R = outs.auxConnected[1] ? 0.0f : sumP2_R;
            const float mainTri  = outs.auxConnected[2] ? 0.0f : sumTri;
            const float mainNoi  = outs.auxConnected[3] ? 0.0f : noiseSample;
            const float mainDmc  = outs.auxConnected[4] ? 64.0f : dpcmSample;

            // FDS 2C33 Wavetable & FM channel
            float fdsSample = 0.0f;
            if (effFds && activeVoiceCount > 0 && !isRestStep)
            {
                fds_.setFrequency(leadBaseFreq);
                fdsSample = fds_.processSample() * leadEnvGain;
            }

            // Real-time Through-DPCM Processing
            float throughSampleL = 0.0f;
            float throughSampleR = 0.0f;
            if (throughDpcm_ && inL != nullptr)
            {
                throughSampleL = dpcm_.processThroughAudio(inL[i]);
                throughSampleR = (inR != nullptr) ? dpcm_.processThroughAudio(inR[i]) : throughSampleL;
            }

            // Non-linear resistive DAC mixing for Main Out Left & Right
            float mixedL = NonLinearDAC::mix(mainP1_L, mainP2_L, mainTri, mainNoi, mainDmc, effAuthenticDac);
            float mixedR = NonLinearDAC::mix(mainP1_R, mainP2_R, mainTri, mainNoi, mainDmc, effAuthenticDac);

            if (effFds)
            {
                mixedL += fdsSample * 0.45f;
                mixedR += fdsSample * 0.45f;
            }

            if (throughDpcm_ && inL != nullptr)
            {
                mixedL += throughSampleL * 0.45f;
                mixedR += throughSampleR * 0.45f;
            }

            if (effVrc6 && activeVoiceCount > 0 && !isRestStep)
            {
                vrc6_.setSawtooth(leadBaseFreq, vrc6SawVol_);
                vrc6_.setPulse1(leadBaseFreq, 0, vrc6SawVol_ / 2);
                float vrcSample = vrc6_.processSample() * leadEnvGain;
                mixedL += vrcSample;
                mixedR += vrcSample;
            }

            // Resonant State Variable Filter (ZDF) - bypassed in Pure NES Hardware Mode
            float svfL = effUseSvf ? svFilterL_.processSample(mixedL) : mixedL;
            float svfR = effUseSvf ? svFilterR_.processSample(mixedR) : mixedR;

            // Motherboard Analog Filtering (HPF + LPF)
            float filteredL = analogFilterL_.processSample(svfL);
            float filteredR = analogFilterR_.processSample(svfR);

            outs.mainL[i] = filteredL * kNominalMasterGain;
            outs.mainR[i] = filteredR * kNominalMasterGain;
        }

        // Smooth decay update for Console Strip 4-bit voice meters
        const float meterDecay = std::exp(-static_cast<float>(numSamples) / (0.090f * static_cast<float>(sampleRate_)));
        for (int v = 0; v < kNumNesVoices; ++v)
        {
            const size_t u = static_cast<size_t>(v);
            float prev = voiceLevel4Bit_[u].load(std::memory_order_relaxed);
            float next = std::max(std::clamp(blockPeak4Bit[u], 0.0f, 15.0f), prev * meterDecay);
            if (next < 0.05f)
                next = 0.0f;
            voiceLevel4Bit_[u].store(next, std::memory_order_relaxed);
        }
    }

    /**
     * Single-bus master audio processing block (backward-compatible wrapper).
     */
    void processBlock(const float* inL, const float* inR, float* outL, float* outR, int numSamples) noexcept
    {
        MultiOutBuffers outs;
        outs.mainL = outL;
        outs.mainR = outR;
        processBlockMultiOut(inL, inR, outs, numSamples);
    }

    void processBlock(float* outL, float* outR, int numSamples) noexcept
    {
        processBlock(nullptr, nullptr, outL, outR, numSamples);
    }

private:
    struct MonoChannelState
    {
        std::vector<int> heldNotes;
        std::vector<int> sustainedNotes;
        bool sustainPedal{ false };
        bool active{ false };
        int midiNote{ -1 };
        float velocity{ 0.0f };
        float targetFreq{ 440.0f };
        float currentFreq{ 440.0f };
        float pitchBendSemis{ 0.0f };
        ADSREnvelope ampEnv;

        void reset()
        {
            heldNotes.clear();
            sustainedNotes.clear();
            sustainPedal = false;
            active = false;
            midiNote = -1;
            velocity = 0.0f;
            pitchBendSemis = 0.0f;
            ampEnv.reset();
        }
    };

    struct OnePoleDCBlocker
    {
        float prevIn{ 0.0f };
        float prevOut{ 0.0f };
        float R{ 0.997f };

        void setSampleRate(double sr) noexcept
        {
            R = std::clamp(1.0f - (125.6637f / static_cast<float>(std::max(8000.0, sr))), 0.98f, 0.9995f);
        }
        void reset() noexcept
        {
            prevIn = 0.0f;
            prevOut = 0.0f;
        }
        inline float process(float x) noexcept
        {
            const float y = x - prevIn + R * prevOut;
            prevIn = x;
            prevOut = y;
            return y;
        }
    };

    [[nodiscard]] bool isVoiceAudible(int voiceIdx) const noexcept
    {
        const size_t u = static_cast<size_t>(std::clamp(voiceIdx, 0, kNumNesVoices - 1));
        if (voiceMuted_[u].load(std::memory_order_relaxed))
            return false;

        bool anySolo = false;
        for (int i = 0; i < kNumNesVoices; ++i)
        {
            if (voiceSoloed_[static_cast<size_t>(i)].load(std::memory_order_relaxed))
            {
                anySolo = true;
                break;
            }
        }
        if (anySolo)
            return voiceSoloed_[u].load(std::memory_order_relaxed);
        return true;
    }

    void clockApuQuarterFrame() noexcept
    {
        for (auto& v : voices_)
        {
            if (v.active)
            {
                v.pulse1.clockEnvelope();
                v.pulse2.clockEnvelope();
                v.triangle.clockLinearCounter();
            }
        }
        nesP1Osc_.clockEnvelope();
        nesP2Osc_.clockEnvelope();
        nesTriOsc_.clockLinearCounter();
        echoP2Osc_.clockEnvelope();
        noise_.clockEnvelope();
    }

    void clockApuHalfFrame() noexcept
    {
        for (auto& v : voices_)
        {
            if (v.active)
            {
                v.pulse1.clockSweep();
                v.pulse2.clockSweep();
                v.triangle.clockLengthCounter();
            }
        }
        nesP1Osc_.clockSweep();
        nesP2Osc_.clockSweep();
        nesTriOsc_.clockLengthCounter();
        echoP2Osc_.clockSweep();
    }

    float renderEchoPulse2Sample(float pitchBendSemis, float p2LfoPitchMult, float sqP2Val, float dynamicPWM) noexcept
    {
        float envGain = 1.0f;
        if (useAdsrEnv_ && !hwEnvMode_ && !nesHardwareMode_)
        {
            envGain = echoP2Env_.getNextSample();
            if (!echoP2Env_.isActive())
            {
                echoLatchedActive_ = false;
                return 0.0f;
            }
        }

        const float freq = midiToFreq(static_cast<float>(echoLatchedNote_) + pitchBendSemis)
                         * std::pow(2.0f, echoLatchedDetune_ / 1200.0f)
                         * p2LfoPitchMult;
        echoP2Osc_.setFrequency(freq);

        if (echoLatchedDuty_ == 4 && !nesHardwareMode_)
        {
            echoP2Osc_.setDutyMode(PulseChannel::DutyMode::Continuous);
            float modPwm = std::clamp(dynamicPWM + sqP2Val * squareLfo_.getDutyDepth() * 0.45f, 0.02f, 0.98f);
            echoP2Osc_.setContinuousDuty(modPwm);
        }
        else
        {
            int effDuty = squareLfo_.modulateDiscreteDuty(std::clamp(echoLatchedDuty_, 0, 3), sqP2Val);
            echoP2Osc_.setDutyMode(static_cast<PulseChannel::DutyMode>(effDuty));
        }

        const int refCeilingVol = (p1Vol_ > 0) ? p1Vol_ : ((p2Vol_ > 0) ? p2Vol_ : 14);
        if (nesHardwareMode_)
        {
            const int qVol = std::clamp(static_cast<int>(std::round(static_cast<float>(refCeilingVol) * echoLatchedGain_ * envGain)), 0, 15);
            echoP2Osc_.setVolume(qVol);
            return echoP2Osc_.processSample();
        }

        echoP2Osc_.setVolume(refCeilingVol);
        return echoP2Osc_.processSample() * echoLatchedGain_ * envGain;
    }

    void handle5VoiceModuleNoteOn(int midiChannel, int noteNumber, float velocity) noexcept
    {
        if (midiChannel < 1 || midiChannel > kNumNesVoices)
            return; // Strict MIDI Ch 1..5 Multi-Timbral routing

        const int chIdx = midiChannel - 1;
        auto& mc = monoCh_[static_cast<size_t>(chIdx)];

        auto it = std::find(mc.heldNotes.begin(), mc.heldNotes.end(), noteNumber);
        if (it != mc.heldNotes.end())
            mc.heldNotes.erase(it);
        mc.heldNotes.push_back(noteNumber);

        auto sit = std::find(mc.sustainedNotes.begin(), mc.sustainedNotes.end(), noteNumber);
        if (sit != mc.sustainedNotes.end())
            mc.sustainedNotes.erase(sit);

        const bool wasActive = mc.active;
        const bool isLegato = (mc.heldNotes.size() > 1) && wasActive
                           && (mc.ampEnv.getState() != ADSREnvelope::State::Release);

        mc.active = true;
        mc.midiNote = noteNumber;
        mc.velocity = velocity;
        mc.targetFreq = midiToFreq(static_cast<float>(noteNumber));
        if (!isLegato || glideTime_ <= 0.001f)
            mc.currentFreq = mc.targetFreq;

        if (chIdx == 0) // Ch 1: Pulse 1
        {
            embellishments_.noteOn(noteNumber, velocity);
            if (!isLegato)
            {
                nesP1Osc_.setFrequency(mc.currentFreq);
                nesP1Osc_.triggerEnvelope();
                mc.ampEnv.noteOn();
                squareLfo_.triggerNote();
            }
            else if (mc.ampEnv.getState() == ADSREnvelope::State::Release)
            {
                mc.ampEnv.noteOn();
            }

            if (twoOscEcho_.isEnabled())
                twoOscEcho_.pushNoteOn(noteNumber, velocity, static_cast<int>(pulse1DutyMode_));
        }
        else if (chIdx == 1) // Ch 2: Pulse 2
        {
            if (!isLegato)
            {
                nesP2Osc_.setFrequency(mc.currentFreq);
                nesP2Osc_.triggerEnvelope();
                mc.ampEnv.noteOn();
                if (!monoCh_[0].active)
                    squareLfo_.triggerNote();
            }
            else if (mc.ampEnv.getState() == ADSREnvelope::State::Release)
            {
                mc.ampEnv.noteOn();
            }
        }
        else if (chIdx == 2) // Ch 3: Triangle
        {
            nesTriOsc_.setFrequency(mc.currentFreq);
            nesTriOsc_.setEnabled(true);
            if (!isLegato)
            {
                nesTriOsc_.triggerNote();
                mc.ampEnv.noteOn();
                triangleLfo_.triggerNote();
                if (triKickAttack_ > 0.01f)
                    triKickEnv_ = 1.0f;
            }
            else if (mc.ampEnv.getState() == ADSREnvelope::State::Release)
            {
                mc.ampEnv.noteOn();
            }
        }
        else if (chIdx == 3) // Ch 4: 2A03 15-Bit LFSR Noise (16 hardware periods)
        {
            // Below C4 (60): Mode 0 White Noise (or UI-forced Mode 1); C4+: Mode 1 93-Step Metallic!
            const int effMode = (noiseModeParam_ == 1 || noteNumber >= 60) ? 1 : 0;
            const int baseNote = (noteNumber >= 60) ? 60 : 36;
            const int semiOffset = std::clamp(noteNumber - baseNote, 0, 15);
            const int periodIdx = 15 - semiOffset; // Higher MIDI note -> shorter period -> brighter/higher pitch!

            noise_.setMode(effMode);
            noise_.setPeriodIndex(periodIdx);
            noise_.gate(true);
            mc.ampEnv.noteOn();
        }
        else if (chIdx == 4) // Ch 5: 1-Bit DPCM Sampler / 32-Voice ROM
        {
            if (dpcmChromatic_)
            {
                dpcm_.triggerNote(noteNumber, velocity);
            }
            else
            {
                const int pad = mapMidiNoteToDrumPad(noteNumber);
                dpcm_.triggerPad(pad, velocity);
            }
            mc.ampEnv.noteOn();
        }
    }

    void handle5VoiceModuleNoteOff(int midiChannel, int noteNumber) noexcept
    {
        if (midiChannel < 1 || midiChannel > kNumNesVoices)
            return;

        const int chIdx = midiChannel - 1;
        auto& mc = monoCh_[static_cast<size_t>(chIdx)];

        auto it = std::find(mc.heldNotes.begin(), mc.heldNotes.end(), noteNumber);
        if (it != mc.heldNotes.end())
            mc.heldNotes.erase(it);

        if (mc.sustainPedal)
        {
            if (std::find(mc.sustainedNotes.begin(), mc.sustainedNotes.end(), noteNumber) == mc.sustainedNotes.end())
                mc.sustainedNotes.push_back(noteNumber);
            return;
        }

        release5VoiceChannelNote(chIdx, noteNumber);
    }

    void release5VoiceChannelNote(int chIdx, int noteNumber) noexcept
    {
        auto& mc = monoCh_[static_cast<size_t>(chIdx)];

        if (chIdx == 0 && twoOscEcho_.isEnabled())
            twoOscEcho_.pushNoteOff(noteNumber);

        if (mc.heldNotes.empty() && mc.sustainedNotes.empty())
        {
            mc.ampEnv.noteOff();
            if (chIdx == 0)
            {
                embellishments_.noteOff();
                if (!useAdsrEnv_ || hwEnvMode_)
                    mc.active = false;
            }
            else if (chIdx == 1)
            {
                if (!useAdsrEnv_ || hwEnvMode_)
                    mc.active = false;
            }
            else if (chIdx == 2)
            {
                if (nesHardwareMode_ || !useAdsrEnv_)
                {
                    mc.active = false;
                    nesTriOsc_.setEnabled(false); // Latches current 4-bit DAC step
                }
            }
            else if (chIdx == 3)
            {
                if (!useAdsrEnv_ || hwEnvMode_)
                {
                    mc.active = false;
                    noise_.gate(false);
                }
            }
            else if (chIdx == 4)
            {
                mc.active = false;
            }
        }
        else if (!mc.heldNotes.empty())
        {
            // Last-note priority monophonic fallback
            const int fallback = mc.heldNotes.back();
            mc.midiNote = fallback;
            mc.targetFreq = midiToFreq(static_cast<float>(fallback));
            if (glideTime_ <= 0.001f)
                mc.currentFreq = mc.targetFreq;

            if (chIdx == 3)
            {
                const int effMode = (noiseModeParam_ == 1 || fallback >= 60) ? 1 : 0;
                const int baseNote = (fallback >= 60) ? 60 : 36;
                const int periodIdx = 15 - std::clamp(fallback - baseNote, 0, 15);
                noise_.setMode(effMode);
                noise_.setPeriodIndex(periodIdx);
            }
        }
    }

    static inline float midiToFreq(float note) noexcept
    {
        return 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f);
    }

    void updateVoiceFrequencies(PolyVoice& v) noexcept
    {
        float totalNote = static_cast<float>(v.midiNote) + pitchBendSemitones_;
        float baseFreq = midiToFreq(totalNote);

        v.pulse1.setFrequency(baseFreq);
        float detuneRatio = nesHardwareMode_ ? 1.0f : std::pow(2.0f, unisonDetuneCents_ / 1200.0f);
        v.pulse2.setFrequency(baseFreq * detuneRatio);
        v.triangle.setFrequency(baseFreq);
    }

    int findFreeVoice(int noteNumber) noexcept
    {
        // 1. Same-note retrigger reuse
        for (size_t i = 0; i < voices_.size(); ++i)
        {
            if (voices_[i].active && voices_[i].midiNote == noteNumber)
                return static_cast<int>(i);
        }

        // 2. Inactive voice
        for (size_t i = 0; i < voices_.size(); ++i)
        {
            if (!voices_[i].active)
                return static_cast<int>(i);
        }

        // 3. Voice in release phase (prefer voice with lowest envelope level)
        int bestReleaseIdx = -1;
        float lowestGain = 1e9f;
        for (size_t i = 0; i < voices_.size(); ++i)
        {
            if (voices_[i].ampEnv.getState() == ADSREnvelope::State::Release)
            {
                float val = voices_[i].ampEnv.getCurrentValue();
                if (bestReleaseIdx < 0 || val < lowestGain)
                {
                    lowestGain = val;
                    bestReleaseIdx = static_cast<int>(i);
                }
            }
        }
        if (bestReleaseIdx >= 0)
            return bestReleaseIdx;

        // 4. Steal oldest sustaining voice
        int oldestIdx = 0;
        uint32_t maxAge = 0;
        for (size_t i = 0; i < voices_.size(); ++i)
        {
            if (voices_[i].noteAge >= maxAge)
            {
                maxAge = voices_[i].noteAge;
                oldestIdx = static_cast<int>(i);
            }
        }
        return oldestIdx;
    }

    double sampleRate_{ 44100.0 };
    float rateRatio_{ 1.0f };

    PlayMode playMode_{ PlayMode::Polyphonic };
    bool nesHardwareMode_{ false };
    bool nesRegionPal_{ false };
    bool hwEnvMode_{ false };
    int hwEnvPeriod_{ 6 };
    bool hwEnvLoop_{ false };

    bool authenticDac_{ true };
    bool analogFilterEnabled_{ true };
    float filterTone_{ 0.5f };
    bool useAdsrEnv_{ true };
    float glideTime_{ 0.0f };

    std::vector<int> heldNotes_;
    std::vector<int> sustainedNotes_;
    bool sustainPedal_{ false };
    float polyScaleSmooth_{ 1.0f };

    std::array<PolyVoice, kMaxPolyVoices> voices_;

    // Dedicated 5-Voice Multi-Timbral NES Sound Module Oscillators & States
    std::array<MonoChannelState, kNumNesVoices> monoCh_;
    PulseChannel nesP1Osc_{ true };
    PulseChannel nesP2Osc_{ false };
    TriangleChannel nesTriOsc_;

    // Dedicated 2-Oscillator Echo Pulse 2 Voice
    PulseChannel echoP2Osc_{ false };
    ADSREnvelope echoP2Env_;
    TwoOscEchoEngine twoOscEcho_;
    bool twoOscEchoConfigured_{ false };
    bool echoLatchedActive_{ false };
    int echoLatchedNote_{ 60 };
    float echoLatchedGain_{ 0.5f };
    int echoLatchedDuty_{ 1 };
    float echoLatchedDetune_{ 0.0f };

    // Dedicated Square & Triangle NES LFOs
    NesChannelLFO squareLfo_;
    NesChannelLFO triangleLfo_;

    // APU Frame Sequencer & 1-Channel Triangle Kick Macro
    float apuQuarterFrameAccum_{ 0.0f };
    bool apuHalfFrameToggle_{ false };
    float triKickAttack_{ 0.0f };
    float triKickEnv_{ 0.0f };
    float triKickDecayCoeff_{ 0.999f };

    // Multi-Output Stem Filters, DC Blockers, Mute/Solo & Telemetry
    std::array<AnalogFilter, kNumNesVoices> auxAnalogL_;
    std::array<AnalogFilter, kNumNesVoices> auxAnalogR_;
    std::array<OnePoleDCBlocker, kNumNesVoices> auxDcL_;
    std::array<OnePoleDCBlocker, kNumNesVoices> auxDcR_;
    std::array<std::atomic<bool>, kNumNesVoices> voiceMuted_;
    std::array<std::atomic<bool>, kNumNesVoices> voiceSoloed_;
    std::array<std::atomic<float>, kNumNesVoices> voiceLevel4Bit_;
    std::array<std::atomic<bool>, kNumNesVoices> voiceAuxActive_;

    NoiseChannel noise_;
    DPCMChannel dpcm_;
    FDSChannel fds_;
    ChiptuneEmbellishments embellishments_;
    AnalogFilter analogFilterL_;
    AnalogFilter analogFilterR_;
    StateVariableFilter svFilterL_;
    StateVariableFilter svFilterR_;
    ModulationLFO lfo1_;
    ModulationLFO lfo2_;
    ArpeggiatorMacro arp_;
    ExpansionVRC6 vrc6_;

    PulseChannel::DutyMode pulse1DutyMode_{ PulseChannel::DutyMode::Duty50_0 };
    PulseChannel::DutyMode pulse2DutyMode_{ PulseChannel::DutyMode::Duty25_0 };
    float continuousPWM_{ 0.5f };

    int p1Vol_{ 15 };
    int p2Vol_{ 12 };
    int triVol_{ 15 };
    int noiseVol_{ 0 };
    int noiseModeParam_{ 0 };
    int noisePeriodParam_{ 0 };
    int vrc6SawVol_{ 0 };

    float unisonDetuneCents_{ 6.0f };
    float stereoSpread_{ 0.5f };
    float pitchBendSemitones_{ 0.0f };

    float lfo1VibratoCents_{ 0.0f };
    float lfo1PwmDepth_{ 0.0f };

    bool dpcmChromatic_{ false };
    bool dpcmDrumPadMode_{ false };
    bool throughDpcm_{ false };
    int fdsMidiNote_{ -1 };
    int activeKeyCount_{ 0 };

    // 2A03 Hardware Drum Transient & Groove State
    double hostBpm_{ 120.0 };
    float drumNoiseEnv_{ 0.0f };
    float drumNoiseDecay_{ 0.998f };
    float drumTriEnv_{ 0.0f };
    float drumTriPhase_{ 0.0f };
    float drumTriFreq_{ 120.0f };
    float drumTriTargetFreq_{ 48.0f };
    bool keyHeldDrumBeat_{ false };
    float drumBeatPhase_{ 0.0f };
    int drumBeatStep_{ 0 };
    int lastTriggeredDrumPad_{ -1 };

    // Advanced Drum Sound Design Engine
    CustomDrumParams customDrum_;
    float customDrumTriFreq_{ 215.0f };
    float customDrumTriTargetFreq_{ 47.0f };
    float customDrumStartPitchFinal_{ 215.0f };
    float customDrumEndPitchFinal_{ 47.0f };
    float customDrumTriPhase_{ 0.0f };
    float customDrumBodyEnv_{ 0.0f };
    float customDrumBodyDecayCoeff_{ 0.998f };
    int customDrumBodyWave_{ 0 };
    float customDrumNoiseEnv_{ 0.0f };
    float customDrumNoiseDecayCoeff_{ 0.998f };
    int customDrumNoiseTimer_{ 0 };
    int customDrumNoisePattern_{ 0 };
    int customDrumTimerSamples_{ 0 };
    int customDrumClickCountdown_{ 0 };
    float customDrumClickVal_{ 0.0f };
};

} // namespace KindnesDSP
