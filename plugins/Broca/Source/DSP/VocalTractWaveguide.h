#pragma once

#include "BrocaModel.h"
#include "CorticalEncoder.h"
#include "GlottalExciter.h"
#include <array>
#include <cmath>
#include <algorithm>

namespace BrocaDSP
{

/**
 * VocalTractWaveguide implements Gunnar Fant's Acoustic Theory of Speech Production + Klatt 1980:
 *  1) Voiced Path: True 4-Formant ALL-POLE CASCADE (F1 -> F2 -> F3 -> F4 resonant low-pass pole pairs)
 *     where lower formants pass at exact 0 dB unity gain, preserving 100% chest warmth and natural
 *     vowel spectral balance (/a/, /e/, /i/, /o/, /u/) without parallel bandpass honk!
 *  2) Coupled 10-Section Kelly-Lochbaum Cylindrical Waveguide + Velopharyngeal Nasal Port (Full Mode)
 *  3) Unvoiced Supraglottal Path: Parallel F3/F4/F5 fricative excitation + Lip Radiation Impedance
 */
class VocalTractWaveguide
{
public:
    static constexpr int kNumSections = 10;

    VocalTractWaveguide()
    {
        areas_.fill(1.0f);
        setSampleRate(44100.0);
        reset();
    }

    void setSampleRate(double sampleRate)
    {
        fs_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;
        dcPole_ = static_cast<float>(std::exp(-2.0 * M_PI * 24.0 / fs_));
        lipRadiationSvf_.setCoeffs(950.0f, 0.65f, fs_);
        wgSmoothLp_.setCoeffs(4800.0f, 0.707f, fs_);
        acousticAirLp_.setCoeffs(12500.0f, 0.707f, fs_);
        coeffStepSamples_ = std::max(1, static_cast<int>(std::round(fs_ * 0.00035)));
    }

    void reset()
    {
        fwd_.fill(0.0f);
        bwd_.fill(0.0f);
        nasalFwd_.fill(0.0f);
        nasalBwd_.fill(0.0f);
        for (auto& f : formantSvf_) f.reset();
        nasalPoleSvf_.reset();
        nasalZeroSvf_.reset();
        lipRadiationSvf_.reset();
        wgSmoothLp_.reset();
        acousticAirLp_.reset();
        wgPhase_ = 0.0f;
        wgPrevSample_ = 0.0f;
        wgCurrSample_ = 0.0f;
        dcX1_ = 0.0f;
        dcY1_ = 0.0f;
        coeffCounter_ = 0;
    }

    void updateArticulators(const std::array<float, 8>& z,
                            const BrocaModel& model,
                            float formantShiftSemitones,
                            float tractDetuneRatio = 1.0f)
    {
        float z0 = std::clamp(z[0], -3.0f, 3.0f) / 3.0f; // Jaw / Vowel Height (-1 closed .. +1 open)
        float z1 = std::clamp(z[1], -3.0f, 3.0f) / 3.0f; // Tongue Front-Back (-1 back .. +1 front)
        float z2 = std::clamp(z[2], -3.0f, 3.0f) / 3.0f; // Lip Rounding & Nasal Velum
        float z3 = std::clamp(z[3], -3.0f, 3.0f) / 3.0f; // Alveolar Constriction
        float z6 = std::clamp(z[6], -3.0f, 3.0f) / 3.0f; // Dynamic Tract Scale

        jawOpen_     = std::clamp(0.48f + 0.44f * z0, 0.06f, 0.96f);
        tongueFront_ = std::clamp(0.50f + 0.46f * z1, 0.04f, 0.96f);
        lipRounding_ = std::clamp(0.35f + 0.48f * z2, 0.02f, 0.96f);
        velumOpen_   = std::clamp(model.nasalCoupling + 0.38f * std::max(0.0f, z2), 0.0f, 0.85f);

        float semitoneScale = std::pow(2.0f, -formantShiftSemitones / 12.0f);
        float z6LengthScale = std::pow(2.0f, 0.28f * z6);
        effectiveTractCm_ = std::clamp(model.baseTractLengthCm * z6LengthScale * semitoneScale * tractDetuneRatio,
                                       9.5f, 28.0f);

        // 1. Mid-Sagittal 10-Section Vocal Tract Area Function
        float constrictPos = 3.1f + 3.8f * tongueFront_;
        float constrictDepth = 0.68f * (1.0f - 0.72f * jawOpen_);

        for (int i = 0; i < kNumSections; ++i)
        {
            float pos = static_cast<float>(i);
            float dist = (pos - constrictPos) / 2.15f;
            float tongueBump = constrictDepth * std::exp(-0.5f * dist * dist);
            float pharynxFactor = (i < 4) ? (1.05f + 0.55f * (tongueFront_ - 0.5f) - 0.35f * z0) : 1.0f;
            float oralFactor    = (i >= 4 && i < 8) ? (0.65f + 1.25f * jawOpen_) : 1.0f;

            float area = 1.65f * pharynxFactor * oralFactor * (1.0f - tongueBump);
            if (i == 7 || i == 8)
                area *= (1.0f - 0.52f * std::max(0.0f, z3));
            if (i == 9)
                area = 0.35f + 2.45f * jawOpen_ * (1.0f - 0.72f * lipRounding_);

            areas_[static_cast<size_t>(i)] = std::clamp(area, 0.14f, 4.8f);
        }

        for (int i = 0; i < kNumSections - 1; ++i)
        {
            float aL = areas_[static_cast<size_t>(i)];
            float aR = areas_[static_cast<size_t>(i + 1)];
            refl_[static_cast<size_t>(i)] = std::clamp((aL - aR) / (aL + aR), -0.90f, 0.90f);
        }
        lipRefl_ = -std::clamp(0.86f - 0.15f * (areas_[9] / 3.0f), 0.55f, 0.88f);

        // 2. Authentic IPA Vowel Formant Frequencies (F1: 270..850 Hz, F2: 750..2350 Hz, F3: 2100..3100 Hz)
        float lengthScale = 17.5f / effectiveTractCm_;
        float f1Scale = model.formantAnchorsHz[0] / 500.0f;
        float f2Scale = model.formantAnchorsHz[1] / 1500.0f;
        float f3Scale = model.formantAnchorsHz[2] / 2500.0f;

        float f1Base = f1Scale * (270.0f + 560.0f * jawOpen_ - 65.0f * lipRounding_);
        float f2Base = f2Scale * (820.0f + 1480.0f * tongueFront_ - 260.0f * lipRounding_);
        float f3Base = f3Scale * (2550.0f - 320.0f * lipRounding_ + 180.0f * tongueFront_);
        float f4Base = model.formantAnchorsHz[3];
        float f5Base = model.formantAnchorsHz[4];

        std::array<float, 5> fHz = {
            std::clamp(f1Base * lengthScale, 220.0f, 1050.0f),
            std::clamp(f2Base * lengthScale, std::max(600.0f, f1Base * lengthScale + 220.0f), 3100.0f),
            std::clamp(f3Base * lengthScale, 1700.0f, 4300.0f),
            std::clamp(f4Base * lengthScale, 2600.0f, 5400.0f),
            std::clamp(f5Base * lengthScale, 3500.0f, 6400.0f)
        };

        // Compute resonant Q values for Fant All-Pole Cascade (keep Q natural: 3.5 .. 11.5 so vowels sing without ringing honk!)
        float prodQ = 1.0f;
        for (size_t k = 0; k < 5; ++k)
        {
            float bw = model.formantBandwidthsHz[k] * 1.35f / std::max(0.5f, model.formantSharpness);
            if (k == 0) bw *= (1.0f + 0.85f * velumOpen_); // Klatt nasal broadening of F1
            float qVal = std::clamp(fHz[k] / std::max(45.0f, bw), 2.2f, 11.5f);
            formantSvf_[k].setCoeffs(fHz[k], qVal, fs_);
            if (k < 4)
                prodQ *= std::pow(qVal, 0.22f);
        }

        // Gentle cascade energy normalization so sharp formants (Tuvan/Voder) stay balanced with soft voices
        cascadeGainNorm_ = 6.8f / std::clamp(prodQ, 1.15f, 3.6f);

        nasalPoleSvf_.setCoeffs(std::clamp(270.0f * lengthScale, 180.0f, 450.0f), 3.2f, fs_);
        nasalZeroSvf_.setCoeffs(std::clamp(480.0f * lengthScale, 320.0f, 800.0f), 2.2f, fs_);
    }

    float processSample(const ExcitationSignals& exc,
                        const CorticalFrame& cortex,
                        const BrocaModel& model,
                        float formantShiftSemitones,
                        bool ecoMode,
                        float tractDetuneRatio = 1.0f)
    {
        if (coeffCounter_ <= 0)
        {
            updateArticulators(cortex.latents, model, formantShiftSemitones, tractDetuneRatio);
            coeffCounter_ = coeffStepSamples_;
        }
        --coeffCounter_;

        float uGlottis = exc.glottalDrive;

        // --- 1. Fant All-Pole Cascade + Higher-Pole Correction (Restores natural F2 & F3 vowel diction!) ---
        // Note: TPT SVF 'lp' has (1 + z^-1)^2 Nyquist zeros that over-attenuate F2/F3 when 4 stages cascade.
        // We combine the warm chest/F1 cascade with Fant's Higher-Pole Correction (explicit F2, F3, F4 presence
        // resonators tapped directly from the glottal/oral stream) so /i/, /e/, /ae/, /a/, /o/, /u/ speak clearly!
        float sig = uGlottis;

        if (velumOpen_ > 0.02f)
        {
            float nLp, nBp, nHp;
            nasalPoleSvf_.process(sig, nLp, nBp, nHp);
            float zLp, zBp, zHp;
            nasalZeroSvf_.process(sig, zLp, zBp, zHp);
            float oralAntiResonance = sig - 0.70f * velumOpen_ * (nasalZeroSvf_.k * zBp);
            sig = (1.0f - 0.35f * velumOpen_) * oralAntiResonance + 0.55f * velumOpen_ * nLp;
        }

        const float oralIn = sig;
        float lp0, bp0, hp0;
        formantSvf_[0].process(oralIn, lp0, bp0, hp0); // F1 chest & jaw body

        float lp1, bp1, hp1;
        formantSvf_[1].process(0.55f * lp0 + 0.45f * oralIn, lp1, bp1, hp1); // F2 tongue front/back diction!

        float lp2, bp2, hp2;
        formantSvf_[2].process(0.50f * lp1 + 0.50f * oralIn, lp2, bp2, hp2); // F3 lip/singer formant clarity!

        float lp3, bp3, hp3;
        formantSvf_[3].process(0.55f * lp2 + 0.45f * oralIn, lp3, bp3, hp3); // F4 presence!

        // Sum warm F1->F4 cascade body + crisp F2/F3 articulatory presence peaks (alternating Klatt phase signs)
        float cascadeOut = (0.58f * lp3
                          + 0.72f * bp1 * formantSvf_[1].k * 2.4f
                          - 0.48f * bp2 * formantSvf_[2].k * 2.2f
                          + 0.26f * bp3 * formantSvf_[3].k * 2.0f) * cascadeGainNorm_;

        // --- 2. Supraglottal Fricative Coloring (unity-normalized F5 front-cavity resonance on /s/ /sh/ /t/) ---
        float f5Lp, f5Bp, f5Hp;
        formantSvf_[4].process(exc.fricativeBypass, f5Lp, f5Bp, f5Hp);
        float shapedFricative = 0.65f * exc.fricativeBypass + 0.55f * (formantSvf_[4].k * f5Bp);

        // --- 3. Coupled 10-Section Kelly-Lochbaum Physical Tube Body (Full Mode) ---
        float waveguideOut = 0.0f;
        if (!ecoMode)
        {
            float fWg = std::clamp(135000.0f / effectiveTractCm_, 5200.0f, 12200.0f);
            wgPhase_ += fWg / static_cast<float>(fs_);
            while (wgPhase_ >= 1.0f)
            {
                wgPhase_ -= 1.0f;
                wgPrevSample_ = wgCurrSample_;
                wgCurrSample_ = stepKellyLochbaum(uGlottis, exc.fricativeBypass);
            }
            float interpWg = wgPrevSample_ + wgPhase_ * (wgCurrSample_ - wgPrevSample_);
            float wLp, wBp, wHp;
            wgSmoothLp_.process(interpWg, wLp, wBp, wHp);
            waveguideOut = wLp;
        }

        // Blend warm Fant All-Pole Cascade + subtle woody Kelly-Lochbaum chest reflections + front consonants
        float rawTract = ecoMode
                       ? (1.12f * cascadeOut + shapedFricative)
                       : (0.95f * cascadeOut + 0.24f * waveguideOut + shapedFricative);

        // Authentic Lip Radiation Differentiation (+6 dB/oct presence lift above ~850 Hz so F2 & F3 articulate clearly!)
        float rLp, rBp, rHp;
        lipRadiationSvf_.process(rawTract, rLp, rBp, rHp);
        float radiatedRaw = 0.55f * rawTract + 0.62f * (rBp + rHp);

        float aLp, aBp, aHp;
        acousticAirLp_.process(radiatedRaw, aLp, aBp, aHp);

        // 24 Hz DC Blocker (NO harsh internal distortion—clean linear acoustic output!)
        float dcFree = aLp - dcX1_ + dcPole_ * dcY1_;
        dcX1_ = aLp;
        dcY1_ = dcFree;

        return dcFree;
    }

    const std::array<float, kNumSections>& getAreas() const { return areas_; }
    float getJawOpen() const { return jawOpen_; }
    float getTongueFront() const { return tongueFront_; }
    float getLipRounding() const { return lipRounding_; }
    float getVelumOpen() const { return velumOpen_; }
    float getEffectiveTractCm() const { return effectiveTractCm_; }

private:
    float stepKellyLochbaum(float uGlottis, float fric)
    {
        constexpr float kWallLoss = 0.955f;
        constexpr float kGlottalRefl = 0.74f;

        std::array<float, kNumSections> nextFwd = { 0.0f };
        std::array<float, kNumSections> nextBwd = { 0.0f };

        nextFwd[0] = std::clamp(0.38f * uGlottis + kGlottalRefl * bwd_[0], -3.0f, 3.0f);

        for (int i = 0; i < kNumSections - 1; ++i)
        {
            float f = fwd_[static_cast<size_t>(i)] * kWallLoss;
            float b = bwd_[static_cast<size_t>(i + 1)] * kWallLoss;
            float k = refl_[static_cast<size_t>(i)];

            if (i == 4 && velumOpen_ > 0.02f)
            {
                float vCouple = 0.25f * velumOpen_;
                float nasalBack = nasalBwd_[0] * 0.92f;
                nasalFwd_[1] = nasalFwd_[0] * 0.92f;
                nasalFwd_[0] = (1.0f - vCouple) * nasalBack + vCouple * (f + b);
                nasalBwd_[0] = nasalBwd_[1] * 0.90f;
                nasalBwd_[1] = -0.68f * nasalFwd_[1];
                f = (1.0f - 0.5f * vCouple) * f + 0.5f * vCouple * nasalBack;
            }

            if (i == 7)
                f += 0.20f * fric;

            float w = k * (f + b);
            nextFwd[static_cast<size_t>(i + 1)] = std::clamp(f + w, -3.0f, 3.0f);
            nextBwd[static_cast<size_t>(i)]     = std::clamp(b - w, -3.0f, 3.0f);
        }

        float lipIncident = fwd_[kNumSections - 1] * kWallLoss;
        float lipTransmitted = (1.0f + lipRefl_) * lipIncident;
        nextBwd[kNumSections - 1] = lipRefl_ * lipIncident;
        float nostrilOut = 0.30f * velumOpen_ * nasalFwd_[1];

        fwd_ = nextFwd;
        bwd_ = nextBwd;
        return lipTransmitted + nostrilOut;
    }

    double fs_ = 44100.0;
    float dcPole_ = 0.999f;
    float dcX1_ = 0.0f, dcY1_ = 0.0f;

    float effectiveTractCm_ = 17.5f;
    float jawOpen_ = 0.5f;
    float tongueFront_ = 0.5f;
    float lipRounding_ = 0.35f;
    float velumOpen_ = 0.16f;
    float cascadeGainNorm_ = 0.55f;

    std::array<float, kNumSections> areas_;
    std::array<float, kNumSections - 1> refl_ = { 0.0f };
    float lipRefl_ = -0.82f;

    std::array<float, kNumSections> fwd_ = { 0.0f };
    std::array<float, kNumSections> bwd_ = { 0.0f };
    std::array<float, 2> nasalFwd_ = { 0.0f, 0.0f };
    std::array<float, 2> nasalBwd_ = { 0.0f, 0.0f };

    float wgPhase_ = 0.0f;
    float wgPrevSample_ = 0.0f;
    float wgCurrSample_ = 0.0f;

    std::array<TptSvf, 5> formantSvf_;
    TptSvf nasalPoleSvf_;
    TptSvf nasalZeroSvf_;
    TptSvf lipRadiationSvf_;
    TptSvf wgSmoothLp_;
    TptSvf acousticAirLp_;

    int coeffStepSamples_ = 16;
    int coeffCounter_ = 0;
};

} // namespace BrocaDSP
