#pragma once

#include <cmath>
#include <algorithm>

namespace KindnesDSP
{

/**
 * Ricoh 2A03 Non-Linear DAC Mixing Bus.
 * 
 * Implements the authentic MOS resistor-ladder non-linear DAC transfer curves:
 * 
 *                  95.88
 *   pulse_out = ---------------------------
 *                (8128 / (p1 + p2)) + 100
 * 
 *                         159.79
 *   tnd_out   = --------------------------------------------
 *                     1
 *               ---------------------------------  + 100
 *                (tri/8227 + noise/12241 + dmc/22638)
 * 
 * Crucially, because triangle, noise, and DMC share the same resistive divider network,
 * high-level DPCM samples dynamically reduce ("duck") the triangle and noise channels!
 */
class NonLinearDAC
{
public:
    NonLinearDAC() = default;

    /**
     * Computes the mixed output.
     * @param p1 Pulse 1 level [0..15]
     * @param p2 Pulse 2 level [0..15]
     * @param tri Triangle level [0..15]
     * @param noise Noise level [0..15]
     * @param dmc DPCM counter level [0..127]
     * @param authenticDacMode If true, applies non-linear resistive curves; if false, performs linear sum
     * @return Normalized audio sample roughly in [-1.0, 1.0]
     */
    static inline float mix(float p1, float p2, float tri, float noise, float dmc, bool authenticDacMode = true) noexcept
    {
        if (authenticDacMode)
        {
            // --- 1. Pulse Non-Linear Network ---
            float pulseSum = p1 + p2;
            float pulseOut = 0.0f;
            if (pulseSum > 0.0001f)
            {
                pulseOut = 95.88f / ((8128.0f / pulseSum) + 100.0f);
            }

            // --- 2. Triangle / Noise / DPCM (TND) Non-Linear Network ---
            float tndDenom = (tri / 8227.0f) + (noise / 12241.0f) + (dmc / 22638.0f);
            float tndOut = 0.0f;
            if (tndDenom > 0.000001f)
            {
                tndOut = 159.79f / ((1.0f / tndDenom) + 100.0f);
            }

            // In 2A03 hardware, resting DPCM counter is 64 when idle; subtracting exact resting TND
            // bias eliminates startup DC thumps and guarantees 0.0f silence when voices are idle or routed to Aux.
            constexpr float kIdleRestOut = 159.79f / ((1.0f / (64.0f / 22638.0f)) + 100.0f);
            float total = pulseOut + tndOut;
            return (total - kIdleRestOut) * 1.8f;
        }
        else
        {
            // Linear digital mode (scaled to similar nominal loudness)
            float pNorm = (p1 + p2) / 30.0f;
            float tNorm = tri / 15.0f;
            float nNorm = noise / 15.0f;
            float dNorm = (dmc - 64.0f) / 64.0f;

            float linSum = 0.40f * pNorm + 0.30f * tNorm + 0.20f * nNorm + 0.25f * dNorm;
            return linSum * 0.65f;
        }
    }

    /**
     * Isolated per-voice stem transfer curves for Multi-Output DAW buses (Pulse 1, Pulse 2, Triangle, Noise, DPCM).
     * Preserves authentic 2A03 non-linear compression curve per channel while returning AC-ready waveforms
     * scaled to match Main Out nominal loudness.
     */
    static inline float stemPulse(float p, bool authenticDacMode = true) noexcept
    {
        if (p <= 0.0001f)
            return 0.0f;
        if (authenticDacMode)
        {
            const float out = 95.88f / ((8128.0f / p) + 100.0f);
            return out * 1.8f;
        }
        return (p / 15.0f) * 0.20f * 0.65f * 2.0f;
    }

    static inline float stemTriangle(float tri, bool authenticDacMode = true) noexcept
    {
        if (tri <= 0.0001f)
            return 0.0f;
        if (authenticDacMode)
        {
            const float denom = tri / 8227.0f;
            const float out = 159.79f / ((1.0f / denom) + 100.0f);
            return out * 1.8f;
        }
        return (tri / 15.0f) * 0.30f * 0.65f * 2.0f;
    }

    static inline float stemNoise(float noise, bool authenticDacMode = true) noexcept
    {
        if (noise <= 0.0001f)
            return 0.0f;
        if (authenticDacMode)
        {
            const float denom = noise / 12241.0f;
            const float out = 159.79f / ((1.0f / denom) + 100.0f);
            return out * 1.8f;
        }
        return (noise / 15.0f) * 0.20f * 0.65f * 2.0f;
    }

    static inline float stemDpcm(float dmc, bool authenticDacMode = true) noexcept
    {
        if (std::abs(dmc - 64.0f) <= 0.001f)
            return 0.0f;
        if (authenticDacMode)
        {
            const float restDenom = 64.0f / 22638.0f;
            const float restOut = 159.79f / ((1.0f / restDenom) + 100.0f);
            float out = 0.0f;
            if (dmc > 0.001f)
            {
                const float denom = dmc / 22638.0f;
                out = 159.79f / ((1.0f / denom) + 100.0f);
            }
            return (out - restOut) * 1.8f;
        }
        return ((dmc - 64.0f) / 64.0f) * 0.25f * 0.65f;
    }
};

} // namespace KindnesDSP
