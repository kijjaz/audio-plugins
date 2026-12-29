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

        // Up to 500 ms continuous or DAW BPM-synced Pre-Delay
        const size_t maxPreDelaySamp = static_cast<size_t>(std::ceil(0.550 * fs_)) + 16;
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

        appliedGeom_ = { params_.alloy, initTier, params_.sizeScale, params_.thicknessScale };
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
            paramsInitialized_ = false;
        }
    }

    void setParameters(const TeppanyakiParameters& p) noexcept
    {
        if (paramsInitialized_ && p.approxEquals(params_))
            return;

        if (p.freeze && !params_.freeze)
            isAsleep_ = false;

        params_ = p;
        paramsInitialized_ = true;
        const int effTier = resolveEffectiveTier(params_);

        const GeometryKey desired{
            params_.alloy,
            effTier,
            std::round(params_.sizeScale * 50.0f) / 50.0f,
            std::round(params_.thicknessScale * 50.0f) / 50.0f
        };

        if (!desired.matches(targetGeom_))
        {
            targetGeom_ = desired;
            isAsleep_   = false;
            if (!hasProcessedAnySamples_)
            {
                auto& cur = (activeSlot_ == 0) ? slotA_ : slotB_;
                cur.configureGeometry(targetGeom_.alloy, targetGeom_.sizeScale,
                                      targetGeom_.thicknessScale, params_.tensionScale, targetGeom_.tier);
                configureSlotResampler(activeSlot_, cur);
                appliedGeom_ = targetGeom_;
                pendingRebuildDebounce_ = 0;
            }
            else
            {
                pendingRebuildDebounce_ = static_cast<int>(0.014 * fs_);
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

        // Fast block-level wake check when Smart Tail Auto-Sleep is active (never sleeps during Freeze!)
        if (isAsleep_ && !params_.freeze && pendingRebuildDebounce_ == 0 && !xfadeActive_)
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
                lastDuckReductionDb_ = 0.0f;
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

            isAsleep_           = false;
            silentInputSamples_ = 0;
        }

        const int sleepHoldSamples = static_cast<int>(targetPreDelaySamp_) + static_cast<int>(0.18 * fs_);
        float blockMaxDuckDb = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            if (pendingRebuildDebounce_ > 0 && !xfadeActive_)
            {
                --pendingRebuildDebounce_;
                if (pendingRebuildDebounce_ == 0 && !targetGeom_.matches(appliedGeom_))
                {
                    const int standbyIdx = 1 - activeSlot_;
                    auto& active  = (activeSlot_ == 0) ? slotA_ : slotB_;
                    auto& standby = (activeSlot_ == 0) ? slotB_ : slotA_;
                    const bool sameAlloy = (targetGeom_.alloy == appliedGeom_.alloy);

                    standby.configureGeometry(targetGeom_.alloy,
                                              targetGeom_.sizeScale,
                                              targetGeom_.thicknessScale,
                                              params_.tensionScale,
                                              targetGeom_.tier);
                    if (sameAlloy)
                        standby.seedWavefieldFrom(active);
                    pushSlotDynamicCoeffs(standby, true);
                    configureSlotResampler(standbyIdx, standby, sameAlloy ? &resamp_[static_cast<size_t>(activeSlot_)] : nullptr);

                    appliedGeom_   = targetGeom_;
                    xfadeActive_   = true;
                    xfadeProgress_ = 0.0f;
                }
            }

            const float dryL = inL[i];
            const float dryR = (inR != nullptr) ? inR[i] : dryL;

            const float dryPeak = std::max(std::abs(dryL), std::abs(dryR));
            if (dryPeak > 5.0e-7f)
                silentInputSamples_ = 0;
            else
                ++silentInputSamples_;

            // Dry-input sidechain envelope follower for Wet Tail Auto-Ducking
            const float dAlpha = (dryPeak > duckEnv_) ? duckAtkAlpha_ : duckRelAlpha_;
            duckEnv_ += dAlpha * (dryPeak - duckEnv_);

            smoothDryGain_      += smoothAlpha_ * (targetDryGain_      - smoothDryGain_);
            smoothWetGain_      += smoothAlpha_ * (targetWetGain_      - smoothWetGain_);
            smoothTrimGain_     += smoothAlpha_ * (targetTrimGain_     - smoothTrimGain_);
            smoothWidth_        += smoothAlpha_ * (params_.stereoWidth - smoothWidth_);
            smoothTiltLow_      += smoothAlpha_ * (targetTiltLow_      - smoothTiltLow_);
            smoothTiltHigh_     += smoothAlpha_ * (targetTiltHigh_     - smoothTiltHigh_);
            smoothDuckAmt_      += smoothAlpha_ * (params_.duck        - smoothDuckAmt_);
            smoothLowCutComp_   += smoothAlpha_ * (targetLowCutComp_   - smoothLowCutComp_);
            smoothHighCutComp_  += smoothAlpha_ * (targetHighCutComp_  - smoothHighCutComp_);
            smoothBloomAmt_     += smoothAlpha_ * (targetBloomAmt_     - smoothBloomAmt_);
            smoothBloomMakeup_  += smoothAlpha_ * (targetBloomMakeup_  - smoothBloomMakeup_);

            // Sub-block log-frequency SVF cutoff smoothing (eliminates DAW block-rate zipper steps!)
            if (std::abs(targetLowCutLog_ - smoothLowCutLog_) > 1.0e-4f
                || std::abs(targetHighCutLog_ - smoothHighCutLog_) > 1.0e-4f)
            {
                smoothLowCutLog_  += smoothAlpha_ * (targetLowCutLog_  - smoothLowCutLog_);
                smoothHighCutLog_ += smoothAlpha_ * (targetHighCutLog_ - smoothHighCutLog_);
                if ((++svfSubCounter_ & 7) == 0)
                {
                    const double fHpNow = std::exp(static_cast<double>(smoothLowCutLog_));
                    const double fHcNow = std::exp(static_cast<double>(smoothHighCutLog_));
                    inHpSvfL_.setCutoff(fHpNow, fs_);
                    inHpSvfR_.setCutoff(fHpNow, fs_);
                    outLpSvfL_.setCutoff(fHcNow, fs_);
                    outLpSvfR_.setCutoff(fHcNow, fs_);
                }
            }

            // 1. Dual-Tap Crossfading Pre-Delay circular line (Zero Doppler Pitch Swoop / Zero Click!)
            preDelayL_[static_cast<size_t>(preDelayWrite_)] = dryL;
            preDelayR_[static_cast<size_t>(preDelayWrite_)] = dryR;

            const int pdSize = static_cast<int>(preDelayL_.size());
            auto readPreDelayTap = [&](float delaySamp, float& tapL, float& tapR) noexcept
            {
                float pdRead = static_cast<float>(preDelayWrite_) - delaySamp;
                while (pdRead < 0.0f)
                    pdRead += static_cast<float>(pdSize);
                int pd0 = static_cast<int>(pdRead);
                float pdFrac = pdRead - static_cast<float>(pd0);
                if (pd0 >= pdSize) { pd0 = 0; pdFrac = 0.0f; }
                const int pd1 = (pd0 + 1 < pdSize) ? (pd0 + 1) : 0;
                tapL = preDelayL_[static_cast<size_t>(pd0)] + pdFrac * (preDelayL_[static_cast<size_t>(pd1)] - preDelayL_[static_cast<size_t>(pd0)]);
                tapR = preDelayR_[static_cast<size_t>(pd0)] + pdFrac * (preDelayR_[static_cast<size_t>(pd1)] - preDelayR_[static_cast<size_t>(pd0)]);
            };

            if (!pdXfadeActive_)
            {
                const float pdDiff = std::abs(targetPreDelaySamp_ - pdTapA_);
                if (pdDiff <= maxFinePreDelaySlewSamp_)
                {
                    pdTapA_ += smoothAlpha_ * (targetPreDelaySamp_ - pdTapA_);
                }
                else
                {
                    pdTapB_        = targetPreDelaySamp_;
                    pdXfadeActive_ = true;
                    pdXfadePos_    = 0.0f;
                }
            }

            float excL = 0.0f, excR = 0.0f;
            readPreDelayTap(pdTapA_, excL, excR);
            if (pdXfadeActive_)
            {
                float tapBL = 0.0f, tapBR = 0.0f;
                readPreDelayTap(pdTapB_, tapBL, tapBR);
                pdXfadePos_ = std::min(1.0f, pdXfadePos_ + pdXfadeStep_);
                const float w = 0.5f - 0.5f * std::cos(static_cast<float>(M_PI) * pdXfadePos_);
                excL += w * (tapBL - excL);
                excR += w * (tapBR - excR);
                if (pdXfadePos_ >= 1.0f)
                {
                    pdTapA_        = pdTapB_;
                    pdXfadeActive_ = false;
                }
            }

            if (++preDelayWrite_ >= pdSize)
                preDelayWrite_ = 0;

            // 2. 12 dB/oct Zavalishin TPT Butterworth Input Mud-Cut HPF (20..800 Hz)
            excL = inHpSvfL_.processHighpass(excL) * smoothLowCutComp_;
            excR = inHpSvfR_.processHighpass(excR) * smoothLowCutComp_;

            // 3. BLOOM Transient-Softening Attack Swell Shaper (0% = Laser Whip, 100% = Velvet Swell)
            if (smoothBloomAmt_ > 0.002f)
            {
                const float excMag = std::max(std::abs(excL), std::abs(excR));
                const float fastA  = (excMag > bloomFastEnv_) ? bloomFastAtk_ : bloomFastRel_;
                const float slowA  = (excMag > bloomSlowEnv_) ? bloomSlowAtk_ : bloomEnvRel_;
                bloomFastEnv_ += fastA * (excMag - bloomFastEnv_);
                bloomSlowEnv_ += slowA * (excMag - bloomSlowEnv_);

                // Softens initial transient spikes (slow < fast) while passing sustained body at unity (slow >= fast)
                const float swellRatio = std::min(1.08f, (bloomSlowEnv_ + 1.5e-4f) / (bloomFastEnv_ + 1.5e-4f));
                const float swellGain  = (1.0f - smoothBloomAmt_) + smoothBloomAmt_ * swellRatio * smoothBloomMakeup_;
                excL *= swellGain;
                excR *= swellGain;
            }

            // 4 & 5. Per-Slot Fractional-Rate Coupling (Supports Click-Free Crossfade Even Across Quality Tiers!)
            float plateOutL = 0.0f;
            float plateOutR = 0.0f;
            stepResampledSlots(excL, excR, plateOutL, plateOutR);

            // 6. Zone-3/4 Dispersive Bending-Wave 8x8 FDN with Cross-Band v_plate^3 Sizzle & 2D Mirror Taps
            const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
            float airL = 0.0f, airR = 0.0f;
            airHybrid_.processSample(excL, excR, plateOutL, plateOutR, curSlot.getStrainRatio(), airL, airR);

            float wetL = plateOutL + airL;
            float wetR = plateOutR + airR;

            // 7. 950 Hz Zavalishin TPT Baxandall Fulcrum Tilt EQ (paired with physical Piezo Curvature Tilt)
            {
                float lpL = 0.0f, hpL = 0.0f, lpR = 0.0f, hpR = 0.0f;
                tiltSplitL_.processSplit(wetL, lpL, hpL);
                tiltSplitR_.processSplit(wetR, lpR, hpR);
                wetL = smoothTiltLow_ * lpL + smoothTiltHigh_ * hpL;
                wetR = smoothTiltLow_ * lpR + smoothTiltHigh_ * hpR;
            }

            // 8. Click-Free Crossfading EMT Preamp Electronics (Clean | 1957 V54 Tube + Haufe Iron | 1967 162 FET)
            processPreampStage(wetL, wetR);

            // 9. 12 dB/oct Zavalishin TPT Butterworth Return High-Cut LPF (1.5..20 kHz) + 22 Hz DC Block
            wetL = outLpSvfL_.processLowpass(wetL) * smoothHighCutComp_;
            wetR = outLpSvfR_.processLowpass(wetR) * smoothHighCutComp_;
            wetL = dcHpL_.processHighpass(wetL);
            wetR = dcHpR_.processHighpass(wetR);

            // 10. Input-Sidechain Wet Tail Auto-Ducker (ducks under loud dry peaks, blooms between phrases)
            float duckGain = 1.0f;
            if (smoothDuckAmt_ > 1e-4f)
            {
                const float rawAtten = 1.0f / (1.0f + 4.4f * smoothDuckAmt_ * duckEnv_);
                if (rawAtten < 0.995f)
                    blockMaxDuckDb = std::max(blockMaxDuckDb, -20.0f * std::log10(rawAtten));
                duckGain = std::max(0.18f, std::min(1.45f, rawAtten * (1.0f + 0.80f * smoothDuckAmt_)));
            }
            wetL *= duckGain;
            wetR *= duckGain;

            // 11. Mid/Side Stereo Width on Wet Plate Signal
            const float wetMid  = 0.5f * (wetL + wetR);
            const float wetSide = 0.5f * (wetL - wetR) * smoothWidth_;
            wetL = wetMid + wetSide;
            wetR = wetMid - wetSide;

            // 12. Equal-Power Dry/Wet Mix + Master Trim
            outL[i] = (smoothDryGain_ * dryL + smoothWetGain_ * wetL) * smoothTrimGain_;
            if (outR != nullptr)
                outR[i] = (smoothDryGain_ * dryR + smoothWetGain_ * wetR) * smoothTrimGain_;
        }

        lastDuckReductionDb_ = (blockMaxDuckDb > lastDuckReductionDb_)
                             ? blockMaxDuckDb
                             : (0.82f * lastDuckReductionDb_ + 0.18f * blockMaxDuckDb);

        // Engage Smart Tail Auto-Sleep once input is silent, Freeze is OFF, and tail < -114 dBFS
        if (!params_.freeze && !xfadeActive_ && pendingRebuildDebounce_ == 0 && silentInputSamples_ > sleepHoldSamples)
        {
            const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
            if (curSlot.getEnergyEnvelope() < 2.0e-6f && airHybrid_.getEnergyEnvelope() < 2.0e-6f)
            {
                slotA_.clearState();
                slotB_.clearState();
                airHybrid_.reset();
                resamp_[0].clearHistory();
                resamp_[1].clearHistory();
                isAsleep_ = true;
            }
        }
    }

    void captureWavefieldSnapshot(WavefieldSnapshot& snap) const noexcept
    {
        const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
        curSlot.captureSnapshot(snap, params_.decayTime, params_.damperBrake,
                                params_.freeze, lastDuckReductionDb_, isAsleep_);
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

        bool matches(const GeometryKey& o) const noexcept
        {
            return alloy == o.alloy
                && tier == o.tier
                && std::abs(sizeScale - o.sizeScale) < 1e-4f
                && std::abs(thicknessScale - o.thicknessScale) < 1e-4f;
        }
    };

    struct SlotResampler
    {
        double simPerHostRatio = 0.3333333;
        double phase           = 0.0;
        float  prevInL = 0.0f, curInL = 0.0f;
        float  prevInR = 0.0f, curInR = 0.0f;
        std::array<float, 4> histL{{ 0.0f, 0.0f, 0.0f, 0.0f }};
        std::array<float, 4> histR{{ 0.0f, 0.0f, 0.0f, 0.0f }};
        TptOnePole aaIn1L, aaIn2L, aaIn1R, aaIn2R;
        TptOnePole aaOut1L, aaOut2L, aaOut1R, aaOut2R;

        void reset() noexcept
        {
            phase = 0.0;
            prevInL = curInL = 0.0f;
            prevInR = curInR = 0.0f;
            clearHistory();
            aaIn1L.reset();  aaIn2L.reset();  aaIn1R.reset();  aaIn2R.reset();
            aaOut1L.reset(); aaOut2L.reset(); aaOut1R.reset(); aaOut2R.reset();
        }

        void clearHistory() noexcept
        {
            histL.fill(0.0f);
            histR.fill(0.0f);
        }
    };

    int resolveEffectiveTier(const TeppanyakiParameters& p) const noexcept
    {
        if (isOffline_ && p.hqBounce)
            return static_cast<int>(QualityTier::Supreme);
        return std::max(0, std::min(3, p.quality));
    }

    void pushSlotDynamicCoeffs(KirchhoffPlateSlot& slot, bool snapImmediate = false) noexcept
    {
        slot.updateDynamicCoefficients(params_.tensionScale,
                                       params_.decayTime, params_.bassMult, params_.highDamp,
                                       params_.damperBrake, params_.freeze,
                                       params_.sizzleDrive, params_.toneTiltDb, params_.bloom,
                                       params_.driverX, params_.driverY,
                                       params_.pickupLX, params_.pickupLY,
                                       params_.pickupRX, params_.pickupRY, params_.trueStereo,
                                       snapImmediate);
    }

    inline void processPreampStage(float& wetL, float& wetR) noexcept
    {
        wClean_ += preampAlpha_ * (targetWClean_ - wClean_);
        wV54_   += preampAlpha_ * (targetWV54_   - wV54_);
        w162_   += preampAlpha_ * (targetW162_   - w162_);
        const float wSum = std::max(1.0e-6f, wClean_ + wV54_ + w162_);
        const float wc   = wClean_ / wSum;
        const float wv   = wV54_   / wSum;
        const float wf   = w162_   / wSum;

        const float rawL = wetL;
        const float rawR = wetR;
        float accL = wc * rawL;
        float accR = wc * rawR;

        if (wv > 1.0e-4f)
        {
            // 1957 EMT V54 EF804S/ECC81 Asymmetric Vacuum Triode + Haufe Iron Output Transformer
            constexpr float kBias = 0.15f;
            const float biasOffset = fastTanhScalar(kBias);
            float vL = (fastTanhScalar(1.38f * rawL + kBias) - biasOffset) * 0.745f;
            float vR = (fastTanhScalar(1.38f * rawR + kBias) - biasOffset) * 0.745f;

            const float bassL = v54LowL_.processLowpass(vL);
            const float bassR = v54LowR_.processLowpass(vR);
            vL = v54HiL_.processLowpass(vL + 0.135f * bassL) * 1.010f;
            vR = v54HiR_.processLowpass(vR + 0.135f * bassR) * 1.010f;
            accL += wv * vL;
            accR += wv * vR;
        }

        if (wf > 1.0e-4f)
        {
            // 1967 EMT 162 Class-A Solid-State JFET/BJT Card: fast transient knee + 2.8 kHz presence focus
            float fL = fastTanhScalar(1.45f * rawL) * 0.708f;
            float fR = fastTanhScalar(1.45f * rawR) * 0.708f;

            const float presL = fet162HpL_.processHighpass(fL);
            const float presR = fet162HpR_.processHighpass(fR);
            fL = (fL + 0.145f * presL) * 1.016f;
            fR = (fR + 0.145f * presR) * 1.016f;
            accL += wf * fL;
            accR += wf * fR;
        }

        wetL = accL;
        wetR = accR;
    }

    void snapSmoothToTargets() noexcept
    {
        pdTapA_            = targetPreDelaySamp_;
        pdTapB_            = targetPreDelaySamp_;
        pdXfadeActive_     = false;
        pdXfadePos_        = 1.0f;
        smoothDryGain_     = targetDryGain_;
        smoothWetGain_     = targetWetGain_;
        smoothTrimGain_    = targetTrimGain_;
        smoothWidth_       = params_.stereoWidth;
        smoothTiltLow_     = targetTiltLow_;
        smoothTiltHigh_    = targetTiltHigh_;
        smoothDuckAmt_     = params_.duck;
        smoothLowCutLog_   = targetLowCutLog_;
        smoothHighCutLog_  = targetHighCutLog_;
        smoothLowCutComp_  = targetLowCutComp_;
        smoothHighCutComp_ = targetHighCutComp_;
        smoothBloomAmt_    = targetBloomAmt_;
        smoothBloomMakeup_ = targetBloomMakeup_;
        wClean_            = targetWClean_;
        wV54_              = targetWV54_;
        w162_              = targetW162_;

        const double fHp = std::exp(static_cast<double>(smoothLowCutLog_));
        const double fHc = std::exp(static_cast<double>(smoothHighCutLog_));
        inHpSvfL_.setCutoff(fHp, fs_);
        inHpSvfR_.setCutoff(fHp, fs_);
        outLpSvfL_.setCutoff(fHc, fs_);
        outLpSvfR_.setCutoff(fHc, fs_);
    }

    void resetResamplerAndFilters() noexcept
    {
        resamp_[0].reset();
        resamp_[1].reset();

        inHpSvfL_.reset();   inHpSvfR_.reset();
        outLpSvfL_.reset();  outLpSvfR_.reset();
        tiltSplitL_.reset(); tiltSplitR_.reset();
        v54LowL_.reset();    v54LowR_.reset();
        v54HiL_.reset();     v54HiR_.reset();
        fet162HpL_.reset();  fet162HpR_.reset();
        dcHpL_.reset();      dcHpR_.reset();

        duckEnv_             = 0.0f;
        lastDuckReductionDb_ = 0.0f;
        bloomFastEnv_        = 0.0f;
        bloomSlowEnv_        = 0.0f;
        svfSubCounter_       = 0;

        smoothAlpha_   = static_cast<float>(1.0 - std::exp(-1.0 / (0.008 * fs_)));
        preampAlpha_   = static_cast<float>(1.0 - std::exp(-1.0 / (0.006 * fs_)));
        pdXfadeStep_   = static_cast<float>(1.0 / std::max(16.0, 0.018 * fs_));
        slotXfadeStep_ = static_cast<float>(1.0 / std::max(32.0, 0.045 * fs_));
        maxFinePreDelaySlewSamp_ = static_cast<float>(0.0018 * fs_);

        duckAtkAlpha_  = static_cast<float>(1.0 - std::exp(-1.0 / (0.005 * fs_)));
        duckRelAlpha_  = static_cast<float>(1.0 - std::exp(-1.0 / (0.210 * fs_)));
        bloomFastAtk_  = static_cast<float>(1.0 - std::exp(-1.0 / (0.0022 * fs_)));
        bloomFastRel_  = static_cast<float>(1.0 - std::exp(-1.0 / (0.0180 * fs_)));
        bloomEnvRel_   = static_cast<float>(1.0 - std::exp(-1.0 / (0.1450 * fs_)));

        tiltSplitL_.setCutoff(950.0, fs_);
        tiltSplitR_.setCutoff(950.0, fs_);

        v54LowL_.setCutoff(78.0, fs_);
        v54LowR_.setCutoff(78.0, fs_);
        v54HiL_.setCutoff(std::min(0.45 * fs_, 14800.0), fs_);
        v54HiR_.setCutoff(std::min(0.45 * fs_, 14800.0), fs_);
        fet162HpL_.setCutoff(2800.0, fs_);
        fet162HpR_.setCutoff(2800.0, fs_);
        dcHpL_.setCutoff(22.0, fs_);
        dcHpR_.setCutoff(22.0, fs_);

        configureSlotResampler(0, slotA_);
        configureSlotResampler(1, slotB_);
        snapSmoothToTargets();
    }

    void configureSlotResampler(int slotIdx, const KirchhoffPlateSlot& slot, const SlotResampler* seedFrom = nullptr) noexcept
    {
        auto& rs = resamp_[static_cast<size_t>(slotIdx)];
        if (seedFrom != nullptr)
        {
            rs = *seedFrom;
        }
        else
        {
            rs.reset();
        }
        const double simSr = slot.getPhysics().simSr;
        rs.simPerHostRatio = simSr / fs_;

        const double fAa = std::min({ 19000.0, 0.445 * fs_, 0.435 * simSr });
        rs.aaIn1L.setCutoff(fAa, fs_);   rs.aaIn2L.setCutoff(fAa, fs_);
        rs.aaIn1R.setCutoff(fAa, fs_);   rs.aaIn2R.setCutoff(fAa, fs_);
        rs.aaOut1L.setCutoff(fAa, fs_);  rs.aaOut2L.setCutoff(fAa, fs_);
        rs.aaOut1R.setCutoff(fAa, fs_);  rs.aaOut2R.setCutoff(fAa, fs_);
    }

    void updateAllDynamicCoeffs() noexcept
    {
        pushSlotDynamicCoeffs(slotA_, !hasProcessedAnySamples_);
        if (xfadeActive_ || activeSlot_ == 1)
            pushSlotDynamicCoeffs(slotB_, !hasProcessedAnySamples_);

        const auto& curSlot = (activeSlot_ == 0) ? slotA_ : slotB_;
        airHybrid_.updateParameters(params_, curSlot.getPhysics());

        const double maxPd = static_cast<double>(preDelayL_.empty() ? 1 : preDelayL_.size() - 4);
        const double effPdMs = static_cast<double>(params_.resolveEffectivePreDelayMs());
        targetPreDelaySamp_ = static_cast<float>(std::max(0.0, std::min(maxPd, effPdMs * 0.001 * fs_)));

        // 12 dB/oct TPT SVF Input Low Cut (20..800 Hz) + analytical 2-pole Butterworth pink-spectrum makeup
        const double fHp = std::max(20.0, std::min(800.0, static_cast<double>(params_.lowCutHz)));
        targetLowCutLog_  = static_cast<float>(std::log(fHp));
        targetLowCutComp_ = static_cast<float>(1.0 + 0.0038 * std::max(0.0, fHp - 65.0));

        // 12 dB/oct TPT SVF Return High Cut (1.5..20 kHz) + dark-plate midrange energy balance
        const double fHc = std::max(1500.0, std::min(20000.0, static_cast<double>(params_.highCutHz)));
        targetHighCutLog_  = static_cast<float>(std::log(fHc));
        targetHighCutComp_ = static_cast<float>(1.0 + 0.24 * std::max(0.0, (13500.0 - fHc) / 11000.0));

        // 950 Hz TPT Baxandall Tilt with K-weighted spectral energy normalization
        const double tiltDb = std::max(-6.0, std::min(6.0, static_cast<double>(params_.toneTiltDb)));
        const double rawLow  = std::pow(10.0, -0.55 * tiltDb / 20.0);
        const double rawHigh = std::pow(10.0, +0.55 * tiltDb / 20.0);
        const double tiltNorm = 1.0 / std::sqrt(0.64 * rawLow * rawLow + 0.36 * rawHigh * rawHigh);
        targetTiltLow_  = static_cast<float>(rawLow * tiltNorm);
        targetTiltHigh_ = static_cast<float>(rawHigh * tiltNorm);

        // Preamp crossfade targets (Clean | V54 Tube | 162 FET)
        targetWClean_ = (params_.preampModel == static_cast<int>(PreampModel::Clean))   ? 1.0f : 0.0f;
        targetWV54_   = (params_.preampModel == static_cast<int>(PreampModel::V54Tube)) ? 1.0f : 0.0f;
        targetW162_   = (params_.preampModel == static_cast<int>(PreampModel::Fet162))  ? 1.0f : 0.0f;

        // Bloom swell attack constant (2 ms .. 56 ms) with transient-shave RMS restoration
        targetBloomAmt_    = std::max(0.0f, std::min(1.0f, params_.bloom));
        const double tauSwell = 0.002 + 0.054 * static_cast<double>(targetBloomAmt_);
        bloomSlowAtk_      = static_cast<float>(1.0 - std::exp(-1.0 / (tauSwell * fs_)));
        targetBloomMakeup_ = 1.0f + 0.48f * targetBloomAmt_;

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

    inline void stepSingleSlotResampled(KirchhoffPlateSlot& slot,
                                        SlotResampler& rs,
                                        float rawExcL,
                                        float rawExcR,
                                        float& hostOutL,
                                        float& hostOutR) noexcept
    {
        const float hostInL = rs.aaIn2L.processLowpass(rs.aaIn1L.processLowpass(rawExcL));
        const float hostInR = rs.aaIn2R.processLowpass(rs.aaIn1R.processLowpass(rawExcR));

        rs.prevInL = rs.curInL;
        rs.prevInR = rs.curInR;
        rs.curInL  = hostInL;
        rs.curInR  = hostInR;

        const double startPhase = rs.phase;
        const double endPhase   = startPhase + rs.simPerHostRatio;
        const int stepsToRun    = static_cast<int>(std::floor(endPhase));

        for (int s = 0; s < stepsToRun; ++s)
        {
            const double stepTime = (static_cast<double>(s + 1) - startPhase) / rs.simPerHostRatio;
            const float tau = static_cast<float>(std::max(0.0, std::min(1.0, stepTime)));
            const float interpInL = rs.prevInL + tau * (rs.curInL - rs.prevInL);
            const float interpInR = rs.prevInR + tau * (rs.curInR - rs.prevInR);

            float stepL = 0.0f, stepR = 0.0f;
            slot.stepSample(interpInL, interpInR, stepL, stepR);

            rs.histL[0] = rs.histL[1];
            rs.histL[1] = rs.histL[2];
            rs.histL[2] = rs.histL[3];
            rs.histL[3] = stepL;

            rs.histR[0] = rs.histR[1];
            rs.histR[1] = rs.histR[2];
            rs.histR[2] = rs.histR[3];
            rs.histR[3] = stepR;
        }

        rs.phase = endPhase - static_cast<double>(stepsToRun);
        const float frac = static_cast<float>(rs.phase);
        const float rawL = cubicHermite(rs.histL[0], rs.histL[1], rs.histL[2], rs.histL[3], frac);
        const float rawR = cubicHermite(rs.histR[0], rs.histR[1], rs.histR[2], rs.histR[3], frac);
        hostOutL = rs.aaOut2L.processLowpass(rs.aaOut1L.processLowpass(rawL));
        hostOutR = rs.aaOut2R.processLowpass(rs.aaOut1R.processLowpass(rawR));
    }

    inline void stepResampledSlots(float rawExcL, float rawExcR, float& outL, float& outR) noexcept
    {
        auto& primary   = (activeSlot_ == 0) ? slotA_ : slotB_;
        auto& primaryRs = resamp_[static_cast<size_t>(activeSlot_)];
        stepSingleSlotResampled(primary, primaryRs, rawExcL, rawExcR, outL, outR);

        if (xfadeActive_)
        {
            const int secIdx = 1 - activeSlot_;
            auto& secondary   = (activeSlot_ == 0) ? slotB_ : slotA_;
            auto& secondaryRs = resamp_[static_cast<size_t>(secIdx)];
            float secL = 0.0f, secR = 0.0f;
            stepSingleSlotResampled(secondary, secondaryRs, rawExcL, rawExcR, secL, secR);

            xfadeProgress_ = std::min(1.0f, xfadeProgress_ + slotXfadeStep_);
            const float ang  = xfadeProgress_ * static_cast<float>(0.5 * M_PI);
            const float gOld = std::cos(ang);
            const float gNew = std::sin(ang);

            outL = gOld * outL + gNew * secL;
            outR = gOld * outR + gNew * secR;

            if (xfadeProgress_ >= 1.0f)
            {
                activeSlot_  = secIdx;
                xfadeActive_ = false;
                airHybrid_.updateParameters(params_, secondary.getPhysics());
            }
        }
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
    std::array<SlotResampler, 2> resamp_{};
    DispersiveAirHybrid airHybrid_;

    int   activeSlot_             = 0;
    bool  xfadeActive_            = false;
    float xfadeProgress_          = 1.0f;
    float slotXfadeStep_          = 0.0005f;
    int   pendingRebuildDebounce_ = 0;
    GeometryKey appliedGeom_{};
    GeometryKey targetGeom_{};

    std::vector<float> preDelayL_;
    std::vector<float> preDelayR_;
    int   preDelayWrite_            = 0;
    float targetPreDelaySamp_       = 0.0f;
    float pdTapA_                   = 0.0f;
    float pdTapB_                   = 0.0f;
    bool  pdXfadeActive_            = false;
    float pdXfadePos_               = 1.0f;
    float pdXfadeStep_              = 0.001f;
    float maxFinePreDelaySlewSamp_  = 86.0f;

    TptSvf     inHpSvfL_, inHpSvfR_;
    TptSvf     outLpSvfL_, outLpSvfR_;
    TptOnePole tiltSplitL_, tiltSplitR_;
    TptOnePole v54LowL_, v54LowR_;
    TptOnePole v54HiL_,  v54HiR_;
    TptOnePole fet162HpL_, fet162HpR_;
    TptOnePole dcHpL_,   dcHpR_;

    int   svfSubCounter_     = 0;
    float targetLowCutLog_   = 4.70f, smoothLowCutLog_   = 4.70f;
    float targetHighCutLog_  = 9.60f, smoothHighCutLog_  = 9.60f;
    float targetLowCutComp_  = 1.0f,  smoothLowCutComp_  = 1.0f;
    float targetHighCutComp_ = 1.0f,  smoothHighCutComp_ = 1.0f;
    float targetTiltLow_     = 1.0f,  smoothTiltLow_     = 1.0f;
    float targetTiltHigh_    = 1.0f,  smoothTiltHigh_    = 1.0f;

    float preampAlpha_  = 0.005f;
    float targetWClean_ = 0.0f, wClean_ = 0.0f;
    float targetWV54_   = 1.0f, wV54_   = 1.0f;
    float targetW162_   = 0.0f, w162_   = 0.0f;

    float targetBloomAmt_    = 0.12f, smoothBloomAmt_    = 0.12f;
    float targetBloomMakeup_ = 1.02f, smoothBloomMakeup_ = 1.02f;
    float bloomFastEnv_      = 0.0f;
    float bloomSlowEnv_      = 0.0f;
    float bloomFastAtk_      = 0.01f;
    float bloomFastRel_      = 0.002f;
    float bloomSlowAtk_      = 0.001f;
    float bloomEnvRel_       = 0.0005f;

    float duckEnv_             = 0.0f;
    float duckAtkAlpha_        = 0.004f;
    float duckRelAlpha_        = 0.0001f;
    float smoothDuckAmt_       = 0.0f;
    float lastDuckReductionDb_ = 0.0f;

    float smoothAlpha_    = 0.004f;
    float targetDryGain_  = 0.85f, smoothDryGain_  = 0.85f;
    float targetWetGain_  = 0.52f, smoothWetGain_  = 0.52f;
    float targetTrimGain_ = 1.00f, smoothTrimGain_ = 1.00f;
    float smoothWidth_    = 1.00f;
};

} // namespace TeppanyakiDSP
