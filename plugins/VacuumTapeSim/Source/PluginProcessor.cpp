#include "PluginProcessor.h"
#include "PluginEditor.h"

VacuumTapeSimAudioProcessor::VacuumTapeSimAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    pDrive       = apvts.getRawParameterValue("drive");
    pSag         = apvts.getRawParameterValue("sag");
    pIps         = apvts.getRawParameterValue("ips");
    pWow         = apvts.getRawParameterValue("wow");
    pFlutter     = apvts.getRawParameterValue("flutter");
    pBias        = apvts.getRawParameterValue("bias");
    pAsym        = apvts.getRawParameterValue("asymmetry");
    pEqMode      = apvts.getRawParameterValue("eq_mode");
    pAutoGain    = apvts.getRawParameterValue("auto_gain");
    pOutput      = apvts.getRawParameterValue("output");
    pMix         = apvts.getRawParameterValue("mix");
    pHiss        = apvts.getRawParameterValue("hiss");
    pFormula     = apvts.getRawParameterValue("tape_formula");
    pOversample  = apvts.getRawParameterValue("oversample");
    pHqOffline   = apvts.getRawParameterValue("hq_offline");
    pStereoLink  = apvts.getRawParameterValue("stereo_link");
    pScrape      = apvts.getRawParameterValue("scrape");
    pCrosstalk   = apvts.getRawParameterValue("crosstalk");
    pSoftBypass  = apvts.getRawParameterValue("soft_bypass");
    pHeadBump    = apvts.getRawParameterValue("head_bump");
    pTzFlange    = apvts.getRawParameterValue("tz_flange");
    pTapeStop    = apvts.getRawParameterValue("tape_stop");
    pDeltaListen = apvts.getRawParameterValue("delta_listen");

    pIronMode    = apvts.getRawParameterValue("iron_mode");
    pIronDrive   = apvts.getRawParameterValue("iron_drive");
    pSagHpf      = apvts.getRawParameterValue("sag_hpf");
    pHfRepro     = apvts.getRawParameterValue("hf_repro");
    pMatrixMode  = apvts.getRawParameterValue("matrix_mode");
    pSideDrive   = apvts.getRawParameterValue("side_drive");
    pStereoWidth = apvts.getRawParameterValue("stereo_width");
    pMonoBass    = apvts.getRawParameterValue("mono_bass");
    pMonitorMode = apvts.getRawParameterValue("monitor_mode");
    pTpMode      = apvts.getRawParameterValue("tp_mode");
    pTpCeiling   = apvts.getRawParameterValue("tp_ceiling");

    loadPreset(0);
    slotStates[0] = apvts.copyState();
    slotStates[1] = apvts.copyState();
}

VacuumTapeSimAudioProcessor::~VacuumTapeSimAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout VacuumTapeSimAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Original 12 backward-compatible parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("drive", 1), "Drive",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.35f), 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("sag", 1), "B+ Sag",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("ips", 1), "Tape Speed (IPS)",
        juce::NormalisableRange<float>(7.5f, 30.0f, 0.1f), 15.0f,
        juce::AudioParameterFloatAttributes().withLabel("IPS")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("wow", 1), "Wow",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.02f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("flutter", 1), "Flutter",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.01f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("bias", 1), "Bias",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("asymmetry", 1), "Asymmetry",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.04f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("eq_mode", 1), "EQ Curve",
        juce::StringArray { "NAB", "CCIR", "FLAT" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("auto_gain", 1), "Auto Gain", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("output", 1), "Output",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mix", 1), "Dry / Wet",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("hiss", 1), "Tape Hiss",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));

    // v1.1.0 physical studio parameters
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("tape_formula", 1), "Tape Formula",
        juce::StringArray { "456 Grand", "GP9 Modern", "250 Vintage", "Fe2O3 Cassette" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("oversample", 1), "Oversampling",
        juce::StringArray { "1x", "2x", "4x", "8x" }, 2));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("hq_offline", 1), "HQ 8x Offline", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("stereo_link", 1), "Stereo Link",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 90.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("scrape", 1), "Scrape Flutter",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.06f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("crosstalk", 1), "Head Crosstalk",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.12f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("soft_bypass", 1), "Soft Bypass", false));

    // v1.1.1 mastering contour, two-deck TZF, inertial brake & delta audition parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("head_bump", 1), "Head Bump",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.5f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("tz_flange", 1), "Through-Zero Flange", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("tape_stop", 1), "Tape Stop", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("delta_listen", 1), "Delta Listen", false));

    // v1.2.0 Mix-Bus & Mastering Transfer Deck parameters
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("iron_mode", 1), "Iron Topology",
        juce::StringArray { "Servo Direct", "Steel Bus", "Nickel Master" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("iron_drive", 1), "Iron Saturation",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("sag_hpf", 1), "Sag SC HPF",
        juce::NormalisableRange<float>(20.0f, 250.0f, 1.0f, 0.55f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("hf_repro", 1), "HF Repro Cal",
        juce::NormalisableRange<float>(-4.5f, 4.5f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("matrix_mode", 1), "Matrix Mode",
        juce::StringArray { "Stereo L/R", "Mid-Side" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("side_drive", 1), "Side Drive",
        juce::NormalisableRange<float>(-6.0f, 6.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("stereo_width", 1), "Stereo Width",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.5f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mono_bass", 1), "Mono Bass",
        juce::NormalisableRange<float>(20.0f, 220.0f, 1.0f, 0.60f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("monitor_mode", 1), "Monitor Mode",
        juce::StringArray { "ST", "MID", "SIDE", "MONO" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("tp_mode", 1), "True-Peak Mode",
        juce::StringArray { "OFF", "LIMIT", "SOFT" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("tp_ceiling", 1), "True-Peak Ceiling",
        juce::NormalisableRange<float>(-3.0f, 0.0f, 0.05f), -1.0f,
        juce::AudioParameterFloatAttributes().withLabel("dBTP")));

    return { params.begin(), params.end() };
}

vts::TapeParams VacuumTapeSimAudioProcessor::readParamsFromApvts() const noexcept
{
    vts::TapeParams p;
    if (pDrive)       p.drive       = pDrive->load();
    if (pSag)         p.sag         = pSag->load();
    if (pIps)         p.ips         = pIps->load();
    if (pWow)         p.wow         = pWow->load();
    if (pFlutter)     p.flutter     = pFlutter->load();
    if (pBias)        p.bias        = pBias->load();
    if (pAsym)        p.asymmetry   = pAsym->load();
    if (pEqMode)      p.eqMode      = static_cast<int>(pEqMode->load());
    if (pAutoGain)    p.autoGain    = pAutoGain->load() > 0.5f;
    if (pOutput)      p.outputDb    = pOutput->load();
    if (pMix)         p.mixPercent  = pMix->load();
    if (pHiss)        p.hiss        = pHiss->load();
    if (pFormula)     p.formula     = static_cast<int>(pFormula->load());
    if (pOversample)  p.oversample  = static_cast<int>(pOversample->load());
    if (pHqOffline)   p.hqOffline   = pHqOffline->load() > 0.5f;
    if (pStereoLink)  p.stereoLink  = pStereoLink->load();
    if (pScrape)      p.scrape      = pScrape->load();
    if (pCrosstalk)   p.crosstalk   = pCrosstalk->load();
    if (pSoftBypass)  p.softBypass  = pSoftBypass->load() > 0.5f;
    if (pHeadBump)    p.headBumpPct = pHeadBump->load();
    if (pTzFlange)    p.tzFlange    = pTzFlange->load() > 0.5f;
    if (pTapeStop)    p.tapeStop    = pTapeStop->load() > 0.5f;
    if (pDeltaListen) p.deltaListen = pDeltaListen->load() > 0.5f;

    if (pIronMode)    p.ironMode    = static_cast<int>(pIronMode->load());
    if (pIronDrive)   p.ironDrive   = pIronDrive->load();
    if (pSagHpf)      p.sagScHpfHz  = pSagHpf->load();
    if (pHfRepro)     p.hfReproDb   = pHfRepro->load();
    if (pMatrixMode)  p.matrixMode  = static_cast<int>(pMatrixMode->load());
    if (pSideDrive)   p.sideDriveDb = pSideDrive->load();
    if (pStereoWidth) p.stereoWidth = pStereoWidth->load();
    if (pMonoBass)    p.monoBassHz  = pMonoBass->load();
    if (pMonitorMode) p.monitorMode = static_cast<int>(pMonitorMode->load());
    if (pTpMode)      p.tpMode      = static_cast<int>(pTpMode->load());
    if (pTpCeiling)   p.tpCeilingDb = pTpCeiling->load();
    return p;
}

void VacuumTapeSimAudioProcessor::loadPreset(int index)
{
    const auto& presets = vts::getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentProgram = index;
    const auto& p = presets[static_cast<size_t>(index)].params;

    auto setFloat = [this](const char* id, float val)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(val));
    };
    auto setChoice = [this](const char* id, int idx)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(idx)));
    };
    auto setBool = [this](const char* id, bool flag)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(flag ? 1.0f : 0.0f);
    };

    setFloat("drive", p.drive);
    setFloat("sag", p.sag);
    setFloat("ips", p.ips);
    setFloat("wow", p.wow);
    setFloat("flutter", p.flutter);
    setFloat("bias", p.bias);
    setFloat("asymmetry", p.asymmetry);
    setChoice("eq_mode", p.eqMode);
    setBool("auto_gain", p.autoGain);
    setFloat("output", 0.0f); // Strict 0.0 dB unity trim
    if (!mixLocked)
        setFloat("mix", p.mixPercent);
    setFloat("hiss", p.hiss);
    setChoice("tape_formula", p.formula);
    setFloat("stereo_link", p.stereoLink);
    setFloat("scrape", p.scrape);
    setFloat("crosstalk", p.crosstalk);
    setBool("soft_bypass", false);
    setFloat("head_bump", p.headBumpPct);
    setBool("tz_flange", p.tzFlange);
    setBool("tape_stop", false);
    setBool("delta_listen", false);

    setChoice("iron_mode", p.ironMode);
    setFloat("iron_drive", p.ironDrive);
    setFloat("sag_hpf", p.sagScHpfHz);
    setFloat("hf_repro", p.hfReproDb);
    setChoice("matrix_mode", p.matrixMode);
    setFloat("side_drive", p.sideDriveDb);
    setFloat("stereo_width", p.stereoWidth);
    setFloat("mono_bass", p.monoBassHz);
    setChoice("monitor_mode", vts::kMonStereo);
    setChoice("tp_mode", p.tpMode);
    setFloat("tp_ceiling", p.tpCeilingDb);
}

void VacuumTapeSimAudioProcessor::switchSlot(int newSlot)
{
    newSlot = juce::jlimit(0, 1, newSlot);
    if (newSlot == activeSlot)
        return;

    slotStates[activeSlot] = apvts.copyState();
    activeSlot = newSlot;
    if (slotStates[activeSlot].isValid())
        apvts.replaceState(slotStates[activeSlot].createCopy());
}

void VacuumTapeSimAudioProcessor::copyActiveToOtherSlot()
{
    const int other = 1 - activeSlot;
    slotStates[activeSlot] = apvts.copyState();
    slotStates[other] = slotStates[activeSlot].createCopy();
}

int VacuumTapeSimAudioProcessor::getNumPrograms()
{
    return static_cast<int>(vts::getFactoryPresets().size());
}

int VacuumTapeSimAudioProcessor::getCurrentProgram() { return currentProgram; }
void VacuumTapeSimAudioProcessor::setCurrentProgram(int index) { loadPreset(index); }

const juce::String VacuumTapeSimAudioProcessor::getProgramName(int index)
{
    const auto& presets = vts::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void VacuumTapeSimAudioProcessor::changeProgramName(int, const juce::String&) {}

const juce::String VacuumTapeSimAudioProcessor::getName() const { return JucePlugin_Name; }
bool VacuumTapeSimAudioProcessor::acceptsMidi() const { return false; }
bool VacuumTapeSimAudioProcessor::producesMidi() const { return false; }
bool VacuumTapeSimAudioProcessor::isMidiEffect() const { return false; }
double VacuumTapeSimAudioProcessor::getTailLengthSeconds() const { return 0.05; }

void VacuumTapeSimAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    tapeEngine.prepare(sampleRate, samplesPerBlock);
    tapeEngine.setTargets(readParamsFromApvts(), isNonRealtime());
    lastReportedLatency = tapeEngine.getLatencySamples();
    setLatencySamples(lastReportedLatency);
}

void VacuumTapeSimAudioProcessor::releaseResources() {}

bool VacuumTapeSimAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void VacuumTapeSimAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    if (numSamples == 0 || totalNumInputChannels == 0)
        return;

    tapeEngine.setTargets(readParamsFromApvts(), isNonRealtime());
    const int curLatency = tapeEngine.getLatencySamples();
    if (curLatency != lastReportedLatency)
    {
        lastReportedLatency = curLatency;
        setLatencySamples(curLatency);
    }

    if (totalNumInputChannels == 1)
    {
        float* ch0 = buffer.getWritePointer(0);
        for (int i = 0; i < numSamples; ++i)
        {
            float outL = 0.0f, outR = 0.0f;
            tapeEngine.processStereoSample(ch0[i], ch0[i], outL, outR);
            ch0[i] = outL;
        }
    }
    else
    {
        float* chL = buffer.getWritePointer(0);
        float* chR = buffer.getWritePointer(1);
        for (int i = 0; i < numSamples; ++i)
        {
            float outL = 0.0f, outR = 0.0f;
            tapeEngine.processStereoSample(chL[i], chR[i], outL, outR);
            chL[i] = outL;
            chR[i] = outR;
        }
    }
}

juce::AudioProcessorEditor* VacuumTapeSimAudioProcessor::createEditor()
{
    return new VacuumTapeSimAudioProcessorEditor(*this);
}

bool VacuumTapeSimAudioProcessor::hasEditor() const { return true; }

void VacuumTapeSimAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("uiZoomPercent", uiZoomPercent, nullptr);
    state.setProperty("currentProgram", currentProgram, nullptr);
    state.setProperty("mixLocked", mixLocked, nullptr);
    state.setProperty("uiEasyMode", uiEasyMode, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VacuumTapeSimAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        if (tree.hasProperty("uiZoomPercent"))
            uiZoomPercent = juce::jlimit(80, 140, static_cast<int>(tree.getProperty("uiZoomPercent")));
        if (tree.hasProperty("currentProgram"))
            currentProgram = juce::jlimit(0, getNumPrograms() - 1, static_cast<int>(tree.getProperty("currentProgram")));
        if (tree.hasProperty("mixLocked"))
            mixLocked = static_cast<bool>(tree.getProperty("mixLocked"));
        if (tree.hasProperty("uiEasyMode"))
            uiEasyMode = static_cast<bool>(tree.getProperty("uiEasyMode"));
        apvts.replaceState(tree);
        // Never restore temporary solo/monitor state across fresh session loads if desired?
        // Actually restoring monitorMode or resetting solo is fine since offline bounce always guards it!
        slotStates[activeSlot] = apvts.copyState();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VacuumTapeSimAudioProcessor();
}
