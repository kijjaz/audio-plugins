#pragma once

#include "FIRDesigner.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace FriedTofuDSP
{

/**
 * Pure C++17 Zero-Allocation Complementary 3-Band Linear-Phase FIR Crossover.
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
        }
        writePos = 0;
    }

    void setCrossoverFrequencies(double fc1, double fc2) noexcept
    {
        const double clamped1 = std::clamp(fc1, 40.0, 2000.0);
        const double clamped2 = std::clamp(fc2, clamped1 + 120.0, sampleRate * 0.45);
        if (std::abs(clamped1 - currentFc1) > 0.75 || std::abs(clamped2 - currentFc2) > 0.75)
            updateCoefficients(clamped1, clamped2, false);
    }

    int getLatencySamples() const noexcept { return totalLatency; }
    int getNumTaps() const noexcept        { return numTaps; }
    double getFc1() const noexcept         { return currentFc1; }
    double getFc2() const noexcept         { return currentFc2; }

    inline void processSample(int ch, float inSample, float& outLow, float& outMid, float& outHigh) noexcept
    {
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
    }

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
};

} // namespace FriedTofuDSP
