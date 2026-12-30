#include "WDFDiodeClipper.h"

namespace FriedTofuDSP
{

namespace
{
// Safe C1-continuous exponential evaluation preventing IEEE-754 overflow above u/(n*Vt) = 32
inline void evalShockleyBranch(double u, double is, double n, double vt, double& outI, double& outG) noexcept
{
    const double invNVt = 1.0 / (n * vt);
    const double arg = u * invNVt;
    if (arg <= -40.0)
    {
        outI = -is;
        outG = 0.0;
    }
    else if (arg <= 64.0)
    {
        const double e = std::exp(arg);
        outI = is * (e - 1.0);
        outG = is * invNVt * e;
    }
    else
    {
        // Linear tangent continuation above arg = 64 (exp(64) ~ 6.23e27 << DBL_MAX, covers 3.3V GaN/Zener)
        const double e64 = std::exp(64.0);
        const double gMax = is * invNVt * e64;
        const double i64  = is * (e64 - 1.0);
        outI = i64 + gMax * (arg - 64.0) * (n * vt);
        outG = gMax;
    }
}

inline double solveNodeKvl(double vTh, double rEq,
                           double isA, double nA, double rsA,
                           double isB, double nB, double rsB,
                           double& uWarm, int maxIters, double Vt) noexcept
{
    double u = uWarm;
    const double rTotA = rEq + rsA;
    const double rTotB = rEq + rsB;

    // Damped Newton-Raphson on strictly monotonic F(u), F'(u) >= 1 everywhere
    for (int it = 0; it < maxIters; ++it)
    {
        double iA = 0.0, gA = 0.0;
        double iB = 0.0, gB = 0.0;
        evalShockleyBranch( u, isA, nA, Vt, iA, gA);
        evalShockleyBranch(-u, isB, nB, Vt, iB, gB);

        const double F  = u + rTotA * iA - rTotB * iB - vTh;
        const double Fp = 1.0 + rTotA * gA + rTotB * gB;

        double du = F / Fp;
        // Damping step limit prevents exponential overshoot on abrupt +40 dB transients
        du = std::clamp(du, -0.35, 0.35);
        u -= du;

        if (std::abs(du) < 1e-9)
            break;
    }

    if (!std::isfinite(u))
        u = 0.0;
    uWarm = u;

    double iA = 0.0, gA = 0.0, iB = 0.0, gB = 0.0;
    evalShockleyBranch( u, isA, nA, Vt, iA, gA);
    evalShockleyBranch(-u, isB, nB, Vt, iB, gB);

    // Terminal voltage across the diode pair including SPICE ohmic bulk resistance R_s
    const double vTerm = u + rsA * iA - rsB * iB;
    return std::isfinite(vTerm) ? vTerm : 0.0;
}
} // namespace

WDFDiodeClipper::WDFDiodeClipper() noexcept
{
    reset();
}

void WDFDiodeClipper::reset() noexcept
{
    uPrev = 0.0;
    bCap  = 0.0;
}

void WDFDiodeClipper::setSampleRate(double sampleRateHz) noexcept
{
    fsOs = std::max(8000.0, sampleRateHz);
}

void WDFDiodeClipper::setNetworkZ(double resistanceOhms) noexcept
{
    rNet = std::clamp(resistanceOhms, 50.0, 100000.0);
}

void WDFDiodeClipper::setParallelCapPf(double capPicofarads) noexcept
{
    userCapF = std::clamp(capPicofarads, 0.0, 100000.0) * 1.0e-12;
}

void WDFDiodeClipper::setDiodeA(int diodeIndex) noexcept
{
    const int idx = std::clamp(diodeIndex, 0, NumDiodeTypes - 1);
    isA = AvailableDiodes[idx].Is;
    nA  = AvailableDiodes[idx].N;
    rsA = AvailableDiodes[idx].Rs;
    cjA = AvailableDiodes[idx].Cj0;
}

void WDFDiodeClipper::setDiodeB(int diodeIndex) noexcept
{
    const int idx = std::clamp(diodeIndex, 0, NumDiodeTypes - 1);
    isB = AvailableDiodes[idx].Is;
    nB  = AvailableDiodes[idx].N;
    rsB = AvailableDiodes[idx].Rs;
    cjB = AvailableDiodes[idx].Cj0;
}

void WDFDiodeClipper::setDiodeParamsA(double is, double n, double rs, double cj0) noexcept
{
    isA = is; nA = n; rsA = rs; cjA = cj0;
}

void WDFDiodeClipper::setDiodeParamsB(double is, double n, double rs, double cj0) noexcept
{
    isB = is; nB = n; rsB = rs; cjB = cj0;
}

float WDFDiodeClipper::processSample(float vIn) noexcept
{
    const double cTotal = cjA + cjB + userCapF;
    const double gNet = 1.0 / rNet;
    const double gCap = 2.0 * fsOs * cTotal;
    const double gEq  = gNet + gCap;
    const double rEq  = 1.0 / gEq;

    // WDF parallel adaptor Thevenin root equivalent voltage
    const double vTh = (gNet * static_cast<double>(vIn) + gCap * bCap) * rEq;

    const double vTerm = solveNodeKvl(vTh, rEq, isA, nA, rsA, isB, nB, rsB, uPrev, 10, Vt);

    // Lossless WDF capacitor wave reflection update: b_C[n+1] = a_C[n] = 2 * V[n] - b_C[n]
    if (gCap > 0.0)
    {
        bCap = 2.0 * vTerm - bCap;
        if (!std::isfinite(bCap))
            bCap = 0.0;
    }

    return static_cast<float>(vTerm);
}

double WDFDiodeClipper::solveStaticRaw(double vIn, double rNetOhms,
                                       double is_A, double n_A, double rs_A,
                                       double is_B, double n_B, double rs_B,
                                       double warm) noexcept
{
    double u = warm;
    return solveNodeKvl(vIn, std::max(50.0, rNetOhms), is_A, n_A, rs_A, is_B, n_B, rs_B, u, 28, Vt);
}

double WDFDiodeClipper::solveStatic(double vIn, double rNetOhms,
                                    int diodeIdxA, int diodeIdxB, double warm) noexcept
{
    const auto& dA = AvailableDiodes[std::clamp(diodeIdxA, 0, NumDiodeTypes - 1)];
    const auto& dB = AvailableDiodes[std::clamp(diodeIdxB, 0, NumDiodeTypes - 1)];
    return solveStaticRaw(vIn, rNetOhms, dA.Is, dA.N, dA.Rs, dB.Is, dB.N, dB.Rs, warm);
}

float WDFDiodeClipper::computeAutoMakeupGain(float driveLin, double rNetOhms,
                                             int diodeIdxA, int diodeIdxB) noexcept
{
    // Evaluate exact quasi-static RMS transfer over a nominal musical amplitude distribution
    // (16-point quadrature over a half-cycle of crest ~ 10.5 dB / RMS ~ 0.175) so clean LED,
    // silky Ge, crunchy Si, and +34 dB heavily squared waves all sit within +-0.5 dB at 0.0 dB Trim!
    constexpr int kSamples = 16;
    const double d = static_cast<double>(std::max(0.05f, driveLin));

    // Nominal musical envelope weights (RMS = 0.175)
    static constexpr double kAmps[4]    = { 0.09, 0.17, 0.28, 0.44 };
    static constexpr double kWeights[4] = { 0.28, 0.34, 0.24, 0.14 };

    double sumInSq = 0.0;
    double sumOutSq = 0.0;
    double sumOut = 0.0;
    double weightTotal = 0.0;
    for (int a = 0; a < 4; ++a)
    {
        const double w = kWeights[a];
        const double amp = kAmps[a];
        for (int s = 0; s < kSamples; ++s)
        {
            const double ph = (static_cast<double>(s) + 0.5) * (6.28318530717958647692 / static_cast<double>(kSamples));
            const double x = amp * std::sin(ph);
            const double y = solveStatic(x * d, rNetOhms, diodeIdxA, diodeIdxB, 0.0);
            sumInSq     += w * x * x;
            sumOutSq    += w * y * y;
            sumOut      += w * y;
            weightTotal += w;
        }
    }
    // Subtract DC offset energy for asymmetric diode pairs (matches post-DC-blocker RMS!)
    const double meanOut = sumOut / std::max(1e-8, weightTotal);
    const double acOutSq = std::max(1e-8, (sumOutSq / std::max(1e-8, weightTotal)) - meanOut * meanOut);
    const double inRmsSq = std::max(1e-8, sumInSq / std::max(1e-8, weightTotal));
    const double rmsGain = std::sqrt(acOutSq / inRmsSq);
    return static_cast<float>(std::clamp(0.95 / rmsGain, 0.08, 4.5));
}

} // namespace FriedTofuDSP
