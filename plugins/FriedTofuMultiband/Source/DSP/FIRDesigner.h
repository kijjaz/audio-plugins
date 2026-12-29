#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace FriedTofuDSP
{

/**
 * Zero-allocation linear-phase low-pass FIR designer using 4-term Blackman-Harris window.
 * Guarantees odd tap length (Type-I symmetric FIR, exact integer group delay tau = (N-1)/2)
 * and exact unity DC sum = 1.0.
 */
class FIRDesigner
{
public:
    static constexpr int MaxTaps = 1151; // Supports up to 192 kHz with 5.76 ms kernel!

    static int computeSampleRateScaledTaps(double sampleRate) noexcept
    {
        // 255 taps @ 44.1 kHz, 277 @ 48 kHz, 555 @ 96 kHz, 1111 @ 192 kHz
        const int half = std::clamp(static_cast<int>(std::lround(127.0 * sampleRate / 44100.0)), 63, (MaxTaps - 1) / 2);
        return 2 * half + 1;
    }

    static void designLowPassInPlace(float* outCoeffs, int numTaps, double cutoffHz, double sampleRate) noexcept
    {
        numTaps = std::clamp((numTaps % 2 == 0) ? (numTaps + 1) : numTaps, 3, MaxTaps);
        const double fc = std::clamp(cutoffHz / sampleRate, 1e-4, 0.49);
        const int M = numTaps - 1;
        const int mid = M / 2;

        constexpr double pi = 3.14159265358979323846;
        constexpr double a0 = 0.35875;
        constexpr double a1 = 0.48829;
        constexpr double a2 = 0.14128;
        constexpr double a3 = 0.01168;

        double sum = 0.0;
        for (int n = 0; n < numTaps; ++n)
        {
            double sinc;
            if (n == mid)
            {
                sinc = 2.0 * fc;
            }
            else
            {
                const double x = pi * static_cast<double>(n - mid);
                sinc = std::sin(2.0 * fc * x) / x;
            }

            const double ratio = static_cast<double>(n) / static_cast<double>(M);
            const double w = a0
                           - a1 * std::cos(2.0 * pi * ratio)
                           + a2 * std::cos(4.0 * pi * ratio)
                           - a3 * std::cos(6.0 * pi * ratio);

            const double h = sinc * w;
            outCoeffs[n] = static_cast<float>(h);
            sum += h;
        }

        if (std::abs(sum) > 1e-12)
        {
            const float norm = static_cast<float>(1.0 / sum);
            for (int n = 0; n < numTaps; ++n)
                outCoeffs[n] *= norm;
        }
    }
};

} // namespace FriedTofuDSP
