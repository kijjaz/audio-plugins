#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>
#include "KeybedProfile88.h"

namespace FluxHarpDSP
{

/**
 * SharedHarpResonator:
 * Models the short, heavily damped mechanical knock of the wooden keystick striking the
 * pine keybed, balance/front rail felts, aluminum/wood harp frame, AND the physical
 * sustain-pedal push-rod & 88-damper-bar lift/drop sound for both the DI coils and the
 * external Acoustic Piano Microphone.
 */
class SharedHarpResonator
{
public:
    static constexpr int kNumKeybedModes = 4;
    static constexpr int kNumMutedHarpModes = 4;

    void prepare(double sampleRate)
    {
        sampleRate_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;
        dt_ = static_cast<float>(1.0 / sampleRate_);

        // 1. 4-Mode Pine Keybed & Oak Rail Structural Knock (Tight 10ms - 32ms decay, unpitched body)
        const float kbFreqs[kNumKeybedModes]  = { 58.0f, 114.0f, 198.0f, 335.0f };
        const float kbDecays[kNumKeybedModes] = { 0.032f, 0.022f, 0.014f, 0.009f };
        for (int i = 0; i < kNumKeybedModes; ++i)
        {
            float w = 2.0f * 3.14159265358979323846f * kbFreqs[i] * dt_;
            float r = std::exp(-dt_ / kbDecays[i]);
            kbCos_[i] = r * std::cos(w);
            kbSin_[i] = r * std::sin(w);
        }

        // 2. 4-Mode Felt-Damped Harp Rail & Grommet-Mounted Tonebar Bracket Modes
        const float mhFreqs[kNumMutedHarpModes]  = { 86.0f, 152.0f, 268.0f, 470.0f };
        const float mhDecays[kNumMutedHarpModes] = { 0.018f, 0.013f, 0.009f, 0.006f };
        for (int i = 0; i < kNumMutedHarpModes; ++i)
        {
            float w = 2.0f * 3.14159265358979323846f * mhFreqs[i] * dt_;
            float r = std::exp(-dt_ / mhDecays[i]);
            mhCos_[i] = r * std::cos(w);
            mhSin_[i] = r * std::sin(w);
        }

        // Short harp-rail propagation delay (~3.5 ms bass-to-treble travel time across wooden rail)
        int maxDelay = std::max(8, static_cast<int>(0.004 * sampleRate_));
        railDelayL_.assign(static_cast<size_t>(maxDelay), 0.0f);
        railDelayR_.assign(static_cast<size_t>(maxDelay), 0.0f);
        railDelayLen_ = maxDelay;

        // Shared pickup coil low-pass (~420 Hz warm thud filter so only low-mid woody knock passes into DI)
        coilLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 420.0f * dt_);

        // Sustain pedal damper-bar felt brush filter (~950 Hz airy felt whoosh)
        pedalBrushLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 1350.0f * dt_);
        pedalBrushHpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 280.0f * dt_);
        pedalBrushDecay_   = std::exp(-dt_ / 0.018f);

        reset();
    }

    void reset()
    {
        for (int i = 0; i < kNumKeybedModes; ++i)
            kbU_[i] = kbV_[i] = 0.0f;

        for (int i = 0; i < kNumMutedHarpModes; ++i)
            mhU_[i] = mhV_[i] = 0.0f;

        std::fill(railDelayL_.begin(), railDelayL_.end(), 0.0f);
        std::fill(railDelayR_.begin(), railDelayR_.end(), 0.0f);
        railWriteIdx_ = 0;
        coilLpL_ = 0.0f;
        coilLpR_ = 0.0f;
        lastHarpRailAccel_ = 0.0f;
        pedalBrushEnv_ = 0.0f;
        pedalBrushLp_ = 0.0f;
        pedalBrushHpX1_ = pedalBrushHpY1_ = 0.0f;
        rngState_ = 0x517CC1B7u;
        lastStruckNote_ = 60;
        lastStruckPan_  = 0.0f;
    }

    /**
     * Called on the instant a wooden key bottoms out on the front-rail felt or hammer hits the harp.
     */
    void injectWoodenKeyImpact(int midiNote,
                               float impactEnergy,
                               const KeyPhysicalProfile& profile,
                               float unevennessAmt)
    {
        float woodMass  = 1.0f + unevennessAmt * (profile.woodMassRatio - 1.0f);
        float woodStiff = 1.0f + unevennessAmt * (profile.woodStiffnessRatio - 1.0f);

        float normKey = static_cast<float>(std::max(21, std::min(108, midiNote)) - 21) / 87.0f;
        float bassWeight = 1.20f - 0.45f * normKey;

        float e = impactEnergy * woodMass;
        kbV_[0] += e * 0.48f * bassWeight;
        kbV_[1] += e * 0.38f * woodStiff;
        kbV_[2] += e * 0.25f * (0.7f + 0.5f * normKey);
        kbV_[3] += e * 0.14f * woodStiff;

        // Also excite the heavily-damped harp-bracket modes (decays in <18 ms)
        mhV_[0] += e * 0.32f * bassWeight;
        mhV_[1] += e * 0.24f * woodStiff;
        mhV_[2] += e * 0.16f;
        mhV_[3] += e * 0.10f;

        lastStruckNote_ = midiNote;
        lastStruckPan_  = profile.panPosition;
    }

    /**
     * Physical sustain-pedal push-rod & 88-key aluminum damper bar movement!
     * Pedal-down lifts all 88 felt dampers off the tines/reeds; pedal-up drops the felt bar back.
     * Strictly scaled by pedalNoiseLevel (0% = completely silent on both DI and Mic!).
     */
    void triggerSustainPedalAction(bool pedalDown, float pedalNoiseLevel = 0.45f)
    {
        float pLvl = std::max(0.0f, std::min(1.0f, pedalNoiseLevel));
        if (pLvl <= 0.0005f)
            return;

        float thump = (pedalDown ? 0.26f : 0.32f) * pLvl;
        kbV_[0] += thump * 0.45f;
        kbV_[1] += thump * 0.30f;
        mhV_[0] += thump * 0.25f;
        mhV_[1] += thump * 0.18f;
        pedalBrushEnv_ = std::max(pedalBrushEnv_, (pedalDown ? 0.48f : 0.62f) * pLvl);
    }

    void processSample(bool /*sustainPedalDown*/,
                       float keyWoodLevel,
                       float sympatheticLevel,
                       float pedalNoiseLevel,
                       float& outDiL,
                       float& outDiR,
                       float& outMicMechL,
                       float& outMicMechR)
    {
        // 1. Advance 4-mode Pine Keybed & Oak Rail knock (decays in ~15-32 ms)
        float plateDispl = 0.0f;
        float plateVel   = 0.0f;
        const float kbWeights[kNumKeybedModes] = { 0.45f, 0.35f, 0.22f, 0.12f };

        for (int i = 0; i < kNumKeybedModes; ++i)
        {
            float u = kbU_[i];
            float v = kbV_[i];
            float uNext = kbCos_[i] * u - kbSin_[i] * v;
            float vNext = kbSin_[i] * u + kbCos_[i] * v;
            kbU_[i] = uNext;
            kbV_[i] = vNext;
            plateDispl += uNext * kbWeights[i];
            plateVel   += vNext * kbWeights[i];
        }

        // 2. Advance 4-mode Felt-Damped Harp Bracket knock (decays in ~6-18 ms, zero pitched ringing!)
        float harpKnockL = 0.0f;
        float harpKnockR = 0.0f;
        for (int i = 0; i < kNumMutedHarpModes; ++i)
        {
            float u = mhU_[i];
            float v = mhV_[i];
            float uNext = mhCos_[i] * u - mhSin_[i] * v;
            float vNext = mhSin_[i] * u + mhCos_[i] * v;
            mhU_[i] = uNext;
            mhV_[i] = vNext;
            if ((i & 1) == 0)
                harpKnockL += vNext * 0.35f;
            else
                harpKnockR += vNext * 0.35f;
        }

        // Export instantaneous brief mechanical displacement for pickup-gap modulation of held voices
        lastHarpRailAccel_ = (plateDispl * 0.6f + (harpKnockL + harpKnockR) * 0.4f) * keyWoodLevel;

        // 3. Propagate single-reflection wave along the wooden harp rail
        float panL = 0.707f * (1.0f - 0.65f * lastStruckPan_);
        float panR = 0.707f * (1.0f + 0.65f * lastStruckPan_);

        int readIdxL = (railWriteIdx_ + 1) % railDelayLen_;
        int readIdxR = (railWriteIdx_ + railDelayLen_ / 2) % railDelayLen_;
        float delayedRailL = railDelayL_[static_cast<size_t>(readIdxL)];
        float delayedRailR = railDelayR_[static_cast<size_t>(readIdxR)];

        railDelayL_[static_cast<size_t>(railWriteIdx_)] = (plateDispl + harpKnockL) * panL;
        railDelayR_[static_cast<size_t>(railWriteIdx_)] = (plateDispl + harpKnockR) * panR;
        if (++railWriteIdx_ >= railDelayLen_)
            railWriteIdx_ = 0;

        // 4. Shared Harp Pickup Coil Low-Pass Filter (warm, tight low-mid pickup thump into DI)
        float rawPickupL = delayedRailL * 0.45f + harpKnockL * 0.55f;
        float rawPickupR = delayedRailR * 0.45f + harpKnockR * 0.55f;

        coilLpL_ = (1.0f - coilLpCoeff_) * rawPickupL + coilLpCoeff_ * coilLpL_;
        coilLpR_ = (1.0f - coilLpCoeff_) * rawPickupR + coilLpCoeff_ * coilLpR_;

        float woodScale = keyWoodLevel * 0.45f;
        float harpPickupScale = std::max(sympatheticLevel, pedalNoiseLevel * 0.85f) * 0.42f;

        outDiL += plateDispl * panL * (woodScale + pedalNoiseLevel * 0.18f) + coilLpL_ * (woodScale * 0.45f + harpPickupScale);
        outDiR += plateDispl * panR * (woodScale + pedalNoiseLevel * 0.18f) + coilLpR_ * (woodScale * 0.45f + harpPickupScale);

        // 5. Sustain Pedal Damper-Bar Felt Brush + Acoustic Wooden Case Thock into External Microphone
        float pedalAir = 0.0f;
        if (pedalBrushEnv_ > 0.0003f)
        {
            rngState_ ^= rngState_ << 13;
            rngState_ ^= rngState_ >> 17;
            rngState_ ^= rngState_ << 5;
            float n = (static_cast<float>(rngState_ & 0x00FFFFFFu) / static_cast<float>(0x00800000u)) - 1.0f;
            pedalBrushLp_ = (1.0f - pedalBrushLpCoeff_) * (n * pedalBrushEnv_) + pedalBrushLpCoeff_ * pedalBrushLp_;
            float hp = pedalBrushLp_ - pedalBrushHpX1_ + pedalBrushHpCoeff_ * pedalBrushHpY1_;
            pedalBrushHpX1_ = pedalBrushLp_;
            pedalBrushHpY1_ = hp;
            pedalAir = hp * 0.16f;
            pedalBrushEnv_ *= pedalBrushDecay_;
        }

        // Acoustic wood & rail body radiated directly into the room air (picked up by Acoustic Mic)
        outMicMechL += (plateVel * 0.30f + delayedRailL * 0.35f) * panL + pedalAir * 0.85f;
        outMicMechR += (plateVel * 0.30f + delayedRailR * 0.35f) * panR + pedalAir * 0.85f;
    }

    float getLastHarpRailAccel() const { return lastHarpRailAccel_; }
    int   getLastStruckNote() const    { return lastStruckNote_; }

private:
    double sampleRate_ = 44100.0;
    float  dt_ = 1.0f / 44100.0f;

    float kbCos_[kNumKeybedModes] = { 1.0f };
    float kbSin_[kNumKeybedModes] = { 0.0f };
    float kbU_[kNumKeybedModes]   = { 0.0f };
    float kbV_[kNumKeybedModes]   = { 0.0f };

    float mhCos_[kNumMutedHarpModes] = { 1.0f };
    float mhSin_[kNumMutedHarpModes] = { 1.0f };
    float mhU_[kNumMutedHarpModes]   = { 0.0f };
    float mhV_[kNumMutedHarpModes]   = { 0.0f };

    std::vector<float> railDelayL_;
    std::vector<float> railDelayR_;
    int railDelayLen_ = 256;
    int railWriteIdx_ = 0;

    float coilLpCoeff_ = 0.85f;
    float coilLpL_ = 0.0f;
    float coilLpR_ = 0.0f;

    uint32_t rngState_ = 0x517CC1B7u;
    float pedalBrushEnv_ = 0.0f;
    float pedalBrushDecay_ = 0.99f;
    float pedalBrushLpCoeff_ = 0.8f;
    float pedalBrushHpCoeff_ = 0.95f;
    float pedalBrushLp_ = 0.0f;
    float pedalBrushHpX1_ = 0.0f, pedalBrushHpY1_ = 0.0f;

    float lastHarpRailAccel_ = 0.0f;
    int   lastStruckNote_ = 60;
    float lastStruckPan_  = 0.0f;
};

} // namespace FluxHarpDSP
