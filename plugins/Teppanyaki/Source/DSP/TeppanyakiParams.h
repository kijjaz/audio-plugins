#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace TeppanyakiDSP
{

enum class AlloyType : int
{
    ColdRolledSteel140 = 0, // EMT 140: 2.00m x 1.00m x 0.50mm cold-rolled steel
    GoldFoil240        = 1, // EMT 240: 0.45m x 0.38m x 0.08mm 24k rolled gold foil
    AerospaceTitanium  = 2, // Ti-6Al-4V: 1.60m x 0.90m x 0.45mm titanium sheet
    PhosphorBronze     = 3  // C510 Bronze: 1.35m x 0.80m x 0.42mm bell/cymbal bronze
};

enum class QualityTier : int
{
    Eco     = 0, // 12 kHz L1-resident 2D FDTD (~2.4k cells, ~1.4% CPU) + 8x8 Dispersive FDN
    Studio  = 1, // 16 kHz L1-resident 2D FDTD (~4.7k cells, ~3.4% CPU, Default) + 8x8 Dispersive FDN
    Ultra   = 2, // 24 kHz 2D FDTD (~11.8k cells, ~14% CPU) + 8x8 Dispersive FDN
    Supreme = 3  // 48 kHz Full-Band 2D FDTD (~31.0k cells) for Master Bus & Auto HQ Offline Bounce
};

enum class PreampModel : int
{
    Clean   = 0, // Uncolored audiophile direct piezo impedance buffer
    V54Tube = 1, // 1957 EMT V54 EF804S/ECC81 Vacuum Tube + Haufe Iron Transformer
    Fet162  = 2  // 1967 EMT 162 Solid-State Class-A JFET/BJT Broadcast Card
};

inline constexpr int kNumSyncDivisions = 10;

struct SyncDivisionSpec
{
    const char* label;
    double      quarterNoteBeats;
};

inline const std::array<SyncDivisionSpec, kNumSyncDivisions>& getSyncDivisions()
{
    static const std::array<SyncDivisionSpec, kNumSyncDivisions> kDivs = {{
        { "1/64",  0.0625000 },
        { "1/32T", 0.0833333 },
        { "1/32",  0.1250000 },
        { "1/16T", 0.1666667 },
        { "1/16",  0.2500000 },
        { "1/8T",  0.3333333 },
        { "1/16D", 0.3750000 },
        { "1/8",   0.5000000 },
        { "1/8D",  0.7500000 },
        { "1/4",   1.0000000 }
    }};
    return kDivs;
}

struct AlloyMaterialSpec
{
    const char* name;
    const char* shortCode;
    double refLx;          // Reference length (m)
    double refLy;          // Reference width (m)
    double refThickness;   // Reference sheet thickness (m)
    double youngsModulus;  // E (Pa)
    double density;        // rho (kg/m^3)
    double poisson;        // nu
    double refTension;     // Nominal spring suspension tension (N/m)
    float  transducerGain; // Calibrated internal piezo radiation scalar for unity loudness
    float  airBlendGain;   // Calibrated HF dispersive air hybrid scalar
};

inline const std::array<AlloyMaterialSpec, 4>& getAlloySpecs()
{
    static const std::array<AlloyMaterialSpec, 4> kSpecs = {{
        // 0: Classic 1957 EMT 140 Cold-Rolled Steel
        { "Cold-Rolled Steel (140)", "STEEL 140",
          2.00, 1.00, 0.00050, 2.00e11, 7850.0, 0.30, 700.0, 1.00f, 1.00f },
        // 1: Compact 1971 EMT 240 24k Gold Foil
        { "24k Gold Foil (240)", "GOLD 240",
          0.45, 0.38, 0.00008, 0.79e11, 19300.0, 0.44, 180.0, 0.745f, 0.81f },
        // 2: Ti-6Al-4V Aerospace Titanium Sheet
        { "Titanium Sheet (Ti-6Al)", "TITANIUM",
          1.60, 0.90, 0.00045, 1.14e11, 4430.0, 0.34, 850.0, 0.715f, 0.80f },
        // 3: C510 Phosphor Bronze Acoustic Plate
        { "Phosphor Bronze (C510)", "BRONZE",
          1.35, 0.80, 0.00042, 1.10e11, 8860.0, 0.34, 520.0, 0.805f, 0.85f }
    }};
    return kSpecs;
}

/**
 * Helper converting user High-Damp (0..1) into the 8 kHz decay multiplier rho_8k in [0.13, 0.86].
 *   highDamp = 0.00 -> T60_8k = 0.86 * decayTime (open bright plate)
 *   highDamp = 0.48 -> T60_8k = 0.41 * decayTime (classic studio EMT 140)
 *   highDamp = 1.00 -> T60_8k = 0.13 * decayTime (heavy porous felt velvet)
 */
inline double computeHighDecayRatio(float highDamp) noexcept
{
    const double d = std::max(0.0, std::min(1.0, static_cast<double>(highDamp)));
    return 0.86 * std::pow(0.13 / 0.86, std::pow(d, 0.88));
}

struct TeppanyakiParameters
{
    int   alloy          = 0;     // 0..3 (AlloyType)
    int   quality        = 1;     // 0..3 (Default: 1 = Studio 16k L1)
    bool  hqBounce       = true;  // Auto-engage Supreme 48k during DAW offline render
    bool  trueStereo     = false; // false = Mono Sum Driver, true = Dual-Driver True Stereo
    bool  damperBrake    = false; // Mechanical felt damper clamp (chokes plate tail)
    bool  freeze         = false; // Cryogenic zero-loss wavefield sustain hold

    float sizeScale      = 1.00f; // 0.50 .. 1.50x plate linear dimensions
    float thicknessScale = 1.00f; // 0.50 .. 2.00x sheet thickness
    float tensionScale   = 1.00f; // 0.25 .. 2.50x spring suspension tension

    // v0.0.3 3-DoF Physical Reverb Time Engine
    float decayTime      = 3.00f; // 0.15 .. 20.00 s (Master 1 kHz RT60)
    float bassMult       = 1.05f; // 0.35 .. 2.00 x  (<250 Hz Maxwell-Debye anelastic multiplier)
    float highDamp       = 0.48f; // 0.00 .. 1.00    (Porous pad & thermoelastic treble absorption)
    float sizzleDrive    = 0.22f; // 0.00 .. 2.50    (Von Karman / Berger nonlinear stiffening)
    float airShimmer     = 0.52f; // 0.00 .. 1.00    (Dispersive HF bending-wave brilliance)

    // v0.0.3 Abbey / EMT Studio Tone Strip & Vintage Preamp Stage
    int   preampModel    = 0;        // 0 = Clean, 1 = V54 Tube + Iron, 2 = 162 FET
    float lowCutHz       = 95.0f;    // 20.0 .. 800.0 Hz   (12 dB/oct TPT SVF mud-cut)
    float toneTiltDb     = 0.00f;    // -6.0 .. +6.0 dB    (Piezo curvature + 950 Hz Baxandall tilt)
    float highCutHz      = 17500.0f; // 1500 .. 20000 Hz   (12 dB/oct TPT SVF return filter)
    float bloom          = 0.12f;    // 0.00 .. 1.00       (Early whip snap <-> velvet attack swell)

    // Draggable XY Transducers
    float driverX        = 0.37f; // 0.12 .. 0.88 fractional plate X
    float driverY        = 0.43f; // 0.15 .. 0.85 fractional plate Y
    float pickupLX       = 0.68f; // 0.12 .. 0.88 fractional plate X
    float pickupLY       = 0.29f; // 0.15 .. 0.85 fractional plate Y
    float pickupRX       = 0.24f; // 0.12 .. 0.88 fractional plate X
    float pickupRY       = 0.74f; // 0.15 .. 0.85 fractional plate Y

    // Studio Pre-Delay (ms or DAW BPM Sync), Sidechain Ducker & Output
    float  preDelayMs    = 16.0f;  // 0.0 .. 500.0 ms
    bool   preDelaySync  = false;  // Sync Pre-Delay to DAW Host BPM
    int    preDelayDiv   = 4;      // 0..9 (Default 4 = 1/16 note)
    double hostBpm       = 120.0;  // Non-APVTS transport BPM
    float  duck          = 0.00f;  // 0.00 .. 1.00 (Auto-duck wet tail under dry vocals/drums)
    float  stereoWidth   = 1.00f;  // 0.0 .. 1.50 (0=Mono, 1=Natural Stereo, 1.5=Wide M/S)
    float  mix           = 0.34f;  // 0.0 .. 1.00 (Equal-power calibrated Dry/Wet)
    float  trimDb        = 0.00f;  // -12.0 .. +12.0 dB (MUST be 0.0 dB on all factory presets!)

    float resolveEffectivePreDelayMs() const noexcept
    {
        if (!preDelaySync)
            return std::max(0.0f, std::min(500.0f, preDelayMs));

        const double bpm = std::max(20.0, std::min(360.0, hostBpm));
        const auto& divs = getSyncDivisions();
        const int idx = std::max(0, std::min(kNumSyncDivisions - 1, preDelayDiv));
        const double ms = (60000.0 / bpm) * divs[static_cast<size_t>(idx)].quarterNoteBeats;
        return static_cast<float>(std::max(0.0, std::min(500.0, ms)));
    }

    bool approxEquals(const TeppanyakiParameters& o) const noexcept
    {
        return alloy == o.alloy
            && quality == o.quality
            && hqBounce == o.hqBounce
            && trueStereo == o.trueStereo
            && damperBrake == o.damperBrake
            && freeze == o.freeze
            && preampModel == o.preampModel
            && preDelaySync == o.preDelaySync
            && preDelayDiv == o.preDelayDiv
            && std::abs(sizeScale - o.sizeScale) < 1e-5f
            && std::abs(thicknessScale - o.thicknessScale) < 1e-5f
            && std::abs(tensionScale - o.tensionScale) < 1e-5f
            && std::abs(decayTime - o.decayTime) < 1e-5f
            && std::abs(bassMult - o.bassMult) < 1e-5f
            && std::abs(highDamp - o.highDamp) < 1e-5f
            && std::abs(sizzleDrive - o.sizzleDrive) < 1e-5f
            && std::abs(airShimmer - o.airShimmer) < 1e-5f
            && std::abs(lowCutHz - o.lowCutHz) < 1e-3f
            && std::abs(toneTiltDb - o.toneTiltDb) < 1e-4f
            && std::abs(highCutHz - o.highCutHz) < 1.0f
            && std::abs(bloom - o.bloom) < 1e-5f
            && std::abs(driverX - o.driverX) < 1e-5f
            && std::abs(driverY - o.driverY) < 1e-5f
            && std::abs(pickupLX - o.pickupLX) < 1e-5f
            && std::abs(pickupLY - o.pickupLY) < 1e-5f
            && std::abs(pickupRX - o.pickupRX) < 1e-5f
            && std::abs(pickupRY - o.pickupRY) < 1e-5f
            && std::abs(preDelayMs - o.preDelayMs) < 1e-4f
            && (!preDelaySync || std::abs(hostBpm - o.hostBpm) < 1e-3)
            && std::abs(duck - o.duck) < 1e-5f
            && std::abs(stereoWidth - o.stereoWidth) < 1e-5f
            && std::abs(mix - o.mix) < 1e-5f
            && std::abs(trimDb - o.trimDb) < 1e-5f;
    }
};

// Fixed-resolution downsampled wavefield frame for lock-free 60 FPS UI rendering
struct WavefieldSnapshot
{
    static constexpr int kVisW = 68;
    static constexpr int kVisH = 36;

    std::array<float, kVisW * kVisH> field{};
    int   gridNx          = 92;
    int   gridNy          = 47;
    float physLx          = 2.0f;
    float physLy          = 1.0f;
    float physThickMm     = 0.50f;
    float kappa           = 0.764f;
    int   estModes20k     = 13100;
    float strainPct       = 0.0f;  // 0..100% of CFL nonlinear tension headroom
    float shimmerCents    = 0.0f;  // Dynamic pitch shift in cents at 440 Hz
    float damperGapMm     = 18.0f; // Visual EMT 140 mechanical pad gap (0..38 mm)
    float duckReductionDb = 0.0f;  // Live sidechain ducking attenuation (0..12 dB)
    float livePickupLX    = 0.68f; // Live quadrature-orbited Left Pickup X
    float livePickupLY    = 0.29f; // Live quadrature-orbited Left Pickup Y
    float livePickupRX    = 0.24f; // Live quadrature-orbited Right Pickup X
    float livePickupRY    = 0.74f; // Live quadrature-orbited Right Pickup Y
    bool  isSleeping      = false; // True when Smart Tail Auto-Sleep is engaged
    bool  isFrozen        = false; // True when Cryogenic Freeze Hold is active
};

} // namespace TeppanyakiDSP
