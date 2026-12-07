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
    static constexpr int kMaxVoices = 16;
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

        // Configure sample-rate-invariant delay buffers for studio spring/room ambience
        double rateScale = sampleRate_ / 44100.0;
        const int baseDelays[4] = { 613, 947, 1361, 1879 };
        for (int i = 0; i < 4; ++i)
        {
            delayLens_[i] = std::max(16, static_cast<int>(std::round(baseDelays[i] * rateScale)));
            delayBufs_[i].assign(static_cast<size_t>(delayLens_[i]), 0.0f);
            delayIdx_[i] = 0;
            dampState_[i] = 0.0f;
        }
        dampCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 2600.0f * dt_);
        preampSmoothCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 4200.0f * dt_);

        updateToneFilters();
        reset();
    }

    void reset()
    {
        for (auto& v : voices_)
            v.reset();

        sharedHarp_.reset();

        sustainPedalDown_ = false;
        lfoPhase_ = 0.0f;
        lampStateL_ = 0.5f;
        lampStateR_ = 0.5f;
        preampSmoothL_ = 0.0f;
        preampSmoothR_ = 0.0f;

        lowShelfIc1L_ = lowShelfIc2L_ = lowShelfIc1R_ = lowShelfIc2R_ = 0.0f;
        highShelfIc1L_ = highShelfIc2L_ = highShelfIc1R_ = highShelfIc2R_ = 0.0f;

        for (int i = 0; i < 4; ++i)
        {
            std::fill(delayBufs_[i].begin(), delayBufs_[i].end(), 0.0f);
            delayIdx_[i] = 0;
            dampState_[i] = 0.0f;
        }

        for (auto& a : keyActivity_)
            a = 0.0f;
    }

    // --- Parameter Setters ---
    void setTransducerModel(int modelIdx)
    {
        int clamped = std::max(0, std::min(4, modelIdx));
        voiceParams_.model = static_cast<TransducerModel>(clamped);
    }

    void setPickupDistance(float val)   { voiceParams_.pickupDistance   = std::max(0.0f, std::min(1.0f, val)); }
    void setPickupSymmetry(float val)   { voiceParams_.pickupSymmetry   = std::max(0.0f, std::min(1.0f, val)); }
    void setCoilInductance(float val)   { voiceParams_.coilInductance   = std::max(0.0f, std::min(1.0f, val)); }
    void setKeyWoodLevel(float val)     { voiceParams_.keyWoodLevel     = std::max(0.0f, std::min(1.0f, val)); }
    void setHammerHardness(float val)   { voiceParams_.hammerHardness   = std::max(0.0f, std::min(1.0f, val)); }
    void setUnevenness(float val)       { voiceParams_.unevenness       = std::max(0.0f, std::min(1.0f, val)); }
    void setTonebarSustain(float val)   { voiceParams_.tonebarSustain   = std::max(0.0f, std::min(1.0f, val)); }
    void setBloomThreshold(float val)   { voiceParams_.bloomThreshold   = std::max(0.0f, std::min(1.0f, val)); }
    void setDamperNoiseLevel(float val) { voiceParams_.damperNoiseLevel = std::max(0.0f, std::min(1.0f, val)); }

    void setPreampDrive(float val)      { preampDrive_ = std::max(0.0f, std::min(1.0f, val)); }

    void setToneControls(float bassBoostNorm, float bellTrebleNorm)
    {
        float clampedBass = std::max(-1.0f, std::min(1.0f, bassBoostNorm));
        float clampedBell = std::max(-1.0f, std::min(1.0f, bellTrebleNorm));
        if (std::abs(clampedBass - bassBoost_) > 0.001f || std::abs(clampedBell - bellTreble_) > 0.001f)
        {
            bassBoost_  = clampedBass;
            bellTreble_ = clampedBell;
            updateToneFilters();
        }
    }

    void setVibrato(float rateHz, float depth01, float stereoSpread01)
    {
        vibRateHz_ = std::max(0.2f, std::min(14.0f, rateHz));
        vibDepth_  = std::max(0.0f, std::min(1.0f, depth01));
        vibStereo_ = std::max(0.0f, std::min(1.0f, stereoSpread01));
    }

    void setRoomMix(float val)          { roomMix_ = std::max(0.0f, std::min(1.0f, val)); }
    void setMasterTrimDb(float db)      { masterTrimLinear_ = std::pow(10.0f, db / 20.0f); }

    const VoiceParameters& getVoiceParameters() const { return voiceParams_; }
    const KeybedProfile88& getKeybedProfile88() const { return keybed_; }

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

        int targetIdx = findVoiceForNote(midiNote);
        const auto& profile = keybed_.getProfile(midiNote);
        voices_[static_cast<size_t>(targetIdx)].noteOn(midiNote, velocity01, voiceParams_, profile);

        lastTriggeredVoice_ = targetIdx;
        lastMidiNote_.store(midiNote, std::memory_order_relaxed);
        lastVelocity_.store(velocity01, std::memory_order_relaxed);
        keyActivity_[static_cast<size_t>(midiNote)] = std::max(0.25f, velocity01);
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

        // Incandescent optocoupler filament thermal time constant (~8.5 ms lag)
        float lampAlpha = 1.0f - std::exp(-dt_ / 0.0085f);

        for (int i = 0; i < numSamples; ++i)
        {
            float sumL = 0.0f;
            float sumR = 0.0f;

            CantileverVoice::TelemetrySample tele;
            bool capturedTele = false;

            float harpRailAccel = sharedHarp_.getLastHarpRailAccel();
            int   lastStruckKey = sharedHarp_.getLastStruckNote();

            for (int vIdx = 0; vIdx < kMaxVoices; ++vIdx)
            {
                auto& v = voices_[static_cast<size_t>(vIdx)];
                if (!v.isActive())
                    continue;

                // Cross-inject whole-instrument harp-rail wooden thud into this voice's Tonebar!
                if (std::abs(harpRailAccel) > 1e-6f)
                    v.injectSharedHarpThud(lastStruckKey, harpRailAccel, voiceParams_.damperNoiseLevel);

                float voiceHarpImpulse = 0.0f;
                if (vIdx == lastTriggeredVoice_)
                {
                    v.renderSample(voiceParams_, sumL, sumR, voiceHarpImpulse, &tele);
                    capturedTele = true;
                }
                else
                {
                    v.renderSample(voiceParams_, sumL, sumR, voiceHarpImpulse, nullptr);
                }

                // If this voice's wooden key or hammer just struck the keybed/harp, excite the Shared 88-Key Harp!
                if (voiceHarpImpulse > 0.0001f)
                {
                    int note = v.getMidiNote();
                    sharedHarp_.injectWoodenKeyImpact(note,
                                                     voiceHarpImpulse,
                                                     keybed_.getProfile(note),
                                                     voiceParams_.unevenness);
                }
            }

            // Advance the O(1) Shared 88-Key Harp Frame & Sympathetic Tonebar Bank (coupled through pickup coil)
            sharedHarp_.processSample(sustainPedalDown_,
                                      voiceParams_.keyWoodLevel,
                                      voiceParams_.damperNoiseLevel,
                                      voiceParams_.coilInductance,
                                      sumL,
                                      sumR);

            if (capturedTele)
            {
                lastDisplacementY_.store(tele.displacementY, std::memory_order_relaxed);
                lastAirGapX_.store(tele.airGapX, std::memory_order_relaxed);
                lastFlux_.store(tele.magneticFlux, std::memory_order_relaxed);
                lastBloom_.store(tele.bodyBloom, std::memory_order_relaxed);

                int w = scopeWriteIdx_.load(std::memory_order_relaxed);
                scopeDisp_[static_cast<size_t>(w)] = tele.displacementY;
                scopeEmf_[static_cast<size_t>(w)]  = tele.inducedEmf;
                scopeWriteIdx_.store((w + 1) & (kScopeSize - 1), std::memory_order_relaxed);
            }

            // 1. Clean Polyphonic Headroom Scaling + Smooth Preamp Tube/JFET Stage
            // At preampDrive = 0.0..0.25, signal is completely linear & clean.
            // Above 0.25, warm asymmetric tube saturation blends in smoothly without harsh clipping!
            float cleanL = sumL * 0.52f;
            float cleanR = sumR * 0.52f;

            float satBlend = preampDrive_ * preampDrive_;
            float driveMult = 1.0f + 2.4f * satBlend;
            float makeup = 1.0f / (1.0f + 0.55f * satBlend);

            float drivenL = std::tanh(cleanL * driveMult + 0.08f * satBlend) - std::tanh(0.08f * satBlend);
            float drivenR = std::tanh(cleanR * driveMult + 0.08f * satBlend) - std::tanh(0.08f * satBlend);

            // Smooth any sharp saturation edges with preamp HF rolloff
            preampSmoothL_ = (1.0f - preampSmoothCoeff_) * drivenL + preampSmoothCoeff_ * preampSmoothL_;
            preampSmoothR_ = (1.0f - preampSmoothCoeff_) * drivenR + preampSmoothCoeff_ * preampSmoothR_;

            float preL = (1.0f - satBlend) * cleanL + satBlend * preampSmoothL_ * makeup;
            float preR = (1.0f - satBlend) * cleanR + satBlend * preampSmoothR_ * makeup;

            // 2. Tone Stack (Bass Boost Shelf @ 115 Hz + Bell Air Shelf @ 2.8 kHz, +/- 11 dB range)
            float eqL = processLowShelf(preL, lowShelfIc1L_, lowShelfIc2L_);
            float eqR = processLowShelf(preR, lowShelfIc1R_, lowShelfIc2R_);
            eqL = processHighShelf(eqL, highShelfIc1L_, highShelfIc2L_);
            eqR = processHighShelf(eqR, highShelfIc1R_, highShelfIc2R_);

            // 3. Incandescent Optocoupler Stereo Panning Vibrato / Vari-Tremolo
            if (vibDepth_ > 0.001f)
            {
                lfoPhase_ += 2.0f * 3.14159265358979323846f * vibRateHz_ * dt_;
                if (lfoPhase_ >= 6.283185307179586f)
                    lfoPhase_ -= 6.283185307179586f;

                float phaseOffset = vibStereo_ * 3.14159265358979323846f;
                float rawL = 0.5f + 0.5f * std::sin(lfoPhase_);
                float rawR = 0.5f + 0.5f * std::sin(lfoPhase_ + phaseOffset);

                lampStateL_ += lampAlpha * (rawL - lampStateL_);
                lampStateR_ += lampAlpha * (rawR - lampStateR_);

                float modGainL = (1.0f - 0.82f * vibDepth_) + (1.05f * vibDepth_) * lampStateL_;
                float modGainR = (1.0f - 0.82f * vibDepth_) + (1.05f * vibDepth_) * lampStateR_;
                eqL *= modGainL;
                eqR *= modGainR;
            }

            // 4. Studio Room / Spring Ambience
            if (roomMix_ > 0.001f)
            {
                float monoIn = 0.5f * (eqL + eqR);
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
                float wetScale = roomMix_ * 0.48f;
                eqL = eqL * (1.0f - 0.22f * roomMix_) + wetL * wetScale;
                eqR = eqR * (1.0f - 0.22f * roomMix_) + wetR * wetScale;
            }

            // 5. Master Trim & Gentle Safety Ceiling
            float finalL = eqL * masterTrimLinear_ * 0.85f;
            float finalR = eqR * masterTrimLinear_ * 0.85f;

            if (std::abs(finalL) > 0.95f)
                finalL = 0.95f * std::tanh(finalL / 0.95f);
            if (std::abs(finalR) > 0.95f)
                finalR = 0.95f * std::tanh(finalR / 0.95f);

            outL[i] = finalL;
            outR[i] = finalR;
        }
    }

    // --- UI Telemetry Accessors ---
    int   getLastMidiNote() const      { return lastMidiNote_.load(std::memory_order_relaxed); }
    float getLastVelocity() const      { return lastVelocity_.load(std::memory_order_relaxed); }
    float getLastDisplacementY() const { return lastDisplacementY_.load(std::memory_order_relaxed); }
    float getLastAirGapX() const       { return lastAirGapX_.load(std::memory_order_relaxed); }
    float getLastFlux() const          { return lastFlux_.load(std::memory_order_relaxed); }
    float getLastBloom() const         { return lastBloom_.load(std::memory_order_relaxed); }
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

    void updateToneFilters()
    {
        // Low Shelf @ 115 Hz (+/- 11.0 dB)
        {
            float db = bassBoost_ * 11.0f;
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

        // High Shelf / Presence @ 1450 Hz (+/- 11.0 dB)
        {
            float db = bellTreble_ * 11.0f;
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

    float preampDrive_ = 0.15f;
    float preampSmoothCoeff_ = 0.5f;
    float preampSmoothL_ = 0.0f;
    float preampSmoothR_ = 0.0f;

    float bassBoost_   = 0.15f;
    float bellTreble_  = -0.05f;

    float vibRateHz_   = 3.8f;
    float vibDepth_    = 0.22f;
    float vibStereo_   = 0.90f;
    float lfoPhase_    = 0.0f;
    float lampStateL_  = 0.5f;
    float lampStateR_  = 0.5f;

    float roomMix_     = 0.18f;
    float masterTrimLinear_ = 1.0f; // 0.0 dB unity default

    float lsA1_ = 0.0f, lsA2_ = 0.0f, lsA3_ = 0.0f, lsM0_ = 1.0f, lsM1_ = 0.0f, lsM2_ = 0.0f;
    float lowShelfIc1L_ = 0.0f, lowShelfIc2L_ = 0.0f, lowShelfIc1R_ = 0.0f, lowShelfIc2R_ = 0.0f;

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

    std::array<float, 128> keyActivity_{};
    std::array<float, kScopeSize> scopeDisp_{};
    std::array<float, kScopeSize> scopeEmf_{};
    std::atomic<int> scopeWriteIdx_{ 0 };
};

} // namespace FluxHarpDSP
