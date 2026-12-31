#pragma once

#include "VacuumTapeParams.h"
#include <array>

namespace vts
{

struct FactoryPreset
{
    const char* name;
    const char* category;
    TapeParams params;
};

inline TapeParams makePresetParams(
    float drive, float sag, float ips, float wow, float flutter,
    float bias, float asym, int eqMode, bool autoGain,
    float mixPercent, float hiss,
    int formula, float stereoLink, float scrape, float crosstalk,
    float headBumpPct = 100.0f, bool tzFlange = false,
    int ironMode = kIronServoDirect, float ironDrive = 0.0f,
    float sagScHpfHz = 20.0f, float hfReproDb = 0.0f,
    int matrixMode = kMatrixStereoLR, float sideDriveDb = 0.0f,
    float stereoWidth = 100.0f, float monoBassHz = 20.0f,
    int tpMode = kTpOff, float tpCeilingDb = -1.0f) noexcept
{
    TapeParams p;
    p.drive = drive;
    p.sag = sag;
    p.ips = ips;
    p.wow = wow;
    p.flutter = flutter;
    p.bias = bias;
    p.asymmetry = asym;
    p.eqMode = eqMode;
    p.autoGain = autoGain;
    p.outputDb = 0.0f; // Mandatory AGENTS.md Rule 2: 0.0 dB unity output trim
    p.mixPercent = mixPercent;
    p.hiss = hiss;
    p.formula = formula;
    p.oversample = kOversample4x;
    p.hqOffline = true;
    p.stereoLink = stereoLink;
    p.scrape = scrape;
    p.crosstalk = crosstalk;
    p.softBypass = false;
    p.headBumpPct = headBumpPct;
    p.tzFlange = tzFlange;
    p.tapeStop = false;
    p.deltaListen = false;

    p.ironMode = ironMode;
    p.ironDrive = ironDrive;
    p.sagScHpfHz = sagScHpfHz;
    p.hfReproDb = hfReproDb;
    p.matrixMode = matrixMode;
    p.sideDriveDb = sideDriveDb;
    p.stereoWidth = stereoWidth;
    p.monoBassHz = monoBassHz;
    p.monitorMode = kMonStereo;
    p.tpMode = tpMode;
    p.tpCeilingDb = tpCeilingDb;
    return p;
}

inline const std::array<FactoryPreset, 20>& getFactoryPresets() noexcept
{
    static const std::array<FactoryPreset, 20> kPresets = {{
        // --- MASTERING (4) ---
        { "01. Clean 15 IPS Studio", "Mastering",
          makePresetParams(1.00f, 0.25f, 15.0f, 0.02f, 0.01f,  0.00f, 0.04f, kEqNAB,  true, 100.0f, 0.00f, kFormula456Grand,  90.0f, 0.06f, 0.12f, 100.0f, false) },
        { "02. Mastering 30 IPS GP9", "Mastering",
          makePresetParams(0.85f, 0.15f, 30.0f, 0.01f, 0.00f,  0.22f, 0.02f, kEqCCIR, true, 100.0f, 0.00f, kFormulaGP9Modern, 95.0f, 0.04f, 0.08f,  75.0f, false) },
        { "03. Abbey CCIR Silk Sheen", "Mastering",
          makePresetParams(1.25f, 0.22f, 30.0f, 0.02f, 0.01f,  0.15f, 0.06f, kEqCCIR, true, 100.0f, 0.00f, kFormula456Grand,  90.0f, 0.05f, 0.14f,  90.0f, false) },
        { "04. Transparent Oxide Glue", "Mastering",
          makePresetParams(1.45f, 0.30f, 15.0f, 0.01f, 0.01f,  0.10f, 0.05f, kEqFlat, true,  75.0f, 0.00f, kFormulaGP9Modern, 92.0f, 0.05f, 0.10f,  60.0f, false) },

        // --- BUS GLUE & DYNAMICS (4) ---
        { "05. Drum Bus Fat Sag", "Bus Glue",
          makePresetParams(2.80f, 0.72f, 15.0f, 0.03f, 0.02f,  0.12f, 0.12f, kEqNAB,  true,  85.0f, 0.03f, kFormula456Grand,  85.0f, 0.14f, 0.18f, 125.0f, false) },
        { "06. 2-Inch Mix Bus Slam", "Bus Glue",
          makePresetParams(2.20f, 0.55f, 15.0f, 0.03f, 0.02f,  0.18f, 0.08f, kEqNAB,  true, 100.0f, 0.02f, kFormula250Vintage,88.0f, 0.12f, 0.22f, 115.0f, false) },
        { "07. Bass Head-Bump Weight", "Bus Glue",
          makePresetParams(2.40f, 0.48f, 15.0f, 0.02f, 0.01f,  0.25f, 0.15f, kEqNAB,  true, 100.0f, 0.00f, kFormula250Vintage,100.0f,0.08f, 0.10f, 160.0f, false) },
        { "08. Subtle Parallel Glow", "Bus Glue",
          makePresetParams(3.40f, 0.65f, 30.0f, 0.00f, 0.00f,  0.28f, 0.10f, kEqCCIR, true,  45.0f, 0.00f, kFormula456Grand,  85.0f, 0.08f, 0.15f, 110.0f, false) },

        // --- VINTAGE & TUBE DRIVE (4) ---
        { "09. Vintage 7.5 IPS Dark", "Vintage",
          makePresetParams(1.65f, 0.50f,  7.5f, 0.14f, 0.08f, -0.25f, 0.08f, kEqNAB,  true, 100.0f, 0.18f, kFormula250Vintage,75.0f, 0.22f, 0.25f, 110.0f, false) },
        { "10. Hot Triode Overdrive", "Vintage",
          makePresetParams(5.60f, 0.82f, 15.0f, 0.04f, 0.03f,  0.00f, 0.28f, kEqNAB,  true, 100.0f, 0.00f, kFormula456Grand,  80.0f, 0.18f, 0.20f, 100.0f, false) },
        { "11. Under-Biased Rock Bite", "Vintage",
          makePresetParams(3.60f, 0.45f, 15.0f, 0.05f, 0.04f, -0.55f, 0.18f, kEqCCIR, true, 100.0f, 0.06f, kFormula456Grand,  78.0f, 0.25f, 0.18f,  95.0f, false) },
        { "12. Over-Biased Velvet Vocal", "Vintage",
          makePresetParams(2.10f, 0.38f, 15.0f, 0.04f, 0.02f,  0.60f, 0.14f, kEqNAB,  true, 100.0f, 0.02f, kFormula250Vintage,85.0f, 0.10f, 0.14f,  90.0f, false) },

        // --- CREATIVE & LO-FI TRANSPORT (4) ---
        { "13. Wobbly Cassette Deck", "Creative",
          makePresetParams(2.15f, 0.60f,  7.5f, 0.62f, 0.42f, -0.50f, 0.20f, kEqNAB,  true, 100.0f, 0.32f, kFormulaCassette,  55.0f, 0.45f, 0.35f,  85.0f, false) },
        { "14. Through-Zero Tape Flange", "Creative",
          makePresetParams(1.35f, 0.30f, 15.0f, 0.38f, 0.78f,  0.05f, 0.05f, kEqCCIR, true,  50.0f, 0.06f, kFormula456Grand,  40.0f, 0.20f, 0.16f, 100.0f, true) },
        { "15. Dusty Boardwalk 4-Track", "Creative",
          makePresetParams(3.10f, 0.68f,  7.5f, 0.45f, 0.28f, -0.35f, 0.24f, kEqNAB,  true, 100.0f, 0.26f, kFormulaCassette,  60.0f, 0.38f, 0.32f, 105.0f, false) },
        { "16. Crushed Iron Saturation", "Creative",
          makePresetParams(8.20f, 0.88f, 15.0f, 0.06f, 0.05f, -0.20f, 0.34f, kEqFlat, true, 100.0f, 0.04f, kFormula250Vintage,82.0f, 0.24f, 0.22f, 120.0f, false) },

        // --- v1.2.0 MASTERING DECK & MIX-BUS SUITE (4) ---
        { "17. ATR-102 Servo Master", "Mastering Deck",
          makePresetParams(1.18f, 0.14f, 30.0f, 0.01f, 0.00f,  0.24f, 0.02f, kEqFlat, true, 100.0f, 0.00f, kFormulaGP9Modern, 96.0f, 0.02f, 0.04f,  40.0f, false,
                           kIronServoDirect, 0.0f, 95.0f, 0.9f, kMatrixStereoLR, 0.0f, 104.0f, 75.0f, kTpLimit, -1.0f) },
        { "18. M/S Wide Ribbon Master", "Mastering Deck",
          makePresetParams(1.42f, 0.24f, 30.0f, 0.01f, 0.01f,  0.18f, 0.05f, kEqCCIR, true, 100.0f, 0.00f, kFormula456Grand,  92.0f, 0.04f, 0.00f,  85.0f, false,
                           kIronNickelMaster, 45.0f, 110.0f, 1.1f, kMatrixMidSide, 2.8f, 118.0f, 95.0f, kTpLimit, -1.0f) },
        { "19. 808 Thrust Steel Mix Bus", "Mix Bus",
          makePresetParams(2.35f, 0.68f, 15.0f, 0.02f, 0.01f,  0.14f, 0.10f, kEqNAB,  true, 100.0f, 0.01f, kFormula456Grand,  90.0f, 0.08f, 0.16f, 115.0f, false,
                           kIronSteelBus, 65.0f, 155.0f, 1.4f, kMatrixStereoLR, 0.0f, 106.0f, 65.0f, kTpSoft, -1.0f) },
        { "20. Nickel Vinyl & Stream Master", "Mastering Deck",
          makePresetParams(1.85f, 0.36f, 15.0f, 0.02f, 0.01f,  0.12f, 0.08f, kEqNAB,  true, 100.0f, 0.00f, kFormula456Grand,  94.0f, 0.05f, 0.08f, 120.0f, false,
                           kIronNickelMaster, 55.0f, 120.0f, 1.5f, kMatrixMidSide, 1.6f, 114.0f, 125.0f, kTpLimit, -1.0f) }
    }};
    return kPresets;
}

} // namespace vts
