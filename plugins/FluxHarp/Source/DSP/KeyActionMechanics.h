#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>
#include "KeybedProfile88.h"

namespace FluxHarpDSP
{

/**
 * Models the 4-stage physical mechanics of pressing and releasing a wooden key:
 *   1. Pre-strike pedestal/cam/whippen felt friction (t = 0 -> t_escapement)
 *   2. Hammer-to-Tine/Reed arrival trigger (or immediate Sticky-Pad pull for Pianet reeds)
 *   3. Wooden keystick bottoming into front-rail punching felt & pine keybed box (t = t_escapement + dt_dip)
 *   4. Note-off felt damper / bridle-strap mute & back-rail wooden key return
 *
 * Preserves all ongoing resonator & filter states continuously across rapid re-strikes so
 * re-pressing an active key never introduces state-reset clicks.
 */
enum class ExciterFamily : int
{
    EpFeltHammer = 0,     // 0: 4-Stage Rhodes / Wurli / CP-80 wooden keybed + pedestal felt + wool damper
    ClavRubberTangent,    // 1: Hohner D6 rubber tangent snap + yarn string-damper "chk" release
    AcousticMallet,       // 2: Yarn / Cord / Wood mallet-head impact (ZERO piano keybed thud!)
    PluckNailPad,         // 3: Kalimba thumbnail / Pianet adhesive pad pluck + hollow gourd tap
    ContinuousFrictionBow // 4: Pure bowed / wet-finger glass friction swell (ZERO hammer impact!)
};

class KeyActionMechanics
{
public:
    struct OutputSample
    {
        float acousticWoodAndFelt   = 0.0f; // Direct wooden keystick, felt slide, key return & damper kiss
        float localTonebarThud      = 0.0f; // Smooth low-frequency thud coupled into this key's tonebar
        float harpRailImpactImpulse = 0.0f; // Impulse sent into the Shared 88-Key Harp Frame & Tonebar Bus
        bool  hammerStrikeNow       = false; // True on the exact sample when hammer reaches strike plane
        float effectiveHammerVel    = 0.0f; // Momentum-adjusted velocity after wood inertia & escapement
        float bodyBloomFactor       = 0.0f; // 0..1 non-linear "full sound emergence" factor
    };

    void prepare(double sampleRate)
    {
        sampleRate_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;
        dt_ = static_cast<float>(1.0 / sampleRate_);
        // Smooth 180 Hz low-pass for local tonebar structural thud (no high-frequency noise into pickup!)
        thudLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 180.0f * dt_);
        reset();
    }

    void reset()
    {
        active_ = false;
        inReleasePhase_ = false;
        hammerFired_ = false;
        keyBottomFired_ = false;
        elapsedSec_ = 0.0f;
        scrapeEnv_ = 0.0f;
        thudEnv_ = 0.0f;
        thudLpState_ = 0.0f;
        chokeEnv_ = 0.0f;
        releasePhase_ = 0.0f;
        rngState_ = 12345u;

        for (int i = 0; i < 3; ++i)
        {
            woodModeU_[i] = 0.0f;
            woodModeV_[i] = 0.0f;
        }

        scrapeBpZ1_ = scrapeBpZ2_ = scrapeBpY1_ = scrapeBpY2_ = 0.0f;
    }

    void triggerKeyDown(int midiNote,
                        float rawVelocity,
                        float unevennessAmt,
                        float hammerHardnessParam,
                        bool isPluckedPad,
                        const KeyPhysicalProfile& profile,
                        float velToActionDepth = 1.0f,
                        ExciterFamily family = ExciterFamily::EpFeltHammer,
                        float a4TuningHz = 440.0f)
    {
        const bool wasActive = active_;
        active_ = true;
        inReleasePhase_ = false;
        hammerFired_ = false;
        keyBottomFired_ = false;
        elapsedSec_ = 0.0f;
        exciterFamily_ = family;

        // If damper choke was still decaying from a rapid release, let it decay faster smoothly (no hard cut)
        if (wasActive && chokeEnv_ > 0.0f)
            chokeDecayCoeff_ = std::exp(-dt_ / 0.0018f);

        midiNote_ = midiNote;
        rngState_ ^= static_cast<uint32_t>(midiNote * 7919 + static_cast<int>(rawVelocity * 1000.0f) + 12345);
        if (rngState_ == 0)
            rngState_ = 19730514u;

        // Apply per-key wooden keystick mass inertia (scaled by unevennessAmt)
        float keyMass     = 1.0f + unevennessAmt * (profile.woodMassRatio - 1.0f) * 1.6f;
        float woodStiff   = 1.0f + unevennessAmt * (profile.woodStiffnessRatio - 1.0f) * 1.6f;
        float feltCushion = 1.0f + unevennessAmt * (profile.feltThicknessRatio - 1.0f) * 1.4f;

        float vNorm = std::max(0.01f, std::min(1.0f, rawVelocity));

        float frictionLoss = 0.04f * keyMass * (1.0f - 0.55f * vNorm);
        float vAfterFriction = std::max(0.015f, (vNorm - frictionLoss) / (1.0f - frictionLoss));
        effectiveHammerVel_ = std::min(1.0f, vAfterFriction * (1.0f + 0.30f * (1.0f / keyMass - 1.0f)));

        float inertiaPivot = 0.38f * keyMass;
        float vRatio = effectiveHammerVel_ / std::max(0.10f, inertiaPivot);
        float vPow3 = vRatio * vRatio * vRatio;
        bodyBloomFactor_ = 0.06f + 0.94f * (vPow3 / (1.0f + vPow3));

        float hardness = std::max(0.05f, std::min(1.0f, hammerHardnessParam * profile.hammerDurometer));
        float actVel = (1.0f - velToActionDepth) * 0.55f + velToActionDepth * effectiveHammerVel_;
        float actRaw = (1.0f - velToActionDepth) * 0.55f + velToActionDepth * vNorm;
        float velActionScale = std::pow(std::max(0.01f, actVel), 1.42f);

        float keyNorm = static_cast<float>(std::max(21, std::min(108, midiNote)) - 21) / 87.0f;
        float keyLengthFactor = 1.0f + 0.22f * (keyNorm - 0.5f);
        float clampedA4 = std::max(415.0f, std::min(466.0f, a4TuningHz));
        float f0Approx = clampedA4 * std::pow(2.0f, static_cast<float>(midiNote - 69) / 12.0f);

        if (family == ExciterFamily::ContinuousFrictionBow)
        {
            // Pure Bowed / Rubbed Glass Harmonica: immediate onset, ZERO hammer hit & ZERO keybed thud!
            escapementTimeSec_  = 0.0f;
            keyBottomTimeSec_   = 0.0005f;
            scrapeAmp_          = 0.065f * velActionScale;
            scrapeEnv_          = std::max(scrapeEnv_, 1.0f);
            scrapeDecayCoeff_   = std::exp(-dt_ / 0.028f);
            updateScrapeFilter(2200.0f * woodStiff, 1.6f, !wasActive);
            thudTargetAmp_      = 0.0f;
            keyBottomTargetAmp_ = 0.0f;
            harpImpulseScale_   = 0.0f;
            return;
        }
        else if (family == ExciterFamily::AcousticMallet)
        {
            // Yarn / Cord / Wood Mallet: immediate strike, pitched mallet-head puff/tap, ZERO piano keybed boom!
            escapementTimeSec_ = 0.00015f;
            keyBottomTimeSec_  = 0.00025f;
            scrapeAmp_         = (0.42f * velActionScale * (0.55f + 0.75f * hardness)) / feltCushion;
            scrapeEnv_         = std::max(scrapeEnv_, 1.0f);
            scrapeDecayCoeff_  = std::exp(-dt_ / (0.0042f - 0.0022f * hardness));

            float malletFreq = std::min(4800.0f, (460.0f + 2300.0f * hardness * hardness) * std::pow(f0Approx / 261.63f, 0.28f));
            updateScrapeFilter(malletFreq, 1.15f, !wasActive);

            const float mFreqs[3]  = { 235.0f, 540.0f * keyLengthFactor, 1180.0f * keyLengthFactor };
            const float mDecays[3] = { 0.0085f, 0.0050f, 0.0028f };
            for (int i = 0; i < 3; ++i)
            {
                float w = 2.0f * 3.14159265358979323846f * (mFreqs[i] * woodStiff) * dt_;
                float r = std::exp(-dt_ / mDecays[i]);
                woodCos_[i] = r * std::cos(w);
                woodSin_[i] = r * std::sin(w);
            }
            thudTargetAmp_      = 0.0f;
            keyBottomTargetAmp_ = 0.32f * std::pow(std::max(0.01f, actRaw), 1.38f) * (0.5f + 0.7f * hardness);
            harpImpulseScale_   = 0.0f; // No 88-key electric-piano harp rail thud!
            return;
        }
        else if (family == ExciterFamily::PluckNailPad)
        {
            // Kalimba Thumbnail / Pianet Pad: crisp nail/pad release + small hollow gourd tap, ZERO piano keybed boom!
            escapementTimeSec_ = 0.00025f * keyMass;
            keyBottomTimeSec_  = 0.0009f;
            scrapeAmp_         = 0.34f * velActionScale * (0.55f + 0.70f * hardness);
            scrapeEnv_         = std::max(scrapeEnv_, 1.0f);
            scrapeDecayCoeff_  = std::exp(-dt_ / 0.0024f);
            updateScrapeFilter((1400.0f + 1600.0f * hardness) * woodStiff, 1.45f, !wasActive);

            const float pFreqs[3]  = { 270.0f, 560.0f * keyLengthFactor, 1140.0f * keyLengthFactor };
            const float pDecays[3] = { 0.014f, 0.0075f, 0.0035f };
            for (int i = 0; i < 3; ++i)
            {
                float w = 2.0f * 3.14159265358979323846f * (pFreqs[i] * woodStiff) * dt_;
                float r = std::exp(-dt_ / pDecays[i]);
                woodCos_[i] = r * std::cos(w);
                woodSin_[i] = r * std::sin(w);
            }
            thudTargetAmp_      = 0.0f;
            keyBottomTargetAmp_ = 0.34f * std::pow(std::max(0.01f, actRaw), 1.40f);
            harpImpulseScale_   = 0.0f;
            return;
        }
        else if (family == ExciterFamily::ClavRubberTangent)
        {
            // Hohner D6 Clavinet Rubber Tangent striking Steel String on Metal Anvil: ultra-fast & snappy!
            escapementTimeSec_ = (0.00035f + 0.0011f * std::pow(1.0f - effectiveHammerVel_, 1.5f)) * keyMass;
            keyBottomTimeSec_  = escapementTimeSec_ + 0.0006f;
            scrapeAmp_         = 0.52f * velActionScale * (0.65f + 0.55f * hardness);
            scrapeEnv_         = std::max(scrapeEnv_, 1.0f);
            scrapeDecayCoeff_  = std::exp(-dt_ / 0.0020f);
            updateScrapeFilter((1350.0f + 950.0f * hardness) * woodStiff, 1.65f, !wasActive);

            const float cFreqs[3]  = { 175.0f, 410.0f * keyLengthFactor, 920.0f * keyLengthFactor };
            const float cDecays[3] = { 0.012f, 0.0065f, 0.0032f };
            for (int i = 0; i < 3; ++i)
            {
                float w = 2.0f * 3.14159265358979323846f * (cFreqs[i] * woodStiff) * dt_;
                float r = std::exp(-dt_ / cDecays[i]);
                woodCos_[i] = r * std::cos(w);
                woodSin_[i] = r * std::sin(w);
            }
            thudDecayCoeff_     = std::exp(-dt_ / 0.0040f);
            thudTargetAmp_      = 0.08f * velActionScale;
            keyBottomTargetAmp_ = 0.46f * std::pow(std::max(0.01f, actRaw), 1.42f);
            harpImpulseScale_   = 0.22f;
            return;
        }

        // Default Family 0: EpFeltHammer (Rhodes, Wurlitzer, CP-80 Electric Grand)
        if (isPluckedPad)
            escapementTimeSec_ = 0.00025f * keyMass;
        else
            escapementTimeSec_ = (0.0010f + 0.0045f * std::pow(1.0f - effectiveHammerVel_, 1.6f)) * keyMass;

        keyBottomTimeSec_ = escapementTimeSec_ + (0.0020f + 0.0050f * (1.0f - effectiveHammerVel_)) * feltCushion;

        scrapeAmp_ = (0.38f * velActionScale) / feltCushion;
        scrapeEnv_ = std::max(scrapeEnv_, 1.0f);
        scrapeDecayCoeff_ = std::exp(-dt_ / std::max(0.0014f, (escapementTimeSec_ + 0.0012f) * 0.85f));

        const float baseFreqs[3]  = { 72.0f, 148.0f * keyLengthFactor, 290.0f * keyLengthFactor };
        const float baseDecays[3] = { 0.032f, 0.018f, 0.0095f };

        for (int i = 0; i < 3; ++i)
        {
            float f = baseFreqs[i] * woodStiff;
            float omega = 2.0f * 3.14159265358979323846f * f * dt_;
            float r = std::exp(-dt_ / baseDecays[i]);
            woodCos_[i] = r * std::cos(omega);
            woodSin_[i] = r * std::sin(omega);
        }

        updateScrapeFilter(780.0f * woodStiff, 1.3f, !wasActive);

        thudDecayCoeff_ = std::exp(-dt_ / (0.0085f - 0.0035f * hardness));
        thudTargetAmp_  = (0.26f * std::pow(std::max(0.01f, actVel), 1.38f)) * (0.65f + 0.55f * hardness);

        keyBottomTargetAmp_ = (0.88f * std::pow(std::max(0.01f, actRaw), 1.48f)) * keyMass / feltCushion;
        harpImpulseScale_   = 1.0f;
    }

    /**
     * Triggered on Note-Off / Sustain Pedal Release:
     * Both the damper-felt graze AND key-off mechanical settle are strictly proportional to the
     * actual instantaneous vibrational energy of the reed (0 energy -> 0 key-off sound!).
     */
    void triggerKeyUp(float reedVibratingEnergy, float f0, float damperHaloAmount = 0.5f, float releaseTimeNorm = 0.22f)
    {
        if (inReleasePhase_)
            return;

        inReleasePhase_ = true;
        f0Release_ = f0;

        // Normalize instantaneous reed vibrational energy (0 when reed has decayed, ~1 at fresh fortissimo ring)
        float normEnergy = std::max(0.0f, std::min(1.0f, reedVibratingEnergy * 1.15f));
        if (normEnergy < 0.002f || damperHaloAmount <= 0.001f)
        {
            chokeEnv_ = 0.0f;
            return;
        }

        if (!active_)
            active_ = true;

        // Loose / long release times cushion the damper pad landing smoothly; tight release times snap crisply
        float releaseSoftness = 1.0f / (1.0f + 1.8f * std::max(0.0f, releaseTimeNorm - 0.25f));
        float energyWeight = normEnergy * std::sqrt(normEnergy) * (0.25f + 0.85f * damperHaloAmount) * releaseSoftness;

        // Family-specific release mechanics!
        if (exciterFamily_ == ExciterFamily::ContinuousFrictionBow)
        {
            // Wet finger / magnetic bow lifting off glass or reed: completely silent & click-free!
            chokeEnv_ = 0.0f;
            return;
        }
        else if (exciterFamily_ == ExciterFamily::AcousticMallet || exciterFamily_ == ExciterFamily::PluckNailPad)
        {
            // Subtle felt damper bar kiss on vibraphone/celeste, zero wooden piano key-return knock!
            chokeEnv_ = 0.06f * energyWeight;
            chokeDecayCoeff_ = std::exp(-dt_ / (0.0055f + 0.010f * releaseTimeNorm));
            return;
        }
        else if (exciterFamily_ == ExciterFamily::ClavRubberTangent)
        {
            // Signature Hohner D6 Clavinet tangent lift-off & yarn string damper "chk" snap!
            chokeEnv_ = 0.24f * energyWeight;
            chokeDecayCoeff_ = std::exp(-dt_ / (0.0028f + 0.0050f * releaseTimeNorm));
            float returnImpulse = 0.035f * energyWeight;
            woodModeV_[1] += returnImpulse * 0.45f;
            woodModeV_[2] += returnImpulse * 0.35f;
            return;
        }

        // 1. Subtle felt damper pad grazing the vibrating reed (zero constant floor!)
        chokeEnv_ = 0.14f * energyWeight;
        float grazeTau = 0.0045f + 0.010f * releaseTimeNorm;
        chokeDecayCoeff_ = std::exp(-dt_ / grazeTau);

        // 2. Gentle back-rail key settle scaled by remaining reed energy (never a loud fixed thump!)
        float returnImpulse = 0.042f * energyWeight;
        woodModeV_[0] += returnImpulse * 0.65f;
        woodModeV_[1] += returnImpulse * 0.30f;
        woodModeV_[2] += returnImpulse * 0.12f;
    }

    OutputSample processSample()
    {
        OutputSample out;
        if (!active_)
            return out;

        // 1. Hammer reaches tine/reed strike plane
        if (!hammerFired_ && elapsedSec_ >= escapementTimeSec_)
        {
            hammerFired_ = true;
            out.hammerStrikeNow       = true;
            out.effectiveHammerVel    = effectiveHammerVel_;
            out.bodyBloomFactor       = bodyBloomFactor_;
            out.harpRailImpactImpulse += thudTargetAmp_ * 0.45f * harpImpulseScale_;
            thudEnv_ = std::min(0.65f, thudEnv_ + thudTargetAmp_);
        }

        // 2. Wooden keystick bottoms out on front-rail punching felt -> sends wooden thud into the whole harp!
        if (!keyBottomFired_ && elapsedSec_ >= keyBottomTimeSec_)
        {
            keyBottomFired_ = true;
            woodModeV_[0] += keyBottomTargetAmp_ * 0.70f;
            woodModeV_[1] += keyBottomTargetAmp_ * 0.48f;
            woodModeV_[2] += keyBottomTargetAmp_ * 0.30f;

            // Inject the wooden key-bottoming shockwave into the Shared 88-Key Harp Frame & Tonebars!
            out.harpRailImpactImpulse += keyBottomTargetAmp_ * 0.85f * harpImpulseScale_;
            thudEnv_ = std::min(0.75f, thudEnv_ + keyBottomTargetAmp_ * 0.18f * harpImpulseScale_);
        }

        float white = nextWhiteNoise();

        // Process Stage 1: Pedestal / Whippen felt-on-wood friction scrape
        float scrapeSig = 0.0f;
        if (scrapeEnv_ > 0.0005f || std::abs(scrapeBpY1_) > 0.00005f)
        {
            float bpIn = white * scrapeEnv_ * scrapeAmp_;
            float bpOut = bpB0_ * bpIn + bpB1_ * scrapeBpZ1_ + bpB2_ * scrapeBpZ2_
                        - bpA1_ * scrapeBpY1_ - bpA2_ * scrapeBpY2_;
            scrapeBpZ2_ = scrapeBpZ1_;
            scrapeBpZ1_ = bpIn;
            scrapeBpY2_ = scrapeBpY1_;
            scrapeBpY1_ = bpOut;

            scrapeSig = bpOut;
            scrapeEnv_ *= scrapeDecayCoeff_;
        }

        // Process Stage 2: Smooth low-passed structural tonebar thud (zero high-frequency fuzz!)
        if (thudEnv_ > 0.0001f)
        {
            thudLpState_ = (1.0f - thudLpCoeff_) * thudEnv_ + thudLpCoeff_ * thudLpState_;
            out.localTonebarThud = thudLpState_;
            thudEnv_ *= thudDecayCoeff_;
        }
        else if (std::abs(thudLpState_) > 0.00005f)
        {
            thudLpState_ *= thudLpCoeff_;
            out.localTonebarThud = thudLpState_;
        }

        // Process Stage 3: 3-mode wooden keystick & pine keybed cavity resonator
        float woodSum = 0.0f;
        float maxWoodEnergy = 0.0f;
        for (int i = 0; i < 3; ++i)
        {
            float u = woodModeU_[i];
            float v = woodModeV_[i];
            float uNext = woodCos_[i] * u - woodSin_[i] * v;
            float vNext = woodSin_[i] * u + woodCos_[i] * v;
            woodModeU_[i] = uNext;
            woodModeV_[i] = vNext;
            woodSum += uNext;
            maxWoodEnergy = std::max(maxWoodEnergy, std::abs(uNext) + std::abs(vNext));
        }

        // Process Stage 4: Subtle note-off damper felt brush (strictly proportional to reed energy, no loud fake tone)
        float chokeSig = 0.0f;
        if (chokeEnv_ > 0.0002f)
        {
            releasePhase_ += 2.0f * 3.14159265358979323846f * std::min(f0Release_, 900.0f) * dt_;
            if (releasePhase_ > 6.2831853f)
                releasePhase_ -= 6.2831853f;

            float muteWave = (exciterFamily_ == ExciterFamily::ClavRubberTangent)
                ? (std::sin(releasePhase_ * 2.0f) * 0.24f + white * 0.76f)
                : (std::sin(releasePhase_) * 0.35f + white * 0.45f);
            chokeSig = muteWave * chokeEnv_ * 0.11f;
            chokeEnv_ *= chokeDecayCoeff_;
        }

        out.acousticWoodAndFelt = scrapeSig * 0.34f + woodSum * 0.58f + chokeSig;

        elapsedSec_ += dt_;

        if (hammerFired_ && keyBottomFired_ && scrapeEnv_ <= 0.0005f
            && thudEnv_ <= 0.0001f && maxWoodEnergy <= 0.0003f && chokeEnv_ <= 0.0003f)
        {
            active_ = false;
        }

        return out;
    }

    bool isActive() const { return active_; }
    float getBodyBloomFactor() const { return bodyBloomFactor_; }
    float getEffectiveHammerVel() const { return effectiveHammerVel_; }

private:
    float nextWhiteNoise()
    {
        rngState_ ^= rngState_ << 13;
        rngState_ ^= rngState_ >> 17;
        rngState_ ^= rngState_ << 5;
        return (static_cast<float>(rngState_ & 0x00FFFFFFu) / static_cast<float>(0x00800000u)) - 1.0f;
    }

    void updateScrapeFilter(float centerHz, float Q, bool clearState)
    {
        float fClamped = std::max(80.0f, std::min(static_cast<float>(sampleRate_ * 0.42), centerHz));
        float w0 = 2.0f * 3.14159265358979323846f * fClamped / static_cast<float>(sampleRate_);
        float sinW0 = std::sin(w0);
        float cosW0 = std::cos(w0);
        float alpha = sinW0 / (2.0f * Q);

        float a0 = 1.0f + alpha;
        bpB0_ = (alpha) / a0;
        bpB1_ = 0.0f;
        bpB2_ = (-alpha) / a0;
        bpA1_ = (-2.0f * cosW0) / a0;
        bpA2_ = (1.0f - alpha) / a0;

        if (clearState)
            scrapeBpZ1_ = scrapeBpZ2_ = scrapeBpY1_ = scrapeBpY2_ = 0.0f;
    }

    double sampleRate_ = 44100.0;
    float  dt_ = 1.0f / 44100.0f;

    bool  active_ = false;
    bool  inReleasePhase_ = false;
    bool  hammerFired_ = false;
    bool  keyBottomFired_ = false;

    int   midiNote_ = 60;
    uint32_t rngState_ = 12345u;
    ExciterFamily exciterFamily_ = ExciterFamily::EpFeltHammer;
    float harpImpulseScale_ = 1.0f;

    float elapsedSec_ = 0.0f;
    float escapementTimeSec_ = 0.002f;
    float keyBottomTimeSec_ = 0.005f;
    float effectiveHammerVel_ = 0.5f;
    float bodyBloomFactor_ = 0.5f;

    float scrapeAmp_ = 0.0f;
    float scrapeEnv_ = 0.0f;
    float scrapeDecayCoeff_ = 0.99f;

    float bpB0_ = 0.1f, bpB1_ = 0.0f, bpB2_ = -0.1f, bpA1_ = 0.0f, bpA2_ = 0.0f;
    float scrapeBpZ1_ = 0.0f, scrapeBpZ2_ = 0.0f, scrapeBpY1_ = 0.0f, scrapeBpY2_ = 0.0f;

    float thudEnv_ = 0.0f;
    float thudDecayCoeff_ = 0.99f;
    float thudTargetAmp_ = 0.0f;
    float thudLpCoeff_ = 0.95f;
    float thudLpState_ = 0.0f;

    float keyBottomTargetAmp_ = 0.0f;
    float woodCos_[3] = { 1.0f, 1.0f, 1.0f };
    float woodSin_[3] = { 0.0f, 0.0f, 0.0f };
    float woodModeU_[3] = { 0.0f, 0.0f, 0.0f };
    float woodModeV_[3] = { 0.0f, 0.0f, 0.0f };

    float f0Release_ = 440.0f;
    float releasePhase_ = 0.0f;
    float chokeEnv_ = 0.0f;
    float chokeDecayCoeff_ = 0.99f;
};

} // namespace FluxHarpDSP
