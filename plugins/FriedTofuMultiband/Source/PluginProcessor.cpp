#include "PluginProcessor.h"
#include "PluginEditor.h"

FriedTofuMBAudioProcessor::FriedTofuMBAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    pMasterDrive = apvts.getRawParameterValue("masterDrive");
    pMasterTrim  = apvts.getRawParameterValue("masterTrim");
    pMasterMix   = apvts.getRawParameterValue("masterMix");
    pXoverLow    = apvts.getRawParameterValue("crossoverLow");
    pXoverHigh   = apvts.getRawParameterValue("crossoverHigh");
    pOversample    = apvts.getRawParameterValue("oversample");
    pCrossoverMode = apvts.getRawParameterValue("crossoverMode");
    pHqOffline     = apvts.getRawParameterValue("hqOffline");
    pAutoGain      = apvts.getRawParameterValue("autoGain");
    pSoftBypass    = apvts.getRawParameterValue("softBypass");
    pDeltaMode     = apvts.getRawParameterValue("deltaMode");
    pBandLink      = apvts.getRawParameterValue("bandLink");

    const juce::String prefixes[3] = { "low_", "mid_", "high_" };
    for (int b = 0; b < 3; ++b)
    {
        bandParams[b].drive    = apvts.getRawParameterValue(prefixes[b] + "drive");
        bandParams[b].networkZ = apvts.getRawParameterValue(prefixes[b] + "networkZ");
        bandParams[b].capPf    = apvts.getRawParameterValue(prefixes[b] + "capPf");
        bandParams[b].diodeA   = apvts.getRawParameterValue(prefixes[b] + "diodeA");
        bandParams[b].diodeB   = apvts.getRawParameterValue(prefixes[b] + "diodeB");
        bandParams[b].gain     = apvts.getRawParameterValue(prefixes[b] + "gain");
        bandParams[b].width    = apvts.getRawParameterValue(prefixes[b] + "width");
        bandParams[b].tone     = apvts.getRawParameterValue(prefixes[b] + "tone");
        bandParams[b].routing  = apvts.getRawParameterValue(prefixes[b] + "routing");
        bandParams[b].dynEnv   = apvts.getRawParameterValue(prefixes[b] + "dynEnv");
        bandParams[b].mute     = apvts.getRawParameterValue(prefixes[b] + "mute");
        bandParams[b].solo     = apvts.getRawParameterValue(prefixes[b] + "solo");
        bandParams[b].bypass   = apvts.getRawParameterValue(prefixes[b] + "bypass");
    }

    loadPreset(0);
    slotStates[0] = apvts.copyState();
    slotStates[1] = apvts.copyState();
}

FriedTofuMBAudioProcessor::~FriedTofuMBAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout FriedTofuMBAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Master Parameters (all existing IDs preserved)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "masterDrive", 1 }, "Master Drive",
        juce::NormalisableRange<float>(-12.0f, 24.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "masterTrim", 1 }, "Master Trim",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "masterMix", 1 }, "Master Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 100.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "crossoverLow", 1 }, "Crossover Low-Mid",
        juce::NormalisableRange<float>(60.0f, 1200.0f, 1.0f, 0.35f), 250.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "crossoverHigh", 1 }, "Crossover Mid-High",
        juce::NormalisableRange<float>(1200.0f, 12000.0f, 1.0f, 0.35f), 3000.0f));

    // New v1.1.0+ Master controls
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "oversample", 1 }, "Oversampling",
        juce::StringArray { "1x (Raw)", "2x", "4x (Clean)", "8x (Studio)" }, 2));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "crossoverMode", 1 }, "Crossover Mode",
        juce::StringArray { "Linear Phase", "Minimum Phase (0-Lat)" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "hqOffline", 1 }, "HQ 8x Offline", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "autoGain", 1 }, "Auto Gain", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "softBypass", 1 }, "Soft Bypass", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "deltaMode", 1 }, "Delta", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "bandLink", 1 }, "Band Link", false));

    juce::StringArray diodeChoices;
    for (int i = 0; i < FriedTofuDSP::NumDiodeTypes; ++i)
        diodeChoices.add(FriedTofuDSP::AvailableDiodes[i].name);

    const juce::String prefixes[3] = { "low_", "mid_", "high_" };
    const juce::String names[3] = { "Low", "Mid", "High" };
    const float defDrives[3] = { 6.0f, 12.0f, 8.0f };
    const float defZ[3] = { 1000.0f, 2200.0f, 4700.0f };
    const float defW[3] = { 85.0f, 100.0f, 115.0f };

    for (int b = 0; b < 3; ++b)
    {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefixes[b] + "drive", 1 }, names[b] + " Drive",
            juce::NormalisableRange<float>(-12.0f, 36.0f, 0.1f), defDrives[b]));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefixes[b] + "networkZ", 1 }, names[b] + " Network Z",
            juce::NormalisableRange<float>(200.0f, 22000.0f, 1.0f, 0.30f), defZ[b]));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefixes[b] + "capPf", 1 }, names[b] + " Snubber Cap",
            juce::NormalisableRange<float>(0.0f, 15000.0f, 1.0f, 0.30f), 120.0f));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { prefixes[b] + "diodeA", 1 }, names[b] + " Diode A (+)",
            diodeChoices, (b == 0 ? 1 : (b == 2 ? 3 : 0))));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { prefixes[b] + "diodeB", 1 }, names[b] + " Diode B (-)",
            diodeChoices, (b == 2 ? 3 : 1)));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefixes[b] + "gain", 1 }, names[b] + " Level",
            juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefixes[b] + "width", 1 }, names[b] + " Stereo Width",
            juce::NormalisableRange<float>(0.0f, 200.0f, 1.0f), defW[b]));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefixes[b] + "tone", 1 }, names[b] + " Tone LP",
            juce::NormalisableRange<float>(700.0f, 20000.0f, 1.0f, 0.30f), 20000.0f));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID { prefixes[b] + "routing", 1 }, names[b] + " Routing",
            juce::StringArray { "Stereo", "Mid Only", "Side Only" }, 0));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { prefixes[b] + "dynEnv", 1 }, names[b] + " Dynamic Env",
            juce::NormalisableRange<float>(-100.0f, 100.0f, 1.0f), 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefixes[b] + "mute", 1 }, names[b] + " Mute", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefixes[b] + "solo", 1 }, names[b] + " Solo", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { prefixes[b] + "bypass", 1 }, names[b] + " Bypass", false));
    }

    return { params.begin(), params.end() };
}

FriedTofuDSP::MultibandParams FriedTofuMBAudioProcessor::readParamsFromApvts() const noexcept
{
    FriedTofuDSP::MultibandParams p;
    if (pMasterDrive) p.masterDriveDb = pMasterDrive->load();
    if (pMasterTrim)  p.masterTrimDb  = pMasterTrim->load();
    if (pMasterMix)   p.masterMixPct  = pMasterMix->load();
    if (pXoverLow)    p.xoverLowHz    = pXoverLow->load();
    if (pXoverHigh)   p.xoverHighHz   = pXoverHigh->load();
    if (pOversample)    p.oversample    = static_cast<int>(pOversample->load());
    if (pCrossoverMode) p.crossoverMode = static_cast<int>(pCrossoverMode->load());
    if (pHqOffline)     p.hqOffline     = pHqOffline->load() > 0.5f;
    if (pAutoGain)      p.autoGain      = pAutoGain->load() > 0.5f;
    if (pSoftBypass)    p.softBypass    = pSoftBypass->load() > 0.5f;
    if (pDeltaMode)     p.deltaMode     = pDeltaMode->load() > 0.5f;
    if (pBandLink)      p.bandLink      = pBandLink->load() > 0.5f;

    for (int b = 0; b < 3; ++b)
    {
        auto& bs = p.bands[static_cast<size_t>(b)];
        if (bandParams[b].drive)    bs.driveDb  = bandParams[b].drive->load();
        if (bandParams[b].networkZ) bs.networkZ = bandParams[b].networkZ->load();
        if (bandParams[b].capPf)    bs.capPf    = bandParams[b].capPf->load();
        if (bandParams[b].diodeA)   bs.diodeA   = static_cast<int>(bandParams[b].diodeA->load());
        if (bandParams[b].diodeB)   bs.diodeB   = static_cast<int>(bandParams[b].diodeB->load());
        if (bandParams[b].gain)     bs.gainDb   = bandParams[b].gain->load();
        if (bandParams[b].width)    bs.widthPct = bandParams[b].width->load();
        if (bandParams[b].tone)     bs.toneHz   = bandParams[b].tone->load();
        if (bandParams[b].routing)  bs.routing  = static_cast<int>(bandParams[b].routing->load());
        if (bandParams[b].dynEnv)   bs.dynEnv   = bandParams[b].dynEnv->load();
        if (bandParams[b].mute)     bs.mute     = bandParams[b].mute->load() > 0.5f;
        if (bandParams[b].solo)     bs.solo     = bandParams[b].solo->load() > 0.5f;
        if (bandParams[b].bypass)   bs.bypass   = bandParams[b].bypass->load() > 0.5f;
    }
    return p;
}

void FriedTofuMBAudioProcessor::loadPreset(int index)
{
    const auto& presets = FriedTofuDSP::getMBFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size())) return;
    currentProgram = index;
    const auto& p = presets[static_cast<size_t>(index)].params;

    auto setF = [this](const juce::String& id, float v) {
        if (auto* param = apvts.getParameter(id)) param->setValueNotifyingHost(param->convertTo0to1(v));
    };
    auto setC = [this](const juce::String& id, int i) {
        if (auto* param = apvts.getParameter(id)) param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i)));
    };
    auto setB = [this](const juce::String& id, bool flag) {
        if (auto* param = apvts.getParameter(id)) param->setValueNotifyingHost(flag ? 1.0f : 0.0f);
    };

    setF("masterDrive", p.masterDriveDb);
    setF("masterTrim", 0.0f); // Mandatory 0.0 dB unity trim
    setF("masterMix", p.masterMixPct);
    setF("crossoverLow", p.xoverLowHz);
    setF("crossoverHigh", p.xoverHighHz);
    setB("autoGain", p.autoGain);
    setB("softBypass", false);
    setB("deltaMode", false);

    const juce::String prefixes[3] = { "low_", "mid_", "high_" };
    for (int b = 0; b < 3; ++b)
    {
        const auto& bs = p.bands[static_cast<size_t>(b)];
        setF(prefixes[b] + "drive", bs.driveDb);
        setF(prefixes[b] + "networkZ", bs.networkZ);
        setF(prefixes[b] + "capPf", bs.capPf);
        setC(prefixes[b] + "diodeA", bs.diodeA);
        setC(prefixes[b] + "diodeB", bs.diodeB);
        setF(prefixes[b] + "gain", bs.gainDb);
        setF(prefixes[b] + "width", bs.widthPct);
        setF(prefixes[b] + "tone", bs.toneHz);
        setC(prefixes[b] + "routing", bs.routing);
        setF(prefixes[b] + "dynEnv", bs.dynEnv);
        setB(prefixes[b] + "mute", bs.mute);
        setB(prefixes[b] + "solo", bs.solo);
        setB(prefixes[b] + "bypass", bs.bypass);
    }
}

void FriedTofuMBAudioProcessor::switchSlot(int slot)
{
    slot = juce::jlimit(0, 1, slot);
    if (slot == activeSlot) return;
    slotStates[activeSlot] = apvts.copyState();
    activeSlot = slot;
    if (slotStates[activeSlot].isValid())
        apvts.replaceState(slotStates[activeSlot].createCopy());
}

void FriedTofuMBAudioProcessor::copyActiveToOtherSlot()
{
    const int other = 1 - activeSlot;
    slotStates[activeSlot] = apvts.copyState();
    slotStates[other] = slotStates[activeSlot].createCopy();
}

const juce::String FriedTofuMBAudioProcessor::getName() const { return JucePlugin_Name; }
bool FriedTofuMBAudioProcessor::acceptsMidi() const { return false; }
bool FriedTofuMBAudioProcessor::producesMidi() const { return false; }
bool FriedTofuMBAudioProcessor::isMidiEffect() const { return false; }
double FriedTofuMBAudioProcessor::getTailLengthSeconds() const { return 0.02; }

int FriedTofuMBAudioProcessor::getNumPrograms() { return static_cast<int>(FriedTofuDSP::getMBFactoryPresets().size()); }
int FriedTofuMBAudioProcessor::getCurrentProgram() { return currentProgram; }
void FriedTofuMBAudioProcessor::setCurrentProgram(int index) { loadPreset(index); }
const juce::String FriedTofuMBAudioProcessor::getProgramName(int index)
{
    const auto& presets = FriedTofuDSP::getMBFactoryPresets();
    return (index >= 0 && index < static_cast<int>(presets.size())) ? presets[static_cast<size_t>(index)].name : juce::String{};
}
void FriedTofuMBAudioProcessor::changeProgramName(int, const juce::String&) {}

void FriedTofuMBAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    mbEngine.prepare(sampleRate);
    mbEngine.setTargets(readParamsFromApvts(), isNonRealtime());
    lastReportedLatency = mbEngine.getLatencySamples();
    setLatencySamples(lastReportedLatency);
    scopeBuffer.fill(0.0f);
    dryScopeBuffer.fill(0.0f);
    scopeFifo.reset();
}

void FriedTofuMBAudioProcessor::releaseResources() { mbEngine.reset(); }

bool FriedTofuMBAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void FriedTofuMBAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalIn; i < totalOut; ++i)
        buffer.clear(i, 0, numSamples);
    if (numSamples == 0 || totalIn == 0)
        return;

    mbEngine.setTargets(readParamsFromApvts(), isNonRealtime());
    const int curLat = mbEngine.getLatencySamples();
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
            dryScopeBuffer[static_cast<size_t>(start1 + scopeWritten)] = dryS;
            scopeBuffer[static_cast<size_t>(start1 + scopeWritten)]    = wetS;
            ++scopeWritten;
        }
        else if (scopeWritten < size1 + size2)
        {
            const int idx2 = start2 + (scopeWritten - size1);
            dryScopeBuffer[static_cast<size_t>(idx2)] = dryS;
            scopeBuffer[static_cast<size_t>(idx2)]    = wetS;
            ++scopeWritten;
        }
    };

    if (totalIn == 1)
    {
        float* ch0 = buffer.getWritePointer(0);
        for (int i = 0; i < numSamples; ++i)
        {
            float yL = 0.0f, yR = 0.0f;
            mbEngine.processStereoSample(ch0[i], ch0[i], yL, yR);
            ch0[i] = yL;
            writeScope(mbEngine.getLastDryL(), yL);
        }
    }
    else
    {
        float* chL = buffer.getWritePointer(0);
        float* chR = buffer.getWritePointer(1);
        for (int i = 0; i < numSamples; ++i)
        {
            float yL = 0.0f, yR = 0.0f;
            mbEngine.processStereoSample(chL[i], chR[i], yL, yR);
            chL[i] = yL;
            chR[i] = yR;
            writeScope(mbEngine.getLastDryL(), yL);
        }
    }

    scopeFifo.finishedWrite(size1 + size2);
}

void FriedTofuMBAudioProcessor::getScopeSamples(float* wetDst, float* dryDst, int numSamples)
{
    int start1, size1, start2, size2;
    scopeFifo.prepareToRead(numSamples, start1, size1, start2, size2);
    if (size1 > 0)
    {
        std::copy(scopeBuffer.data() + start1, scopeBuffer.data() + start1 + size1, wetDst);
        if (dryDst) std::copy(dryScopeBuffer.data() + start1, dryScopeBuffer.data() + start1 + size1, dryDst);
    }
    if (size2 > 0)
    {
        std::copy(scopeBuffer.data() + start2, scopeBuffer.data() + start2 + size2, wetDst + size1);
        if (dryDst) std::copy(dryScopeBuffer.data() + start2, dryScopeBuffer.data() + start2 + size2, dryDst + size1);
    }
    scopeFifo.finishedRead(size1 + size2);
}

int FriedTofuMBAudioProcessor::getBandDiodeA(int b) const noexcept { return (b >= 0 && b < 3 && bandParams[b].diodeA) ? static_cast<int>(bandParams[b].diodeA->load()) : 0; }
int FriedTofuMBAudioProcessor::getBandDiodeB(int b) const noexcept { return (b >= 0 && b < 3 && bandParams[b].diodeB) ? static_cast<int>(bandParams[b].diodeB->load()) : 0; }
float FriedTofuMBAudioProcessor::getBandNetworkZ(int b) const noexcept { return (b >= 0 && b < 3 && bandParams[b].networkZ) ? bandParams[b].networkZ->load() : 2200.0f; }
float FriedTofuMBAudioProcessor::getBandDriveDb(int b) const noexcept { return (b >= 0 && b < 3 && bandParams[b].drive) ? bandParams[b].drive->load() : 0.0f; }
bool FriedTofuMBAudioProcessor::getBandMuted(int b) const noexcept { return (b >= 0 && b < 3 && bandParams[b].mute) ? (bandParams[b].mute->load() > 0.5f) : false; }
bool FriedTofuMBAudioProcessor::getBandSoloed(int b) const noexcept { return (b >= 0 && b < 3 && bandParams[b].solo) ? (bandParams[b].solo->load() > 0.5f) : false; }
bool FriedTofuMBAudioProcessor::getBandBypassed(int b) const noexcept { return (b >= 0 && b < 3 && bandParams[b].bypass) ? (bandParams[b].bypass->load() > 0.5f) : false; }

juce::AudioProcessorEditor* FriedTofuMBAudioProcessor::createEditor() { return new FriedTofuMBAudioProcessorEditor(*this); }
bool FriedTofuMBAudioProcessor::hasEditor() const { return true; }

void FriedTofuMBAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("uiZoomPercent", uiZoomPercent, nullptr);
    state.setProperty("currentProgram", currentProgram, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void FriedTofuMBAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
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

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FriedTofuMBAudioProcessor(); }
