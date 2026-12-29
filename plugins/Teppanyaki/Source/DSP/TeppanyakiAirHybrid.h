#pragma once

#include "TeppanyakiParams.h"
#include "TeppanyakiFDTD.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace TeppanyakiDSP
{

/**
 * Zone-3 & Zone-4 Physical Dispersive Bending-Wave Network (8x8 Householder FDN).
 *
 * Upgraded in v0.0.3 with:
 *  - Dynamic porous-pad FDN shelf frequency (2.2 kHz .. 11.5 kHz) steered by HIGH DAMP.
 *  - Lossless Cryogenic FREEZE orthogonal Householder circulation with FPUT/RMS safety regulation.
 *  - BLOOM early ballistic mirror-whip <-> diffused allpass/FDN balance.
 *  - Slow quadrature thermal chorus modulation preventing static modal nodes on sustained synths.
 */
class DispersiveAirHybrid
{
public:
    static constexpr size_t kNumChirpStages = 6;
    static constexpr size_t kNumFdnLines    = 8;
    static constexpr size_t kNumWhipTaps    = 5;

    void prepare(double hostSampleRate)
    {
        fs_ = std::max(22050.0, hostSampleRate);

        const int maxWhipSamples = static_cast<int>(std::ceil(0.035 * fs_)) + 16;
        const int maxApSamples   = static_cast<int>(std::ceil(0.016 * fs_)) + 16;
        const int maxFdnSamples  = static_cast<int>(std::ceil(0.110 * fs_)) + 32;

        whipBufL_.assign(static_cast<size_t>(maxWhipSamples), 0.0f);
        whipBufR_.assign(static_cast<size_t>(maxWhipSamples), 0.0f);

        for (auto& ap : chirpL_) ap.assign(static_cast<size_t>(maxApSamples), 0.0f);
        for (auto& ap : chirpR_) ap.assign(static_cast<size_t>(maxApSamples), 0.0f);
        for (auto& dl : fdnBuf_) dl.assign(static_cast<size_t>(maxFdnSamples), 0.0f);

        brakeAlpha_  = static_cast<float>(1.0 - std::exp(-1.0 / (0.018 * fs_)));
        freezeAlpha_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.022 * fs_)));
        smoothAlpha_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.010 * fs_)));
        modInc1_     = static_cast<float>(2.0 * M_PI * 0.31 / fs_);
        modInc2_     = static_cast<float>(2.0 * M_PI * 0.43 / fs_);
        reset();
    }

    void reset() noexcept
    {
        std::fill(whipBufL_.begin(), whipBufL_.end(), 0.0f);
        std::fill(whipBufR_.begin(), whipBufR_.end(), 0.0f);
        whipWritePos_ = 0;

        for (auto& ap : chirpL_) std::fill(ap.begin(), ap.end(), 0.0f);
        for (auto& ap : chirpR_) std::fill(ap.begin(), ap.end(), 0.0f);
        for (auto& dl : fdnBuf_) std::fill(dl.begin(), dl.end(), 0.0f);

        chirpPos_.fill(0);
        fdnWritePos_.fill(0);
        for (auto& lp : fdnLp_) lp.reset();

        hp1L_.reset(); hp2L_.reset();
        hp1R_.reset(); hp2R_.reset();
        upHpL_.reset(); upHpR_.reset();
        ceil1L_.reset(); ceil2L_.reset();
        ceil1R_.reset(); ceil2R_.reset();
        brakeEnv_      = 0.0f;
        freezeEnv_     = 0.0f;
        energyEnv_     = 0.0f;
        modPhase1_     = 0.0f;
        modPhase2_     = 1.57f;
        hasProcessed_  = false;
    }

    void updateParameters(const TeppanyakiParameters& params,
                          const KirchhoffPlateSlot::DerivedPhysics& phys) noexcept
    {
        const auto& mat = getAlloySpecs()[static_cast<size_t>(std::max(0, std::min(3, params.alloy)))];

        const double fCross = std::max(2600.0, std::min(16800.0, 0.82 * phys.gridMaxFreq));
        hp1L_.setCutoff(fCross, fs_);
        hp2L_.setCutoff(fCross, fs_);
        hp1R_.setCutoff(fCross, fs_);
        hp2R_.setCutoff(fCross, fs_);

        upHpL_.setCutoff(std::min(14000.0, 0.90 * fCross), fs_);
        upHpR_.setCutoff(std::min(14000.0, 0.90 * fCross), fs_);

        const double fCeil = std::min(18500.0, 0.44 * fs_);
        ceil1L_.setCutoff(fCeil, fs_);
        ceil2L_.setCutoff(fCeil, fs_);
        ceil1R_.setCutoff(fCeil, fs_);
        ceil2R_.setCutoff(fCeil, fs_);

        // 1. Exact 2D Geometric Direct + 4 Hinged-Edge Mirror Early-Whip Taps
        const double vgWhip = std::max(45.0, 2.0 * std::sqrt(phys.kappa * 2.0 * M_PI * 7000.0));
        const double lx = phys.lx;
        const double ly = phys.ly;
        const double dx = params.driverX * lx;
        const double dy = params.driverY * ly;
        const double plx = params.pickupLX * lx, ply = params.pickupLY * ly;
        const double prx = params.pickupRX * lx, pry = params.pickupRY * ly;

        const std::array<std::pair<double, double>, kNumWhipTaps> imgCoords = {{
            {  dx,            dy },
            { -dx,            dy },
            {  2.0 * lx - dx, dy },
            {  dx,           -dy },
            {  dx,            2.0 * ly - dy }
        }};

        const double maxWhip = std::max(4.0, static_cast<double>(whipBufL_.size()) - 4.0);
        for (size_t m = 0; m < kNumWhipTaps; ++m)
        {
            const double distL = std::hypot(plx - imgCoords[m].first, ply - imgCoords[m].second);
            const double distR = std::hypot(prx - imgCoords[m].first, pry - imgCoords[m].second);
            targetWhipDelayL_[m] = static_cast<float>(std::max(1.0, std::min(maxWhip, (distL / vgWhip) * fs_)));
            targetWhipDelayR_[m] = static_cast<float>(std::max(1.0, std::min(maxWhip, (distR / vgWhip) * fs_)));
        }

        // 2. 6-Stage Dispersive Bending-Wave Allpass Chirp + 8x8 Co-Prime Householder FDN
        const double sScale = std::max(0.5, std::min(1.5, static_cast<double>(params.sizeScale)));
        const double hScale = std::max(0.5, std::min(2.0, static_cast<double>(params.thicknessScale)));
        const double sizeDispScale = sScale / std::sqrt(hScale);

        static constexpr std::array<double, kNumChirpStages> kBaseApMs = {{
            0.79, 1.27, 1.93, 2.81, 3.97, 5.41
        }};
        static constexpr std::array<double, kNumFdnLines> kBaseFdnMs = {{
            13.7, 17.3, 21.1, 25.7, 31.3, 37.9, 44.3, 52.1
        }};

        for (size_t i = 0; i < kNumChirpStages; ++i)
        {
            const double maxAp = std::max(6.0, static_cast<double>(chirpL_[i].size()) - 4.0);
            targetChirpDelay_[i] = static_cast<float>(std::max(4.0, std::min(maxAp, std::round(kBaseApMs[i] * 0.001 * sizeDispScale * fs_))));
        }

        // Dynamic porous felt shelf frequency: 11.5 kHz (open bright) -> 2.3 kHz (heavy dark felt)
        const double dHi = std::max(0.0, std::min(1.0, static_cast<double>(params.highDamp)));
        const double fPorousShelf = std::max(20.0, std::min(0.475 * fs_, 11500.0 * std::pow(2300.0 / 11500.0, dHi)));
        const double gShelf = std::tan(M_PI * fPorousShelf / fs_);
        targetFdnLpG_ = static_cast<float>(gShelf / (1.0 + gShelf));

        for (size_t i = 0; i < kNumFdnLines; ++i)
        {
            const double maxFdn = static_cast<double>(fdnBuf_[i].size()) - 12.0;
            targetFdnDelay_[i] = static_cast<float>(std::max(16.0, std::min(maxFdn, kBaseFdnMs[i] * 0.001 * sizeDispScale * fs_)));
        }

        // 3. Exact Continuous PDE Decay-Slope Matching Across Seam & Air Band
        const double ln10_3 = 3.0 * std::log(10.0);
        const double gammaSeam = phys.sigma0 + phys.sigma1 * (2.0 * M_PI * fCross / phys.kappa);
        const double gammaAir  = phys.sigma0 + phys.sigma1 * (2.0 * M_PI * 11500.0 / phys.kappa);

        baseT60Seam_  = std::max(0.08, ln10_3 / std::max(0.05, gammaSeam));
        baseT60Air_   = std::max(0.07, std::min(baseT60Seam_, ln10_3 / std::max(0.05, gammaAir)));
        brakeTarget_  = params.damperBrake ? 1.0f : 0.0f;
        freezeTarget_ = (params.freeze && !params.damperBrake) ? 1.0f : 0.0f;
        refreshLoopGains();

        const float tierCoverageComp = (phys.gridMaxFreq >= 18000.0) ? 0.14f
                                     : (phys.gridMaxFreq >= 8500.0)  ? 0.56f
                                     : (phys.gridMaxFreq >= 4500.0)  ? 0.88f
                                                                     : 1.04f;

        // Exact finite-phrase Parseval air energy integral matching 2D FDTD plate
        const double meanAirT60  = 0.5 * (baseT60Seam_ + baseT60Air_);
        const double airPercep   = 2.30 * (1.0 - std::exp(-meanAirT60 / 2.30));
        const double decayComp   = std::pow(0.82 / std::max(0.12, airPercep), 0.48);

        const float blm = std::max(0.0f, std::min(1.0f, params.bloom));
        targetDirectWhip_   = 1.0f - 0.72f * blm;
        targetEarlyTapGain_ = 0.28f * (1.0f - 0.82f * blm);
        targetFdnFeed_      = 0.92f + 0.18f * blm;
        modDepthSamples_    = static_cast<float>((0.00009 + 0.00024 * blm) * fs_);

        targetOutGain_ = static_cast<float>(0.33 * decayComp)
                       * (0.42f + 1.08f * params.airShimmer)
                       * mat.airBlendGain
                       * tierCoverageComp;

        targetSizzleSplash_  = 0.34f * params.sizzleDrive;
        targetCrossBandGain_ = 0.52f * params.sizzleDrive;

        if (!hasProcessed_)
            snapSmoothedTargets();
    }

    inline void processSample(float inL,
                              float inR,
                              float plateVelL,
                              float plateVelR,
                              float liveStrainRatio,
                              float& airOutL,
                              float& airOutR) noexcept
    {
        hasProcessed_ = true;
        bool dirtyLoops = false;
        if (std::abs(brakeTarget_ - brakeEnv_) > 1e-5f)
        {
            brakeEnv_ += brakeAlpha_ * (brakeTarget_ - brakeEnv_);
            dirtyLoops = true;
        }
        if (std::abs(freezeTarget_ - freezeEnv_) > 1e-5f)
        {
            freezeEnv_ += freezeAlpha_ * (freezeTarget_ - freezeEnv_);
            dirtyLoops = true;
        }
        if (dirtyLoops)
            refreshLoopGains();

        // Per-sample smoothing of gains, porous shelf cutoff, early-whip taps, chirp delays & FDN delays
        outGain_             += smoothAlpha_ * (targetOutGain_       - outGain_);
        directWhipScale_     += smoothAlpha_ * (targetDirectWhip_    - directWhipScale_);
        earlyTapOutGain_     += smoothAlpha_ * (targetEarlyTapGain_  - earlyTapOutGain_);
        fdnFeedScale_        += smoothAlpha_ * (targetFdnFeed_       - fdnFeedScale_);
        sizzleInputSplash_   += smoothAlpha_ * (targetSizzleSplash_  - sizzleInputSplash_);
        crossBandUpConvGain_ += smoothAlpha_ * (targetCrossBandGain_ - crossBandUpConvGain_);
        smoothFdnLpG_        += smoothAlpha_ * (targetFdnLpG_        - smoothFdnLpG_);

        for (size_t i = 0; i < kNumFdnLines; ++i)
        {
            fdnBaseDelay_[i] += smoothAlpha_ * (targetFdnDelay_[i] - fdnBaseDelay_[i]);
            fdnGainSeam_[i]  += smoothAlpha_ * (targetFdnGainSeam_[i] - fdnGainSeam_[i]);
            fdnGainAir_[i]   += smoothAlpha_ * (targetFdnGainAir_[i]  - fdnGainAir_[i]);
            fdnLp_[i].G       = smoothFdnLpG_;
        }

        modPhase1_ += modInc1_;
        modPhase2_ += modInc2_;
        if (modPhase1_ > static_cast<float>(2.0 * M_PI)) modPhase1_ -= static_cast<float>(2.0 * M_PI);
        if (modPhase2_ > static_cast<float>(2.0 * M_PI)) modPhase2_ -= static_cast<float>(2.0 * M_PI);
        const float modSin = std::sin(modPhase1_);
        const float modCos = std::cos(modPhase2_);
        const float curModDepth = modDepthSamples_ + static_cast<float>(0.00022 * fs_) * freezeEnv_;

        const float inputGate = std::max(0.0f, 1.0f - freezeEnv_);

        float excL = inL * inputGate;
        float excR = inR * inputGate;
        if (sizzleInputSplash_ > 1e-4f && inputGate > 1e-4f)
        {
            const float splash = sizzleInputSplash_ * (0.25f + 1.65f * liveStrainRatio);
            excL += splash * (fastTanhScalar(2.3f * excL) - excL);
            excR += splash * (fastTanhScalar(2.3f * excR) - excR);
        }

        float hfL = hp2L_.processHighpass(hp1L_.processHighpass(excL));
        float hfR = hp2R_.processHighpass(hp1R_.processHighpass(excR));

        if (crossBandUpConvGain_ > 1e-4f && inputGate > 1e-4f)
        {
            const float vL = std::max(-1.5f, std::min(1.5f, plateVelL * 1.6f));
            const float vR = std::max(-1.5f, std::min(1.5f, plateVelR * 1.6f));
            const float cubL = vL * vL * vL;
            const float cubR = vR * vR * vR;
            const float upScale = crossBandUpConvGain_ * (0.22f + 1.78f * liveStrainRatio) * inputGate;
            hfL += upHpL_.processHighpass(cubL) * upScale;
            hfR += upHpR_.processHighpass(cubR) * upScale;
        }

        // 1. Fractional Linear-Interpolated 2D Geometric Direct + 4 Hinged-Edge Mirror Early-Whip Taps
        const int whipSize = static_cast<int>(whipBufL_.size());
        whipBufL_[static_cast<size_t>(whipWritePos_)] = hfL;
        whipBufR_[static_cast<size_t>(whipWritePos_)] = hfR;

        static constexpr std::array<float, kNumWhipTaps> kWhipWeights = {{
            0.56f, -0.26f, -0.24f, -0.25f, -0.23f
        }};
        float whipL = 0.0f, whipR = 0.0f;
        for (size_t m = 0; m < kNumWhipTaps; ++m)
        {
            smoothWhipDelayL_[m] += smoothAlpha_ * (targetWhipDelayL_[m] - smoothWhipDelayL_[m]);
            smoothWhipDelayR_[m] += smoothAlpha_ * (targetWhipDelayR_[m] - smoothWhipDelayR_[m]);
            const float wScale = (m == 0) ? directWhipScale_ : 1.0f;

            float rPosL = static_cast<float>(whipWritePos_) - smoothWhipDelayL_[m];
            while (rPosL < 0.0f) rPosL += static_cast<float>(whipSize);
            int iL0 = static_cast<int>(rPosL);
            float fL = rPosL - static_cast<float>(iL0);
            if (iL0 >= whipSize) { iL0 = 0; fL = 0.0f; }
            const int iL1 = (iL0 + 1 < whipSize) ? (iL0 + 1) : 0;
            const float tapL = whipBufL_[static_cast<size_t>(iL0)] + fL * (whipBufL_[static_cast<size_t>(iL1)] - whipBufL_[static_cast<size_t>(iL0)]);

            float rPosR = static_cast<float>(whipWritePos_) - smoothWhipDelayR_[m];
            while (rPosR < 0.0f) rPosR += static_cast<float>(whipSize);
            int iR0 = static_cast<int>(rPosR);
            float fR = rPosR - static_cast<float>(iR0);
            if (iR0 >= whipSize) { iR0 = 0; fR = 0.0f; }
            const int iR1 = (iR0 + 1 < whipSize) ? (iR0 + 1) : 0;
            const float tapR = whipBufR_[static_cast<size_t>(iR0)] + fR * (whipBufR_[static_cast<size_t>(iR1)] - whipBufR_[static_cast<size_t>(iR0)]);

            whipL += (kWhipWeights[m] * wScale) * tapL;
            whipR += (kWhipWeights[m] * wScale) * tapR;
        }
        if (++whipWritePos_ >= whipSize)
            whipWritePos_ = 0;

        const float crispEarlyL = whipL * earlyTapOutGain_;
        const float crispEarlyR = whipR * earlyTapOutGain_;

        // 2. 6-Stage Fixed-Ring Fractional Schroeder Dispersive Chirp Cascade (Zero Wrap Glitches!)
        float diffL = whipL * fdnFeedScale_;
        float diffR = whipR * fdnFeedScale_;
        constexpr float apG = -0.66f;
        for (size_t i = 0; i < kNumChirpStages; ++i)
        {
            smoothChirpDelay_[i] += smoothAlpha_ * (targetChirpDelay_[i] - smoothChirpDelay_[i]);
            auto& bufL = chirpL_[i];
            auto& bufR = chirpR_[i];
            const int ringSize = static_cast<int>(bufL.size());
            const int wPos     = chirpPos_[i];

            float rPos = static_cast<float>(wPos) - smoothChirpDelay_[i];
            while (rPos < 0.0f) rPos += static_cast<float>(ringSize);
            int r0 = static_cast<int>(rPos);
            float frac = rPos - static_cast<float>(r0);
            if (r0 >= ringSize) { r0 = 0; frac = 0.0f; }
            const int r1 = (r0 + 1 < ringSize) ? (r0 + 1) : 0;

            const float dL = bufL[static_cast<size_t>(r0)] + frac * (bufL[static_cast<size_t>(r1)] - bufL[static_cast<size_t>(r0)]);
            const float vL = diffL - apG * dL;
            bufL[static_cast<size_t>(wPos)] = vL;
            diffL = dL + apG * vL;

            const float dR = bufR[static_cast<size_t>(r0)] + frac * (bufR[static_cast<size_t>(r1)] - bufR[static_cast<size_t>(r0)]);
            const float vR = diffR - apG * dR;
            bufR[static_cast<size_t>(wPos)] = vR;
            diffR = dR + apG * vR;

            int nextPos = wPos + 1;
            if (nextPos >= ringSize)
                nextPos = 0;
            chirpPos_[i] = nextPos;
        }

        // 3. 8x8 Orthogonal Householder FDN with Berger Strain & Quadrature Thermal Chorus
        const float tensionSpeedup = 1.0f - 0.0085f * std::min(1.0f, liveStrainRatio) * (1.0f - freezeEnv_);
        static constexpr std::array<float, kNumFdnLines> kModSigns1 = {{  1.0f, -0.8f,  0.6f, -1.0f,  0.9f, -0.5f,  0.7f, -0.9f }};
        static constexpr std::array<float, kNumFdnLines> kModSigns2 = {{  0.5f,  0.9f, -1.0f,  0.6f, -0.7f,  1.0f, -0.8f,  0.5f }};

        std::array<float, kNumFdnLines> dampedTaps{};
        float houseSum = 0.0f;

        for (size_t i = 0; i < kNumFdnLines; ++i)
        {
            const auto& dl = fdnBuf_[i];
            const int bufSize = static_cast<int>(dl.size());
            const float modOff = curModDepth * (kModSigns1[i] * modSin + kModSigns2[i] * modCos);
            float readPos = static_cast<float>(fdnWritePos_[i]) - (fdnBaseDelay_[i] * tensionSpeedup + modOff);
            while (readPos < 0.0f)
                readPos += static_cast<float>(bufSize);
            while (readPos >= static_cast<float>(bufSize))
                readPos -= static_cast<float>(bufSize);

            const int i0 = static_cast<int>(readPos);
            const int i1 = (i0 + 1 < bufSize) ? (i0 + 1) : 0;
            const float frac = readPos - static_cast<float>(i0);
            const float raw = dl[static_cast<size_t>(i0)] + frac * (dl[static_cast<size_t>(i1)] - dl[static_cast<size_t>(i0)]);

            const float lp = fdnLp_[i].processLowpass(raw);
            const float d  = fdnGainAir_[i] * raw + (fdnGainSeam_[i] - fdnGainAir_[i]) * lp;
            dampedTaps[i] = d;
            houseSum += d;
        }

        const float houseScale = 0.25f * houseSum;
        const std::array<float, kNumFdnLines> inj = {{
            diffL, diffR, 0.75f * diffL, -0.75f * diffR,
            -0.65f * diffR, 0.65f * diffL, 0.50f * (diffL + diffR), 0.50f * (diffL - diffR)
        }};

        for (size_t i = 0; i < kNumFdnLines; ++i)
        {
            auto& dl = fdnBuf_[i];
            const int wPos = fdnWritePos_[i];
            dl[static_cast<size_t>(wPos)] = inj[i] + (dampedTaps[i] - houseScale);
            int nextW = wPos + 1;
            if (nextW >= static_cast<int>(dl.size()))
                nextW = 0;
            fdnWritePos_[i] = nextW;
        }

        const float rawOutL = crispEarlyL + 0.5f * (dampedTaps[0] + dampedTaps[2] - dampedTaps[4] + dampedTaps[6]);
        const float rawOutR = crispEarlyR + 0.5f * (dampedTaps[1] - dampedTaps[3] + dampedTaps[5] + dampedTaps[7]);

        const float filtL = ceil2L_.processLowpass(ceil1L_.processLowpass(rawOutL));
        const float filtR = ceil2R_.processLowpass(ceil1R_.processLowpass(rawOutR));

        airOutL = filtL * outGain_;
        airOutR = filtR * outGain_;

        const float instE = std::max(std::abs(airOutL), std::abs(airOutR));
        energyEnv_ = (instE > energyEnv_) ? instE : (0.9992f * energyEnv_ + 0.0008f * instE);
    }

    float getEnergyEnvelope() const noexcept { return energyEnv_; }

private:
    inline void refreshLoopGains() noexcept
    {
        const double chokeFactor = 1.0 - 0.96 * static_cast<double>(brakeEnv_);
        const double effSeam = (brakeEnv_ > 1e-4f) ? std::max(0.035, baseT60Seam_ * chokeFactor) : baseT60Seam_;
        const double effAir  = (brakeEnv_ > 1e-4f) ? std::max(0.030, baseT60Air_  * chokeFactor) : baseT60Air_;
        const float frz = (brakeEnv_ > 1e-4f) ? 0.0f : freezeEnv_;

        for (size_t i = 0; i < kNumFdnLines; ++i)
        {
            const double tauSec = static_cast<double>(targetFdnDelay_[i]) / fs_;
            const float gSeam = static_cast<float>(std::pow(10.0, -3.0 * tauSec / effSeam));
            const float gAir  = std::min(gSeam, static_cast<float>(std::pow(10.0, -3.0 * tauSec / effAir)));

            targetFdnGainSeam_[i] = gSeam + frz * (0.99990f - gSeam);
            targetFdnGainAir_[i]  = gAir  + frz * (0.99982f - gAir);
            if (!hasProcessed_ || brakeEnv_ > 1e-4f || freezeEnv_ > 1e-4f)
            {
                fdnGainSeam_[i] = targetFdnGainSeam_[i];
                fdnGainAir_[i]  = targetFdnGainAir_[i];
            }
        }
    }

    inline void snapSmoothedTargets() noexcept
    {
        smoothWhipDelayL_    = targetWhipDelayL_;
        smoothWhipDelayR_    = targetWhipDelayR_;
        smoothChirpDelay_    = targetChirpDelay_;
        fdnBaseDelay_        = targetFdnDelay_;
        fdnGainSeam_         = targetFdnGainSeam_;
        fdnGainAir_          = targetFdnGainAir_;
        smoothFdnLpG_        = targetFdnLpG_;
        for (auto& lp : fdnLp_) lp.G = smoothFdnLpG_;
        outGain_             = targetOutGain_;
        directWhipScale_     = targetDirectWhip_;
        earlyTapOutGain_     = targetEarlyTapGain_;
        fdnFeedScale_        = targetFdnFeed_;
        sizzleInputSplash_   = targetSizzleSplash_;
        crossBandUpConvGain_ = targetCrossBandGain_;
    }

    double fs_           = 48000.0;
    double baseT60Seam_  = 1.60;
    double baseT60Air_   = 1.10;
    bool   hasProcessed_ = false;

    std::vector<float> whipBufL_, whipBufR_;
    int whipWritePos_ = 0;
    std::array<float, kNumWhipTaps> targetWhipDelayL_{{ 8.f, 22.f, 31.f, 19.f, 27.f }};
    std::array<float, kNumWhipTaps> targetWhipDelayR_{{ 11.f, 29.f, 18.f, 25.f, 21.f }};
    std::array<float, kNumWhipTaps> smoothWhipDelayL_{{ 8.f, 22.f, 31.f, 19.f, 27.f }};
    std::array<float, kNumWhipTaps> smoothWhipDelayR_{{ 11.f, 29.f, 18.f, 25.f, 21.f }};

    std::array<std::vector<float>, kNumChirpStages> chirpL_{};
    std::array<std::vector<float>, kNumChirpStages> chirpR_{};
    std::array<float, kNumChirpStages> targetChirpDelay_{{ 38.f, 61.f, 93.f, 135.f, 191.f, 260.f }};
    std::array<float, kNumChirpStages> smoothChirpDelay_{{ 38.f, 61.f, 93.f, 135.f, 191.f, 260.f }};
    std::array<int, kNumChirpStages>   chirpPos_{};

    std::array<std::vector<float>, kNumFdnLines> fdnBuf_{};
    std::array<float, kNumFdnLines>      targetFdnDelay_{{ 658.f, 830.f, 1013.f, 1234.f, 1502.f, 1819.f, 2126.f, 2501.f }};
    std::array<float, kNumFdnLines>      fdnBaseDelay_{{ 658.f, 830.f, 1013.f, 1234.f, 1502.f, 1819.f, 2126.f, 2501.f }};
    std::array<float, kNumFdnLines>      targetFdnGainSeam_{};
    std::array<float, kNumFdnLines>      targetFdnGainAir_{};
    std::array<float, kNumFdnLines>      fdnGainSeam_{};
    std::array<float, kNumFdnLines>      fdnGainAir_{};
    std::array<int, kNumFdnLines>        fdnWritePos_{};
    std::array<TptOnePole, kNumFdnLines> fdnLp_{};
    float targetFdnLpG_ = 0.5f, smoothFdnLpG_ = 0.5f;

    TptOnePole hp1L_, hp2L_, hp1R_, hp2R_;
    TptOnePole upHpL_, upHpR_;
    TptOnePole ceil1L_, ceil2L_, ceil1R_, ceil2R_;

    float outGain_             = 0.15f, targetOutGain_       = 0.15f;
    float directWhipScale_     = 1.0f,  targetDirectWhip_    = 1.0f;
    float earlyTapOutGain_     = 0.22f, targetEarlyTapGain_  = 0.22f;
    float fdnFeedScale_        = 0.95f, targetFdnFeed_       = 0.95f;
    float modDepthSamples_     = 4.0f;
    float modPhase1_           = 0.0f;
    float modPhase2_           = 1.57f;
    float modInc1_             = 0.00004f;
    float modInc2_             = 0.00005f;
    float sizzleInputSplash_   = 0.0f,  targetSizzleSplash_  = 0.0f;
    float crossBandUpConvGain_ = 0.0f,  targetCrossBandGain_ = 0.0f;
    float smoothAlpha_         = 0.002f;
    float brakeTarget_         = 0.0f;
    float brakeEnv_            = 0.0f;
    float brakeAlpha_          = 0.002f;
    float freezeTarget_        = 0.0f;
    float freezeEnv_           = 0.0f;
    float freezeAlpha_         = 0.002f;
    float energyEnv_           = 0.0f;
};

} // namespace TeppanyakiDSP
