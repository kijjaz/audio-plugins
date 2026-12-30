#include "PluginProcessor.h"
#include "PluginEditor.h"

FriedTofuAudioProcessor::FriedTofuAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    pDrive      = apvts.getRawParameterValue("drive");
    pNetworkZ   = apvts.getRawParameterValue("networkZ");
    pDiodeA     = apvts.getRawParameterValue("diodeA");
    pDiodeB     = apvts.getRawParameterValue("diodeB");
    pTone       = apvts.getRawParameterValue("tone");
    pMix        = apvts.getRawParameterValue("mix");
    pTrim       = apvts.getRawParameterValue("trim");
    pOversample = apvts.getRawParameterValue("oversample");
    pCapPf      = apvts.getRawParameterValue("capPf");
    pTightHz    = apvts.getRawParameterValue("tightHz");
    pRouting    = apvts.getRawParameterValue("routing");
    pAutoGain   = apvts.getRawParameterValue("autoGain");
    pHqOffline  = apvts.getRawParameterValue("hqOffline");
    pSoftBypass = apvts.getRawParameterValue("softBypass");
    pDynEnv     = apvts.getRawParameterValue("dynEnv");
    pDeltaMode  = apvts.getRawParameterValue("deltaMode");

    loadPreset(0);
    slotStates[0] = apvts.copyState();
    slotStates[1] = apvts.copyState();
}

FriedTofuAudioProcessor::~FriedTofuAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout FriedTofuAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Original 8 backward-compatible parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("drive", 1), "Drive",
        juce::NormalisableRange<float>(-12.0f, 40.0f, 0.1f), 6.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("networkZ", 1), "Network Z",
        juce::NormalisableRange<float>(200.0f, 22000.0f, 1.0f, 0.35f), 1000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Ohms")));

    juce::StringArray diodeChoices;
    for (int i = 0; i < FriedTofuDSP::NumDiodeTypes; ++i)
        diodeChoices.add(FriedTofuDSP::AvailableDiodes[i].name);

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("diodeA", 1), "Diode A (+)", diodeChoices, 1));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("diodeB", 1), "Diode B (-)", diodeChoices, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("tone", 1), "Tone",
        juce::NormalisableRange<float>(700.0f, 20000.0f, 1.0f, 0.3f), 16500.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("trim", 1), "Trim",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("oversample", 1), "Oversampling",
        juce::StringArray { "1x (Raw)", "2x", "4x (Clean)", "8x (Studio)" }, 2));

    // New v1.1.0 reactive WDF & studio parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("capPf", 1), "Snubber Cap",
        juce::NormalisableRange<float>(0.0f, 15000.0f, 1.0f, 0.3f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel("pF")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("tightHz", 1), "Pre-Tight HP",
        juce::NormalisableRange<float>(20.0f, 350.0f, 1.0f, 0.45f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("routing", 1), "Routing",
        juce::StringArray { "Stereo", "Mid Only", "Side Only" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("autoGain", 1), "Auto Gain", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("hqOffline", 1), "HQ 8x Offline", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("softBypass", 1), "Soft Bypass", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("dynEnv", 1), "Dynamic Env",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("deltaMode", 1), "Delta", false));

    return { params.begin(), params.end() };
}

FriedTofuDSP::FriedTofuParams FriedTofuAudioProcessor::readParamsFromApvts() const noexcept
{
    FriedTofuDSP::FriedTofuParams p;
    if (pDrive)      p.driveDb    = pDrive->load();
    if (pNetworkZ)   p.networkZ   = pNetworkZ->load();
    if (pDiodeA)     p.diodeA     = static_cast<int>(pDiodeA->load());
    if (pDiodeB)     p.diodeB     = static_cast<int>(pDiodeB->load());
    if (pTone)       p.toneHz     = pTone->load();
    if (pMix)        p.mixPercent = pMix->load();
    if (pTrim)       p.trimDb     = pTrim->load();
    if (pOversample) p.oversample = static_cast<int>(pOversample->load());
    if (pCapPf)      p.capPf      = pCapPf->load();
    if (pTightHz)    p.tightHz    = pTightHz->load();
    if (pRouting)    p.routing    = static_cast<int>(pRouting->load());
    if (pAutoGain)   p.autoGain   = pAutoGain->load() > 0.5f;
    if (pHqOffline)  p.hqOffline  = pHqOffline->load() > 0.5f;
    if (pSoftBypass) p.softBypass = pSoftBypass->load() > 0.5f;
    if (pDynEnv)     p.dynEnv     = pDynEnv->load();
    if (pDeltaMode)  p.deltaMode  = pDeltaMode->load() > 0.5f;
    return p;
}

void FriedTofuAudioProcessor::loadPreset(int index)
{
    const auto& presets = FriedTofuDSP::getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentProgram = index;
    const auto& p = presets[static_cast<size_t>(index)].params;

    auto setF = [this](const char* id, float v) {
        if (auto* param = apvts.getParameter(id)) param->setValueNotifyingHost(param->convertTo0to1(v));
    };
    auto setC = [this](const char* id, int i) {
        if (auto* param = apvts.getParameter(id)) param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i)));
    };
    auto setB = [this](const char* id, bool b) {
        if (auto* param = apvts.getParameter(id)) param->setValueNotifyingHost(b ? 1.0f : 0.0f);
    };

    setF("drive", p.driveDb);
    setF("networkZ", p.networkZ);
    setC("diodeA", p.diodeA);
    setC("diodeB", p.diodeB);
    setF("tone", p.toneHz);
    setF("mix", p.mixPercent);
    setF("trim", 0.0f); // Mandatory 0.0 dB unity trim
    setF("capPf", p.capPf);
    setF("tightHz", p.tightHz);
    setC("routing", p.routing);
    setB("autoGain", p.autoGain);
    setB("softBypass", false);
    setF("dynEnv", p.dynEnv);
    setB("deltaMode", false);
}

void FriedTofuAudioProcessor::switchSlot(int slot)
{
    slot = juce::jlimit(0, 1, slot);
    if (slot == activeSlot) return;
    slotStates[activeSlot] = apvts.copyState();
    activeSlot = slot;
    if (slotStates[activeSlot].isValid())
        apvts.replaceState(slotStates[activeSlot].createCopy());
}

void FriedTofuAudioProcessor::copyActiveToOtherSlot()
{
    const int other = 1 - activeSlot;
    slotStates[activeSlot] = apvts.copyState();
    slotStates[other] = slotStates[activeSlot].createCopy();
}

const juce::String FriedTofuAudioProcessor::getName() const { return JucePlugin_Name; }
bool FriedTofuAudioProcessor::acceptsMidi() const { return false; }
bool FriedTofuAudioProcessor::producesMidi() const { return false; }
bool FriedTofuAudioProcessor::isMidiEffect() const { return false; }
double FriedTofuAudioProcessor::getTailLengthSeconds() const { return 0.01; }

int FriedTofuAudioProcessor::getNumPrograms() { return static_cast<int>(FriedTofuDSP::getFactoryPresets().size()); }
int FriedTofuAudioProcessor::getCurrentProgram() { return currentProgram; }
void FriedTofuAudioProcessor::setCurrentProgram(int index) { loadPreset(index); }
const juce::String FriedTofuAudioProcessor::getProgramName(int index)
{
    const auto& presets = FriedTofuDSP::getFactoryPresets();
    return (index >= 0 && index < static_cast<int>(presets.size())) ? presets[static_cast<size_t>(index)].name : juce::String{};
}
void FriedTofuAudioProcessor::changeProgramName(int, const juce::String&) {}

void FriedTofuAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    engine.prepare(sampleRate);
    engine.setTargets(readParamsFromApvts(), isNonRealtime());
    lastReportedLatency = engine.getLatencySamples();
    setLatencySamples(lastReportedLatency);
    wetScopeBuf.fill(0.0f);
    dryScopeBuf.fill(0.0f);
    scopeFifo.reset();
}

void FriedTofuAudioProcessor::releaseResources() {}

bool FriedTofuAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void FriedTofuAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalIn; i < totalOut; ++i)
        buffer.clear(i, 0, numSamples);
    if (numSamples == 0 || totalIn == 0)
        return;

    engine.setTargets(readParamsFromApvts(), isNonRealtime());
    const int curLat = engine.getLatencySamples();
    if (curLat != lastReportedLatency)
    {
        lastReportedLatency = curLat;
        setLatencySamples(curLat);
    }

    int start1, size1, start2, size2;
    scopeFifo.prepareToWrite(numSamples, start1, size1, start2, size2);
    int scopeWritten = 0;

    auto writeScope = [&](float dryS, float wetS)
    {
        if (scopeWritten < size1)
        {
            dryScopeBuf[static_cast<size_t>(start1 + scopeWritten)] = dryS;
            wetScopeBuf[static_cast<size_t>(start1 + scopeWritten)] = wetS;
            ++scopeWritten;
        }
        else if (scopeWritten < size1 + size2)
        {
            const int idx2 = start2 + (scopeWritten - size1);
            dryScopeBuf[static_cast<size_t>(idx2)] = dryS;
            wetScopeBuf[static_cast<size_t>(idx2)] = wetS;
            ++scopeWritten;
        }
    };

    if (totalIn == 1)
    {
        float* ch0 = buffer.getWritePointer(0);
        for (int i = 0; i < numSamples; ++i)
        {
            const float d = ch0[i];
            float yL = 0.0f, yR = 0.0f;
            engine.processStereoSample(d, d, yL, yR);
            ch0[i] = yL;
            writeScope(d, yL);
        }
    }
    else
    {
        float* chL = buffer.getWritePointer(0);
        float* chR = buffer.getWritePointer(1);
        for (int i = 0; i < numSamples; ++i)
        {
            const float dL = chL[i];
            float yL = 0.0f, yR = 0.0f;
            engine.processStereoSample(dL, chR[i], yL, yR);
            chL[i] = yL;
            chR[i] = yR;
            writeScope(dL, yL);
        }
    }

    scopeFifo.finishedWrite(size1 + size2);
}

void FriedTofuAudioProcessor::getScopeSamples(float* wetDst, float* dryDst, int numSamples)
{
    int start1, size1, start2, size2;
    scopeFifo.prepareToRead(numSamples, start1, size1, start2, size2);
    if (size1 > 0)
    {
        std::copy(wetScopeBuf.data() + start1, wetScopeBuf.data() + start1 + size1, wetDst);
        if (dryDst) std::copy(dryScopeBuf.data() + start1, dryScopeBuf.data() + start1 + size1, dryDst);
    }
    if (size2 > 0)
    {
        std::copy(wetScopeBuf.data() + start2, wetScopeBuf.data() + start2 + size2, wetDst + size1);
        if (dryDst) std::copy(dryScopeBuf.data() + start2, dryScopeBuf.data() + start2 + size2, dryDst + size1);
    }
    scopeFifo.finishedRead(size1 + size2);
}

int FriedTofuAudioProcessor::getDiodeIndexA() const noexcept { return pDiodeA ? static_cast<int>(pDiodeA->load()) : 0; }
int FriedTofuAudioProcessor::getDiodeIndexB() const noexcept { return pDiodeB ? static_cast<int>(pDiodeB->load()) : 0; }
float FriedTofuAudioProcessor::getNetworkZOhms() const noexcept { return pNetworkZ ? pNetworkZ->load() : 1000.0f; }
float FriedTofuAudioProcessor::getDriveLinear() const noexcept { return pDrive ? juce::Decibels::decibelsToGain(pDrive->load()) : 1.0f; }

juce::AudioProcessorEditor* FriedTofuAudioProcessor::createEditor() { return new FriedTofuAudioProcessorEditor(*this); }
bool FriedTofuAudioProcessor::hasEditor() const { return true; }

void FriedTofuAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("uiZoomPercent", uiZoomPercent, nullptr);
    state.setProperty("currentProgram", currentProgram, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void FriedTofuAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        if (tree.hasProperty("uiZoomPercent"))
            uiZoomPercent = juce::jlimit(80, 140, static_cast<int>(tree.getProperty("uiZoomPercent")));
        if (tree.hasProperty("currentProgram"))
            currentProgram = juce::jlimit(0, getNumPrograms() - 1, static_cast<int>(tree.getProperty("currentProgram")));
        apvts.replaceState(tree);
        slotStates[activeSlot] = apvts.copyState();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FriedTofuAudioProcessor(); }
