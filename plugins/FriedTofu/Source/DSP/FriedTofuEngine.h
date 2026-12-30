#pragma once

#include "WDFDiodeClipper.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace FriedTofuDSP
{

enum OversampleMode : int
{
    kOversample1x = 0,
    kOversample2x = 1,
    kOversample4x = 2,
    kOversample8x = 3,
    kNumOversampleModes = 4
};

enum RoutingMode : int
{
    kRoutingStereo = 0,
    kRoutingMidOnly = 1,
    kRoutingSideOnly = 2
};

struct FriedTofuParams
{
    // Original 8 backward-compatible parameters
    float driveDb = 12.0f;      // -12 .. +40 dB
    float networkZ = 2200.0f;   // 200 .. 22000 Ohms
    int   diodeA = 0;           // 0: Si, 1: Ge, 2: BAT41, 3: Red LED
    int   diodeB = 0;           // 0: Si, 1: Ge, 2: BAT41, 3: Red LED
    float toneHz = 14000.0f;    // 700 .. 20000 Hz
    float mixPercent = 100.0f;  // 0 .. 100 %
    float trimDb = 0.0f;        // -24 .. +12 dB (MUST be 0.0 dB on all factory presets)
    int   oversample = kOversample4x;

    // New v1.1.0+ reactive WDF & studio parameters
    float capPf = 120.0f;       // 0 .. 15000 pF reactive parallel WDF capacitor
    float tightHz = 20.0f;      // 20 .. 350 Hz pre-clip bass tightener (restored post-clip)
    int   routing = kRoutingStereo;
    bool  autoGain = true;      // Component-level diode knee & drive calibration
    bool  hqOffline = true;     // Auto 8x on DAW offline bounce
    bool  softBypass = false;
    float dynEnv = 0.0f;        // -100 .. +100 % envelope-reactive drive (+ = bloom, - = transient protect)
    bool  deltaMode = false;    // Audition Wet - Dry difference signal
};

// ============================================================================
// Zero-Allocation TPT Filters & Integer-PDC Linear-Phase Half-Band Oversampler
// ============================================================================
struct TptSVF2
{
    double ic1eq = 0.0, ic2eq = 0.0;
    double g = 0.0, k = 1.41421356, a1 = 0.0, a2 = 0.0, a3 = 0.0;

    void reset() noexcept { ic1eq = 0.0; ic2eq = 0.0; }

    void setButterworthLP(double fc, double fs) noexcept
    {
        const double f = std::clamp(fc, 20.0, fs * 0.475);
        g = std::tan(3.14159265358979323846 * f / fs);
        k = 1.4142135623730951;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline double processLP(double v0) noexcept
    {
        const double v3 = v0 - ic2eq;
        const double v1 = a1 * ic1eq + a2 * v3;
        const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0 * v1 - ic1eq;
        ic2eq = 2.0 * v2 - ic2eq;
        return v2;
    }
};

struct TptOnePoleTilt
{
    double s = 0.0;
    double g = 0.0;

    void reset() noexcept { s = 0.0; }

    void setCutoff(double fc, double fs) noexcept
    {
        const double f = std::clamp(fc, 10.0, fs * 0.45);
        const double wd = std::tan(3.14159265358979323846 * f / fs);
        g = wd / (1.0 + wd);
    }

    inline void splitLpHp(double x, double& lp, double& hp) noexcept
    {
        const double v = (x - s) * g;
        lp = v + s;
        s = lp + v;
        hp = x - lp;
    }

    inline double processHP(double x) noexcept
    {
        double lp = 0.0, hp = 0.0;
        splitLpHp(x, lp, hp);
        return hp;
    }
};

namespace detail
{
inline double besselI0(double x) noexcept
{
    double sum = 1.0, term = 1.0;
    const double hx = 0.5 * x;
    for (int k = 1; k <= 24; ++k)
    {
        term *= (hx / static_cast<double>(k)) * (hx / static_cast<double>(k));
        sum += term;
        if (term < 1e-15 * sum) break;
    }
    return sum;
}

template <int HalfOrder>
struct HalfBandKernel
{
    static constexpr int M = 2 * HalfOrder - 1;
    std::array<float, HalfOrder> evenTaps {};

    HalfBandKernel(double beta = 8.6) noexcept
    {
        const double invI0 = 1.0 / besselI0(beta);
        double evenSum = 0.0;
        for (int k = 0; k < HalfOrder; ++k)
        {
            const int d = 2 * k - M;
            const double sinc = std::sin(0.5 * 3.14159265358979323846 * static_cast<double>(d))
                              / (3.14159265358979323846 * static_cast<double>(d));
            const double r = static_cast<double>(d) / static_cast<double>(M);
            const double w = besselI0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) * invI0;
            evenTaps[static_cast<size_t>(k)] = static_cast<float>(sinc * w);
            evenSum += sinc * w;
        }
        const float scale = static_cast<float>(0.25 / evenSum);
        for (auto& c : evenTaps) c *= scale;
    }
};

template <int HalfOrder, bool PadEven>
class HalfBandStage
{
public:
    static constexpr int NumEven = 2 * HalfOrder;
    HalfBandStage() noexcept : kernel(8.6) { reset(); }

    void reset() noexcept
    {
        upH.fill(0.0f); dnE.fill(0.0f); dnO.fill(0.0f);
        upP = 0; dnP = 0; z1 = 0.0f; z2 = 0.0f;
    }

    inline void upsample(float x, float& o0, float& o1) noexcept
    {
        upH[static_cast<size_t>(upP)] = x;
        float acc = 0.0f;
        for (int k = 0; k < HalfOrder; ++k)
        {
            const int a = (upP - k + NumEven) & (NumEven - 1);
            const int b = (upP - (NumEven - 1 - k) + NumEven) & (NumEven - 1);
            acc += kernel.evenTaps[static_cast<size_t>(k)] * (upH[static_cast<size_t>(a)] + upH[static_cast<size_t>(b)]);
        }
        o0 = 2.0f * acc;
        o1 = upH[static_cast<size_t>((upP - (HalfOrder - 1) + NumEven) & (NumEven - 1))];
        upP = (upP + 1) & (NumEven - 1);
    }

    inline float downsample(float i0, float i1) noexcept
    {
        float s0 = i0, s1 = i1;
        if constexpr (PadEven)
        {
            const float d0 = z2, d1 = z1;
            z2 = i0; z1 = i1;
            s0 = d0; s1 = d1;
        }
        dnE[static_cast<size_t>(dnP)] = s0;
        dnO[static_cast<size_t>(dnP)] = s1;
        float acc = 0.0f;
        for (int k = 0; k < HalfOrder; ++k)
        {
            const int a = (dnP - k + NumEven) & (NumEven - 1);
            const int b = (dnP - (NumEven - 1 - k) + NumEven) & (NumEven - 1);
            acc += kernel.evenTaps[static_cast<size_t>(k)] * (dnE[static_cast<size_t>(a)] + dnE[static_cast<size_t>(b)]);
        }
        const float c = 0.5f * dnO[static_cast<size_t>((dnP - HalfOrder + NumEven) & (NumEven - 1))];
        dnP = (dnP + 1) & (NumEven - 1);
        return acc + c;
    }

private:
    HalfBandKernel<HalfOrder> kernel;
    std::array<float, NumEven> upH {}, dnE {}, dnO {};
    int upP = 0, dnP = 0;
    float z1 = 0.0f, z2 = 0.0f;
};
} // namespace detail

class LinearPhaseOversampler
{
public:
    void reset() noexcept { s1.reset(); s2.reset(); s3.reset(); }

    static constexpr int getLatencySamples(int mode) noexcept
    {
        switch (mode)
        {
            case kOversample2x: return 15;
            case kOversample4x: return 19;
            case kOversample8x: return 21;
            default:            return 0;
        }
    }

    static constexpr int getFactor(int mode) noexcept
    {
        switch (mode)
        {
            case kOversample2x: return 2;
            case kOversample4x: return 4;
            case kOversample8x: return 8;
            default:            return 1;
        }
    }

    template <typename Fn>
    inline float process(float x, int mode, Fn&& fn) noexcept
    {
        if (mode <= kOversample1x) return fn(x);

        float u2[2];
        s1.upsample(x, u2[0], u2[1]);
        if (mode == kOversample2x)
        {
            u2[0] = fn(u2[0]); u2[1] = fn(u2[1]);
            return s1.downsample(u2[0], u2[1]);
        }

        float d2[2];
        for (int i = 0; i < 2; ++i)
        {
            float u4[2];
            s2.upsample(u2[i], u4[0], u4[1]);
            if (mode == kOversample4x)
            {
                u4[0] = fn(u4[0]); u4[1] = fn(u4[1]);
                d2[i] = s2.downsample(u4[0], u4[1]);
            }
            else
            {
                float d4[2];
                for (int j = 0; j < 2; ++j)
                {
                    float u8[2];
                    s3.upsample(u4[j], u8[0], u8[1]);
                    u8[0] = fn(u8[0]); u8[1] = fn(u8[1]);
                    d4[j] = s3.downsample(u8[0], u8[1]);
                }
                d2[i] = s2.downsample(d4[0], d4[1]);
            }
        }
        return s1.downsample(d2[0], d2[1]);
    }

private:
    detail::HalfBandStage<8, false> s1;
    detail::HalfBandStage<4, true>  s2;
    detail::HalfBandStage<4, true>  s3;
};

// ============================================================================
// Stereo / Mid-Side Reactive WDF Diode Clipper Engine
// ============================================================================
class FriedTofuEngine
{
public:
    static constexpr int kTrajectoryPoints = 96;
    struct TrajectoryPoint { float vIn = 0.0f; float vOut = 0.0f; };

    void prepare(double sampleRate)
    {
        fs = std::max(8000.0, sampleRate);
        smoothAlpha     = 1.0 - std::exp(-1.0 / (0.012 * fs));
        envAttackAlpha  = 1.0 - std::exp(-1.0 / (0.002 * fs));
        envReleaseAlpha = 1.0 - std::exp(-1.0 / (0.065 * fs));
        envFollower     = 0.0;
        meterDecay      = static_cast<float>(std::exp(-1.0 / (0.160 * fs)));
        maxDelay        = 128;

        for (int ch = 0; ch < 2; ++ch)
        {
            clippers[ch].reset();
            oversamplers[ch].reset();
            toneFilters[ch].reset();
            preTight[ch].reset();
            dcBlock[ch].reset();
            dcBlock[ch].setCutoff(15.0, fs);
            dryDelay[ch].assign(static_cast<size_t>(maxDelay), 0.0f);
            lowBandDelay[ch].assign(static_cast<size_t>(maxDelay), 0.0f);
        }
        delayWriteIdx = 0;
        meterInL = meterInR = meterOutL = meterOutR = meterClipGrDb = 0.0f;
        telemCounter = 0;
        firstSet = false;
        setTargets(FriedTofuParams{}, false);
        firstSet = false; // Allow caller's first real setTargets() to snap immediately
    }

    void setTargets(const FriedTofuParams& p, bool isOffline = false) noexcept
    {
        target = p;
        const int reqOs = (p.hqOffline && isOffline) ? kOversample8x : std::clamp(p.oversample, 0, 3);
        if (reqOs != activeOsMode)
        {
            activeOsMode = reqOs;
            for (int ch = 0; ch < 2; ++ch)
                oversamplers[ch].reset();
        }

        const double fsOs = fs * static_cast<double>(LinearPhaseOversampler::getFactor(activeOsMode));
        for (int ch = 0; ch < 2; ++ch)
        {
            clippers[ch].setSampleRate(fsOs);
            clippers[ch].setDiodeA(p.diodeA);
            clippers[ch].setDiodeB(p.diodeB);
        }

        if (!firstSet)
        {
            curDriveLin = std::pow(10.0, static_cast<double>(p.driveDb) / 20.0);
            curNetZ     = p.networkZ;
            curCapPf    = p.capPf;
            curToneHz   = p.toneHz;
            curTightHz  = p.tightHz;
            curMix      = p.mixPercent * 0.01;
            curTrimLin  = std::pow(10.0, static_cast<double>(p.trimDb) / 20.0);
            curBypass   = p.softBypass ? 1.0 : 0.0;
            curDynEnv   = static_cast<double>(p.dynEnv) * 0.01;
            curDelta    = p.deltaMode ? 1.0 : 0.0;
            firstSet    = true;
            updateDynamicCoeffs();
        }
    }

    int getLatencySamples() const noexcept
    {
        return LinearPhaseOversampler::getLatencySamples(activeOsMode);
    }

    int getActiveOversampleFactor() const noexcept
    {
        return LinearPhaseOversampler::getFactor(activeOsMode);
    }

    void copyTrajectory(std::array<TrajectoryPoint, kTrajectoryPoints>& dst) const noexcept
    {
        const int head = trajIdx.load(std::memory_order_relaxed);
        for (int i = 0; i < kTrajectoryPoints; ++i)
        {
            const int idx = (head + i) % kTrajectoryPoints;
            dst[static_cast<size_t>(i)].vIn  = trajIn[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
            dst[static_cast<size_t>(i)].vOut = trajOut[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
        }
    }

    float getLiveInPeakL() const noexcept  { return liveInL.load(std::memory_order_relaxed); }
    float getLiveInPeakR() const noexcept  { return liveInR.load(std::memory_order_relaxed); }
    float getLiveOutPeakL() const noexcept { return liveOutL.load(std::memory_order_relaxed); }
    float getLiveOutPeakR() const noexcept { return liveOutR.load(std::memory_order_relaxed); }
    float getLiveClipGrDb() const noexcept { return liveClipDb.load(std::memory_order_relaxed); }

    inline void processStereoSample(float inL, float inR, float& outL, float& outR) noexcept
    {
        const double tgtDriveLin = std::pow(10.0, static_cast<double>(target.driveDb) / 20.0);
        const double tgtTrimLin  = std::pow(10.0, static_cast<double>(target.trimDb) / 20.0);
        const double tgtMix      = static_cast<double>(target.mixPercent) * 0.01;
        const double tgtByp      = target.softBypass ? 1.0 : 0.0;
        const double tgtDyn      = static_cast<double>(target.dynEnv) * 0.01;
        const double tgtDelta    = target.deltaMode ? 1.0 : 0.0;

        curDriveLin += smoothAlpha * (tgtDriveLin                          - curDriveLin);
        curNetZ     += smoothAlpha * (static_cast<double>(target.networkZ) - curNetZ);
        curCapPf    += smoothAlpha * (static_cast<double>(target.capPf)    - curCapPf);
        curToneHz   += smoothAlpha * (static_cast<double>(target.toneHz)   - curToneHz);
        curTightHz  += smoothAlpha * (static_cast<double>(target.tightHz)  - curTightHz);
        curMix      += smoothAlpha * (tgtMix                               - curMix);
        curTrimLin  += smoothAlpha * (tgtTrimLin                           - curTrimLin);
        curBypass   += smoothAlpha * (tgtByp                               - curBypass);
        curDynEnv   += smoothAlpha * (tgtDyn                               - curDynEnv);
        curDelta    += smoothAlpha * (tgtDelta                             - curDelta);

        const double peakIn = static_cast<double>(std::max(std::abs(inL), std::abs(inR)));
        const double envAlpha = (peakIn > envFollower) ? envAttackAlpha : envReleaseAlpha;
        envFollower += envAlpha * (peakIn - envFollower);

        if ((++coeffTick & 31) == 0)
            updateDynamicCoeffs();

        meterInL = std::max(std::abs(inL), meterInL * meterDecay);
        meterInR = std::max(std::abs(inR), meterInR * meterDecay);

        const int pdc = getLatencySamples();
        dryDelay[0][static_cast<size_t>(delayWriteIdx)] = inL;
        dryDelay[1][static_cast<size_t>(delayWriteIdx)] = inR;
        const int readIdx = (delayWriteIdx - pdc + maxDelay) % maxDelay;
        const float dryL = dryDelay[0][static_cast<size_t>(readIdx)];
        const float dryR = dryDelay[1][static_cast<size_t>(readIdx)];

        // Optional M/S encoding
        float procIn[2] = { inL, inR };
        const int routing = target.routing;
        if (routing != kRoutingStereo)
        {
            procIn[0] = 0.5f * (inL + inR); // Mid
            procIn[1] = 0.5f * (inL - inR); // Side
        }

        float procOut[2] = { 0.0f, 0.0f };
        float lastDriven = 0.0f, lastClipped = 0.0f;
        double dynScale = 1.0;
        if (std::abs(curDynEnv) > 0.005)
        {
            const double envNorm = std::min(1.5, envFollower * 2.2);
            if (curDynEnv > 0.0)
                dynScale = 1.0 + curDynEnv * 1.4 * envNorm;
            else
                dynScale = 1.0 / (1.0 + (-curDynEnv) * 1.4 * envNorm);
        }
        const float driveF = static_cast<float>(curDriveLin * dynScale);
        const bool tightActive = (curTightHz > 22.0);

        for (int ch = 0; ch < 2; ++ch)
        {
            // Delay low-bass bypass branch identically to oversampler PDC so bass restores phase-coherently
            double lowClean = 0.0, highToClip = static_cast<double>(procIn[ch]);
            if (tightActive)
                preTight[ch].splitLpHp(static_cast<double>(procIn[ch]), lowClean, highToClip);

            lowBandDelay[ch][static_cast<size_t>(delayWriteIdx)] = static_cast<float>(lowClean);
            const float lowDelayed = lowBandDelay[ch][static_cast<size_t>(readIdx)];

            const bool bypassThisChannel = (routing == kRoutingMidOnly && ch == 1)
                                        || (routing == kRoutingSideOnly && ch == 0);
            if (bypassThisChannel)
            {
                // Keep exact PDC alignment on un-saturated M/S companion channel
                const float cleanCh = (ch == 0) ? (0.5f * (dryL + dryR)) : (0.5f * (dryL - dryR));
                procOut[ch] = cleanCh;
                continue;
            }

            const float preClip = static_cast<float>(highToClip) * driveF;
            float clipped = oversamplers[ch].process(preClip, activeOsMode, [&](float s) noexcept -> float
            {
                const float v = clippers[ch].processSample(s);
                if (ch == 0) { lastDriven = s; lastClipped = v; }
                return v;
            });

            // Asymmetric diode pairs generate intentional even harmonics + DC shift; remove DC cleanly
            if (target.diodeA != target.diodeB)
                clipped = static_cast<float>(dcBlock[ch].processHP(static_cast<double>(clipped)));

            // Apply analytical component-level loudness makeup BEFORE restoring clean sub-bass
            float wetSig = clipped * cachedAutoMakeup;
            if (tightActive)
                wetSig += lowDelayed;

            // Zero-allocation TPT Butterworth post-Tone LPF (smoothly bypassed at >= 19.5 kHz for exact phase coherence)
            const double toneFiltered = toneFilters[ch].processLP(static_cast<double>(wetSig));
            if (curToneHz >= 19500.0)
                wetSig = static_cast<float>(wetSig);
            else if (curToneHz > 18000.0)
            {
                const double t = (curToneHz - 18000.0) / 1500.0;
                wetSig = static_cast<float>(toneFiltered * (1.0 - t) + static_cast<double>(wetSig) * t);
            }
            else
                wetSig = static_cast<float>(toneFiltered);
            procOut[ch] = wetSig;
        }

        delayWriteIdx = (delayWriteIdx + 1) % maxDelay;

        // M/S decode if active
        float wetL = procOut[0];
        float wetR = procOut[1];
        if (routing != kRoutingStereo)
        {
            wetL = procOut[0] + procOut[1];
            wetR = procOut[0] - procOut[1];
        }

        // Apply Trim, PDC-coherent Dry/Wet Mix, Delta Audition & Soft Bypass
        const float trimF  = static_cast<float>(curTrimLin);
        const float mixF   = static_cast<float>(curMix);
        const float bypF   = static_cast<float>(curBypass);
        const float deltaF = static_cast<float>(curDelta);

        wetL *= trimF;
        wetR *= trimF;

        const float mixedL = dryL * (1.0f - mixF) + wetL * mixF;
        const float mixedR = dryR * (1.0f - mixF) + wetR * mixF;
        const float deltaL = wetL - dryL * trimF;
        const float deltaR = wetR - dryR * trimF;

        const float activeL = mixedL * (1.0f - deltaF) + deltaL * deltaF;
        const float activeR = mixedR * (1.0f - deltaF) + deltaR * deltaF;

        outL = dryL * bypF + activeL * (1.0f - bypF);
        outR = dryR * bypF + activeR * (1.0f - bypF);

        meterOutL = std::max(std::abs(outL), meterOutL * meterDecay);
        meterOutR = std::max(std::abs(outR), meterOutR * meterDecay);

        if (std::abs(lastDriven) > 1e-4f)
        {
            const float ratio = std::min(1.0f, std::abs(lastClipped) / std::abs(lastDriven));
            const float grDb  = -20.0f * std::log10(std::max(0.01f, ratio));
            meterClipGrDb = std::max(grDb, meterClipGrDb * meterDecay);
        }
        else
        {
            meterClipGrDb *= meterDecay;
        }

        if ((++telemCounter & 63) == 0)
        {
            const int tIdx = trajIdx.load(std::memory_order_relaxed);
            trajIn[static_cast<size_t>(tIdx)].store(lastDriven, std::memory_order_relaxed);
            trajOut[static_cast<size_t>(tIdx)].store(lastClipped, std::memory_order_relaxed);
            trajIdx.store((tIdx + 1) % kTrajectoryPoints, std::memory_order_relaxed);

            liveInL.store(meterInL, std::memory_order_relaxed);
            liveInR.store(meterInR, std::memory_order_relaxed);
            liveOutL.store(meterOutL, std::memory_order_relaxed);
            liveOutR.store(meterOutR, std::memory_order_relaxed);
            liveClipDb.store(meterClipGrDb, std::memory_order_relaxed);
        }
    }

private:
    void updateDynamicCoeffs() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            clippers[ch].setNetworkZ(curNetZ);
            clippers[ch].setParallelCapPf(curCapPf);
            toneFilters[ch].setButterworthLP(curToneHz, fs);
            preTight[ch].setCutoff(curTightHz, fs);
        }

        if (target.autoGain)
        {
            double nomDyn = 1.0;
            if (std::abs(curDynEnv) > 0.005)
            {
                constexpr double kNomEnv = 0.44;
                nomDyn = (curDynEnv > 0.0) ? (1.0 + curDynEnv * 1.4 * kNomEnv)
                                           : (1.0 / (1.0 + (-curDynEnv) * 1.4 * kNomEnv));
            }
            cachedAutoMakeup = WDFDiodeClipper::computeAutoMakeupGain(
                static_cast<float>(curDriveLin * nomDyn), curNetZ, target.diodeA, target.diodeB);
            // Compensate energy loss when post-Tone LPF rolls off dark (< 4 kHz)
            if (curToneHz < 4500.0)
                cachedAutoMakeup *= static_cast<float>(1.0 + 0.22 * ((4500.0 - curToneHz) / 3800.0));
            if (curTightHz > 100.0)
                cachedAutoMakeup *= static_cast<float>(1.0 - 0.14 * std::min(1.0, (curTightHz - 100.0) / 160.0));
        }
        else
        {
            cachedAutoMakeup = 1.0f;
        }
    }

    double fs = 44100.0;
    double smoothAlpha = 0.001;
    double envAttackAlpha = 0.01, envReleaseAlpha = 0.0003, envFollower = 0.0;
    bool firstSet = false;
    int coeffTick = 0;

    FriedTofuParams target {};
    int activeOsMode = kOversample4x;

    double curDriveLin = 3.98, curNetZ = 2200.0, curCapPf = 120.0;
    double curToneHz = 14000.0, curTightHz = 20.0, curMix = 1.0, curTrimLin = 1.0, curBypass = 0.0;
    double curDynEnv = 0.0, curDelta = 0.0;
    float cachedAutoMakeup = 1.0f;

    WDFDiodeClipper clippers[2];
    LinearPhaseOversampler oversamplers[2];
    TptSVF2 toneFilters[2];
    TptOnePoleTilt preTight[2];
    TptOnePoleTilt dcBlock[2];

    std::vector<float> dryDelay[2];
    std::vector<float> lowBandDelay[2];
    int maxDelay = 128;
    int delayWriteIdx = 0;

    float meterDecay = 0.999f;
    float meterInL = 0.0f, meterInR = 0.0f, meterOutL = 0.0f, meterOutR = 0.0f, meterClipGrDb = 0.0f;
    int telemCounter = 0;

    std::atomic<float> liveInL { 0.0f }, liveInR { 0.0f }, liveOutL { 0.0f }, liveOutR { 0.0f }, liveClipDb { 0.0f };
    std::array<std::atomic<float>, kTrajectoryPoints> trajIn {};
    std::array<std::atomic<float>, kTrajectoryPoints> trajOut {};
    std::atomic<int> trajIdx { 0 };
};

} // namespace FriedTofuDSP
