#pragma once

#include <cmath>
#include <algorithm>
#include "KeybedProfile88.h"
#include "KeyActionMechanics.h"

namespace FluxHarpDSP
{

enum class TransducerModel : int
{
    IronFork = 0,   // Classic Stage Inductive Tine + Tonebar + Alnico V Coil
    BellDyno,       // Dyno-My-Modified High-Chime Tine + FET Preamp Lift
    AmberReed,      // 200A Solder-Tipped Flat Steel Reed + 150V Electrostatic Comb
    VelvetReed,     // 140B Vintage Tube-Preamp Electrostatic Reed
    DualFlux        // Hybrid Inductive Coil + Electrostatic Comb Parallel Blend
};

struct VoiceParameters
{
    TransducerModel model          = TransducerModel::IronFork;
    float pickupDistance           = 0.55f; // 0.0 (Close / Warm Bark) .. 1.0 (Far / Pure Clean)
    float pickupSymmetry           = 0.35f; // 0.0 (Centered / Hollow Octave) .. 1.0 (Offset / Deep Fundamental)
    float coilInductance           = 0.62f; // 0.0 (Open 6.8kHz) .. 1.0 (Dark Dampened 480Hz HF Roll-off)
    float keyWoodLevel             = 0.58f; // 0.0 .. 1.0 (Wooden keystick bottoming + shared harp thud)
    float hammerHardness           = 0.42f; // 0.0 (Soft Felt / Zero Click) .. 1.0 (Hard 90-Duro / Bell Chime)
    float unevenness               = 0.55f; // 0.0 (Blueprint Ideal) .. 1.0 (Vintage Per-Key Wood/Pickup/Tuning Variance)
    float tonebarSustain           = 0.60f; // 0.0 (Short Dampened 0.3s) .. 1.0 (Long Singing Tonebar 14s)
    float bloomThreshold           = 0.52f; // 0.0 (Always Full) .. 1.0 (Strong Thin-to-Full Velocity Sweet Spot)
    float damperNoiseLevel         = 0.52f; // 0.0 .. 1.0 (Sympathetic Harp Tonebar Coupling & Note-Off Damper Choke)
};

class CantileverVoice
{
public:
    static constexpr int kNumModes = 6;

    struct TelemetrySample
    {
        float displacementY = 0.0f;
        float airGapX       = 0.5f;
        float magneticFlux  = 0.0f;
        float inducedEmf    = 0.0f;
        float bodyBloom     = 0.5f;
    };

    void prepare(double sampleRate)
    {
        sampleRate_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;
        dt_ = static_cast<float>(1.0 / sampleRate_);
        action_.prepare(sampleRate_);
        reset();
    }

    void reset()
    {
        active_ = false;
        keyHeld_ = false;
        sustainedByPedal_ = false;
        resonatorAwake_ = false;
        isMutedByDamper_ = false;
        midiNote_ = -1;
        voiceAge_ = 0;

        for (int i = 0; i < kNumModes; ++i)
        {
            modeU_[i] = 0.0f;
            modeV_[i] = 0.0f;
        }

        coilIc1eq_ = 0.0f;
        coilIc2eq_ = 0.0f;
        warmthLpState_ = 0.0f;
        sharedHarpBump_ = 0.0f;
        dcBlockX1_ = 0.0f;
        dcBlockY1_ = 0.0f;
        thinHpX1_  = 0.0f;
        thinHpY1_  = 0.0f;

        action_.reset();
    }

    void noteOn(int midiNote,
                float velocity01,
                const VoiceParameters& params,
                const KeyPhysicalProfile& profile)
    {
        midiNote_ = midiNote;
        rawVelocity_ = std::max(0.01f, std::min(1.0f, velocity01));
        active_ = true;
        keyHeld_ = true;
        sustainedByPedal_ = false;
        resonatorAwake_ = false;
        isMutedByDamper_ = false;
        voiceAge_ = 0;
        profile_ = profile;
        cachedParams_ = params;

        // Stereo pan from harp position
        pan_ = profile.panPosition;
        float panAngle = (pan_ + 1.0f) * (0.25f * 3.14159265358979323846f);
        panGainL_ = std::cos(panAngle);
        panGainR_ = std::sin(panAngle);

        updateLiveParameters(params);

        // Trigger Stage 1-3 wooden key & hammer escapement physics
        action_.triggerKeyDown(midiNote, rawVelocity_, params.unevenness, params.hammerHardness, profile);
    }

    void noteOff(bool sustainPedalDown)
    {
        keyHeld_ = false;
        if (sustainPedalDown)
        {
            sustainedByPedal_ = true;
            return;
        }

        triggerDamperMute();
    }

    void releaseFromSustainPedal()
    {
        if (sustainedByPedal_ && !keyHeld_)
        {
            sustainedByPedal_ = false;
            triggerDamperMute();
        }
    }

    /**
     * Updates active voice filter cutoffs, sustain decays, pitch unevenness, and bloom
     * in REAL TIME on every audio block so turning any knob while notes are ringing works immediately!
     */
    void updateLiveParameters(const VoiceParameters& params)
    {
        if (!active_ || midiNote_ < 0)
            return;

        cachedParams_ = params;

        // 1. Live Tuning & Unevenness (Railsback stretch + vintage spring/solder drift up to +/- 14 cents at 100%)
        float totalCents = params.unevenness * (profile_.railsbackCents + profile_.vintageDetuneCents * 3.8f);
        f0_ = 440.0f * std::pow(2.0f, (static_cast<float>(midiNote_ - 69) + totalCents * 0.01f) / 12.0f);

        bool isReed = (params.model == TransducerModel::AmberReed
                    || params.model == TransducerModel::VelvetReed);

        // 2. Live Tonebar & Cantilever Sustain Decay
        // Sweeps from short dampened decay (0.0 -> ~0.35s) to long singing sustain (1.0 -> ~14s)
        float kDecay = isReed ? 16.0f : 26.0f;
        float sustainScale = 0.12f + 1.65f * (params.tonebarSustain * params.tonebarSustain);
        float tauFund = (kDecay / std::sqrt(f0_)) * sustainScale
                      * (1.0f + params.unevenness * (profile_.decayVarRatio - 1.0f));

        // Extra high-frequency mode damping when user increases coilInductance (HF Damping / Warmth)
        float hfModeDamp = 1.0f - 0.68f * params.coilInductance;

        float beatHz = profile_.tonebarBeatHz * (0.4f + 1.1f * params.unevenness);
        float inharmSkew = 1.0f + params.unevenness * (profile_.woodStiffnessRatio - 1.0f) * 0.16f;

        float modeFreqs[kNumModes];
        modeFreqs[0] = std::max(20.0f, f0_ - 0.45f * beatHz);
        modeFreqs[1] = f0_ + 0.55f * beatHz;
        modeFreqs[2] = f0_ * (isReed ? 2.005f : 2.001f);
        modeFreqs[3] = f0_ * (isReed ? 5.42f : ((params.model == TransducerModel::BellDyno) ? 7.12f : 6.267f)) * inharmSkew;
        modeFreqs[4] = f0_ * (isReed ? 14.80f : 17.548f) * inharmSkew;
        modeFreqs[5] = f0_ * 11.35f * inharmSkew;

        float modeTaus[kNumModes] = {
            tauFund,
            tauFund * 0.85f,
            tauFund * (isReed ? 0.28f : 0.35f) * (0.5f + 0.5f * hfModeDamp),
            tauFund * (isReed ? 0.055f : 0.095f) * hfModeDamp,
            tauFund * 0.028f * hfModeDamp,
            tauFund * 0.040f * hfModeDamp
        };

        float audibleCeiling = std::min(static_cast<float>(sampleRate_ * 0.45), 16500.0f);
        for (int m = 0; m < kNumModes; ++m)
        {
            if (modeFreqs[m] >= audibleCeiling)
            {
                modeEnabled_[m] = false;
                continue;
            }
            modeEnabled_[m] = true;
            float w = 2.0f * 3.14159265358979323846f * modeFreqs[m] * dt_;
            modeCos_[m] = std::cos(w);
            modeSin_[m] = std::sin(w);
            modeDecay_[m] = std::exp(-dt_ / std::max(0.003f, modeTaus[m]));
            float damperTau = 0.022f / static_cast<float>(1 + m);
            modeDamperDecay_[m] = std::exp(-dt_ / damperTau);
        }

        // 3. Live Body Emergence (Thin-to-Full Velocity Bloom)
        float effVel = action_.getEffectiveHammerVel();
        float keyMass = 1.0f + params.unevenness * (profile_.woodMassRatio - 1.0f) * 1.5f;
        float pivot = 0.08f + 0.56f * params.bloomThreshold * keyMass;
        float ratio = effVel / std::max(0.06f, pivot);
        float r4 = (ratio * ratio) * (ratio * ratio);
        float hillBloom = 0.06f + 0.94f * (r4 / (1.0f + r4));
        currentBloom_ = (1.0f - params.bloomThreshold) * 0.95f + params.bloomThreshold * hillBloom;

        // 4. Live Coil Inductance & HF Damping Filter + Hammer Contact Brightness
        // Sweeps smoothly from 7,200 Hz (0.0 = Bright Open Bell) down to 420 Hz (1.0 = Deep Felt Warmth),
        // while Hammer Hardness opens the contact spectrum from pillowy felt (0.0) to snappy 90-duro (1.0).
        float hammerSpecScale = 0.55f + 1.15f * (params.hammerHardness * params.hammerHardness);
        float fCoil = (6800.0f * std::pow(0.068f, params.coilInductance) + 0.25f * f0_) * hammerSpecScale;
        fCoil = std::max(320.0f, std::min(13500.0f, fCoil));
        float qCoil = 0.65f + 0.45f * params.hammerHardness;
        setupCoilSvf(fCoil, qCoil);

        // Secondary 1-pole HF warmth damper
        float fWarmth = std::min(14000.0f, fCoil * (1.25f + 0.5f * params.hammerHardness));
        warmthLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * fWarmth * dt_);

        // Soft hammer tips cushion the initial attack transient (~6 ms pillowy rise at 0.0 vs instant 0.4 ms snap at 1.0)
        float attackTau = 0.0004f + 0.0065f * std::pow(1.0f - params.hammerHardness, 2.0f);
        attackEnvCoeff_ = std::exp(-dt_ / attackTau);

        dcBlockCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 20.0f * dt_);
        thinHpCoeff_  = std::exp(-2.0f * 3.14159265358979323846f * 380.0f * dt_);
    }

    /**
     * Couples the brief, unpitched wooden keybed/harp-rail knock into the pickup air-gap
     * of currently active voices WITHOUT exciting their pitched sustain oscillators
     * (so the thud never rings out as a long pitched note!).
     */
    void injectSharedHarpThud(int struckMidiNote, float harpRailDispl, float sympatheticLevel)
    {
        if (!active_ || !resonatorAwake_)
            return;

        float noteDist = static_cast<float>(std::abs(midiNote_ - struckMidiNote));
        float spatialCoupling = std::exp(-noteDist / 16.0f);
        sharedHarpBump_ = harpRailDispl * spatialCoupling * (0.15f + 0.65f * sympatheticLevel);
    }

    void renderSample(const VoiceParameters& params,
                      float& outL,
                      float& outR,
                      float& outSharedHarpImpulse,
                      TelemetrySample* telemetry = nullptr)
    {
        if (!active_)
            return;

        ++voiceAge_;

        // 1. Advance 4-stage wooden key & hammer action mechanics
        auto actOut = action_.processSample();
        outSharedHarpImpulse += actOut.harpRailImpactImpulse;

        // 2. If the hammer reached the tine/reed on this sample, strike the cantilever modes!
        if (actOut.hammerStrikeNow)
        {
            exciteCantileverModes(actOut.effectiveHammerVel, params);
            resonatorAwake_ = true;
        }

        float pickupOut = 0.0f;
        float coreDispY = 0.0f;
        float coreVelY  = 0.0f;
        float bellChimeLinear = 0.0f;
        float maxModeEnergy = 0.0f;

        // Live Hammer Hardness & HF Damping scale the upper cantilever chime modes in real time
        float liveHardness = std::max(0.02f, std::min(1.0f, params.hammerHardness * profile_.hammerDurometer));
        float liveChimeGain = (0.05f + 1.65f * liveHardness * liveHardness) * (1.0f - 0.55f * params.coilInductance);

        if (resonatorAwake_)
        {
            attackCushionEnv_ = 1.0f - attackEnvCoeff_ * (1.0f - attackCushionEnv_);

            // 3. Advance 6-mode state-space cantilever & tonebar resonator
            for (int m = 0; m < kNumModes; ++m)
            {
                if (!modeEnabled_[m])
                    continue;

                float u = modeU_[m];
                float v = modeV_[m];

                float r = isMutedByDamper_ ? modeDamperDecay_[m] : modeDecay_[m];
                float uNext = r * (modeCos_[m] * u - modeSin_[m] * v);
                float vNext = r * (modeSin_[m] * u + modeCos_[m] * v);

                modeU_[m] = uNext;
                modeV_[m] = vNext;

                if (m == 0)
                {
                    coreDispY += uNext;
                    coreVelY  += vNext;
                }
                else if (m == 1)
                {
                    // Mode 1 is the coupled Tonebar mode (scales strongly with Body Emergence / Bloom!)
                    float tbScale = 0.15f + 0.85f * currentBloom_;
                    coreDispY += uNext * tbScale;
                    coreVelY  += vNext * tbScale;
                }
                else if (m == 2)
                {
                    // Mode 2 (2nd harmonic cantilever flex - strongly responds to Hammer Hardness & Pole Voicing!)
                    float h2Scale = (0.10f + 1.35f * liveHardness) * (0.35f + 0.65f * currentBloom_)
                                  * (0.35f + 1.10f * (1.0f - params.pickupSymmetry));
                    coreDispY += uNext * h2Scale * 0.55f;
                    coreVelY  += vNext * h2Scale * 0.85f;
                }
                else
                {
                    // Modes 3, 4, 5 (Inharmonic metallic bell/tink modes: 6.27x, 17.55x, 11.35x)
                    // Coupled LINEARLY into the pickup coil so they NEVER cause harsh intermodulation fuzz!
                    bellChimeLinear += vNext * liveChimeGain;
                }

                float energy = std::abs(uNext) + std::abs(vNext);
                if (energy > maxModeEnergy)
                    maxModeEnergy = energy;
            }

            // Apply hammer cushion envelope (soft hammers gently round off the first few ms; hard hammers snap instantly)
            coreDispY *= attackCushionEnv_;
            coreVelY  *= attackCushionEnv_;

            // Couple smooth low-passed wooden keybed/tonebar thud into the core excursion (short transient only, zero long ring!)
            float thudIntoPickup = actOut.localTonebarThud * params.keyWoodLevel * 0.42f + sharedHarpBump_;
            coreDispY += thudIntoPickup;
            coreVelY  += thudIntoPickup * 0.65f;

            // 4. Clean, Bounded 2D Spatial Magnetic & Electrostatic Pickup Transducer
            // Notice: pickupDistance = 0.0 -> Max Vintage Bark; pickupDistance = 1.0 -> Pure Clean Sine-Bell.
            float barkAmount = (1.0f - params.pickupDistance) * (1.0f - params.pickupDistance);
            float perKeyGapVar = 1.0f - params.unevenness * profile_.pickupGapDelta * 0.6f;
            float drive = (0.18f + 1.15f * barkAmount) * perKeyGapVar * (0.35f + 0.65f * currentBloom_);

            // Pole Voicing Offset (pickupSymmetry):
            // 0.0 = Centered on tine tip (strong even-harmonic / octave woody hollowness)
            // 0.5 = Classic vintage offset (warm fundamental + subtle 2nd harmonic)
            // 1.0 = Deep offset (pure fat fundamental)
            float asymBias = (1.0f - params.pickupSymmetry) * 0.65f
                           + params.unevenness * profile_.pickupOffsetDelta;

            float yDriven = coreDispY * drive;
            float vDriven = coreVelY * drive;

            float magSignal  = 0.0f;
            float elecSignal = 0.0f;

            bool needMagnetic = (params.model == TransducerModel::IronFork
                              || params.model == TransducerModel::BellDyno
                              || params.model == TransducerModel::DualFlux);

            bool needElectrostatic = (params.model == TransducerModel::AmberReed
                                   || params.model == TransducerModel::VelvetReed
                                   || params.model == TransducerModel::DualFlux);

            float currentFlux = 1.0f / (1.0f + 0.5f * (yDriven + asymBias) * (yDriven + asymBias));

            if (needMagnetic)
            {
                // True physical Pole Voicing Symmetry:
                // When pickupSymmetry -> 0.0 (pole centered on tine tip), the tine swings symmetrically past both sides
                // of the pole face, attenuating the fundamental and emphasizing the woody 2nd-harmonic octave!
                // When pickupSymmetry -> 1.0 (pole offset toward tonebar), the fundamental dominates with deep warmth.
                float fundSymmetryWeight = 0.38f + 0.62f * params.pickupSymmetry;
                float octaveSymmetryWeight = (1.0f - params.pickupSymmetry) * (0.95f + 0.65f * barkAmount);

                float yShifted = yDriven + asymBias;
                float fluxEnvelope = 1.0f / (1.0f + 0.42f * yShifted * yShifted);

                // Combine fundamental induction + dipole flux-doubling (2 * y * dy/dt = d(y^2)/dt -> 2nd harmonic!)
                float rawEmf = vDriven * fluxEnvelope * (fundSymmetryWeight - 0.95f * octaveSymmetryWeight * yDriven
                                                         - 0.32f * barkAmount * (yDriven * yDriven));

                // Normalize by drive so changing Pickup Gap adjusts bark character without huge volume jumps
                float normEmf = rawEmf / (0.22f + 0.72f * drive);

                // Gentle core saturation + linear bell chime addition
                float coreOut = std::tanh(normEmf * 0.85f) * 1.18f + bellChimeLinear * 0.45f;

                if (params.model == TransducerModel::BellDyno)
                {
                    // Dyno FET preamp: extra bell shimmer + tight low end
                    coreOut += bellChimeLinear * 0.45f;
                }

                magSignal = processCoilAndWarmthFilter(coreOut);
            }

            if (needElectrostatic)
            {
                // Electrostatic Comb (200A / 140B):
                // Asymmetric capacitive expansion as the flat reed enters the comb teeth
                float reedAsym = 0.35f + 0.45f * (1.0f - params.pickupSymmetry);
                float capMod = vDriven * (1.0f + reedAsym * yDriven + 0.22f * barkAmount * (yDriven * yDriven));
                float normCap = capMod / (0.22f + 0.70f * drive);

                float reedSatDrive = (params.model == TransducerModel::VelvetReed) ? 1.05f : 0.88f;
                float sat = std::tanh(normCap * reedSatDrive) / std::pow(reedSatDrive, 0.6f);
                sat += bellChimeLinear * 0.38f;

                elecSignal = processCoilAndWarmthFilter(sat) * 0.95f;
            }

            if (params.model == TransducerModel::DualFlux)
                pickupOut = 0.56f * magSignal + 0.50f * elecSignal;
            else if (needMagnetic)
                pickupOut = magSignal;
            else
                pickupOut = elecSignal;

            // 5. Thin-at-Light-Touch -> Full-Body Emergence Shaping:
            // When currentBloom_ is low (light velocity + high Body Emergence knob),
            // attenuate the heavy chesty fundamental body so the note feels realistically thin and delicate!
            float thinHp = pickupOut - thinHpX1_ + thinHpCoeff_ * thinHpY1_;
            thinHpX1_ = pickupOut;
            thinHpY1_ = thinHp;

            pickupOut = currentBloom_ * pickupOut + (1.0f - currentBloom_) * (0.72f * thinHp + 0.16f * pickupOut);

            // DC Blocker (~20 Hz)
            float dcOut = pickupOut - dcBlockX1_ + dcBlockCoeff_ * dcBlockY1_;
            dcBlockX1_ = pickupOut;
            dcBlockY1_ = dcOut;
            pickupOut  = dcOut;

            if (telemetry != nullptr)
            {
                telemetry->displacementY = coreDispY;
                telemetry->airGapX       = 0.25f + 0.55f * params.pickupDistance;
                telemetry->magneticFlux  = currentFlux;
                telemetry->inducedEmf    = pickupOut;
                telemetry->bodyBloom     = currentBloom_;
            }
        }

        // 6. Mix clean pickup signal with direct wooden keystick & damper action sound
        float woodGain = params.keyWoodLevel * 0.45f + params.damperNoiseLevel * 0.25f;
        float mechSignal = actOut.acousticWoodAndFelt * (action_.isActive() ? woodGain : 0.0f);

        float totalMono = (pickupOut * registerGainComp_ * velocityGainScale_) + mechSignal;

        outL += totalMono * panGainL_;
        outR += totalMono * panGainR_;

        if (resonatorAwake_ && !action_.isActive() && maxModeEnergy < 0.00004f)
        {
            active_ = false;
        }
    }

    bool isActive() const { return active_; }
    bool isKeyHeld() const { return keyHeld_; }
    int getMidiNote() const { return midiNote_; }
    uint64_t getVoiceAge() const { return voiceAge_; }
    float getCurrentAmplitude() const { return std::abs(modeU_[0]) + std::abs(modeU_[1]); }

private:
    void triggerDamperMute()
    {
        isMutedByDamper_ = true;
        action_.triggerKeyUp(getCurrentAmplitude(), f0_);
    }

    void exciteCantileverModes(float effVel, const VoiceParameters& params)
    {
        isMutedByDamper_ = false;
        attackCushionEnv_ = params.hammerHardness * 0.65f;
        updateLiveParameters(params);

        // Perceptual velocity loudness scaling
        velocityGainScale_ = (0.20f + 0.80f * std::pow(effVel, 0.82f)) * (0.48f + 0.52f * currentBloom_);

        // Equal-loudness register compensation across 88 keys (warm bass/midrange, smooth treble)
        float normKey = static_cast<float>(std::max(21, std::min(108, midiNote_)) - 21) / 87.0f;
        registerGainComp_ = 1.02f - 0.28f * normKey + 0.12f * std::sin(normKey * 3.14159265f);

        bool isReed = (params.model == TransducerModel::AmberReed
                    || params.model == TransducerModel::VelvetReed);

        // Strike position along cantilever
        float strikePos = (isReed ? 0.91f : 0.84f) + params.unevenness * profile_.strikePosOffset;

        // Initial modal excitation amplitudes (kept well within headroom so chords never clip!)
        float modeAmps[kNumModes];
        modeAmps[0] = (0.35f + 0.45f * currentBloom_) * (0.45f + 0.55f * effVel);
        modeAmps[1] = (0.08f + 0.34f * currentBloom_) * (0.45f + 0.55f * effVel);
        modeAmps[2] = (isReed ? 0.28f : 0.14f) * std::pow(effVel, 1.15f);
        modeAmps[3] = (isReed ? 0.10f : ((params.model == TransducerModel::BellDyno) ? 0.20f : 0.12f)) * std::pow(effVel, 1.1f);
        modeAmps[4] = (isReed ? 0.04f : ((params.model == TransducerModel::BellDyno) ? 0.09f : 0.045f)) * std::pow(effVel, 1.3f);
        modeAmps[5] = 0.035f * effVel * (0.3f + 0.7f * params.unevenness);

        for (int m = 0; m < kNumModes; ++m)
        {
            if (!modeEnabled_[m])
            {
                modeU_[m] = 0.0f;
                modeV_[m] = 0.0f;
                continue;
            }

            float spatialArg = static_cast<float>(2 * m + 1) * (0.5f * 3.14159265358979323846f) * strikePos;
            float sign = (std::sin(spatialArg) >= 0.0f) ? 1.0f : -1.0f;

            // Smooth re-strike if tine is already vibrating
            modeU_[m] *= 0.35f;
            modeV_[m] = modeV_[m] * 0.35f + modeAmps[m] * sign;
        }
    }

    void setupCoilSvf(float cutoffHz, float Q)
    {
        float fClamped = std::max(180.0f, std::min(static_cast<float>(sampleRate_ * 0.44), cutoffHz));
        float g = std::tan(3.14159265358979323846f * fClamped * dt_);
        float k = 1.0f / std::max(0.5f, Q);
        coilA1_ = 1.0f / (1.0f + g * (g + k));
        coilA2_ = g * coilA1_;
        coilA3_ = g * coilA2_;
    }

    float processCoilAndWarmthFilter(float v0)
    {
        // 2-pole resonant coil L-R-C lowpass
        float v3 = v0 - coilIc2eq_;
        float v1 = coilA1_ * coilIc1eq_ + coilA2_ * v3;
        float v2 = coilIc2eq_ + coilA2_ * coilIc1eq_ + coilA3_ * v3;
        coilIc1eq_ = 2.0f * v1 - coilIc1eq_;
        coilIc2eq_ = 2.0f * v2 - coilIc2eq_;

        // Additional 1-pole high-frequency warmth roll-off (18 dB/oct total HF damping)
        warmthLpState_ = (1.0f - warmthLpCoeff_) * v2 + warmthLpCoeff_ * warmthLpState_;
        return warmthLpState_;
    }

    double sampleRate_ = 44100.0;
    float  dt_ = 1.0f / 44100.0f;

    bool active_ = false;
    bool keyHeld_ = false;
    bool sustainedByPedal_ = false;
    bool resonatorAwake_ = false;
    bool isMutedByDamper_ = false;

    int midiNote_ = -1;
    uint64_t voiceAge_ = 0;
    float rawVelocity_ = 0.0f;
    float f0_ = 440.0f;
    float currentBloom_ = 0.5f;
    float velocityGainScale_ = 1.0f;
    float registerGainComp_ = 1.0f;

    float pan_ = 0.0f;
    float panGainL_ = 0.7071f;
    float panGainR_ = 0.7071f;

    KeyPhysicalProfile profile_;
    VoiceParameters cachedParams_;
    KeyActionMechanics action_;

    bool  modeEnabled_[kNumModes]     = { false };
    float modeCos_[kNumModes]         = { 1.0f };
    float modeSin_[kNumModes]         = { 0.0f };
    float modeDecay_[kNumModes]       = { 0.999f };
    float modeDamperDecay_[kNumModes] = { 0.99f };
    float modeU_[kNumModes]           = { 0.0f };
    float modeV_[kNumModes]           = { 0.0f };

    // TPT SVF + 1-pole state for pickup coil inductance & HF damping
    float coilA1_ = 0.0f, coilA2_ = 0.0f, coilA3_ = 0.0f;
    float coilIc1eq_ = 0.0f, coilIc2eq_ = 0.0f;
    float warmthLpCoeff_ = 0.5f;
    float warmthLpState_ = 0.0f;
    float attackEnvCoeff_ = 0.95f;
    float attackCushionEnv_ = 1.0f;
    float sharedHarpBump_ = 0.0f;

    // 1-pole filters for DC block & thin-touch fringe shaping
    float dcBlockCoeff_ = 0.995f;
    float dcBlockX1_ = 0.0f, dcBlockY1_ = 0.0f;
    float thinHpCoeff_ = 0.95f;
    float thinHpX1_ = 0.0f, thinHpY1_ = 0.0f;
};

} // namespace FluxHarpDSP
