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

    inline void processSplit(float x, float& lp, float& hp) noexcept
    {
        lp = processLowpass(x);
        hp = x - lp;
    }
};

/**
 * 12 dB/oct Butterworth (Q = 1/sqrt(2)) Zavalishin / Cytomic TPT State-Variable Filter.
 * Exact bilinear cutoff invariance across 44.1 kHz .. 192 kHz and zero-zipper modulation stability.
 */
struct TptSvf
{
    static constexpr float kButterworthDamp = 1.41421356f; // 1 / Q for Q = 0.70710678

    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float ic1eq = 0.0f, ic2eq = 0.0f;

    void reset() noexcept
    {
        ic1eq = 0.0f;
        ic2eq = 0.0f;
    }

    void setCutoff(double fc, double fs) noexcept
    {
        const double clamped = std::max(10.0, std::min(0.475 * fs, fc));
        const double g = std::tan(M_PI * clamped / fs);
        const double a1d = 1.0 / (1.0 + g * (g + static_cast<double>(kButterworthDamp)));
        const double a2d = g * a1d;
        const double a3d = g * a2d;
        a1 = static_cast<float>(a1d);
        a2 = static_cast<float>(a2d);
        a3 = static_cast<float>(a3d);
    }

    inline float processLowpass(float v0) noexcept
    {
        const float v3 = v0 - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        return v2;
    }

    inline float processHighpass(float v0) noexcept
    {
        const float v3 = v0 - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        return v0 - kButterworthDamp * v1 - v2;
    }
};

/**
 * Scalar clamped Pade [3/2] rational tanh.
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
 */
inline float fastCubicFluxScalar(float d, float gain) noexcept
{
    const float w = std::min(1.0f, gain * d * d);
    return w * (1.0f - 0.33333334f * w) * d;
}

/**
 * L1-Cache-Resident, 8-Wide SIMD-Unrolled 2D Kirchhoff-Love + Berger/Von Karman FDTD Solver
 * with v0.0.3 Maxwell-Debye Anelastic Bass Field, FPUT-Safe Cryogenic Freeze, Physical Piezo
 * Bending-Curvature Tilt Readout, and Quadrature Thermal Pickup Micro-Orbit.
 */
class KirchhoffPlateSlot
{
public:
    static constexpr int kMaxNx           = 300;
    static constexpr int kMaxNy           = 190;
    static constexpr int kMaxBufferFloats = (kMaxNx + 16) * kMaxNy;
    static constexpr double kC2NlHeadroom = 220.0;
    static constexpr double kBassPivotHz  = 250.0;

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
        double sigma0       = 2.15;   // Midrange (1 kHz) asymptotic viscous baseline
        double sigmaLow     = 2.05;   // <250 Hz Maxwell-Debye bass decay rate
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
        qBass_.assign(kMaxBufferFloats, 0.0f);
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
            std::fill_n(qBass_.data(), activeFloats, 0.0f);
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
        freezeEnv_        = 0.0f;
        thermalPhase1_    = 0.0f;
        thermalPhase2_    = 1.15f;
        orbitSubCounter_  = 0;
        hasStepped_       = false;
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
            case static_cast<int>(QualityTier::Eco):     return 2300;  // ~55 KB across 6 buffers (deep L1)
            case static_cast<int>(QualityTier::Studio):  return 4500;  // ~108 KB across 6 buffers (100% L1!)
            case static_cast<int>(QualityTier::Ultra):   return 11500; // ~276 KB (L2)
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

        const double c2    = (mat.refTension * tScale) / (mat.density * thickness);
        const double c2Max = (mat.refTension * 2.50)   / (mat.density * thickness);

        const double ln10_3 = 3.0 * std::log(10.0);
        const double omegaRef = 2.0 * M_PI * 8000.0;
        const double gammaHighMax = ln10_3 / 0.08;
        const double sigma1Max = (gammaHighMax * kappa) / omegaRef;

        // Pre-budget c2Max across full 25%..250% Spring Tension range so TENSION sweeps live in-place!
        const double A = 16.0 * kappa * kappa * k * k;
        const double B = 2.0 * (c2Max + kC2NlHeadroom) * k * k + 8.0 * sigma1Max * k;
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

        const double omegaBass = 2.0 * M_PI * kBassPivotHz;
        qAlpha_           = static_cast<float>(std::exp(-omegaBass * k));
        qOneMinusAlpha_   = 1.0f - qAlpha_;
        paramSmoothAlpha_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.008 * simSr)));
        coordSmoothAlpha_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.006 * simSr)));

        alloyIdx_ = std::max(0, std::min(3, alloyIdx));
        clearState();
    }

    /**
     * Warm-seeds a newly resized standby grid from an active ringing plate via bilinear projection,
     * preserving reverberant tail continuity across SIZE / THICK geometry adjustments.
     */
    void seedWavefieldFrom(const KirchhoffPlateSlot& src) noexcept
    {
        if (src.phys_.nx < 6 || src.phys_.ny < 6 || src.energyEnv_ < 1.0e-6f)
            return;

        const int nx = phys_.nx;
        const int ny = phys_.ny;
        const int st = phys_.stride;
        const int sNx = src.phys_.nx;
        const int sNy = src.phys_.ny;
        const int sSt = src.phys_.stride;

        const float* srcCurr = const_cast<KirchhoffPlateSlot&>(src).getUBuf(src.curIdx_);
        const float* srcPrev = const_cast<KirchhoffPlateSlot&>(src).getUBuf(src.prevIdx_);
        float* dstCurr = getUBuf(curIdx_);
        float* dstPrev = getUBuf(prevIdx_);
        float* dstLapC = getLapBuf(curLapIdx_);
        float* dstLapP = getLapBuf(prevLapIdx_);

        // Scale amplitude conservatively when projecting onto a finer/stiffer mesh so high-k modes stay smooth
        const float hRatio = static_cast<float>(phys_.h / std::max(1.0e-4, src.phys_.h));
        const float kRatio = static_cast<float>(phys_.k / std::max(1.0e-6, src.phys_.k));
        const float ampScale = 0.72f * std::min(1.15f, hRatio);

        auto sampleSrc = [sNx, sNy, sSt](const float* buf, float fx, float fy) noexcept -> float
        {
            const float gx = std::max(1.0f, std::min(static_cast<float>(sNx - 2), fx * static_cast<float>(sNx - 1)));
            const float gy = std::max(1.0f, std::min(static_cast<float>(sNy - 2), fy * static_cast<float>(sNy - 1)));
            const int ix = std::min(sNx - 2, static_cast<int>(std::floor(gx)));
            const int iy = std::min(sNy - 2, static_cast<int>(std::floor(gy)));
            const float tx = gx - static_cast<float>(ix);
            const float ty = gy - static_cast<float>(iy);
            const float* r0 = buf + iy * sSt + ix;
            const float* r1 = r0 + sSt;
            return (1.0f - ty) * ((1.0f - tx) * r0[0] + tx * r0[1])
                 + ty          * ((1.0f - tx) * r1[0] + tx * r1[1]);
        };

        for (int y = 1; y < ny - 1; ++y)
        {
            const float fy = static_cast<float>(y) / static_cast<float>(ny - 1);
            for (int x = 1; x < nx - 1; ++x)
            {
                const float fx = static_cast<float>(x) / static_cast<float>(nx - 1);
                const float uc = sampleSrc(srcCurr, fx, fy) * ampScale;
                const float up = sampleSrc(srcPrev, fx, fy) * ampScale;
                const float vel = uc - up;
                dstCurr[y * st + x] = uc;
                dstPrev[y * st + x] = uc - vel * kRatio;
            }
        }

        // Prime cached Laplacians for both uCurr and uPrev so Pass 2 sees consistent initial curvature
        for (int y = 1; y < ny - 1; ++y)
        {
            for (int x = 1; x < nx - 1; ++x)
            {
                const int idx = y * st + x;
                dstLapC[idx] = dstCurr[idx - 1] + dstCurr[idx + 1] + dstCurr[idx - st] + dstCurr[idx + st] - 4.0f * dstCurr[idx];
                dstLapP[idx] = dstPrev[idx - 1] + dstPrev[idx + 1] + dstPrev[idx - st] + dstPrev[idx + st] - 4.0f * dstPrev[idx];
            }
        }

        brakeEnv_        = src.brakeEnv_;
        freezeEnv_       = src.freezeEnv_;
        energyEnv_       = src.energyEnv_ * 0.75f;
        lastStrainRatio_ = src.lastStrainRatio_ * 0.75f;
    }

    void updateDynamicCoefficients(float tensionScale,
                                   float decayTime,
                                   float bassMult,
                                   float highDamp,
                                   bool  damperBrake,
                                   bool  freeze,
                                   float sizzleDrive,
                                   float toneTiltDb,
                                   float bloom,
                                   float driverX,
                                   float driverY,
                                   float pickupLX,
                                   float pickupLY,
                                   float pickupRX,
                                   float pickupRY,
                                   bool  trueStereo,
                                   bool  snapImmediate = false) noexcept
    {
        const auto& mat = getAlloySpecs()[static_cast<size_t>(alloyIdx_)];
        const double tScale = std::max(0.25, std::min(2.50, static_cast<double>(tensionScale)));
        targetC2_ = (mat.refTension * tScale) / (mat.density * phys_.thickness);
        phys_.c2  = targetC2_;
        const double h2 = phys_.h * phys_.h;
        const double omegaGrid1D = std::sqrt(16.0 * phys_.kappa * phys_.kappa / (h2 * h2) + 4.0 * phys_.c2 / h2);
        phys_.gridMaxFreq = std::min(0.45 * phys_.simSr, omegaGrid1D / (2.0 * M_PI));

        const double ln10_3     = 3.0 * std::log(10.0);
        const double effT60Mid  = std::max(0.15, std::min(20.0, static_cast<double>(decayTime)));
        const double effBassMul = std::max(0.35, std::min(2.00, static_cast<double>(bassMult)));
        const double effT60Low  = std::max(0.09, std::min(36.0, effT60Mid * effBassMul));
        const double rho8k      = computeHighDecayRatio(highDamp);
        const double effT60High = std::max(0.08, effT60Mid * rho8k);

        const double gammaMid0 = ln10_3 / effT60Mid;
        const double gammaLow  = ln10_3 / effT60Low;
        const double gamma8k   = ln10_3 / effT60High;

        const double omegaSpan = 2.0 * M_PI * (8000.0 - 1000.0);
        baseSigma1_ = std::min(phys_.sigma1Max, std::max(0.0, (gamma8k - gammaMid0) * phys_.kappa / omegaSpan));

        phys_.sigma0   = gammaMid0;
        phys_.sigmaLow = gammaLow;
        phys_.sigma1   = baseSigma1_;

        // C^1-continuous signed Maxwell-Debye Anelastic Bass Relaxation Field across 1.00x!
        //   targetSignedDeltaBass_ > 0 : Debye low-pass absorber (BASS x < 1.0)
        //   targetSignedDeltaBass_ < 0 : Maxwell high-pass dashpot (BASS x > 1.0)
        //   targetSignedDeltaBass_ = 0 : Exact viscous limit at BASS x == 1.00
        targetGammaMid0_       = gammaMid0;
        targetGammaLow_        = gammaLow;
        targetSignedDeltaBass_ = std::max(-44.0, std::min(44.0, gammaLow - gammaMid0));

        brakeTarget_  = damperBrake ? 1.0f : 0.0f;
        freezeTarget_ = (freeze && !damperBrake) ? 1.0f : 0.0f;

        // Exact finite-phrase Parseval reverberant energy integral: T_int(T60) = T_win * (1 - exp(-T60 / T_win))
        constexpr double kPhraseWin = 2.65;
        const double tLowInt    = kPhraseWin * (1.0 - std::exp(-effT60Low  / kPhraseWin));
        const double tMidInt    = kPhraseWin * (1.0 - std::exp(-effT60Mid  / kPhraseWin));
        const double tHighInt   = kPhraseWin * (1.0 - std::exp(-effT60High / kPhraseWin));
        const double t60Percep  = 0.46 * tLowInt + 0.34 * tMidInt + 0.20 * tHighInt;
        const double bassExp       = (effBassMul > 1.0) ? 0.90 : 0.78;
        const double bassRatioComp = std::pow(1.0 / effBassMul, bassExp);
        const double decayEnergyComp = std::pow(1.028 / std::max(0.16, t60Percep), 0.45) * bassRatioComp;

        const double refArea = mat.refLx * mat.refLy;
        const double curArea = phys_.lx * phys_.ly;
        const double areaComp = std::pow(curArea / std::max(0.02, refArea), 0.43);
        const double thickComp = std::pow(mat.refThickness / std::max(1e-6, phys_.thickness), 0.50);
        const double refC2 = mat.refTension / (mat.density * mat.refThickness);
        const double tensionComp = std::pow(refC2 / std::max(1.0, phys_.c2), 0.45);

        const double tierHighLossComp = (phys_.simSr <= 13000.0) ? 1.24
                                      : (phys_.simSr <= 18000.0) ? 1.16
                                      : (phys_.simSr <= 30000.0) ? 1.07
                                                                 : 1.00;

        const double nlDrive = std::max(0.0, std::min(3.0, static_cast<double>(sizzleDrive)));
        const double nlStiffMakeup = 1.0 + 0.085 * nlDrive;

        const double marginComp2 = (phys_.hMargin * phys_.hMargin) / (1.035 * 1.035);
        const double hCapComp    = std::pow(phys_.h / std::max(1e-6, phys_.hMin * phys_.hMargin), 1.14);
        baseForceMul_ = 3.20e5 * marginComp2 * phys_.kappa * (phys_.k * phys_.k) / h2;
        velReadoutScale_ = static_cast<float>((1.0 / phys_.k) * 6.26e-5 * decayEnergyComp * areaComp
                                              * thickComp * tensionComp * tierHighLossComp * nlStiffMakeup * hCapComp
                                              * static_cast<double>(mat.transducerGain));

        // Physical Piezo Bending-Curvature Strain Readout (-delta_Lap(v) ~ (omega/kappa)*v normalized @ 1.5 kHz)
        const double curvNorm = phys_.kappa / (2.0 * M_PI * 1500.0 * h2);
        const float tiltNorm  = std::max(-1.0f, std::min(1.0f, toneTiltDb / 6.0f));
        curvReadoutScale_     = velReadoutScale_ * static_cast<float>(curvNorm) * (0.28f * tiltNorm);
        velTiltComp_          = 1.0f - 0.10f * tiltNorm;

        targetVelReadout_  = velReadoutScale_ * velTiltComp_;
        targetCurvReadout_ = curvReadoutScale_;

        nlEnabled_ = (nlDrive > 1e-3);
        baseNlGlobalCap_ = 0.78 * kC2NlHeadroom * phys_.k * phys_.k / h2;
        baseNlLocalCap_  = 0.22 * kC2NlHeadroom * phys_.k * phys_.k / h2;

        const double hRef2 = (0.0058 * 0.0058) * (phys_.kappa / 0.7637);
        const double gradNorm = hRef2 / h2;
        targetNlGlobalGain_ = static_cast<float>(nlDrive * 3.40 * gradNorm);
        targetNlLocalGain_  = static_cast<float>(nlDrive * 0.85 * gradNorm);

        basePickupLX_ = pickupLX;
        basePickupLY_ = pickupLY;
        basePickupRX_ = pickupRX;
        basePickupRY_ = pickupRY;
        targetDriverX_ = driverX;
        targetDriverY_ = driverY;
        targetStereoBlend_ = trueStereo ? 1.0f : 0.0f;
        trueStereo_        = trueStereo;
        baseBloom_         = std::max(0.0f, std::min(1.0f, bloom));

        if (!hasStepped_ || snapImmediate)
        {
            smoothC2_              = targetC2_;
            smoothGammaMid0_       = targetGammaMid0_;
            smoothGammaLow_        = targetGammaLow_;
            smoothSignedDeltaBass_ = targetSignedDeltaBass_;
            smoothSigma1_          = baseSigma1_;
            smoothVelReadout_      = targetVelReadout_;
            smoothCurvReadout_     = targetCurvReadout_;
            nlGlobalGain_          = targetNlGlobalGain_;
            nlLocalGain_           = targetNlLocalGain_;
            smoothPickupLX_        = basePickupLX_;
            smoothPickupLY_        = basePickupLY_;
            smoothPickupRX_        = basePickupRX_;
            smoothPickupRY_        = basePickupRY_;
            livePickupLX_          = basePickupLX_;
            livePickupLY_          = basePickupLY_;
            livePickupRX_          = basePickupRX_;
            livePickupRY_          = basePickupRY_;
            smoothDriverX_         = targetDriverX_;
            smoothDriverY_         = targetDriverY_;
            stereoDriveBlend_      = targetStereoBlend_;

            rebuildDriverPatches(smoothDriverX_, smoothDriverY_);
            setPickupBilinear(pickupL_, livePickupLX_, livePickupLY_);
            setPickupBilinear(pickupR_, livePickupRX_, livePickupRY_);
            appliedPickupLX_ = livePickupLX_;
            appliedPickupLY_ = livePickupLY_;
            appliedPickupRX_ = livePickupRX_;
            appliedPickupRY_ = livePickupRY_;
        }

        refreshStepMultipliers();
    }

    inline void stepSample(float inL, float inR, float& outWetL, float& outWetR) noexcept
    {
        hasStepped_ = true;
        bool dirtyMult = false;

        if (std::abs(brakeTarget_ - brakeEnv_) > 1e-5f)
        {
            const float alpha = static_cast<float>(1.0 - std::exp(-1.0 / (0.018 * phys_.simSr)));
            brakeEnv_ += alpha * (brakeTarget_ - brakeEnv_);
            dirtyMult = true;
        }
        if (std::abs(freezeTarget_ - freezeEnv_) > 1e-5f)
        {
            const float alpha = static_cast<float>(1.0 - std::exp(-1.0 / (0.022 * phys_.simSr)));
            freezeEnv_ += alpha * (freezeTarget_ - freezeEnv_);
            dirtyMult = true;
        }

        // Smooth physical PDE parameters per internal step (maintains exact Lyapunov passivity at every sample!)
        const double pA = static_cast<double>(paramSmoothAlpha_);
        if (std::abs(targetC2_ - smoothC2_) > 1e-4
            || std::abs(targetGammaMid0_ - smoothGammaMid0_) > 1e-5
            || std::abs(targetGammaLow_ - smoothGammaLow_) > 1e-5
            || std::abs(targetSignedDeltaBass_ - smoothSignedDeltaBass_) > 1e-5
            || std::abs(baseSigma1_ - smoothSigma1_) > 1e-9)
        {
            smoothC2_              += pA * (targetC2_              - smoothC2_);
            smoothGammaMid0_       += pA * (targetGammaMid0_       - smoothGammaMid0_);
            smoothGammaLow_        += pA * (targetGammaLow_        - smoothGammaLow_);
            smoothSignedDeltaBass_ += pA * (targetSignedDeltaBass_ - smoothSignedDeltaBass_);
            smoothSigma1_          += pA * (baseSigma1_            - smoothSigma1_);
            dirtyMult = true;
        }

        if (dirtyMult || freezeEnv_ > 0.5f)
            refreshStepMultipliers();

        // Smooth readout gains, nonlinear drive gains, stereo coil blend & XY coordinates per plate step
        smoothVelReadout_  += paramSmoothAlpha_ * (targetVelReadout_    - smoothVelReadout_);
        smoothCurvReadout_ += paramSmoothAlpha_ * (targetCurvReadout_   - smoothCurvReadout_);
        nlGlobalGain_      += paramSmoothAlpha_ * (targetNlGlobalGain_  - nlGlobalGain_);
        nlLocalGain_       += paramSmoothAlpha_ * (targetNlLocalGain_   - nlLocalGain_);
        stereoDriveBlend_  += paramSmoothAlpha_ * (targetStereoBlend_   - stereoDriveBlend_);
        nlEnabled_          = (nlGlobalGain_ > 1e-4f || targetNlGlobalGain_ > 1e-4f);

        smoothDriverX_ += coordSmoothAlpha_ * (targetDriverX_ - smoothDriverX_);
        smoothDriverY_ += coordSmoothAlpha_ * (targetDriverY_ - smoothDriverY_);
        if (std::abs(smoothDriverX_ - builtDriverX_) * static_cast<float>(phys_.nx) > 0.04f
            || std::abs(smoothDriverY_ - builtDriverY_) * static_cast<float>(phys_.ny) > 0.04f)
        {
            rebuildDriverPatches(smoothDriverX_, smoothDriverY_);
        }

        smoothPickupLX_ += coordSmoothAlpha_ * (basePickupLX_ - smoothPickupLX_);
        smoothPickupLY_ += coordSmoothAlpha_ * (basePickupLY_ - smoothPickupLY_);
        smoothPickupRX_ += coordSmoothAlpha_ * (basePickupRX_ - smoothPickupRX_);
        smoothPickupRY_ += coordSmoothAlpha_ * (basePickupRY_ - smoothPickupRY_);

        // Slow Quadrature Lissajous Thermal Pickup Micro-Orbit + continuous drag tracking
        const float orbitDepth = 0.0015f + 0.0045f * baseBloom_ + 0.0075f * freezeEnv_;
        if (++orbitSubCounter_ >= 16)
        {
            orbitSubCounter_ = 0;
            const float dt16 = static_cast<float>(16.0 * phys_.k);
            thermalPhase1_ += static_cast<float>(2.0 * M_PI * 0.173) * dt16;
            thermalPhase2_ += static_cast<float>(2.0 * M_PI * 0.229) * dt16;
            if (thermalPhase1_ > static_cast<float>(2.0 * M_PI)) thermalPhase1_ -= static_cast<float>(2.0 * M_PI);
            if (thermalPhase2_ > static_cast<float>(2.0 * M_PI)) thermalPhase2_ -= static_cast<float>(2.0 * M_PI);

            orbitOx1_ = orbitDepth * std::sin(thermalPhase1_);
            orbitOy1_ = orbitDepth * std::cos(thermalPhase2_);
            orbitOx2_ = orbitDepth * std::cos(thermalPhase1_);
            orbitOy2_ = -orbitDepth * std::sin(thermalPhase2_);
        }

        livePickupLX_ = std::max(0.11f, std::min(0.89f, smoothPickupLX_ + orbitOx1_));
        livePickupLY_ = std::max(0.14f, std::min(0.86f, smoothPickupLY_ + orbitOy1_));
        livePickupRX_ = std::max(0.11f, std::min(0.89f, smoothPickupRX_ + orbitOx2_));
        livePickupRY_ = std::max(0.14f, std::min(0.86f, smoothPickupRY_ + orbitOy2_));

        if (std::abs(livePickupLX_ - appliedPickupLX_) > 1e-5f || std::abs(livePickupLY_ - appliedPickupLY_) > 1e-5f)
        {
            setPickupBilinear(pickupL_, livePickupLX_, livePickupLY_);
            appliedPickupLX_ = livePickupLX_;
            appliedPickupLY_ = livePickupLY_;
        }
        if (std::abs(livePickupRX_ - appliedPickupRX_) > 1e-5f || std::abs(livePickupRY_ - appliedPickupRY_) > 1e-5f)
        {
            setPickupBilinear(pickupR_, livePickupRX_, livePickupRY_);
            appliedPickupRX_ = livePickupRX_;
            appliedPickupRY_ = livePickupRY_;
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
        if (nlEnabled_ && nlGlobalCap_ > 1e-9f)
        {
            const float strainNorm = fastTanhScalar(nlGlobalGain_ * meanStrain);
            aLapEff += nlGlobalCap_ * strainNorm;
            lastStrainRatio_ = (strainNorm > lastStrainRatio_)
                             ? (0.75f * lastStrainRatio_ + 0.25f * strainNorm)
                             : (0.995f * lastStrainRatio_ + 0.005f * strainNorm);

            const float omega440 = static_cast<float>(2.0 * M_PI * 440.0);
            const float km2      = omega440 / static_cast<float>(phys_.kappa);
            const float dc2      = lastStrainRatio_ * static_cast<float>(0.78 * kC2NlHeadroom) * (1.0f - freezeEnv_);
            const float freqMul  = std::sqrt(1.0f + (dc2 * km2) / (omega440 * omega440));
            lastShimmerCents_    = 1200.0f * std::log2(std::max(1.0f, freqMul));
        }
        else
        {
            lastStrainRatio_  *= 0.99f;
            lastShimmerCents_ *= 0.99f;
        }

        // ---------------------------------------------------------------------
        // Pass 2: 8-wide unrolled Biharmonic + Berger (+ Optional Maxwell-Debye Bass Field)
        // ---------------------------------------------------------------------
        const float aC  = aCurr_;
        const float aP  = aPrev_;
        const float aBi = aBiharm_;
        const float aLp = aLapPrev_;

        if (anelasticActive_)
        {
            float* __restrict qBuf = qBass_.data();
            const float qA  = qAlpha_;
            const float q1A = qOneMinusAlpha_;
            const float cQ  = aBassQ_;

#if defined(TEPPANYAKI_USE_NEON)
            const float32x4_t vaC  = vdupq_n_f32(aC);
            const float32x4_t vaP  = vdupq_n_f32(aP);
            const float32x4_t vaBi = vdupq_n_f32(aBi);
            const float32x4_t vaLc = vdupq_n_f32(aLapEff);
            const float32x4_t vaLp = vdupq_n_f32(aLp);
            const float32x4_t vqA  = vdupq_n_f32(qA);
            const float32x4_t vq1A = vdupq_n_f32(q1A);
            const float32x4_t vcQ  = vdupq_n_f32(cQ);

            for (int y = 1; y < ny - 1; ++y)
            {
                const float* rowUC = uCurr + y * st;
                const float* rowUP = uPrev + y * st;
                const float* rowLC = lapCurr + y * st;
                const float* rowLU = rowLC - st;
                const float* rowLD = rowLC + st;
                const float* rowLP = lapPrev + y * st;
                float* rowQ        = qBuf + y * st;
                float* rowUN       = uNext + y * st;

                int x = 1;
                for (; x <= nx - 9; x += 8)
                {
                    const float32x4_t uc0 = vld1q_f32(rowUC + x);
                    const float32x4_t uc1 = vld1q_f32(rowUC + x + 4);
                    const float32x4_t up0 = vld1q_f32(rowUP + x);
                    const float32x4_t up1 = vld1q_f32(rowUP + x + 4);

                    const float32x4_t lc0 = vld1q_f32(rowLC + x);
                    const float32x4_t lc1 = vld1q_f32(rowLC + x + 4);
                    const float32x4_t bi0 = vmlsq_f32(vaddq_f32(vaddq_f32(vld1q_f32(rowLC + x - 1), vld1q_f32(rowLC + x + 1)),
                                                                vaddq_f32(vld1q_f32(rowLU + x),     vld1q_f32(rowLD + x))), lc0, vFour);
                    const float32x4_t bi1 = vmlsq_f32(vaddq_f32(vaddq_f32(vld1q_f32(rowLC + x + 3), vld1q_f32(rowLC + x + 5)),
                                                                vaddq_f32(vld1q_f32(rowLU + x + 4), vld1q_f32(rowLD + x + 4))), lc1, vFour);

                    const float32x4_t qn0 = vmlaq_f32(vmulq_f32(vqA, vld1q_f32(rowQ + x)),     vq1A, vsubq_f32(uc0, up0));
                    const float32x4_t qn1 = vmlaq_f32(vmulq_f32(vqA, vld1q_f32(rowQ + x + 4)), vq1A, vsubq_f32(uc1, up1));
                    vst1q_f32(rowQ + x,     qn0);
                    vst1q_f32(rowQ + x + 4, qn1);

                    float32x4_t un0 = vmulq_f32(vaC, uc0);
                    un0 = vmlaq_f32(un0, vaP,  up0);
                    un0 = vmlaq_f32(un0, vaBi, bi0);
                    un0 = vmlaq_f32(un0, vaLc, lc0);
                    un0 = vmlaq_f32(un0, vaLp, vld1q_f32(rowLP + x));
                    un0 = vmlaq_f32(un0, vcQ,  qn0);

                    float32x4_t un1 = vmulq_f32(vaC, uc1);
                    un1 = vmlaq_f32(un1, vaP,  up1);
                    un1 = vmlaq_f32(un1, vaBi, bi1);
                    un1 = vmlaq_f32(un1, vaLc, lc1);
                    un1 = vmlaq_f32(un1, vaLp, vld1q_f32(rowLP + x + 4));
                    un1 = vmlaq_f32(un1, vcQ,  qn1);

                    vst1q_f32(rowUN + x,     un0);
                    vst1q_f32(rowUN + x + 4, un1);
                }
                for (; x < nx - 1; ++x)
                {
                    const float uc = rowUC[x];
                    const float up = rowUP[x];
                    const float qn = qA * rowQ[x] + q1A * (uc - up);
                    rowQ[x] = qn;
                    const float lc = rowLC[x];
                    const float bi = rowLC[x - 1] + rowLC[x + 1] + rowLU[x] + rowLD[x] - 4.0f * lc;
                    rowUN[x] = aC * uc + aP * up + aBi * bi + aLapEff * lc + aLp * rowLP[x] + cQ * qn;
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
            const __m128 vqA  = _mm_set1_ps(qA);
            const __m128 vq1A = _mm_set1_ps(q1A);
            const __m128 vcQ  = _mm_set1_ps(cQ);

            for (int y = 1; y < ny - 1; ++y)
            {
                const float* rowUC = uCurr + y * st;
                const float* rowUP = uPrev + y * st;
                const float* rowLC = lapCurr + y * st;
                const float* rowLU = rowLC - st;
                const float* rowLD = rowLC + st;
                const float* rowLP = lapPrev + y * st;
                float* rowQ        = qBuf + y * st;
                float* rowUN       = uNext + y * st;

                int x = 1;
                for (; x <= nx - 9; x += 8)
                {
                    const __m128 uc0 = _mm_loadu_ps(rowUC + x);
                    const __m128 uc1 = _mm_loadu_ps(rowUC + x + 4);
                    const __m128 up0 = _mm_loadu_ps(rowUP + x);
                    const __m128 up1 = _mm_loadu_ps(rowUP + x + 4);

                    const __m128 lc0 = _mm_loadu_ps(rowLC + x);
                    const __m128 lc1 = _mm_loadu_ps(rowLC + x + 4);
                    const __m128 bi0 = _mm_sub_ps(_mm_add_ps(_mm_add_ps(_mm_loadu_ps(rowLC + x - 1), _mm_loadu_ps(rowLC + x + 1)),
                                                             _mm_add_ps(_mm_loadu_ps(rowLU + x),     _mm_loadu_ps(rowLD + x))),
                                                  _mm_mul_ps(lc0, vFour));
                    const __m128 bi1 = _mm_sub_ps(_mm_add_ps(_mm_add_ps(_mm_loadu_ps(rowLC + x + 3), _mm_loadu_ps(rowLC + x + 5)),
                                                             _mm_add_ps(_mm_loadu_ps(rowLU + x + 4), _mm_loadu_ps(rowLD + x + 4))),
                                                  _mm_mul_ps(lc1, vFour));

                    const __m128 qn0 = _mm_add_ps(_mm_mul_ps(vqA, _mm_loadu_ps(rowQ + x)),     _mm_mul_ps(vq1A, _mm_sub_ps(uc0, up0)));
                    const __m128 qn1 = _mm_add_ps(_mm_mul_ps(vqA, _mm_loadu_ps(rowQ + x + 4)), _mm_mul_ps(vq1A, _mm_sub_ps(uc1, up1)));
                    _mm_storeu_ps(rowQ + x,     qn0);
                    _mm_storeu_ps(rowQ + x + 4, qn1);

                    __m128 un0 = _mm_mul_ps(vaC, uc0);
                    un0 = _mm_add_ps(un0, _mm_mul_ps(vaP,  up0));
                    un0 = _mm_add_ps(un0, _mm_mul_ps(vaBi, bi0));
                    un0 = _mm_add_ps(un0, _mm_mul_ps(vaLc, lc0));
                    un0 = _mm_add_ps(un0, _mm_mul_ps(vaLp, _mm_loadu_ps(rowLP + x)));
                    un0 = _mm_add_ps(un0, _mm_mul_ps(vcQ,  qn0));

                    __m128 un1 = _mm_mul_ps(vaC, uc1);
                    un1 = _mm_add_ps(un1, _mm_mul_ps(vaP,  up1));
                    un1 = _mm_add_ps(un1, _mm_mul_ps(vaBi, bi1));
                    un1 = _mm_add_ps(un1, _mm_mul_ps(vaLc, lc1));
                    un1 = _mm_add_ps(un1, _mm_mul_ps(vaLp, _mm_loadu_ps(rowLP + x + 4)));
                    un1 = _mm_add_ps(un1, _mm_mul_ps(vcQ,  qn1));

                    _mm_storeu_ps(rowUN + x,     un0);
                    _mm_storeu_ps(rowUN + x + 4, un1);
                }
                for (; x < nx - 1; ++x)
                {
                    const float uc = rowUC[x];
                    const float up = rowUP[x];
                    const float qn = qA * rowQ[x] + q1A * (uc - up);
                    rowQ[x] = qn;
                    const float lc = rowLC[x];
                    const float bi = rowLC[x - 1] + rowLC[x + 1] + rowLU[x] + rowLD[x] - 4.0f * lc;
                    rowUN[x] = aC * uc + aP * up + aBi * bi + aLapEff * lc + aLp * rowLP[x] + cQ * qn;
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
                float* rowQ        = qBuf + y * st;
                float* rowUN       = uNext + y * st;

                for (int x = 1; x < nx - 1; ++x)
                {
                    const float uc = rowUC[x];
                    const float up = rowUP[x];
                    const float qn = qA * rowQ[x] + q1A * (uc - up);
                    rowQ[x] = qn;
                    const float lc = rowLC[x];
                    const float bi = rowLC[x - 1] + rowLC[x + 1] + rowLU[x] + rowLD[x] - 4.0f * lc;
                    rowUN[x] = aC * uc + aP * up + aBi * bi + aLapEff * lc + aLp * rowLP[x] + cQ * qn;
                }
                rowUN[0]      = 0.0f;
                rowUN[nx - 1] = 0.0f;
            }
#endif
        }
        else
        {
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
        }

        // ---------------------------------------------------------------------
        // Strategy A: Localized Near-Driver Conservative Cubic Von Karman Zone
        //             (Smoothly relaxed during Cryogenic Freeze to prevent FPUT pile-up)
        // ---------------------------------------------------------------------
        if (nlEnabled_ && nlLocalCap_ > 1e-9f)
        {
            applyLocalizedVonKarmanZone(uCurr, uNext, vkZoneL_);
            if (stereoDriveBlend_ > 0.01f)
                applyLocalizedVonKarmanZone(uCurr, uNext, vkZoneR_);
        }

        // ---------------------------------------------------------------------
        // Localized Moving-Coil Driver Excitation (Smooth Mono <-> Dual Blend, Gated when Frozen)
        // ---------------------------------------------------------------------
        if (forceScale_ > 1e-12f)
        {
            const float monoForce = forceScale_ * (0.5f * (inL + inR));
            const float stForceL  = forceScale_ * (0.585f * inL);
            const float stForceR  = forceScale_ * (0.585f * inR);
            const float b         = stereoDriveBlend_;
            injectDriverPatch(uNext, driverPatchL_, (1.0f - b) * monoForce + b * stForceL);
            if (b > 1e-4f)
                injectDriverPatch(uNext, driverPatchR_, b * stForceR);
        }

        // ---------------------------------------------------------------------
        // Smoothed Bilinear Stereo Piezo Velocity + Bending-Curvature Strain Pickups
        // ---------------------------------------------------------------------
        const float uNextL = readBilinear(uNext, pickupL_);
        const float uCurrL = readBilinear(uCurr, pickupL_);
        const float uNextR = readBilinear(uNext, pickupR_);
        const float uCurrR = readBilinear(uCurr, pickupR_);

        float wetL = (uNextL - uCurrL) * smoothVelReadout_;
        float wetR = (uNextR - uCurrR) * smoothVelReadout_;

        if (std::abs(smoothCurvReadout_) > 1e-9f)
        {
            const float lapCurrL = readBilinear(lapCurr, pickupL_);
            const float lapPrevL = readBilinear(lapPrev, pickupL_);
            const float lapCurrR = readBilinear(lapCurr, pickupR_);
            const float lapPrevR = readBilinear(lapPrev, pickupR_);

            // Surface bending-strain rate: -d/dt(nabla^2 u) emphasizes crisp flexural whip
            wetL -= (lapCurrL - lapPrevL) * smoothCurvReadout_;
            wetR -= (lapCurrR - lapPrevR) * smoothCurvReadout_;
        }

        outWetL = wetL;
        outWetR = wetR;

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

    void captureSnapshot(WavefieldSnapshot& snap,
                         float decayTime,
                         bool damperBrake,
                         bool freeze,
                         float duckRedDb,
                         bool sleeping) const noexcept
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

        // Map 0.15..20s log-perceptually onto 0..38 mm EMT motorized damper pad travel
        const float normPad = std::min(1.0f, std::log2(1.0f + std::max(0.0f, decayTime)) / std::log2(21.0f));

        snap.gridNx          = nx;
        snap.gridNy          = ny;
        snap.physLx          = static_cast<float>(phys_.lx);
        snap.physLy          = static_cast<float>(phys_.ly);
        snap.physThickMm     = static_cast<float>(phys_.thickness * 1000.0);
        snap.kappa           = static_cast<float>(phys_.kappa);
        snap.estModes20k     = phys_.estModes20k;
        snap.strainPct       = sleeping ? 0.0f : std::min(100.0f, lastStrainRatio_ * 100.0f);
        snap.shimmerCents    = sleeping ? 0.0f : lastShimmerCents_;
        snap.damperGapMm     = damperBrake ? 0.0f : (freeze ? 38.0f : (38.0f * normPad));
        snap.duckReductionDb = duckRedDb;
        snap.livePickupLX    = livePickupLX_;
        snap.livePickupLY    = livePickupLY_;
        snap.livePickupRX    = livePickupRX_;
        snap.livePickupRY    = livePickupRY_;
        snap.isSleeping      = sleeping;
        snap.isFrozen        = freeze && !damperBrake;
    }

    const DerivedPhysics& getPhysics() const noexcept { return phys_; }
    float getStrainRatio() const noexcept { return lastStrainRatio_; }
    float getEnergyEnvelope() const noexcept { return energyEnv_; }

private:
    static constexpr int kPatchRadius = 4;
    static constexpr int kPatchWidth  = 2 * kPatchRadius + 1;
    static constexpr int kVkRadius    = 6;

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

        for (int y = zone.y0; y <= zone.y1; ++y)
        {
            const float* rC = uCurr + y * st;
            const float* rU = rC - st;
            const float* rD = rC + st;
            float* rN       = uNext + y * st;

            float fxPrev = 0.0f;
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
        const double k     = phys_.k;
        const double h2    = phys_.h * phys_.h;
        const double unFrz = std::max(0.0, 1.0 - static_cast<double>(freezeEnv_));

        // Soft FPUT / RMS energy ceiling guard during infinite Cryogenic Freeze
        double freezeSafetySigma = 0.0;
        if (freezeEnv_ > 0.5f && energyEnv_ > 0.42f)
            freezeSafetySigma = static_cast<double>(energyEnv_ - 0.42f) * 4.0;

        // C^1-continuous Debye (signedDelta >= 0) <-> Maxwell (signedDelta < 0) crossing at BASS x = 1.00
        const bool isDebye = (smoothSignedDeltaBass_ >= 0.0);
        const double baseVisc = isDebye ? smoothGammaMid0_ : smoothGammaLow_;
        const double absDelta = std::abs(smoothSignedDeltaBass_);

        const double sigmaVisc = baseVisc * unFrz + freezeSafetySigma + static_cast<double>(brakeEnv_) * 85.0;
        const double sigma1MinFrz = 1.2e-7 * static_cast<double>(freezeEnv_);
        const double sigma1 = std::min(phys_.sigma1Max,
                                       std::max(sigma1MinFrz, smoothSigma1_ * unFrz) + static_cast<double>(brakeEnv_) * 0.50 * phys_.sigma1Max);

        const double denom = 1.0 + sigmaVisc * k;
        double aC = 2.0 / denom;
        double aP = -(1.0 - sigmaVisc * k) / denom;

        const bool wantAnelastic = (absDelta > 1.0e-3 && unFrz > 0.005);
        if (wantAnelastic)
        {
            if (!anelasticActive_)
            {
                const size_t activeFloats = static_cast<size_t>(std::min<int>(kMaxBufferFloats, phys_.stride * phys_.ny));
                std::fill_n(qBass_.data(), activeFloats, 0.0f);
            }
            anelasticActive_ = true;
            const double gAnel = (2.0 * absDelta * unFrz * k) / denom;
            if (isDebye)
            {
                aBassQ_ = static_cast<float>(-gAnel);
            }
            else
            {
                aC -= gAnel;
                aP += gAnel;
                aBassQ_ = static_cast<float>(+gAnel);
            }
        }
        else
        {
            anelasticActive_ = false;
            aBassQ_ = 0.0f;
        }

        aCurr_       = static_cast<float>(aC);
        aPrev_       = static_cast<float>(aP);
        const double mu = (phys_.kappa * k) / h2;
        aBiharm_     = static_cast<float>(-(mu * mu) / denom);
        aLapCurr_    = static_cast<float>(((smoothC2_ * k * k + 2.0 * sigma1 * k) / h2) / denom);
        aLapPrev_    = static_cast<float>((-2.0 * sigma1 * k / h2) / denom);
        forceScale_  = static_cast<float>((baseForceMul_ * unFrz) / denom);
        nlGlobalCap_ = static_cast<float>((baseNlGlobalCap_ * unFrz) / denom);
        nlLocalCap_  = static_cast<float>((baseNlLocalCap_ * unFrz) / denom);
    }

    inline void rebuildDriverPatches(float drvX, float drvY) noexcept
    {
        builtDriverX_ = drvX;
        builtDriverY_ = drvY;
        buildLocalizedDriverPatch(driverPatchL_, vkZoneL_, drvX, drvY);
        const float dxR = std::max(0.12f, std::min(0.88f, 1.0f - drvX));
        const float dyR = std::max(0.15f, std::min(0.85f, 1.0f - 0.85f * drvY + 0.08f));
        buildLocalizedDriverPatch(driverPatchR_, vkZoneR_, dxR, dyR);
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
    std::vector<float> qBass_;
    int curIdx_ = 0, prevIdx_ = 1, nextIdx_ = 2;
    int curLapIdx_ = 0, prevLapIdx_ = 1;

    double targetC2_              = 178.34, smoothC2_              = 178.34;
    double targetGammaMid0_       = 2.15,   smoothGammaMid0_       = 2.15;
    double targetGammaLow_        = 2.05,   smoothGammaLow_        = 2.05;
    double targetSignedDeltaBass_ = 0.0,    smoothSignedDeltaBass_ = 0.0;
    bool   anelasticActive_       = false;
    bool   hasStepped_            = false;
    float  qAlpha_                = 0.90f;
    float  qOneMinusAlpha_        = 0.10f;
    float  aBassQ_                = 0.0f;
    float  paramSmoothAlpha_      = 0.01f;
    float  coordSmoothAlpha_      = 0.015f;

    double baseSigma1_      = 0.0001, smoothSigma1_ = 0.0001;
    double baseForceMul_    = 1.0;
    double baseNlGlobalCap_ = 0.0;
    double baseNlLocalCap_  = 0.0;

    float aCurr_             = 1.999f;
    float aPrev_             = -0.999f;
    float aBiharm_           = -0.02f;
    float aLapCurr_          = 0.002f;
    float aLapPrev_          = -0.001f;
    float forceScale_        = 1.0f;
    float velReadoutScale_   = 1.0f;
    float velTiltComp_       = 1.0f;
    float curvReadoutScale_  = 0.0f;
    float targetVelReadout_  = 1.0f, smoothVelReadout_  = 1.0f;
    float targetCurvReadout_ = 0.0f, smoothCurvReadout_ = 0.0f;

    float brakeTarget_      = 0.0f;
    float brakeEnv_         = 0.0f;
    float freezeTarget_     = 0.0f;
    float freezeEnv_        = 0.0f;

    float basePickupLX_    = 0.68f, basePickupLY_    = 0.29f;
    float basePickupRX_    = 0.24f, basePickupRY_    = 0.74f;
    float smoothPickupLX_  = 0.68f, smoothPickupLY_  = 0.29f;
    float smoothPickupRX_  = 0.24f, smoothPickupRY_  = 0.74f;
    float livePickupLX_    = 0.68f, livePickupLY_    = 0.29f;
    float livePickupRX_    = 0.24f, livePickupRY_    = 0.74f;
    float appliedPickupLX_ = -1.0f, appliedPickupLY_ = -1.0f;
    float appliedPickupRX_ = -1.0f, appliedPickupRY_ = -1.0f;
    float orbitOx1_ = 0.0f, orbitOy1_ = 0.0f, orbitOx2_ = 0.0f, orbitOy2_ = 0.0f;

    float targetDriverX_     = 0.37f, targetDriverY_   = 0.43f;
    float smoothDriverX_     = 0.37f, smoothDriverY_   = 0.43f;
    float builtDriverX_      = -1.0f, builtDriverY_    = -1.0f;
    float targetStereoBlend_ = 0.0f,  stereoDriveBlend_= 0.0f;

    float baseBloom_     = 0.12f;
    float thermalPhase1_ = 0.0f, thermalPhase2_ = 1.15f;
    int   orbitSubCounter_ = 0;

    bool  nlEnabled_          = false;
    float nlGlobalCap_        = 0.0f;
    float nlLocalCap_         = 0.0f;
    float nlGlobalGain_       = 0.0f, targetNlGlobalGain_ = 0.0f;
    float nlLocalGain_        = 0.0f, targetNlLocalGain_  = 0.0f;
    float lastStrainRatio_    = 0.0f;
    float lastShimmerCents_   = 0.0f;
    float energyEnv_          = 0.0f;

    bool         trueStereo_ = false;
    DriverPatch  driverPatchL_{};
    DriverPatch  driverPatchR_{};
    VkImpactZone vkZoneL_{};
    VkImpactZone vkZoneR_{};
    BilinearTap  pickupL_{};
    BilinearTap  pickupR_{};
};

} // namespace TeppanyakiDSP
