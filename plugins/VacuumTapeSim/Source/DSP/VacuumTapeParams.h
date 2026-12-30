#pragma once

namespace vts
{

enum TapeFormula : int
{
    kFormula456Grand = 0,   // Ampex 456 classic studio workhorse
    kFormulaGP9Modern = 1,  // Quantegy GP9 high-headroom mastering
    kFormula250Vintage = 2, // 3M Scotch 250 warm thick 1970s oxide
    kFormulaCassette = 3,   // Type-I Fe2O3 narrow-track cassette
    kNumFormulas = 4
};

enum EqStandard : int
{
    kEqNAB = 0,   // US NAB (3180 us / 50 us, warm low-mid body)
    kEqCCIR = 1,  // European CCIR / IEC-1 (35 us, open airy top)
    kEqFlat = 2,  // Modern flat mastering calibration
    kNumEqModes = 3
};

enum OversampleMode : int
{
    kOversample1x = 0,
    kOversample2x = 1,
    kOversample4x = 2,
    kOversample8x = 3,
    kNumOversampleModes = 4
};

enum IronMode : int
{
    kIronServoDirect = 0,  // ATR-102 transformerless electronically balanced servo
    kIronSteelBus = 1,     // 50% silicon-steel vintage mix-bus transformer
    kIronNickelMaster = 2, // 80% nickel/permalloy mastering transformer
    kNumIronModes = 3
};

enum MatrixMode : int
{
    kMatrixStereoLR = 0, // Standard L/R stereo channels
    kMatrixMidSide = 1,  // Mastering Mid/Side (Ch0 = Mid, Ch1 = Side)
    kNumMatrixModes = 2
};

enum MonitorMode : int
{
    kMonStereo = 0,
    kMonMid = 1,
    kMonSide = 2,
    kMonMono = 3,
    kNumMonitorModes = 4
};

enum TruePeakMode : int
{
    kTpOff = 0,   // Un-limited floating-point output (4x dBTP meter still active)
    kTpLimit = 1, // 1.5 ms lookahead 4x True-Peak mastering brickwall limiter
    kTpSoft = 2,  // Zero-latency 4x inter-sample-aware oxide soft-knee ceiling
    kNumTpModes = 3
};

struct TapeParams
{
    // Original 12 backward-compatible parameters
    float drive = 1.0f;         // 0.1 .. 10.0
    float sag = 0.40f;          // 0.0 .. 1.0 (tube B+ rail sag depth)
    float ips = 15.0f;          // 7.5 .. 30.0 IPS
    float wow = 0.0f;           // 0.0 .. 1.0
    float flutter = 0.0f;       // 0.0 .. 1.0
    float bias = 0.0f;          // -1.0 .. +1.0
    float asymmetry = 0.0f;     // 0.0 .. 1.0
    int   eqMode = kEqNAB;      // 0: NAB, 1: CCIR, 2: FLAT
    bool  autoGain = true;      // Intrinsic drive/sag loudness compensation
    float outputDb = 0.0f;      // -18.0 .. +18.0 dB (MUST be 0.0 dB on all factory presets)
    float mixPercent = 100.0f;  // 0.0 .. 100.0 %
    float hiss = 0.0f;          // 0.0 .. 1.0

    // v1.1.0 studio controls
    int   formula = kFormula456Grand; // 0..3
    int   oversample = kOversample4x; // 0..3 (1x, 2x, 4x, 8x)
    bool  hqOffline = true;           // Auto 8x on DAW offline bounce
    float stereoLink = 80.0f;         // 0..100 % tube sag & capstan link
    float scrape = 0.10f;             // 0..1.0 physical 3.1 kHz idler scrape flutter
    float crosstalk = 0.12f;          // 0..1.0 transformer/head stereo crosstalk
    bool  softBypass = false;         // Click-free latency-preserved bypass

    // v1.1.1 physical mastering deck & audition controls
    float headBumpPct = 100.0f;       // 0..200 % low-frequency wood head-bump contour scale
    bool  tzFlange = false;           // True 2-deck Through-Zero Flange dry-center alignment
    bool  tapeStop = false;           // Inertial capstan mechanical brake (spin-down / spin-up)
    bool  deltaListen = false;        // Phase-aligned (Wet - Dry) analog coloration audition

    // v1.2.0 Mix-Bus & Mastering Transfer Console controls
    int   ironMode = kIronServoDirect;   // 0: Servo Direct, 1: Steel Bus, 2: Nickel Master
    float ironDrive = 0.0f;              // 0..100 % Faraday low-frequency transformer core saturation
    float sagScHpfHz = 20.0f;            // 20..250 Hz B+ rail sidechain bass-thrust HPF
    float hfReproDb = 0.0f;              // -4.5..+4.5 dB post-tape ATR repro calibration shelf
    int   matrixMode = kMatrixStereoLR;  // 0: L/R, 1: M/S
    float sideDriveDb = 0.0f;            // -6.0..+6.0 dB differential Side saturation bias in M/S mode
    float stereoWidth = 100.0f;          // 0..200 % post-tape stereo width
    float monoBassHz = 20.0f;            // 20..220 Hz elliptical Side-only HPF (<=20.5 Hz = OFF)
    int   monitorMode = kMonStereo;      // 0: ST, 1: MID, 2: SIDE, 3: MONO (auto-bypassed in offline render)
    int   tpMode = kTpOff;               // 0: OFF, 1: TP LIMIT, 2: TP SOFT
    float tpCeilingDb = -1.0f;           // -3.0..0.0 dBTP mastering True-Peak ceiling
};

inline const char* getFormulaName(int idx) noexcept
{
    switch (idx)
    {
        case kFormula456Grand:   return "456 Grand";
        case kFormulaGP9Modern:  return "GP9 Modern";
        case kFormula250Vintage: return "250 Vintage";
        case kFormulaCassette:   return "Fe2O3 Cassette";
        default:                 return "456 Grand";
    }
}

inline const char* getEqName(int idx) noexcept
{
    switch (idx)
    {
        case kEqNAB:  return "NAB (US)";
        case kEqCCIR: return "CCIR (EU)";
        case kEqFlat: return "FLAT";
        default:      return "NAB (US)";
    }
}

inline const char* getIronName(int idx) noexcept
{
    switch (idx)
    {
        case kIronServoDirect:  return "Servo Direct";
        case kIronSteelBus:     return "Steel Bus";
        case kIronNickelMaster: return "Nickel Master";
        default:                return "Servo Direct";
    }
}

} // namespace vts
