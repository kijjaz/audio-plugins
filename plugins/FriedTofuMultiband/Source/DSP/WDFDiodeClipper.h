#pragma once

#include "DiodeModels.h"
#include <algorithm>
#include <cmath>

namespace FriedTofuDSP
{

/**
 * Reactive One-Port Wave Digital Filter (WDF) Anti-Parallel Diode Clipper.
 *
 * Models a resistive source (V_in, R_net) in parallel with a WDF reactive
 * capacitor C_total = C_jA + C_jB + C_user (port conductance G_C = 2 * fs_os * C_total,
 * reflected wave state b_C[n] = a_C[n-1]) driving an anti-parallel Shockley
 * diode pair (D_A, D_B) with exact SPICE ohmic series resistances (R_sA, R_sB).
 */
class WDFDiodeClipper
{
public:
    WDFDiodeClipper() noexcept;
    ~WDFDiodeClipper() = default;

    void reset() noexcept;

    void setSampleRate(double sampleRateHz) noexcept;
    void setNetworkZ(double resistanceOhms) noexcept;
    void setParallelCapPf(double capPicofarads) noexcept;
    void setDiodeA(int diodeIndex) noexcept;
    void setDiodeB(int diodeIndex) noexcept;
    void setDiodeParamsA(double is, double n, double rs = 0.568, double cj0 = 4.0e-12) noexcept;
    void setDiodeParamsB(double is, double n, double rs = 0.568, double cj0 = 4.0e-12) noexcept;

    // Process a single sample at current oversampled rate fs_os
    float processSample(float vIn) noexcept;

    // Static DC transfer curve solver (C_p -> open at DC) for UI & analytical loudness calibration
    static double solveStatic(double vIn, double rNetOhms,
                              int diodeIdxA, int diodeIdxB, double warm = 0.0) noexcept;

    static double solveStaticRaw(double vIn, double rNetOhms,
                                 double isA, double nA, double rsA,
                                 double isB, double nB, double rsB,
                                 double warm = 0.0) noexcept;

    // Analytical component-level loudness normalization gain for given settings
    static float computeAutoMakeupGain(float driveLin, double rNetOhms,
                                       int diodeIdxA, int diodeIdxB) noexcept;

private:
    static constexpr double Vt = 0.025864; // Thermal voltage kT/q at 300 K

    double fsOs { 176400.0 };
    double rNet { 2200.0 };
    double userCapF { 0.0 }; // Additional parallel snubber capacitance (Farads)

    double isA { 2.52e-9 }, nA { 1.752 }, rsA { 0.568 }, cjA { 4.0e-12 };
    double isB { 2.52e-9 }, nB { 1.752 }, rsB { 0.568 }, cjB { 4.0e-12 };

    double uPrev { 0.0 }; // Warm-start internal junction coordinate
    double bCap  { 0.0 }; // WDF capacitor reflected wave state b_C[n] = a_C[n-1]
};

} // namespace FriedTofuDSP
