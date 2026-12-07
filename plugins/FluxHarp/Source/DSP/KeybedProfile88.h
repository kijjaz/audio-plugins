#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace FluxHarpDSP
{

struct KeyPhysicalProfile
{
    // Wooden keystick properties (Sugar pine / Basswood variations)
    float woodMassRatio       = 1.0f; // 0.93 .. 1.07 (affects inertia, escapement time & momentum transfer)
    float woodStiffnessRatio  = 1.0f; // 0.92 .. 1.08 (shifts keybed cavity modal frequencies)
    float feltThicknessRatio  = 1.0f; // 0.90 .. 1.10 (front-rail & balance-rail felt cushioning)

    // Action & Hammer properties
    float hammerDurometer     = 1.0f; // Graded hardness + per-key neoprene/felt aging/grooving
    float strikePosOffset     = 0.0f; // -0.025 .. +0.025 around nominal cantilever strike point

    // Pickup alignment tolerances (hand-voiced harp variations)
    float pickupGapDelta      = 0.0f; // -0.14 .. +0.14 relative air gap variation (d0)
    float pickupOffsetDelta   = 0.0f; // -0.09 .. +0.09 vertical pole/comb alignment variation (y0)

    // Tuning & Dual-Resonator coupling (Tine + Tonebar / Weighted Reed)
    float railsbackCents      = 0.0f; // Authentic stretched tuning curve (-12c bass to +16c treble)
    float vintageDetuneCents  = 0.0f; // -3.5 .. +3.5 cents spring/solder drift
    float tonebarBeatHz       = 1.1f; // 0.45 .. 2.30 Hz energy exchange rate between tine & tonebar
    float decayVarRatio       = 1.0f; // 0.91 .. 1.09 per-key sustain tolerance
    float panPosition         = 0.0f; // -0.55 .. +0.55 natural harp stereo layout
};

class KeybedProfile88
{
public:
    KeybedProfile88()
    {
        generateProfiles(19730514u);
    }

    void generateProfiles(uint32_t masterSeed)
    {
        for (int midi = 0; midi < 128; ++midi)
        {
            KeyPhysicalProfile p;

            // Clamp outside 88-key range (A0 = 21, C8 = 108)
            int clampedKey = (midi < 21) ? 21 : ((midi > 108) ? 108 : midi);
            float normKey = static_cast<float>(clampedKey - 21) / 87.0f; // 0.0 (A0) -> 1.0 (C8)

            // Deterministic per-key PRNG (SplitMix32-style hash)
            uint32_t state = masterSeed ^ (static_cast<uint32_t>(midi) * 0x9E3779B9u);
            auto nextBi = [&state]() -> float {
                state += 0x9E3779B9u;
                uint32_t z = state;
                z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
                z = (z ^ (z >> 13)) * 0xC2B2AE35u;
                z = z ^ (z >> 16);
                return (static_cast<float>(z & 0x00FFFFFFu) / static_cast<float>(0x00800000u)) - 1.0f;
            };

            // Approximate Gaussian in [-1, 1] using sum of 2 uniforms
            auto nextGauss = [&nextBi]() -> float {
                return 0.5f * (nextBi() + nextBi());
            };

            // 1. Wood grain density & keystick mass (sharps vs naturals + board cut variation)
            bool isBlackKey = isSharpOrFlat(clampedKey);
            float blackKeyMassOffset = isBlackKey ? -0.018f : 0.012f; // Ebony/plastic capped shorter lever vs full wood natural
            p.woodMassRatio      = 1.0f + blackKeyMassOffset + 0.055f * nextGauss();
            p.woodStiffnessRatio = 1.0f + 0.075f * nextGauss();
            p.feltThicknessRatio = 1.0f + 0.085f * nextGauss();

            // 2. Hammer wear & durometer
            // Middle register (C3=48 to C5=72) gets played 70% of the time on vintage instruments,
            // developing deeper tine grooves and slightly compressed neoprene/felt tips.
            float midWearBell = std::exp(-0.5f * std::pow(( static_cast<float>(clampedKey) - 62.0f ) / 11.0f, 2.0f));
            p.hammerDurometer = 1.0f + 0.08f * nextGauss() - 0.06f * midWearBell;
            p.strikePosOffset = 0.022f * nextGauss() + 0.01f * midWearBell * nextBi();

            // 3. Hand-voiced pickup alignment tolerances
            p.pickupGapDelta    = 0.12f * nextGauss();
            p.pickupOffsetDelta = 0.075f * nextGauss();

            // 4. Railsback stretched tuning curve (in cents)
            // Subtle bass flattening below E2 and treble sharpening above C5
            float x = 2.0f * normKey - 1.0f; // -1 .. +1
            p.railsbackCents = 4.5f * (x * x * x) + 1.8f * x;
            if (clampedKey < 36)
                p.railsbackCents -= 4.0f * std::pow((36.0f - static_cast<float>(clampedKey)) / 15.0f, 1.6f);
            if (clampedKey > 84)
                p.railsbackCents += 6.5f * std::pow((static_cast<float>(clampedKey) - 84.0f) / 24.0f, 1.8f);

            // Vintage tuning spring / solder file drift
            p.vintageDetuneCents = 3.2f * nextGauss();

            // 5. Tonebar-to-Tine coupling beat rate (higher in midrange/treble, slower in bass)
            float baseBeat = 0.55f + 1.15f * normKey;
            p.tonebarBeatHz = baseBeat * (1.0f + 0.28f * nextBi());

            p.decayVarRatio = 1.0f + 0.08f * nextGauss();

            // Stereo harp layout (-0.45 left bass to +0.45 right treble)
            p.panPosition = (normKey - 0.5f) * 0.85f;

            profiles_[static_cast<size_t>(midi)] = p;
        }
    }

    const KeyPhysicalProfile& getProfile(int midiNote) const
    {
        int idx = (midiNote < 0) ? 0 : ((midiNote > 127) ? 127 : midiNote);
        return profiles_[static_cast<size_t>(idx)];
    }

private:
    static bool isSharpOrFlat(int midiNote)
    {
        int pc = midiNote % 12;
        return (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
    }

    std::array<KeyPhysicalProfile, 128> profiles_;
};

} // namespace FluxHarpDSP

