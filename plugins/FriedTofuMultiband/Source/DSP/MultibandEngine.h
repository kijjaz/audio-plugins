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

struct BandSettings
{
    float driveDb   = 6.0f;
    float networkZ  = 2200.0f;
    float capPf     = 120.0f;
    int   diodeA    = 0;
    int   diodeB    = 0;
    float gainDb    = 0.0f;
    float widthPct  = 100.0f; // 0% mono .. 100% stereo .. 200% wide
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
    bool  hqOffline     = true;
    bool  autoGain      = true;
    bool  softBypass    = false;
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
} // namespace mb_detail

class MultibandEngine
{
public:
    static constexpr int NumBands = 3;

    void prepare(double sampleRateHz)
    {
        fs = std::max(8000.0, sampleRateHz);
        smoothAlpha = 1.0 - std::exp(-1.0 / (0.012 * fs));
        meterDecay  = static_cast<float>(std::exp(-1.0 / (0.160 * fs)));

        crossover.prepare(fs);
        dryDelayBuf[0].assign(2048, 0.0f);
        dryDelayBuf[1].assign(2048, 0.0f);
        dryWriteIdx = 0;

        for (int b = 0; b < NumBands; ++b)
        {
            bandMeterPeak[b] = 0.0f;
            bandMeterGr[b] = 0.0f;
            cachedMakeup[b] = 1.0f;
            for (int ch = 0; ch < 2; ++ch)
            {
                clippers[b][ch].reset();
                oversamplers[b][ch].reset();
                dcBlock[b][ch].reset();
                dcBlock[b][ch].setCutoff(15.0, fs);
            }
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
            for (int ch = 0; ch < 2; ++ch)
            {
                clippers[b][ch].reset();
                oversamplers[b][ch].reset();
                dcBlock[b][ch].reset();
            }
    }

    void setTargets(const MultibandParams& p, bool isOffline = false) noexcept
    {
        target = p;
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
            for (int b = 0; b < NumBands; ++b)
            {
                const auto& bs = p.bands[static_cast<size_t>(b)];
                curBandDriveLin[b] = std::pow(10.0, static_cast<double>(bs.driveDb) / 20.0);
                curBandGainLin[b]  = std::pow(10.0, static_cast<double>(bs.gainDb) / 20.0);
                curBandZ[b]        = bs.networkZ;
                curBandCap[b]      = bs.capPf;
                curBandWidth[b]    = bs.widthPct * 0.01;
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

    float getLiveBandPeak(int b) const noexcept { return liveBandPeak[static_cast<size_t>(std::clamp(b, 0, 2))].load(std::memory_order_relaxed); }
    float getLiveBandGrDb(int b) const noexcept { return liveBandGr[static_cast<size_t>(std::clamp(b, 0, 2))].load(std::memory_order_relaxed); }
    float getLiveInPeak() const noexcept        { return liveInPeak.load(std::memory_order_relaxed); }
    float getLiveOutPeak() const noexcept       { return liveOutPeak.load(std::memory_order_relaxed); }

    inline void processStereoSample(float inL, float inR, float& outL, float& outR) noexcept
    {
        // Smooth master & per-band continuous parameters
        curMasterDriveLin += smoothAlpha * (std::pow(10.0, static_cast<double>(target.masterDriveDb) / 20.0) - curMasterDriveLin);
        curMasterTrimLin  += smoothAlpha * (std::pow(10.0, static_cast<double>(target.masterTrimDb) / 20.0) - curMasterTrimLin);
        curMasterMix      += smoothAlpha * (static_cast<double>(target.masterMixPct) * 0.01 - curMasterMix);
        curBypass         += smoothAlpha * ((target.softBypass ? 1.0 : 0.0) - curBypass);

        for (int b = 0; b < NumBands; ++b)
        {
            const auto& bs = target.bands[static_cast<size_t>(b)];
            curBandDriveLin[b] += smoothAlpha * (std::pow(10.0, static_cast<double>(bs.driveDb) / 20.0) - curBandDriveLin[b]);
            curBandGainLin[b]  += smoothAlpha * (std::pow(10.0, static_cast<double>(bs.gainDb) / 20.0) - curBandGainLin[b]);
            curBandZ[b]        += smoothAlpha * (static_cast<double>(bs.networkZ) - curBandZ[b]);
            curBandCap[b]      += smoothAlpha * (static_cast<double>(bs.capPf) - curBandCap[b]);
            curBandWidth[b]    += smoothAlpha * (static_cast<double>(bs.widthPct) * 0.01 - curBandWidth[b]);
        }

        if ((++coeffTick & 63) == 0)
            updateDynamicCoeffs();

        meterIn = std::max(std::max(std::abs(inL), std::abs(inR)), meterIn * meterDecay);

        // Always tick PDC-aligned dry delay buffer (fixes stale-audio bug when Mix toggles from 100% -> <100%!)
        const int pdc = getLatencySamples();
        const int dryMask = 2047;
        dryDelayBuf[0][static_cast<size_t>(dryWriteIdx)] = inL;
        dryDelayBuf[1][static_cast<size_t>(dryWriteIdx)] = inR;
        const int dryReadIdx = (dryWriteIdx - pdc) & dryMask;
        const float dryL = dryDelayBuf[0][static_cast<size_t>(dryReadIdx)];
        const float dryR = dryDelayBuf[1][static_cast<size_t>(dryReadIdx)];
        dryWriteIdx = (dryWriteIdx + 1) & dryMask;

        // 3-band linear-phase FIR split
        float bL[3], bR[3];
        crossover.processSample(0, inL, bL[0], bL[1], bL[2]);
        crossover.processSample(1, inR, bR[0], bR[1], bR[2]);
        crossover.advanceWriteIndex();

        const bool anySolo = target.bands[0].solo || target.bands[1].solo || target.bands[2].solo;
        float sumL = 0.0f, sumR = 0.0f;

        for (int b = 0; b < NumBands; ++b)
        {
            const auto& bs = target.bands[static_cast<size_t>(b)];
            const bool audible = !bs.mute && (!anySolo || bs.solo);

            float chIn[2] = { bL[b], bR[b] };
            float chOut[2] = { 0.0f, 0.0f };
            const float totDrive = static_cast<float>(curMasterDriveLin * curBandDriveLin[b]);
            const float bGain    = static_cast<float>(curBandGainLin[b]);
            float maxBandGr = 0.0f;

            for (int ch = 0; ch < 2; ++ch)
            {
                float y = 0.0f;
                if (bs.bypass)
                {
                    // Exact OS latency match on bypassed band so band summation never phase-shifts!
                    y = oversamplers[b][ch].process(chIn[ch], activeOsMode, [](float s) noexcept { return s; });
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

                    if (std::abs(lastPre) > 1e-4f)
                    {
                        const float gr = -20.0f * std::log10(std::max(0.01f, std::min(1.0f, std::abs(lastPost) / std::abs(lastPre))));
                        maxBandGr = std::max(maxBandGr, gr);
                    }
                }
                chOut[ch] = y * bGain;
            }

            // Per-band M/S Stereo Width (e.g. 0% sub-bass mono anchor, 130% wide highs)
            const float mid  = 0.5f * (chOut[0] + chOut[1]);
            const float side = 0.5f * (chOut[0] - chOut[1]) * static_cast<float>(curBandWidth[b]);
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

        const float trimF = static_cast<float>(curMasterTrimLin);
        const float mixF  = static_cast<float>(curMasterMix);
        const float bypF  = static_cast<float>(curBypass);

        const float wetL = sumL * trimF;
        const float wetR = sumR * trimF;
        const float mixL = dryL * (1.0f - mixF) + wetL * mixF;
        const float mixR = dryR * (1.0f - mixF) + wetR * mixF;

        outL = dryL * bypF + mixL * (1.0f - bypF);
        outR = dryR * bypF + mixR * (1.0f - bypF);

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
        for (int b = 0; b < NumBands; ++b)
        {
            const auto& bs = target.bands[static_cast<size_t>(b)];
            for (int ch = 0; ch < 2; ++ch)
            {
                clippers[b][ch].setNetworkZ(curBandZ[b]);
                clippers[b][ch].setParallelCapPf(curBandCap[b]);
            }
            if (target.autoGain)
            {
                const float totD = static_cast<float>(curMasterDriveLin * curBandDriveLin[b]);
                // Each linear-phase sub-band carries ~0.58x of broadband RMS; match probe scale to sub-band energy
                // so heavily clipped bands stay balanced at 0.0 dB master trim!
                cachedMakeup[b] = WDFDiodeClipper::computeAutoMakeupGain(totD * 0.62f, curBandZ[b], bs.diodeA, bs.diodeB) * 0.62f;
            }
            else
            {
                cachedMakeup[b] = 1.0f;
            }
        }
    }

    double fs = 48000.0;
    double smoothAlpha = 0.001;
    bool firstSet = false;
    int coeffTick = 0;

    MultibandParams target {};
    int activeOsMode = kOversample4x;

    LinearPhaseCrossover3Band crossover;
    std::array<std::array<WDFDiodeClipper, 2>, NumBands> clippers;
    std::array<std::array<mb_detail::LinearPhaseOS, 2>, NumBands> oversamplers;
    std::array<std::array<mb_detail::DcBlocker, 2>, NumBands> dcBlock;

    std::vector<float> dryDelayBuf[2];
    int dryWriteIdx = 0;

    double curMasterDriveLin = 1.0, curMasterTrimLin = 1.0, curMasterMix = 1.0, curBypass = 0.0;
    double curBandDriveLin[NumBands] { 1.0, 1.0, 1.0 };
    double curBandGainLin[NumBands]  { 1.0, 1.0, 1.0 };
    double curBandZ[NumBands]        { 1000.0, 2200.0, 4700.0 };
    double curBandCap[NumBands]      { 120.0, 120.0, 120.0 };
    double curBandWidth[NumBands]    { 1.0, 1.0, 1.0 };
    float  cachedMakeup[NumBands]    { 1.0f, 1.0f, 1.0f };

    float meterDecay = 0.999f;
    float meterIn = 0.0f, meterOut = 0.0f;
    float bandMeterPeak[NumBands] { 0.0f, 0.0f, 0.0f };
    float bandMeterGr[NumBands]   { 0.0f, 0.0f, 0.0f };
    int telemTick = 0;

    std::atomic<float> liveInPeak { 0.0f }, liveOutPeak { 0.0f };
    std::array<std::atomic<float>, NumBands> liveBandPeak {};
    std::array<std::atomic<float>, NumBands> liveBandGr {};
};

} // namespace FriedTofuDSP
