#pragma once

#include "TeppanyakiParams.h"
#include "TeppanyakiFDTD.h"
#include "TeppanyakiAirHybrid.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace TeppanyakiDSP
{

class TeppanyakiEngine
{
public:
    void prepare(double sampleRate, int /*maxBlockSize*/)
    {
        fs_ = std::max(22050.0, sampleRate);

        slotA_.allocate();
        slotB_.allocate();
        airHybrid_.prepare(fs_);

        const size_t maxPreDelaySamp = static_cast<size_t>(std::ceil(0.300 * fs_)) + 16;
        preDelayL_.assign(maxPreDelaySamp, 0.0f);
        preDelayR_.assign(maxPreDelaySamp, 0.0f);
        preDelayWrite_ = 0;

        activeSlot_              = 0;
        xfadeActive_             = false;
        xfadeProgress_           = 1.0f;
        pendingRebuildDebounce_  = 0;
        hasProcessedAnySamples_  = false;
        paramsInitialized_       = false;
        isAsleep_                = false;
        silentInputSamples_      = 0;

        const int initTier = resolveEffectiveTier(params_);
        slotA_.configureGeometry(params_.alloy, params_.sizeScale, params_.thicknessScale, params_.tensionScale, initTier);
        slotB_.configureGeometry(params_.alloy, params_.sizeScale, params_.thicknessScale, params_.tensionScale, initTier);

        appliedGeom_ = { params_.alloy, initTier, params_.sizeScale, params_.thicknessScale, params_.tensionScale };
        targetGeom_  = appliedGeom_;

        resetResamplerAndFilters();
        updateAllDynamicCoeffs();
        snapSmoothToTargets();
    }

    void reset() noexcept
    {
        slotA_.clearState();
        slotB_.clearState();
        airHybrid_.reset();
        std::fill(preDelayL_.begin(), preDelayL_.end(), 0.0f);
        std::fill(preDelayR_.begin(), preDelayR_.end(), 0.0f);
        preDelayWrite_          = 0;
        hasProcessedAnySamples_ = false;
        isAsleep_               = false;
        silentInputSamples_     = 0;
        resetResamplerAndFilters();
    }

    void setOfflineRendering(bool isOffline) noexcept
    {
        if (isOffline_ != isOffline)
        {
            isOffline_ = isOffline;
            paramsInitialized_ = false; // Force tier re-evaluation
        }
    }

    void setParameters(const TeppanyakiParameters& p) noexcept
    {
        // Dirty-check: skip redundant trig/exp/Gaussian patch rebuilds when no knob moved!
        if (paramsInitialized_ && p.approxEquals(params_))
            return;

        params_ = p;
        paramsInitialized_ = true;
        const int effTier = resolveEffectiveTier(params_);

        const GeometryKey desired{
            params_.alloy,
            effTier,
            std::round(params_.sizeScale * 50.0f) / 50.0f,
            std::round(params_.thicknessScale * 50.0f) / 50.0f,
            std::round(params_.tensionScale * 40.0f) / 40.0f
        };

        if (!desired.matches(targetGeom_))
        {
            targetGeom_ = desired;
            isAsleep_   = false;
            if (!hasProcessedAnySamples_)
            {
                auto& cur = (activeSlot_ == 0) ? slotA_ : slotB_;
                cur.configureGeometry(targetGeom_.alloy, targetGeom_.sizeScale,
                                      targetGeom_.thicknessScale, targetGeom_.tensionScale, targetGeom_.tier);
                appliedGeom_ = targetGeom_;
                pendingRebuildDebounce_ = 0;
            }
            else
            {
                pendingRebuildDebounce_ = static_cast<int>(0.012 * fs_);
            }
        }

        updateAllDynamicCoeffs();
        if (!hasProcessedAnySamples_)
            snapSmoothToTargets();
    }

    void processBlock(const float* inL, const float* inR, float* outL, float* outR, int numSamples) noexcept
    {
        if (numSamples <= 0)
            return;

        hasProcessedAnySamples_ = true;

        // Fast block-level wake check when Smart Tail Auto-Sleep is active
        if (isAsleep_ && pendingRebuildDebounce_ == 0 && !xfadeActive_)
        {
            bool blockHasSignal = false;
            for (int i = 0; i < numSamples; ++i)
            {
                const float l = inL[i];
                const float r = (inR != nullptr) ? inR[i] : l;
                if (std::abs(l) > 5.0e-7f || std::abs(r) > 5.0e-7f)
                {
                    blockHasSignal = true;
                    break;
                }
            }

            if (!blockHasSignal)
            {
                // Ultra-fast sleeping dry pass-through (~0.02% CPU!)
                for (int i = 0; i < numSamples; ++i)
                {
                    smoothDryGain_  += smoothAlpha_ * (targetDryGain_ - smoothDryGain_);
                    smoothTrimGain_ += smoothAlpha_ * (targetTrimGain_ - smoothTrimGain_);
                    const float g = smoothDryGain_ * smoothTrimGain_;
                    const float l = inL[i];
                    const float r = (inR != nullptr) ? inR[i] : l;
                    outL[i] = l * g;
                    if (outR != nullptr)
                        outR[i] = r * g;
                }
                return;
            }

            // Wake up cleanly on exact block where audio arrives!
            isAsleep_           = false;
            silentInputSamples_ = 0;
        }

        const int sleepHoldSamples = static_cast<int>(targetPreDelaySamp_) + static_cast<int>(0.15 * fs_);

        for (int i = 0; i < numSamples; ++i)
        {
            if (pendingRebuildDebounce_ > 0 && !xfadeActive_)
            {
                --pendingRebuildDebounce_;
                if (pendingRebuildDebounce_ == 0 && !targetGeom_.matches(appliedGeom_))
                {
                    auto& standby = (activeSlot_ == 0) ? slotB_ : slotA_;
                    standby.configureGeometry(targetGeom_.alloy,
                                              targetGeom_.sizeScale,
                                              targetGeom_.thicknessScale,
                                              targetGeom_.tensionScale,
                                              targetGeom_.tier);
                    standby.updateDynamicCoefficients(params_.t60Low, params_.t60High, params_.damperBrake,
                                                      params_.sizzleDrive, params_.driverX, params_.driverY,
                                                      params_.pickupLX, params_.pickupLY,
                                                      params_.pickupRX, params_.pickupRY, params_.trueStereo);
                    appliedGeom_   = targetGeom_;
                    xfadeActive_   = true;
                    xfadeProgress_ = 0.0f;
                    updateResamplerFilters();
                }
            }

            const float dryL = inL[i];
            const float dryR = (inR != nullptr) ? inR[i] : dryL;

            if (std::abs(dryL) > 5.0e-7f || std::abs(dryR) > 5.0e-7f)
                silentInputSamples_ = 0;
            else
                ++silentInputSamples_;

            smoothPreDelaySamp_ += smoothAlpha_ * (targetPreDelaySamp_ - smoothPreDelaySamp_);
            smoothDryGain_      += smoothAlpha_ * (targetDryGain_ - smoothDryGain_);
            smoothWetGain_      += smoothAlpha_ * (targetWetGain_ - smoothWetGain_);
            smoothTrimGain_     += smoothAlpha_ * (targetTrimGain_ - smoothTrimGain_);
            smoothWidth_        += smoothAlpha_ * (params_.stereoWidth - smoothWidth_);

            // 1. Pre-Delay circular line
            preDelayL_[static_cast<size_t>(preDelayWrite_)] = dryL;
            preDelayR_[static_cast<size_t>(preDelayWrite_)] = dryR;

            const int pdSize = static_cast<int>(preDelayL_.size());
            float pdRead = static_cast<float>(preDelayWrite_) - smoothPreDelaySamp_;
            while (pdRead < 0.0f)
                pdRead += static_cast<float>(pdSize);
            const int pd0 = static_cast<int>(pdRead);
            const int pd1 = (pd0 + 1 < pdSize) ? (pd0 + 1) : 0;
            const float pdFrac = pdRead - static_cast<float>(pd0);

            float excL = preDelayL_[static_cast<size_t>(pd0)] + pdFrac * (preDelayL_[static_cast<size_t>(pd1)] - preDelayL_[static_cast<size_t>(pd0)]);
            float excR = preDelayR_[static_cast<size_t>(pd0)] + pdFrac * (preDelayR_[static_cast<size_t>(pd1)] - preDelayR_[static_cast<size_t>(pd0)]);

            if (++preDelayWrite_ >= pdSize)
                preDelayWrite_ = 0;

            // 2. Exact TPT Input Mud-Cut High-Pass Filter (20..600 Hz)
            excL = inHpL_.processHighpass(excL) * lowCutDriveComp_;
            excR = inHpR_.processHighpass(excR) * lowCutDriveComp_;

            // 3. Exact TPT 2-pole Anti-Aliasing Lowpass before 2D FDTD resampler
            const float plateInL = aaIn2L_.processLowpass(aaIn1L_.processLowpass(excL));
            const float plateInR = aaIn2R_.processLowpass(aaIn1R_.processLowpass(excR));

            // 4. Fractional-rate coupling between host fs_ and fixed internal plate simSr
            float plateOutL = 0.0f;
            float plateOutR = 0.0f;
            stepPlateResampled(plateInL, plateInR, plateOutL, plateOutR);

            plateOutL = aaOut2L_.processLowpass(aaOut1L_.processLowpass(plateOutL));
            plateOutR = aaOut2R_.processLowpass(aaOut1R_.processLowpass(plateOutR));

            // 5. Zone-3/4 Dispersive Bending-Wave 8x8 FDN with Cross-Band v_plate^3 Sizzle & 2D Mirror Taps
            const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
            float airL = 0.0f, airR = 0.0f;
            airHybrid_.processSample(excL, excR, plateOutL, plateOutR, curSlot.getStrainRatio(), airL, airR);

            float wetL = plateOutL + airL;
            float wetR = plateOutR + airR;

            // 6. 22 Hz EMT Output Transformer DC-Blocking TPT High-Pass
            wetL = dcHpL_.processHighpass(wetL);
            wetR = dcHpR_.processHighpass(wetR);

            // 7. Mid/Side Stereo Width on Wet Plate Signal
            const float wetMid  = 0.5f * (wetL + wetR);
            const float wetSide = 0.5f * (wetL - wetR) * smoothWidth_;
            wetL = wetMid + wetSide;
            wetR = wetMid - wetSide;

            // 8. Equal-Power Dry/Wet Mix + Master Trim
            outL[i] = (smoothDryGain_ * dryL + smoothWetGain_ * wetL) * smoothTrimGain_;
            if (outR != nullptr)
                outR[i] = (smoothDryGain_ * dryR + smoothWetGain_ * wetR) * smoothTrimGain_;
        }

        // Engage Smart Tail Auto-Sleep once input is silent and tail has decayed below -114 dBFS
        if (!xfadeActive_ && pendingRebuildDebounce_ == 0 && silentInputSamples_ > sleepHoldSamples)
        {
            const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
            if (curSlot.getEnergyEnvelope() < 2.0e-6f && airHybrid_.getEnergyEnvelope() < 2.0e-6f)
            {
                slotA_.clearState();
                slotB_.clearState();
                airHybrid_.reset();
                plateHistL_.fill(0.0f);
                plateHistR_.fill(0.0f);
                isAsleep_ = true;
            }
        }
    }

    void captureWavefieldSnapshot(WavefieldSnapshot& snap) const noexcept
    {
        const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
        curSlot.captureSnapshot(snap, params_.t60Low, params_.damperBrake, isAsleep_);
    }

    bool isSleeping() const noexcept { return isAsleep_; }
    const TeppanyakiParameters& getParameters() const noexcept { return params_; }

private:
    struct GeometryKey
    {
        int   alloy          = 0;
        int   tier           = 1;
        float sizeScale      = 1.0f;
        float thicknessScale = 1.0f;
        float tensionScale   = 1.0f;

        bool matches(const GeometryKey& o) const noexcept
        {
            return alloy == o.alloy
                && tier == o.tier
                && std::abs(sizeScale - o.sizeScale) < 1e-4f
                && std::abs(thicknessScale - o.thicknessScale) < 1e-4f
                && std::abs(tensionScale - o.tensionScale) < 1e-4f;
        }
    };

    int resolveEffectiveTier(const TeppanyakiParameters& p) const noexcept
    {
        if (isOffline_ && p.hqBounce)
            return static_cast<int>(QualityTier::Supreme);
        return std::max(0, std::min(3, p.quality));
    }

    void snapSmoothToTargets() noexcept
    {
        smoothPreDelaySamp_ = targetPreDelaySamp_;
        smoothDryGain_      = targetDryGain_;
        smoothWetGain_      = targetWetGain_;
        smoothTrimGain_     = targetTrimGain_;
        smoothWidth_        = params_.stereoWidth;
    }

    void resetResamplerAndFilters() noexcept
    {
        resampPhase_ = 0.0;
        prevHostInL_ = curHostInL_ = 0.0f;
        prevHostInR_ = curHostInR_ = 0.0f;
        plateHistL_.fill(0.0f);
        plateHistR_.fill(0.0f);

        inHpL_.reset(); inHpR_.reset();
        dcHpL_.reset(); dcHpR_.reset();
        aaIn1L_.reset(); aaIn2L_.reset(); aaIn1R_.reset(); aaIn2R_.reset();
        aaOut1L_.reset(); aaOut2L_.reset(); aaOut1R_.reset(); aaOut2R_.reset();

        smoothAlpha_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.008 * fs_)));
        updateResamplerFilters();
        snapSmoothToTargets();
    }

    void updateResamplerFilters() noexcept
    {
        const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
        const double simSr = curSlot.getPhysics().simSr;
        simPerHostRatio_ = simSr / fs_;

        const double fAa = std::min({ 19000.0, 0.445 * fs_, 0.435 * simSr });
        aaIn1L_.setCutoff(fAa, fs_);  aaIn2L_.setCutoff(fAa, fs_);
        aaIn1R_.setCutoff(fAa, fs_);  aaIn2R_.setCutoff(fAa, fs_);
        aaOut1L_.setCutoff(fAa, fs_); aaOut2L_.setCutoff(fAa, fs_);
        aaOut1R_.setCutoff(fAa, fs_); aaOut2R_.setCutoff(fAa, fs_);

        dcHpL_.setCutoff(22.0, fs_);
        dcHpR_.setCutoff(22.0, fs_);
    }

    void updateAllDynamicCoeffs() noexcept
    {
        slotA_.updateDynamicCoefficients(params_.t60Low, params_.t60High, params_.damperBrake,
                                         params_.sizzleDrive, params_.driverX, params_.driverY,
                                         params_.pickupLX, params_.pickupLY,
                                         params_.pickupRX, params_.pickupRY, params_.trueStereo);
        if (xfadeActive_)
        {
            slotB_.updateDynamicCoefficients(params_.t60Low, params_.t60High, params_.damperBrake,
                                             params_.sizzleDrive, params_.driverX, params_.driverY,
                                             params_.pickupLX, params_.pickupLY,
                                             params_.pickupRX, params_.pickupRY, params_.trueStereo);
        }

        const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
        airHybrid_.updateParameters(params_, curSlot.getPhysics());
        updateResamplerFilters();

        const double maxPd = static_cast<double>(preDelayL_.empty() ? 1 : preDelayL_.size() - 4);
        targetPreDelaySamp_ = static_cast<float>(std::max(0.0, std::min(maxPd, static_cast<double>(params_.preDelayMs) * 0.001 * fs_)));

        const double fHp = std::max(20.0, std::min(600.0, static_cast<double>(params_.lowCutHz)));
        inHpL_.setCutoff(fHp, fs_);
        inHpR_.setCutoff(fHp, fs_);
        lowCutDriveComp_ = static_cast<float>(1.0 + 0.0018 * std::max(0.0, fHp - 85.0));

        const float mixClamped = std::max(0.0f, std::min(1.0f, params_.mix));
        const float theta = mixClamped * static_cast<float>(0.5 * M_PI);
        targetDryGain_  = std::cos(theta);
        targetWetGain_  = std::sin(theta);
        targetTrimGain_ = std::pow(10.0f, params_.trimDb / 20.0f);
    }

    static inline float cubicHermite(float ym1, float y0, float y1, float y2, float t) noexcept
    {
        const float c0 = y0;
        const float c1 = 0.5f * (y1 - ym1);
        const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
        const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
        return ((c3 * t + c2) * t + c1) * t + c0;
    }

    inline void stepSingleOrXfadePlate(float pInL, float pInR, float& pOutL, float& pOutR) noexcept
    {
        auto& primary = (activeSlot_ == 0) ? slotA_ : slotB_;
        primary.stepSample(pInL, pInR, pOutL, pOutR);

        if (xfadeActive_)
        {
            auto& secondary = (activeSlot_ == 0) ? slotB_ : slotA_;
            float secL = 0.0f, secR = 0.0f;
            secondary.stepSample(pInL, pInR, secL, secR);

            const float xfadeStep = static_cast<float>(1.0 / (0.025 * secondary.getPhysics().simSr));
            xfadeProgress_ = std::min(1.0f, xfadeProgress_ + xfadeStep);
            const float ang = xfadeProgress_ * static_cast<float>(0.5 * M_PI);
            const float gOld = std::cos(ang);
            const float gNew = std::sin(ang);

            pOutL = gOld * pOutL + gNew * secL;
            pOutR = gOld * pOutR + gNew * secR;

            if (xfadeProgress_ >= 1.0f)
            {
                activeSlot_  = 1 - activeSlot_;
                xfadeActive_ = false;
            }
        }
    }

    inline void stepPlateResampled(float hostInL, float hostInR, float& hostOutL, float& hostOutR) noexcept
    {
        prevHostInL_ = curHostInL_;
        prevHostInR_ = curHostInR_;
        curHostInL_  = hostInL;
        curHostInR_  = hostInR;

        const double startPhase = resampPhase_;
        const double endPhase   = startPhase + simPerHostRatio_;
        const int stepsToRun    = static_cast<int>(std::floor(endPhase));

        for (int s = 0; s < stepsToRun; ++s)
        {
            const double stepTime = (static_cast<double>(s + 1) - startPhase) / simPerHostRatio_;
            const float tau = static_cast<float>(std::max(0.0, std::min(1.0, stepTime)));
            const float interpInL = prevHostInL_ + tau * (curHostInL_ - prevHostInL_);
            const float interpInR = prevHostInR_ + tau * (curHostInR_ - prevHostInR_);

            float stepL = 0.0f, stepR = 0.0f;
            stepSingleOrXfadePlate(interpInL, interpInR, stepL, stepR);

            plateHistL_[0] = plateHistL_[1];
            plateHistL_[1] = plateHistL_[2];
            plateHistL_[2] = plateHistL_[3];
            plateHistL_[3] = stepL;

            plateHistR_[0] = plateHistR_[1];
            plateHistR_[1] = plateHistR_[2];
            plateHistR_[2] = plateHistR_[3];
            plateHistR_[3] = stepR;
        }

        resampPhase_ = endPhase - static_cast<double>(stepsToRun);
        const float frac = static_cast<float>(resampPhase_);
        hostOutL = cubicHermite(plateHistL_[0], plateHistL_[1], plateHistL_[2], plateHistL_[3], frac);
        hostOutR = cubicHermite(plateHistR_[0], plateHistR_[1], plateHistR_[2], plateHistR_[3], frac);
    }

    double fs_                     = 48000.0;
    bool   isOffline_              = false;
    bool   hasProcessedAnySamples_ = false;
    bool   paramsInitialized_      = false;
    bool   isAsleep_               = false;
    int    silentInputSamples_     = 0;
    TeppanyakiParameters params_{};

    KirchhoffPlateSlot  slotA_;
    KirchhoffPlateSlot  slotB_;
    DispersiveAirHybrid airHybrid_;

    int   activeSlot_             = 0;
    bool  xfadeActive_            = false;
    float xfadeProgress_          = 1.0f;
    int   pendingRebuildDebounce_ = 0;
    GeometryKey appliedGeom_{};
    GeometryKey targetGeom_{};

    double simPerHostRatio_ = 0.3333333;
    double resampPhase_     = 0.0;
    float  prevHostInL_ = 0.0f, curHostInL_ = 0.0f;
    float  prevHostInR_ = 0.0f, curHostInR_ = 0.0f;
    std::array<float, 4> plateHistL_{{ 0.0f, 0.0f, 0.0f, 0.0f }};
    std::array<float, 4> plateHistR_{{ 0.0f, 0.0f, 0.0f, 0.0f }};

    std::vector<float> preDelayL_;
    std::vector<float> preDelayR_;
    int   preDelayWrite_      = 0;
    float targetPreDelaySamp_ = 0.0f;
    float smoothPreDelaySamp_ = 0.0f;

    TptOnePole inHpL_, inHpR_;
    float      lowCutDriveComp_ = 1.0f;
    TptOnePole dcHpL_, dcHpR_;
    TptOnePole aaIn1L_, aaIn2L_, aaIn1R_, aaIn2R_;
    TptOnePole aaOut1L_, aaOut2L_, aaOut1R_, aaOut2R_;

    float smoothAlpha_    = 0.004f;
    float targetDryGain_  = 0.85f, smoothDryGain_  = 0.85f;
    float targetWetGain_  = 0.52f, smoothWetGain_  = 0.52f;
    float targetTrimGain_ = 1.00f, smoothTrimGain_ = 1.00f;
    float smoothWidth_    = 1.00f;
};

} // namespace TeppanyakiDSP
