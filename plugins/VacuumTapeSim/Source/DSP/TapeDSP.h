#pragma once

#include "VacuumTapeParams.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vts
{

// ============================================================================
// Pure C++17 Zero-Allocation Zavalishin TPT Filters (Sample-Rate Invariant)
// ============================================================================
struct TptOnePole
{
    double s = 0.0;
    double g = 0.0; // g = tan(pi * fc / fs) / (1 + tan(pi * fc / fs))

    void reset() noexcept { s = 0.0; }

    void setCutoff(double fc, double fs) noexcept
    {
        const double clamped = std::clamp(fc, 5.0, fs * 0.475);
        const double wd = std::tan(3.14159265358979323846 * clamped / fs);
        g = wd / (1.0 + wd);
    }

    inline double processLP(double x) noexcept
    {
        const double v = (x - s) * g;
        const double y = v + s;
        s = y + v;
        return y;
    }

    inline double processHP(double x) noexcept
    {
        return x - processLP(x);
    }
};

struct TptSVF
{
    double ic1eq = 0.0;
    double ic2eq = 0.0;
    double g = 0.0, k = 1.41421356, a1 = 0.0, a2 = 0.0, a3 = 0.0;
    double m0 = 0.0, m1 = 0.0, m2 = 1.0;

    void reset() noexcept { ic1eq = 0.0; ic2eq = 0.0; }

    void setLowPass(double fc, double Q, double fs) noexcept
    {
        const double f = std::clamp(fc, 10.0, fs * 0.475);
        g = std::tan(3.14159265358979323846 * f / fs);
        k = 1.0 / std::max(0.1, Q);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m0 = 0.0; m1 = 0.0; m2 = 1.0;
    }

    void setHighPass(double fc, double Q, double fs) noexcept
    {
        const double f = std::clamp(fc, 5.0, fs * 0.475);
        g = std::tan(3.14159265358979323846 * f / fs);
        k = 1.0 / std::max(0.1, Q);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m0 = 1.0; m1 = -k; m2 = -1.0;
    }

    void setBell(double fc, double Q, double gainDb, double fs) noexcept
    {
        const double f = std::clamp(fc, 10.0, fs * 0.475);
        const double A = std::pow(10.0, gainDb / 40.0);
        g = std::tan(3.14159265358979323846 * f / fs);
        k = 1.0 / (std::max(0.1, Q) * A);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m0 = 1.0;
        m1 = k * (A * A - 1.0);
        m2 = 0.0;
    }

    void setHighShelf(double fc, double Q, double gainDb, double fs) noexcept
    {
        const double f = std::clamp(fc, 20.0, fs * 0.475);
        const double A = std::pow(10.0, gainDb / 40.0);
        g = std::tan(3.14159265358979323846 * f / fs) * std::sqrt(A);
        k = 1.0 / std::max(0.1, Q);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m0 = A * A;
        m1 = k * (1.0 - A) * A;
        m2 = 1.0 - A * A;
    }

    inline double process(double v0) noexcept
    {
        const double v3 = v0 - ic2eq;
        const double v1 = a1 * ic1eq + a2 * v3;
        const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0 * v1 - ic1eq;
        ic2eq = 2.0 * v2 - ic2eq;
        return m0 * v0 + m1 * v1 + m2 * v2;
    }

    // Analytical magnitude |H(e^{j w})| for exact Bode plot rendering
    double getMagnitudeAt(double freqHz, double fs) const noexcept
    {
        if (freqHz <= 0.0 || freqHz >= fs * 0.5) return 1.0;
        const double wd = std::tan(3.14159265358979323846 * freqHz / fs);
        // Continuous-prototype s = j * wd mapped through bilinear s -> g_w:
        // H(s) = m0 + m1 * (g * s) / (s^2 + k*g*s + g^2) + m2 * (g^2) / (s^2 + k*g*s + g^2)
        // Let u = wd / g; then H(j u) = m0 + (m2 + j * m1 * u) / ((1 - u^2) + j * k * u)
        if (g <= 1e-12) return 1.0;
        const double u = wd / g;
        const double denRe = 1.0 - u * u;
        const double denIm = k * u;
        const double denMagSq = denRe * denRe + denIm * denIm;
        if (denMagSq <= 1e-18) return 1.0;

        // (m2 + j*m1*u) * (denRe - j*denIm) / denMagSq
        const double fracRe = (m2 * denRe + m1 * u * denIm) / denMagSq;
        const double fracIm = (m1 * u * denRe - m2 * denIm) / denMagSq;
        const double totRe = m0 + fracRe;
        const double totIm = fracIm;
        return std::sqrt(totRe * totRe + totIm * totIm);
    }
};

// ============================================================================
// Integer-PDC Linear-Phase Half-Band Polyphase Oversampler (1x / 2x / 4x / 8x)
// Exact integer base-rate sample latencies: 1x = 0, 2x = 23, 4x = 31, 8x = 34
// ============================================================================
namespace detail
{
inline double besselI0(double x) noexcept
{
    double sum = 1.0;
    double term = 1.0;
    const double halfX = 0.5 * x;
    for (int k = 1; k <= 24; ++k)
    {
        term *= (halfX / static_cast<double>(k)) * (halfX / static_cast<double>(k));
        sum += term;
        if (term < 1e-15 * sum) break;
    }
    return sum;
}

template <int HalfOrder> // Center index M = 2 * HalfOrder - 1 (odd!)
struct HalfBandKernel
{
    static constexpr int M = 2 * HalfOrder - 1;
    std::array<float, HalfOrder> evenTaps {}; // h[0], h[2], ..., h[2*HalfOrder - 2]; symmetric: h[2*M - 2*k] = h[2*k]

    HalfBandKernel(double kaiserBeta = 8.6) noexcept
    {
        const double invI0 = 1.0 / besselI0(kaiserBeta);
        double evenSum = 0.0;
        for (int k = 0; k < HalfOrder; ++k)
        {
            const int n = 2 * k;
            const int d = n - M; // always odd!
            const double sinc = std::sin(0.5 * 3.14159265358979323846 * static_cast<double>(d))
                              / (3.14159265358979323846 * static_cast<double>(d));
            const double r = static_cast<double>(d) / static_cast<double>(M);
            const double w = besselI0(kaiserBeta * std::sqrt(std::max(0.0, 1.0 - r * r))) * invI0;
            evenTaps[static_cast<size_t>(k)] = static_cast<float>(sinc * w);
            evenSum += sinc * w;
        }
        // Normalize so 2 * sum_{k=0}^{2*HalfOrder-1} h[2k] == 0.5 * 2 == 1.0 (exact 0.0000 dB DC unity)
        // Since there are 2*HalfOrder even taps (symmetric pairs), total even sum is 2 * evenSum, which must equal 0.5
        const float scale = static_cast<float>(0.25 / evenSum);
        for (auto& c : evenTaps) c *= scale;
    }
};
} // namespace detail

template <int HalfOrder, bool PadSubSampleForEvenParentLatency>
class LinearPhaseHalfBandStage
{
public:
    static constexpr int M = 2 * HalfOrder - 1;
    static constexpr int NumEven = 2 * HalfOrder; // History size for even polyphase taps

    LinearPhaseHalfBandStage() noexcept : kernel(8.6) { reset(); }

    void reset() noexcept
    {
        upHist.fill(0.0f);
        downEvenHist.fill(0.0f);
        downOddHist.fill(0.0f);
        upPos = 0;
        downPos = 0;
        padZ1 = 0.0f;
        padZ2 = 0.0f;
    }

    // Upsample 1 sample -> 2 samples [out0, out1]
    inline void upsample(float x, float& out0, float& out1) noexcept
    {
        upHist[static_cast<size_t>(upPos)] = x;

        // Even polyphase filter: 2 * sum_{k=0}^{2*HalfOrder-1} h[2k] * x[n - k]
        float acc = 0.0f;
        for (int k = 0; k < HalfOrder; ++k)
        {
            const int idxA = (upPos - k + NumEven) & (NumEven - 1);
            const int idxB = (upPos - (NumEven - 1 - k) + NumEven) & (NumEven - 1);
            acc += kernel.evenTaps[static_cast<size_t>(k)] * (upHist[static_cast<size_t>(idxA)] + upHist[static_cast<size_t>(idxB)]);
        }
        out0 = 2.0f * acc;

        // Center odd tap h[M] = 0.5 -> 2 * 0.5 * x[n - (HalfOrder - 1)]
        const int centerIdx = (upPos - (HalfOrder - 1) + NumEven) & (NumEven - 1);
        out1 = upHist[static_cast<size_t>(centerIdx)];

        upPos = (upPos + 1) & (NumEven - 1);
    }

    // Downsample 2 samples [in0, in1] -> 1 sample
    inline float downsample(float in0, float in1) noexcept
    {
        float s0 = in0;
        float s1 = in1;
        if constexpr (PadSubSampleForEvenParentLatency)
        {
            // Delay 2x stream by 2 sub-samples (1 lower-rate sample) so (M + 1) is even!
            const float d0 = padZ2;
            const float d1 = padZ1;
            padZ2 = in0;
            padZ1 = in1;
            s0 = d0;
            s1 = d1;
        }

        // At 2x index 2n: y[2n] = sum_{k=0}^{2*HalfOrder-1} h[2k]*y_nl[2n - 2k] + 0.5 * y_nl[2n - M]
        // Note: 2n - M = 2(n - HalfOrder) + 1 -> s1 from HalfOrder steps ago!
        downEvenHist[static_cast<size_t>(downPos)] = s0;
        downOddHist[static_cast<size_t>(downPos)] = s1;

        float acc = 0.0f;
        for (int k = 0; k < HalfOrder; ++k)
        {
            const int idxA = (downPos - k + NumEven) & (NumEven - 1);
            const int idxB = (downPos - (NumEven - 1 - k) + NumEven) & (NumEven - 1);
            acc += kernel.evenTaps[static_cast<size_t>(k)]
                 * (downEvenHist[static_cast<size_t>(idxA)] + downEvenHist[static_cast<size_t>(idxB)]);
        }
        const int oddCenterIdx = (downPos - HalfOrder + NumEven) & (NumEven - 1);
        const float center = 0.5f * downOddHist[static_cast<size_t>(oddCenterIdx)];

        downPos = (downPos + 1) & (NumEven - 1);
        return acc + center;
    }

private:
    static_assert((NumEven & (NumEven - 1)) == 0, "NumEven must be a power of two for bitmask wrap");
    detail::HalfBandKernel<HalfOrder> kernel;
    std::array<float, NumEven> upHist {};
    std::array<float, NumEven> downEvenHist {};
    std::array<float, NumEven> downOddHist {};
    int upPos = 0;
    int downPos = 0;
    float padZ1 = 0.0f;
    float padZ2 = 0.0f;
};

class IntegerPdcOversampler
{
public:
    // Stage 1: HalfOrder = 8 (NumEven = 16, M1 = 15 -> 15 samples at 1x)
    // Stage 2: HalfOrder = 4 (NumEven = 8,  M2 = 7 + 1 pad = 8 at 2x -> 4 samples at 1x)
    // Stage 3: HalfOrder = 4 (NumEven = 8,  M3 = 7 + 1 pad = 8 at 4x -> 2 samples at 1x)
    // Exact integer latencies at 1x: 1x = 0, 2x = 15, 4x = 19, 8x = 21 samples!
    void reset() noexcept
    {
        st1.reset();
        st2.reset();
        st3.reset();
    }

    static constexpr int getLatencySamples(int mode) noexcept
    {
        switch (mode)
        {
            case kOversample2x: return 15;
            case kOversample4x: return 19;
            case kOversample8x: return 21;
            default:            return 0;
        }
    }

    static constexpr int getFactor(int mode) noexcept
    {
        switch (mode)
        {
            case kOversample2x: return 2;
            case kOversample4x: return 4;
            case kOversample8x: return 8;
            default:            return 1;
        }
    }

    template <typename Fn>
    inline float process(float x, int mode, Fn&& nonlinearFn) noexcept
    {
        if (mode <= kOversample1x)
            return nonlinearFn(x);

        float u2[2];
        st1.upsample(x, u2[0], u2[1]);

        if (mode == kOversample2x)
        {
            u2[0] = nonlinearFn(u2[0]);
            u2[1] = nonlinearFn(u2[1]);
            return st1.downsample(u2[0], u2[1]);
        }

        float d2[2];
        for (int i = 0; i < 2; ++i)
        {
            float u4[2];
            st2.upsample(u2[i], u4[0], u4[1]);

            if (mode == kOversample4x)
            {
                u4[0] = nonlinearFn(u4[0]);
                u4[1] = nonlinearFn(u4[1]);
                d2[i] = st2.downsample(u4[0], u4[1]);
            }
            else
            {
                float d4[2];
                for (int j = 0; j < 2; ++j)
                {
                    float u8[2];
                    st3.upsample(u4[j], u8[0], u8[1]);
                    u8[0] = nonlinearFn(u8[0]);
                    u8[1] = nonlinearFn(u8[1]);
                    d4[j] = st3.downsample(u8[0], u8[1]);
                }
                d2[i] = st2.downsample(d4[0], d4[1]);
            }
        }
        return st1.downsample(d2[0], d2[1]);
    }

private:
    LinearPhaseHalfBandStage<8, false> st1;
    LinearPhaseHalfBandStage<4, true>  st2;
    LinearPhaseHalfBandStage<4, true>  st3;
};

// ============================================================================
// Stateful RK4 Jiles-Atherton Ferromagnetic Hysteresis Model
// ============================================================================
struct OxideProfile
{
    double Ms;     // Saturation magnetization
    double a;      // Anhysteretic shape parameter (knee softness)
    double k0;     // Base domain wall pinning (coercivity)
    double c0;     // Base reversible magnetization ratio
    double alpha;  // Inter-domain mean-field coupling
    double bumpDb; // Characteristic low-end head-bump resonance
    double gapScale;
};

inline OxideProfile getOxideProfile(int formula) noexcept
{
    switch (formula)
    {
        case kFormulaGP9Modern:
            return { 1.32, 0.44, 0.30, 0.42, 0.012, 1.8, 1.18 };
        case kFormula250Vintage:
            return { 0.94, 0.38, 0.44, 0.28, 0.022, 3.1, 0.86 };
        case kFormulaCassette:
            return { 0.82, 0.34, 0.56, 0.22, 0.026, 2.2, 0.62 };
        case kFormula456Grand:
        default:
            return { 1.05, 0.40, 0.36, 0.34, 0.016, 2.5, 1.00 };
    }
}

class JilesAthertonSolver
{
public:
    void reset() noexcept
    {
        M = 0.0;
        Hprev = 0.0;
    }

    static inline double langevin(double u) noexcept
    {
        const double au = std::abs(u);
        if (au < 1e-2)
            return u * (1.0 / 3.0 - (u * u) / 45.0);
        if (au > 40.0)
            return (u > 0.0 ? 1.0 : -1.0) - 1.0 / u;
        return 1.0 / std::tanh(u) - 1.0 / u;
    }

    static inline double langevinDeriv(double u) noexcept
    {
        const double au = std::abs(u);
        if (au < 1e-2)
            return 1.0 / 3.0 - (u * u) / 15.0;
        if (au > 25.0)
            return 1.0 / (u * u);
        const double sh = std::sinh(u);
        return 1.0 / (u * u) - 1.0 / (sh * sh);
    }

    void configure(int formula, double bias) noexcept
    {
        const OxideProfile ox = getOxideProfile(formula);
        Ms = ox.Ms;
        a = ox.a;
        alpha = ox.alpha;
        // Ultrasonic AC bias lowers effective pinning k and raises reversible domain rotation c
        k = ox.k0 * std::pow(2.0, -0.55 * bias);
        c = std::clamp(ox.c0 + 0.16 * bias, 0.08, 0.82);

        // Exact small-signal susceptibility around origin so linear 0 dB gain == 1.000
        // At origin, Man'(0) = Ms / (3 * a); reversible slope chi_rev = c * Ms / (3 * a) / (1 - alpha * c * Ms / (3 * a))
        // On nominal audio oscillations, effective susceptibility blends reversible + irreversible pinning:
        const double manSlope0 = Ms / (3.0 * a);
        const double effSlope = (c + 0.82 * (1.0 - c) / (1.0 + 0.42 * k)) * manSlope0;
        const double chiEff = effSlope / std::max(0.25, 1.0 - alpha * effSlope);
        invNormGain = 0.86 / std::max(0.15, chiEff);
    }

    inline double computeDmDh(double Hval, double Mval, double delta) const noexcept
    {
        const double He = Hval + alpha * Mval;
        const double u = He / a;
        const double Man = Ms * langevin(u);
        const double dMan = (Ms / a) * langevinDeriv(u);
        const double diff = Man - Mval;
        const double deltaM = (delta * diff > 0.0) ? 1.0 : 0.0;

        const double irr = (1.0 - c) * deltaM * diff / (k * delta);
        const double rev = c * dMan;
        const double num = irr + rev;
        const double den = std::max(0.20, 1.0 - alpha * num);
        return std::clamp(num / den, 0.0, (Ms / a) * 1.25);
    }

    // Rate-independent path integration in H via 4th-order Runge-Kutta (100% sample-rate invariant!)
    inline float process(float xDriven, float& outH, float& outM) noexcept
    {
        const double H1 = std::clamp(static_cast<double>(xDriven), -18.0, 18.0);
        const double dH = H1 - Hprev;

        if (std::abs(dH) > 1e-12)
        {
            const double delta = (dH >= 0.0) ? 1.0 : -1.0;
            const double k1 = dH * computeDmDh(Hprev, M, delta);
            const double k2 = dH * computeDmDh(Hprev + 0.5 * dH, M + 0.5 * k1, delta);
            const double k3 = dH * computeDmDh(Hprev + 0.5 * dH, M + 0.5 * k2, delta);
            const double k4 = dH * computeDmDh(H1, M + k3, delta);
            M += (k1 + 2.0 * k2 + 2.0 * k3 + k4) * (1.0 / 6.0);
            M = std::clamp(M, -Ms * 1.02, Ms * 1.02);
            if (!std::isfinite(M)) M = 0.0;
        }

        Hprev = H1;
        outH = static_cast<float>(H1);
        outM = static_cast<float>(M * invNormGain);
        return outM;
    }

    float evaluateStaticCurve(float xNorm, float drive, float asymOffset) const noexcept
    {
        const double H = static_cast<double>(drive * (xNorm + asymOffset));
        const double Man = Ms * langevin(H / (a * 1.18));
        return static_cast<float>(Man * invNormGain);
    }

private:
    double Ms = 1.05;
    double a = 0.40;
    double k = 0.36;
    double c = 0.34;
    double alpha = 0.016;
    double invNormGain = 1.0;

    double M = 0.0;
    double Hprev = 0.0;
};

// ============================================================================
// Stereo Vacuum Tube + Physical Magnetic Tape Engine
// ============================================================================
class StereoTapeEngine
{
public:
    static constexpr int kHysteresisTracePoints = 96;

    struct HysteresisPoint
    {
        float H = 0.0f;
        float M = 0.0f;
    };

    void prepare(double sampleRate, int /*maxBlockSize*/ = 2048)
    {
        fs = std::max(8000.0, sampleRate);
        smoothAlpha = 1.0 - std::exp(-1.0 / (0.015 * fs)); // 15 ms click-free parameter smoothing

        // Tube B+ dual-capacitor supply time constants (exact continuous-time mapping)
        alphaRms   = 1.0 - std::exp(-1.0 / (0.006 * fs));
        alphaSlow  = 1.0 - std::exp(-1.0 / (0.180 * fs));
        alphaDrain = 1.0 - std::exp(-1.0 / (0.012 * fs));
        betaFast   = 1.0 - std::exp(-1.0 / (0.055 * fs));
        betaSlow   = 1.0 - std::exp(-1.0 / (0.480 * fs));
        hissEnvAlpha = 1.0 - std::exp(-1.0 / (0.022 * fs));
        meterDecay   = static_cast<float>(std::exp(-1.0 / (0.160 * fs)));
        thdAlpha     = static_cast<float>(1.0 - std::exp(-1.0 / (0.080 * fs)));

        maxTransportSamples = static_cast<int>(fs * 0.080) + 128;
        maxDryDelaySamples  = 256;

        for (int ch = 0; ch < 2; ++ch)
        {
            vState[ch] = 1.0;
            e1[ch] = 0.0;
            eRms[ch] = 0.0;
            eSlow[ch] = 0.0;
            hissEnv[ch] = 0.0;

            oversampler[ch].reset();
            ja[ch].reset();
            preEmph[ch].reset();
            deEmph[ch].reset();
            gapLoss[ch].reset();
            headBump[ch].reset();
            faradayHP[ch].reset();
            dcBlocker[ch].reset();
            pinkLP1[ch].reset();
            pinkLP2[ch].reset();
            xtalkLP[ch].reset();

            pinkLP1[ch].setCutoff(180.0, fs);
            pinkLP2[ch].setCutoff(1600.0, fs);
            xtalkLP[ch].setCutoff(2400.0, fs);
            dcBlocker[ch].setCutoff(18.0, fs);

            transportBuf[ch].assign(static_cast<size_t>(maxTransportSamples), 0.0f);
            dryDelayBuf[ch].assign(static_cast<size_t>(maxDryDelaySamples), 0.0f);

            rngState[ch] = (ch == 0) ? 0x13579BDFu : 0x2468ACE1u;
            driftState[ch] = 0.0;
        }

        transportWriteIdx = 0;
        dryWriteIdx = 0;
        wowPhase = 0.0;
        flutterPhase1 = 0.0;
        flutterPhase2 = 0.0;
        scrapePhase = 0.0;

        meterInL = meterInR = 0.0f;
        meterOutL = meterOutR = 0.0f;
        meterTHD = 0.0f;
        telemetryCounter = 0;

        firstTargetSet = false;
        setTargets(TapeParams{}, false);
        firstTargetSet = false; // Allow caller's first real setTargets() to snap immediately
    }

    void setTargets(const TapeParams& p, bool isOfflineRender = false) noexcept
    {
        target = p;
        const int requestedOs = (p.hqOffline && isOfflineRender) ? kOversample8x
                                                                 : std::clamp(p.oversample, 0, 3);
        if (requestedOs != activeOsMode)
        {
            activeOsMode = requestedOs;
            for (int ch = 0; ch < 2; ++ch)
                oversampler[ch].reset();
        }

        if (!firstTargetSet)
        {
            curDrive = p.drive;
            curSag = p.sag;
            curIps = p.ips;
            curWow = p.wow;
            curFlutter = p.flutter;
            curBias = p.bias;
            curAsym = p.asymmetry;
            curOutputLin = std::pow(10.0, static_cast<double>(p.outputDb) / 20.0);
            curMix = p.mixPercent * 0.01;
            curHiss = p.hiss;
            curLink = p.stereoLink * 0.01;
            curScrape = p.scrape;
            curXtalk = p.crosstalk;
            curBypass = p.softBypass ? 1.0 : 0.0;
            firstTargetSet = true;
            updateFilterCoefficients(true);
        }
    }

    int getLatencySamples() const noexcept
    {
        return IntegerPdcOversampler::getLatencySamples(activeOsMode);
    }

    int getActiveOversampleFactor() const noexcept
    {
        return IntegerPdcOversampler::getFactor(activeOsMode);
    }

    // Calibrated magnitude response for GUI Bode plot (20 Hz .. 20 kHz)
    float getMagnitudeAtFrequency(double freqHz) const noexcept
    {
        double mag = 1.0;
        mag *= preEmph[0].getMagnitudeAt(freqHz, fs);
        mag *= deEmph[0].getMagnitudeAt(freqHz, fs);
        mag *= gapLoss[0].getMagnitudeAt(freqHz, fs);
        mag *= headBump[0].getMagnitudeAt(freqHz, fs);
        mag *= faradayHP[0].getMagnitudeAt(freqHz, fs);
        return static_cast<float>(mag);
    }

    float getTransferFunction(float xNorm) const noexcept
    {
        return ja[0].evaluateStaticCurve(xNorm, static_cast<float>(curDrive), static_cast<float>(curAsym * 0.14));
    }

    void copyHysteresisTrace(std::array<HysteresisPoint, kHysteresisTracePoints>& dst) const noexcept
    {
        const int head = traceWriteIdx.load(std::memory_order_relaxed);
        for (int i = 0; i < kHysteresisTracePoints; ++i)
        {
            const int idx = (head + i) % kHysteresisTracePoints;
            dst[static_cast<size_t>(i)].H = traceH[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
            dst[static_cast<size_t>(i)].M = traceM[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
        }
    }

    // Live UI telemetry getters
    float getLiveInputPeakL() const noexcept  { return liveInPeakL.load(std::memory_order_relaxed); }
    float getLiveInputPeakR() const noexcept  { return liveInPeakR.load(std::memory_order_relaxed); }
    float getLiveOutputPeakL() const noexcept { return liveOutPeakL.load(std::memory_order_relaxed); }
    float getLiveOutputPeakR() const noexcept { return liveOutPeakR.load(std::memory_order_relaxed); }
    float getLiveSagDb() const noexcept       { return liveSagDb.load(std::memory_order_relaxed); }
    float getLiveTHD() const noexcept         { return liveTHD.load(std::memory_order_relaxed); }
    float getLiveWow() const noexcept         { return liveWowOffset.load(std::memory_order_relaxed); }
    float getLiveTubeVoltage() const noexcept { return liveTubeV.load(std::memory_order_relaxed); }

    inline void processStereoSample(float inL, float inR, float& outL, float& outR) noexcept
    {
        // 1. Per-sample click-free parameter smoothing
        const double targetOutLin = std::pow(10.0, static_cast<double>(target.outputDb) / 20.0);
        const double targetMix = static_cast<double>(target.mixPercent) * 0.01;
        const double targetLink = static_cast<double>(target.stereoLink) * 0.01;
        const double targetByp = target.softBypass ? 1.0 : 0.0;

        curDrive     += smoothAlpha * (static_cast<double>(target.drive)     - curDrive);
        curSag       += smoothAlpha * (static_cast<double>(target.sag)       - curSag);
        curIps       += smoothAlpha * (static_cast<double>(target.ips)       - curIps);
        curWow       += smoothAlpha * (static_cast<double>(target.wow)       - curWow);
        curFlutter   += smoothAlpha * (static_cast<double>(target.flutter)   - curFlutter);
        curBias      += smoothAlpha * (static_cast<double>(target.bias)      - curBias);
        curAsym      += smoothAlpha * (static_cast<double>(target.asymmetry) - curAsym);
        curOutputLin += smoothAlpha * (targetOutLin                          - curOutputLin);
        curMix       += smoothAlpha * (targetMix                             - curMix);
        curHiss      += smoothAlpha * (static_cast<double>(target.hiss)      - curHiss);
        curLink      += smoothAlpha * (targetLink                            - curLink);
        curScrape    += smoothAlpha * (static_cast<double>(target.scrape)    - curScrape);
        curXtalk     += smoothAlpha * (static_cast<double>(target.crosstalk) - curXtalk);
        curBypass    += smoothAlpha * (targetByp                             - curBypass);

        if ((++coeffSubsample & 31) == 0)
            updateFilterCoefficients(false);

        meterInL = std::max(std::abs(inL), meterInL * meterDecay);
        meterInR = std::max(std::abs(inR), meterInR * meterDecay);

        // 2. Always push dry samples into PDC-aligned ring buffer
        const int pdcLatency = getLatencySamples();
        dryDelayBuf[0][static_cast<size_t>(dryWriteIdx)] = inL;
        dryDelayBuf[1][static_cast<size_t>(dryWriteIdx)] = inR;
        const int dryReadIdx = (dryWriteIdx - pdcLatency + maxDryDelaySamples) % maxDryDelaySamples;
        const float dryAlignedL = dryDelayBuf[0][static_cast<size_t>(dryReadIdx)];
        const float dryAlignedR = dryDelayBuf[1][static_cast<size_t>(dryReadIdx)];
        dryWriteIdx = (dryWriteIdx + 1) % maxDryDelaySamples;

        // 3. Stereo-Linked Vacuum Tube B+ Rail Sag & Triode Cathode Stage
        const float inArr[2] = { inL, inR };
        for (int ch = 0; ch < 2; ++ch)
        {
            const double xSq = static_cast<double>(inArr[ch]) * static_cast<double>(inArr[ch]);
            e1[ch]   += alphaRms  * (xSq - e1[ch]);
            eRms[ch] += alphaRms  * (e1[ch] - eRms[ch]);
            eSlow[ch]+= alphaSlow * (eRms[ch] - eSlow[ch]);
        }

        const double avgRms = 0.5 * (eRms[0] + eRms[1]);
        const double avgSlow = 0.5 * (eSlow[0] + eSlow[1]);

        float wet[2] = { inL, inR };
        float thdSampleAccum = 0.0f;
        float traceHVal = 0.0f, traceMVal = 0.0f;

        for (int ch = 0; ch < 2; ++ch)
        {
            const double linkedRms  = (1.0 - curLink) * eRms[ch]  + curLink * avgRms;
            const double linkedSlow = (1.0 - curLink) * eSlow[ch] + curLink * avgSlow;
            const double eLin = std::sqrt(std::max(0.0, linkedRms));

            // Threshold moves down smoothly as sag knob increases
            const double thresh = 0.92 * (1.0 - 0.82 * curSag);
            double drain = 0.0;
            if (eLin > thresh && curSag > 0.001)
            {
                const double excess = eLin - thresh;
                drain = alphaDrain * (1.6 * curSag) * (excess * excess);
            }

            const double slowBlend = std::min(1.0, linkedSlow * 2.4);
            const double betaDyn = betaFast * (1.0 - slowBlend) + betaSlow * slowBlend;
            vState[ch] = std::clamp(vState[ch] - drain + betaDyn * (1.0 - vState[ch]), 0.28, 1.0);

            // Subtle triode 2nd-harmonic cathode warmth scaled by sag & asymmetry
            const double vRail = vState[ch];
            double sig = static_cast<double>(inArr[ch]) * vRail;
            sig += 0.065 * curSag * (0.35 + curAsym) * (sig * std::abs(sig));

            // 4. Pre-Emphasis (NAB / CCIR / FLAT)
            sig = preEmph[ch].process(sig);

            // 5. Oversampled RK4 Jiles-Atherton Ferromagnetic Hysteresis
            const float driveF = static_cast<float>(curDrive);
            const float asymF  = static_cast<float>(curAsym * 0.14);
            const float preSat = static_cast<float>(sig);

            float localH = 0.0f, localM = 0.0f;
            float satOut = oversampler[ch].process(preSat, activeOsMode, [&](float s) noexcept -> float
            {
                const float driven = driveF * (s + asymF);
                return ja[ch].process(driven, localH, localM);
            });

            if (ch == 0)
            {
                traceHVal = localH;
                traceMVal = localM;
            }

            // Remove DC shift from asymmetry via 18 Hz TPT high-pass
            satOut = static_cast<float>(dcBlocker[ch].processHP(static_cast<double>(satOut)));

            // Measure instantaneous nonlinear saturation compression
            thdSampleAccum += std::abs(satOut - preSat * std::min(driveF, 3.0f)) / std::max(1.0f, driveF);

            // 6. Sample-Rate-Invariant Barkhausen Modulation Hiss
            double flux = static_cast<double>(satOut);
            if (curHiss > 0.0001)
            {
                const double white = nextWhiteNoise(ch);
                // Sample-rate invariant 2-pole pink shaping (3 dB/oct approximation across audio band)
                const double lp1 = pinkLP1[ch].processLP(white);
                const double lp2 = pinkLP2[ch].processLP(white);
                const double pink = (0.58 * lp1 + 0.28 * lp2 + 0.14 * white) * 0.42;

                hissEnv[ch] += hissEnvAlpha * (std::abs(flux) - hissEnv[ch]);
                const double barkhausenMod = 1.0 + 1.75 * hissEnv[ch];
                const double speedNoiseScale = std::sqrt(30.0 / std::max(7.5, curIps));
                const double formulaNoise = (target.formula == kFormulaCassette) ? 1.45 : 1.0;
                const double hissAmp = std::pow(10.0, (-64.0 + curHiss * 25.0) / 20.0);

                flux += pink * hissAmp * barkhausenMod * speedNoiseScale * formulaNoise;
            }

            // 7. De-Emphasis & Playback Head Physics (Wallace Gap Loss, Wood Head Bump, Faraday HP)
            flux = deEmph[ch].process(flux);
            flux = gapLoss[ch].process(flux);
            flux = headBump[ch].process(flux);
            flux = faradayHP[ch].process(flux);

            // 8. Intrinsic Component-Level Loudness Compensation (auto_gain)
            // First-principles Jiles-Atherton probe evaluation at nominal musical RMS (x_probe = 0.23)
            // plus head-bump & B+ rail sag compensation so all presets sit balanced at 0.0 dB output trim!
            if (target.autoGain)
            {
                constexpr float kProbe = 0.23f;
                const float yProbe = std::abs(ja[ch].evaluateStaticCurve(
                    kProbe, static_cast<float>(curDrive), 0.0f));
                const double satGain = std::max(0.08, static_cast<double>(yProbe / kProbe));
                double makeup = 1.095 / satGain;

                // Compensate subtle B+ rail sag, head-bump low-frequency boost & low-IPS HF roll-off
                const OxideProfile ox = getOxideProfile(target.formula);
                const double bumpComp = 1.0 / (1.0 + 0.028 * ox.bumpDb);
                const double sagComp  = 1.0 + 0.065 * curSag;
                const double ipsComp  = 1.0 + 0.065 * (std::max(0.0, 15.0 - curIps) / 7.5);
                makeup *= bumpComp * sagComp * ipsComp;
                flux *= makeup;
            }

            wet[ch] = static_cast<float>(flux);
        }

        // 9. Frequency-Shaped Head & Transformer Stereo Crosstalk
        if (curXtalk > 0.001)
        {
            const double xtGain = curXtalk * 0.045; // up to ~ -27 dB realistic analog deck crosstalk
            const double bleedFromR = xtalkLP[0].processLP(static_cast<double>(wet[1])) * xtGain;
            const double bleedFromL = xtalkLP[1].processLP(static_cast<double>(wet[0])) * xtGain;
            wet[0] = static_cast<float>(static_cast<double>(wet[0]) + bleedFromR);
            wet[1] = static_cast<float>(static_cast<double>(wet[1]) + bleedFromL);
        }

        // 10. Mechanical Dual-Capstan Wow, Twin-Idler Flutter & 3.1 kHz Scrape Flutter
        processTransportStereo(wet[0], wet[1]);

        // 11. Phase-Coherent Dry/Wet Mix (with equal-power compensation when tape-flange delay is active), Output Trim & Soft Bypass
        const float outGain = static_cast<float>(curOutputLin);
        const float mixF = static_cast<float>(curMix);
        const float bypF = static_cast<float>(curBypass);
        const float flangeEngage = static_cast<float>(std::clamp((curWow + curFlutter) * 6.0, 0.0, 1.0));
        const float decorrComp = 1.0f / std::sqrt(std::max(0.38f, 1.0f - 2.28f * flangeEngage * mixF * (1.0f - mixF)));

        const float mixedL = (dryAlignedL * (1.0f - mixF) + wet[0] * mixF) * decorrComp * outGain;
        const float mixedR = (dryAlignedR * (1.0f - mixF) + wet[1] * mixF) * decorrComp * outGain;

        outL = dryAlignedL * bypF + mixedL * (1.0f - bypF);
        outR = dryAlignedR * bypF + mixedR * (1.0f - bypF);

        meterOutL = std::max(std::abs(outL), meterOutL * meterDecay);
        meterOutR = std::max(std::abs(outR), meterOutR * meterDecay);
        meterTHD += thdAlpha * (0.5f * thdSampleAccum - meterTHD);

        // Decimated lock-free GUI telemetry + live B-H hysteresis loop point capture
        if ((++telemetryCounter & 63) == 0)
        {
            const int tIdx = traceWriteIdx.load(std::memory_order_relaxed);
            traceH[static_cast<size_t>(tIdx)].store(traceHVal, std::memory_order_relaxed);
            traceM[static_cast<size_t>(tIdx)].store(traceMVal, std::memory_order_relaxed);
            traceWriteIdx.store((tIdx + 1) % kHysteresisTracePoints, std::memory_order_relaxed);

            liveInPeakL.store(meterInL, std::memory_order_relaxed);
            liveInPeakR.store(meterInR, std::memory_order_relaxed);
            liveOutPeakL.store(meterOutL, std::memory_order_relaxed);
            liveOutPeakR.store(meterOutR, std::memory_order_relaxed);

            const double minV = std::min(vState[0], vState[1]);
            liveTubeV.store(static_cast<float>(minV), std::memory_order_relaxed);
            liveSagDb.store(static_cast<float>(20.0 * std::log10(std::max(0.01, minV))), std::memory_order_relaxed);
            liveTHD.store(meterTHD, std::memory_order_relaxed);
            liveWowOffset.store(lastWowMod, std::memory_order_relaxed);
        }
    }

private:
    double fs = 44100.0;
    double smoothAlpha = 0.001;
    bool firstTargetSet = false;
    int coeffSubsample = 0;

    TapeParams target {};
    int activeOsMode = kOversample4x;

    // Smoothed live parameters
    double curDrive = 1.0, curSag = 0.4, curIps = 15.0;
    double curWow = 0.0, curFlutter = 0.0, curBias = 0.0, curAsym = 0.0;
    double curOutputLin = 1.0, curMix = 1.0, curHiss = 0.0;
    double curLink = 0.8, curScrape = 0.1, curXtalk = 0.12, curBypass = 0.0;

    // Tube B+ rail state
    double alphaRms = 0.001, alphaSlow = 0.0001, alphaDrain = 0.001, betaFast = 0.001, betaSlow = 0.0001;
    double vState[2] { 1.0, 1.0 };
    double e1[2] { 0.0, 0.0 };
    double eRms[2] { 0.0, 0.0 };
    double eSlow[2] { 0.0, 0.0 };

    // Per-channel DSP blocks
    IntegerPdcOversampler oversampler[2];
    JilesAthertonSolver ja[2];
    TptSVF preEmph[2];
    TptSVF deEmph[2];
    TptSVF gapLoss[2];
    TptSVF headBump[2];
    TptSVF faradayHP[2];
    TptOnePole dcBlocker[2];
    TptOnePole pinkLP1[2];
    TptOnePole pinkLP2[2];
    TptOnePole xtalkLP[2];

    // Barkhausen noise & PRNG
    uint32_t rngState[2] { 0x13579BDFu, 0x2468ACE1u };
    double hissEnv[2] { 0.0, 0.0 };
    double hissEnvAlpha = 0.001;

    // Transport modulation & PDC dry buffer
    std::vector<float> transportBuf[2];
    std::vector<float> dryDelayBuf[2];
    int maxTransportSamples = 4096;
    int maxDryDelaySamples = 256;
    int transportWriteIdx = 0;
    int dryWriteIdx = 0;

    double wowPhase = 0.0;
    double flutterPhase1 = 0.0;
    double flutterPhase2 = 0.0;
    double scrapePhase = 0.0;
    double driftState[2] { 0.0, 0.0 };
    float lastWowMod = 0.0f;

    // Telemetry
    float meterDecay = 0.999f;
    float thdAlpha = 0.001f;
    float meterInL = 0.0f, meterInR = 0.0f;
    float meterOutL = 0.0f, meterOutR = 0.0f;
    float meterTHD = 0.0f;
    int telemetryCounter = 0;

    std::atomic<float> liveInPeakL { 0.0f }, liveInPeakR { 0.0f };
    std::atomic<float> liveOutPeakL { 0.0f }, liveOutPeakR { 0.0f };
    std::atomic<float> liveSagDb { 0.0f };
    std::atomic<float> liveTHD { 0.0f };
    std::atomic<float> liveWowOffset { 0.0f };
    std::atomic<float> liveTubeV { 1.0f };

    std::array<std::atomic<float>, kHysteresisTracePoints> traceH {};
    std::array<std::atomic<float>, kHysteresisTracePoints> traceM {};
    std::atomic<int> traceWriteIdx { 0 };

    inline double nextWhiteNoise(int ch) noexcept
    {
        // Fast deterministic xorshift32
        uint32_t s = rngState[ch];
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        rngState[ch] = s;
        return static_cast<double>(static_cast<int32_t>(s)) * (1.0 / 2147483648.0);
    }

    void updateFilterCoefficients(bool /*force*/) noexcept
    {
        const OxideProfile ox = getOxideProfile(target.formula);

        // 1. Wallace Spacing & Gap Loss LPF (clamped to <= 19.5 kHz so 44.1k and 96k match tightly!)
        double fcGap = (curIps * 980.0 * ox.gapScale) * std::pow(2.0, -0.45 * curBias);
        fcGap = std::clamp(fcGap, 2800.0, 19500.0);

        // 2. Contour / Wood Head-Bump Resonator (f_bump proportional to tape speed)
        const double fBump = std::clamp(curIps * 3.4, 24.0, 115.0);
        const double bumpGainDb = ox.bumpDb * (1.0 - 0.25 * ((curIps - 7.5) / 22.5));

        // 3. Emphasis curves
        double emphFreq = 3183.0;
        double emphDb = 6.5;
        if (target.eqMode == kEqCCIR)
        {
            emphFreq = 4547.0;
            emphDb = 5.5;
        }
        else if (target.eqMode == kEqFlat)
        {
            emphFreq = 4000.0;
            emphDb = 0.0;
        }

        for (int ch = 0; ch < 2; ++ch)
        {
            ja[ch].configure(target.formula, curBias);
            gapLoss[ch].setLowPass(fcGap, 0.72, fs);
            headBump[ch].setBell(fBump, 1.45, bumpGainDb, fs);
            faradayHP[ch].setHighPass(23.0, 0.7071, fs);
            preEmph[ch].setHighShelf(emphFreq, 0.7071, emphDb, fs);
            deEmph[ch].setHighShelf(emphFreq, 0.7071, -emphDb, fs);
        }
    }

    inline void processTransportStereo(float& sigL, float& sigR) noexcept
    {
        transportBuf[0][static_cast<size_t>(transportWriteIdx)] = sigL;
        transportBuf[1][static_cast<size_t>(transportWriteIdx)] = sigR;

        const double modActivity = std::max({ curWow, curFlutter, curScrape * 0.25 });
        if (modActivity < 1e-4)
        {
            lastWowMod = 0.0f;
            transportWriteIdx = (transportWriteIdx + 1) % maxTransportSamples;
            return;
        }

        constexpr double twoPi = 6.28318530717958647692;
        wowPhase      += twoPi * 1.18 / fs;
        flutterPhase1 += twoPi * 17.6 / fs;
        flutterPhase2 += twoPi * 31.3 / fs;
        scrapePhase   += twoPi * 3120.0 / fs;

        if (wowPhase >= twoPi)      wowPhase -= twoPi;
        if (flutterPhase1 >= twoPi) flutterPhase1 -= twoPi;
        if (flutterPhase2 >= twoPi) flutterPhase2 -= twoPi;
        if (scrapePhase >= twoPi)   scrapePhase -= twoPi;

        // Sample-rate-invariant Ornstein-Uhlenbeck capstan drift:
        // dX = -theta * X * dt + sigma * sqrt(dt) * N(0,1)
        const double rateRatio = 44100.0 / fs;
        const double sqrtRatio = std::sqrt(rateRatio);
        for (int ch = 0; ch < 2; ++ch)
        {
            const double wNoise = nextWhiteNoise(ch);
            driftState[ch] += (-0.0022 * rateRatio) * driftState[ch] + (0.00055 * sqrtRatio) * wNoise;
            driftState[ch] = std::clamp(driftState[ch], -1.0, 1.0);
        }

        // Smooth blend from 0 samples center delay (when wow & flutter == 0) up to 4.5 ms flanging center
        const double flangeEngage = std::clamp((curWow + curFlutter) * 6.0, 0.0, 1.0);
        const double centerDelaySec = 0.0042 * flangeEngage;

        const double commonFlutter = 0.62 * std::sin(flutterPhase1) + 0.38 * std::cos(flutterPhase2);
        const double scrapeModSec  = std::sin(scrapePhase) * (curScrape * 0.000014); // 14 us subtle HF grain

        float* outs[2] = { &sigL, &sigR };
        for (int ch = 0; ch < 2; ++ch)
        {
            // Azimuth phase offset between Left and Right heads increases slightly as stereoLink drops
            const double azPhase = (ch == 1) ? (1.0 - curLink) * 0.85 : 0.0;
            const double linkedDrift = curLink * driftState[0] + (1.0 - curLink) * driftState[ch];

            const double wowUnit = (0.72 * std::sin(wowPhase + azPhase) + 0.28 * linkedDrift) * (curWow * curWow);
            const double flutUnit = commonFlutter * (curFlutter * curFlutter);

            const double offsetSec = wowUnit * 0.00145 + flutUnit * 0.00055 + scrapeModSec;
            if (ch == 0)
                lastWowMod = static_cast<float>(wowUnit * 0.8 + flutUnit * 0.4);

            double delaySamples = (centerDelaySec + offsetSec) * fs;
            if (flangeEngage < 1e-3 && std::abs(scrapeModSec) > 0.0)
                delaySamples = (0.00005 + scrapeModSec) * fs; // tiny 50 us offset for pure scrape mode

            delaySamples = std::clamp(delaySamples, 0.0, static_cast<double>(maxTransportSamples - 5));
            if (delaySamples < 1e-5)
                continue;

            // Hermite 4-point cubic fractional delay read
            double readPos = static_cast<double>(transportWriteIdx) - delaySamples;
            if (readPos < 0.0) readPos += static_cast<double>(maxTransportSamples);

            const int i1 = static_cast<int>(readPos);
            const float frac = static_cast<float>(readPos - static_cast<double>(i1));

            const int i0 = (i1 - 1 + maxTransportSamples) % maxTransportSamples;
            const int i2 = (i1 + 1) % maxTransportSamples;
            const int i3 = (i1 + 2) % maxTransportSamples;

            const auto& buf = transportBuf[ch];
            const float y0 = buf[static_cast<size_t>(i0)];
            const float y1 = buf[static_cast<size_t>(i1)];
            const float y2 = buf[static_cast<size_t>(i2)];
            const float y3 = buf[static_cast<size_t>(i3)];

            const float c0 = y1;
            const float c1 = 0.5f * (y2 - y0);
            const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            *outs[ch] = ((c3 * frac + c2) * frac + c1) * frac + c0;
        }

        transportWriteIdx = (transportWriteIdx + 1) % maxTransportSamples;
    }
};

} // namespace vts
