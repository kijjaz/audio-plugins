#include "PluginProcessor.h"
#include "PluginEditor.h"

FluxHarpAudioProcessor::FluxHarpAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "Parameters", createParameterLayout())
{
    loadPreset(0);
}

FluxHarpAudioProcessor::~FluxHarpAudioProcessor() = default;

const juce::String FluxHarpAudioProcessor::getName() const { return "FluxHarp"; }
bool FluxHarpAudioProcessor::acceptsMidi() const { return true; }
bool FluxHarpAudioProcessor::producesMidi() const { return false; }
bool FluxHarpAudioProcessor::isMidiEffect() const { return false; }
double FluxHarpAudioProcessor::getTailLengthSeconds() const { return 2.5; }

int FluxHarpAudioProcessor::getNumPrograms()
{
    return static_cast<int>(FluxHarpAudio::getFactoryPresets().size());
}

int FluxHarpAudioProcessor::getCurrentProgram() { return currentProgram_; }

void FluxHarpAudioProcessor::setCurrentProgram(int index)
{
    loadPreset(index);
}

const juce::String FluxHarpAudioProcessor::getProgramName(int index)
{
    const auto& presets = FluxHarpAudio::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void FluxHarpAudioProcessor::changeProgramName(int, const juce::String&) {}

void FluxHarpAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    engine_.setSampleRate(sampleRate);
    updateEngineParameters();
}

void FluxHarpAudioProcessor::releaseResources()
{
    engine_.reset();
}

bool FluxHarpAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

juce::AudioProcessorValueTreeState::ParameterLayout FluxHarpAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    juce::StringArray modelChoices{
        "Iron Fork (Inductive Tine)",
        "Bell Dyno (FET Tine)",
        "Amber Reed (200A Comb)",
        "Velvet Reed (140B Tube)",
        "Dual Flux (Fork + Comb)"
    };
    params.push_back(std::make_unique<juce::AudioParameterChoice>("model", "Transducer Model", modelChoices, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "pickupDistance", "Pickup Gap (Bark)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "pickupSymmetry", "Pole Voicing Offset",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.38f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "coilInductance", "HF Damping (Warmth)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.66f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "keyWoodLevel", "Pine Key & Harp Thud",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.62f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "hammerHardness", "Hammer Durometer",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.36f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "unevenness", "88-Key Unevenness",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.48f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "tonebarSustain", "Tonebar Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.62f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "bloomThreshold", "Body Emergence (Bloom)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.52f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "damperNoise", "Sympathetic Harp & Damper",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.58f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "preampDrive", "Preamp Saturation",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.12f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "bassBoost", "Bass Boost (115Hz)",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.22f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "bellTreble", "Bell Presence (2.8kHz)",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), -0.12f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "vibRate", "Vibrato Speed (Hz)",
        juce::NormalisableRange<float>(0.2f, 14.0f, 0.01f, 0.5f), 3.8f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "vibDepth", "Vibrato Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.22f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "vibStereo", "Lamp Stereo Pan",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.90f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "roomMix", "Studio Spring / Room",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.18f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "masterTrim", "Master Trim (dB)",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

void FluxHarpAudioProcessor::updateEngineParameters()
{
    engine_.setTransducerModel(static_cast<int>(*apvts_.getRawParameterValue("model")));
    engine_.setPickupDistance(*apvts_.getRawParameterValue("pickupDistance"));
    engine_.setPickupSymmetry(*apvts_.getRawParameterValue("pickupSymmetry"));
    engine_.setCoilInductance(*apvts_.getRawParameterValue("coilInductance"));
    engine_.setKeyWoodLevel(*apvts_.getRawParameterValue("keyWoodLevel"));
    engine_.setHammerHardness(*apvts_.getRawParameterValue("hammerHardness"));
    engine_.setUnevenness(*apvts_.getRawParameterValue("unevenness"));
    engine_.setTonebarSustain(*apvts_.getRawParameterValue("tonebarSustain"));
    engine_.setBloomThreshold(*apvts_.getRawParameterValue("bloomThreshold"));
    engine_.setDamperNoiseLevel(*apvts_.getRawParameterValue("damperNoise"));

    engine_.setPreampDrive(*apvts_.getRawParameterValue("preampDrive"));
    engine_.setToneControls(*apvts_.getRawParameterValue("bassBoost"),
                            *apvts_.getRawParameterValue("bellTreble"));

    engine_.setVibrato(*apvts_.getRawParameterValue("vibRate"),
                       *apvts_.getRawParameterValue("vibDepth"),
                       *apvts_.getRawParameterValue("vibStereo"));

    engine_.setRoomMix(*apvts_.getRawParameterValue("roomMix"));
    engine_.setMasterTrimDb(*apvts_.getRawParameterValue("masterTrim"));
}

void FluxHarpAudioProcessor::loadPreset(int index)
{
    const auto& presets = FluxHarpAudio::getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentProgram_ = index;
    const auto& p = presets[static_cast<size_t>(index)];

    auto setParam = [this](const char* id, float val) {
        if (auto* param = apvts_.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(val));
    };

    setParam("model",          static_cast<float>(p.model));
    setParam("pickupDistance", p.pickupDistance);
    setParam("pickupSymmetry", p.pickupSymmetry);
    setParam("coilInductance", p.coilInductance);
    setParam("keyWoodLevel",   p.keyWoodLevel);
    setParam("hammerHardness", p.hammerHardness);
    setParam("unevenness",     p.unevenness);
    setParam("tonebarSustain", p.tonebarSustain);
    setParam("bloomThreshold", p.bloomThreshold);
    setParam("damperNoise",    p.damperNoiseLevel);
    setParam("preampDrive",    p.preampDrive);
    setParam("bassBoost",      p.bassBoost);
    setParam("bellTreble",     p.bellTreble);
    setParam("vibRate",        p.vibRateHz);
    setParam("vibDepth",       p.vibDepth);
    setParam("vibStereo",      p.vibStereo);
    setParam("roomMix",        p.roomMix);
    setParam("masterTrim",     p.masterTrimDb);

    updateEngineParameters();
}

void FluxHarpAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    updateEngineParameters();

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            engine_.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        }
        else if (msg.isNoteOff())
        {
            engine_.noteOff(msg.getNoteNumber());
        }
        else if (msg.isSustainPedalOn())
        {
            engine_.setSustainPedal(true);
        }
        else if (msg.isSustainPedalOff())
        {
            engine_.setSustainPedal(false);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            engine_.allNotesOff();
        }
    }

    int numSamples = buffer.getNumSamples();
    int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    buffer.clear();

    if (numChannels >= 2)
    {
        engine_.processBlock(buffer.getWritePointer(0), buffer.getWritePointer(1), numSamples);
    }
    else
    {
        std::vector<float> tempR(static_cast<size_t>(numSamples), 0.0f);
        engine_.processBlock(buffer.getWritePointer(0), tempR.data(), numSamples);
    }
}

bool FluxHarpAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* FluxHarpAudioProcessor::createEditor()
{
    return new FluxHarpAudioProcessorEditor(*this);
}

void FluxHarpAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void FluxHarpAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts_.state.getType()))
        apvts_.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FluxHarpAudioProcessor();
}

