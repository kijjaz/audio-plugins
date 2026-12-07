#pragma once

#include "BrocaModel.h"
#include "CorticalEncoder.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace BrocaDSP
{

struct ExcitationSignals
{
    float glottalDrive = 0.0f;     // Enters the all-pole cascade vocal tract (glottis)
    float fricativeBypass = 0.0f;  // Supraglottal alveolar/palatal consonant turbulence
    float voicedAmount = 1.0f;
};

enum class PitchMode
{
    AutoYinOrMidi = 0, // Tracks incoming audio pitch via YIN; seamlessly switches to MIDI chords if keys are held
    MidiPoly      = 1, // Strictly gated by held MIDI notes (up to 8-voice polyphonic talkbox/vocoder)
    MidiMono      = 2, // Strictly gated monophonic MIDI with note priority, glide, legato & retrigger
    Fixed         = 3  // Fixed to speaker basePitchHz + Semitones + Cents
};

enum class MonoPriority
{
    Last = 0,
    Low  = 1,
    High = 2
};

struct HeldMidiNote
{
    int note = -1;
    float velocity = 1.0f;
};

struct MidiVoiceState
{
    int midiNote = -1;
    bool held = false;
    float env = 0.0f;
    float phase = 0.0f;
    float subPhase = 0.0f;
    uint32_t age = 0;
};

/**
 * GlottalExciter produces alias-free, warm human glottal & polyphonic MIDI choral excitation:
 *  1) Clean Pre-Emphasized Input Carrier (zero intermodulation distortion on polyphonic synth chords)
 *  2) Continuous C1 Rosenberg-Klatt Glottal Volume Velocity Pulse (single-voice YIN/Fixed OR 8-voice MIDI)
 *     with Semitones (-24..+24), Cents (-100..+100), Pitch Bend, dynamic Rd spectral tilt,
 *     physiological micro-vibrato, and unvoiced vocal-fold abduction.
 */
class GlottalExciter
{
public:
    static constexpr int kMaxMidiVoices = 8;

    GlottalExciter()
    {
        setSampleRate(44100.0);
        reset();
    }

    void setSampleRate(double sampleRate)
    {
        fs_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;

        carrierLowSvf_.setCoeffs(320.0f, 0.707f, fs_);
        carrierHighSvf_.setCoeffs(2200.0f, 0.707f, fs_);
        carrierAirLpf_.setCoeffs(5600.0f, 0.707f, fs_);
        carrierAirLpf2_.setCoeffs(5600.0f, 0.707f, fs_);

        glottalTiltSvf_.setCoeffs(850.0f, 0.65f, fs_);
        aspirationSvf_.setCoeffs(1450.0f, 0.90f, fs_);
        sibilantSvf_.setCoeffs(4500.0f, 2.10f, fs_);
        plosiveSvf_.setCoeffs(1850.0f, 1.30f, fs_);

        bandAgcCoeff_    = static_cast<float>(1.0 - std::exp(-1.0 / (0.028 * fs_)));
        envFollowCoeff_  = static_cast<float>(1.0 - std::exp(-1.0 / (0.008 * fs_)));
        voicingSlew_     = static_cast<float>(1.0 - std::exp(-1.0 / (0.012 * fs_)));
        midiAttackCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.005 * fs_)));
        midiReleaseCoeff_= static_cast<float>(1.0 - std::exp(-1.0 / (0.035 * fs_)));
        accentDecayCoeff_= static_cast<float>(1.0 - std::exp(-1.0 / (0.022 * fs_)));
        ccSmoothCoeff_   = static_cast<float>(1.0 - std::exp(-1.0 / (0.010 * fs_)));
        tiltStepSamples_ = std::max(1, static_cast<int>(std::round(fs_ * 0.0007)));
        setGlideTimeMs(monoGlideMs_);
    }

    void reset()
    {
        carrierLowSvf_.reset();
        carrierHighSvf_.reset();
        carrierAirLpf_.reset();
        carrierAirLpf2_.reset();
        glottalTiltSvf_.reset();
        aspirationSvf_.reset();
        sibilantSvf_.reset();
        plosiveSvf_.reset();
        lowEnv_ = 0.02f;
        midEnv_ = 0.02f;
        highEnv_ = 0.02f;
        rmsEnv_ = 0.0f;
        voicedSmoothed_ = 1.0f;
        glottalPhase_ = 0.0f;
        subPhase_ = 0.0f;
        vibratoPhase_ = 0.0f;
        noisePhase_ = 0.0f;
        noisePrev_ = 0.0f;
        noiseCurr_ = 0.0f;
        tiltCounter_ = 0;
        rngState_ = 0x517CC1B7u;
        for (auto& v : midiVoices_)
            v = MidiVoiceState{};
        midiAgeCounter_ = 0;
        pitchBendNorm_ = 0.0f;
        modWheelTarget_ = 0.0f;
        modWheelSmoothed_ = 0.0f;
        expressionTarget_ = 1.0f;
        expressionSmoothed_ = 1.0f;
        portamentoCcEnabled_ = true;
        sustainPedalDown_ = false;
        heldStackCount_ = 0;
        sustainedNotes_.fill(false);
        monoTargetHeld_ = false;
        monoCurrentSemis_ = 0.0f;
        monoTargetSemis_ = 0.0f;
        monoEnv_ = 0.0f;
        monoPhase_ = 0.0f;
        monoSubPhase_ = 0.0f;
        monoAccentEnv_ = 0.0f;
    }

    void setMonoParameters(MonoPriority priority, float glideMs, bool legato, bool retrigger)
    {
        monoPriority_  = priority;
        monoLegato_    = legato;
        monoRetrigger_ = retrigger;

        if (std::abs(glideMs - lastParamGlideMs_) > 0.01f)
        {
            lastParamGlideMs_ = glideMs;
            setGlideTimeMs(glideMs);
        }
    }

    void setGlideTimeMs(float glideMs)
    {
        monoGlideMs_ = std::clamp(glideMs, 0.0f, 1000.0f);
        if (monoGlideMs_ <= 0.5f)
            monoGlideCoeff_ = 1.0f;
        else
            monoGlideCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / ((monoGlideMs_ * 0.001) * fs_)));
    }

    void setPortamentoTimeCC(int cc5Value7Bit)
    {
        float norm = static_cast<float>(std::clamp(cc5Value7Bit, 0, 127)) / 127.0f;
        // Musical exponential curve matching UI slider (0 .. 500 ms)
        setGlideTimeMs(500.0f * std::pow(norm, 2.22f));
    }

    void setPortamentoOnCC(bool on)
    {
        portamentoCcEnabled_ = on;
    }

    void setSustainPedal(bool down)
    {
        if (sustainPedalDown_ && !down)
        {
            // Release all notes that were only held by sustain pedal
            for (int n = 0; n < 128; ++n)
            {
                if (sustainedNotes_[static_cast<size_t>(n)])
                {
                    sustainedNotes_[static_cast<size_t>(n)] = false;
                    releasePolyAndMonoNote(n);
                }
            }
        }
        sustainPedalDown_ = down;
    }

    void noteOn(int midiNote, float velocity)
    {
        if (midiNote < 0 || midiNote > 127)
            return;

        sustainedNotes_[static_cast<size_t>(midiNote)] = false;

        // --- Update Monophonic Stack ---
        const bool wasEmpty = (heldStackCount_ == 0 && monoEnv_ < 0.01f);
        // Remove if already present, then push to back (tracks Last-Note order)
        for (int i = 0; i < heldStackCount_; ++i)
        {
            if (heldStack_[static_cast<size_t>(i)].note == midiNote)
            {
                for (int j = i; j < heldStackCount_ - 1; ++j)
                    heldStack_[static_cast<size_t>(j)] = heldStack_[static_cast<size_t>(j + 1)];
                --heldStackCount_;
                break;
            }
        }
        if (heldStackCount_ < kMaxHeldNotes)
            heldStack_[static_cast<size_t>(heldStackCount_++)] = { midiNote, velocity };
        else
        {
            for (int j = 0; j < kMaxHeldNotes - 1; ++j)
                heldStack_[static_cast<size_t>(j)] = heldStack_[static_cast<size_t>(j + 1)];
            heldStack_[kMaxHeldNotes - 1] = { midiNote, velocity };
        }

        const int prevTargetNote = static_cast<int>(std::round(monoTargetSemis_)) + 69;
        updateMonoTargetFromStack();
        const int newTargetNote = static_cast<int>(std::round(monoTargetSemis_)) + 69;

        if (wasEmpty && monoLegato_)
        {
            // Legato mode: first staccato note jumps directly to pitch without portamento scoop
            monoCurrentSemis_ = monoTargetSemis_;
        }

        if (wasEmpty || (!monoLegato_ && newTargetNote != prevTargetNote) || monoRetrigger_)
        {
            if (!monoLegato_ || wasEmpty)
                monoAccentEnv_ = 1.0f;
            if (monoRetrigger_ && !wasEmpty)
            {
                monoPhase_ = 0.0f;
                monoSubPhase_ = 0.0f;
                monoAccentEnv_ = 1.0f;
            }
        }

        // --- Update Polyphonic Voices ---
        for (auto& v : midiVoices_)
        {
            if (v.midiNote == midiNote)
            {
                v.held = true;
                v.age = ++midiAgeCounter_;
                return;
            }
        }

        int bestIdx = 0;
        uint32_t oldestAge = UINT32_MAX;
        for (int i = 0; i < kMaxMidiVoices; ++i)
        {
            if (midiVoices_[static_cast<size_t>(i)].env < 0.001f && !midiVoices_[static_cast<size_t>(i)].held)
            {
                bestIdx = i;
                break;
            }
            if (!midiVoices_[static_cast<size_t>(i)].held && midiVoices_[static_cast<size_t>(i)].age < oldestAge)
            {
                oldestAge = midiVoices_[static_cast<size_t>(i)].age;
                bestIdx = i;
            }
        }
        if (midiVoices_[static_cast<size_t>(bestIdx)].held)
        {
            oldestAge = UINT32_MAX;
            for (int i = 0; i < kMaxMidiVoices; ++i)
            {
                if (midiVoices_[static_cast<size_t>(i)].age < oldestAge)
                {
                    oldestAge = midiVoices_[static_cast<size_t>(i)].age;
                    bestIdx = i;
                }
            }
        }

        auto& slot = midiVoices_[static_cast<size_t>(bestIdx)];
        slot.midiNote = midiNote;
        slot.held = true;
        slot.phase = 0.0f;
        slot.subPhase = 0.0f;
        slot.age = ++midiAgeCounter_;
    }

    void noteOff(int midiNote)
    {
        if (midiNote < 0 || midiNote > 127)
            return;

        if (sustainPedalDown_)
        {
            sustainedNotes_[static_cast<size_t>(midiNote)] = true;
            return;
        }
        releasePolyAndMonoNote(midiNote);
    }

    void allNotesOff()
    {
        sustainPedalDown_ = false;
        sustainedNotes_.fill(false);
        heldStackCount_ = 0;
        monoTargetHeld_ = false;
        for (auto& v : midiVoices_)
            v.held = false;
    }

    void setPitchBendNormalized(float norm)
    {
        pitchBendNorm_ = std::clamp(norm, -1.0f, 1.0f);
    }

    void setModWheelNormalized(float norm)
    {
        modWheelTarget_ = std::clamp(norm, 0.0f, 1.0f);
    }

    void setExpressionNormalized(float norm)
    {
        expressionTarget_ = std::clamp(norm, 0.0f, 1.0f);
    }

    float getExpressionSmoothed() const { return expressionSmoothed_; }

    void setVibratoAndBendParameters(float pbRangeSemis, float vibRateHz, float vibDepthCents, float modWheelVibCents)
    {
        pitchBendRangeSemis_ = std::clamp(pbRangeSemis, 1.0f, 24.0f);
        vibratoRateHz_       = std::clamp(vibRateHz, 0.2f, 15.0f);
        vibDepthCents_       = std::clamp(vibDepthCents, 0.0f, 150.0f);
        modWheelVibCents_    = std::clamp(modWheelVibCents, 0.0f, 250.0f);
    }

    int getActiveMidiVoiceCount() const
    {
        int count = 0;
        for (const auto& v : midiVoices_)
            if (v.held || v.env > 0.01f)
                ++count;
        return count;
    }

    ExcitationSignals processSample(float monoIn,
                                    const CorticalFrame& cortex,
                                    const BrocaModel& model,
                                    float sourceMorph,
                                    float consonantCrisp,
                                    float userZ4Knob = 0.0f,
                                    PitchMode pitchMode = PitchMode::AutoYinOrMidi,
                                    float pitchSemitones = 0.0f,
                                    float pitchCents = 0.0f)
    {
        userZ4SemitoneKnob_ = userZ4Knob;

        if (!std::isfinite(monoIn))
            monoIn = 0.0f;

        float airLp, airBp, airHp;
        carrierAirLpf_.process(monoIn, airLp, airBp, airHp);
        float airLp2, airBp2, airHp2;
        carrierAirLpf2_.process(airLp, airLp2, airBp2, airHp2);
        monoIn = airLp2;

        float absIn = std::abs(monoIn);
        rmsEnv_ += envFollowCoeff_ * (absIn - rmsEnv_);

        // --- Path A: Clean 3-Band Spectral-Balanced Input Carrier ---
        float lowLp, lowBp, lowHp;
        carrierLowSvf_.process(monoIn, lowLp, lowBp, lowHp);
        float highLp, highBp, highHp;
        carrierHighSvf_.process(lowHp, highLp, highBp, highHp);

        lowEnv_  += bandAgcCoeff_ * (std::abs(lowLp)  - lowEnv_);
        midEnv_  += bandAgcCoeff_ * (std::abs(highLp) - midEnv_);
        highEnv_ += bandAgcCoeff_ * (std::abs(highHp) - highEnv_);

        float gate = std::clamp(rmsEnv_ * 28.0f, 0.0f, 1.0f);
        float targetEnv = rmsEnv_ + 1e-4f;
        float gLow  = std::clamp(targetEnv / (lowEnv_  * 1.15f + 0.010f), 0.55f, 1.55f);
        float gMid  = std::clamp(targetEnv / (midEnv_  * 1.25f + 0.008f), 0.50f, 1.65f);
        float gHigh = std::clamp(targetEnv / (highEnv_ * 1.35f + 0.008f), 0.45f, 1.50f);

        float carrierOut = gate * (0.52f * lowLp * gLow + 0.38f * highLp * gMid + 0.28f * highHp * gHigh);

        // --- Path B: C1 Rosenberg-Klatt Glottal Flow (Auto YIN / Polyphonic MIDI / Mono MIDI / Fixed) ---
        vibratoPhase_ += vibratoRateHz_ / static_cast<float>(fs_);
        if (vibratoPhase_ >= 1.0f) vibratoPhase_ -= 1.0f;
        modWheelSmoothed_   += ccSmoothCoeff_ * (modWheelTarget_ - modWheelSmoothed_);
        expressionSmoothed_ += ccSmoothCoeff_ * (expressionTarget_ - expressionSmoothed_);
        const float activeVibSemis = ((vibDepthCents_ + modWheelSmoothed_ * modWheelVibCents_) * 0.01f)
                                   * std::sin(2.0f * static_cast<float>(M_PI) * vibratoPhase_);

        // Expression (CC 11): low expression softens glottal closure (breathier/intimate), 1.0 = full projection
        float z5 = cortex.latents[5] - 1.25f * (1.0f - expressionSmoothed_);
        float effectiveRd = std::clamp(model.glottalRd - 0.30f * z5, 0.42f, 2.60f);
        float openQuotient = std::clamp(0.42f + 0.18f * effectiveRd, 0.38f, 0.88f);

        if (tiltCounter_ <= 0)
        {
            float tiltHz = std::clamp(2100.0f / std::pow(effectiveRd, 0.80f), 480.0f, 3400.0f);
            glottalTiltSvf_.setCoeffs(tiltHz, 0.65f, fs_);
            tiltCounter_ = tiltStepSamples_;
        }
        --tiltCounter_;

        float subDepth = std::clamp(model.subharmonicDepth + std::max(0.0f, z5 - 1.4f) * 0.14f, 0.0f, 0.75f);
        const float userPitchSemis = pitchSemitones + (pitchCents * 0.01f) + (pitchBendNorm_ * pitchBendRangeSemis_);

        // Update MIDI voice envelopes & check if MIDI voices are active
        float midiMix = 0.0f;
        float midiEnergySum = 0.0f;
        float midiOpenModSum = 0.0f;
        int soundingMidiVoices = 0;

        for (auto& v : midiVoices_)
        {
            float targetV = v.held ? 1.0f : 0.0f;
            float coeff = v.held ? midiAttackCoeff_ : midiReleaseCoeff_;
            v.env += coeff * (targetV - v.env);

            if (v.env > 0.001f && v.midiNote >= 0)
            {
                ++soundingMidiVoices;
                float noteSemis = static_cast<float>(v.midiNote - 69) + userPitchSemis + (userZ4SemitoneKnob_ * 4.0f) + activeVibSemis;
                float vf0 = std::clamp(440.0f * std::pow(2.0f, noteSemis / 12.0f), 32.0f, 1500.0f);

                v.phase += vf0 / static_cast<float>(fs_);
                if (v.phase >= 1.0f) v.phase -= 1.0f;
                v.subPhase += (0.5f * vf0) / static_cast<float>(fs_);
                if (v.subPhase >= 1.0f) v.subPhase -= 1.0f;

                float vg = computeRosenbergPulse(v.phase, openQuotient);
                if (subDepth > 0.005f)
                {
                    float sw = computeRosenbergPulse(v.subPhase, std::min(0.86f, openQuotient + 0.06f));
                    vg = (1.0f - 0.38f * subDepth) * vg + (0.58f * subDepth) * sw;
                }

                midiMix += vg * v.env;
                midiEnergySum += v.env;
                midiOpenModSum += ((v.phase < openQuotient) ? 0.90f : 0.35f) * v.env;
            }
            else if (!v.held)
            {
                v.env = 0.0f;
                v.midiNote = -1;
            }
        }

        const bool useMidiMono = (pitchMode == PitchMode::MidiMono);
        const bool useMidiPoly = (pitchMode == PitchMode::MidiPoly)
                              || (pitchMode == PitchMode::AutoYinOrMidi && soundingMidiVoices > 0);

        float glotRaw = 0.0f;
        float openMod = 0.60f;
        float midiGateGain = 1.0f;

        if (useMidiMono)
        {
            const float targetMonoEnv = monoTargetHeld_ ? 1.0f : 0.0f;
            const float coeff = monoTargetHeld_ ? midiAttackCoeff_ : midiReleaseCoeff_;
            monoEnv_ += coeff * (targetMonoEnv - monoEnv_);
            monoAccentEnv_ += accentDecayCoeff_ * (0.0f - monoAccentEnv_);

            if (monoEnv_ > 0.001f)
            {
                const float gCoeff = portamentoCcEnabled_ ? monoGlideCoeff_ : 1.0f;
                monoCurrentSemis_ += gCoeff * (monoTargetSemis_ - monoCurrentSemis_);
                const float totalSemis = monoCurrentSemis_ + userPitchSemis + (userZ4SemitoneKnob_ * 4.0f) + activeVibSemis;
                const float mf0 = std::clamp(440.0f * std::pow(2.0f, totalSemis / 12.0f), 32.0f, 1500.0f);

                monoPhase_ += mf0 / static_cast<float>(fs_);
                if (monoPhase_ >= 1.0f) monoPhase_ -= 1.0f;
                monoSubPhase_ += (0.5f * mf0) / static_cast<float>(fs_);
                if (monoSubPhase_ >= 1.0f) monoSubPhase_ -= 1.0f;

                glotRaw = computeRosenbergPulse(monoPhase_, openQuotient);
                if (subDepth > 0.005f)
                {
                    float sw = computeRosenbergPulse(monoSubPhase_, std::min(0.86f, openQuotient + 0.06f));
                    glotRaw = (1.0f - 0.38f * subDepth) * glotRaw + (0.58f * subDepth) * sw;
                }
                openMod = (monoPhase_ < openQuotient) ? 0.90f : 0.35f;
                midiGateGain = monoEnv_ * (1.0f + 0.18f * monoAccentEnv_);
            }
            else
            {
                glotRaw = 0.0f;
                midiGateGain = 0.0f;
            }
        }
        else if (useMidiPoly)
        {
            if (soundingMidiVoices > 0 && midiEnergySum > 0.001f)
            {
                // Energy-balanced polyphonic chord scaling (1 / sqrt(N))
                float polyNorm = 1.0f / std::sqrt(std::max(1.0f, midiEnergySum));
                glotRaw = midiMix * polyNorm;
                openMod = midiOpenModSum / midiEnergySum;
                midiGateGain = std::clamp(midiEnergySum, 0.0f, 1.0f);
            }
            else
            {
                // MidiGate mode with no keys held -> silent glottal path
                glotRaw = 0.0f;
                midiGateGain = 0.0f;
            }
        }
        else
        {
            float f0 = model.basePitchHz;
            if (pitchMode == PitchMode::AutoYinOrMidi)
            {
                const float lockWeight = std::clamp((cortex.pitchConfidence - 0.55f) / 0.30f, 0.0f, 1.0f);
                const float z4ShiftSemis = (1.0f - lockWeight) * (cortex.latents[4] * 3.5f)
                                         + lockWeight * (userZ4SemitoneKnob_ * 4.0f);
                const float totalSemis = z4ShiftSemis + userPitchSemis + cortex.phraseInflection + activeVibSemis;
                f0 = std::clamp(cortex.trackedPitchHz * std::pow(2.0f, totalSemis / 12.0f), 38.0f, 1400.0f);
            }
            else // PitchMode::Fixed
            {
                const float totalSemis = userPitchSemis + (userZ4SemitoneKnob_ * 4.0f) + activeVibSemis;
                f0 = std::clamp(model.basePitchHz * std::pow(2.0f, totalSemis / 12.0f), 38.0f, 1400.0f);
            }

            glottalPhase_ += f0 / static_cast<float>(fs_);
            if (glottalPhase_ >= 1.0f) glottalPhase_ -= 1.0f;
            subPhase_ += (0.5f * f0) / static_cast<float>(fs_);
            if (subPhase_ >= 1.0f) subPhase_ -= 1.0f;

            glotRaw = computeRosenbergPulse(glottalPhase_, openQuotient);
            if (subDepth > 0.005f)
            {
                float subWave = computeRosenbergPulse(subPhase_, std::min(0.86f, openQuotient + 0.06f));
                glotRaw = (1.0f - 0.38f * subDepth) * glotRaw + (0.58f * subDepth) * subWave;
            }
            openMod = (glottalPhase_ < openQuotient) ? 0.90f : 0.35f;
        }

        float gLp, gBp, gHp;
        glottalTiltSvf_.process(glotRaw, gLp, gBp, gHp);
        float crestBlend = std::clamp(0.55f - 0.18f * effectiveRd, 0.18f, 0.52f);
        float glotWarm = (1.0f - crestBlend) * gLp + crestBlend * glotRaw;

        // Clock-synced 22.05 kHz continuous turbulence noise source
        noisePhase_ += 22050.0f / static_cast<float>(fs_);
        while (noisePhase_ >= 1.0f)
        {
            noisePhase_ -= 1.0f;
            noisePrev_ = noiseCurr_;
            noiseCurr_ = nextWhiteNoise();
        }
        float white = (noisePrev_ + noisePhase_ * (noiseCurr_ - noisePrev_)) * 1.35f;

        float aspLp, aspBp, aspHp;
        aspirationSvf_.process(white, aspLp, aspBp, aspHp);
        float breathNoise = 0.55f * aspLp + 0.65f * aspBp;

        float targetVoiced = (1.0f - cortex.unvoicedRatio) * (1.0f - cortex.unvoicedRatio);
        voicedSmoothed_ += voicingSlew_ * (targetVoiced - voicedSmoothed_);

        float breathiness = std::clamp(model.aspirationLevel + std::max(0.0f, -z5) * 0.24f
                                     + 0.65f * (1.0f - voicedSmoothed_), 0.0f, 0.96f);
        float voicedGain  = voicedSmoothed_ * std::clamp(1.15f - 0.80f * model.aspirationLevel
                                                       - std::max(0.0f, -z5 - 0.6f) * 0.35f, 0.05f, 1.15f);

        float exprGain = 0.08f + 0.92f * (expressionSmoothed_ * expressionSmoothed_);
        float glottalSynthesized = rmsEnv_ * 2.35f * cortex.syllableGate * midiGateGain * exprGain
                                 * (voicedGain * glotWarm + breathiness * 1.45f * openMod * breathNoise);

        float morph = std::clamp(sourceMorph, 0.0f, 1.0f);
        float blendedGlottal = (1.0f - morph) * (carrierOut * 1.35f) + morph * glottalSynthesized;

        // --- Supraglottal Consonant / Sibilant Articulation ---
        float z3Pos = std::max(0.0f, cortex.latents[3]);
        float sibLp, sibBp, sibHp;
        sibilantSvf_.process(white, sibLp, sibBp, sibHp);

        float ploLp, ploBp, ploHp;
        plosiveSvf_.process(white, ploLp, ploBp, ploHp);

        float sibilantEnv = rmsEnv_ * (0.50f * cortex.unvoicedRatio + 0.15f * z3Pos);
        float plosiveEnv  = rmsEnv_ * std::min(1.0f, cortex.onsetTransient) * (0.32f + 0.14f * z3Pos);

        float crispScale = std::clamp(consonantCrisp, 0.0f, 2.0f) * model.sibilanceCrispness;
        float fricativeOut = crispScale * (0.95f * sibilantEnv * (sibilantSvf_.k * sibBp)
                                         + 0.85f * plosiveEnv  * (plosiveSvf_.k  * ploBp));

        ExcitationSignals out;
        out.glottalDrive = blendedGlottal;
        out.fricativeBypass = fricativeOut;
        out.voicedAmount = voicedSmoothed_;
        return out;
    }

private:
    static constexpr int kMaxHeldNotes = 16;

    void releasePolyAndMonoNote(int midiNote)
    {
        for (int i = 0; i < heldStackCount_; ++i)
        {
            if (heldStack_[static_cast<size_t>(i)].note == midiNote)
            {
                for (int j = i; j < heldStackCount_ - 1; ++j)
                    heldStack_[static_cast<size_t>(j)] = heldStack_[static_cast<size_t>(j + 1)];
                --heldStackCount_;
                break;
            }
        }
        updateMonoTargetFromStack();

        for (auto& v : midiVoices_)
        {
            if (v.midiNote == midiNote && v.held)
                v.held = false;
        }
    }

    void updateMonoTargetFromStack()
    {
        if (heldStackCount_ <= 0)
        {
            monoTargetHeld_ = false;
            return;
        }

        int chosenNote = heldStack_[static_cast<size_t>(heldStackCount_ - 1)].note; // Last
        if (monoPriority_ == MonoPriority::Low)
        {
            chosenNote = 127;
            for (int i = 0; i < heldStackCount_; ++i)
                chosenNote = std::min(chosenNote, heldStack_[static_cast<size_t>(i)].note);
        }
        else if (monoPriority_ == MonoPriority::High)
        {
            chosenNote = 0;
            for (int i = 0; i < heldStackCount_; ++i)
                chosenNote = std::max(chosenNote, heldStack_[static_cast<size_t>(i)].note);
        }

        monoTargetHeld_ = true;
        monoTargetSemis_ = static_cast<float>(chosenNote - 69);
    }

    static inline float computeRosenbergPulse(float phase, float oq)
    {
        if (phase >= oq)
            return 0.0f;

        const float u = phase / oq;
        const float oneMinusU = 1.0f - u;
        const float flowDeriv = u * oneMinusU * (2.0f - 4.0f * u + 1.6f * u * (3.0f - 5.0f * u));
        return flowDeriv * 3.6f;
    }

    inline float nextWhiteNoise()
    {
        rngState_ ^= rngState_ << 13;
        rngState_ ^= rngState_ >> 17;
        rngState_ ^= rngState_ << 5;
        return static_cast<float>(static_cast<int32_t>(rngState_)) * (1.0f / 2147483648.0f);
    }

    double fs_ = 44100.0;

    TptSvf carrierLowSvf_;
    TptSvf carrierHighSvf_;
    TptSvf carrierAirLpf_;
    TptSvf carrierAirLpf2_;
    TptSvf glottalTiltSvf_;
    TptSvf aspirationSvf_;
    TptSvf sibilantSvf_;
    TptSvf plosiveSvf_;

    float lowEnv_ = 0.02f;
    float midEnv_ = 0.02f;
    float highEnv_ = 0.02f;
    float rmsEnv_ = 0.0f;
    float voicedSmoothed_ = 1.0f;
    float bandAgcCoeff_ = 0.002f;
    float envFollowCoeff_ = 0.005f;
    float voicingSlew_ = 0.004f;
    float midiAttackCoeff_ = 0.005f;
    float midiReleaseCoeff_ = 0.0006f;
    float accentDecayCoeff_ = 0.001f;
    float ccSmoothCoeff_ = 0.002f;

    std::array<MidiVoiceState, kMaxMidiVoices> midiVoices_;
    uint32_t midiAgeCounter_ = 0;
    float pitchBendNorm_ = 0.0f;
    float pitchBendRangeSemis_ = 2.0f;
    float modWheelTarget_ = 0.0f;
    float modWheelSmoothed_ = 0.0f;
    float expressionTarget_ = 1.0f;
    float expressionSmoothed_ = 1.0f;
    float vibratoRateHz_ = 5.0f;
    float vibDepthCents_ = 12.0f;
    float modWheelVibCents_ = 60.0f;
    bool sustainPedalDown_ = false;
    std::array<bool, 128> sustainedNotes_ = { false };

    // Advanced Monophonic State
    std::array<HeldMidiNote, kMaxHeldNotes> heldStack_;
    int heldStackCount_ = 0;
    MonoPriority monoPriority_ = MonoPriority::Last;
    float lastParamGlideMs_ = -1.0f;
    float monoGlideMs_ = 0.0f;
    float monoGlideCoeff_ = 1.0f;
    bool portamentoCcEnabled_ = true;
    bool monoLegato_ = true;
    bool monoRetrigger_ = false;
    bool monoTargetHeld_ = false;
    float monoCurrentSemis_ = 0.0f;
    float monoTargetSemis_ = 0.0f;
    float monoEnv_ = 0.0f;
    float monoPhase_ = 0.0f;
    float monoSubPhase_ = 0.0f;
    float monoAccentEnv_ = 0.0f;

    float glottalPhase_ = 0.0f;
    float subPhase_ = 0.0f;
    float vibratoPhase_ = 0.0f;
    float userZ4SemitoneKnob_ = 0.0f;
    float noisePhase_ = 0.0f;
    float noisePrev_ = 0.0f;
    float noiseCurr_ = 0.0f;
    int tiltStepSamples_ = 32;
    int tiltCounter_ = 0;
    uint32_t rngState_ = 0x517CC1B7u;
};

} // namespace BrocaDSP
