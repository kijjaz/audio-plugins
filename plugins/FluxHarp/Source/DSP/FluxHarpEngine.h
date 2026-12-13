#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <vector>
#include "KeybedProfile88.h"
#include "CantileverVoice.h"
#include "SharedHarpResonator.h"

namespace FluxHarpDSP
{

class FluxHarpEngine
{
public:
    static constexpr int kMaxVoices = 32;
    static constexpr int kScopeSize = 256;

    FluxHarpEngine()
    {
        setSampleRate(44100.0);
    }

    void setSampleRate(double sampleRate)
    {
        sampleRate_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;
        dt_ = static_cast<float>(1.0 / sampleRate_);

        for (auto& v : voices_)
            v.prepare(sampleRate_);

        sharedHarp_.prepare(sampleRate_);

        // 1. Sample-rate-invariant delay buffers for studio spring/room ambience
        double rateScale = sampleRate_ / 44100.0;
        const int baseDelays[4] = { 613, 947, 1361, 1879 };
        for (int i = 0; i < 4; ++i)
        {
            delayLens_[i] = std::max(16, static_cast<int>(std::round(baseDelays[i] * rateScale)));
            delayBufs_[i].assign(static_cast<size_t>(delayLens_[i]), 0.0f);
            delayIdx_[i] = 0;
            dampState_[i] = 0.0f;
        }

        // 2. Sample-rate-invariant Analog BBD Stereo Chorus buffer (~24 ms capacity)
        chorusBufLen_ = std::max(64, static_cast<int>(std::ceil(0.024 * sampleRate_)) + 4);
        chorusBufL_.assign(static_cast<size_t>(chorusBufLen_), 0.0f);
        chorusBufR_.assign(static_cast<size_t>(chorusBufLen_), 0.0f);
        chorusWriteIdx_ = 0;
        chorusLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 3900.0f * dt_);

        // 3. Sample-rate-invariant Stereo Acoustic Mic Time-of-Flight (Haas ITD ~0.56 ms) & Case Early Reflection (~1.85 ms)
        micItdSamples_ = std::max(2, static_cast<int>(std::round(0.00056 * sampleRate_)));
        micCaseReflSamples_ = std::max(4, static_cast<int>(std::round(0.00185 * sampleRate_)));
        micItdLtoR_.assign(static_cast<size_t>(micItdSamples_), 0.0f);
        micItdRtoL_.assign(static_cast<size_t>(micItdSamples_), 0.0f);
        micCaseBufL_.assign(static_cast<size_t>(micCaseReflSamples_), 0.0f);
        micCaseBufR_.assign(static_cast<size_t>(micCaseReflSamples_), 0.0f);
        micItdIdx_ = 0;
        micCaseIdx_ = 0;
        micShadowLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 3400.0f * dt_);
        micHpCoeff_       = std::exp(-2.0f * 3.14159265358979323846f * 85.0f * dt_);
        micTiltLpCoeff_   = std::exp(-2.0f * 3.14159265358979323846f * 1350.0f * dt_);

        dampCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 2600.0f * dt_);
        preampSmoothCoeff_   = std::exp(-2.0f * 3.14159265358979323846f * 4200.0f * dt_);
        fetSmoothCoeff_      = std::exp(-2.0f * 3.14159265358979323846f * 11500.0f * dt_);
        suitcaseConeLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 3100.0f * dt_);
        suitcaseCabHpCoeff_  = std::exp(-2.0f * 3.14159265358979323846f * 68.0f * dt_);
        tapeHeadLpCoeff_     = std::exp(-2.0f * 3.14159265358979323846f * 4300.0f * dt_);
        tapeBufLen_          = std::max(32, static_cast<int>(std::ceil(0.010 * sampleRate_)) + 4);
        tapeBufL_.assign(static_cast<size_t>(tapeBufLen_), 0.0f);
        tapeBufR_.assign(static_cast<size_t>(tapeBufLen_), 0.0f);
        tapeWriteIdx_ = 0;

        // Sample-rate-invariant per-sample parameter smoothers (~6.5 ms slew, ~10 ms master trim, ~5.0 ms mode crossfade)
        paramSmoothCoeff_ = std::exp(-dt_ / 0.0065f);
        trimSmoothCoeff_  = std::exp(-dt_ / 0.0100f);
        modeFadeCoeff_    = std::exp(-dt_ / 0.0050f);
        polyAtkCoeff_     = std::exp(-dt_ / 0.00012f);
        polyRelCoeff_     = std::exp(-dt_ / 0.1400f);

        updateToneFilters(bassBoost_, midEq_, bellTreble_);
        reset();
    }

    void reset()
    {
        uint32_t baseHash = KeybedProfile88::userSeedToMasterHash(keybed_.getUserSeed());
        for (int i = 0; i < kMaxVoices; ++i)
        {
            voices_[static_cast<size_t>(i)].reset();
            voices_[static_cast<size_t>(i)].seedStrikeRng(baseHash ^ (static_cast<uint32_t>(i + 1) * 0x85EBCA6Bu));
        }

        sharedHarp_.reset();

        sustainPedalDown_ = false;
        lastTriggeredVoice_ = 0;
        lfoPhase_ = 0.0f;
        chorusPhase_ = 0.0f;
        phaserPhase_ = 0.0f;
        tapeWowPhase_ = 0.0f;
        tapeFlutterPhase_ = 0.0f;
        lampStateL_ = 0.5f;
        lampStateR_ = 0.5f;
        preampSmoothL_ = 0.0f;
        preampSmoothR_ = 0.0f;
        chorusLpL_ = 0.0f;
        chorusLpR_ = 0.0f;
        phaserFbL_ = 0.0f;
        phaserFbR_ = 0.0f;
        for (int s = 0; s < 4; ++s)
        {
            phaserStateL_[s] = 0.0f;
            phaserStateR_[s] = 0.0f;
        }
        std::fill(tapeBufL_.begin(), tapeBufL_.end(), 0.0f);
        std::fill(tapeBufR_.begin(), tapeBufR_.end(), 0.0f);
        tapeWriteIdx_ = 0;

        lowShelfIc1L_  = lowShelfIc2L_  = lowShelfIc1R_  = lowShelfIc2R_  = 0.0f;
        midPeakIc1L_   = midPeakIc2L_   = midPeakIc1R_   = midPeakIc2R_   = 0.0f;
        highShelfIc1L_ = highShelfIc2L_ = highShelfIc1R_ = highShelfIc2R_ = 0.0f;

        for (int i = 0; i < 4; ++i)
        {
            std::fill(delayBufs_[i].begin(), delayBufs_[i].end(), 0.0f);
            delayIdx_[i] = 0;
            dampState_[i] = 0.0f;
        }

        std::fill(chorusBufL_.begin(), chorusBufL_.end(), 0.0f);
        std::fill(chorusBufR_.begin(), chorusBufR_.end(), 0.0f);
        chorusWriteIdx_ = 0;

        std::fill(micItdLtoR_.begin(), micItdLtoR_.end(), 0.0f);
        std::fill(micItdRtoL_.begin(), micItdRtoL_.end(), 0.0f);
        std::fill(micCaseBufL_.begin(), micCaseBufL_.end(), 0.0f);
        std::fill(micCaseBufR_.begin(), micCaseBufR_.end(), 0.0f);
        micItdIdx_ = 0;
        micCaseIdx_ = 0;
        micShadowL_ = micShadowR_ = 0.0f;
        micHpX1L_ = micHpY1L_ = micHpX1R_ = micHpY1R_ = 0.0f;
        micTiltLpL_ = micTiltLpR_ = 0.0f;
        cabHpX1L_ = cabHpY1L_ = cabHpX1R_ = cabHpY1R_ = 0.0f;
        for (int m = 0; m < 4; ++m)
            preampStateL_[m] = preampStateR_[m] = 0.0f;
        prevPreampModel_ = preampModel_;
        preampXfade_ = 1.0f;
        smoothPolyLoad_ = 0.0f;
        snapSmoothersOnNextBlock_ = true;

        for (auto& a : keyActivity_)
            a = 0.0f;
        for (auto& m : lastModeAmps_)
            m.store(0.0f, std::memory_order_relaxed);
        lastOutPeakL_.store(0.0f, std::memory_order_relaxed);
        lastOutPeakR_.store(0.0f, std::memory_order_relaxed);
    }

    // --- Parameter Setters ---
    void setTransducerModel(int modelIdx)
    {
        int clamped = std::max(0, std::min(15, modelIdx));
        voiceParams_.model = static_cast<TransducerModel>(clamped);
    }

    void setPickupModel(int pickupIdx)
    {
        int clamped = std::max(0, std::min(6, pickupIdx));
        voiceParams_.pickupModel = static_cast<PickupModel>(clamped);
    }

    void setVelocityCurve(int curveIdx)
    {
        velCurveMode_ = std::max(0, std::min(4, curveIdx));
    }

    void setInharmAlgo(int algoIdx)
    {
        voiceParams_.inharmAlgo = std::max(0, std::min(5, algoIdx));
    }

    void setPmRatio(int ratioIdx)
    {
        voiceParams_.pmRatio = std::max(0, std::min(7, ratioIdx));
    }

    void setPickupDistance(float val)   { voiceParams_.pickupDistance   = std::max(0.0f, std::min(1.0f, val)); }
    void setPickupSymmetry(float val)   { voiceParams_.pickupSymmetry   = std::max(0.0f, std::min(1.0f, val)); }
    void setCoilInductance(float val)   { voiceParams_.coilInductance   = std::max(0.0f, std::min(1.0f, val)); }
    void setChimeLevel(float val)       { voiceParams_.chimeLevel       = std::max(0.0f, std::min(1.0f, val)); }
    void setBellDecay(float val)        { voiceParams_.bellDecay        = std::max(0.0f, std::min(1.0f, val)); }
    void setInharmonicity(float val)    { voiceParams_.inharmonicity    = std::max(0.0f, std::min(1.0f, val)); }
    void setStrikePosition(float val)   { voiceParams_.strikePosition   = std::max(0.0f, std::min(1.0f, val)); }
    void setPmMix(float val)            { voiceParams_.pmMix            = std::max(0.0f, std::min(1.0f, val)); }
    void setPmIndex(float val)          { voiceParams_.pmIndex          = std::max(0.0f, std::min(1.0f, val)); }
    void setVelToLevel(float val)       { voiceParams_.velToLevel       = std::max(0.0f, std::min(1.0f, val)); }
    void setVelToTone(float val)        { voiceParams_.velToTone        = std::max(0.0f, std::min(1.0f, val)); }
    void setVelToBell(float val)        { voiceParams_.velToBell        = std::max(0.0f, std::min(1.0f, val)); }
    void setVelToAction(float val)      { voiceParams_.velToAction      = std::max(0.0f, std::min(1.0f, val)); }
    void setKeyWoodLevel(float val)     { voiceParams_.keyWoodLevel     = std::max(0.0f, std::min(1.0f, val)); }
    void setHammerHardness(float val)   { voiceParams_.hammerHardness   = std::max(0.0f, std::min(1.0f, val)); }
    void setUnevenness(float val)       { voiceParams_.unevenness       = std::max(0.0f, std::min(1.0f, val)); }
    void setStrikeJitter(float val)     { voiceParams_.strikeJitter     = std::max(0.0f, std::min(1.0f, val)); }
    void setTonebarSustain(float val)   { voiceParams_.tonebarSustain   = std::max(0.0f, std::min(1.0f, val)); }
    void setReleaseTime(float val)      { voiceParams_.releaseTime      = std::max(0.0f, std::min(1.0f, val)); }
    void setBloomThreshold(float val)   { voiceParams_.bloomThreshold   = std::max(0.0f, std::min(1.0f, val)); }
    void setDamperNoiseLevel(float val) { voiceParams_.damperNoiseLevel = std::max(0.0f, std::min(1.0f, val)); }
    void setPedalNoiseLevel(float val)  { voiceParams_.pedalNoiseLevel  = std::max(0.0f, std::min(1.0f, val)); }
    void setA4TuningHz(float hz)        { voiceParams_.a4TuningHz       = std::max(415.0f, std::min(466.0f, hz)); }
    float getA4TuningHz() const         { return voiceParams_.a4TuningHz; }
    void setOutputSoftClip(bool enable) { outputSoftClip_ = enable; }
    bool isOutputSoftClip() const       { return outputSoftClip_; }

    void setReedRandomSeed(int userSeed, int styleIdx = 0)
    {
        int clampedSeed  = std::max(1, std::min(9999, userSeed));
        int clampedStyle = std::max(0, std::min(3, styleIdx));
        auto style = static_cast<ReedVarianceStyle>(clampedStyle);

        if (clampedSeed != keybed_.getUserSeed() || style != keybed_.getVarianceStyle())
        {
            keybed_.setSeedAndStyle(clampedSeed, style);
            uint32_t baseHash = KeybedProfile88::userSeedToMasterHash(clampedSeed);
            for (int i = 0; i < kMaxVoices; ++i)
            {
                auto& v = voices_[static_cast<size_t>(i)];
                if (!v.isActive())
                    v.seedStrikeRng(baseHash ^ (static_cast<uint32_t>(i + 1) * 0x85EBCA6Bu));
                else
                    v.setKeyProfile(keybed_.getProfile(v.getMidiNote()));
            }
        }
    }

    void setAcousticMic(float level01, float movements01, float faintAir01, bool stereoPair, float micToneTilt = 0.0f)
    {
        micLevel_     = std::max(0.0f, std::min(1.0f, level01));
        micMovements_ = std::max(0.0f, std::min(1.0f, movements01));
        micAir_       = std::max(0.0f, std::min(1.0f, faintAir01));
        micStereo_    = stereoPair;
        micTone_      = std::max(-1.0f, std::min(1.0f, micToneTilt));
    }

    void setPreampModel(int modelIdx)   { preampModel_ = std::max(0, std::min(3, modelIdx)); }
    void setPreampDrive(float val)      { preampDrive_ = std::max(0.0f, std::min(1.0f, val)); }
    void setPhaserMix(float val)        { phaserMix_   = std::max(0.0f, std::min(1.0f, val)); }
    void setStereoWidth(float val)      { stereoWidth_ = std::max(0.0f, std::min(1.5f, val)); }

    void setToneControls(float bassBoostNorm, float bellTrebleNorm, float midEqNorm = 0.0f)
    {
        bassBoost_  = std::max(-1.0f, std::min(1.0f, bassBoostNorm));
        midEq_      = std::max(-1.0f, std::min(1.0f, midEqNorm));
        bellTreble_ = std::max(-1.0f, std::min(1.0f, bellTrebleNorm));
    }

    void setVibrato(float rateHz, float depth01, float stereoSpread01)
    {
        vibRateHz_ = std::max(0.2f, std::min(14.0f, rateHz));
        vibDepth_  = std::max(0.0f, std::min(1.0f, depth01));
        vibStereo_ = std::max(0.0f, std::min(1.0f, stereoSpread01));
    }

    void setChorusMix(float val)        { chorusMix_ = std::max(0.0f, std::min(1.0f, val)); }
    void setRoomMix(float val)          { roomMix_ = std::max(0.0f, std::min(1.0f, val)); }
    void setMasterTrimDb(float db)      { masterTrimLinear_ = std::pow(10.0f, db / 20.0f); }

    const VoiceParameters& getVoiceParameters() const { return voiceParams_; }
    const KeybedProfile88& getKeybedProfile88() const { return keybed_; }
    int   getReedSeed() const          { return keybed_.getUserSeed(); }
    int   getReedVarianceStyle() const { return static_cast<int>(keybed_.getVarianceStyle()); }
    float getMicLevel() const          { return micLevel_; }
    bool  isMicStereo() const          { return micStereo_; }
    int   getPreampModel() const       { return preampModel_; }
    float getPreampDrive() const       { return preampDrive_; }
    float getPhaserMix() const         { return phaserMix_; }
    float getBassBoost() const         { return bassBoost_; }
    float getMidEq() const             { return midEq_; }
    float getBellTreble() const        { return bellTreble_; }

    // --- MIDI Events ---
    void noteOn(int midiNote, float velocity01)
    {
        if (midiNote < 0 || midiNote > 127)
            return;

        if (velocity01 <= 0.0001f)
        {
            noteOff(midiNote);
            return;
        }

        // Apply user Touch / Velocity Feel curve (governs BOTH reed dynamics AND key-on mechanical noises!)
        float shapedVel = std::max(0.01f, std::min(1.0f, velocity01));
        switch (velCurveMode_)
        {
            case 0: shapedVel = std::pow(shapedVel, 0.65f); break; // Light Touch (Easy Bark & Action)
            case 1: break;                                         // Natural Physical Touch (1.00)
            case 2: shapedVel = std::pow(shapedVel, 1.38f); break; // Heavy Weighted Touch
            case 3: shapedVel = std::pow(shapedVel, 1.78f); break; // Delicate pp (Whisper-Quiet Soft Touch)
            case 4: shapedVel = std::pow(shapedVel, 0.48f); break; // Firm Punchy (Fast Full Bark)
            default: break;
        }

        int targetIdx = findVoiceForNote(midiNote);
        const auto& profile = keybed_.getProfile(midiNote);
        voices_[static_cast<size_t>(targetIdx)].noteOn(midiNote, shapedVel, voiceParams_, profile);

        lastTriggeredVoice_ = targetIdx;
        lastMidiNote_.store(midiNote, std::memory_order_relaxed);
        lastVelocity_.store(shapedVel, std::memory_order_relaxed);
        keyActivity_[static_cast<size_t>(midiNote)] = std::max(0.25f, shapedVel);
    }

    void noteOff(int midiNote)
    {
        for (auto& v : voices_)
        {
            if (v.isActive() && v.getMidiNote() == midiNote && v.isKeyHeld())
                v.noteOff(sustainPedalDown_);
        }
    }

    void setSustainPedal(bool down)
    {
        bool wasDown = sustainPedalDown_;
        sustainPedalDown_ = down;
        if (wasDown != down)
        {
            // Physical sustain-pedal rod & 88-key damper bar lift/drop mechanical sound!
            sharedHarp_.triggerSustainPedalAction(down, voiceParams_.pedalNoiseLevel);
        }
        if (wasDown && !down)
        {
            for (auto& v : voices_)
            {
                if (v.isActive())
                    v.releaseFromSustainPedal();
            }
        }
    }

    void allNotesOff()
    {
        sustainPedalDown_ = false;
        for (auto& v : voices_)
            v.noteOff(false);
    }

    // --- Audio Rendering ---
    void processBlock(float* outL, float* outR, int numSamples)
    {
        if (numSamples <= 0)
            return;

        // 1. Update live parameters on all active voices so turning knobs works immediately!
        for (auto& v : voices_)
        {
            if (v.isActive())
                v.updateLiveParameters(voiceParams_);
        }

        // Decay key activity array for UI
        float keyDecay = std::exp(-static_cast<float>(numSamples) * dt_ * 3.5f);
        for (auto& k : keyActivity_)
            k *= keyDecay;

        // Snap smoothers on the very first block after reset() so preset loads & offline renders start exact
        if (snapSmoothersOnNextBlock_)
        {
            sMicLevel_      = micLevel_;
            sMicMovements_  = micMovements_;
            sMicAir_        = micAir_;
            sMicTone_       = micTone_;
            sPreampDrive_   = preampDrive_;
            sPhaserMix_     = phaserMix_;
            sBassBoost_     = bassBoost_;
            sMidEq_         = midEq_;
            sBellTreble_    = bellTreble_;
            sVibRateHz_     = vibRateHz_;
            sVibDepth_      = vibDepth_;
            sVibStereo_     = vibStereo_;
            sChorusMix_     = chorusMix_;
            sRoomMix_       = roomMix_;
            sStereoWidth_   = stereoWidth_;
            sMasterTrim_    = masterTrimLinear_;
            sOutputClip_    = outputSoftClip_ ? 1.0f : 0.0f;
            activePreampModel_ = preampModel_;
            prevPreampModel_   = preampModel_;
            preampXfade_ = 1.0f;
            updateToneFilters(sBassBoost_, sMidEq_, sBellTreble_);
            snapSmoothersOnNextBlock_ = false;
        }

        // Incandescent optocoupler filament thermal time constant (~8.5 ms lag)
        float lampAlpha = 1.0f - std::exp(-dt_ / 0.0085f);
        const float oneMinusSmooth = 1.0f - paramSmoothCoeff_;
        float blockPeakL = 0.0f;
        float blockPeakR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            // Advance per-sample parameter smoothers (zero clicks, zero zipper noise on live drags & automation!)
            sMicLevel_     += oneMinusSmooth * (micLevel_         - sMicLevel_);
            sMicMovements_ += oneMinusSmooth * (micMovements_     - sMicMovements_);
            sMicAir_       += oneMinusSmooth * (micAir_           - sMicAir_);
            sMicTone_      += oneMinusSmooth * (micTone_          - sMicTone_);
            sPreampDrive_  += oneMinusSmooth * (preampDrive_      - sPreampDrive_);
            sPhaserMix_    += oneMinusSmooth * (phaserMix_        - sPhaserMix_);
            sVibRateHz_    += oneMinusSmooth * (vibRateHz_        - sVibRateHz_);
            sVibDepth_     += oneMinusSmooth * (vibDepth_         - sVibDepth_);
            sVibStereo_    += oneMinusSmooth * (vibStereo_        - sVibStereo_);
            sChorusMix_    += oneMinusSmooth * (chorusMix_        - sChorusMix_);
            sRoomMix_      += oneMinusSmooth * (roomMix_          - sRoomMix_);
            sStereoWidth_  += oneMinusSmooth * (stereoWidth_      - sStereoWidth_);
            sMasterTrim_   += (1.0f - trimSmoothCoeff_) * (masterTrimLinear_ - sMasterTrim_);
            sOutputClip_   += oneMinusSmooth * ((outputSoftClip_ ? 1.0f : 0.0f) - sOutputClip_);

            if (std::abs(bassBoost_ - sBassBoost_) > 1e-4f
             || std::abs(midEq_ - sMidEq_) > 1e-4f
             || std::abs(bellTreble_ - sBellTreble_) > 1e-4f)
            {
                sBassBoost_  += oneMinusSmooth * (bassBoost_  - sBassBoost_);
                sMidEq_      += oneMinusSmooth * (midEq_      - sMidEq_);
                sBellTreble_ += oneMinusSmooth * (bellTreble_ - sBellTreble_);
                updateToneFilters(sBassBoost_, sMidEq_, sBellTreble_);
            }

            const float micMovScale = sMicMovements_ * 0.96f;
            const float micAirScale = sMicAir_ * 1.32f;
            const bool  micActive   = (sMicLevel_ > 0.0002f);

            float diConsoleGain = 1.0f;
            float micConsoleGain = 0.0f;
            if (micActive)
            {
                if (sMicLevel_ <= 0.55f)
                {
                    float t = sMicLevel_ / 0.55f;
                    diConsoleGain  = 1.0f - 0.12f * t;
                    micConsoleGain = 0.78f * t;
                }
                else
                {
                    float t = (sMicLevel_ - 0.55f) / 0.45f;
                    diConsoleGain  = 0.88f - 0.64f * t;
                    micConsoleGain = 0.78f + 0.44f * t;
                }
            }

            float sumDiL = 0.0f;
            float sumDiR = 0.0f;

            // Acoustic Microphone accumulators (direct capsule L/R + inter-mic Haas crossfeed)
            float micDirectL = 0.0f;
            float micDirectR = 0.0f;
            float micCrossLtoR = 0.0f;
            float micCrossRtoL = 0.0f;

            CantileverVoice::TelemetrySample tele;
            bool capturedTele = false;

            float harpRailAccel = sharedHarp_.getLastHarpRailAccel();
            int   lastStruckKey = sharedHarp_.getLastStruckNote();
            float rawPolyLoad   = 0.0f;

            for (int vIdx = 0; vIdx < kMaxVoices; ++vIdx)
            {
                auto& v = voices_[static_cast<size_t>(vIdx)];
                if (!v.isActive())
                    continue;
                rawPolyLoad += v.getPolyphonicBusLoad();

                if (std::abs(harpRailAccel) > 1e-6f)
                    v.injectSharedHarpThud(lastStruckKey, harpRailAccel, voiceParams_.damperNoiseLevel);

                float voiceHarpImpulse = 0.0f;
                CantileverVoice::MicAcousticSample vMic;
                if (vIdx == lastTriggeredVoice_)
                {
                    v.renderSample(voiceParams_, sumDiL, sumDiR, voiceHarpImpulse, vMic, &tele);
                    capturedTele = true;
                }
                else
                {
                    v.renderSample(voiceParams_, sumDiL, sumDiR, voiceHarpImpulse, vMic, nullptr);
                }

                if (micActive)
                {
                    float pointAcoustic = vMic.movements * micMovScale + vMic.faintReed * micAirScale;
                    if (micStereo_)
                    {
                        // Spaced AB / ORTF Stereo Pair above Bass (-0.35) & Treble (+0.35) harp sections
                        float normPan = std::max(-1.0f, std::min(1.0f, vMic.keyPan * 1.65f));
                        float nearL = std::max(0.08f, 0.72f - 0.58f * normPan);
                        float nearR = std::max(0.08f, 0.72f + 0.58f * normPan);
                        micDirectL += pointAcoustic * nearL;
                        micDirectR += pointAcoustic * nearR;

                        // Far-capsule acoustic travel path (~0.56 ms ITD across harp width)
                        if (normPan < 0.0f)
                            micCrossLtoR += pointAcoustic * (-normPan) * 0.34f;
                        else
                            micCrossRtoL += pointAcoustic * (normPan) * 0.34f;
                    }
                    else
                    {
                        // Single Center Cardioid Overhead Condenser (Mono)
                        float cardioidAxis = 1.0f - 0.18f * (vMic.keyPan * vMic.keyPan);
                        float centerMono = pointAcoustic * cardioidAxis * 0.78f;
                        micDirectL += centerMono;
                        micDirectR += centerMono;
                    }
                }

                if (voiceHarpImpulse > 0.0001f)
                {
                    int note = v.getMidiNote();
                    sharedHarp_.injectWoodenKeyImpact(note,
                                                     voiceHarpImpulse,
                                                     keybed_.getProfile(note),
                                                     voiceParams_.unevenness);
                }
            }

            // Advance Shared 88-Key Harp Frame, Keybed Plate & Sustain Pedal Damper-Bar Mechanics
            float sharedMicMechL = 0.0f;
            float sharedMicMechR = 0.0f;
            sharedHarp_.processSample(sustainPedalDown_,
                                      voiceParams_.keyWoodLevel,
                                      voiceParams_.damperNoiseLevel,
                                      voiceParams_.pedalNoiseLevel,
                                      sumDiL,
                                      sumDiR,
                                      sharedMicMechL,
                                      sharedMicMechR);

            if (capturedTele)
            {
                lastDisplacementY_.store(tele.displacementY, std::memory_order_relaxed);
                lastAirGapX_.store(tele.airGapX, std::memory_order_relaxed);
                lastFlux_.store(tele.magneticFlux, std::memory_order_relaxed);
                lastBloom_.store(tele.bodyBloom, std::memory_order_relaxed);
                lastHammerPos_.store(tele.hammerPos, std::memory_order_relaxed);
                lastHammerContact_.store(tele.hammerInContact, std::memory_order_relaxed);
                lastBarkDrive_.store(tele.barkDrive, std::memory_order_relaxed);
                for (int m = 0; m < CantileverVoice::kNumModes; ++m)
                    lastModeAmps_[static_cast<size_t>(m)].store(tele.modeAmps[m], std::memory_order_relaxed);

                int w = scopeWriteIdx_.load(std::memory_order_relaxed);
                scopeDisp_[static_cast<size_t>(w)] = tele.displacementY;
                scopeEmf_[static_cast<size_t>(w)]  = tele.inducedEmf;
                scopeWriteIdx_.store((w + 1) & (kScopeSize - 1), std::memory_order_relaxed);
            }
            else
            {
                // Decay stored modal energies cleanly to zero once all voices stop ringing
                for (int m = 0; m < CantileverVoice::kNumModes; ++m)
                {
                    float prev = lastModeAmps_[static_cast<size_t>(m)].load(std::memory_order_relaxed);
                    if (prev > 1e-5f)
                        lastModeAmps_[static_cast<size_t>(m)].store(prev * 0.996f, std::memory_order_relaxed);
                }
            }

            // Passive 88-Key Harp Bus Impedance Loading: 1..4 notes = 1.000x (100% untouched!),
            // while massive 8..16-note ff cluster chords scale linearly (0% THD!) to stay < 0 dBFS without tanh limiting!
            if (rawPolyLoad > smoothPolyLoad_)
                smoothPolyLoad_ = polyAtkCoeff_ * smoothPolyLoad_ + (1.0f - polyAtkCoeff_) * rawPolyLoad;
            else
                smoothPolyLoad_ = polyRelCoeff_ * smoothPolyLoad_ + (1.0f - polyRelCoeff_) * rawPolyLoad;

            const float excessPolyLoad = std::max(0.0f, smoothPolyLoad_ - 3.60f);
            const float polyBusGain    = (excessPolyLoad > 0.0f)
                ? (1.0f / std::sqrt(1.0f + 0.88f * excessPolyLoad))
                : 1.0f;

            sumDiL       *= polyBusGain;
            sumDiR       *= polyBusGain;
            micDirectL   *= polyBusGain;
            micDirectR   *= polyBusGain;
            micCrossLtoR *= polyBusGain;
            micCrossRtoL *= polyBusGain;

            // =========================================================================
            // PATH A: INTERNAL ELECTRIC PIANO DI -> PREAMP CIRCUIT -> EQ -> VIBRATO -> CHORUS
            // =========================================================================
            float cleanL = sumDiL * 0.52f;
            float cleanR = sumDiR * 0.52f;

            float preL = cleanL;
            float preR = cleanR;
            float satBlend = sPreampDrive_ * sPreampDrive_;

            // Keep vintage tape ring buffer hot for click-free circuit switching
            tapeBufL_[static_cast<size_t>(tapeWriteIdx_)] = cleanL;
            tapeBufR_[static_cast<size_t>(tapeWriteIdx_)] = cleanR;

            // Advance tape LFO continuously so switching to Tape never jumps phase
            tapeWowPhase_     += 2.0f * 3.14159265358979323846f * 0.64f * dt_;
            tapeFlutterPhase_ += 2.0f * 3.14159265358979323846f * 4.35f * dt_;
            if (tapeWowPhase_ >= 6.283185307179586f)     tapeWowPhase_ -= 6.283185307179586f;
            if (tapeFlutterPhase_ >= 6.283185307179586f) tapeFlutterPhase_ -= 6.283185307179586f;

            auto evalPreampCircuit = [&](int model, float& outPL, float& outPR) {
                if (model == 1)
                {
                    float driveMult = 1.0f + 1.55f * satBlend;
                    float makeup = 1.0f / (1.0f + 0.36f * satBlend);
                    float bias = 0.14f * satBlend;
                    float dL = std::tanh(cleanL * driveMult + bias) - std::tanh(bias);
                    float dR = std::tanh(cleanR * driveMult + bias) - std::tanh(bias);
                    preampStateL_[1] = (1.0f - fetSmoothCoeff_) * dL + fetSmoothCoeff_ * preampStateL_[1];
                    preampStateR_[1] = (1.0f - fetSmoothCoeff_) * dR + fetSmoothCoeff_ * preampStateR_[1];
                    outPL = ((1.0f - satBlend) * cleanL + satBlend * preampStateL_[1] * makeup) * 1.03f;
                    outPR = ((1.0f - satBlend) * cleanR + satBlend * preampStateR_[1] * makeup) * 1.03f;
                }
                else if (model == 2)
                {
                    float driveMult = 1.15f + 2.95f * satBlend;
                    float makeup = 1.0f / (1.06f + 0.62f * satBlend);
                    float dL = std::tanh(cleanL * driveMult + 0.05f * satBlend) - std::tanh(0.05f * satBlend);
                    float dR = std::tanh(cleanR * driveMult + 0.05f * satBlend) - std::tanh(0.05f * satBlend);
                    preampStateL_[2] = (1.0f - suitcaseConeLpCoeff_) * dL + suitcaseConeLpCoeff_ * preampStateL_[2];
                    preampStateR_[2] = (1.0f - suitcaseConeLpCoeff_) * dR + suitcaseConeLpCoeff_ * preampStateR_[2];
                    float cabL = preampStateL_[2] - cabHpX1L_ + suitcaseCabHpCoeff_ * cabHpY1L_;
                    cabHpX1L_ = preampStateL_[2];
                    cabHpY1L_ = cabL;
                    float cabR = preampStateR_[2] - cabHpX1R_ + suitcaseCabHpCoeff_ * cabHpY1R_;
                    cabHpX1R_ = preampStateR_[2];
                    cabHpY1R_ = cabR;
                    outPL = cabL * makeup * 0.95f;
                    outPR = cabR * makeup * 0.95f;
                }
                else if (model == 3)
                {
                    float driftAmt = 0.25f + 0.75f * sPreampDrive_;
                    float modSecL = 0.0028f + (0.00055f * std::sin(tapeWowPhase_) + 0.00012f * std::sin(tapeFlutterPhase_)) * driftAmt;
                    float modSecR = 0.0028f + (0.00055f * std::sin(tapeWowPhase_ + 0.45f) + 0.00012f * std::cos(tapeFlutterPhase_)) * driftAmt;
                    float tInL = readRingInterp(tapeBufL_, tapeWriteIdx_, tapeBufLen_, modSecL * static_cast<float>(sampleRate_));
                    float tInR = readRingInterp(tapeBufR_, tapeWriteIdx_, tapeBufLen_, modSecR * static_cast<float>(sampleRate_));
                    float driveMult = 1.12f + 2.55f * satBlend;
                    float makeup = 1.0f / (1.02f + 0.56f * satBlend);
                    float dL = std::tanh(tInL * driveMult + 0.04f * satBlend) - std::tanh(0.04f * satBlend);
                    float dR = std::tanh(tInR * driveMult + 0.04f * satBlend) - std::tanh(0.04f * satBlend);
                    preampStateL_[3] = (1.0f - tapeHeadLpCoeff_) * dL + tapeHeadLpCoeff_ * preampStateL_[3];
                    preampStateR_[3] = (1.0f - tapeHeadLpCoeff_) * dR + tapeHeadLpCoeff_ * preampStateR_[3];
                    outPL = preampStateL_[3] * makeup * 1.04f;
                    outPR = preampStateR_[3] * makeup * 1.04f;
                }
                else
                {
                    float driveMult = 1.0f + 2.4f * satBlend;
                    float makeup = 1.0f / (1.0f + 0.55f * satBlend);
                    float drivenL = std::tanh(cleanL * driveMult + 0.08f * satBlend) - std::tanh(0.08f * satBlend);
                    float drivenR = std::tanh(cleanR * driveMult + 0.08f * satBlend) - std::tanh(0.08f * satBlend);
                    preampStateL_[0] = (1.0f - preampSmoothCoeff_) * drivenL + preampSmoothCoeff_ * preampStateL_[0];
                    preampStateR_[0] = (1.0f - preampSmoothCoeff_) * drivenR + preampSmoothCoeff_ * preampStateR_[0];
                    outPL = (1.0f - satBlend) * cleanL + satBlend * preampStateL_[0] * makeup;
                    outPR = (1.0f - satBlend) * cleanR + satBlend * preampStateR_[0] * makeup;
                }
            };

            if (preampModel_ != activePreampModel_)
            {
                prevPreampModel_   = activePreampModel_;
                activePreampModel_ = preampModel_;
                preampXfade_       = 0.0f;
            }

            evalPreampCircuit(activePreampModel_, preL, preR);
            if (preampXfade_ < 0.999f)
            {
                float oldL = 0.0f, oldR = 0.0f;
                evalPreampCircuit(prevPreampModel_, oldL, oldR);
                preampXfade_ = std::min(1.0f, preampXfade_ + dt_ / 0.014f); // 14 ms true dual-circuit crossfade!
                preL = oldL * (1.0f - preampXfade_) + preL * preampXfade_;
                preR = oldR * (1.0f - preampXfade_) + preR * preampXfade_;
            }

            if (++tapeWriteIdx_ >= tapeBufLen_)
                tapeWriteIdx_ = 0;

            // 3-Band Tone Stack (Bass 115 Hz + Mid Bite 850 Hz + Bell Air 1.45 kHz)
            float eqL = processLowShelf(preL, lowShelfIc1L_, lowShelfIc2L_);
            float eqR = processLowShelf(preR, lowShelfIc1R_, lowShelfIc2R_);
            eqL = processMidPeak(eqL, midPeakIc1L_, midPeakIc2L_);
            eqR = processMidPeak(eqR, midPeakIc1R_, midPeakIc2R_);
            eqL = processHighShelf(eqL, highShelfIc1L_, highShelfIc2L_);
            eqR = processHighShelf(eqR, highShelfIc1R_, highShelfIc2R_);

            // 70s 4-Stage Optical All-Pass Phaser (Sample-rate-invariant TPT stages + smooth mix)
            if (sPhaserMix_ > 0.0002f)
            {
                phaserPhase_ += 2.0f * 3.14159265358979323846f * 0.42f * dt_;
                if (phaserPhase_ >= 6.283185307179586f)
                    phaserPhase_ -= 6.283185307179586f;

                float lfoL = 0.5f + 0.5f * std::sin(phaserPhase_);
                float lfoR = 0.5f + 0.5f * std::sin(phaserPhase_ + 0.65f);
                float fApL = 240.0f * std::pow(8.8f, lfoL); // 240 Hz .. 2112 Hz
                float fApR = 240.0f * std::pow(8.8f, lfoR);

                float gL = std::tan(3.14159265358979323846f * std::min(fApL, static_cast<float>(sampleRate_ * 0.40)) * dt_);
                float gR = std::tan(3.14159265358979323846f * std::min(fApR, static_cast<float>(sampleRate_ * 0.40)) * dt_);
                float kL = gL / (1.0f + gL);
                float kR = gR / (1.0f + gR);

                float xL = eqL + std::tanh(phaserFbL_ * 0.42f) * 0.46f;
                float xR = eqR + std::tanh(phaserFbR_ * 0.42f) * 0.46f;
                for (int s = 0; s < 4; ++s)
                {
                    float vL = kL * (xL - phaserStateL_[s]);
                    float lpL = vL + phaserStateL_[s];
                    phaserStateL_[s] = lpL + vL;
                    xL = 2.0f * lpL - xL;

                    float vR = kR * (xR - phaserStateR_[s]);
                    float lpR = vR + phaserStateR_[s];
                    phaserStateR_[s] = lpR + vR;
                    xR = 2.0f * lpR - xR;
                }
                phaserFbL_ = xL;
                phaserFbR_ = xR;

                eqL = eqL * (1.0f - 0.36f * sPhaserMix_) + xL * (0.58f * sPhaserMix_);
                eqR = eqR * (1.0f - 0.36f * sPhaserMix_) + xR * (0.58f * sPhaserMix_);
            }
            else if (std::abs(phaserFbL_) > 1e-6f || std::abs(phaserFbR_) > 1e-6f)
            {
                phaserFbL_ = phaserFbR_ = 0.0f;
                for (int s = 0; s < 4; ++s)
                    phaserStateL_[s] = phaserStateR_[s] = 0.0f;
            }

            // Incandescent Optocoupler Stereo Panning Vibrato / Vari-Tremolo (smooth depth & zero-click engage!)
            if (sVibDepth_ > 0.0002f)
            {
                lfoPhase_ += 2.0f * 3.14159265358979323846f * sVibRateHz_ * dt_;
                if (lfoPhase_ >= 6.283185307179586f)
                    lfoPhase_ -= 6.283185307179586f;

                float phaseOffset = sVibStereo_ * 3.14159265358979323846f;
                float rawL = 0.5f + 0.5f * std::sin(lfoPhase_);
                float rawR = 0.5f + 0.5f * std::sin(lfoPhase_ + phaseOffset);

                lampStateL_ += lampAlpha * (rawL - lampStateL_);
                lampStateR_ += lampAlpha * (rawR - lampStateR_);

                float modGainL = (1.0f - 0.82f * sVibDepth_) + (1.05f * sVibDepth_) * lampStateL_;
                float modGainR = (1.0f - 0.82f * sVibDepth_) + (1.05f * sVibDepth_) * lampStateR_;
                eqL *= modGainL;
                eqR *= modGainR;
            }
            else
            {
                lampStateL_ += lampAlpha * (0.5f - lampStateL_);
                lampStateR_ += lampAlpha * (0.5f - lampStateR_);
            }

            // Analog BBD Quadrature Stereo Chorus (Always advance write ring buffer to prevent clicks on dial-in)
            chorusBufL_[static_cast<size_t>(chorusWriteIdx_)] = eqL;
            chorusBufR_[static_cast<size_t>(chorusWriteIdx_)] = eqR;
            if (sChorusMix_ > 0.0002f)
            {
                chorusPhase_ += 2.0f * 3.14159265358979323846f * 0.58f * dt_;
                if (chorusPhase_ >= 6.283185307179586f)
                    chorusPhase_ -= 6.283185307179586f;

                float centerSamples = 0.0068f * static_cast<float>(sampleRate_);
                float depthSamples  = 0.0019f * static_cast<float>(sampleRate_);
                float dL = centerSamples + depthSamples * std::sin(chorusPhase_);
                float dR = centerSamples + depthSamples * std::cos(chorusPhase_);

                float wetChL = readChorusInterp(chorusBufR_, dL); // Subtle stereo cross-pollinated BBD width
                float wetChR = readChorusInterp(chorusBufL_, dR);

                chorusLpL_ = (1.0f - chorusLpCoeff_) * wetChL + chorusLpCoeff_ * chorusLpL_;
                chorusLpR_ = (1.0f - chorusLpCoeff_) * wetChR + chorusLpCoeff_ * chorusLpR_;

                float dryScale = 1.0f - 0.26f * sChorusMix_;
                float wetScale = 0.66f * sChorusMix_;
                eqL = eqL * dryScale + chorusLpL_ * wetScale;
                eqR = eqR * dryScale + chorusLpR_ * wetScale;
            }
            if (++chorusWriteIdx_ >= chorusBufLen_)
                chorusWriteIdx_ = 0;

            // =========================================================================
            // PATH B: EXTERNAL ACOUSTIC PIANO MICROPHONE (MONO OR STEREO)
            // =========================================================================
            float micFinalL = 0.0f;
            float micFinalR = 0.0f;
            if (micActive)
            {
                if (micStereo_)
                {
                    float delayedFromL = micItdLtoR_[static_cast<size_t>(micItdIdx_)];
                    float delayedFromR = micItdRtoL_[static_cast<size_t>(micItdIdx_)];
                    micItdLtoR_[static_cast<size_t>(micItdIdx_)] = micCrossLtoR;
                    micItdRtoL_[static_cast<size_t>(micItdIdx_)] = micCrossRtoL;
                    if (++micItdIdx_ >= micItdSamples_)
                        micItdIdx_ = 0;

                    micShadowR_ = (1.0f - micShadowLpCoeff_) * delayedFromL + micShadowLpCoeff_ * micShadowR_;
                    micShadowL_ = (1.0f - micShadowLpCoeff_) * delayedFromR + micShadowLpCoeff_ * micShadowL_;

                    micFinalL = micDirectL + micShadowL_ + sharedMicMechL * micMovScale;
                    micFinalR = micDirectR + micShadowR_ + sharedMicMechR * micMovScale;
                }
                else
                {
                    float sharedMono = 0.5f * (sharedMicMechL + sharedMicMechR) * micMovScale;
                    float monoMic = micDirectL + sharedMono;
                    micFinalL = monoMic;
                    micFinalR = monoMic;
                }

                // Subtle wooden piano lid / harp case early acoustic reflection (~1.85 ms)
                float caseReflL = micCaseBufL_[static_cast<size_t>(micCaseIdx_)];
                float caseReflR = micCaseBufR_[static_cast<size_t>(micCaseIdx_)];
                micCaseBufL_[static_cast<size_t>(micCaseIdx_)] = micFinalL;
                micCaseBufR_[static_cast<size_t>(micCaseIdx_)] = micFinalR;
                if (++micCaseIdx_ >= micCaseReflSamples_)
                    micCaseIdx_ = 0;

                micFinalL += caseReflL * 0.22f;
                micFinalR += caseReflR * 0.22f;

                // Studio condenser 85 Hz low-cut & gentle capsule saturation protection
                float hpL = micFinalL - micHpX1L_ + micHpCoeff_ * micHpY1L_;
                micHpX1L_ = micFinalL;
                micHpY1L_ = hpL;
                float hpR = micFinalR - micHpX1R_ + micHpCoeff_ * micHpY1R_;
                micHpX1R_ = micFinalR;
                micHpY1R_ = hpR;

                // Acoustic Mic Tilt Voicing (sMicTone_ < 0: Close Warm Under-Lid Wood; sMicTone_ > 0: Open-Lid Air Shimmer)
                micTiltLpL_ = (1.0f - micTiltLpCoeff_) * hpL + micTiltLpCoeff_ * micTiltLpL_;
                micTiltLpR_ = (1.0f - micTiltLpCoeff_) * hpR + micTiltLpCoeff_ * micTiltLpR_;
                float airL = hpL - micTiltLpL_;
                float airR = hpR - micTiltLpR_;
                float lowGain  = 1.0f - 0.45f * sMicTone_;
                float highGain = 1.0f + 0.75f * sMicTone_;
                float voicedL = micTiltLpL_ * lowGain + airL * highGain;
                float voicedR = micTiltLpR_ * lowGain + airR * highGain;

                micFinalL = std::tanh(voicedL * 0.92f) * 0.62f;
                micFinalR = std::tanh(voicedR * 0.92f) * 0.62f;
            }

            // Combine DI Preamp Path + External Acoustic Piano Microphone
            float mixL = eqL * diConsoleGain + micFinalL * micConsoleGain;
            float mixR = eqR * diConsoleGain + micFinalR * micConsoleGain;

            // 4. Studio Room / Spring Ambience (smoothed mix + clean bypass flush)
            if (sRoomMix_ > 0.0002f)
            {
                float monoIn = 0.5f * (mixL + mixR);
                float d0 = delayBufs_[0][static_cast<size_t>(delayIdx_[0])];
                float d1 = delayBufs_[1][static_cast<size_t>(delayIdx_[1])];
                float d2 = delayBufs_[2][static_cast<size_t>(delayIdx_[2])];
                float d3 = delayBufs_[3][static_cast<size_t>(delayIdx_[3])];

                float sumD = 0.5f * (d0 + d1 + d2 + d3);
                float f0 = sumD - d0;
                float f1 = sumD - d1;
                float f2 = sumD - d2;
                float f3 = sumD - d3;

                float fb = 0.65f;
                float invals[4] = { monoIn + fb * f0, monoIn + fb * f1, -monoIn + fb * f2, -monoIn + fb * f3 };
                for (int c = 0; c < 4; ++c)
                {
                    dampState_[c] = (1.0f - dampCoeff_) * invals[c] + dampCoeff_ * dampState_[c];
                    delayBufs_[c][static_cast<size_t>(delayIdx_[c])] = dampState_[c];
                    if (++delayIdx_[c] >= delayLens_[c])
                        delayIdx_[c] = 0;
                }

                float wetL = 0.50f * (d0 + d2);
                float wetR = 0.50f * (d1 + d3);
                float wetScale = sRoomMix_ * 0.48f;
                mixL = mixL * (1.0f - 0.22f * sRoomMix_) + wetL * wetScale;
                mixR = mixR * (1.0f - 0.22f * sRoomMix_) + wetR * wetScale;
            }
            else
            {
                // Keep FDN delay lines zero-flushed while bypassed so dialing Reverb back in never bursts stale tails!
                for (int c = 0; c < 4; ++c)
                {
                    dampState_[c] = 0.0f;
                    delayBufs_[c][static_cast<size_t>(delayIdx_[c])] = 0.0f;
                    if (++delayIdx_[c] >= delayLens_[c])
                        delayIdx_[c] = 0;
                }
            }

            // 5. Mid-Side Stereo Harp Width & Smoothed Master Trim (Transparent DAW Float by default, optional Soft Limit)
            float mid  = 0.5f * (mixL + mixR);
            float side = 0.5f * (mixL - mixR) * sStereoWidth_;
            float finalL = (mid + side) * sMasterTrim_ * 0.85f;
            float finalR = (mid - side) * sMasterTrim_ * 0.85f;

            if (sOutputClip_ > 0.0001f)
            {
                float limL = (std::abs(finalL) > 0.95f) ? (0.95f * std::tanh(finalL / 0.95f)) : finalL;
                float limR = (std::abs(finalR) > 0.95f) ? (0.95f * std::tanh(finalR / 0.95f)) : finalR;
                finalL += sOutputClip_ * (limL - finalL);
                finalR += sOutputClip_ * (limR - finalR);
            }

            outL[i] = finalL;
            outR[i] = finalR;

            if (std::abs(finalL) > blockPeakL)
                blockPeakL = std::abs(finalL);
            if (std::abs(finalR) > blockPeakR)
                blockPeakR = std::abs(finalR);
        }

        lastOutPeakL_.store(blockPeakL, std::memory_order_relaxed);
        lastOutPeakR_.store(blockPeakR, std::memory_order_relaxed);
    }

    // --- UI Telemetry Accessors ---
    bool  isSustainPedalDown() const   { return sustainPedalDown_; }
    float getOutputPeakL() const       { return lastOutPeakL_.load(std::memory_order_relaxed); }
    float getOutputPeakR() const       { return lastOutPeakR_.load(std::memory_order_relaxed); }
    int   getLastMidiNote() const      { return lastMidiNote_.load(std::memory_order_relaxed); }
    float getLastVelocity() const      { return lastVelocity_.load(std::memory_order_relaxed); }
    float getLastDisplacementY() const { return lastDisplacementY_.load(std::memory_order_relaxed); }
    float getLastAirGapX() const       { return lastAirGapX_.load(std::memory_order_relaxed); }
    float getLastFlux() const          { return lastFlux_.load(std::memory_order_relaxed); }
    float getLastBloom() const         { return lastBloom_.load(std::memory_order_relaxed); }
    float getLastHammerPos() const     { return lastHammerPos_.load(std::memory_order_relaxed); }
    bool  getLastHammerContact() const { return lastHammerContact_.load(std::memory_order_relaxed); }
    float getLastBarkDrive() const     { return lastBarkDrive_.load(std::memory_order_relaxed); }
    float getLastModeAmp(int m) const
    {
        if (m < 0 || m >= CantileverVoice::kNumModes)
            return 0.0f;
        return lastModeAmps_[static_cast<size_t>(m)].load(std::memory_order_relaxed);
    }
    float getKeyActivity(int midiNote) const
    {
        if (midiNote < 0 || midiNote > 127)
            return 0.0f;
        return keyActivity_[static_cast<size_t>(midiNote)];
    }

    void copyScopeData(std::array<float, kScopeSize>& dispOut,
                       std::array<float, kScopeSize>& emfOut) const
    {
        int r = scopeWriteIdx_.load(std::memory_order_relaxed);
        for (int i = 0; i < kScopeSize; ++i)
        {
            int idx = (r + i) & (kScopeSize - 1);
            dispOut[static_cast<size_t>(i)] = scopeDisp_[static_cast<size_t>(idx)];
            emfOut[static_cast<size_t>(i)]  = scopeEmf_[static_cast<size_t>(idx)];
        }
    }

private:
    static float readRingInterp(const std::vector<float>& buf, int writeIdx, int bufLen, float delaySamples)
    {
        float readPos = static_cast<float>(writeIdx) - delaySamples;
        while (readPos < 0.0f)
            readPos += static_cast<float>(bufLen);
        int idx0 = static_cast<int>(readPos) % bufLen;
        int idx1 = (idx0 + 1) % bufLen;
        float frac = readPos - std::floor(readPos);
        return buf[static_cast<size_t>(idx0)] * (1.0f - frac) + buf[static_cast<size_t>(idx1)] * frac;
    }

    float readChorusInterp(const std::vector<float>& buf, float delaySamples) const
    {
        return readRingInterp(buf, chorusWriteIdx_, chorusBufLen_, delaySamples);
    }

    int findVoiceForNote(int midiNote)
    {
        for (int i = 0; i < kMaxVoices; ++i)
        {
            if (voices_[static_cast<size_t>(i)].isActive() && voices_[static_cast<size_t>(i)].getMidiNote() == midiNote)
                return i;
        }

        for (int i = 0; i < kMaxVoices; ++i)
        {
            if (!voices_[static_cast<size_t>(i)].isActive())
                return i;
        }

        int bestIdx = 0;
        uint64_t maxAge = 0;
        for (int i = 0; i < kMaxVoices; ++i)
        {
            uint64_t age = voices_[static_cast<size_t>(i)].getVoiceAge();
            if (!voices_[static_cast<size_t>(i)].isKeyHeld())
                age += 1000000ULL;
            if (age > maxAge)
            {
                maxAge = age;
                bestIdx = i;
            }
        }
        return bestIdx;
    }

    void updateToneFilters(float bassNorm, float midNorm, float bellNorm)
    {
        // 1. Low Shelf @ 115 Hz (+/- 11.0 dB)
        {
            float db = bassNorm * 11.0f;
            float A = std::pow(10.0f, db / 40.0f);
            float g = std::tan(3.14159265358979323846f * 115.0f * dt_) / std::sqrt(A);
            float k = 1.41421356f;
            lsA1_ = 1.0f / (1.0f + g * (g + k));
            lsA2_ = g * lsA1_;
            lsA3_ = g * lsA2_;
            lsM0_ = 1.0f;
            lsM1_ = k * (A - 1.0f);
            lsM2_ = (A * A - 1.0f);
        }

        // 2. Mid Bark Peaking Bell @ 850 Hz (+/- 9.5 dB, Q = 0.90)
        {
            float db = midNorm * 9.5f;
            float A = std::pow(10.0f, db / 40.0f);
            float g = std::tan(3.14159265358979323846f * 850.0f * dt_);
            float k = 1.0f / (0.90f * A);
            mpA1_ = 1.0f / (1.0f + g * (g + k));
            mpA2_ = g * mpA1_;
            mpA3_ = g * mpA2_;
            mpM0_ = 1.0f;
            mpM1_ = k * (A * A - 1.0f);
            mpM2_ = 0.0f;
        }

        // 3. High Shelf / Bell Presence @ 1450 Hz (+/- 11.0 dB)
        {
            float db = bellNorm * 11.0f;
            float A = std::pow(10.0f, db / 40.0f);
            float fClamped = std::min(static_cast<float>(sampleRate_ * 0.42), 1450.0f);
            float g = std::tan(3.14159265358979323846f * fClamped * dt_) * std::sqrt(A);
            float k = 1.41421356f;
            hsA1_ = 1.0f / (1.0f + g * (g + k));
            hsA2_ = g * hsA1_;
            hsA3_ = g * hsA2_;
            hsM0_ = A * A;
            hsM1_ = k * (1.0f - A) * A;
            hsM2_ = (1.0f - A * A);
        }
    }

    float processLowShelf(float v0, float& ic1eq, float& ic2eq)
    {
        float v3 = v0 - ic2eq;
        float v1 = lsA1_ * ic1eq + lsA2_ * v3;
        float v2 = ic2eq + lsA2_ * ic1eq + lsA3_ * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        return lsM0_ * v0 + lsM1_ * v1 + lsM2_ * v2;
    }

    float processMidPeak(float v0, float& ic1eq, float& ic2eq)
    {
        float v3 = v0 - ic2eq;
        float v1 = mpA1_ * ic1eq + mpA2_ * v3;
        float v2 = ic2eq + mpA2_ * ic1eq + mpA3_ * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        return mpM0_ * v0 + mpM1_ * v1 + mpM2_ * v2;
    }

    float processHighShelf(float v0, float& ic1eq, float& ic2eq)
    {
        float v3 = v0 - ic2eq;
        float v1 = hsA1_ * ic1eq + hsA2_ * v3;
        float v2 = ic2eq + hsA2_ * ic1eq + hsA3_ * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        return hsM0_ * v0 + hsM1_ * v1 + hsM2_ * v2;
    }

    double sampleRate_ = 44100.0;
    float  dt_ = 1.0f / 44100.0f;

    KeybedProfile88 keybed_;
    VoiceParameters voiceParams_;
    std::array<CantileverVoice, kMaxVoices> voices_;
    SharedHarpResonator sharedHarp_;

    bool  sustainPedalDown_ = false;
    int   lastTriggeredVoice_ = 0;
    int   velCurveMode_ = 1; // 0 = Light, 1 = Natural, 2 = Heavy

    // Acoustic Piano Microphone settings & spatial state
    float micLevel_     = 0.0f;
    float micMovements_ = 0.55f;
    float micAir_       = 0.60f;
    float micTone_      = 0.0f;
    bool  micStereo_    = true;

    std::vector<float> micItdLtoR_, micItdRtoL_;
    std::vector<float> micCaseBufL_, micCaseBufR_;
    int   micItdSamples_ = 25;
    int   micCaseReflSamples_ = 82;
    int   micItdIdx_ = 0;
    int   micCaseIdx_ = 0;
    float micShadowLpCoeff_ = 0.6f;
    float micShadowL_ = 0.0f, micShadowR_ = 0.0f;
    float micHpCoeff_ = 0.98f;
    float micHpX1L_ = 0.0f, micHpY1L_ = 0.0f, micHpX1R_ = 0.0f, micHpY1R_ = 0.0f;
    float micTiltLpCoeff_ = 0.7f;
    float micTiltLpL_ = 0.0f, micTiltLpR_ = 0.0f;

    int   preampModel_ = 0; // 0 = 12AX7 Tube, 1 = Studio JFET, 2 = Suitcase Speaker Amp, 3 = Vintage Tape & Wow
    float preampDrive_ = 0.15f;
    float preampSmoothCoeff_ = 0.5f;
    float fetSmoothCoeff_ = 0.2f;
    float suitcaseConeLpCoeff_ = 0.6f;
    float suitcaseCabHpCoeff_ = 0.99f;
    float tapeHeadLpCoeff_ = 0.55f;
    int   tapeBufLen_ = 512;
    int   tapeWriteIdx_ = 0;
    std::vector<float> tapeBufL_, tapeBufR_;
    float tapeWowPhase_ = 0.0f;
    float tapeFlutterPhase_ = 0.0f;
    float preampSmoothL_ = 0.0f;
    float preampSmoothR_ = 0.0f;
    float cabHpX1L_ = 0.0f, cabHpY1L_ = 0.0f, cabHpX1R_ = 0.0f, cabHpY1R_ = 0.0f;

    // 70s 4-Stage Optical Phaser state
    float phaserMix_ = 0.0f;
    float phaserPhase_ = 0.0f;
    float phaserStateL_[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float phaserStateR_[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float phaserFbL_ = 0.0f;
    float phaserFbR_ = 0.0f;

    float stereoWidth_ = 1.0f;

    float bassBoost_   = 0.15f;
    float midEq_       = 0.0f;
    float bellTreble_  = -0.05f;

    float vibRateHz_   = 3.8f;
    float vibDepth_    = 0.22f;
    float vibStereo_   = 0.90f;
    float lfoPhase_    = 0.0f;
    float lampStateL_  = 0.5f;
    float lampStateR_  = 0.5f;

    // Analog BBD Stereo Chorus state
    float chorusMix_   = 0.0f;
    float chorusPhase_ = 0.0f;
    int   chorusBufLen_ = 1024;
    int   chorusWriteIdx_ = 0;
    std::vector<float> chorusBufL_, chorusBufR_;
    float chorusLpCoeff_ = 0.6f;
    float chorusLpL_ = 0.0f, chorusLpR_ = 0.0f;

    float roomMix_     = 0.18f;
    float masterTrimLinear_ = 1.0f; // 0.0 dB unity default
    bool  outputSoftClip_   = false; // Default false = 100% transparent linear floating-point DAW output!

    // Per-sample smoothed bus parameters & click-free mode crossfade state
    float paramSmoothCoeff_ = 0.9965f;
    float trimSmoothCoeff_  = 0.9977f;
    float modeFadeCoeff_    = 0.9955f;
    float polyAtkCoeff_     = 0.977f;
    float polyRelCoeff_     = 0.9998f;
    float smoothPolyLoad_   = 0.0f;
    bool  snapSmoothersOnNextBlock_ = true;
    float sMicLevel_ = 0.0f, sMicMovements_ = 0.55f, sMicAir_ = 0.60f, sMicTone_ = 0.0f;
    float sPreampDrive_ = 0.15f, sPhaserMix_ = 0.0f;
    float sBassBoost_ = 0.15f, sMidEq_ = 0.0f, sBellTreble_ = -0.05f;
    float sVibRateHz_ = 3.8f, sVibDepth_ = 0.22f, sVibStereo_ = 0.90f;
    float sChorusMix_ = 0.0f, sRoomMix_ = 0.18f, sStereoWidth_ = 1.0f, sMasterTrim_ = 1.0f, sOutputClip_ = 0.0f;
    int   activePreampModel_ = 0;
    int   prevPreampModel_ = 0;
    float preampXfade_ = 1.0f;
    float preampStateL_[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float preampStateR_[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

    float lsA1_ = 0.0f, lsA2_ = 0.0f, lsA3_ = 0.0f, lsM0_ = 1.0f, lsM1_ = 0.0f, lsM2_ = 0.0f;
    float lowShelfIc1L_ = 0.0f, lowShelfIc2L_ = 0.0f, lowShelfIc1R_ = 0.0f, lowShelfIc2R_ = 0.0f;

    float mpA1_ = 0.0f, mpA2_ = 0.0f, mpA3_ = 0.0f, mpM0_ = 1.0f, mpM1_ = 0.0f, mpM2_ = 0.0f;
    float midPeakIc1L_ = 0.0f, midPeakIc2L_ = 0.0f, midPeakIc1R_ = 0.0f, midPeakIc2R_ = 0.0f;

    float hsA1_ = 0.0f, hsA2_ = 0.0f, hsA3_ = 0.0f, hsM0_ = 1.0f, hsM1_ = 0.0f, hsM2_ = 0.0f;
    float highShelfIc1L_ = 0.0f, highShelfIc2L_ = 0.0f, highShelfIc1R_ = 0.0f, highShelfIc2R_ = 0.0f;

    std::vector<float> delayBufs_[4];
    int   delayLens_[4] = { 613, 947, 1361, 1879 };
    int   delayIdx_[4]  = { 0, 0, 0, 0 };
    float dampState_[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float dampCoeff_    = 0.5f;

    std::atomic<int>   lastMidiNote_{ 60 };
    std::atomic<float> lastVelocity_{ 0.75f };
    std::atomic<float> lastDisplacementY_{ 0.0f };
    std::atomic<float> lastAirGapX_{ 0.55f };
    std::atomic<float> lastFlux_{ 0.5f };
    std::atomic<float> lastBloom_{ 0.75f };
    std::atomic<float> lastHammerPos_{ -0.35f };
    std::atomic<bool>  lastHammerContact_{ false };
    std::atomic<float> lastBarkDrive_{ 0.35f };
    std::atomic<float> lastOutPeakL_{ 0.0f };
    std::atomic<float> lastOutPeakR_{ 0.0f };
    std::array<std::atomic<float>, CantileverVoice::kNumModes> lastModeAmps_{};

    std::array<float, 128> keyActivity_{};
    std::array<float, kScopeSize> scopeDisp_{};
    std::array<float, kScopeSize> scopeEmf_{};
    std::atomic<int> scopeWriteIdx_{ 0 };
};

} // namespace FluxHarpDSP
