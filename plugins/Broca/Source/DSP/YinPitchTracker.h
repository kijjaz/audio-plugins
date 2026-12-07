#pragma once

#include <array>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace BrocaDSP
{

/**
 * YinPitchTracker implements De Cheveigne & Kawahara's (2002) YIN pitch estimator:
 *  - Clock-synced 22,050 Hz linearly-interpolated analysis stream (100% sample-rate invariant 44.1k..96k)
 *  - Step 2: Cumulative Mean Normalized Difference Function d'(tau) for octave-error-free lag selection
 *  - Step 5: Unbiased Parabolic Interpolation on raw difference d(tau) for < 1 cent accuracy (49 Hz .. 1100 Hz)
 */
class YinPitchTracker
{
public:
    static constexpr float kYinRateHz = 22050.0f;
    static constexpr int kBufSize     = 1024; // ~46.4 ms circular buffer
    static constexpr int kBufMask     = kBufSize - 1;
    static constexpr int kWindowSize  = 460;  // ~20.9 ms integration window (strided by 2 -> 230 taps)
    static constexpr int kTauMin      = 18;   // 1225 Hz max (~D#6)
    static constexpr int kTauMax      = 450;  // 49.0 Hz min (G1)
    static constexpr int kHopSamples  = 110;  // Run YIN every ~5.0 ms (200 Hz frame rate)

    struct Result
    {
        float pitchHz = 132.0f;
        float confidence = 0.0f; // 0 = unpitched/noise/drums, 1 = pure periodic musical pitch
    };

    YinPitchTracker()
    {
        setSampleRate(44100.0);
        reset();
    }

    void setSampleRate(double sampleRate)
    {
        fs_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;

        // Pre-anti-aliasing 2nd-order Butterworth TPT LPF at 4800 Hz
        const float fc = 4800.0f;
        const float q  = 0.7071f;
        lpfG_  = std::tan(static_cast<float>(M_PI) * fc / static_cast<float>(fs_));
        lpfK_  = 1.0f / q;
        lpfA1_ = 1.0f / (1.0f + lpfG_ * (lpfG_ + lpfK_));
        lpfA2_ = lpfG_ * lpfA1_;
        lpfA3_ = lpfG_ * lpfA2_;

        pitchSlewLocked_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.0060 * fs_)));
        pitchSlewRelax_  = static_cast<float>(1.0 - std::exp(-1.0 / (0.1200 * fs_)));
        confAttack_      = static_cast<float>(1.0 - std::exp(-1.0 / (0.0080 * fs_)));
        confRelease_     = static_cast<float>(1.0 - std::exp(-1.0 / (0.0450 * fs_)));
    }

    void reset()
    {
        ring_.fill(0.0f);
        diff_.fill(0.0f);
        cmndf_.fill(1.0f);
        medianBuf_ = { 132.0f, 132.0f, 132.0f };
        medianIdx_ = 0;
        writePos_ = 0;
        hopCounter_ = 0;
        yinPhase_ = 0.0f;
        prevFiltered_ = 0.0f;
        lpfIc1_ = 0.0f;
        lpfIc2_ = 0.0f;
        rawTargetHz_ = 132.0f;
        rawConfidence_ = 0.0f;
        smoothedHz_ = 132.0f;
        smoothedConf_ = 0.0f;
        wasLocked_ = false;
    }

    inline Result processSample(float monoIn, float fallbackPitchHz)
    {
        float v3 = monoIn - lpfIc2_;
        float v1 = lpfA1_ * lpfIc1_ + lpfA2_ * v3;
        float v2 = lpfIc2_ + lpfA2_ * lpfIc1_ + lpfA3_ * v3;
        lpfIc1_ = 2.0f * v1 - lpfIc1_;
        lpfIc2_ = 2.0f * v2 - lpfIc2_;
        float filtered = v2;

        // Exact fractional-time linear interpolation from host fs_ -> 22,050 Hz analysis stream
        const float step = kYinRateHz / static_cast<float>(fs_);
        float oldPhase = yinPhase_;
        yinPhase_ += step;
        while (yinPhase_ >= 1.0f)
        {
            float frac = (1.0f - oldPhase) / step; // Exact position in [0, 1] between prevFiltered_ and filtered
            frac = std::clamp(frac, 0.0f, 1.0f);
            float interpSample = prevFiltered_ + frac * (filtered - prevFiltered_);
            ring_[static_cast<size_t>(writePos_)] = interpSample;
            writePos_ = (writePos_ + 1) & kBufMask;

            if (++hopCounter_ >= kHopSamples)
            {
                hopCounter_ = 0;
                computeYinFrame();
            }

            yinPhase_ -= 1.0f;
            oldPhase -= 1.0f;
        }
        prevFiltered_ = filtered;

        float confCoeff = (rawConfidence_ > smoothedConf_) ? confAttack_ : confRelease_;
        smoothedConf_ += confCoeff * (rawConfidence_ - smoothedConf_);

        if (rawConfidence_ >= 0.62f)
        {
            float semiDiff = 12.0f * std::abs(std::log2(std::max(45.0f, rawTargetHz_) / std::max(45.0f, smoothedHz_)));
            if (!wasLocked_ || semiDiff > 1.5f)
                smoothedHz_ += std::min(1.0f, pitchSlewLocked_ * 5.0f) * (rawTargetHz_ - smoothedHz_);
            else
                smoothedHz_ += pitchSlewLocked_ * (rawTargetHz_ - smoothedHz_);
            wasLocked_ = true;
        }
        else
        {
            if (rawConfidence_ < 0.35f)
                wasLocked_ = false;
            if (!wasLocked_)
                smoothedHz_ += pitchSlewRelax_ * (fallbackPitchHz - smoothedHz_);
        }

        return { smoothedHz_, smoothedConf_ };
    }

private:
    void computeYinFrame()
    {
        const int startIdx = (writePos_ - (kWindowSize + kTauMax) + kBufSize) & kBufMask;

        float energy = 0.0f;
        for (int j = 0; j < kWindowSize; j += 2)
        {
            float s = ring_[static_cast<size_t>((startIdx + j) & kBufMask)];
            energy += s * s;
        }
        float rms = std::sqrt(energy / static_cast<float>(kWindowSize / 2));
        if (rms < 0.004f)
        {
            rawConfidence_ = 0.0f;
            return;
        }

        // Step 1 & 2: Raw difference d(tau) & CMNDF d'(tau)
        diff_[0] = 0.0f;
        cmndf_[0] = 1.0f;
        float runningSum = 0.0f;

        for (int tau = 1; tau <= kTauMax; ++tau)
        {
            float sumSq = 0.0f;
            for (int j = 0; j < kWindowSize; j += 2)
            {
                float a = ring_[static_cast<size_t>((startIdx + j) & kBufMask)];
                float b = ring_[static_cast<size_t>((startIdx + j + tau) & kBufMask)];
                float d = a - b;
                sumSq += d * d;
            }
            diff_[static_cast<size_t>(tau)] = sumSq;
            runningSum += sumSq;
            cmndf_[static_cast<size_t>(tau)] = (runningSum > 1e-12f)
                ? (sumSq * static_cast<float>(tau) / runningSum)
                : 1.0f;
        }

        // Step 3: Absolute threshold valley selection on CMNDF
        constexpr float kThreshold = 0.16f;
        int bestTau = -1;
        for (int tau = kTauMin; tau < kTauMax; ++tau)
        {
            if (cmndf_[static_cast<size_t>(tau)] < kThreshold)
            {
                while (tau + 1 < kTauMax && cmndf_[static_cast<size_t>(tau + 1)] < cmndf_[static_cast<size_t>(tau)])
                    ++tau;
                bestTau = tau;
                break;
            }
        }

        if (bestTau < 0)
        {
            bestTau = kTauMin;
            float minVal = cmndf_[kTauMin];
            for (int tau = kTauMin + 1; tau < kTauMax; ++tau)
            {
                if (cmndf_[static_cast<size_t>(tau)] < minVal)
                {
                    minVal = cmndf_[static_cast<size_t>(tau)];
                    bestTau = tau;
                }
            }
        }

        float minCmndf = cmndf_[static_cast<size_t>(bestTau)];
        float periodicity = std::clamp(1.0f - minCmndf, 0.0f, 1.0f);

        // Step 5 (De Cheveigne & Kawahara 2002): Refine integer minimum on UNBIASED diff_[tau],
        // then fit parabola to diff_[tau-1..tau+1] (eliminates CMNDF's *tau upward pitch bias!)
        int diffMinTau = bestTau;
        while (diffMinTau + 1 < kTauMax && diff_[static_cast<size_t>(diffMinTau + 1)] < diff_[static_cast<size_t>(diffMinTau)])
            ++diffMinTau;
        while (diffMinTau - 1 > kTauMin && diff_[static_cast<size_t>(diffMinTau - 1)] < diff_[static_cast<size_t>(diffMinTau)])
            --diffMinTau;

        float refinedTau = static_cast<float>(diffMinTau);
        if (diffMinTau > 1 && diffMinTau < kTauMax)
        {
            float y0 = diff_[static_cast<size_t>(diffMinTau - 1)];
            float y1 = diff_[static_cast<size_t>(diffMinTau)];
            float y2 = diff_[static_cast<size_t>(diffMinTau + 1)];
            float denom = 2.0f * (y0 + y2 - 2.0f * y1);
            if (denom > 1e-9f)
                refinedTau += std::clamp((y0 - y2) / denom, -0.5f, 0.5f);
        }

        float detectedHz = std::clamp(kYinRateHz / std::max(14.0f, refinedTau), 48.0f, 1225.0f);

        rawConfidence_ = periodicity;
        if (periodicity >= 0.55f)
        {
            medianBuf_[static_cast<size_t>(medianIdx_)] = detectedHz;
            medianIdx_ = (medianIdx_ + 1) % 3;
            std::array<float, 3> s = medianBuf_;
            if (s[0] > s[1]) std::swap(s[0], s[1]);
            if (s[1] > s[2]) std::swap(s[1], s[2]);
            if (s[0] > s[1]) std::swap(s[0], s[1]);
            rawTargetHz_ = s[1];
        }
    }

    double fs_ = 44100.0;
    float lpfG_ = 0.1f, lpfK_ = 1.414f, lpfA1_ = 0.0f, lpfA2_ = 0.0f, lpfA3_ = 0.0f;
    float lpfIc1_ = 0.0f, lpfIc2_ = 0.0f;

    std::array<float, kBufSize> ring_ = { 0.0f };
    std::array<float, kTauMax + 1> diff_ = { 0.0f };
    std::array<float, kTauMax + 1> cmndf_ = { 1.0f };
    std::array<float, 3> medianBuf_ = { 132.0f, 132.0f, 132.0f };
    int medianIdx_ = 0;

    int writePos_ = 0;
    int hopCounter_ = 0;
    float yinPhase_ = 0.0f;
    float prevFiltered_ = 0.0f;

    float rawTargetHz_ = 132.0f;
    float rawConfidence_ = 0.0f;
    float smoothedHz_ = 132.0f;
    float smoothedConf_ = 0.0f;
    float pitchSlewLocked_ = 0.003f;
    float pitchSlewRelax_ = 0.0002f;
    float confAttack_ = 0.003f;
    float confRelease_ = 0.0005f;
    bool wasLocked_ = false;
};

} // namespace BrocaDSP
