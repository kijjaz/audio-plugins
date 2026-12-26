#include "PluginProcessor.h"
#include "PluginEditor.h"

TeppanyakiAudioProcessor::TeppanyakiAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "TeppanyakiParameters", createParameterLayout())
{
    setCurrentProgram(0);
    slotStateA_ = apvts_.copyState();
    slotStateB_ = apvts_.copyState();
    slotsInitialized_ = true;
}

TeppanyakiAudioProcessor::~TeppanyakiAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout TeppanyakiAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "alloy", 1 },
        "Plate Alloy",
        juce::StringArray{ "Cold-Rolled Steel (140)", "24k Gold Foil (240)", "Titanium (Ti-6Al-4V)", "Phosphor Bronze (C510)" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "quality", 1 },
        "FDTD Grid Tier",
        juce::StringArray{ "Eco (12k L1)", "Studio (16k L1)", "Ultra (24k)", "Supreme (48k Full)" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "hqBounce", 1 }, "HQ 48k Offline Bounce", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "trueStereo", 1 }, "Dual-Driver True Stereo", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "damperBrake", 1 }, "Damper Brake", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sizeScale", 1 }, "Plate Size",
        juce::NormalisableRange<float>(0.50f, 1.50f, 0.01f), 1.00f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v * 100.0f, 0) + " %"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "thicknessScale", 1 }, "Sheet Thickness",
        juce::NormalisableRange<float>(0.50f, 2.00f, 0.01f), 1.00f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v, 2) + " x"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "tensionScale", 1 }, "Spring Tension",
        juce::NormalisableRange<float>(0.25f, 2.50f, 0.01f), 1.00f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v * 100.0f, 0) + " %"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "t60Low", 1 }, "Low Decay (T60)",
        juce::NormalisableRange<float>(0.30f, 8.00f, 0.01f, 0.65f), 3.20f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v, 2) + " s"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "t60High", 1 }, "High Decay (8 kHz)",
        juce::NormalisableRange<float>(0.20f, 5.00f, 0.01f, 0.65f), 1.25f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v, 2) + " s"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sizzleDrive", 1 }, "Von Karman Sizzle",
        juce::NormalisableRange<float>(0.00f, 2.50f, 0.01f, 0.78f), 0.22f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v / 2.50f * 100.0f, 0) + " %"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "airShimmer", 1 }, "Dispersive Air",
        juce::NormalisableRange<float>(0.00f, 1.00f, 0.01f), 0.52f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v * 100.0f, 0) + " %"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "driverX", 1 }, "Driver X",
        juce::NormalisableRange<float>(0.12f, 0.88f, 0.005f), 0.37f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "driverY", 1 }, "Driver Y",
        juce::NormalisableRange<float>(0.15f, 0.85f, 0.005f), 0.43f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "pickupLX", 1 }, "Pickup L X",
        juce::NormalisableRange<float>(0.12f, 0.88f, 0.005f), 0.68f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "pickupLY", 1 }, "Pickup L Y",
        juce::NormalisableRange<float>(0.15f, 0.85f, 0.005f), 0.29f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "pickupRX", 1 }, "Pickup R X",
        juce::NormalisableRange<float>(0.12f, 0.88f, 0.005f), 0.24f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "pickupRY", 1 }, "Pickup R Y",
        juce::NormalisableRange<float>(0.15f, 0.85f, 0.005f), 0.74f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "preDelayMs", 1 }, "Pre-Delay",
        juce::NormalisableRange<float>(0.0f, 250.0f, 0.5f, 0.62f), 16.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v, 1) + " ms"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "lowCutHz", 1 }, "Input Low Cut",
        juce::NormalisableRange<float>(20.0f, 600.0f, 1.0f, 0.52f), 95.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v, 0) + " Hz"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "stereoWidth", 1 }, "Stereo Width",
        juce::NormalisableRange<float>(0.00f, 1.50f, 0.01f), 1.00f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v * 100.0f, 0) + " %"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mix", 1 }, "Dry / Wet Mix",
        juce::NormalisableRange<float>(0.00f, 1.00f, 0.005f), 0.34f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return juce::String(v * 100.0f, 0) + " %"; })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "trimDb", 1 }, "Output Trim",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [](float v, int) { return (v >= 0.0f ? "+" : "") + juce::String(v, 1) + " dB"; })));

    return { params.begin(), params.end() };
}

void TeppanyakiAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const size_t cap = static_cast<size_t>(std::max(64, samplesPerBlock));
    dryCopyL_.assign(cap, 0.0f);
    dryCopyR_.assign(cap, 0.0f);

    engine_.setOfflineRendering(isNonRealtime());
    engine_.prepare(sampleRate, samplesPerBlock);
    engine_.setParameters(readParametersFromAPVTS());

    engine_.captureWavefieldSnapshot(snapBuffers_[0]);
    engine_.captureWavefieldSnapshot(snapBuffers_[1]);
    latestSnapIdx_.store(0, std::memory_order_relaxed);
    samplesSinceSnap_ = 0;
}

void TeppanyakiAudioProcessor::releaseResources()
{
    engine_.reset();
}

bool TeppanyakiAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn == juce::AudioChannelSet::stereo() && mainOut == juce::AudioChannelSet::mono())
        return false;

    return true;
}

double TeppanyakiAudioProcessor::getTailLengthSeconds() const
{
    if (auto* p = apvts_.getRawParameterValue("t60Low"))
        return static_cast<double>(p->load());
    return 3.5;
}

TeppanyakiDSP::TeppanyakiParameters TeppanyakiAudioProcessor::readParametersFromAPVTS() const noexcept
{
    TeppanyakiDSP::TeppanyakiParameters p;
    auto rd = [this](const char* id, float fallback) -> float
    {
        if (auto* v = apvts_.getRawParameterValue(id))
            return v->load(std::memory_order_relaxed);
        return fallback;
    };

    p.alloy          = static_cast<int>(std::round(rd("alloy", 0.0f)));
    p.quality        = static_cast<int>(std::round(rd("quality", 1.0f)));
    p.hqBounce       = rd("hqBounce", 1.0f) > 0.5f;
    p.trueStereo     = rd("trueStereo", 0.0f) > 0.5f;
    p.damperBrake    = rd("damperBrake", 0.0f) > 0.5f;
    p.sizeScale      = rd("sizeScale", 1.00f);
    p.thicknessScale = rd("thicknessScale", 1.00f);
    p.tensionScale   = rd("tensionScale", 1.00f);
    p.t60Low         = rd("t60Low", 3.20f);
    p.t60High        = rd("t60High", 1.25f);
    p.sizzleDrive    = rd("sizzleDrive", 0.22f);
    p.airShimmer     = rd("airShimmer", 0.52f);
    p.driverX        = rd("driverX", 0.37f);
    p.driverY        = rd("driverY", 0.43f);
    p.pickupLX       = rd("pickupLX", 0.68f);
    p.pickupLY       = rd("pickupLY", 0.29f);
    p.pickupRX       = rd("pickupRX", 0.24f);
    p.pickupRY       = rd("pickupRY", 0.74f);
    p.preDelayMs     = rd("preDelayMs", 16.0f);
    p.lowCutHz       = rd("lowCutHz", 95.0f);
    p.stereoWidth    = rd("stereoWidth", 1.00f);
    p.mix            = rd("mix", 0.34f);
    p.trimDb         = rd("trimDb", 0.00f);
    return p;
}

void TeppanyakiAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear(ch, 0, numSamples);

    if (numSamples <= 0 || totalOut <= 0)
        return;

    if (dryCopyL_.size() < static_cast<size_t>(numSamples))
    {
        dryCopyL_.resize(static_cast<size_t>(numSamples), 0.0f);
        dryCopyR_.resize(static_cast<size_t>(numSamples), 0.0f);
    }

    const float* srcL = (totalIn > 0) ? buffer.getReadPointer(0) : nullptr;
    const float* srcR = (totalIn > 1) ? buffer.getReadPointer(1) : srcL;

    float peakInL = 0.0f, peakInR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float l = (srcL != nullptr) ? srcL[i] : 0.0f;
        const float r = (srcR != nullptr) ? srcR[i] : l;
        dryCopyL_[static_cast<size_t>(i)] = l;
        dryCopyR_[static_cast<size_t>(i)] = r;
        peakInL = std::max(peakInL, std::abs(l));
        peakInR = std::max(peakInR, std::abs(r));
    }

    engine_.setOfflineRendering(isNonRealtime());
    engine_.setParameters(readParametersFromAPVTS());

    float* dstL = buffer.getWritePointer(0);
    float* dstR = (totalOut > 1) ? buffer.getWritePointer(1) : nullptr;

    engine_.processBlock(dryCopyL_.data(), dryCopyR_.data(), dstL, dstR, numSamples);

    // Zero-click Soft Bypass crossfade
    const float bypassTarget = softBypass_.load(std::memory_order_relaxed) ? 1.0f : 0.0f;
    if (bypassCrossfade_ > 1e-5f || bypassTarget > 0.5f)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            bypassCrossfade_ += 0.005f * (bypassTarget - bypassCrossfade_);
            dstL[i] = (1.0f - bypassCrossfade_) * dstL[i] + bypassCrossfade_ * dryCopyL_[static_cast<size_t>(i)];
            if (dstR != nullptr)
                dstR[i] = (1.0f - bypassCrossfade_) * dstR[i] + bypassCrossfade_ * dryCopyR_[static_cast<size_t>(i)];
        }
    }

    float peakOutL = 0.0f, peakOutR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        peakOutL = std::max(peakOutL, std::abs(dstL[i]));
        peakOutR = std::max(peakOutR, std::abs((dstR != nullptr) ? dstR[i] : dstL[i]));
    }

    auto updateMeter = [](std::atomic<float>& atom, float peak)
    {
        const float db = (peak > 1e-5f) ? 20.0f * std::log10(peak) : -96.0f;
        const float cur = atom.load(std::memory_order_relaxed);
        const float next = (db > cur) ? db : (0.86f * cur + 0.14f * db);
        atom.store(next, std::memory_order_relaxed);
    };

    updateMeter(inDbL_, peakInL);
    updateMeter(inDbR_, peakInR);
    updateMeter(outDbL_, peakOutL);
    updateMeter(outDbR_, peakOutR);

    // Publish downsampled 68x36 2D plate wavefield at ~60 Hz
    samplesSinceSnap_ += numSamples;
    const int snapPeriod = std::max(256, static_cast<int>(getSampleRate() / 60.0));
    if (samplesSinceSnap_ >= snapPeriod)
    {
        samplesSinceSnap_ = 0;
        const int writeIdx = 1 - latestSnapIdx_.load(std::memory_order_relaxed);
        engine_.captureWavefieldSnapshot(snapBuffers_[static_cast<size_t>(writeIdx)]);
        latestSnapIdx_.store(writeIdx, std::memory_order_release);
    }
}

void TeppanyakiAudioProcessor::getLatestWavefieldSnapshot(TeppanyakiDSP::WavefieldSnapshot& outSnap) const noexcept
{
    const int idx = latestSnapIdx_.load(std::memory_order_acquire);
    outSnap = snapBuffers_[static_cast<size_t>(idx)];
}

int TeppanyakiAudioProcessor::getNumPrograms()
{
    return static_cast<int>(TeppanyakiDSP::getFactoryPresets().size());
}

const juce::String TeppanyakiAudioProcessor::getProgramName(int index)
{
    const auto& presets = TeppanyakiDSP::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return juce::String(presets[static_cast<size_t>(index)].name);
    return {};
}

void TeppanyakiAudioProcessor::changeProgramName(int, const juce::String&) {}

void TeppanyakiAudioProcessor::applyPresetParameters(const TeppanyakiDSP::TeppanyakiParameters& p)
{
    auto setVal = [this](const char* id, float plainVal)
    {
        if (auto* param = apvts_.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(plainVal));
    };

    setVal("alloy",          static_cast<float>(p.alloy));
    setVal("trueStereo",     p.trueStereo ? 1.0f : 0.0f);
    setVal("damperBrake",    p.damperBrake ? 1.0f : 0.0f);
    setVal("sizeScale",      p.sizeScale);
    setVal("thicknessScale", p.thicknessScale);
    setVal("tensionScale",   p.tensionScale);
    setVal("t60Low",         p.t60Low);
    setVal("t60High",        p.t60High);
    setVal("sizzleDrive",    p.sizzleDrive);
    setVal("airShimmer",     p.airShimmer);
    setVal("driverX",        p.driverX);
    setVal("driverY",        p.driverY);
    setVal("pickupLX",       p.pickupLX);
    setVal("pickupLY",       p.pickupLY);
    setVal("pickupRX",       p.pickupRX);
    setVal("pickupRY",       p.pickupRY);
    setVal("preDelayMs",     p.preDelayMs);
    setVal("lowCutHz",       p.lowCutHz);
    setVal("stereoWidth",    p.stereoWidth);
    setVal("mix",            p.mix);
    setVal("trimDb",         0.0f); // Strict 0.0 dB unity gain across all presets
}

void TeppanyakiAudioProcessor::setCurrentProgram(int index)
{
    const auto& presets = TeppanyakiDSP::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
    {
        currentProgram_ = index;
        applyPresetParameters(presets[static_cast<size_t>(index)].params);
    }
}

void TeppanyakiAudioProcessor::selectSlotAB(int slotIndex)
{
    if (!slotsInitialized_)
        return;

    const int clamped = (slotIndex == 1) ? 1 : 0;
    if (clamped == activeSlotAB_)
        return;

    if (activeSlotAB_ == 0)
        slotStateA_ = apvts_.copyState();
    else
        slotStateB_ = apvts_.copyState();

    activeSlotAB_ = clamped;
    apvts_.replaceState((activeSlotAB_ == 0) ? slotStateA_.createCopy() : slotStateB_.createCopy());
}

void TeppanyakiAudioProcessor::copyActiveSlotToOther()
{
    if (!slotsInitialized_)
        return;

    if (activeSlotAB_ == 0)
        slotStateB_ = apvts_.copyState();
    else
        slotStateA_ = apvts_.copyState();
}

void TeppanyakiAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    state.setProperty("currentProgram", currentProgram_, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void TeppanyakiAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts_.state.getType()))
    {
        auto restored = juce::ValueTree::fromXml(*xmlState);
        currentProgram_ = static_cast<int>(restored.getProperty("currentProgram", 0));
        apvts_.replaceState(restored);
        slotStateA_ = apvts_.copyState();
    }
}

juce::AudioProcessorEditor* TeppanyakiAudioProcessor::createEditor()
{
    return new TeppanyakiAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TeppanyakiAudioProcessor();
}
