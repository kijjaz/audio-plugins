#include "PluginProcessor.h"
#include "PluginEditor.h"

BrocaAudioProcessor::BrocaAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "BrocaParameters", createParameterLayout())
{
    setCurrentProgram(0);
    slotA_ = captureCurrentSlot();
    slotB_ = slotA_;
}

BrocaAudioProcessor::~BrocaAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout BrocaAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::StringArray voiceChoices;
    for (const auto& m : BrocaDSP::getFactoryVoiceModels())
        voiceChoices.add(m.name);

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "voice_model", 1 }, "Voice Model", voiceChoices, 0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "drive_db", 1 }, "Input Drive",
        juce::NormalisableRange<float>(-12.0f, 24.0f, 0.1f), 2.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "reactivity", 1 }, "Reactivity",
        juce::NormalisableRange<float>(0.0f, 2.0f, 0.01f), 1.15f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "source_morph", 1 }, "Source Morph",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.72f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "consonant_crisp", 1 }, "Consonant Crisp",
        juce::NormalisableRange<float>(0.0f, 2.0f, 0.01f), 0.90f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "formant_shift", 1 }, "Formant Shift",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "stereo_width", 1 }, "Stereo Tract Width",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.40f));

    static constexpr const char* kLatentNames[8] = {
        "Z0 Jaw Height",
        "Z1 Tongue Front",
        "Z2 Lip & Nasal",
        "Z3 Sibilance",
        "Z4 Prosody Pitch",
        "Z5 Fold Tension",
        "Z6 Tract Scale",
        "Z7 Theta Rhythm"
    };

    for (int i = 0; i < 8; ++i)
    {
        juce::String id = "latent_" + juce::String(i);
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ id, 1 }, kLatentNames[i],
            juce::NormalisableRange<float>(-3.0f, 3.0f, 0.01f), 0.0f));
    }

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "freeze_hold", 1 }, "Latent Hold", false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "eco_mode", 1 }, "Eco Mode (miniBroca)", false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "soft_bypass", 1 }, "Soft Bypass", false));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dry_wet", 1 }, "Dry/Wet",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "master_trim", 1 }, "Output Trim",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "pitch_mode", 1 }, "Pitch Source",
        juce::StringArray{ "Auto (YIN / MIDI)", "MIDI Poly", "MIDI Mono", "Fixed" }, 0));

    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{ "pitch_semi", 1 }, "Pitch Semitones", -24, 24, 0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "pitch_cents", 1 }, "Pitch Cents",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 1.0f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "mono_priority", 1 }, "Mono Priority",
        juce::StringArray{ "Last Note", "Low Note", "High Note" }, 0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mono_glide", 1 }, "Mono Glide",
        juce::NormalisableRange<float>(0.0f, 500.0f, 0.5f, 0.45f), 25.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "mono_legato", 1 }, "Mono Legato", true));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "mono_retrig", 1 }, "Mono Retrigger", false));

    layout.add(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{ "pb_range", 1 }, "Pitch Bend Range", 1, 24, 2));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "vib_rate", 1 }, "Vibrato Rate",
        juce::NormalisableRange<float>(0.5f, 12.0f, 0.1f), 5.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "vib_depth", 1 }, "Vibrato Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 12.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mod_wheel_vib", 1 }, "Mod Wheel -> Vibrato",
        juce::NormalisableRange<float>(0.0f, 200.0f, 1.0f), 60.0f));

    return layout;
}

bool BrocaAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    const auto inSet  = layouts.getMainInputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;
    return inSet == outSet || inSet == juce::AudioChannelSet::mono();
}

void BrocaAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    setLatencySamples(0);
    engine_.setSampleRate(sampleRate);
    engine_.reset();
    syncEngineFromParameters();
}

void BrocaAudioProcessor::releaseResources()
{
    engine_.reset();
}

void BrocaAudioProcessor::syncEngineFromParameters()
{
    const int voiceIdx = static_cast<int>(*apvts.getRawParameterValue("voice_model"));
    if (voiceIdx != lastVoiceChoiceIndex_)
    {
        // User changed the voice model dropdown -> switch to factory model unless loaded via preset/custom
        const auto& voices = BrocaDSP::getFactoryVoiceModels();
        int clampedIdx = std::clamp(voiceIdx, 0, static_cast<int>(voices.size()) - 1);
        const juce::SpinLock::ScopedLockType sl(modelLock_);
        if (!usingCustomModel_)
        {
            auto m = voices[static_cast<size_t>(clampedIdx)];
            // Preserve calibrated scalar from matching preset if applicable
            const auto& presets = BrocaAudio::getFactoryPresets();
            if (currentPresetIndex_ >= 0 && currentPresetIndex_ < static_cast<int>(presets.size())
                && presets[static_cast<size_t>(currentPresetIndex_)].model.archetypeIndex == clampedIdx)
            {
                m.internalCalibrationScalar = presets[static_cast<size_t>(currentPresetIndex_)].model.internalCalibrationScalar;
            }
            engine_.setModel(m);
        }
        lastVoiceChoiceIndex_ = voiceIdx;
    }

    std::array<float, 8> userZ;
    for (size_t i = 0; i < 8; ++i)
        userZ[i] = *apvts.getRawParameterValue("latent_" + juce::String(i));

    const int pModeIdx = std::clamp(static_cast<int>(*apvts.getRawParameterValue("pitch_mode")), 0, 3);
    const int monoPrio = std::clamp(static_cast<int>(*apvts.getRawParameterValue("mono_priority")), 0, 2);

    engine_.setParameters(
        *apvts.getRawParameterValue("drive_db"),
        *apvts.getRawParameterValue("reactivity"),
        *apvts.getRawParameterValue("source_morph"),
        *apvts.getRawParameterValue("consonant_crisp"),
        *apvts.getRawParameterValue("formant_shift"),
        *apvts.getRawParameterValue("stereo_width"),
        userZ,
        *apvts.getRawParameterValue("freeze_hold") > 0.5f,
        *apvts.getRawParameterValue("eco_mode") > 0.5f,
        *apvts.getRawParameterValue("soft_bypass") > 0.5f,
        *apvts.getRawParameterValue("dry_wet"),
        *apvts.getRawParameterValue("master_trim"),
        static_cast<BrocaDSP::PitchMode>(pModeIdx),
        *apvts.getRawParameterValue("pitch_semi"),
        *apvts.getRawParameterValue("pitch_cents"),
        static_cast<BrocaDSP::MonoPriority>(monoPrio),
        *apvts.getRawParameterValue("mono_glide"),
        *apvts.getRawParameterValue("mono_legato") > 0.5f,
        *apvts.getRawParameterValue("mono_retrig") > 0.5f,
        *apvts.getRawParameterValue("pb_range"),
        *apvts.getRawParameterValue("vib_rate"),
        *apvts.getRawParameterValue("vib_depth"),
        *apvts.getRawParameterValue("mod_wheel_vib"));
}

void BrocaAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear(ch, 0, numSamples);

    if (numSamples <= 0 || totalNumOutputChannels <= 0)
        return;

    // If mono input -> stereo output, duplicate channel 0 into channel 1 before stereo vocal tract processing
    if (totalNumInputChannels == 1 && totalNumOutputChannels >= 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    syncEngineFromParameters();

    float* left  = buffer.getWritePointer(0);
    float* right = (totalNumOutputChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    {
        const juce::SpinLock::ScopedTryLockType stl(modelLock_);
        if (stl.isLocked() && usingCustomModel_)
            engine_.setModel(customModel_);
    }

    if (midiMessages.isEmpty())
    {
        engine_.processBlock(left, right, numSamples);
        return;
    }

    // Sample-accurate MIDI splitting for Note On/Off, Pitch Bend, and All Notes Off
    int samplePos = 0;
    for (const auto metadata : midiMessages)
    {
        const int evtSample = std::clamp(metadata.samplePosition, 0, numSamples);
        const int sliceLen = evtSample - samplePos;
        if (sliceLen > 0)
        {
            engine_.processBlock(left + samplePos, right ? (right + samplePos) : nullptr, sliceLen);
            samplePos = evtSample;
        }

        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            engine_.handleMidiNoteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            engine_.handleMidiNoteOff(msg.getNoteNumber());
        else if (msg.isSustainPedalOn())
            engine_.handleMidiSustainPedal(true);
        else if (msg.isSustainPedalOff())
            engine_.handleMidiSustainPedal(false);
        else if (msg.isController() && msg.getControllerNumber() == 1)
            engine_.handleMidiModWheel(msg.getControllerValue());
        else if (msg.isController() && msg.getControllerNumber() == 5)
            engine_.handleMidiPortamentoTime(msg.getControllerValue());
        else if (msg.isController() && msg.getControllerNumber() == 11)
            engine_.handleMidiExpression(msg.getControllerValue());
        else if (msg.isController() && msg.getControllerNumber() == 65)
            engine_.handleMidiPortamentoOn(msg.getControllerValue() >= 64);
        else if (msg.isPitchWheel())
            engine_.handleMidiPitchBend(msg.getPitchWheelValue());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            engine_.handleMidiAllNotesOff();
    }

    if (samplePos < numSamples)
        engine_.processBlock(left + samplePos, right ? (right + samplePos) : nullptr, numSamples - samplePos);
}

int BrocaAudioProcessor::getNumPrograms()
{
    return static_cast<int>(BrocaAudio::getFactoryPresets().size());
}

const juce::String BrocaAudioProcessor::getProgramName(int index)
{
    const auto& presets = BrocaAudio::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void BrocaAudioProcessor::changeProgramName(int, const juce::String&) {}

void BrocaAudioProcessor::setCurrentProgram(int index)
{
    const auto& presets = BrocaAudio::getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentPresetIndex_ = index;
    const auto& pr = presets[static_cast<size_t>(index)];

    {
        const juce::SpinLock::ScopedLockType sl(modelLock_);
        usingCustomModel_ = false;
        engine_.setModel(pr.model);
        lastVoiceChoiceIndex_ = pr.model.archetypeIndex;
    }

    auto setParamVal = [this](const juce::String& id, float plainValue)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(plainValue));
    };

    setParamVal("voice_model", static_cast<float>(pr.model.archetypeIndex));
    setParamVal("drive_db", pr.driveDb);
    setParamVal("reactivity", pr.reactivity);
    setParamVal("source_morph", pr.sourceMorph);
    setParamVal("consonant_crisp", pr.consonantCrisp);
    setParamVal("formant_shift", pr.formantShift);
    setParamVal("stereo_width", pr.stereoWidth);
    for (int i = 0; i < 8; ++i)
        setParamVal("latent_" + juce::String(i), pr.latents[static_cast<size_t>(i)]);
    setParamVal("freeze_hold", 0.0f);
    setParamVal("eco_mode", pr.ecoMode ? 1.0f : 0.0f);
    setParamVal("soft_bypass", 0.0f);
    setParamVal("dry_wet", pr.dryWetMix);
    setParamVal("master_trim", pr.masterTrimDb); // Always 0.0 dB unity!

    syncEngineFromParameters();
}

bool BrocaAudioProcessor::loadBrocaProfileFromFile(const juce::File& file)
{
    if (!file.existsAsFile())
        return false;

    const std::string json = file.loadFileAsString().toStdString();
    BrocaDSP::BrocaModel loaded;
    if (!loaded.loadFromJsonString(json))
        return false;

    if (loaded.internalCalibrationScalar <= 0.05f)
        loaded.internalCalibrationScalar = 1.52f;

    const juce::SpinLock::ScopedLockType sl(modelLock_);
    customModel_ = loaded;
    usingCustomModel_ = true;
    engine_.setModel(customModel_);
    return true;
}

bool BrocaAudioProcessor::saveBrocaProfileToFile(const juce::File& file) const
{
    BrocaDSP::BrocaModel current;
    {
        const juce::SpinLock::ScopedLockType sl(modelLock_);
        current = engine_.getModel();
    }
    return file.replaceWithText(current.toJsonString());
}

juce::String BrocaAudioProcessor::getActiveModelName() const
{
    const juce::SpinLock::ScopedLockType sl(modelLock_);
    return engine_.getModel().name;
}

BrocaAudioProcessor::StateSlot BrocaAudioProcessor::captureCurrentSlot()
{
    StateSlot s;
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        s.xmlString = xml->toString();
    const juce::SpinLock::ScopedLockType sl(modelLock_);
    s.usingCustom = usingCustomModel_;
    s.customModelJson = usingCustomModel_ ? customModel_.toJsonString() : juce::String();
    s.presetIdx = currentPresetIndex_;
    return s;
}

void BrocaAudioProcessor::applySlot(const StateSlot& slot)
{
    if (slot.xmlString.isNotEmpty())
    {
        if (auto xml = juce::XmlDocument::parse(slot.xmlString))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
    }

    currentPresetIndex_ = slot.presetIdx;
    {
        const juce::SpinLock::ScopedLockType sl(modelLock_);
        usingCustomModel_ = slot.usingCustom;
        if (usingCustomModel_ && slot.customModelJson.isNotEmpty())
        {
            customModel_.loadFromJsonString(slot.customModelJson.toStdString());
            engine_.setModel(customModel_);
        }
        else
        {
            lastVoiceChoiceIndex_ = -1; // Force factory voice refresh
        }
    }
    syncEngineFromParameters();
}

void BrocaAudioProcessor::switchABSlot(bool selectB)
{
    if (selectB == activeSlotB_)
        return;

    if (activeSlotB_)
        slotB_ = captureCurrentSlot();
    else
        slotA_ = captureCurrentSlot();

    activeSlotB_ = selectB;
    applySlot(activeSlotB_ ? slotB_ : slotA_);
}

void BrocaAudioProcessor::copyActiveToOtherSlot()
{
    if (activeSlotB_)
        slotA_ = captureCurrentSlot();
    else
        slotB_ = captureCurrentSlot();
}

void BrocaAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (!xml)
        return;

    xml->setAttribute("presetIndex", currentPresetIndex_);
    xml->setAttribute("usingCustomModel", usingCustomModel_);
    if (usingCustomModel_)
    {
        const juce::SpinLock::ScopedLockType sl(modelLock_);
        xml->setAttribute("customModelJson", juce::String(customModel_.toJsonString()));
    }
    copyXmlToBinary(*xml, destData);
}

void BrocaAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (!xmlState || !xmlState->hasTagName(apvts.state.getType()))
        return;

    currentPresetIndex_ = xmlState->getIntAttribute("presetIndex", 0);
    const bool custom = xmlState->getBoolAttribute("usingCustomModel", false);
    const juce::String customJson = xmlState->getStringAttribute("customModelJson");

    apvts.replaceState(juce::ValueTree::fromXml(*xmlState));

    {
        const juce::SpinLock::ScopedLockType sl(modelLock_);
        usingCustomModel_ = false;
        if (custom && customJson.isNotEmpty())
        {
            if (customModel_.loadFromJsonString(customJson.toStdString()))
            {
                usingCustomModel_ = true;
                engine_.setModel(customModel_);
            }
        }
        if (!usingCustomModel_)
            lastVoiceChoiceIndex_ = -1;
    }

    syncEngineFromParameters();
}

juce::AudioProcessorEditor* BrocaAudioProcessor::createEditor()
{
    return new BrocaAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BrocaAudioProcessor();
}
