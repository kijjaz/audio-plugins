#pragma once

#include "TeppanyakiParams.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

#if defined(__ARM_NEON) || defined(__ARM_NEON__)
    #include <arm_neon.h>
    #define TEPPANYAKI_USE_NEON 1
#elif defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
    #include <emmintrin.h>
    #define TEPPANYAKI_USE_SSE2 1
#endif

namespace TeppanyakiDSP
{

/**
 * Topology-Preserving Transform (Zavalishin TPT) 1-pole filter:
 * Exact -3.01 dB cutoff and exact 0.00 dB passband gain across 44.1 kHz .. 192 kHz.
 */
struct TptOnePole
{
    float G = 0.5f;
    float s = 0.0f;

    void reset() noexcept { s = 0.0f; }

    void setCutoff(double fc, double fs) noexcept
    {
        const double clamped = std::max(5.0, std::min(0.475 * fs, fc));
        const double g = std::tan(M_PI * clamped / fs);
        G = static_cast<float>(g / (1.0 + g));
    }

    inline float processLowpass(float x) noexcept
    {
        const float v  = G * (x - s);
        const float lp = v + s;
        s = lp + v;
        return lp;
    }

    inline float processHighpass(float x) noexcept
    {
        return x - processLowpass(x);
    }
};

/**
 * Scalar clamped Pade [3/2] rational tanh (used once per step for global Berger strain).
 */
inline float fastTanhScalar(float x) noexcept
{
    const float xc = std::max(-3.0f, std::min(3.0f, x));
    const float x2 = xc * xc;
    return xc * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/**
 * Division-free C^1-continuous clamped cubic flux saturator:
 *   psi(d) = w * (1 - w/3) * d, where w = min(1.0f, gain * d^2).
 * Zero divisions, odd, strictly passive potential density W(d) >= 0.
 */
inline float fastCubicFluxScalar(float d, float gain) noexcept
{
    const float w = std::min(1.0f, gain * d * d);
    return w * (1.0f - 0.33333334f * w) * d;
}

/**
 * L1-Cache-Resident, 8-Wide SIMD-Unrolled 2D Kirchhoff-Love + Berger/Von Karman FDTD Solver.
 *
 * Optimizations in v0.0.1:
 *  1. Green's First Identity in Pass 1: sum(|grad u|^2) == -sum(u * lap(u)), computing global
 *     Berger stretching energy in ONE fused multiply-subtract with zero extra neighbor loads.
 *  2. Zero hardware vector divisions (vdivq_f32 / _mm_div_ps) and zero branches inside the
 *     8-wide unrolled NEON/SSE2 inner stencil loops.
 *  3. Strategy A localized 13x13 conservative cubic Von Karman wave-steepening zone around each
 *     active voice-coil driver (tapered to zero flux at patch boundary so summation-by-parts
 *     passivity holds strictly), launching nonlinear shock harmonics across the plate at <0.1% CPU.
 */
class KirchhoffPlateSlot
{
public:
    static constexpr int kMaxNx           = 300;
    static constexpr int kMaxNy           = 190;
    static constexpr int kMaxBufferFloats = (kMaxNx + 16) * kMaxNy;
    static constexpr double kC2NlHeadroom = 220.0;

    struct DerivedPhysics
    {
        double simSr        = 16000.0;
        double k            = 1.0 / 16000.0;
        double lx           = 2.0;
        double ly           = 1.0;
        double thickness    = 0.0005;
        double kappa        = 0.7637;
        double c2           = 178.34;
        double hMin         = 0.0141;
        double hMargin      = 1.20;
        double h            = 0.0170;
        int    nx           = 92;
        int    ny           = 47;
        int    stride       = 96;
        double modalDensity = 0.655;
        int    estModes20k  = 13100;
        double gridMaxFreq  = 5200.0;
        double sigma0       = 2.15;
        double sigma1       = 0.00005;
        double sigma1Max    = 0.0005;
    };

    void allocate()
    {
        u0_.assign(kMaxBufferFloats, 0.0f);
        u1_.assign(kMaxBufferFloats, 0.0f);
        u2_.assign(kMaxBufferFloats, 0.0f);
        lap0_.assign(kMaxBufferFloats, 0.0f);
        lap1_.assign(kMaxBufferFloats, 0.0f);
        clearState();
    }

    void clearState() noexcept
    {
        const size_t activeFloats = static_cast<size_t>(std::min<int>(kMaxBufferFloats, phys_.stride * phys_.ny));
        if (!u0_.empty())
        {
            std::fill_n(u0_.data(), activeFloats, 0.0f);
            std::fill_n(u1_.data(), activeFloats, 0.0f);
            std::fill_n(u2_.data(), activeFloats, 0.0f);
            std::fill_n(lap0_.data(), activeFloats, 0.0f);
            std::fill_n(lap1_.data(), activeFloats, 0.0f);
        }
        curIdx_ = 0;
        prevIdx_ = 1;
        nextIdx_ = 2;
        curLapIdx_ = 0;
        prevLapIdx_ = 1;
        lastStrainRatio_  = 0.0f;
        lastShimmerCents_ = 0.0f;
        energyEnv_        = 0.0f;
        brakeEnv_         = 0.0f;
    }

    static double getInternalRateForTier(int tier) noexcept
    {
        switch (tier)
        {
            case static_cast<int>(QualityTier::Eco):     return 12000.0;
            case static_cast<int>(QualityTier::Studio):  return 16000.0;
            case static_cast<int>(QualityTier::Ultra):   return 24000.0;
            case static_cast<int>(QualityTier::Supreme): return 48000.0;
            default:                                     return 16000.0;
        }
    }

    static int getMaxCellsForTier(int tier) noexcept
    {
        switch (tier)
        {
            case static_cast<int>(QualityTier::Eco):     return 2300;  // ~46 KB across 5 buffers (deep L1)
            case static_cast<int>(QualityTier::Studio):  return 4500;  // ~90 KB across 5 buffers (100% L1!)
            case static_cast<int>(QualityTier::Ultra):   return 11500; // ~230 KB (L2)
            case static_cast<int>(QualityTier::Supreme): return 30500; // Full 21 kHz 2D PDE
            default:                                     return 4500;
        }
    }

    static double getCflSafetyMarginForTier(int tier) noexcept
    {
        switch (tier)
        {
            case static_cast<int>(QualityTier::Eco):     return 1.32;
            case static_cast<int>(QualityTier::Studio):  return 1.20;
            case static_cast<int>(QualityTier::Ultra):   return 1.10;
            case static_cast<int>(QualityTier::Supreme): return 1.035;
            default:                                     return 1.20;
        }
    }

    void configureGeometry(int alloyIdx, float sizeScale, float thickScale, float tensionScale, int tier) noexcept
    {
        const auto& specs = getAlloySpecs();
        const auto& mat = specs[static_cast<size_t>(std::max(0, std::min(3, alloyIdx)))];

        const double simSr = getInternalRateForTier(tier);
        const double k = 1.0 / simSr;
        const double sScale = std::max(0.50, std::min(1.50, static_cast<double>(sizeScale)));
        const double hScale = std::max(0.50, std::min(2.00, static_cast<double>(thickScale)));
        const double tScale = std::max(0.25, std::min(2.50, static_cast<double>(tensionScale)));

        const double lx = mat.refLx * sScale;
        const double ly = mat.refLy * sScale;
        const double thickness = mat.refThickness * hScale;

        const double kappa = std::sqrt(
            (mat.youngsModulus * thickness * thickness)
            / (12.0 * mat.density * (1.0 - mat.poisson * mat.poisson)));

        const double c2 = (mat.refTension * tScale) / (mat.density * thickness);

        const double ln10_3 = 3.0 * std::log(10.0);
        const double omegaRef = 2.0 * M_PI * 8000.0;
        const double gammaHighMax = ln10_3 / 0.18;
        const double sigma1Max = (gammaHighMax * kappa) / omegaRef;

        const double A = 16.0 * kappa * kappa * k * k;
        const double B = 2.0 * (c2 + kC2NlHeadroom) * k * k + 8.0 * sigma1Max * k;
        const double uMax = (-B + std::sqrt(B * B + 4.0 * A)) / (2.0 * A);
        const double hMin = 1.0 / std::sqrt(uMax);

        const int maxCells = getMaxCellsForTier(tier);
        const double hMargin = getCflSafetyMarginForTier(tier);
        const double hBudget = std::sqrt((lx * ly) / static_cast<double>(maxCells));
        const double h = std::max(hMin * hMargin, hBudget);

        int nx = static_cast<int>(std::round(lx / h)) + 1;
        nx = std::max(20, std::min(kMaxNx - 2, nx));
        double hActual = lx / static_cast<double>(nx - 1);
        if (hActual < hMin * 1.02)
        {
            nx = std::max(16, nx - 1);
            hActual = lx / static_cast<double>(nx - 1);
        }

        int ny = static_cast<int>(std::round(ly / hActual)) + 1;
        ny = std::max(14, std::min(kMaxNy - 2, ny));

        // 8-float alignment with +8 padding so 8-wide SIMD loads never cross buffer bounds
        const int stride = ((nx + 15) / 8) * 8;

        const double h2 = hActual * hActual;
        const double omegaGrid1D = std::sqrt(16.0 * kappa * kappa / (h2 * h2) + 4.0 * c2 / h2);
        const double fGridMax = std::min(0.45 * simSr, omegaGrid1D / (2.0 * M_PI));
        const double modalDensity = (lx * ly) / (4.0 * kappa);

        phys_.simSr        = simSr;
        phys_.k            = k;
        phys_.lx           = lx;
        phys_.ly           = ly;
        phys_.thickness    = thickness;
        phys_.kappa        = kappa;
        phys_.c2           = c2;
        phys_.hMin         = hMin;
        phys_.hMargin      = hMargin;
        phys_.h            = hActual;
        phys_.nx           = nx;
        phys_.ny           = ny;
        phys_.stride       = stride;
        phys_.modalDensity = modalDensity;
        phys_.estModes20k  = static_cast<int>(modalDensity * 20000.0);
        phys_.gridMaxFreq  = fGridMax;
        phys_.sigma1Max    = sigma1Max;

        alloyIdx_ = std::max(0, std::min(3, alloyIdx));
        clearState();
    }

    void updateDynamicCoefficients(float t60Low,
                                   float t60High,
                                   bool  damperBrake,
                                   float sizzleDrive,
                                   float driverX,
                                   float driverY,
                                   float pickupLX,
                                   float pickupLY,
                                   float pickupRX,
                                   float pickupRY,
                                   bool  trueStereo) noexcept
    {
        const double ln10_3 = 3.0 * std::log(10.0);
        const double effT60Low  = std::max(0.25, std::min(10.0, static_cast<double>(t60Low)));
        const double effT60High = std::max(0.18, std::min(effT60Low, static_cast<double>(t60High)));

        baseSigma0_ = ln10_3 / effT60Low;
        const double gammaHigh = ln10_3 / effT60High;
        const double omegaRef = 2.0 * M_PI * 8000.0;
        baseSigma1_ = std::min(phys_.sigma1Max, std::max(0.0, (gammaHigh - baseSigma0_) * phys_.kappa / omegaRef));
        phys_.sigma0 = baseSigma0_;
        phys_.sigma1 = baseSigma1_;
        brakeTarget_ = damperBrake ? 1.0f : 0.0f;

        const auto& mat = getAlloySpecs()[static_cast<size_t>(alloyIdx_)];
        const double t60Mid = 0.58 * effT60Low + 0.42 * effT60High;
        const double decayEnergyComp = std::pow(2.15 / std::max(0.30, t60Mid), 0.48);
        const double refArea = mat.refLx * mat.refLy;
        const double curArea = phys_.lx * phys_.ly;
        const double areaComp = std::pow(curArea / std::max(0.02, refArea), 0.47);
        const double thickComp = std::pow(mat.refThickness / std::max(1e-6, phys_.thickness), 0.54);
        const double refC2 = mat.refTension / (mat.density * mat.refThickness);
        const double tensionComp = std::pow(refC2 / std::max(1.0, phys_.c2), 0.14);

        const double tierHighLossComp = (phys_.simSr <= 13000.0) ? 1.24
                                      : (phys_.simSr <= 18000.0) ? 1.16
                                      : (phys_.simSr <= 30000.0) ? 1.07
                                                                 : 1.00;

        const double nlDrive = std::max(0.0, std::min(3.0, static_cast<double>(sizzleDrive)));
        const double nlStiffMakeup = 1.0 + 0.115 * nlDrive;

        // 2D Dirac delta scaling (k^2 / h^2) compensated by tier CFL margin^2 keeps u(x,y,t) & strain identical across all 4 tiers!
        const double marginComp2 = (phys_.hMargin * phys_.hMargin) / (1.035 * 1.035);
        const double hCapComp    = std::pow(phys_.h / std::max(1e-6, phys_.hMin * phys_.hMargin), 0.78);
        baseForceMul_ = 3.20e5 * marginComp2 * phys_.kappa * (phys_.k * phys_.k) / (phys_.h * phys_.h);
        velReadoutScale_ = static_cast<float>((1.0 / phys_.k) * 6.26e-5 * decayEnergyComp * areaComp
                                              * thickComp * tensionComp * tierHighLossComp * nlStiffMakeup * hCapComp
                                              * static_cast<double>(mat.transducerGain));

        nlEnabled_ = (nlDrive > 1e-3);
        const double h2 = phys_.h * phys_.h;
        baseNlGlobalCap_ = 0.78 * kC2NlHeadroom * phys_.k * phys_.k / h2;
        baseNlLocalCap_  = 0.22 * kC2NlHeadroom * phys_.k * phys_.k / h2;

        const double hRef2 = (0.0058 * 0.0058) * (phys_.kappa / 0.7637);
        const double gradNorm = hRef2 / h2;
        nlGlobalGain_ = static_cast<float>(nlDrive * 3.40 * gradNorm);
        nlLocalGain_  = static_cast<float>(nlDrive * 0.85 * gradNorm);

        refreshStepMultipliers();

        trueStereo_ = trueStereo;
        buildLocalizedDriverPatch(driverPatchL_, vkZoneL_, driverX, driverY);
        if (trueStereo_)
        {
            const float dxR = std::max(0.12f, std::min(0.88f, 1.0f - driverX));
            const float dyR = std::max(0.15f, std::min(0.85f, 1.0f - 0.85f * driverY + 0.08f));
            buildLocalizedDriverPatch(driverPatchR_, vkZoneR_, dxR, dyR);
        }

        setPickupBilinear(pickupL_, pickupLX, pickupLY);
        setPickupBilinear(pickupR_, pickupRX, pickupRY);
    }

    inline void stepSample(float inL, float inR, float& outWetL, float& outWetR) noexcept
    {
        if (std::abs(brakeTarget_ - brakeEnv_) > 1e-5f)
        {
            const float alpha = static_cast<float>(1.0 - std::exp(-1.0 / (0.018 * phys_.simSr)));
            brakeEnv_ += alpha * (brakeTarget_ - brakeEnv_);
            refreshStepMultipliers();
        }

        const int nx = phys_.nx;
        const int ny = phys_.ny;
        const int st = phys_.stride;

        float* __restrict uCurr         = getUBuf(curIdx_);
        float* __restrict uPrev         = getUBuf(prevIdx_);
        float* __restrict uNext         = getUBuf(nextIdx_);
        float* __restrict lapCurr       = getLapBuf(curLapIdx_);
        const float* __restrict lapPrev = getLapBuf(prevLapIdx_);

        // ---------------------------------------------------------------------
        // Pass 1: 8-wide unrolled 5-point Laplacian + Green's First Identity
        //         (-u * lap(u) == |grad u|^2) branchless strain accumulation.
        // ---------------------------------------------------------------------
        float totalGradSq = 0.0f;

#if defined(TEPPANYAKI_USE_NEON)
        float32x4_t vGrad0 = vdupq_n_f32(0.0f);
        float32x4_t vGrad1 = vdupq_n_f32(0.0f);
        const float32x4_t vFour = vdupq_n_f32(4.0f);

        for (int y = 1; y < ny - 1; ++y)
        {
            const float* rowC = uCurr + y * st;
            const float* rowU = rowC - st;
            const float* rowD = rowC + st;
            float* rowLap     = lapCurr + y * st;

            int x = 1;
            for (; x <= nx - 9; x += 8)
            {
                const float32x4_t c0 = vld1q_f32(rowC + x);
                const float32x4_t c1 = vld1q_f32(rowC + x + 4);
                const float32x4_t s0 = vaddq_f32(vaddq_f32(vld1q_f32(rowC + x - 1), vld1q_f32(rowC + x + 1)),
                                                 vaddq_f32(vld1q_f32(rowU + x),     vld1q_f32(rowD + x)));
                const float32x4_t s1 = vaddq_f32(vaddq_f32(vld1q_f32(rowC + x + 3), vld1q_f32(rowC + x + 5)),
                                                 vaddq_f32(vld1q_f32(rowU + x + 4), vld1q_f32(rowD + x + 4)));
                const float32x4_t l0 = vmlsq_f32(s0, c0, vFour);
                const float32x4_t l1 = vmlsq_f32(s1, c1, vFour);
                vst1q_f32(rowLap + x,     l0);
                vst1q_f32(rowLap + x + 4, l1);
                vGrad0 = vmlsq_f32(vGrad0, c0, l0);
                vGrad1 = vmlsq_f32(vGrad1, c1, l1);
            }
            for (; x < nx - 1; ++x)
            {
                const float vc = rowC[x];
                const float lp = rowC[x - 1] + rowC[x + 1] + rowU[x] + rowD[x] - 4.0f * vc;
                rowLap[x] = lp;
                totalGradSq -= vc * lp;
            }
            rowLap[0]      = 0.0f;
            rowLap[nx - 1] = 0.0f;
        }
        {
            const float32x4_t vG = vaddq_f32(vGrad0, vGrad1);
            float tmp[4];
            vst1q_f32(tmp, vG);
            totalGradSq += tmp[0] + tmp[1] + tmp[2] + tmp[3];
        }
#elif defined(TEPPANYAKI_USE_SSE2)
        __m128 vGrad0 = _mm_setzero_ps();
        __m128 vGrad1 = _mm_setzero_ps();
        const __m128 vFour = _mm_set1_ps(4.0f);

        for (int y = 1; y < ny - 1; ++y)
        {
            const float* rowC = uCurr + y * st;
            const float* rowU = rowC - st;
            const float* rowD = rowC + st;
            float* rowLap     = lapCurr + y * st;

            int x = 1;
            for (; x <= nx - 9; x += 8)
            {
                const __m128 c0 = _mm_loadu_ps(rowC + x);
                const __m128 c1 = _mm_loadu_ps(rowC + x + 4);
                const __m128 s0 = _mm_add_ps(_mm_add_ps(_mm_loadu_ps(rowC + x - 1), _mm_loadu_ps(rowC + x + 1)),
                                             _mm_add_ps(_mm_loadu_ps(rowU + x),     _mm_loadu_ps(rowD + x)));
                const __m128 s1 = _mm_add_ps(_mm_add_ps(_mm_loadu_ps(rowC + x + 3), _mm_loadu_ps(rowC + x + 5)),
                                             _mm_add_ps(_mm_loadu_ps(rowU + x + 4), _mm_loadu_ps(rowD + x + 4)));
                const __m128 l0 = _mm_sub_ps(s0, _mm_mul_ps(c0, vFour));
                const __m128 l1 = _mm_sub_ps(s1, _mm_mul_ps(c1, vFour));
                _mm_storeu_ps(rowLap + x,     l0);
                _mm_storeu_ps(rowLap + x + 4, l1);
                vGrad0 = _mm_sub_ps(vGrad0, _mm_mul_ps(c0, l0));
                vGrad1 = _mm_sub_ps(vGrad1, _mm_mul_ps(c1, l1));
            }
            for (; x < nx - 1; ++x)
            {
                const float vc = rowC[x];
                const float lp = rowC[x - 1] + rowC[x + 1] + rowU[x] + rowD[x] - 4.0f * vc;
                rowLap[x] = lp;
                totalGradSq -= vc * lp;
            }
            rowLap[0]      = 0.0f;
            rowLap[nx - 1] = 0.0f;
        }
        {
            alignas(16) float tmp[4];
            _mm_store_ps(tmp, _mm_add_ps(vGrad0, vGrad1));
            totalGradSq += tmp[0] + tmp[1] + tmp[2] + tmp[3];
        }
#else
        for (int y = 1; y < ny - 1; ++y)
        {
            const float* rowC = uCurr + y * st;
            const float* rowU = rowC - st;
            const float* rowD = rowC + st;
            float* rowLap     = lapCurr + y * st;
            for (int x = 1; x < nx - 1; ++x)
            {
                const float vc = rowC[x];
                const float lp = rowC[x - 1] + rowC[x + 1] + rowU[x] + rowD[x] - 4.0f * vc;
                rowLap[x] = lp;
                totalGradSq -= vc * lp;
            }
            rowLap[0]      = 0.0f;
            rowLap[nx - 1] = 0.0f;
        }
#endif

        totalGradSq = std::max(0.0f, totalGradSq);
        const float invCells = 1.0f / static_cast<float>(std::max(1, (nx - 2) * (ny - 2)));
        const float meanStrain = 0.5f * totalGradSq * invCells;

        float aLapEff = aLapCurr_;
        if (nlEnabled_)
        {
            const float strainNorm = fastTanhScalar(nlGlobalGain_ * meanStrain);
            aLapEff += nlGlobalCap_ * strainNorm;
            lastStrainRatio_ = (strainNorm > lastStrainRatio_)
                             ? (0.75f * lastStrainRatio_ + 0.25f * strainNorm)
                             : (0.995f * lastStrainRatio_ + 0.005f * strainNorm);

            const float omega440 = static_cast<float>(2.0 * M_PI * 440.0);
            const float km2      = omega440 / static_cast<float>(phys_.kappa);
            const float dc2      = lastStrainRatio_ * static_cast<float>(0.78 * kC2NlHeadroom);
            const float freqMul  = std::sqrt(1.0f + (dc2 * km2) / (omega440 * omega440));
            lastShimmerCents_    = 1200.0f * std::log2(std::max(1.0f, freqMul));
        }
        else
        {
            lastStrainRatio_  *= 0.99f;
            lastShimmerCents_ *= 0.99f;
        }

        // ---------------------------------------------------------------------
        // Pass 2: 8-wide unrolled branchless Biharmonic + Berger update
        //         (ZERO divisions, ZERO branches, 8 vector loads per 4 cells!)
        // ---------------------------------------------------------------------
        const float aC  = aCurr_;
        const float aP  = aPrev_;
        const float aBi = aBiharm_;
        const float aLp = aLapPrev_;

#if defined(TEPPANYAKI_USE_NEON)
        const float32x4_t vaC  = vdupq_n_f32(aC);
        const float32x4_t vaP  = vdupq_n_f32(aP);
        const float32x4_t vaBi = vdupq_n_f32(aBi);
        const float32x4_t vaLc = vdupq_n_f32(aLapEff);
        const float32x4_t vaLp = vdupq_n_f32(aLp);

        for (int y = 1; y < ny - 1; ++y)
        {
            const float* rowUC = uCurr + y * st;
            const float* rowUP = uPrev + y * st;
            const float* rowLC = lapCurr + y * st;
            const float* rowLU = rowLC - st;
            const float* rowLD = rowLC + st;
            const float* rowLP = lapPrev + y * st;
            float* rowUN       = uNext + y * st;

            int x = 1;
            for (; x <= nx - 9; x += 8)
            {
                const float32x4_t lc0 = vld1q_f32(rowLC + x);
                const float32x4_t lc1 = vld1q_f32(rowLC + x + 4);
                const float32x4_t bi0 = vmlsq_f32(vaddq_f32(vaddq_f32(vld1q_f32(rowLC + x - 1), vld1q_f32(rowLC + x + 1)),
                                                            vaddq_f32(vld1q_f32(rowLU + x),     vld1q_f32(rowLD + x))), lc0, vFour);
                const float32x4_t bi1 = vmlsq_f32(vaddq_f32(vaddq_f32(vld1q_f32(rowLC + x + 3), vld1q_f32(rowLC + x + 5)),
                                                            vaddq_f32(vld1q_f32(rowLU + x + 4), vld1q_f32(rowLD + x + 4))), lc1, vFour);

                float32x4_t un0 = vmulq_f32(vaC, vld1q_f32(rowUC + x));
                un0 = vmlaq_f32(un0, vaP,  vld1q_f32(rowUP + x));
                un0 = vmlaq_f32(un0, vaBi, bi0);
                un0 = vmlaq_f32(un0, vaLc, lc0);
                un0 = vmlaq_f32(un0, vaLp, vld1q_f32(rowLP + x));

                float32x4_t un1 = vmulq_f32(vaC, vld1q_f32(rowUC + x + 4));
                un1 = vmlaq_f32(un1, vaP,  vld1q_f32(rowUP + x + 4));
                un1 = vmlaq_f32(un1, vaBi, bi1);
                un1 = vmlaq_f32(un1, vaLc, lc1);
                un1 = vmlaq_f32(un1, vaLp, vld1q_f32(rowLP + x + 4));

                vst1q_f32(rowUN + x,     un0);
                vst1q_f32(rowUN + x + 4, un1);
            }
            for (; x < nx - 1; ++x)
            {
                const float lc = rowLC[x];
                const float bi = rowLC[x - 1] + rowLC[x + 1] + rowLU[x] + rowLD[x] - 4.0f * lc;
                rowUN[x] = aC * rowUC[x] + aP * rowUP[x] + aBi * bi + aLapEff * lc + aLp * rowLP[x];
            }
            rowUN[0]      = 0.0f;
            rowUN[nx - 1] = 0.0f;
        }
#elif defined(TEPPANYAKI_USE_SSE2)
        const __m128 vaC  = _mm_set1_ps(aC);
        const __m128 vaP  = _mm_set1_ps(aP);
        const __m128 vaBi = _mm_set1_ps(aBi);
        const __m128 vaLc = _mm_set1_ps(aLapEff);
        const __m128 vaLp = _mm_set1_ps(aLp);

        for (int y = 1; y < ny - 1; ++y)
        {
            const float* rowUC = uCurr + y * st;
            const float* rowUP = uPrev + y * st;
            const float* rowLC = lapCurr + y * st;
            const float* rowLU = rowLC - st;
            const float* rowLD = rowLC + st;
            const float* rowLP = lapPrev + y * st;
            float* rowUN       = uNext + y * st;

            int x = 1;
            for (; x <= nx - 9; x += 8)
            {
                const __m128 lc0 = _mm_loadu_ps(rowLC + x);
                const __m128 lc1 = _mm_loadu_ps(rowLC + x + 4);
                const __m128 bi0 = _mm_sub_ps(_mm_add_ps(_mm_add_ps(_mm_loadu_ps(rowLC + x - 1), _mm_loadu_ps(rowLC + x + 1)),
                                                         _mm_add_ps(_mm_loadu_ps(rowLU + x),     _mm_loadu_ps(rowLD + x))),
                                              _mm_mul_ps(lc0, vFour));
                const __m128 bi1 = _mm_sub_ps(_mm_add_ps(_mm_add_ps(_mm_loadu_ps(rowLC + x + 3), _mm_loadu_ps(rowLC + x + 5)),
                                                         _mm_add_ps(_mm_loadu_ps(rowLU + x + 4), _mm_loadu_ps(rowLD + x + 4))),
                                              _mm_mul_ps(lc1, vFour));

                __m128 un0 = _mm_mul_ps(vaC, _mm_loadu_ps(rowUC + x));
                un0 = _mm_add_ps(un0, _mm_mul_ps(vaP,  _mm_loadu_ps(rowUP + x)));
                un0 = _mm_add_ps(un0, _mm_mul_ps(vaBi, bi0));
                un0 = _mm_add_ps(un0, _mm_mul_ps(vaLc, lc0));
                un0 = _mm_add_ps(un0, _mm_mul_ps(vaLp, _mm_loadu_ps(rowLP + x)));

                __m128 un1 = _mm_mul_ps(vaC, _mm_loadu_ps(rowUC + x + 4));
                un1 = _mm_add_ps(un1, _mm_mul_ps(vaP,  _mm_loadu_ps(rowUP + x + 4)));
                un1 = _mm_add_ps(un1, _mm_mul_ps(vaBi, bi1));
                un1 = _mm_add_ps(un1, _mm_mul_ps(vaLc, lc1));
                un1 = _mm_add_ps(un1, _mm_mul_ps(vaLp, _mm_loadu_ps(rowLP + x + 4)));

                _mm_storeu_ps(rowUN + x,     un0);
                _mm_storeu_ps(rowUN + x + 4, un1);
            }
            for (; x < nx - 1; ++x)
            {
                const float lc = rowLC[x];
                const float bi = rowLC[x - 1] + rowLC[x + 1] + rowLU[x] + rowLD[x] - 4.0f * lc;
                rowUN[x] = aC * rowUC[x] + aP * rowUP[x] + aBi * bi + aLapEff * lc + aLp * rowLP[x];
            }
            rowUN[0]      = 0.0f;
            rowUN[nx - 1] = 0.0f;
        }
#else
        for (int y = 1; y < ny - 1; ++y)
        {
            const float* rowUC = uCurr + y * st;
            const float* rowUP = uPrev + y * st;
            const float* rowLC = lapCurr + y * st;
            const float* rowLU = rowLC - st;
            const float* rowLD = rowLC + st;
            const float* rowLP = lapPrev + y * st;
            float* rowUN       = uNext + y * st;

            for (int x = 1; x < nx - 1; ++x)
            {
                const float lc = rowLC[x];
                const float bi = rowLC[x - 1] + rowLC[x + 1] + rowLU[x] + rowLD[x] - 4.0f * lc;
                rowUN[x] = aC * rowUC[x] + aP * rowUP[x] + aBi * bi + aLapEff * lc + aLp * rowLP[x];
            }
            rowUN[0]      = 0.0f;
            rowUN[nx - 1] = 0.0f;
        }
#endif

        // ---------------------------------------------------------------------
        // Strategy A: Localized Near-Driver Conservative Cubic Von Karman Zone
        // ---------------------------------------------------------------------
        if (nlEnabled_)
        {
            applyLocalizedVonKarmanZone(uCurr, uNext, vkZoneL_);
            if (trueStereo_)
                applyLocalizedVonKarmanZone(uCurr, uNext, vkZoneR_);
        }

        // ---------------------------------------------------------------------
        // Localized Moving-Coil Driver Excitation
        // ---------------------------------------------------------------------
        if (trueStereo_)
        {
            injectDriverPatch(uNext, driverPatchL_, forceScale_ * 0.65f * inL);
            injectDriverPatch(uNext, driverPatchR_, forceScale_ * 0.65f * inR);
        }
        else
        {
            const float monoDrive = 0.5f * (inL + inR);
            injectDriverPatch(uNext, driverPatchL_, forceScale_ * monoDrive);
        }

        // ---------------------------------------------------------------------
        // Bilinear Stereo Piezo Velocity Pickups: v = (uNext - uCurr) / k
        // ---------------------------------------------------------------------
        const float uNextL = readBilinear(uNext, pickupL_);
        const float uCurrL = readBilinear(uCurr, pickupL_);
        const float uNextR = readBilinear(uNext, pickupR_);
        const float uCurrR = readBilinear(uCurr, pickupR_);

        outWetL = (uNextL - uCurrL) * velReadoutScale_;
        outWetR = (uNextR - uCurrR) * velReadoutScale_;

        if (!std::isfinite(outWetL) || !std::isfinite(outWetR))
        {
            clearState();
            outWetL = 0.0f;
            outWetR = 0.0f;
            return;
        }

        const float instEnergy = std::max(std::abs(outWetL), std::abs(outWetR)) + std::sqrt(meanStrain) * 0.25f;
        energyEnv_ = (instEnergy > energyEnv_) ? instEnergy : (0.996f * energyEnv_ + 0.004f * instEnergy);

        const int oldPrev = prevIdx_;
        prevIdx_ = curIdx_;
        curIdx_  = nextIdx_;
        nextIdx_ = oldPrev;

        std::swap(curLapIdx_, prevLapIdx_);
    }

    void captureSnapshot(WavefieldSnapshot& snap, float t60Low, bool damperBrake, bool sleeping) const noexcept
    {
        const float* uCurr = const_cast<KirchhoffPlateSlot*>(this)->getUBuf(curIdx_);
        const int nx = phys_.nx;
        const int ny = phys_.ny;
        const int st = phys_.stride;

        for (int vy = 0; vy < WavefieldSnapshot::kVisH; ++vy)
        {
            const float fy = (static_cast<float>(vy) / static_cast<float>(WavefieldSnapshot::kVisH - 1)) * static_cast<float>(ny - 1);
            const int iy = std::max(0, std::min(ny - 1, static_cast<int>(std::round(fy))));
            const float* row = uCurr + iy * st;

            for (int vx = 0; vx < WavefieldSnapshot::kVisW; ++vx)
            {
                const float fx = (static_cast<float>(vx) / static_cast<float>(WavefieldSnapshot::kVisW - 1)) * static_cast<float>(nx - 1);
                const int ix = std::max(0, std::min(nx - 1, static_cast<int>(std::round(fx))));
                snap.field[static_cast<size_t>(vy * WavefieldSnapshot::kVisW + vx)] = sleeping ? 0.0f : (row[ix] * 5.5f);
            }
        }

        snap.gridNx       = nx;
        snap.gridNy       = ny;
        snap.physLx       = static_cast<float>(phys_.lx);
        snap.physLy       = static_cast<float>(phys_.ly);
        snap.physThickMm  = static_cast<float>(phys_.thickness * 1000.0);
        snap.kappa        = static_cast<float>(phys_.kappa);
        snap.estModes20k  = phys_.estModes20k;
        snap.strainPct    = sleeping ? 0.0f : std::min(100.0f, lastStrainRatio_ * 100.0f);
        snap.shimmerCents = sleeping ? 0.0f : lastShimmerCents_;
        snap.damperGapMm  = damperBrake ? 0.0f : std::min(38.0f, 3.8f * t60Low);
        snap.isSleeping   = sleeping;
    }

    const DerivedPhysics& getPhysics() const noexcept { return phys_; }
    float getStrainRatio() const noexcept { return lastStrainRatio_; }
    float getEnergyEnvelope() const noexcept { return energyEnv_; }

private:
    static constexpr int kPatchRadius = 4;
    static constexpr int kPatchWidth  = 2 * kPatchRadius + 1;
    static constexpr int kVkRadius    = 6; // 13x13 localized conservative Von Karman impact zone

    struct DriverPatch
    {
        int x0 = 2, y0 = 2, w = 0, h = 0;
        std::array<float, kPatchWidth * kPatchWidth> weights{};
    };

    struct VkImpactZone
    {
        int x0 = 2, x1 = 2;
        int y0 = 2, y1 = 2;
        int cx = 2, cy = 2;
    };

    struct BilinearTap
    {
        int   ix = 2, iy = 2;
        float w00 = 1.0f, w10 = 0.0f, w01 = 0.0f, w11 = 0.0f;
    };

    inline void applyLocalizedVonKarmanZone(const float* __restrict uCurr,
                                            float* __restrict uNext,
                                            const VkImpactZone& zone) const noexcept
    {
        const int st = phys_.stride;
        const float cap  = nlLocalCap_;
        const float gain = nlLocalGain_;

        // Conservative flux evaluation: F_x[i+1/2] tapered to 0 outside zone so sum(div F) == 0!
        for (int y = zone.y0; y <= zone.y1; ++y)
        {
            const float* rC = uCurr + y * st;
            const float* rU = rC - st;
            const float* rD = rC + st;
            float* rN       = uNext + y * st;

            float fxPrev = 0.0f; // Zero flux entering left boundary of impact zone
            for (int x = zone.x0; x <= zone.x1; ++x)
            {
                const float uc = rC[x];
                const float fxNext = (x < zone.x1) ? fastCubicFluxScalar(rC[x + 1] - uc, gain) : 0.0f;
                const float fyNext = (y < zone.y1) ? fastCubicFluxScalar(rD[x] - uc, gain)     : 0.0f;
                const float fyPrev = (y > zone.y0) ? fastCubicFluxScalar(uc - rU[x], gain)     : 0.0f;

                rN[x] += cap * ((fxNext - fxPrev) + (fyNext - fyPrev));
                fxPrev = fxNext;
            }
        }
    }

    inline void refreshStepMultipliers() noexcept
    {
        const double k  = phys_.k;
        const double h2 = phys_.h * phys_.h;
        double sigma0   = baseSigma0_ + static_cast<double>(brakeEnv_) * 85.0;
        double sigma1   = std::min(phys_.sigma1Max, baseSigma1_ + static_cast<double>(brakeEnv_) * 0.50 * phys_.sigma1Max);

        const double denom = 1.0 + sigma0 * k;
        aCurr_       = static_cast<float>(2.0 / denom);
        aPrev_       = static_cast<float>(-(1.0 - sigma0 * k) / denom);
        const double mu = (phys_.kappa * k) / h2;
        aBiharm_     = static_cast<float>(-(mu * mu) / denom);
        aLapCurr_    = static_cast<float>(((phys_.c2 * k * k + 2.0 * sigma1 * k) / h2) / denom);
        aLapPrev_    = static_cast<float>((-2.0 * sigma1 * k / h2) / denom);
        forceScale_  = static_cast<float>(baseForceMul_ / denom);
        nlGlobalCap_ = static_cast<float>(baseNlGlobalCap_ / denom);
        nlLocalCap_  = static_cast<float>(baseNlLocalCap_ / denom);
    }

    float* getUBuf(int idx) noexcept
    {
        if (idx == 0) return u0_.data();
        if (idx == 1) return u1_.data();
        return u2_.data();
    }

    float* getLapBuf(int idx) noexcept
    {
        return (idx == 0) ? lap0_.data() : lap1_.data();
    }

    void buildLocalizedDriverPatch(DriverPatch& patch, VkImpactZone& vkZone, float fracX, float fracY) const noexcept
    {
        const int nx = phys_.nx;
        const int ny = phys_.ny;
        const float cx = std::max(2.5f, std::min(static_cast<float>(nx - 3) - 0.5f, fracX * static_cast<float>(nx - 1)));
        const float cy = std::max(2.5f, std::min(static_cast<float>(ny - 3) - 0.5f, fracY * static_cast<float>(ny - 1)));

        const int icx = static_cast<int>(std::round(cx));
        const int icy = static_cast<int>(std::round(cy));

        vkZone.cx = icx;
        vkZone.cy = icy;
        vkZone.x0 = std::max(2, icx - kVkRadius);
        vkZone.x1 = std::min(nx - 3, icx + kVkRadius);
        vkZone.y0 = std::max(2, icy - kVkRadius);
        vkZone.y1 = std::min(ny - 3, icy + kVkRadius);

        const int xStart = std::max(2, icx - kPatchRadius);
        const int xEnd   = std::min(nx - 3, icx + kPatchRadius);
        const int yStart = std::max(2, icy - kPatchRadius);
        const int yEnd   = std::min(ny - 3, icy + kPatchRadius);

        patch.x0 = xStart;
        patch.y0 = yStart;
        patch.w  = std::max(0, xEnd - xStart + 1);
        patch.h  = std::max(0, yEnd - yStart + 1);

        constexpr float invTwoSigma2 = 1.0f / (2.0f * 1.35f * 1.35f);
        float sumW = 0.0f;
        for (int py = 0; py < patch.h; ++py)
        {
            const float dy = static_cast<float>(yStart + py) - cy;
            for (int px = 0; px < patch.w; ++px)
            {
                const float dx = static_cast<float>(xStart + px) - cx;
                const float w = std::exp(-(dx * dx + dy * dy) * invTwoSigma2);
                patch.weights[static_cast<size_t>(py * kPatchWidth + px)] = w;
                sumW += w;
            }
        }
        const float norm = (sumW > 1e-9f) ? (1.0f / sumW) : 0.0f;
        for (int py = 0; py < patch.h; ++py)
            for (int px = 0; px < patch.w; ++px)
                patch.weights[static_cast<size_t>(py * kPatchWidth + px)] *= norm;
    }

    inline void injectDriverPatch(float* __restrict uNext, const DriverPatch& patch, float scaledForce) const noexcept
    {
        if (std::abs(scaledForce) < 1e-15f)
            return;
        const int st = phys_.stride;
        for (int py = 0; py < patch.h; ++py)
        {
            float* row = uNext + (patch.y0 + py) * st + patch.x0;
            const float* wRow = patch.weights.data() + py * kPatchWidth;
            for (int px = 0; px < patch.w; ++px)
                row[px] += scaledForce * wRow[px];
        }
    }

    void setPickupBilinear(BilinearTap& tap, float fracX, float fracY) const noexcept
    {
        const int nx = phys_.nx;
        const int ny = phys_.ny;
        const float fx = std::max(1.5f, std::min(static_cast<float>(nx - 3) + 0.49f, fracX * static_cast<float>(nx - 1)));
        const float fy = std::max(1.5f, std::min(static_cast<float>(ny - 3) + 0.49f, fracY * static_cast<float>(ny - 1)));

        const int ix = static_cast<int>(std::floor(fx));
        const int iy = static_cast<int>(std::floor(fy));
        const float tx = fx - static_cast<float>(ix);
        const float ty = fy - static_cast<float>(iy);

        tap.ix  = ix;
        tap.iy  = iy;
        tap.w00 = (1.0f - tx) * (1.0f - ty);
        tap.w10 = tx * (1.0f - ty);
        tap.w01 = (1.0f - tx) * ty;
        tap.w11 = tx * ty;
    }

    inline float readBilinear(const float* __restrict uBuf, const BilinearTap& tap) const noexcept
    {
        const int st = phys_.stride;
        const float* row0 = uBuf + tap.iy * st + tap.ix;
        const float* row1 = row0 + st;
        return tap.w00 * row0[0] + tap.w10 * row0[1] + tap.w01 * row1[0] + tap.w11 * row1[1];
    }

    DerivedPhysics phys_{};
    int alloyIdx_ = 0;

    std::vector<float> u0_, u1_, u2_;
    std::vector<float> lap0_, lap1_;
    int curIdx_ = 0, prevIdx_ = 1, nextIdx_ = 2;
    int curLapIdx_ = 0, prevLapIdx_ = 1;

    double baseSigma0_      = 2.15;
    double baseSigma1_      = 0.0001;
    double baseForceMul_    = 1.0;
    double baseNlGlobalCap_ = 0.0;
    double baseNlLocalCap_  = 0.0;

    float aCurr_           = 1.999f;
    float aPrev_           = -0.999f;
    float aBiharm_         = -0.02f;
    float aLapCurr_        = 0.002f;
    float aLapPrev_        = -0.001f;
    float forceScale_      = 1.0f;
    float velReadoutScale_ = 1.0f;
    float brakeTarget_     = 0.0f;
    float brakeEnv_        = 0.0f;

    bool  nlEnabled_       = false;
    float nlGlobalCap_     = 0.0f;
    float nlLocalCap_      = 0.0f;
    float nlGlobalGain_    = 0.0f;
    float nlLocalGain_     = 0.0f;
    float lastStrainRatio_ = 0.0f;
    float lastShimmerCents_= 0.0f;
    float energyEnv_       = 0.0f;

    bool         trueStereo_ = false;
    DriverPatch  driverPatchL_{};
    DriverPatch  driverPatchR_{};
    VkImpactZone vkZoneL_{};
    VkImpactZone vkZoneR_{};
    BilinearTap  pickupL_{};
    BilinearTap  pickupR_{};
};

} // namespace TeppanyakiDSP
