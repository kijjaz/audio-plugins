#pragma once

#include "FIRDesigner.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace FriedTofuDSP
{

enum CrossoverMode : int
{
    kCrossoverLinearPhase = 0,
    kCrossoverMinimumPhase = 1
};

namespace mb_xover_detail
{
struct TptBw2
{
    double ic1eq = 0.0, ic2eq = 0.0;
    double g = 0.0, a1 = 0.0, a2 = 0.0, a3 = 0.0;
    static constexpr double k = 1.4142135623730951; // sqrt(2)

    void reset() noexcept { ic1eq = 0.0; ic2eq = 0.0; }

    void setCutoff(double fc, double fs) noexcept
    {
        const double f = std::clamp(fc, 20.0, fs * 0.45);
        g = std::tan(3.14159265358979323846 * f / fs);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline double processLP(double v0) noexcept
    {
        const double v3 = v0 - ic2eq;
        const double v1 = a1 * ic1eq + a2 * v3;
        const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0 * v1 - ic1eq;
        ic2eq = 2.0 * v2 - ic2eq;
        return v2;
    }

    inline double processHP(double v0) noexcept
    {
        const double v3 = v0 - ic2eq;
        const double v1 = a1 * ic1eq + a2 * v3;
        const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0 * v1 - ic1eq;
        ic2eq = 2.0 * v2 - ic2eq;
        return v0 - k * v1 - v2;
    }

    inline double processAP(double v0) noexcept
    {
        const double v3 = v0 - ic2eq;
        const double v1 = a1 * ic1eq + a2 * v3;
        const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0 * v1 - ic1eq;
        ic2eq = 2.0 * v2 - ic2eq;
        return v0 - 2.0 * k * v1;
    }
};
} // namespace mb_xover_detail

/**
 * Pure C++17 Zero-Allocation Complementary 3-Band Linear-Phase FIR & Minimum-Phase LR4 Crossover.
 *
 * Tree structure:
 *   LowMid   = LP2(x)
 *   High     = z^{-tau} * (z^{-tau} * x - LowMid)
 *   Low      = LP1(LowMid)
 *   Mid      = z^{-tau} * LowMid - Low
 *
 * Exact mathematical reconstruction identity:
 *   Low + Mid + High == z^{-2*tau} * x  (to float32 machine precision ~ -140 dB!)
 *
 * Tap length scales strictly with sample rate (~5.76 ms window) so transition
 * steepness from 60..1200 Hz is invariant across 44.1 kHz, 48 kHz, and 96 kHz.
 */
class LinearPhaseCrossover3Band
{
public:
    LinearPhaseCrossover3Band() = default;

    void prepare(double sampleRateHz)
    {
        sampleRate = std::max(8000.0, sampleRateHz);
        numTaps = FIRDesigner::computeSampleRateScaledTaps(sampleRate);
        tau = (numTaps - 1) / 2;
        totalLatency = tau * 2;

        // Power-of-two ring buffer >= MaxTaps + 64
        histMask = 2047;
        for (int ch = 0; ch < 2; ++ch)
        {
            lp2Hist[ch].fill(0.0f);
            lp1Hist[ch].fill(0.0f);
            highDelayBuf[ch].fill(0.0f);
        }
        writePos = 0;

        updateCoefficients(currentFc1, currentFc2, true);
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            lp2Hist[ch].fill(0.0f);
            lp1Hist[ch].fill(0.0f);
            highDelayBuf[ch].fill(0.0f);
            for (int s = 0; s < 2; ++s)
            {
                lrLow1[ch][s].reset();
                lrHigh1[ch][s].reset();
                lrLow2[ch][s].reset();
                lrHigh2[ch][s].reset();
            }
            apLowMatch[ch].reset();
        }
        writePos = 0;
    }

    void setMode(int m) noexcept
    {
        const int clamped = (m == kCrossoverMinimumPhase) ? kCrossoverMinimumPhase : kCrossoverLinearPhase;
        if (clamped != mode)
        {
            mode = clamped;
            reset();
        }
    }

    int getMode() const noexcept { return mode; }

    void setCrossoverFrequencies(double fc1, double fc2) noexcept
    {
        const double clamped1 = std::clamp(fc1, 40.0, 2000.0);
        const double clamped2 = std::clamp(fc2, clamped1 + 120.0, sampleRate * 0.45);
        if (std::abs(clamped1 - currentFc1) > 0.75 || std::abs(clamped2 - currentFc2) > 0.75)
            updateCoefficients(clamped1, clamped2, false);
    }

    int getLatencySamples() const noexcept { return (mode == kCrossoverMinimumPhase) ? 0 : totalLatency; }
    int getNumTaps() const noexcept        { return numTaps; }
    double getFc1() const noexcept         { return currentFc1; }
    double getFc2() const noexcept         { return currentFc2; }

    inline void processSample(int ch, float inSample, float& outLow, float& outMid, float& outHigh) noexcept
    {
        if (mode == kCrossoverMinimumPhase)
        {
            const double x = static_cast<double>(inSample);
            const double lowRaw = lrLow1[ch][1].processLP(lrLow1[ch][0].processLP(x));
            const double midHi  = lrHigh1[ch][1].processHP(lrHigh1[ch][0].processHP(x));
            outLow  = static_cast<float>(apLowMatch[ch].processAP(lowRaw));
            outMid  = static_cast<float>(lrLow2[ch][1].processLP(lrLow2[ch][0].processLP(midHi)));
            outHigh = static_cast<float>(lrHigh2[ch][1].processHP(lrHigh2[ch][0].processHP(midHi)));
            return;
        }

        // Stage 1: LowMid = LP2(in) using symmetric FIR folding (half the multiplies!)
        auto& h2 = lp2Hist[ch];
        h2[static_cast<size_t>(writePos)] = inSample;

        float lowMid = coeffs2[static_cast<size_t>(tau)] * h2[static_cast<size_t>((writePos - tau) & histMask)];
        for (int k = 0; k < tau; ++k)
        {
            const int a = (writePos - k) & histMask;
            const int b = (writePos - (numTaps - 1 - k)) & histMask;
            lowMid += coeffs2[static_cast<size_t>(k)] * (h2[static_cast<size_t>(a)] + h2[static_cast<size_t>(b)]);
        }

        // High_stage1 = z^{-tau} * in - LowMid; delay by another tau to match total latency 2*tau
        const float delayedIn = h2[static_cast<size_t>((writePos - tau) & histMask)];
        const float highRaw = delayedIn - lowMid;

        auto& hDelay = highDelayBuf[ch];
        hDelay[static_cast<size_t>(writePos)] = highRaw;
        outHigh = hDelay[static_cast<size_t>((writePos - tau) & histMask)];

        // Stage 2: Low = LP1(LowMid), Mid = z^{-tau} * LowMid - Low
        auto& h1 = lp1Hist[ch];
        h1[static_cast<size_t>(writePos)] = lowMid;

        float low = coeffs1[static_cast<size_t>(tau)] * h1[static_cast<size_t>((writePos - tau) & histMask)];
        for (int k = 0; k < tau; ++k)
        {
            const int a = (writePos - k) & histMask;
            const int b = (writePos - (numTaps - 1 - k)) & histMask;
            low += coeffs1[static_cast<size_t>(k)] * (h1[static_cast<size_t>(a)] + h1[static_cast<size_t>(b)]);
        }

        const float delayedLowMid = h1[static_cast<size_t>((writePos - tau) & histMask)];
        outLow = low;
        outMid = delayedLowMid - low;
    }

    inline void advanceWriteIndex() noexcept
    {
        writePos = (writePos + 1) & histMask;
    }

private:
    void updateCoefficients(double fc1, double fc2, bool /*force*/) noexcept
    {
        currentFc1 = fc1;
        currentFc2 = fc2;
        FIRDesigner::designLowPassInPlace(coeffs1.data(), numTaps, currentFc1, sampleRate);
        FIRDesigner::designLowPassInPlace(coeffs2.data(), numTaps, currentFc2, sampleRate);
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int s = 0; s < 2; ++s)
            {
                lrLow1[ch][s].setCutoff(currentFc1, sampleRate);
                lrHigh1[ch][s].setCutoff(currentFc1, sampleRate);
                lrLow2[ch][s].setCutoff(currentFc2, sampleRate);
                lrHigh2[ch][s].setCutoff(currentFc2, sampleRate);
            }
            apLowMatch[ch].setCutoff(currentFc2, sampleRate);
        }
    }

    int mode = kCrossoverLinearPhase;
    double sampleRate = 48000.0;
    int numTaps = 277;
    int tau = 138;
    int totalLatency = 276;
    int histMask = 2047;
    int writePos = 0;

    double currentFc1 = 250.0;
    double currentFc2 = 3000.0;

    std::array<float, FIRDesigner::MaxTaps> coeffs1 {};
    std::array<float, FIRDesigner::MaxTaps> coeffs2 {};
    std::array<std::array<float, 2048>, 2> lp2Hist {};
    std::array<std::array<float, 2048>, 2> lp1Hist {};
    std::array<std::array<float, 2048>, 2> highDelayBuf {};

    mb_xover_detail::TptBw2 lrLow1[2][2] {};
    mb_xover_detail::TptBw2 lrHigh1[2][2] {};
    mb_xover_detail::TptBw2 lrLow2[2][2] {};
    mb_xover_detail::TptBw2 lrHigh2[2][2] {};
    mb_xover_detail::TptBw2 apLowMatch[2] {};
};

} // namespace FriedTofuDSP
