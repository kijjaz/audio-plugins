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
    double g = 0.0;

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

    // Exact multi-rate ITU-R BS.1770-4 Stage 1 acoustic head-sphere shelf (44.1 - 192 kHz)
    void setKWeightStage1(double fs) noexcept
    {
        const double f1 = std::min(1681.974450955533, fs * 0.475);
        const double Vh = std::pow(10.0, 3.999843853973347 / 20.0);
        const double Vb = std::sqrt(Vh);
        const double Q1 = 0.7071752369554196;
        g = std::tan(3.14159265358979323846 * f1 / fs);
        k = 1.0 / Q1;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m0 = Vh;
        m1 = k * (Vb - Vh);
        m2 = 1.0 - Vh;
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

    double getMagnitudeAt(double freqHz, double fs) const noexcept
    {
        if (freqHz <= 0.0 || freqHz >= fs * 0.5 || g <= 1e-12) return 1.0;
        const double wd = std::tan(3.14159265358979323846 * freqHz / fs);
        const double u = wd / g;
        const double denRe = 1.0 - u * u;
        const double denIm = k * u;
        const double denMagSq = denRe * denRe + denIm * denIm;
        if (denMagSq <= 1e-18) return 1.0;

        const double fracRe = (m2 * denRe + m1 * u * denIm) / denMagSq;
        const double fracIm = (m1 * u * denRe - m2 * denIm) / denMagSq;
        const double totRe = m0 + fracRe;
        const double totIm = fracIm;
        return std::sqrt(totRe * totRe + totIm * totIm);
    }
};

// ============================================================================
// Causal 4-Point Hermite Fractional Delay Helper (Zero Future-Wrap Stale Read)
// ============================================================================
inline float readCausalHermite(const std::vector<float>& buf, int writeIdx, int bufSize, double delaySamples) noexcept
{
    if (delaySamples <= 1e-7)
        return buf[static_cast<size_t>(writeIdx)];

    const double clamped = std::clamp(delaySamples, 0.0, static_cast<double>(bufSize - 5));
    const int dInt = static_cast<int>(std::floor(clamped));
    const float rem = static_cast<float>(clamped - static_cast<double>(dInt));
    const float u = 1.0f - rem;

    const int idx0 = (writeIdx - dInt - 2 + bufSize) % bufSize;
    const int idx1 = (writeIdx - dInt - 1 + bufSize) % bufSize;
    const int idx2 = (writeIdx - dInt + bufSize) % bufSize;

    const float y0 = buf[static_cast<size_t>(idx0)];
    const float y1 = buf[static_cast<size_t>(idx1)];
    const float y2 = buf[static_cast<size_t>(idx2)];

    float y3;
    if (dInt >= 1)
    {
        const int idx3 = (writeIdx - dInt + 1 + bufSize) % bufSize;
        y3 = buf[static_cast<size_t>(idx3)];
    }
    else
    {
        y3 = 2.0f * y2 - y1;
    }

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * u + c2) * u + c1) * u + c0;
}

// ============================================================================
// Integer-PDC Linear-Phase Half-Band Polyphase Oversampler (1x / 2x / 4x / 8x)
// Exact integer base-rate sample latencies: 1x = 0, 2x = 15, 4x = 19, 8x = 21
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

template <int HalfOrder>
struct HalfBandKernel
{
    static constexpr int M = 2 * HalfOrder - 1;
    std::array<float, HalfOrder> evenTaps {};

    HalfBandKernel(double kaiserBeta = 8.6) noexcept
    {
        const double invI0 = 1.0 / besselI0(kaiserBeta);
        double evenSum = 0.0;
        for (int k = 0; k < HalfOrder; ++k)
        {
            const int n = 2 * k;
            const int d = n - M;
            const double sinc = std::sin(0.5 * 3.14159265358979323846 * static_cast<double>(d))
                              / (3.14159265358979323846 * static_cast<double>(d));
            const double r = static_cast<double>(d) / static_cast<double>(M);
            const double w = besselI0(kaiserBeta * std::sqrt(std::max(0.0, 1.0 - r * r))) * invI0;
            evenTaps[static_cast<size_t>(k)] = static_cast<float>(sinc * w);
            evenSum += sinc * w;
        }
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
    static constexpr int NumEven = 2 * HalfOrder;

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

    inline void upsample(float x, float& out0, float& out1) noexcept
    {
        upHist[static_cast<size_t>(upPos)] = x;

        float acc = 0.0f;
        for (int k = 0; k < HalfOrder; ++k)
        {
            const int idxA = (upPos - k + NumEven) & (NumEven - 1);
            const int idxB = (upPos - (NumEven - 1 - k) + NumEven) & (NumEven - 1);
            acc += kernel.evenTaps[static_cast<size_t>(k)] * (upHist[static_cast<size_t>(idxA)] + upHist[static_cast<size_t>(idxB)]);
        }
        out0 = 2.0f * acc;

        const int centerIdx = (upPos - (HalfOrder - 1) + NumEven) & (NumEven - 1);
        out1 = upHist[static_cast<size_t>(centerIdx)];

        upPos = (upPos + 1) & (NumEven - 1);
    }

    inline float downsample(float in0, float in1) noexcept
    {
        float s0 = in0;
        float s1 = in1;
        if constexpr (PadSubSampleForEvenParentLatency)
        {
            const float d0 = padZ2;
            const float d1 = padZ1;
            padZ2 = in0;
            padZ1 = in1;
            s0 = d0;
            s1 = d1;
        }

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
    static_assert((NumEven & (NumEven - 1)) == 0, "NumEven must be a power of two");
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
// ITU-R BS.1770-4 K-Weighted LUFS Meter (Momentary 400ms & Short-Term 3.0s)
// ============================================================================
class KWeightedLufsMeter
{
public:
    void prepare(double sampleRate) noexcept
    {
        fs = std::max(8000.0, sampleRate);
        binLenSamples = std::max(64, static_cast<int>(std::round(0.100 * fs)));
        for (int ch = 0; ch < 2; ++ch)
        {
            stage1[ch].reset();
            stage2[ch].reset();
            stage1[ch].setKWeightStage1(fs);
            stage2[ch].setHighPass(38.13547087602444, 0.5003270373238773, fs);
        }
        reset();
    }

    void reset() noexcept
    {
        binPower.fill(0.0);
        curBinSum = 0.0;
        curBinCount = 0;
        binWriteIdx = 0;
        filledBins = 0;
        momentaryLufs = -70.0f;
        shortTermLufs = -70.0f;
    }

    inline void processStereo(float inL, float inR) noexcept
    {
        const double yL = stage2[0].process(stage1[0].process(static_cast<double>(inL)));
        const double yR = stage2[1].process(stage1[1].process(static_cast<double>(inR)));
        curBinSum += yL * yL + yR * yR;

        if (++curBinCount >= binLenSamples)
        {
            binPower[static_cast<size_t>(binWriteIdx)] = curBinSum / static_cast<double>(curBinCount);
            binWriteIdx = (binWriteIdx + 1) % kNumBins;
            if (filledBins < kNumBins)
                ++filledBins;

            curBinSum = 0.0;
            curBinCount = 0;

            const int mBins = std::min(4, filledBins);
            double sumM = 0.0;
            for (int i = 0; i < mBins; ++i)
            {
                const int idx = (binWriteIdx - 1 - i + kNumBins) % kNumBins;
                sumM += binPower[static_cast<size_t>(idx)];
            }
            const double meanM = sumM / static_cast<double>(std::max(1, mBins));
            momentaryLufs = (meanM > 1e-12)
                          ? static_cast<float>(std::clamp(-0.691 + 10.0 * std::log10(meanM), -70.0, 12.0))
                          : -70.0f;

            double sumS = 0.0;
            for (int i = 0; i < filledBins; ++i)
                sumS += binPower[static_cast<size_t>(i)];
            const double meanS = sumS / static_cast<double>(std::max(1, filledBins));
            shortTermLufs = (meanS > 1e-12)
                          ? static_cast<float>(std::clamp(-0.691 + 10.0 * std::log10(meanS), -70.0, 12.0))
                          : -70.0f;
        }
    }

    float getMomentaryLufs() const noexcept { return momentaryLufs; }
    float getShortTermLufs() const noexcept { return shortTermLufs; }

private:
    static constexpr int kNumBins = 30; // 30 x 100 ms = 3.0 s Short-Term window
    double fs = 48000.0;
    int binLenSamples = 4800;
    TptSVF stage1[2];
    TptSVF stage2[2];
    std::array<double, kNumBins> binPower {};
    double curBinSum = 0.0;
    int curBinCount = 0;
    int binWriteIdx = 0;
    int filledBins = 0;
    float momentaryLufs = -70.0f;
    float shortTermLufs = -70.0f;
};

// ============================================================================
// 4x Polyphase Inter-Sample True-Peak (dBTP) Detector & Mastering Finalizer
// Modes: OFF (0 smp) | TP LIMIT (exact integer lookahead brickwall) | TP SOFT (0 smp)
// ============================================================================
class TruePeakDetector4x
{
public:
    TruePeakDetector4x() noexcept
    {
        // Build 3 fractional polyphase 12-tap Kaiser-windowed sinc filters (p = 0.25, 0.50, 0.75)
        // interpolating interval [x[n-6], x[n-5]] from samples k = 0..11 (x[n-11+k])
        constexpr double beta = 7.8;
        const double invI0 = 1.0 / detail::besselI0(beta);
        for (int p = 0; p < 3; ++p)
        {
            const double delta = 0.25 * static_cast<double>(p + 1);
            double sum = 0.0;
            for (int k = 0; k < 12; ++k)
            {
                const double tau = (5.0 + delta) - static_cast<double>(k);
                const double sinc = std::sin(3.14159265358979323846 * tau) / (3.14159265358979323846 * tau);
                const double r = std::clamp(tau / 6.0, -1.0, 1.0);
                const double w = detail::besselI0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) * invI0;
                const double c = sinc * w;
                taps[static_cast<size_t>(p)][static_cast<size_t>(k)] = static_cast<float>(c);
                sum += c;
            }
            const float norm = static_cast<float>(1.0 / sum);
            for (int k = 0; k < 12; ++k)
                taps[static_cast<size_t>(p)][static_cast<size_t>(k)] *= norm;
        }
        reset();
    }

    void reset() noexcept
    {
        hist[0].fill(0.0f);
        hist[1].fill(0.0f);
        pos = 0;
    }

    inline void processStereo(float xL, float xR, float& outTpL, float& outTpR) noexcept
    {
        hist[0][static_cast<size_t>(pos)] = xL;
        hist[1][static_cast<size_t>(pos)] = xR;

        float maxL = std::max(std::abs(hist[0][static_cast<size_t>((pos - 6) & 15)]),
                              std::abs(hist[0][static_cast<size_t>((pos - 5) & 15)]));
        float maxR = std::max(std::abs(hist[1][static_cast<size_t>((pos - 6) & 15)]),
                              std::abs(hist[1][static_cast<size_t>((pos - 5) & 15)]));

        for (int p = 0; p < 3; ++p)
        {
            float accL = 0.0f, accR = 0.0f;
            for (int k = 0; k < 12; ++k)
            {
                const int idx = (pos - 11 + k) & 15;
                const float c = taps[static_cast<size_t>(p)][static_cast<size_t>(k)];
                accL += c * hist[0][static_cast<size_t>(idx)];
                accR += c * hist[1][static_cast<size_t>(idx)];
            }
            maxL = std::max(maxL, std::abs(accL));
            maxR = std::max(maxR, std::abs(accR));
        }

        pos = (pos + 1) & 15;
        outTpL = maxL;
        outTpR = maxR;
    }

private:
    std::array<std::array<float, 12>, 3> taps {};
    std::array<float, 16> hist[2] {};
    int pos = 0;
};

class TruePeakFinalizer
{
public:
    void prepare(double sampleRate)
    {
        fs = std::max(8000.0, sampleRate);
        halfWin = std::clamp(static_cast<int>(std::round(0.00075 * fs)), 12, 192);
        attackWin = 2 * halfWin;
        lookaheadSamples = 6 + attackWin;
        bufSize = lookaheadSamples + 64;

        audioBuf[0].assign(static_cast<size_t>(bufSize), 0.0f);
        audioBuf[1].assign(static_cast<size_t>(bufSize), 0.0f);
        box1Buf.assign(static_cast<size_t>(halfWin), 1.0f);
        box2Buf.assign(static_cast<size_t>(halfWin), 1.0f);

        relFastCoeff = static_cast<float>(std::exp(-1.0 / (0.038 * fs)));
        relSlowCoeff = static_cast<float>(std::exp(-1.0 / (0.240 * fs)));
        holdAlpha    = static_cast<float>(1.0 - std::exp(-1.0 / (0.090 * fs)));
        softEnvDecay = static_cast<float>(std::exp(-1.0 / (0.012 * fs)));

        reset();
    }

    void reset() noexcept
    {
        std::fill(audioBuf[0].begin(), audioBuf[0].end(), 0.0f);
        std::fill(audioBuf[1].begin(), audioBuf[1].end(), 0.0f);
        std::fill(box1Buf.begin(), box1Buf.end(), 1.0f);
        std::fill(box2Buf.begin(), box2Buf.end(), 1.0f);
        box1Sum = static_cast<double>(halfWin);
        box2Sum = static_cast<double>(halfWin);
        boxIdx = 0;
        writeIdx = 0;
        sampleCounter = 0;
        qHead = 0;
        qTail = 0;
        relState = 1.0f;
        slowHold = 1.0f;
        softHist[0] = softHist[1] = { 0.0f, 0.0f, 0.0f, 0.0f };
        softGainState = 1.0f;
        lastGrDb = 0.0f;
        preTpDetector.reset();
    }

    int getLatencySamples(int tpMode) const noexcept
    {
        return (tpMode == kTpLimit) ? lookaheadSamples : 0;
    }

    float getLastGainReductionDb() const noexcept { return lastGrDb; }

    inline void processStereoAllPaths(float inL, float inR, float ceilingLin,
                                      float& outSoftL, float& outSoftR,
                                      float& outLimL, float& outLimR,
                                      int activeMode) noexcept
    {
        // 1. Zero-latency 4-point causal Lagrange midpoint ISP predictor + soft-knee oxide ceiling
        auto pushAndPredict = [&](int ch, float x) noexcept -> float
        {
            auto& h = softHist[ch];
            h[3] = h[2]; h[2] = h[1]; h[1] = h[0]; h[0] = x;
            const float mid = (5.0f * h[0] + 15.0f * h[1] - 5.0f * h[2] + h[3]) * 0.0625f;
            return std::max(std::abs(x), std::abs(mid));
        };

        const float pkSoft = std::max(pushAndPredict(0, inL), pushAndPredict(1, inR));
        const float safeSoftCeil = ceilingLin * 0.945f;
        float instSoftGain = 1.0f;
        const float knee = safeSoftCeil * 0.75f;
        if (pkSoft > knee)
        {
            const float span = std::max(1e-5f, safeSoftCeil - knee);
            const float shaped = knee + span * std::tanh((pkSoft - knee) / span);
            instSoftGain = shaped / std::max(1e-6f, pkSoft);
        }
        softGainState = std::min(instSoftGain, 1.0f - (1.0f - softGainState) * softEnvDecay);
        outSoftL = inL * softGainState;
        outSoftR = inR * softGainState;

        // 2. Always-warm 4x Polyphase True-Peak Lookahead Brickwall Limiter
        audioBuf[0][static_cast<size_t>(writeIdx)] = inL;
        audioBuf[1][static_cast<size_t>(writeIdx)] = inR;

        float tpL = 0.0f, tpR = 0.0f;
        preTpDetector.processStereo(inL, inR, tpL, tpR);
        const float peak4x = std::max(tpL, tpR);

        const float safeCeil = ceilingLin * 0.9935f;
        const float reqGain = (peak4x > safeCeil) ? (safeCeil / std::max(1e-7f, peak4x)) : 1.0f;

        slowHold += holdAlpha * (reqGain - slowHold);
        const float sustainDepth = std::clamp((1.0f - slowHold) * 2.5f, 0.0f, 1.0f);
        const float relCoeff = relFastCoeff * (1.0f - sustainDepth) + relSlowCoeff * sustainDepth;
        if (reqGain < relState)
            relState = reqGain;
        else
            relState = 1.0f - (1.0f - relState) * relCoeff;

        const int winLen = attackWin + 1;
        while (qTail != qHead)
        {
            const int back = (qTail - 1) & 511;
            if (qVal[static_cast<size_t>(back)] >= relState)
                qTail = back;
            else
                break;
        }
        qVal[static_cast<size_t>(qTail)] = relState;
        qPos[static_cast<size_t>(qTail)] = sampleCounter;
        qTail = (qTail + 1) & 511;

        while (qHead != qTail && (sampleCounter - qPos[static_cast<size_t>(qHead)]) >= winLen)
            qHead = (qHead + 1) & 511;

        const float minGain = (qHead != qTail) ? qVal[static_cast<size_t>(qHead)] : 1.0f;
        ++sampleCounter;

        box1Sum += static_cast<double>(minGain) - static_cast<double>(box1Buf[static_cast<size_t>(boxIdx)]);
        box1Buf[static_cast<size_t>(boxIdx)] = minGain;
        const float b1 = static_cast<float>(box1Sum / static_cast<double>(halfWin));

        box2Sum += static_cast<double>(b1) - static_cast<double>(box2Buf[static_cast<size_t>(boxIdx)]);
        box2Buf[static_cast<size_t>(boxIdx)] = b1;
        const float smoothGain = std::clamp(static_cast<float>(box2Sum / static_cast<double>(halfWin)), 0.01f, 1.0f);

        boxIdx = (boxIdx + 1) % halfWin;

        const int readIdx = (writeIdx - lookaheadSamples + bufSize) % bufSize;
        outLimL = audioBuf[0][static_cast<size_t>(readIdx)] * smoothGain;
        outLimR = audioBuf[1][static_cast<size_t>(readIdx)] * smoothGain;

        writeIdx = (writeIdx + 1) % bufSize;

        if (activeMode == kTpLimit)
            lastGrDb = 20.0f * std::log10(std::max(1e-4f, smoothGain));
        else if (activeMode == kTpSoft)
            lastGrDb = 20.0f * std::log10(std::max(1e-4f, softGainState));
        else
            lastGrDb = 0.0f;
    }

    inline void processStereo(float& ioL, float& ioR, int tpMode, float ceilingLin) noexcept
    {
        float sL = ioL, sR = ioR, lL = ioL, lR = ioR;
        processStereoAllPaths(ioL, ioR, ceilingLin, sL, sR, lL, lR, tpMode);
        if (tpMode == kTpLimit)     { ioL = lL; ioR = lR; }
        else if (tpMode == kTpSoft) { ioL = sL; ioR = sR; }
    }

private:
    double fs = 48000.0;
    int halfWin = 36;
    int attackWin = 72;
    int lookaheadSamples = 78;
    int bufSize = 142;

    std::vector<float> audioBuf[2];
    std::vector<float> box1Buf;
    std::vector<float> box2Buf;
    double box1Sum = 36.0;
    double box2Sum = 36.0;
    int boxIdx = 0;
    int writeIdx = 0;

    std::array<float, 512> qVal {};
    std::array<int, 512> qPos {};
    int qHead = 0;
    int qTail = 0;
    int sampleCounter = 0;

    float relFastCoeff = 0.999f;
    float relSlowCoeff = 0.9999f;
    float holdAlpha = 0.001f;
    float softEnvDecay = 0.998f;
    float relState = 1.0f;
    float slowHold = 1.0f;

    std::array<float, 4> softHist[2] {};
    float softGainState = 1.0f;
    float lastGrDb = 0.0f;

    TruePeakDetector4x preTpDetector;
};

// ============================================================================
// Stateful RK4 Jiles-Atherton Ferromagnetic Hysteresis Model
// ============================================================================
struct OxideProfile
{
    double Ms;
    double a;
    double k0;
    double c0;
    double alpha;
    double bumpDb;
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

    void configureSmooth(const OxideProfile& ox, double bias) noexcept
    {
        Ms = ox.Ms;
        a = ox.a;
        alpha = ox.alpha;
        k = ox.k0 * std::pow(2.0, -0.55 * bias);
        c = std::clamp(ox.c0 + 0.16 * bias, 0.08, 0.82);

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
// Stereo Vacuum Tube + Physical Magnetic Tape Mix-Bus & Mastering Engine (v1.2.0)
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
        smoothAlpha = 1.0 - std::exp(-1.0 / (0.015 * fs));

        alphaRms      = 1.0 - std::exp(-1.0 / (0.006 * fs));
        alphaSlow     = 1.0 - std::exp(-1.0 / (0.180 * fs));
        alphaDrain    = 1.0 - std::exp(-1.0 / (0.012 * fs));
        betaFast      = 1.0 - std::exp(-1.0 / (0.055 * fs));
        betaSlow      = 1.0 - std::exp(-1.0 / (0.480 * fs));
        hissEnvAlpha  = 1.0 - std::exp(-1.0 / (0.022 * fs));
        hfEraseAlpha  = 1.0 - std::exp(-1.0 / (0.0025 * fs));
        corrAlpha     = 1.0 - std::exp(-1.0 / (0.140 * fs));
        meterDecay    = static_cast<float>(std::exp(-1.0 / (0.160 * fs)));
        thdAlpha      = static_cast<float>(1.0 - std::exp(-1.0 / (0.080 * fs)));

        stopDecayMul  = std::exp(-1.0 / (0.105 * fs));
        stopCoulomb   = 0.17 / fs;
        startAccAlpha = 1.0 - std::exp(-1.0 / (0.062 * fs));
        rejoinDecay   = std::exp(-1.0 / (0.022 * fs));
        osFadeStep    = static_cast<float>(1.0 / std::max(32.0, 0.010 * fs));

        maxTransportSamples = static_cast<int>(fs * 0.080) + 128;
        maxDryDelaySamples  = static_cast<int>(fs * 0.025) + 512;
        maxStopSamples      = static_cast<int>(fs * 2.600) + 128;

        for (int ch = 0; ch < 2; ++ch)
        {
            vState[ch] = 1.0;
            e1[ch] = 0.0;
            eRms[ch] = 0.0;
            eSlow[ch] = 0.0;
            hissEnv[ch] = 0.0;
            hfEraseEnv[ch] = 0.0;

            oversampler[ch].reset();
            ja[ch].reset();
            preEmph[ch].reset();
            deEmph[ch].reset();
            gapLoss[ch].reset();
            headBump[ch].reset();
            faradayHP[ch].reset();
            reproShelf[ch].reset();
            ironSteelRes[ch].reset();
            ironSteelLeakLP[ch].reset();
            ironNickelAir[ch].reset();
            ironFluxLP[ch].reset();
            sagScHP[ch].reset();
            hfEraseHP[ch].reset();
            hfEraseLP[ch].reset();
            dcBlocker[ch].reset();
            pinkLP1[ch].reset();
            pinkLP2[ch].reset();
            xtalkLP[ch].reset();

            ironFluxLP[ch].setCutoff(145.0, fs);
            ironSteelLeakLP[ch].setLowPass(20500.0, 0.68, fs);
            hfEraseHP[ch].setCutoff(4800.0, fs);
            hfEraseLP[ch].setCutoff(6400.0, fs);
            pinkLP1[ch].setCutoff(180.0, fs);
            pinkLP2[ch].setCutoff(1600.0, fs);
            xtalkLP[ch].setCutoff(2400.0, fs);
            dcBlocker[ch].setCutoff(18.0, fs);

            transportBuf[ch].assign(static_cast<size_t>(maxTransportSamples), 0.0f);
            dryDelayBuf[ch].assign(static_cast<size_t>(maxDryDelaySamples), 0.0f);
            stopBuf[ch].assign(static_cast<size_t>(maxStopSamples), 0.0f);

            rngState[ch] = (ch == 0) ? 0x13579BDFu : 0x2468ACE1u;
            driftState[ch] = 0.0;
        }

        ellipticalSideHP.reset();
        ellipticalSideHP.setCutoff(20.0, fs);

        tpFinalizer.prepare(fs);
        outTpDetector.reset();
        lufsMeter.prepare(fs);

        transportWriteIdx = 0;
        dryWriteIdx = 0;
        stopWriteIdx = 0;
        capstanSpeed = 1.0;
        stopLagSamples = 0.0;
        osCrossfade = 0.0f;
        tpCrossfade = 0.0f;

        wowPhase = 0.0;
        flutterPhase1 = 0.0;
        flutterPhase2 = 0.0;
        scrapePhase = 0.0;

        corrLL = 1e-6;
        corrRR = 1e-6;
        corrLR = 1e-6;

        meterInL = meterInR = 0.0f;
        meterOutL = meterOutR = 0.0f;
        meterTpL = meterTpR = 0.0f;
        meterTHD = 0.0f;
        telemetryCounter = 0;

        firstTargetSet = false;
        setTargets(TapeParams{}, false);
        firstTargetSet = false;
    }

    void setTargets(const TapeParams& p, bool isOfflineRender = false) noexcept
    {
        target = p;
        offlineRenderActive = isOfflineRender;

        const int requestedOs = (p.hqOffline && isOfflineRender) ? kOversample8x
                                                                 : std::clamp(p.oversample, 0, 3);
        if (requestedOs != activeOsMode)
        {
            activeOsMode = requestedOs;
            for (int ch = 0; ch < 2; ++ch)
                oversampler[ch].reset();
            if (firstTargetSet)
                osCrossfade = 1.0f;
        }

        const int requestedTp = std::clamp(p.tpMode, 0, 2);
        if (requestedTp != activeTpMode)
        {
            prevTpMode = activeTpMode;
            activeTpMode = requestedTp;
            if (firstTargetSet)
                tpCrossfade = 1.0f;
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
            curBumpScale = p.headBumpPct * 0.01;
            curTzFlange = p.tzFlange ? 1.0 : 0.0;
            curDelta = (!isOfflineRender && p.deltaListen) ? 1.0 : 0.0;

            curSteelMix = (p.ironMode == kIronSteelBus) ? 1.0 : 0.0;
            curNickelMix = (p.ironMode == kIronNickelMaster) ? 1.0 : 0.0;
            curIronDrive = std::clamp(static_cast<double>(p.ironDrive) * 0.01, 0.0, 1.0);
            curSagHpfHz = std::clamp(static_cast<double>(p.sagScHpfHz), 20.0, 250.0);
            curHfReproDb = std::clamp(static_cast<double>(p.hfReproDb), -4.5, 4.5);
            curMatrixMs = (p.matrixMode == kMatrixMidSide) ? 1.0 : 0.0;
            curSideDriveLin = std::pow(10.0, std::clamp(static_cast<double>(p.sideDriveDb), -6.0, 6.0) / 20.0);
            curWidth = std::clamp(static_cast<double>(p.stereoWidth) * 0.01, 0.0, 2.0);
            curMonoBassHz = std::clamp(static_cast<double>(p.monoBassHz), 20.0, 220.0);
            curTpCeilingLin = std::pow(10.0, std::clamp(static_cast<double>(p.tpCeilingDb), -3.0, 0.0) / 20.0);

            curOx = getOxideProfile(p.formula);
            getTargetEmph(p.eqMode, curEmphFreq, curEmphDb);
            capstanSpeed = p.tapeStop ? 0.0 : 1.0;
            stopLagSamples = 0.0;

            firstTargetSet = true;
            updateFilterCoefficients();
        }
    }

    void resetLoudnessMeters() noexcept
    {
        lufsMeter.reset();
        meterTpL = meterTpR = 0.0f;
        liveTpPeakL.store(0.0f, std::memory_order_relaxed);
        liveTpPeakR.store(0.0f, std::memory_order_relaxed);
    }

    int getLatencySamples() const noexcept
    {
        return IntegerPdcOversampler::getLatencySamples(activeOsMode)
             + tpFinalizer.getLatencySamples(activeTpMode);
    }

    int getActiveOversampleFactor() const noexcept
    {
        return IntegerPdcOversampler::getFactor(activeOsMode);
    }

    float getMagnitudeAtFrequency(double freqHz) const noexcept
    {
        double mag = 1.0;
        const double servoMix = std::max(0.0, 1.0 - curSteelMix - curNickelMix);
        const double ironMag = servoMix
                             + curSteelMix * (ironSteelRes[0].getMagnitudeAt(freqHz, fs) * ironSteelLeakLP[0].getMagnitudeAt(freqHz, fs))
                             + curNickelMix * ironNickelAir[0].getMagnitudeAt(freqHz, fs);
        mag *= ironMag;
        mag *= preEmph[0].getMagnitudeAt(freqHz, fs);
        mag *= deEmph[0].getMagnitudeAt(freqHz, fs);
        mag *= gapLoss[0].getMagnitudeAt(freqHz, fs);
        mag *= headBump[0].getMagnitudeAt(freqHz, fs);
        mag *= faradayHP[0].getMagnitudeAt(freqHz, fs);
        mag *= reproShelf[0].getMagnitudeAt(freqHz, fs);
        return static_cast<float>(mag);
    }

    float getPreEmphasisMagnitudeAt(double freqHz) const noexcept
    {
        return static_cast<float>(preEmph[0].getMagnitudeAt(freqHz, fs));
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
    float getLiveInputPeakL() const noexcept     { return liveInPeakL.load(std::memory_order_relaxed); }
    float getLiveInputPeakR() const noexcept     { return liveInPeakR.load(std::memory_order_relaxed); }
    float getLiveOutputPeakL() const noexcept    { return liveOutPeakL.load(std::memory_order_relaxed); }
    float getLiveOutputPeakR() const noexcept    { return liveOutPeakR.load(std::memory_order_relaxed); }
    float getLiveTruePeakL() const noexcept      { return liveTpPeakL.load(std::memory_order_relaxed); }
    float getLiveTruePeakR() const noexcept      { return liveTpPeakR.load(std::memory_order_relaxed); }
    float getLiveSagDb() const noexcept          { return liveSagDb.load(std::memory_order_relaxed); }
    float getLiveTHD() const noexcept            { return liveTHD.load(std::memory_order_relaxed); }
    float getLiveWow() const noexcept            { return liveWowOffset.load(std::memory_order_relaxed); }
    float getLiveTubeVoltage() const noexcept    { return liveTubeV.load(std::memory_order_relaxed); }
    float getLiveCapstanSpeed() const noexcept   { return liveCapstanSpeed.load(std::memory_order_relaxed); }
    float getLiveMomentaryLufs() const noexcept  { return liveMomentaryLufs.load(std::memory_order_relaxed); }
    float getLiveShortTermLufs() const noexcept  { return liveShortTermLufs.load(std::memory_order_relaxed); }
    float getLiveLimiterGrDb() const noexcept    { return liveLimGrDb.load(std::memory_order_relaxed); }
    float getLiveStereoCorr() const noexcept     { return liveStereoCorr.load(std::memory_order_relaxed); }

    inline void processStereoSample(float inL, float inR, float& outL, float& outR) noexcept
    {
        // 1. Per-sample click-free parameter & discrete mode morphing
        const double targetOutLin   = std::pow(10.0, static_cast<double>(target.outputDb) / 20.0);
        const double targetMix      = static_cast<double>(target.mixPercent) * 0.01;
        const double targetLink     = static_cast<double>(target.stereoLink) * 0.01;
        const double targetByp      = target.softBypass ? 1.0 : 0.0;
        const double targetBump     = static_cast<double>(target.headBumpPct) * 0.01;
        const double targetTz       = target.tzFlange ? 1.0 : 0.0;
        const double targetDelta    = (!offlineRenderActive && target.deltaListen) ? 1.0 : 0.0;
        const double targetSteel    = (target.ironMode == kIronSteelBus) ? 1.0 : 0.0;
        const double targetNickel   = (target.ironMode == kIronNickelMaster) ? 1.0 : 0.0;
        const double targetIronDrv  = std::clamp(static_cast<double>(target.ironDrive) * 0.01, 0.0, 1.0);
        const double targetSagHpf   = std::clamp(static_cast<double>(target.sagScHpfHz), 20.0, 250.0);
        const double targetHfRepro  = std::clamp(static_cast<double>(target.hfReproDb), -4.5, 4.5);
        const double targetMs       = (target.matrixMode == kMatrixMidSide) ? 1.0 : 0.0;
        const double targetSideLin  = std::pow(10.0, std::clamp(static_cast<double>(target.sideDriveDb), -6.0, 6.0) / 20.0);
        const double targetWidth    = std::clamp(static_cast<double>(target.stereoWidth) * 0.01, 0.0, 2.0);
        const double targetMonoBass = std::clamp(static_cast<double>(target.monoBassHz), 20.0, 220.0);
        const double targetTpCeil   = std::pow(10.0, std::clamp(static_cast<double>(target.tpCeilingDb), -3.0, 0.0) / 20.0);

        curDrive        += smoothAlpha * (static_cast<double>(target.drive)     - curDrive);
        curSag          += smoothAlpha * (static_cast<double>(target.sag)       - curSag);
        curIps          += smoothAlpha * (static_cast<double>(target.ips)       - curIps);
        curWow          += smoothAlpha * (static_cast<double>(target.wow)       - curWow);
        curFlutter      += smoothAlpha * (static_cast<double>(target.flutter)   - curFlutter);
        curBias         += smoothAlpha * (static_cast<double>(target.bias)      - curBias);
        curAsym         += smoothAlpha * (static_cast<double>(target.asymmetry) - curAsym);
        curOutputLin    += smoothAlpha * (targetOutLin                          - curOutputLin);
        curMix          += smoothAlpha * (targetMix                             - curMix);
        curHiss         += smoothAlpha * (static_cast<double>(target.hiss)      - curHiss);
        curLink         += smoothAlpha * (targetLink                            - curLink);
        curScrape       += smoothAlpha * (static_cast<double>(target.scrape)    - curScrape);
        curXtalk        += smoothAlpha * (static_cast<double>(target.crosstalk) - curXtalk);
        curBypass       += smoothAlpha * (targetByp                             - curBypass);
        curBumpScale    += smoothAlpha * (targetBump                            - curBumpScale);
        curTzFlange     += smoothAlpha * (targetTz                              - curTzFlange);
        curDelta        += smoothAlpha * (targetDelta                           - curDelta);
        curSteelMix     += smoothAlpha * (targetSteel                           - curSteelMix);
        curNickelMix    += smoothAlpha * (targetNickel                          - curNickelMix);
        curIronDrive    += smoothAlpha * (targetIronDrv                         - curIronDrive);
        curSagHpfHz     += smoothAlpha * (targetSagHpf                          - curSagHpfHz);
        curHfReproDb    += smoothAlpha * (targetHfRepro                         - curHfReproDb);
        curMatrixMs     += smoothAlpha * (targetMs                              - curMatrixMs);
        curSideDriveLin += smoothAlpha * (targetSideLin                         - curSideDriveLin);
        curWidth        += smoothAlpha * (targetWidth                           - curWidth);
        curMonoBassHz   += smoothAlpha * (targetMonoBass                        - curMonoBassHz);
        curTpCeilingLin += smoothAlpha * (targetTpCeil                          - curTpCeilingLin);

        const OxideProfile tgtOx = getOxideProfile(target.formula);
        curOx.Ms       += smoothAlpha * (tgtOx.Ms       - curOx.Ms);
        curOx.a        += smoothAlpha * (tgtOx.a        - curOx.a);
        curOx.k0       += smoothAlpha * (tgtOx.k0       - curOx.k0);
        curOx.c0       += smoothAlpha * (tgtOx.c0       - curOx.c0);
        curOx.alpha    += smoothAlpha * (tgtOx.alpha    - curOx.alpha);
        curOx.bumpDb   += smoothAlpha * (tgtOx.bumpDb   - curOx.bumpDb);
        curOx.gapScale += smoothAlpha * (tgtOx.gapScale - curOx.gapScale);

        double tgtEmphF = 3183.0, tgtEmphDb = 6.5;
        getTargetEmph(target.eqMode, tgtEmphF, tgtEmphDb);
        curEmphFreq += smoothAlpha * (tgtEmphF  - curEmphFreq);
        curEmphDb   += smoothAlpha * (tgtEmphDb - curEmphDb);

        if ((++coeffSubsample & 31) == 0)
            updateFilterCoefficients();

        meterInL = std::max(std::abs(inL), meterInL * meterDecay);
        meterInR = std::max(std::abs(inR), meterInR * meterDecay);

        // 2. PDC Dry Reference Alignment (separate taps for internal MIX vs post-limiter BYP!)
        const int osLatency = IntegerPdcOversampler::getLatencySamples(activeOsMode);
        const int totalPdc  = getLatencySamples();
        const double flangeEngage = std::clamp((curWow + curFlutter) * 6.0, 0.0, 1.0);
        const double tzExtraDelay = curTzFlange * (0.0042 * flangeEngage * fs);
        const double mixDryDelay  = static_cast<double>(osLatency) + tzExtraDelay;

        dryDelayBuf[0][static_cast<size_t>(dryWriteIdx)] = inL;
        dryDelayBuf[1][static_cast<size_t>(dryWriteIdx)] = inR;
        const float dryAlignedL = readCausalHermite(dryDelayBuf[0], dryWriteIdx, maxDryDelaySamples, mixDryDelay);
        const float dryAlignedR = readCausalHermite(dryDelayBuf[1], dryWriteIdx, maxDryDelaySamples, mixDryDelay);
        const float dryBypassL  = readCausalHermite(dryDelayBuf[0], dryWriteIdx, maxDryDelaySamples, static_cast<double>(totalPdc));
        const float dryBypassR  = readCausalHermite(dryDelayBuf[1], dryWriteIdx, maxDryDelaySamples, static_cast<double>(totalPdc));
        dryWriteIdx = (dryWriteIdx + 1) % maxDryDelaySamples;

        // 3. Mastering L/R <-> Mid-Side Input Matrix Encoding (+Side Drive Bias)
        const float msF = static_cast<float>(curMatrixMs);
        const float midIn  = 0.5f * (inL + inR);
        const float sideIn = 0.5f * (inL - inR);
        const float sideBiasGain = static_cast<float>(1.0 + curMatrixMs * (curSideDriveLin - 1.0));

        const float chIn[2] = {
            inL * (1.0f - msF) + midIn * msF,
            inR * (1.0f - msF) + (sideIn * sideBiasGain) * msF
        };

        // 4. Stereo-Linked Vacuum Tube B+ Rail Sag with Bass-Thrust Sidechain HPF (SAG HPF)
        const double sagHpfEngage = std::clamp((curSagHpfHz - 20.0) / 5.0, 0.0, 1.0);
        for (int ch = 0; ch < 2; ++ch)
        {
            const double rawIn = static_cast<double>(chIn[ch]);
            const double hpIn  = sagScHP[ch].processHP(rawIn);
            const double scSig = rawIn * (1.0 - sagHpfEngage) + hpIn * sagHpfEngage;
            const double xSq   = scSig * scSig;
            e1[ch]    += alphaRms  * (xSq - e1[ch]);
            eRms[ch]  += alphaRms  * (e1[ch] - eRms[ch]);
            eSlow[ch] += alphaSlow * (eRms[ch] - eSlow[ch]);
        }

        const double avgRms  = 0.5 * (eRms[0] + eRms[1]);
        const double avgSlow = 0.5 * (eSlow[0] + eSlow[1]);

        float wet[2] = { chIn[0], chIn[1] };
        float thdSampleAccum = 0.0f;
        float traceHVal = 0.0f, traceMVal = 0.0f;

        for (int ch = 0; ch < 2; ++ch)
        {
            const double linkedRms  = (1.0 - curLink) * eRms[ch]  + curLink * avgRms;
            const double linkedSlow = (1.0 - curLink) * eSlow[ch] + curLink * avgSlow;
            const double eLin = std::sqrt(std::max(0.0, linkedRms));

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

            // 5. Faraday-Integral Transformer Iron / Servo Electronics Stage
            double sig = processTransformerIron(ch, static_cast<double>(chIn[ch])) * vState[ch];
            sig = preEmph[ch].process(sig);

            // 6. Oversampled Triode Cathode Asymmetry + RK4 Jiles-Atherton Hysteresis
            const float driveF  = static_cast<float>(curDrive);
            const float asymF   = static_cast<float>(curAsym * 0.14);
            const float triodeK = static_cast<float>(0.065 * curSag * (0.35 + curAsym));
            const float preSat  = static_cast<float>(sig);

            float localH = 0.0f, localM = 0.0f;
            float satOut = oversampler[ch].process(preSat, activeOsMode, [&](float s) noexcept -> float
            {
                const float triode = s + triodeK * (s * std::abs(s));
                const float driven = driveF * (triode + asymF);
                return ja[ch].process(driven, localH, localM);
            });

            if (ch == 0)
            {
                traceHVal = localH;
                traceMVal = localM;
            }

            satOut = static_cast<float>(dcBlocker[ch].processHP(static_cast<double>(satOut)));
            thdSampleAccum += std::abs(satOut - preSat * std::min(driveF, 3.0f)) / std::max(1.0f, driveF);

            // 7. Sample-Rate-Invariant Barkhausen Modulation Hiss
            double flux = static_cast<double>(satOut);
            if (curHiss > 0.0001)
            {
                const double white = nextWhiteNoise(ch);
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

            // 8. Dynamic HF Self-Erasure, De-Emphasis, Playback Head Physics & ATR HF Repro Shelf
            const double hfComponent = hfEraseHP[ch].processHP(flux);
            hfEraseEnv[ch] += hfEraseAlpha * (std::abs(hfComponent) - hfEraseEnv[ch]);
            const double softFlux = hfEraseLP[ch].processLP(flux);
            const double eraseMix = std::clamp((hfEraseEnv[ch] - 0.16) * 0.36, 0.0, 0.25);
            flux = flux * (1.0 - eraseMix) + softFlux * eraseMix;

            flux = deEmph[ch].process(flux);
            flux = gapLoss[ch].process(flux);
            flux = headBump[ch].process(flux);
            flux = faradayHP[ch].process(flux);
            flux = reproShelf[ch].process(flux);

            // 9. Intrinsic Component-Level Loudness Compensation (auto_gain + M/S Side Drive Balance)
            if (target.autoGain)
            {
                constexpr float kProbe = 0.23f;
                const float effChDrive = (ch == 1) ? static_cast<float>(curDrive * static_cast<double>(sideBiasGain))
                                                   : static_cast<float>(curDrive);
                const float yProbe = std::abs(ja[ch].evaluateStaticCurve(kProbe, effChDrive, 0.0f));
                const double satGain = std::max(0.08, static_cast<double>(yProbe / kProbe));
                double makeup = 1.095 / satGain;

                const double effBumpDb = curOx.bumpDb * curBumpScale;
                const double bumpComp  = 1.0 / std::max(0.75, 1.0 + 0.028 * effBumpDb);
                const double sagComp   = 1.0 + 0.065 * curSag * (1.0 - 0.35 * sagHpfEngage);
                const double ipsComp   = 1.0 + 0.065 * (std::max(0.0, 15.0 - curIps) / 7.5);
                const double reproComp = 1.0 / std::max(0.88, 1.0 + 0.010 * curHfReproDb);
                const double ironComp  = 1.0 / (1.0 + 0.018 * curSteelMix + 0.006 * curNickelMix);
                makeup *= bumpComp * sagComp * ipsComp * reproComp * ironComp;
                flux *= makeup;
            }
            else if (ch == 1 && sideBiasGain > 1e-4f)
            {
                flux /= static_cast<double>(sideBiasGain);
            }

            wet[ch] = static_cast<float>(flux);
        }

        // 10. Mastering Mid-Side Matrix Decode back to Stereo L/R
        {
            const float decL = wet[0] * (1.0f - msF) + (wet[0] + wet[1]) * msF;
            const float decR = wet[1] * (1.0f - msF) + (wet[0] - wet[1]) * msF;
            wet[0] = decL;
            wet[1] = decR;
        }

        // Smooth bridge across live OS dropdown toggles so FIR reset never clicks
        if (osCrossfade > 0.0f)
        {
            wet[0] = wet[0] * (1.0f - osCrossfade) + dryAlignedL * osCrossfade;
            wet[1] = wet[1] * (1.0f - osCrossfade) + dryAlignedR * osCrossfade;
            osCrossfade = std::max(0.0f, osCrossfade - osFadeStep);
        }

        // 11. Frequency-Shaped Head Crosstalk (automatically suppressed in M/S mode to protect center)
        const double effXtalk = curXtalk * (1.0 - curMatrixMs);
        if (effXtalk > 0.001)
        {
            const double xtGain = effXtalk * 0.045;
            const double bleedFromR = xtalkLP[0].processLP(static_cast<double>(wet[1])) * xtGain;
            const double bleedFromL = xtalkLP[1].processLP(static_cast<double>(wet[0])) * xtGain;
            wet[0] = static_cast<float>(static_cast<double>(wet[0]) + bleedFromR);
            wet[1] = static_cast<float>(static_cast<double>(wet[1]) + bleedFromL);
        }

        // 12. Causal Hermite Dual-Capstan Wow, Twin-Idler Flutter & 3.1 kHz Scrape Flutter
        processTransportStereo(wet[0], wet[1], flangeEngage);

        // 13. Mastering Elliptical Mono-Bass (Side-only TPT HPF) & Stereo Width (0 - 200%)
        {
            const double postM = 0.5 * (static_cast<double>(wet[0]) + static_cast<double>(wet[1]));
            double postS       = 0.5 * (static_cast<double>(wet[0]) - static_cast<double>(wet[1]));
            const double sideHp = ellipticalSideHP.processHP(postS);
            const double monoEngage = std::clamp((curMonoBassHz - 20.0) / 4.0, 0.0, 1.0);
            postS = (postS * (1.0 - monoEngage) + sideHp * monoEngage) * curWidth;
            wet[0] = static_cast<float>(postM + postS);
            wet[1] = static_cast<float>(postM - postS);
        }

        // 14. Inertial Capstan Mechanical Tape-Stop / Spin-Up Brake
        processInertialTapeStop(wet[0], wet[1]);

        // 15. Phase-Coherent / TZF Dry-Wet Mix, [DELTA] Audition & Output Trim
        const float outGain = static_cast<float>(curOutputLin);
        const float mixF    = static_cast<float>(curMix);
        const float bypF    = static_cast<float>(curBypass);
        const float deltaF  = static_cast<float>(curDelta);
        const float flgF    = static_cast<float>(flangeEngage);
        const float tzModDepth = static_cast<float>(std::min(1.0, (curWow * curWow * 1.45 + curFlutter * curFlutter * 0.55) / 2.0));
        const float effDecorr  = flgF * (1.0f - static_cast<float>(curTzFlange) * (1.0f - 0.25f * tzModDepth));
        const float decorrComp = 1.0f / std::sqrt(std::max(0.38f, 1.0f - 2.28f * effDecorr * mixF * (1.0f - mixF)));

        const float mixedL = (dryAlignedL * (1.0f - mixF) + wet[0] * mixF) * decorrComp;
        const float mixedR = (dryAlignedR * (1.0f - mixF) + wet[1] * mixF) * decorrComp;

        const float deltaL = mixedL - dryAlignedL;
        const float deltaR = mixedR - dryAlignedR;

        float finL = (mixedL * (1.0f - deltaF) + deltaL * deltaF) * outGain;
        float finR = (mixedR * (1.0f - deltaF) + deltaR * deltaF) * outGain;

        // 16. 4x Inter-Sample True-Peak Limiter / Oxide Soft-Clipper Finalizer (always warm for click-free mode switches)
        const float preTpL = finL, preTpR = finR;
        float softL = preTpL, softR = preTpR;
        float limL  = preTpL, limR  = preTpR;
        tpFinalizer.processStereoAllPaths(preTpL, preTpR, static_cast<float>(curTpCeilingLin),
                                          softL, softR, limL, limR, activeTpMode);

        auto pickTpPath = [&](int mode, float& oL, float& oR) noexcept
        {
            if (mode == kTpLimit)     { oL = limL;   oR = limR; }
            else if (mode == kTpSoft) { oL = softL;  oR = softR; }
            else                      { oL = preTpL; oR = preTpR; }
        };

        pickTpPath(activeTpMode, finL, finR);
        if (tpCrossfade > 0.0f)
        {
            float oldL = preTpL, oldR = preTpR;
            pickTpPath(prevTpMode, oldL, oldR);
            finL = finL * (1.0f - tpCrossfade) + oldL * tpCrossfade;
            finR = finR * (1.0f - tpCrossfade) + oldR * tpCrossfade;
            tpCrossfade = std::max(0.0f, tpCrossfade - osFadeStep);
        }

        // 17. Mastering Monitor Matrix (ST | MID | SIDE | MONO — bypassed during offline bounce!)
        const int effMon = offlineRenderActive ? kMonStereo : std::clamp(target.monitorMode, 0, 3);
        if (effMon == kMonMid || effMon == kMonMono)
        {
            const float m = 0.5f * (finL + finR);
            finL = m;
            finR = m;
        }
        else if (effMon == kMonSide)
        {
            const float s = 0.5f * (finL - finR);
            finL = s;
            finR = s; // In-phase speaker audition prevents room cancellation
        }

        outL = dryBypassL * bypF + finL * (1.0f - bypF);
        outR = dryBypassR * bypF + finR * (1.0f - bypF);

        // 18. ITU-R BS.1770-4 LUFS, 4x True-Peak (dBTP), Phase Correlation & Telemetry
        lufsMeter.processStereo(outL, outR);

        float tpOutL = 0.0f, tpOutR = 0.0f;
        outTpDetector.processStereo(outL, outR, tpOutL, tpOutR);

        meterOutL = std::max(std::abs(outL), meterOutL * meterDecay);
        meterOutR = std::max(std::abs(outR), meterOutR * meterDecay);
        meterTpL  = std::max(tpOutL, meterTpL * meterDecay);
        meterTpR  = std::max(tpOutR, meterTpR * meterDecay);
        meterTHD += thdAlpha * (0.5f * thdSampleAccum - meterTHD);

        const double oL = static_cast<double>(outL);
        const double oR = static_cast<double>(outR);
        corrLL += corrAlpha * (oL * oL - corrLL);
        corrRR += corrAlpha * (oR * oR - corrRR);
        corrLR += corrAlpha * (oL * oR - corrLR);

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
            liveTpPeakL.store(meterTpL, std::memory_order_relaxed);
            liveTpPeakR.store(meterTpR, std::memory_order_relaxed);

            const double minV = std::min(vState[0], vState[1]);
            liveTubeV.store(static_cast<float>(minV), std::memory_order_relaxed);
            liveSagDb.store(static_cast<float>(20.0 * std::log10(std::max(0.01, minV))), std::memory_order_relaxed);
            liveTHD.store(meterTHD, std::memory_order_relaxed);
            liveWowOffset.store(lastWowMod, std::memory_order_relaxed);
            liveCapstanSpeed.store(static_cast<float>(capstanSpeed), std::memory_order_relaxed);
            liveMomentaryLufs.store(lufsMeter.getMomentaryLufs(), std::memory_order_relaxed);
            liveShortTermLufs.store(lufsMeter.getShortTermLufs(), std::memory_order_relaxed);
            liveLimGrDb.store(tpFinalizer.getLastGainReductionDb(), std::memory_order_relaxed);

            const double denom = std::sqrt(corrLL * corrRR);
            const float corr = (denom > 1e-9) ? static_cast<float>(std::clamp(corrLR / denom, -1.0, 1.0)) : 1.0f;
            liveStereoCorr.store(corr, std::memory_order_relaxed);
        }
    }

private:
    static void getTargetEmph(int eqMode, double& outFreq, double& outDb) noexcept
    {
        if (eqMode == kEqCCIR)      { outFreq = 4547.0; outDb = 5.5; }
        else if (eqMode == kEqFlat) { outFreq = 4000.0; outDb = 0.0; }
        else                        { outFreq = 3183.0; outDb = 6.5; }
    }

    inline double processTransformerIron(int ch, double x) noexcept
    {
        const double activeIron = curSteelMix + curNickelMix;
        if (activeIron <= 1e-4)
        {
            ironFluxLP[ch].processLP(x); // Keep state warm for click-free engagement
            return x;
        }

        // Faraday 1/f low-frequency core flux split (< 145 Hz saturates magnetic core; HF stays intermod-free)
        const double xLF = ironFluxLP[ch].processLP(x);
        const double xHF = x - xLF;

        // Steel Bus: warm asymmetric remanence + cubic silicon-steel core knee + 44 Hz inductance bump
        const double gSteel = 1.0 + 1.85 * curIronDrive;
        const double steelBiased = xLF + 0.085 * curIronDrive * xLF * std::abs(xLF);
        const double steelNorm = std::tanh(gSteel * 0.24) / 0.24;
        double ySteel = (std::tanh(gSteel * steelBiased) / std::max(0.2, steelNorm)) + xHF;
        ySteel = ironSteelLeakLP[ch].process(ironSteelRes[ch].process(ySteel));

        // Nickel Master: ultra-clean high-permeability symmetric core + 15.5 kHz secondary air sheen
        const double gNickel = 1.0 + 0.95 * curIronDrive;
        const double nickelNorm = std::tanh(gNickel * 0.24) / 0.24;
        double yNickel = (std::tanh(gNickel * xLF) / std::max(0.2, nickelNorm)) + xHF;
        yNickel = ironNickelAir[ch].process(yNickel);

        const double servoMix = std::max(0.0, 1.0 - activeIron);
        return x * servoMix + ySteel * curSteelMix + yNickel * curNickelMix;
    }

    double fs = 44100.0;
    double smoothAlpha = 0.001;
    bool firstTargetSet = false;
    bool offlineRenderActive = false;
    int coeffSubsample = 0;

    TapeParams target {};
    int activeOsMode = kOversample4x;
    int activeTpMode = kTpOff;
    int prevTpMode = kTpOff;
    float osCrossfade = 0.0f;
    float tpCrossfade = 0.0f;
    float osFadeStep = 0.002f;

    // Smoothed live parameters
    double curDrive = 1.0, curSag = 0.4, curIps = 15.0;
    double curWow = 0.0, curFlutter = 0.0, curBias = 0.0, curAsym = 0.0;
    double curOutputLin = 1.0, curMix = 1.0, curHiss = 0.0;
    double curLink = 0.8, curScrape = 0.1, curXtalk = 0.12, curBypass = 0.0;
    double curBumpScale = 1.0, curTzFlange = 0.0, curDelta = 0.0;
    double curSteelMix = 0.0, curNickelMix = 0.0, curIronDrive = 0.0;
    double curSagHpfHz = 20.0, curHfReproDb = 0.0, curMatrixMs = 0.0;
    double curSideDriveLin = 1.0, curWidth = 1.0, curMonoBassHz = 20.0, curTpCeilingLin = 0.89125;
    OxideProfile curOx { 1.05, 0.40, 0.36, 0.34, 0.016, 2.5, 1.00 };
    double curEmphFreq = 3183.0, curEmphDb = 6.5;

    // Tube B+ rail & HF self-erasure state
    double alphaRms = 0.001, alphaSlow = 0.0001, alphaDrain = 0.001, betaFast = 0.001, betaSlow = 0.0001;
    double hfEraseAlpha = 0.008, corrAlpha = 0.0002;
    double vState[2] { 1.0, 1.0 };
    double e1[2] { 0.0, 0.0 };
    double eRms[2] { 0.0, 0.0 };
    double eSlow[2] { 0.0, 0.0 };
    double hfEraseEnv[2] { 0.0, 0.0 };
    double corrLL = 1e-6, corrRR = 1e-6, corrLR = 1e-6;

    // Per-channel DSP blocks
    IntegerPdcOversampler oversampler[2];
    JilesAthertonSolver ja[2];
    TptSVF preEmph[2];
    TptSVF deEmph[2];
    TptSVF gapLoss[2];
    TptSVF headBump[2];
    TptSVF faradayHP[2];
    TptSVF reproShelf[2];
    TptSVF ironSteelRes[2];
    TptSVF ironSteelLeakLP[2];
    TptSVF ironNickelAir[2];
    TptOnePole ironFluxLP[2];
    TptOnePole sagScHP[2];
    TptOnePole hfEraseHP[2];
    TptOnePole hfEraseLP[2];
    TptOnePole dcBlocker[2];
    TptOnePole pinkLP1[2];
    TptOnePole pinkLP2[2];
    TptOnePole xtalkLP[2];
    TptOnePole ellipticalSideHP;

    TruePeakFinalizer tpFinalizer;
    TruePeakDetector4x outTpDetector;
    KWeightedLufsMeter lufsMeter;

    uint32_t rngState[2] { 0x13579BDFu, 0x2468ACE1u };
    double hissEnv[2] { 0.0, 0.0 };
    double hissEnvAlpha = 0.001;

    // Transport modulation, PDC/TZF dry buffer & Inertial Tape-Stop buffer
    std::vector<float> transportBuf[2];
    std::vector<float> dryDelayBuf[2];
    std::vector<float> stopBuf[2];
    int maxTransportSamples = 4096;
    int maxDryDelaySamples = 2048;
    int maxStopSamples = 131072;
    int transportWriteIdx = 0;
    int dryWriteIdx = 0;
    int stopWriteIdx = 0;

    // Inertial Capstan Tape-Stop state
    double capstanSpeed = 1.0;
    double stopLagSamples = 0.0;
    double stopDecayMul = 0.9998;
    double stopCoulomb = 0.000004;
    double startAccAlpha = 0.0003;
    double rejoinDecay = 0.999;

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
    float meterTpL = 0.0f, meterTpR = 0.0f;
    float meterTHD = 0.0f;
    int telemetryCounter = 0;

    std::atomic<float> liveInPeakL { 0.0f }, liveInPeakR { 0.0f };
    std::atomic<float> liveOutPeakL { 0.0f }, liveOutPeakR { 0.0f };
    std::atomic<float> liveTpPeakL { 0.0f }, liveTpPeakR { 0.0f };
    std::atomic<float> liveSagDb { 0.0f };
    std::atomic<float> liveTHD { 0.0f };
    std::atomic<float> liveWowOffset { 0.0f };
    std::atomic<float> liveTubeV { 1.0f };
    std::atomic<float> liveCapstanSpeed { 1.0f };
    std::atomic<float> liveMomentaryLufs { -70.0f };
    std::atomic<float> liveShortTermLufs { -70.0f };
    std::atomic<float> liveLimGrDb { 0.0f };
    std::atomic<float> liveStereoCorr { 1.0f };

    std::array<std::atomic<float>, kHysteresisTracePoints> traceH {};
    std::array<std::atomic<float>, kHysteresisTracePoints> traceM {};
    std::atomic<int> traceWriteIdx { 0 };

    inline double nextWhiteNoise(int ch) noexcept
    {
        uint32_t s = rngState[ch];
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        rngState[ch] = s;
        return static_cast<double>(static_cast<int32_t>(s)) * (1.0 / 2147483648.0);
    }

    void updateFilterCoefficients() noexcept
    {
        double fcGap = (curIps * 980.0 * curOx.gapScale) * std::pow(2.0, -0.45 * curBias);
        fcGap = std::clamp(fcGap, 2800.0, 19500.0);

        const double fBump = std::clamp(curIps * 3.4, 24.0, 115.0);
        const double bumpGainDb = (curOx.bumpDb * curBumpScale) * (1.0 - 0.25 * ((curIps - 7.5) / 22.5));
        const double steelBumpDb = 0.78 * (0.35 + 0.65 * curIronDrive);
        const double nickelAirDb = 0.45 * (0.35 + 0.65 * curIronDrive);

        for (int ch = 0; ch < 2; ++ch)
        {
            ja[ch].configureSmooth(curOx, curBias);
            gapLoss[ch].setLowPass(fcGap, 0.72, fs);
            headBump[ch].setBell(fBump, 1.45, bumpGainDb, fs);
            faradayHP[ch].setHighPass(23.0, 0.7071, fs);
            preEmph[ch].setHighShelf(curEmphFreq, 0.7071, curEmphDb, fs);
            deEmph[ch].setHighShelf(curEmphFreq, 0.7071, -curEmphDb, fs);
            reproShelf[ch].setHighShelf(7500.0, 0.7071, curHfReproDb, fs);
            ironSteelRes[ch].setBell(44.0, 0.95, steelBumpDb, fs);
            ironNickelAir[ch].setHighShelf(15500.0, 0.7071, nickelAirDb, fs);
            sagScHP[ch].setCutoff(curSagHpfHz, fs);
        }
        ellipticalSideHP.setCutoff(curMonoBassHz, fs);
    }

    inline void processTransportStereo(float& sigL, float& sigR, double flangeEngage) noexcept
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

        const double rateRatio = 44100.0 / fs;
        const double sqrtRatio = std::sqrt(rateRatio);
        for (int ch = 0; ch < 2; ++ch)
        {
            const double wNoise = nextWhiteNoise(ch);
            driftState[ch] += (-0.0022 * rateRatio) * driftState[ch] + (0.00055 * sqrtRatio) * wNoise;
            driftState[ch] = std::clamp(driftState[ch], -1.0, 1.0);
        }

        const double centerDelaySec = 0.0042 * flangeEngage;
        const double commonFlutter  = 0.62 * std::sin(flutterPhase1) + 0.38 * std::cos(flutterPhase2);
        const double scrapeModSec   = std::sin(scrapePhase) * (curScrape * 0.000014);
        const double azAllow        = 1.0 - curMatrixMs;

        float* outs[2] = { &sigL, &sigR };
        for (int ch = 0; ch < 2; ++ch)
        {
            const double azPhase = (ch == 1) ? (1.0 - curLink) * 0.85 * azAllow : 0.0;
            const double effLink = 1.0 - (1.0 - curLink) * azAllow;
            const double linkedDrift = effLink * driftState[0] + (1.0 - effLink) * driftState[ch];

            const double wowUnit  = (0.72 * std::sin(wowPhase + azPhase) + 0.28 * linkedDrift) * (curWow * curWow);
            const double flutUnit = commonFlutter * (curFlutter * curFlutter);

            const double offsetSec = wowUnit * 0.00145 + flutUnit * 0.00055 + scrapeModSec;
            if (ch == 0)
                lastWowMod = static_cast<float>(wowUnit * 0.8 + flutUnit * 0.4);

            double delaySamples = (centerDelaySec + offsetSec) * fs;
            if (flangeEngage < 1e-3 && std::abs(scrapeModSec) > 0.0)
                delaySamples = (0.00005 + scrapeModSec) * fs;

            delaySamples = std::clamp(delaySamples, 0.0, static_cast<double>(maxTransportSamples - 5));
            *outs[ch] = readCausalHermite(transportBuf[ch], transportWriteIdx, maxTransportSamples, delaySamples);
        }

        transportWriteIdx = (transportWriteIdx + 1) % maxTransportSamples;
    }

    inline void processInertialTapeStop(float& sigL, float& sigR) noexcept
    {
        stopBuf[0][static_cast<size_t>(stopWriteIdx)] = sigL;
        stopBuf[1][static_cast<size_t>(stopWriteIdx)] = sigR;

        if (target.tapeStop)
        {
            capstanSpeed = std::max(0.0, capstanSpeed * stopDecayMul - stopCoulomb);
        }
        else if (capstanSpeed < 1.0)
        {
            capstanSpeed = std::min(1.0, capstanSpeed + startAccAlpha * (1.04 - capstanSpeed));
        }

        if (capstanSpeed >= 0.9999 && stopLagSamples <= 1e-4)
        {
            capstanSpeed = 1.0;
            stopLagSamples = 0.0;
            stopWriteIdx = (stopWriteIdx + 1) % maxStopSamples;
            return;
        }

        if (capstanSpeed < 1.0)
        {
            stopLagSamples = std::min(static_cast<double>(maxStopSamples - 8),
                                      stopLagSamples + (1.0 - capstanSpeed));
        }
        else
        {
            stopLagSamples *= rejoinDecay;
            if (stopLagSamples < 1e-3)
                stopLagSamples = 0.0;
        }

        const float faradayGain = static_cast<float>(std::pow(capstanSpeed, 0.65));
        const float delayedL = readCausalHermite(stopBuf[0], stopWriteIdx, maxStopSamples, stopLagSamples) * faradayGain;
        const float delayedR = readCausalHermite(stopBuf[1], stopWriteIdx, maxStopSamples, stopLagSamples) * faradayGain;

        if (capstanSpeed >= 1.0 && stopLagSamples < 32.0)
        {
            const float blend = static_cast<float>(stopLagSamples / 32.0);
            sigL = sigL * (1.0f - blend) + delayedL * blend;
            sigR = sigR * (1.0f - blend) + delayedR * blend;
        }
        else
        {
            sigL = delayedL;
            sigR = delayedR;
        }

        stopWriteIdx = (stopWriteIdx + 1) % maxStopSamples;
    }
};

} // namespace vts
