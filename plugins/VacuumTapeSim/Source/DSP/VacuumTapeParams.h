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

    // New v1.1.0 studio controls
    int   formula = kFormula456Grand; // 0..3
    int   oversample = kOversample4x; // 0..3 (1x, 2x, 4x, 8x)
    bool  hqOffline = true;           // Auto 8x on DAW offline bounce
    float stereoLink = 80.0f;         // 0..100 % tube sag & capstan link
    float scrape = 0.10f;             // 0..1.0 physical 3.1 kHz idler scrape flutter
    float crosstalk = 0.12f;          // 0..1.0 transformer/head stereo crosstalk
    bool  softBypass = false;         // Click-free latency-preserved bypass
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

} // namespace vts
