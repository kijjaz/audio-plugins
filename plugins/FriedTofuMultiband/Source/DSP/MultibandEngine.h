#pragma once

#include "WDFDiodeClipper.h"
#include "LinearPhaseCrossover.h"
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

enum BandRoutingMode : int
{
    kBandRoutingStereo   = 0,
    kBandRoutingMidOnly  = 1,
    kBandRoutingSideOnly = 2
};

struct BandSettings
{
    float driveDb   = 6.0f;
    float networkZ  = 2200.0f;
    float capPf     = 120.0f;
    int   diodeA    = 0;
    int   diodeB    = 0;
    float gainDb    = 0.0f;
    float widthPct  = 100.0f; // 0% mono .. 100% stereo .. 200% wide
    float toneHz    = 20000.0f; // 700 .. 20000 Hz post-clip Butterworth LPF
    int   routing   = kBandRoutingStereo;
    float dynEnv    = 0.0f;   // -100 .. +100 % envelope-reactive drive
    bool  mute      = false;
    bool  solo      = false;
    bool  bypass    = false;
};

struct MultibandParams
{
    float masterDriveDb = 0.0f;
    float masterTrimDb  = 0.0f; // MUST be 0.0 dB on all factory presets
    float masterMixPct  = 100.0f;
    float xoverLowHz    = 250.0f;
    float xoverHighHz   = 3000.0f;
    int   oversample    = kOversample4x;
    int   crossoverMode = kCrossoverLinearPhase;
    bool  hqOffline     = true;
    bool  autoGain      = true;
    bool  softBypass    = false;
    bool  deltaMode     = false;
    bool  bandLink      = false;
    std::array<BandSettings, 3> bands;
};

namespace mb_detail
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

class LinearPhaseOS
{
public:
    void reset() noexcept { s1.reset(); s2.reset(); s3.reset(); }
    static constexpr int getLatency(int mode) noexcept
    {
        switch (mode) { case kOversample2x: return 15; case kOversample4x: return 19; case kOversample8x: return 21; default: return 0; }
    }
    static constexpr int getFactor(int mode) noexcept
    {
        switch (mode) { case kOversample2x: return 2; case kOversample4x: return 4; case kOversample8x: return 8; default: return 1; }
    }
    template <typename Fn>
    inline float process(float x, int mode, Fn&& fn) noexcept
    {
        if (mode <= kOversample1x) return fn(x);
        float u2[2]; s1.upsample(x, u2[0], u2[1]);
        if (mode == kOversample2x) { u2[0] = fn(u2[0]); u2[1] = fn(u2[1]); return s1.downsample(u2[0], u2[1]); }
        float d2[2];
        for (int i = 0; i < 2; ++i)
        {
            float u4[2]; s2.upsample(u2[i], u4[0], u4[1]);
            if (mode == kOversample4x) { u4[0] = fn(u4[0]); u4[1] = fn(u4[1]); d2[i] = s2.downsample(u4[0], u4[1]); }
            else
            {
                float d4[2];
                for (int j = 0; j < 2; ++j)
                {
                    float u8[2]; s3.upsample(u4[j], u8[0], u8[1]);
                    u8[0] = fn(u8[0]); u8[1] = fn(u8[1]);
                    d4[j] = s3.downsample(u8[0], u8[1]);
                }
                d2[i] = s2.downsample(d4[0], d4[1]);
            }
        }
        return s1.downsample(d2[0], d2[1]);
    }
private:
    HalfBandStage<8, false> s1;
    HalfBandStage<4, true>  s2;
    HalfBandStage<4, true>  s3;
};

struct DcBlocker
{
    double s = 0.0, g = 0.0;
    void reset() noexcept { s = 0.0; }
    void setCutoff(double fc, double fs) noexcept
    {
        const double wd = std::tan(3.14159265358979323846 * std::clamp(fc, 5.0, fs * 0.45) / fs);
        g = wd / (1.0 + wd);
    }
    inline double processHP(double x) noexcept
    {
        const double v = (x - s) * g;
        const double lp = v + s;
        s = lp + v;
        return x - lp;
    }
};

struct TptSVF2
{
    double ic1eq = 0.0, ic2eq = 0.0;
    double g = 0.0, k = 1.4142135623730951, a1 = 0.0, a2 = 0.0, a3 = 0.0;
    void reset() noexcept { ic1eq = 0.0; ic2eq = 0.0; }
    void setButterworthLP(double fc, double fs) noexcept
    {
        const double f = std::clamp(fc, 20.0, fs * 0.475);
        g = std::tan(3.14159265358979323846 * f / fs);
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
} // namespace mb_detail

class MultibandEngine
{
public:
    static constexpr int NumBands = 3;
    static constexpr int kTrajectoryPoints = 96;
    struct TrajectoryPoint { float vIn = 0.0f; float vOut = 0.0f; };

    void prepare(double sampleRateHz)
    {
        fs = std::max(8000.0, sampleRateHz);
        smoothAlpha     = 1.0 - std::exp(-1.0 / (0.012 * fs));
        envAttackAlpha  = 1.0 - std::exp(-1.0 / (0.002 * fs));
        envReleaseAlpha = 1.0 - std::exp(-1.0 / (0.065 * fs));
        meterDecay      = static_cast<float>(std::exp(-1.0 / (0.160 * fs)));

        crossover.prepare(fs);
        dryDelayBuf[0].assign(2048, 0.0f);
        dryDelayBuf[1].assign(2048, 0.0f);
        dryWriteIdx = 0;

        for (int b = 0; b < NumBands; ++b)
        {
            bandMeterPeak[b] = 0.0f;
            bandMeterGr[b] = 0.0f;
            cachedMakeup[b] = 1.0f;
            bandEnv[b] = 0.0;
            for (int ch = 0; ch < 2; ++ch)
            {
                clippers[b][ch].reset();
                oversamplers[b][ch].reset();
                dcBlock[b][ch].reset();
                dcBlock[b][ch].setCutoff(15.0, fs);
                toneFilters[b][ch].reset();
                osBypassDelay[b][ch].fill(0.0f);
            }
        }
        osBypWriteIdx = 0;
        for (int ch = 0; ch < 2; ++ch)
        {
            dryAp1[ch].reset();
            dryAp2[ch].reset();
        }
        meterIn = meterOut = 0.0f;
        telemTick = 0;
        firstSet = false;
        setTargets(MultibandParams{}, false);
        firstSet = false;
    }

    void reset() noexcept
    {
        crossover.reset();
        dryDelayBuf[0].assign(dryDelayBuf[0].size(), 0.0f);
        dryDelayBuf[1].assign(dryDelayBuf[1].size(), 0.0f);
        dryWriteIdx = 0;
        for (int b = 0; b < NumBands; ++b)
        {
            bandEnv[b] = 0.0;
            for (int ch = 0; ch < 2; ++ch)
            {
                clippers[b][ch].reset();
                oversamplers[b][ch].reset();
                dcBlock[b][ch].reset();
                toneFilters[b][ch].reset();
                osBypassDelay[b][ch].fill(0.0f);
            }
        }
        osBypWriteIdx = 0;
        for (int ch = 0; ch < 2; ++ch)
        {
            dryAp1[ch].reset();
            dryAp2[ch].reset();
        }
    }

    void setTargets(const MultibandParams& p, bool isOffline = false) noexcept
    {
        target = p;
        crossover.setMode(p.crossoverMode);
        const int reqOs = (p.hqOffline && isOffline) ? kOversample8x : std::clamp(p.oversample, 0, 3);
        if (reqOs != activeOsMode)
        {
            activeOsMode = reqOs;
            for (int b = 0; b < NumBands; ++b)
                for (int ch = 0; ch < 2; ++ch)
                    oversamplers[b][ch].reset();
        }

        const double fsOs = fs * static_cast<double>(mb_detail::LinearPhaseOS::getFactor(activeOsMode));
        for (int b = 0; b < NumBands; ++b)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                clippers[b][ch].setSampleRate(fsOs);
                clippers[b][ch].setDiodeA(p.bands[static_cast<size_t>(b)].diodeA);
                clippers[b][ch].setDiodeB(p.bands[static_cast<size_t>(b)].diodeB);
            }
        }

        if (!firstSet)
        {
            curMasterDriveLin = std::pow(10.0, static_cast<double>(p.masterDriveDb) / 20.0);
            curMasterTrimLin  = std::pow(10.0, static_cast<double>(p.masterTrimDb) / 20.0);
            curMasterMix      = static_cast<double>(p.masterMixPct) * 0.01;
            curBypass         = p.softBypass ? 1.0 : 0.0;
            curDelta          = p.deltaMode ? 1.0 : 0.0;
            for (int b = 0; b < NumBands; ++b)
            {
                const auto& bs = p.bands[static_cast<size_t>(b)];
                curBandDriveLin[b] = std::pow(10.0, static_cast<double>(bs.driveDb) / 20.0);
                curBandGainLin[b]  = std::pow(10.0, static_cast<double>(bs.gainDb) / 20.0);
                curBandZ[b]        = bs.networkZ;
                curBandCap[b]      = bs.capPf;
                curBandWidth[b]    = bs.widthPct * 0.01;
                curBandToneHz[b]   = bs.toneHz;
                curBandDynEnv[b]   = bs.dynEnv * 0.01;
            }
            crossover.setCrossoverFrequencies(p.xoverLowHz, p.xoverHighHz);
            firstSet = true;
            updateDynamicCoeffs();
        }
    }

    int getLatencySamples() const noexcept
    {
        return crossover.getLatencySamples() + mb_detail::LinearPhaseOS::getLatency(activeOsMode);
    }

    int getCrossoverLatencySamples() const noexcept { return crossover.getLatencySamples(); }
    int getActiveOversampleFactor() const noexcept  { return mb_detail::LinearPhaseOS::getFactor(activeOsMode); }

    void copyBandTrajectory(int b, std::array<TrajectoryPoint, kTrajectoryPoints>& dst) const noexcept
    {
        const size_t bandIdx = static_cast<size_t>(std::clamp(b, 0, 2));
        const int head = bandTrajIdx[bandIdx].load(std::memory_order_relaxed);
        for (int i = 0; i < kTrajectoryPoints; ++i)
        {
            const int idx = (head + i) % kTrajectoryPoints;
            dst[static_cast<size_t>(i)].vIn  = bandTrajIn[bandIdx][static_cast<size_t>(idx)].load(std::memory_order_relaxed);
            dst[static_cast<size_t>(i)].vOut = bandTrajOut[bandIdx][static_cast<size_t>(idx)].load(std::memory_order_relaxed);
        }
    }

    float getLiveBandPeak(int b) const noexcept { return liveBandPeak[static_cast<size_t>(std::clamp(b, 0, 2))].load(std::memory_order_relaxed); }
    float getLiveBandGrDb(int b) const noexcept { return liveBandGr[static_cast<size_t>(std::clamp(b, 0, 2))].load(std::memory_order_relaxed); }
    float getLiveInPeak() const noexcept        { return liveInPeak.load(std::memory_order_relaxed); }
    float getLiveOutPeak() const noexcept       { return liveOutPeak.load(std::memory_order_relaxed); }
    float getLastDryL() const noexcept          { return lastDryL; }

    inline void processStereoSample(float inL, float inR, float& outL, float& outR) noexcept
    {
        // Smooth master & per-band continuous parameters
        curMasterDriveLin += smoothAlpha * (std::pow(10.0, static_cast<double>(target.masterDriveDb) / 20.0) - curMasterDriveLin);
        curMasterTrimLin  += smoothAlpha * (std::pow(10.0, static_cast<double>(target.masterTrimDb) / 20.0) - curMasterTrimLin);
        curMasterMix      += smoothAlpha * (static_cast<double>(target.masterMixPct) * 0.01 - curMasterMix);
        curBypass         += smoothAlpha * ((target.softBypass ? 1.0 : 0.0) - curBypass);
        curDelta          += smoothAlpha * ((target.deltaMode ? 1.0 : 0.0) - curDelta);

        for (int b = 0; b < NumBands; ++b)
        {
            const auto& bs = target.bands[static_cast<size_t>(b)];
            curBandDriveLin[b] += smoothAlpha * (std::pow(10.0, static_cast<double>(bs.driveDb) / 20.0) - curBandDriveLin[b]);
            curBandGainLin[b]  += smoothAlpha * (std::pow(10.0, static_cast<double>(bs.gainDb) / 20.0) - curBandGainLin[b]);
            curBandZ[b]        += smoothAlpha * (static_cast<double>(bs.networkZ) - curBandZ[b]);
            curBandCap[b]      += smoothAlpha * (static_cast<double>(bs.capPf) - curBandCap[b]);
            curBandWidth[b]    += smoothAlpha * (static_cast<double>(bs.widthPct) * 0.01 - curBandWidth[b]);
            curBandToneHz[b]   += smoothAlpha * (static_cast<double>(bs.toneHz) - curBandToneHz[b]);
            curBandDynEnv[b]   += smoothAlpha * (static_cast<double>(bs.dynEnv) * 0.01 - curBandDynEnv[b]);
        }

        if ((++coeffTick & 63) == 0)
            updateDynamicCoeffs();

        meterIn = std::max(std::max(std::abs(inL), std::abs(inR)), meterIn * meterDecay);

        // Always tick PDC-aligned dry delay buffer (fixes stale-audio bug when Mix toggles from 100% -> <100%!)
        const int pdc = getLatencySamples();
        const int dryMask = 2047;
        float dryInL = inL, dryInR = inR;
        if (target.crossoverMode == kCrossoverMinimumPhase)
        {
            dryInL = static_cast<float>(dryAp2[0].processAP(dryAp1[0].processAP(static_cast<double>(inL))));
            dryInR = static_cast<float>(dryAp2[1].processAP(dryAp1[1].processAP(static_cast<double>(inR))));
        }
        dryDelayBuf[0][static_cast<size_t>(dryWriteIdx)] = dryInL;
        dryDelayBuf[1][static_cast<size_t>(dryWriteIdx)] = dryInR;
        const int dryReadIdx = (dryWriteIdx - pdc) & dryMask;
        const float dryL = dryDelayBuf[0][static_cast<size_t>(dryReadIdx)];
        const float dryR = dryDelayBuf[1][static_cast<size_t>(dryReadIdx)];
        lastDryL = dryL;
        dryWriteIdx = (dryWriteIdx + 1) & dryMask;

        // 3-band linear-phase FIR split
        float bL[3], bR[3];
        crossover.processSample(0, inL, bL[0], bL[1], bL[2]);
        crossover.processSample(1, inR, bR[0], bR[1], bR[2]);
        crossover.advanceWriteIndex();

        const bool anySolo = target.bands[0].solo || target.bands[1].solo || target.bands[2].solo;
        float sumL = 0.0f, sumR = 0.0f;
        const bool recordTelem = ((telemTick + 1) & 63) == 0;
        const int osLat = mb_detail::LinearPhaseOS::getLatency(activeOsMode);
        const int osBypReadIdx = (osBypWriteIdx - osLat) & 31;

        for (int b = 0; b < NumBands; ++b)
        {
            const auto& bs = target.bands[static_cast<size_t>(b)];
            const bool audible = !bs.mute && (!anySolo || bs.solo);

            // Per-band envelope follower for Dynamic Drive/Sag
            const double bandPeakIn = static_cast<double>(std::max(std::abs(bL[b]), std::abs(bR[b])));
            const double eAlpha = (bandPeakIn > bandEnv[b]) ? envAttackAlpha : envReleaseAlpha;
            bandEnv[b] += eAlpha * (bandPeakIn - bandEnv[b]);

            double dynScale = 1.0;
            if (std::abs(curBandDynEnv[b]) > 0.005)
            {
                const double envNorm = std::min(1.5, bandEnv[b] * 2.5);
                if (curBandDynEnv[b] > 0.0)
                    dynScale = 1.0 + curBandDynEnv[b] * 1.4 * envNorm;
                else
                    dynScale = 1.0 / (1.0 + (-curBandDynEnv[b]) * 1.4 * envNorm);
            }

            float chIn[2] = { bL[b], bR[b] };
            const int routing = bs.routing;
            if (routing != kBandRoutingStereo)
            {
                chIn[0] = 0.5f * (bL[b] + bR[b]); // Mid
                chIn[1] = 0.5f * (bL[b] - bR[b]); // Side
            }

            float chOut[2] = { 0.0f, 0.0f };
            const float totDrive = static_cast<float>(curMasterDriveLin * curBandDriveLin[b] * dynScale);
            const float bGain    = static_cast<float>(curBandGainLin[b]);
            float maxBandGr = 0.0f;
            float trajSampleIn = 0.0f, trajSampleOut = 0.0f;

            for (int ch = 0; ch < 2; ++ch)
            {
                osBypassDelay[b][ch][static_cast<size_t>(osBypWriteIdx)] = chIn[ch];
                const float cleanDelayed = osBypassDelay[b][ch][static_cast<size_t>(osBypReadIdx)];

                const bool bypassRoute = bs.bypass
                                      || (routing == kBandRoutingMidOnly && ch == 1)
                                      || (routing == kBandRoutingSideOnly && ch == 0);
                float y = 0.0f;
                if (bypassRoute)
                {
                    // Exact integer OS latency match with zero HF anti-aliasing rolloff!
                    y = cleanDelayed;
                }
                else
                {
                    float lastPre = 0.0f, lastPost = 0.0f;
                    const float pre = chIn[ch] * totDrive;
                    y = oversamplers[b][ch].process(pre, activeOsMode, [&](float s) noexcept -> float
                    {
                        const float v = clippers[b][ch].processSample(s);
                        lastPre = s; lastPost = v;
                        return v;
                    });
                    if (bs.diodeA != bs.diodeB)
                        y = static_cast<float>(dcBlock[b][ch].processHP(static_cast<double>(y)));
                    y *= cachedMakeup[b];

                    // Per-band post-Tone Butterworth LPF (smoothly bypassed >= 19.5 kHz)
                    const double toneFiltered = toneFilters[b][ch].processLP(static_cast<double>(y));
                    if (curBandToneHz[b] < 18000.0)
                        y = static_cast<float>(toneFiltered);
                    else if (curBandToneHz[b] < 19500.0)
                    {
                        const double t = (curBandToneHz[b] - 18000.0) / 1500.0;
                        y = static_cast<float>(toneFiltered * (1.0 - t) + static_cast<double>(y) * t);
                    }

                    if (ch == 0 || (routing == kBandRoutingSideOnly && ch == 1))
                    {
                        trajSampleIn = lastPre;
                        trajSampleOut = lastPost;
                    }

                    if (std::abs(lastPre) > 1e-4f)
                    {
                        const float gr = -20.0f * std::log10(std::max(0.01f, std::min(1.0f, std::abs(lastPost) / std::abs(lastPre))));
                        maxBandGr = std::max(maxBandGr, gr);
                    }
                }
                chOut[ch] = y * bGain;
            }

            if (recordTelem)
            {
                const int tIdx = bandTrajIdx[static_cast<size_t>(b)].load(std::memory_order_relaxed);
                bandTrajIn[static_cast<size_t>(b)][static_cast<size_t>(tIdx)].store(trajSampleIn, std::memory_order_relaxed);
                bandTrajOut[static_cast<size_t>(b)][static_cast<size_t>(tIdx)].store(trajSampleOut, std::memory_order_relaxed);
                bandTrajIdx[static_cast<size_t>(b)].store((tIdx + 1) % kTrajectoryPoints, std::memory_order_relaxed);
            }

            // Decode M/S back to L/R if per-band M/S routing was active
            float outBandL = chOut[0];
            float outBandR = chOut[1];
            if (routing != kBandRoutingStereo)
            {
                outBandL = chOut[0] + chOut[1];
                outBandR = chOut[0] - chOut[1];
            }

            // Per-band M/S Stereo Width (e.g. 0% sub-bass mono anchor, 130% wide highs)
            const float mid  = 0.5f * (outBandL + outBandR);
            const float side = 0.5f * (outBandL - outBandR) * static_cast<float>(curBandWidth[b]);
            const float wL = mid + side;
            const float wR = mid - side;

            bandMeterPeak[b] = std::max(std::max(std::abs(wL), std::abs(wR)), bandMeterPeak[b] * meterDecay);
            bandMeterGr[b]   = std::max(maxBandGr, bandMeterGr[b] * meterDecay);

            if (audible)
            {
                sumL += wL;
                sumR += wR;
            }
        }
        osBypWriteIdx = (osBypWriteIdx + 1) & 31;

        const float trimF  = static_cast<float>(curMasterTrimLin);
        const float mixF   = static_cast<float>(curMasterMix);
        const float bypF   = static_cast<float>(curBypass);
        const float deltaF = static_cast<float>(curDelta);

        const float wetL = sumL * trimF;
        const float wetR = sumR * trimF;
        const float mixL = dryL * (1.0f - mixF) + wetL * mixF;
        const float mixR = dryR * (1.0f - mixF) + wetR * mixF;
        const float dltL = wetL - dryL * trimF;
        const float dltR = wetR - dryR * trimF;

        const float actL = mixL * (1.0f - deltaF) + dltL * deltaF;
        const float actR = mixR * (1.0f - deltaF) + dltR * deltaF;

        outL = dryL * bypF + actL * (1.0f - bypF);
        outR = dryR * bypF + actR * (1.0f - bypF);

        meterOut = std::max(std::max(std::abs(outL), std::abs(outR)), meterOut * meterDecay);

        if ((++telemTick & 63) == 0)
        {
            liveInPeak.store(meterIn, std::memory_order_relaxed);
            liveOutPeak.store(meterOut, std::memory_order_relaxed);
            for (int b = 0; b < NumBands; ++b)
            {
                liveBandPeak[static_cast<size_t>(b)].store(bandMeterPeak[b], std::memory_order_relaxed);
                liveBandGr[static_cast<size_t>(b)].store(bandMeterGr[b], std::memory_order_relaxed);
            }
        }
    }

private:
    void updateDynamicCoeffs() noexcept
    {
        crossover.setCrossoverFrequencies(target.xoverLowHz, target.xoverHighHz);
        for (int ch = 0; ch < 2; ++ch)
        {
            dryAp1[ch].setCutoff(crossover.getFc1(), fs);
            dryAp2[ch].setCutoff(crossover.getFc2(), fs);
        }
        for (int b = 0; b < NumBands; ++b)
        {
            const auto& bs = target.bands[static_cast<size_t>(b)];
            for (int ch = 0; ch < 2; ++ch)
            {
                clippers[b][ch].setNetworkZ(curBandZ[b]);
                clippers[b][ch].setParallelCapPf(curBandCap[b]);
                toneFilters[b][ch].setButterworthLP(curBandToneHz[b], fs);
            }
            if (target.autoGain)
            {
                double nomDyn = 1.0;
                if (std::abs(curBandDynEnv[b]) > 0.005)
                {
                    constexpr double kNomBandEnv = 0.28;
                    nomDyn = (curBandDynEnv[b] > 0.0) ? (1.0 + curBandDynEnv[b] * 1.4 * kNomBandEnv)
                                                      : (1.0 / (1.0 + (-curBandDynEnv[b]) * 1.4 * kNomBandEnv));
                }
                const float totD = static_cast<float>(curMasterDriveLin * curBandDriveLin[b] * nomDyn);
                // Each linear-phase sub-band carries ~0.58x of broadband RMS; match probe scale to sub-band energy
                // so heavily clipped bands stay balanced at 0.0 dB master trim!
                cachedMakeup[b] = WDFDiodeClipper::computeAutoMakeupGain(totD * 0.62f, curBandZ[b], bs.diodeA, bs.diodeB) * 0.62f;
                if (curBandToneHz[b] < 4500.0)
                    cachedMakeup[b] *= static_cast<float>(1.0 + 0.16 * ((4500.0 - curBandToneHz[b]) / 3800.0));
            }
            else
            {
                cachedMakeup[b] = 1.0f;
            }
        }
    }

    double fs = 48000.0;
    double smoothAlpha = 0.001;
    double envAttackAlpha = 0.01, envReleaseAlpha = 0.0003;
    bool firstSet = false;
    int coeffTick = 0;

    MultibandParams target {};
    int activeOsMode = kOversample4x;

    LinearPhaseCrossover3Band crossover;
    std::array<std::array<WDFDiodeClipper, 2>, NumBands> clippers;
    std::array<std::array<mb_detail::LinearPhaseOS, 2>, NumBands> oversamplers;
    std::array<std::array<mb_detail::DcBlocker, 2>, NumBands> dcBlock;
    std::array<std::array<mb_detail::TptSVF2, 2>, NumBands> toneFilters;
    std::array<std::array<std::array<float, 32>, 2>, NumBands> osBypassDelay {};
    int osBypWriteIdx = 0;
    mb_xover_detail::TptBw2 dryAp1[2] {};
    mb_xover_detail::TptBw2 dryAp2[2] {};

    std::vector<float> dryDelayBuf[2];
    int dryWriteIdx = 0;

    double curMasterDriveLin = 1.0, curMasterTrimLin = 1.0, curMasterMix = 1.0, curBypass = 0.0, curDelta = 0.0;
    double curBandDriveLin[NumBands] { 1.0, 1.0, 1.0 };
    double curBandGainLin[NumBands]  { 1.0, 1.0, 1.0 };
    double curBandZ[NumBands]        { 1000.0, 2200.0, 4700.0 };
    double curBandCap[NumBands]      { 120.0, 120.0, 120.0 };
    double curBandWidth[NumBands]    { 1.0, 1.0, 1.0 };
    double curBandToneHz[NumBands]   { 20000.0, 20000.0, 20000.0 };
    double curBandDynEnv[NumBands]   { 0.0, 0.0, 0.0 };
    double bandEnv[NumBands]         { 0.0, 0.0, 0.0 };
    float  cachedMakeup[NumBands]    { 1.0f, 1.0f, 1.0f };

    float meterDecay = 0.999f;
    float meterIn = 0.0f, meterOut = 0.0f, lastDryL = 0.0f;
    float bandMeterPeak[NumBands] { 0.0f, 0.0f, 0.0f };
    float bandMeterGr[NumBands]   { 0.0f, 0.0f, 0.0f };
    int telemTick = 0;

    std::atomic<float> liveInPeak { 0.0f }, liveOutPeak { 0.0f };
    std::array<std::atomic<float>, NumBands> liveBandPeak {};
    std::array<std::atomic<float>, NumBands> liveBandGr {};
    std::array<std::array<std::atomic<float>, kTrajectoryPoints>, NumBands> bandTrajIn {};
    std::array<std::array<std::atomic<float>, kTrajectoryPoints>, NumBands> bandTrajOut {};
    std::array<std::atomic<int>, NumBands> bandTrajIdx {};
};

} // namespace FriedTofuDSP
