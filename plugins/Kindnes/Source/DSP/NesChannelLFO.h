#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>

namespace KindnesDSP
{

/**
 * NesChannelLFO: Authentic NES/FamiTracker-inspired LFO for Square (Pulse 1 & 2) and Triangle.
 *
 * Features:
 * - 6 Waveforms: Stepped 4-bit Triangle (4xy vibrato), Square Trill (+) [0..+1],
 *   Square Bipolar [-1..+1], Stepped Saw Fall, 15-bit LFSR Sample & Hold, and Smooth Sine.
 * - Free Hz rate, authentic 60Hz/50Hz VBlank frame dividers (2f/4f/8f/12f), or Host BPM Beat Sync.
 * - Optional strict 60.0988 Hz (NTSC) / 50.0070 Hz (PAL) frame-tick output latching in Pure NES Mode.
 * - Per-note onset Delay (0..1000 ms) and smooth vibrato bloom (or crisp snap for trills).
 * - Square-specific target routing (P1+P2 In-Phase, P1 Only, P2 Only, P1+P2 Inverted Chorus).
 */
class NesChannelLFO
{
public:
    enum class Waveform
    {
        SteppedTriangle = 0, // Classic 32-step NES tracker vibrato
        SquareTrillPos  = 1, // Unipolar [0, +1] interval trill / duty toggle
        SquareBipolar   = 2, // Bipolar [-1, +1] symmetrical square modulation
        SawFall         = 3, // Periodic downward pitch fall / siren
        LfsrSampleHold  = 4, // 15-bit Galois LFSR stepped random register
        SmoothSine      = 5  // Modern smooth sine wave
    };

    enum class SyncMode
    {
        FreeHz       = 0,
        Frames2_Trill = 1, // 2 VBlank frames/cycle (~30 Hz NTSC / 25 Hz PAL classic fast trill)
        Frames4_Fast  = 2, // 4 VBlank frames/cycle (~15 Hz NTSC)
        Frames8_Vib   = 3, // 8 VBlank frames/cycle (~7.5 Hz NTSC classic vibrato)
        Frames12_Med  = 4, // 12 VBlank frames/cycle (~5.0 Hz NTSC)
        Beat_1_4     = 5,
        Beat_1_8     = 6,
        Beat_1_8T    = 7,
        Beat_1_16    = 8,
        Beat_1_16T   = 9,
        Beat_1_32    = 10
    };

    enum class SquareTarget
    {
        BothInPhase  = 0,
        Pulse1Only   = 1,
        Pulse2Only   = 2,
        BothInverted = 3
    };

    NesChannelLFO() = default;

    void setSampleRate(double sampleRate) noexcept
    {
        sampleRate_ = std::max(8000.0, sampleRate);
    }

    void reset() noexcept
    {
        phase_ = 0.0f;
        frameAccum_ = 0.0f;
        noteAgeSec_ = 0.0f;
        latchedVal_ = 0.0f;
        shVal_ = 0.0f;
        lfsr_ = 0x4321u;
        noteActive_ = false;
    }

    void triggerNote() noexcept
    {
        phase_ = 0.0f;
        frameAccum_ = 1.0f; // Latch initial frame immediately
        noteAgeSec_ = 0.0f;
        latchedVal_ = 0.0f;
        noteActive_ = true;
    }

    void setParameters(Waveform wave,
                       SyncMode sync,
                       float rateHz,
                       float pitchDepthCents,
                       float dutyDepth,
                       float delayMs,
                       double hostBpm,
                       bool nesFrameQuantize,
                       bool isPalRegion) noexcept
    {
        waveform_ = wave;
        syncMode_ = sync;
        freeRateHz_ = std::clamp(rateHz, 0.1f, 30.0f);
        pitchDepthCents_ = std::clamp(pitchDepthCents, 0.0f, 1200.0f);
        dutyDepth_ = std::clamp(dutyDepth, 0.0f, 1.0f);
        delaySec_ = std::clamp(delayMs, 0.0f, 2000.0f) * 0.001f;
        hostBpm_ = std::clamp(hostBpm, 30.0, 300.0);
        nesFrameQuantize_ = nesFrameQuantize;
        isPal_ = isPalRegion;
    }

    void setSquareTarget(SquareTarget target) noexcept
    {
        squareTarget_ = target;
    }

    [[nodiscard]] SquareTarget getSquareTarget() const noexcept { return squareTarget_; }
    [[nodiscard]] float getPitchDepthCents() const noexcept { return pitchDepthCents_; }
    [[nodiscard]] float getDutyDepth() const noexcept { return dutyDepth_; }
    [[nodiscard]] Waveform getWaveform() const noexcept { return waveform_; }

    /**
     * Advances the LFO by one audio sample and returns the current modulated scalar:
     * - In [-1.0, +1.0] for bipolar waveforms
     * - In [0.0, +1.0] for SquareTrillPos
     */
    float processSample() noexcept
    {
        const float dt = 1.0f / static_cast<float>(sampleRate_);
        noteAgeSec_ += dt;

        // Hold at zero during note-onset delay
        if (noteAgeSec_ < delaySec_)
        {
            phase_ = 0.0f;
            latchedVal_ = 0.0f;
            return 0.0f;
        }

        // Envelope bloom after delay: instant snap for crisp chip trills, smooth 90ms bloom for vibrato
        float bloom = 1.0f;
        const bool isSnapWave = (waveform_ == Waveform::SquareTrillPos
                              || waveform_ == Waveform::SquareBipolar
                              || waveform_ == Waveform::LfsrSampleHold);
        if (!isSnapWave && delaySec_ > 0.005f)
        {
            constexpr float kBloomSec = 0.090f;
            bloom = std::clamp((noteAgeSec_ - delaySec_) / kBloomSec, 0.0f, 1.0f);
        }

        const float effFreqHz = computeEffectiveFrequencyHz();
        const float prevPhase = phase_;
        phase_ += effFreqHz * dt;
        if (phase_ >= 1.0f)
        {
            phase_ -= std::floor(phase_);
            stepLfsr();
        }
        else if (prevPhase < 0.5f && phase_ >= 0.5f && waveform_ == Waveform::LfsrSampleHold)
        {
            stepLfsr();
        }

        const float rawVal = evaluateWaveform(phase_) * bloom;

        if (nesFrameQuantize_)
        {
            const float frameHz = isPal_ ? 50.0070f : 60.0988f;
            frameAccum_ += frameHz * dt;
            if (frameAccum_ >= 1.0f)
            {
                frameAccum_ -= std::floor(frameAccum_);
                // Quantize modulation depth to 4-bit / 5-bit register steps
                latchedVal_ = std::round(rawVal * 16.0f) / 16.0f;
            }
            return latchedVal_;
        }

        return rawVal;
    }

    /**
     * Computes pitch ratio multiplier for an oscillator given current LFO scalar.
     * For SquareTrillPos, snaps pitch depth to exact semitones when >= 50 cents in NES mode
     * so interval trills (minor/major 3rd, 5th, octave) stay dead in tune!
     */
    [[nodiscard]] float computePitchRatio(float lfoValue) const noexcept
    {
        if (pitchDepthCents_ <= 0.01f || std::abs(lfoValue) <= 0.0001f)
            return 1.0f;

        float effDepthCents = pitchDepthCents_;
        if (waveform_ == Waveform::SquareTrillPos && effDepthCents >= 75.0f)
        {
            // Snap high-depth trills to exact 100-cent semitones for musical chip trills
            effDepthCents = std::round(effDepthCents / 100.0f) * 100.0f;
        }

        const float cents = lfoValue * effDepthCents;
        return std::pow(2.0f, cents / 1200.0f);
    }

    /**
     * Computes LFO value routed to Pulse 1 and Pulse 2 according to SquareTarget.
     */
    void routeSquareValues(float lfoVal, float& outP1Val, float& outP2Val) const noexcept
    {
        switch (squareTarget_)
        {
            case SquareTarget::BothInPhase:
                outP1Val = lfoVal;
                outP2Val = lfoVal;
                break;
            case SquareTarget::Pulse1Only:
                outP1Val = lfoVal;
                outP2Val = 0.0f;
                break;
            case SquareTarget::Pulse2Only:
                outP1Val = 0.0f;
                outP2Val = lfoVal;
                break;
            case SquareTarget::BothInverted:
                outP1Val = lfoVal;
                if (waveform_ == Waveform::SquareTrillPos)
                    outP2Val = (noteAgeSec_ >= delaySec_) ? (1.0f - lfoVal) : 0.0f;
                else
                    outP2Val = -lfoVal;
                break;
        }
    }

    /**
     * Modulates discrete 2A03 4-step duty index (0..3) when dutyDepth_ > 0.
     */
    [[nodiscard]] int modulateDiscreteDuty(int baseDuty, float lfoVal) const noexcept
    {
        baseDuty = std::clamp(baseDuty, 0, 3);
        if (dutyDepth_ <= 0.02f)
            return baseDuty;

        const int offset = static_cast<int>(std::round(lfoVal * dutyDepth_ * 3.0f));
        return std::clamp(baseDuty + offset, 0, 3);
    }

private:
    [[nodiscard]] float computeEffectiveFrequencyHz() const noexcept
    {
        const float frameHz = isPal_ ? 50.0070f : 60.0988f;
        const float beatsPerSec = static_cast<float>(hostBpm_ / 60.0);

        switch (syncMode_)
        {
            case SyncMode::FreeHz:        return freeRateHz_;
            case SyncMode::Frames2_Trill: return frameHz / 2.0f;  // ~30 Hz NTSC
            case SyncMode::Frames4_Fast:  return frameHz / 4.0f;  // ~15 Hz NTSC
            case SyncMode::Frames8_Vib:   return frameHz / 8.0f;  // ~7.5 Hz NTSC
            case SyncMode::Frames12_Med:  return frameHz / 12.0f; // ~5.0 Hz NTSC
            case SyncMode::Beat_1_4:      return beatsPerSec * 1.0f;
            case SyncMode::Beat_1_8:      return beatsPerSec * 2.0f;
            case SyncMode::Beat_1_8T:     return beatsPerSec * 3.0f;
            case SyncMode::Beat_1_16:     return beatsPerSec * 4.0f;
            case SyncMode::Beat_1_16T:    return beatsPerSec * 6.0f;
            case SyncMode::Beat_1_32:     return beatsPerSec * 8.0f;
        }
        return freeRateHz_;
    }

    [[nodiscard]] float evaluateWaveform(float ph) const noexcept
    {
        switch (waveform_)
        {
            case Waveform::SteppedTriangle:
            {
                // 32-step quantized triangle in [-1.0, +1.0]
                const int step = static_cast<int>(ph * 32.0f) & 31;
                const int tri15 = (step < 16) ? step : (31 - step); // 0..15..0
                return (static_cast<float>(tri15) / 7.5f) - 1.0f;
            }
            case Waveform::SquareTrillPos:
                // Fundamental first [0.0..0.5), then upper trill interval [0.5..1.0)
                return (ph < 0.5f) ? 0.0f : 1.0f;

            case Waveform::SquareBipolar:
                return (ph < 0.5f) ? 1.0f : -1.0f;

            case Waveform::SawFall:
            {
                const float raw = 1.0f - 2.0f * ph;
                return nesFrameQuantize_ ? (std::round(raw * 15.0f) / 15.0f) : raw;
            }
            case Waveform::LfsrSampleHold:
                return shVal_;

            case Waveform::SmoothSine:
                return std::sin(ph * 6.28318530718f);
        }
        return 0.0f;
    }

    void stepLfsr() noexcept
    {
        // Authentic 2A03 15-bit Galois LFSR step
        const uint16_t fb = (lfsr_ & 1u) ^ ((lfsr_ >> 1) & 1u);
        lfsr_ = static_cast<uint16_t>((lfsr_ >> 1) | (fb << 14));
        if (lfsr_ == 0)
            lfsr_ = 1u;
        shVal_ = (static_cast<float>(lfsr_ & 0xFFu) / 127.5f) - 1.0f;
    }

    double sampleRate_{ 44100.0 };
    double hostBpm_{ 120.0 };
    Waveform waveform_{ Waveform::SteppedTriangle };
    SyncMode syncMode_{ SyncMode::FreeHz };
    SquareTarget squareTarget_{ SquareTarget::BothInPhase };

    float freeRateHz_{ 6.0f };
    float pitchDepthCents_{ 0.0f };
    float dutyDepth_{ 0.0f };
    float delaySec_{ 0.0f };

    bool nesFrameQuantize_{ false };
    bool isPal_{ false };
    bool noteActive_{ false };

    float phase_{ 0.0f };
    float frameAccum_{ 0.0f };
    float noteAgeSec_{ 0.0f };
    float latchedVal_{ 0.0f };
    float shVal_{ 0.0f };
    uint16_t lfsr_{ 0x4321u };
};

} // namespace KindnesDSP
