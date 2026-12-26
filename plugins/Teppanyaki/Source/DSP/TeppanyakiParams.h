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
    Eco     = 0, // 12 kHz L1-resident 2D FDTD (~2.1k cells, ~2.2% CPU) + 8x8 Dispersive FDN
    Studio  = 1, // 16 kHz L1-resident 2D FDTD (~4.3k cells, ~2.8% CPU, Default) + 8x8 Dispersive FDN
    Ultra   = 2, // 24 kHz 2D FDTD (~11.1k cells, ~11% CPU) + 8x8 Dispersive FDN
    Supreme = 3  // 48 kHz Full-Band 2D FDTD (~29.6k cells) for Master Bus & Auto HQ Offline Bounce
};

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
          0.45, 0.38, 0.00008, 0.79e11, 19300.0, 0.44, 180.0, 0.93f, 0.90f },
        // 2: Ti-6Al-4V Aerospace Titanium Sheet
        { "Titanium Sheet (Ti-6Al)", "TITANIUM",
          1.60, 0.90, 0.00045, 1.14e11, 4430.0, 0.34, 850.0, 0.76f, 0.84f },
        // 3: C510 Phosphor Bronze Acoustic Plate
        { "Phosphor Bronze (C510)", "BRONZE",
          1.35, 0.80, 0.00042, 1.10e11, 8860.0, 0.34, 520.0, 0.85f, 0.88f }
    }};
    return kSpecs;
}

struct TeppanyakiParameters
{
    int   alloy          = 0;     // 0..3 (AlloyType)
    int   quality        = 1;     // 0..3 (Default: 1 = Studio 16k L1)
    bool  hqBounce       = true;  // Auto-engage Supreme 48k during DAW offline render
    bool  trueStereo     = false; // false = Mono Sum Driver, true = Dual-Driver True Stereo
    bool  damperBrake    = false; // Mechanical felt damper clamp (chokes plate tail)

    float sizeScale      = 1.00f; // 0.50 .. 1.50x plate linear dimensions
    float thicknessScale = 1.00f; // 0.50 .. 2.00x sheet thickness
    float tensionScale   = 1.00f; // 0.25 .. 2.50x spring suspension tension

    float t60Low         = 3.20f; // 0.30 .. 8.00 s (porous damper pad distance)
    float t60High        = 1.25f; // 0.20 .. 5.00 s (8 kHz RT60 damping)
    float sizzleDrive    = 0.25f; // 0.00 .. 2.50 (Von Karman / Berger nonlinear stiffening)
    float airShimmer     = 0.50f; // 0.00 .. 1.00 (Dispersive HF bending-wave brilliance)

    float driverX        = 0.37f; // 0.12 .. 0.88 fractional plate X
    float driverY        = 0.43f; // 0.15 .. 0.85 fractional plate Y
    float pickupLX       = 0.68f; // 0.12 .. 0.88 fractional plate X
    float pickupLY       = 0.29f; // 0.15 .. 0.85 fractional plate Y
    float pickupRX       = 0.24f; // 0.12 .. 0.88 fractional plate X
    float pickupRY       = 0.74f; // 0.15 .. 0.85 fractional plate Y

    float preDelayMs     = 12.0f; // 0.0 .. 250.0 ms
    float lowCutHz       = 90.0f; // 20.0 .. 600.0 Hz (input mud-cut filter)
    float stereoWidth    = 1.00f; // 0.0 .. 1.50 (0=Mono, 1=Natural Stereo, 1.5=Wide M/S)
    float mix            = 0.35f; // 0.0 .. 1.00 (Equal-power calibrated Dry/Wet)
    float trimDb         = 0.00f; // -12.0 .. +12.0 dB (MUST be 0.0 dB on all factory presets!)

    bool approxEquals(const TeppanyakiParameters& o) const noexcept
    {
        return alloy == o.alloy
            && quality == o.quality
            && hqBounce == o.hqBounce
            && trueStereo == o.trueStereo
            && damperBrake == o.damperBrake
            && std::abs(sizeScale - o.sizeScale) < 1e-5f
            && std::abs(thicknessScale - o.thicknessScale) < 1e-5f
            && std::abs(tensionScale - o.tensionScale) < 1e-5f
            && std::abs(t60Low - o.t60Low) < 1e-5f
            && std::abs(t60High - o.t60High) < 1e-5f
            && std::abs(sizzleDrive - o.sizzleDrive) < 1e-5f
            && std::abs(airShimmer - o.airShimmer) < 1e-5f
            && std::abs(driverX - o.driverX) < 1e-5f
            && std::abs(driverY - o.driverY) < 1e-5f
            && std::abs(pickupLX - o.pickupLX) < 1e-5f
            && std::abs(pickupLY - o.pickupLY) < 1e-5f
            && std::abs(pickupRX - o.pickupRX) < 1e-5f
            && std::abs(pickupRY - o.pickupRY) < 1e-5f
            && std::abs(preDelayMs - o.preDelayMs) < 1e-4f
            && std::abs(lowCutHz - o.lowCutHz) < 1e-3f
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
    int   gridNx        = 92;
    int   gridNy        = 47;
    float physLx        = 2.0f;
    float physLy        = 1.0f;
    float physThickMm   = 0.50f;
    float kappa         = 0.764f;
    int   estModes20k   = 13100;
    float strainPct     = 0.0f;  // 0..100% of CFL nonlinear tension headroom
    float shimmerCents  = 0.0f;  // Dynamic pitch shift in cents at 440 Hz
    float damperGapMm   = 18.0f; // Visual EMT 140 mechanical pad gap (0..38 mm)
    bool  isSleeping    = false; // True when Smart Tail Auto-Sleep is engaged
};

} // namespace TeppanyakiDSP
