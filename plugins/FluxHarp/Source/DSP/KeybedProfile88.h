#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace FluxHarpDSP
{

enum class ReedVarianceStyle : int
{
    BalancedVintage = 0, // 0: Realistic workshop tolerances + middle-register play wear
    QuirkyBoutique,      // 1: Rich per-reed timbre/bark/overtone variation with tight tuning
    RoadWornSuitcase,    // 2: Heavy touring wear, occasional replacement outlier reeds & drift
    HarmonicPure         // 3: Subtle organic micro-life with tight studio tuning & level matching
};

struct KeyPhysicalProfile
{
    // Wooden keystick properties (Sugar pine / Basswood variations)
    float woodMassRatio       = 1.0f; // 0.91 .. 1.09 (affects inertia, escapement time & momentum transfer)
    float woodStiffnessRatio  = 1.0f; // 0.90 .. 1.10 (shifts keybed cavity modal frequencies)
    float feltThicknessRatio  = 1.0f; // 0.88 .. 1.12 (front-rail & balance-rail felt cushioning)

    // Action & Hammer properties
    float hammerDurometer     = 1.0f; // Graded hardness + per-key neoprene/felt aging/grooving
    float strikePosOffset     = 0.0f; // -0.030 .. +0.030 around nominal cantilever strike point

    // Reed / Tine metallurgy, solder-tip mass & root clamping tolerances (Seed-driven!)
    float reedSolderTipSkew   = 0.0f; // -1.0 .. +1.0 shifts upper inharmonic reed/tine overtone ratios
    float reedChimeVar        = 1.0f; // 0.72 .. 1.32 per-reed upper bell/sizzle excitability
    float reedDampingSkew     = 1.0f; // 0.80 .. 1.24 per-reed upper-mode vs fundamental Q ratio
    float reedBarkVar         = 1.0f; // 0.78 .. 1.26 per-pole/comb magnetization & bark asymmetry

    // Pickup alignment tolerances (hand-voiced harp variations)
    float pickupGapDelta      = 0.0f; // -0.16 .. +0.16 relative air gap variation (d0)
    float pickupOffsetDelta   = 0.0f; // -0.11 .. +0.11 vertical pole/comb alignment variation (y0)

    // Tuning & Dual-Resonator coupling (Tine + Tonebar / Weighted Reed)
    float railsbackCents      = 0.0f; // Authentic stretched tuning curve (-12c bass to +16c treble)
    float vintageDetuneCents  = 0.0f; // -4.5 .. +4.5 cents spring/solder file drift
    float tonebarBeatHz       = 1.1f; // 0.40 .. 2.60 Hz energy exchange rate between tine & tonebar
    float decayVarRatio       = 1.0f; // 0.86 .. 1.15 per-key sustain tolerance
    float panPosition         = 0.0f; // -0.45 .. +0.45 natural harp stereo layout
};

class KeybedProfile88
{
public:
    static constexpr int kDefaultUserSeed = 1973;

    KeybedProfile88()
    {
        setSeedAndStyle(kDefaultUserSeed, ReedVarianceStyle::BalancedVintage);
    }

    static uint32_t userSeedToMasterHash(int userSeed)
    {
        // Keep userSeed == 1973 mapped to classic 19730514u heritage seed while giving every integer
        // 1..9999 full avalanche entropy via SplitMix32 mixing!
        if (userSeed == kDefaultUserSeed)
            return 19730514u;

        uint32_t x = static_cast<uint32_t>(userSeed) * 0x9E3779B9u + 0x7F4A7C15u;
        x = (x ^ (x >> 16)) * 0x85EBCA6Bu;
        x = (x ^ (x >> 13)) * 0xC2B2AE35u;
        x = x ^ (x >> 16);
        return (x == 0u) ? 19730514u : x;
    }

    void setSeedAndStyle(int userSeed, ReedVarianceStyle style)
    {
        int clampedSeed = std::max(1, std::min(9999, userSeed));
        if (initialized_ && clampedSeed == currentUserSeed_ && style == currentStyle_)
            return;

        currentUserSeed_ = clampedSeed;
        currentStyle_    = style;
        initialized_     = true;

        generateProfiles(userSeedToMasterHash(clampedSeed), style);
    }

    int getUserSeed() const { return currentUserSeed_; }
    ReedVarianceStyle getVarianceStyle() const { return currentStyle_; }

    void generateProfiles(uint32_t masterSeed, ReedVarianceStyle style = ReedVarianceStyle::BalancedVintage)
    {
        float timbreScale = 1.0f;
        float pitchScale  = 1.0f;
        float wearScale   = 1.0f;
        float outlierProb = 0.0f;

        switch (style)
        {
            case ReedVarianceStyle::BalancedVintage:
                timbreScale = 1.00f;
                pitchScale  = 1.00f;
                wearScale   = 1.00f;
                outlierProb = 0.04f;
                break;
            case ReedVarianceStyle::QuirkyBoutique:
                // Big, colorful reed-to-reed timbre/chime/bark personality, but stays nicely in tune!
                timbreScale = 1.45f;
                pitchScale  = 0.35f;
                wearScale   = 0.85f;
                outlierProb = 0.10f;
                break;
            case ReedVarianceStyle::RoadWornSuitcase:
                // Touring wear + replacement "character reeds" + noticeable vintage tuning drift
                timbreScale = 1.35f;
                pitchScale  = 1.55f;
                wearScale   = 1.60f;
                outlierProb = 0.16f;
                break;
            case ReedVarianceStyle::HarmonicPure:
                // Tight modern calibration with subtle organic beat & overtone life
                timbreScale = 0.45f;
                pitchScale  = 0.22f;
                wearScale   = 0.25f;
                outlierProb = 0.00f;
                break;
        }

        // Mix style into PRNG stream only when style != BalancedVintage so seed 1973 + BalancedVintage stays classic
        uint32_t styleSalt = (style == ReedVarianceStyle::BalancedVintage)
            ? 0u
            : (static_cast<uint32_t>(style) * 0x517CC1B7u);

        for (int midi = 0; midi < 128; ++midi)
        {
            KeyPhysicalProfile p;

            int clampedKey = (midi < 21) ? 21 : ((midi > 108) ? 108 : midi);
            float normKey = static_cast<float>(clampedKey - 21) / 87.0f; // 0.0 (A0) -> 1.0 (C8)

            uint32_t state = (masterSeed ^ styleSalt) ^ (static_cast<uint32_t>(midi) * 0x9E3779B9u);
            auto nextBi = [&state]() -> float {
                state += 0x9E3779B9u;
                uint32_t z = state;
                z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
                z = (z ^ (z >> 13)) * 0xC2B2AE35u;
                z = z ^ (z >> 16);
                return (static_cast<float>(z & 0x00FFFFFFu) / static_cast<float>(0x00800000u)) - 1.0f;
            };

            auto nextUni01 = [&nextBi]() -> float {
                return 0.5f * (nextBi() + 1.0f);
            };

            auto nextGauss = [&nextBi]() -> float {
                return 0.5f * (nextBi() + nextBi());
            };

            // 1. Wood grain density & keystick mass
            bool isBlackKey = isSharpOrFlat(clampedKey);
            float blackKeyMassOffset = isBlackKey ? -0.018f : 0.012f;
            p.woodMassRatio      = 1.0f + blackKeyMassOffset + 0.055f * timbreScale * nextGauss();
            p.woodStiffnessRatio = 1.0f + 0.075f * timbreScale * nextGauss();
            p.feltThicknessRatio = 1.0f + 0.085f * timbreScale * nextGauss();

            // 2. Hammer wear & durometer (middle-register C3..C5 wear curve)
            float midWearBell = std::exp(-0.5f * std::pow((static_cast<float>(clampedKey) - 62.0f) / 11.0f, 2.0f));
            p.hammerDurometer = std::max(0.68f, std::min(1.32f,
                1.0f + 0.08f * timbreScale * nextGauss() - 0.06f * wearScale * midWearBell));
            p.strikePosOffset = 0.022f * timbreScale * nextGauss() + 0.010f * wearScale * midWearBell * nextBi();

            // 3. Hand-voiced pickup alignment tolerances
            p.pickupGapDelta    = std::max(-0.22f, std::min(0.22f, 0.12f * timbreScale * nextGauss()));
            p.pickupOffsetDelta = std::max(-0.16f, std::min(0.16f, 0.075f * timbreScale * nextGauss()));

            // 4. Railsback stretched tuning curve + seeded spring/solder file pitch drift
            float x = 2.0f * normKey - 1.0f;
            p.railsbackCents = 4.5f * (x * x * x) + 1.8f * x;
            if (clampedKey < 36)
                p.railsbackCents -= 4.0f * std::pow((36.0f - static_cast<float>(clampedKey)) / 15.0f, 1.6f);
            if (clampedKey > 84)
                p.railsbackCents += 6.5f * std::pow((static_cast<float>(clampedKey) - 84.0f) / 24.0f, 1.8f);

            p.vintageDetuneCents = 3.2f * pitchScale * nextGauss();

            // 5. Tonebar-to-Tine coupling beat rate & per-reed decay tolerance
            float baseBeat = 0.55f + 1.15f * normKey;
            p.tonebarBeatHz = std::max(0.20f, baseBeat * (1.0f + 0.30f * timbreScale * nextBi()));
            p.decayVarRatio = std::max(0.75f, std::min(1.28f, 1.0f + 0.085f * timbreScale * nextGauss()));

            // 6. NEW: Seeded Reed Metallurgy, Solder-Tip Overtone Skew, Root-Bolt Chime & Pole Magnetization!
            p.reedSolderTipSkew = std::max(-1.0f, std::min(1.0f, 0.62f * timbreScale * nextGauss()));
            p.reedChimeVar      = std::max(0.65f, std::min(1.42f, 1.0f + 0.18f * timbreScale * nextGauss()));
            p.reedDampingSkew   = std::max(0.72f, std::min(1.32f, 1.0f + 0.15f * timbreScale * nextGauss()));
            p.reedBarkVar       = std::max(0.72f, std::min(1.36f, 1.0f + 0.16f * timbreScale * nextGauss()));

            // Occasional touring "replacement / character reed" (e.g. fresh bright tine or extra-growly close reed)
            if (outlierProb > 0.0f && nextUni01() < outlierProb)
            {
                float dir = (nextBi() >= 0.0f) ? 1.0f : -1.0f;
                p.reedChimeVar    = std::max(0.62f, std::min(1.48f, p.reedChimeVar + dir * 0.22f));
                p.reedBarkVar     = std::max(0.68f, std::min(1.42f, p.reedBarkVar - dir * 0.18f));
                p.pickupGapDelta  = std::max(-0.24f, std::min(0.24f, p.pickupGapDelta - dir * 0.07f));
            }

            // Stereo harp layout (-0.425 left bass to +0.425 right treble)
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

    bool initialized_ = false;
    int  currentUserSeed_ = kDefaultUserSeed;
    ReedVarianceStyle currentStyle_ = ReedVarianceStyle::BalancedVintage;
    std::array<KeyPhysicalProfile, 128> profiles_;
};

} // namespace FluxHarpDSP
