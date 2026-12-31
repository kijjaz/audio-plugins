#include "PluginProcessor.h"
#include "PluginEditor.h"

KindnesAudioProcessor::KindnesAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Main Out", juce::AudioChannelSet::stereo(), true)
          .withOutput("Pulse 1", juce::AudioChannelSet::stereo(), false)
          .withOutput("Pulse 2", juce::AudioChannelSet::stereo(), false)
          .withOutput("Triangle", juce::AudioChannelSet::stereo(), false)
          .withOutput("Noise", juce::AudioChannelSet::stereo(), false)
          .withOutput("DPCM", juce::AudioChannelSet::stereo(), false)),
      apvts_(*this, nullptr, "Parameters", createParameterLayout())
{
    loadPreset(0);
}

KindnesAudioProcessor::~KindnesAudioProcessor() = default;

const juce::String KindnesAudioProcessor::getName() const { return "Kindnes"; }
bool KindnesAudioProcessor::acceptsMidi() const { return true; }
bool KindnesAudioProcessor::producesMidi() const { return false; }
bool KindnesAudioProcessor::isMidiEffect() const { return false; }
double KindnesAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int KindnesAudioProcessor::getNumPrograms()
{
    return static_cast<int>(KindnesAudio::getFactoryPresets().size());
}

int KindnesAudioProcessor::getCurrentProgram() { return currentProgram_; }

void KindnesAudioProcessor::setCurrentProgram(int index)
{
    loadPreset(index);
}

const juce::String KindnesAudioProcessor::getProgramName(int index)
{
    const auto& presets = KindnesAudio::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void KindnesAudioProcessor::changeProgramName(int, const juce::String&) {}

void KindnesAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    engine_.setSampleRate(sampleRate);
    engine_.reset();
}

void KindnesAudioProcessor::releaseResources()
{
    engine_.reset();
}

bool KindnesAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    for (int b = 1; b < layouts.outputBuses.size(); ++b)
    {
        const auto& auxSet = layouts.outputBuses.getReference(b);
        if (!auxSet.isDisabled()
         && auxSet != juce::AudioChannelSet::mono()
         && auxSet != juce::AudioChannelSet::stereo())
            return false;
    }

    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::disabled()
     && layouts.getMainInputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void KindnesAudioProcessor::updateEngineParameters()
{
    auto playMode = static_cast<int>(*apvts_.getRawParameterValue("playMode"));
    engine_.setPlayMode(static_cast<KindnesDSP::KindnesEngine::PlayMode>(playMode));

    const bool nesMode = *apvts_.getRawParameterValue("nesMode") > 0.5f;
    const bool isPal   = static_cast<int>(*apvts_.getRawParameterValue("nesRegion")) == 1;
    engine_.setNesRegionPAL(isPal);
    engine_.setNesHardwareMode(nesMode);

    const bool hwEnv   = *apvts_.getRawParameterValue("hwEnvMode") > 0.5f;
    const int hwPeriod = static_cast<int>(*apvts_.getRawParameterValue("hwEnvPeriod"));
    engine_.setHardwareEnvelopeMode(hwEnv, hwPeriod, false);

    const int p1SwShift = static_cast<int>(*apvts_.getRawParameterValue("p1SweepShift"));
    const bool p1SwNeg  = *apvts_.getRawParameterValue("p1SweepNeg") > 0.5f;
    engine_.setPulse1Sweep(p1SwShift > 0, 2, p1SwShift, p1SwNeg);

    const int p2SwShift = static_cast<int>(*apvts_.getRawParameterValue("p2SweepShift"));
    const bool p2SwNeg  = *apvts_.getRawParameterValue("p2SweepNeg") > 0.5f;
    engine_.setPulse2Sweep(p2SwShift > 0, 2, p2SwShift, p2SwNeg);

    engine_.setTriangleKickAttack(*apvts_.getRawParameterValue("triKickAttack"));

    engine_.setAuthenticDAC(*apvts_.getRawParameterValue("authenticDac") > 0.5f);
    engine_.setAnalogFilterEnabled(*apvts_.getRawParameterValue("analogFilter") > 0.5f);
    engine_.setFilterTone(*apvts_.getRawParameterValue("filterTone"));

    // Resonant Filter
    int fMode = static_cast<int>(*apvts_.getRawParameterValue("filterMode"));
    float fCutoff = *apvts_.getRawParameterValue("cutoff");
    float fReso = *apvts_.getRawParameterValue("resonance");
    engine_.setSvFilterParameters(fMode, fCutoff, fReso);

    // ADSR Envelope
    bool useAdsr = *apvts_.getRawParameterValue("useAdsr") > 0.5f;
    float att = *apvts_.getRawParameterValue("attack");
    float dec = *apvts_.getRawParameterValue("decay");
    float sus = *apvts_.getRawParameterValue("sustain");
    float rel = *apvts_.getRawParameterValue("release");
    engine_.setAdsrParameters(useAdsr, att, dec, sus, rel);

    // Modulation & Glide
    float lfoRate = *apvts_.getRawParameterValue("lfoRate");
    float vibrato = *apvts_.getRawParameterValue("vibrato");
    float pwmDepth = *apvts_.getRawParameterValue("lfoPwm");
    engine_.setLfo1(lfoRate, vibrato, pwmDepth);
    engine_.setGlideTime(*apvts_.getRawParameterValue("glide"));

    // Channels
    engine_.setPulse1Duty(static_cast<int>(*apvts_.getRawParameterValue("pulse1Duty")));
    engine_.setPulse2Duty(static_cast<int>(*apvts_.getRawParameterValue("pulse2Duty")));
    engine_.setPulseContinuousPWM(*apvts_.getRawParameterValue("continuousPWM"));

    engine_.setPulse1Volume(static_cast<int>(*apvts_.getRawParameterValue("pulse1Vol")));
    engine_.setPulse2Volume(static_cast<int>(*apvts_.getRawParameterValue("pulse2Vol")));
    engine_.setTriangleVolume(static_cast<int>(*apvts_.getRawParameterValue("triVol")));
    engine_.setNoiseVolume(static_cast<int>(*apvts_.getRawParameterValue("noiseVol")));

    engine_.setNoiseMode(static_cast<int>(*apvts_.getRawParameterValue("noiseMode")));
    engine_.setNoisePeriod(static_cast<int>(*apvts_.getRawParameterValue("noisePeriod")));

    // DPCM Sampler
    int dpSample = static_cast<int>(*apvts_.getRawParameterValue("dpcmSample"));
    bool dpChrom = *apvts_.getRawParameterValue("dpcmChromatic") > 0.5f;
    int dpStep = static_cast<int>(*apvts_.getRawParameterValue("dpcmDeltaStep"));
    int dpRate = static_cast<int>(*apvts_.getRawParameterValue("dpcmRate"));
    bool dpLoop = *apvts_.getRawParameterValue("dpcmLoop") > 0.5f;
    int dpVol = static_cast<int>(*apvts_.getRawParameterValue("dpcmVol"));
    engine_.setDPCMParameters(dpSample, dpChrom, dpStep, dpRate, dpLoop, false, dpVol);

    // Arpeggiator
    bool arpEn = *apvts_.getRawParameterValue("arpEnabled") > 0.5f;
    engine_.setArpEnabled(arpEn);
    auto arpRate = static_cast<int>(*apvts_.getRawParameterValue("arpRate"));
    double currentBpm = 120.0;
    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (pos->getBpm())
                currentBpm = *pos->getBpm();
        }
    }
    engine_.setArpRateMode(static_cast<KindnesDSP::ArpeggiatorMacro::RateMode>(arpRate), currentBpm);

    auto arpPattern = static_cast<int>(*apvts_.getRawParameterValue("arpPattern"));
    switch (arpPattern)
    {
        case 0: // Major
            engine_.setArpPattern(0, { 0, 4, 7, 12 }, { 2, 1, 0, 1 }, { 15, 14, 15, 13 });
            break;
        case 1: // Minor
            engine_.setArpPattern(1, { 0, 3, 7, 12 }, { 1, 2, 0, 2 }, { 15, 14, 15, 13 });
            break;
        case 2: // Octaves
            engine_.setArpPattern(2, { 0, 12, 24, 12 }, { 2, 2, 1, 1 }, { 15, 15, 14, 14 });
            break;
        case 3: // Sus4
            engine_.setArpPattern(3, { 0, 5, 7, 12 }, { 2, 1, 2, 0 }, { 15, 14, 15, 13 });
            break;
        case 4: // Fifth
            engine_.setArpPattern(4, { 0, 7, 12, 7 }, { 2, 0, 2, 0 }, { 15, 13, 15, 13 });
            break;
        case 5: // Chugg
            engine_.setArpPattern(5, { 0, 12, 0, 12, 3, 12, 7, 12 },
                                  { 2, 0, 2, 0, 1, 0, 2, 0 },
                                  { 15, 12, 15, 12, 15, 12, 15, 12 });
            break;
        case 6: // Custom
        default:
        {
            auto steps = KindnesDSP::parseArpPattern(customArpPattern_.toStdString());
            engine_.setArpPattern(6, steps);
            break;
        }
    }

    // VRC6
    engine_.setVRC6Enabled(*apvts_.getRawParameterValue("vrc6Enabled") > 0.5f);
    engine_.setVRC6SawVolume(static_cast<int>(*apvts_.getRawParameterValue("vrc6SawVol")));

    // Unison & Stereo
    engine_.setUnisonDetune(*apvts_.getRawParameterValue("unisonDetune"));
    engine_.setStereoSpread(*apvts_.getRawParameterValue("stereoSpread"));

    // Embellishments
    float scoopSemi = *apvts_.getRawParameterValue("scoopSemi");
    float scoopTime = *apvts_.getRawParameterValue("scoopTime");
    engine_.setScoopParameters(scoopSemi, scoopTime);

    float vibDelay = *apvts_.getRawParameterValue("delayedVibDelay");
    float vibDepth = *apvts_.getRawParameterValue("delayedVibDepth");
    engine_.setDelayedVibrato(vibDelay, 200.0f, vibDepth, 5.5f);

    bool dutyMorph = *apvts_.getRawParameterValue("dutyMorph") > 0.5f;
    engine_.setDutyMorph(dutyMorph, 0, 2, 3);

    bool pseudoEcho = *apvts_.getRawParameterValue("pseudoEcho") > 0.5f;
    int echoDelay = static_cast<int>(*apvts_.getRawParameterValue("pseudoEchoDelay"));
    float echoVol = *apvts_.getRawParameterValue("pseudoEchoVol");
    engine_.setPseudoEcho(pseudoEcho, echoDelay, echoVol, 0);

    // Dual NES LFOs (Square LFO & Triangle LFO)
    engine_.setSquareLfoParameters(
        static_cast<int>(*apvts_.getRawParameterValue("sqLfoWave")),
        static_cast<int>(*apvts_.getRawParameterValue("sqLfoSync")),
        *apvts_.getRawParameterValue("sqLfoRate"),
        *apvts_.getRawParameterValue("sqLfoPitch"),
        *apvts_.getRawParameterValue("sqLfoDuty"),
        *apvts_.getRawParameterValue("sqLfoDelay"),
        static_cast<int>(*apvts_.getRawParameterValue("sqLfoTarget")),
        currentBpm);

    engine_.setTriangleLfoParameters(
        static_cast<int>(*apvts_.getRawParameterValue("triLfoWave")),
        static_cast<int>(*apvts_.getRawParameterValue("triLfoSync")),
        *apvts_.getRawParameterValue("triLfoRate"),
        *apvts_.getRawParameterValue("triLfoPitch"),
        *apvts_.getRawParameterValue("triLfoDelay"),
        currentBpm);

    // 2-Oscillator Artificial Echo (Pulse 1 -> Pulse 2)
    engine_.setTwoOscEchoParameters(
        pseudoEcho,
        static_cast<int>(*apvts_.getRawParameterValue("echoSyncMode")),
        static_cast<int>(*apvts_.getRawParameterValue("echoNoteDiv")),
        *apvts_.getRawParameterValue("echoTimeMs"),
        currentBpm,
        echoVol,
        static_cast<int>(*apvts_.getRawParameterValue("echoRepeats")),
        static_cast<int>(*apvts_.getRawParameterValue("echoDuty")),
        static_cast<int>(*apvts_.getRawParameterValue("echoPitchSemi")),
        *apvts_.getRawParameterValue("echoDetune"));

    // 1-Bit DPCM Expansions
    bool drumPads = *apvts_.getRawParameterValue("dpcmDrumPads") > 0.5f;
    engine_.setDpcmDrumPadMode(drumPads);
    float velToSlew = *apvts_.getRawParameterValue("dpcmVelToSlew");
    engine_.setDpcmVelToSlew(velToSlew);
    bool throughDpcm = *apvts_.getRawParameterValue("throughDpcm") > 0.5f;
    engine_.setThroughDPCMEnabled(throughDpcm);

    // FDS 2C33 Wavetable & FM
    bool fdsEn = *apvts_.getRawParameterValue("fdsEnabled") > 0.5f;
    engine_.setFDSEnabled(fdsEn);
    int fdsWave = static_cast<int>(*apvts_.getRawParameterValue("fdsWave"));
    engine_.setFDSPresetWave(fdsWave);
    int fdsVol = static_cast<int>(*apvts_.getRawParameterValue("fdsVol"));
    engine_.setFDSVolume(fdsVol);
    float fdsSpeed = *apvts_.getRawParameterValue("fdsModSpeed");
    float fdsDepth = *apvts_.getRawParameterValue("fdsModDepth");
    engine_.setFDSModulation(fdsSpeed, fdsDepth);
    int fdsModTable = static_cast<int>(*apvts_.getRawParameterValue("fdsModWave"));
    engine_.setFDSPresetMod(fdsModTable);
    bool fdsStepped = *apvts_.getRawParameterValue("fdsSteppedDac") > 0.5f;
    engine_.setFDSSteppedDAC(fdsStepped);

    // Advanced Algorithmic Drum Designer
    KindnesDSP::KindnesEngine::CustomDrumParams cDrum;
    cDrum.designMode = static_cast<int>(*apvts_.getRawParameterValue("drumDesignMode"));
    cDrum.templateId = static_cast<int>(*apvts_.getRawParameterValue("drumTemplate"));
    cDrum.midiMode = static_cast<int>(*apvts_.getRawParameterValue("drumMidiMode"));
    cDrum.macroPunch = *apvts_.getRawParameterValue("drumMacroPunch");
    cDrum.macroBody = *apvts_.getRawParameterValue("drumMacroBody");
    cDrum.macroSnappy = *apvts_.getRawParameterValue("drumMacroSnappy");
    cDrum.macroGrit = *apvts_.getRawParameterValue("drumMacroGrit");

    cDrum.pitchCurve = static_cast<int>(*apvts_.getRawParameterValue("drumPitchCurve"));
    cDrum.pitchTimeMs = *apvts_.getRawParameterValue("drumPitchTimeMs");
    cDrum.fmRateHz = *apvts_.getRawParameterValue("drumFmRateHz");
    cDrum.fmDepthHz = *apvts_.getRawParameterValue("drumFmDepthHz");

    cDrum.bodyStartPitchHz = *apvts_.getRawParameterValue("drumBodyStartPitch");
    cDrum.bodyEndPitchHz = *apvts_.getRawParameterValue("drumBodyEndPitch");
    cDrum.bodyDecayMs = *apvts_.getRawParameterValue("drumBodyDecayMs");
    cDrum.bodyWaveform = static_cast<int>(*apvts_.getRawParameterValue("drumBodyWave"));
    cDrum.bodyLevel = *apvts_.getRawParameterValue("drumBodyLevel");

    cDrum.clickType = static_cast<int>(*apvts_.getRawParameterValue("drumClickType"));
    cDrum.clickLevel = *apvts_.getRawParameterValue("drumClickLevel");

    cDrum.noiseMode = static_cast<int>(*apvts_.getRawParameterValue("drumNoiseMode"));
    cDrum.noisePeriod = static_cast<int>(*apvts_.getRawParameterValue("drumNoisePeriod"));
    cDrum.noiseDecayMs = *apvts_.getRawParameterValue("drumNoiseDecayMs");
    cDrum.noisePattern = static_cast<int>(*apvts_.getRawParameterValue("drumNoisePattern"));
    cDrum.noiseLevel = *apvts_.getRawParameterValue("drumNoiseLevel");

    cDrum.dpcmDeltaStep = static_cast<int>(*apvts_.getRawParameterValue("drumDpcmDelta"));
    cDrum.dpcmRateIndex = static_cast<int>(*apvts_.getRawParameterValue("drumDpcmRate"));
    cDrum.dpcmGrit = *apvts_.getRawParameterValue("drumDpcmGrit");
    cDrum.dpcmBlend = *apvts_.getRawParameterValue("drumDpcmBlend");
    cDrum.dpcmSampleVoice = static_cast<int>(*apvts_.getRawParameterValue("drumDpcmVoice"));
    engine_.setCustomDrumParams(cDrum);
}

void KindnesAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    updateEngineParameters();

    auto mainOutBus = getBusBuffer(buffer, false, 0);
    if (mainOutBus.getNumChannels() == 0 || numSamples <= 0)
        return;

    KindnesDSP::KindnesEngine::MultiOutBuffers baseOuts;
    baseOuts.mainL = mainOutBus.getWritePointer(0);
    baseOuts.mainR = (mainOutBus.getNumChannels() > 1) ? mainOutBus.getWritePointer(1) : baseOuts.mainL;

    bool anyAuxConnected = false;
    const int numOutBuses = getBusCount(false);
    for (int v = 0; v < KindnesDSP::KindnesEngine::kNumNesVoices && (v + 1) < numOutBuses; ++v)
    {
        auto* bus = getBus(false, v + 1);
        if (bus != nullptr && bus->isEnabled())
        {
            auto auxBuf = getBusBuffer(buffer, false, v + 1);
            if (auxBuf.getNumChannels() > 0)
            {
                auxBuf.clear();
                const size_t u = static_cast<size_t>(v);
                baseOuts.auxConnected[u] = true;
                baseOuts.auxL[u] = auxBuf.getWritePointer(0);
                baseOuts.auxR[u] = (auxBuf.getNumChannels() > 1) ? auxBuf.getWritePointer(1) : baseOuts.auxL[u];
                anyAuxConnected = true;
            }
        }
    }

    const float* inL = nullptr;
    const float* inR = nullptr;
    if (getBusCount(true) > 0 && getBus(true, 0) != nullptr && getBus(true, 0)->isEnabled())
    {
        auto inBus = getBusBuffer(buffer, true, 0);
        if (inBus.getNumChannels() > 0)
        {
            inL = inBus.getReadPointer(0);
            inR = (inBus.getNumChannels() > 1) ? inBus.getReadPointer(1) : inL;
        }
    }

    auto makeSubOuts = [&](int offset) noexcept
    {
        auto sub = baseOuts;
        sub.mainL += offset;
        sub.mainR += offset;
        for (size_t u = 0; u < KindnesDSP::KindnesEngine::kNumNesVoices; ++u)
        {
            if (sub.auxConnected[u])
            {
                sub.auxL[u] += offset;
                sub.auxR[u] += offset;
            }
        }
        return sub;
    };

    // Sample-accurate sub-block MIDI slicing across all 6 output buses & MIDI channels 1..16
    int timePos = 0;
    for (const auto metadata : midiMessages)
    {
        const int msgSample = std::clamp(metadata.samplePosition, 0, numSamples);
        const int samplesToProcess = msgSample - timePos;

        if (samplesToProcess > 0)
        {
            const float* subInL = (inL != nullptr) ? (inL + timePos) : nullptr;
            const float* subInR = (inR != nullptr) ? (inR + timePos) : nullptr;
            engine_.processBlockMultiOut(subInL, subInR, makeSubOuts(timePos), samplesToProcess);
            timePos = msgSample;
        }

        const auto msg = metadata.getMessage();
        const int midiCh = msg.getChannel(); // 1..16
        if (msg.isNoteOn())
        {
            engine_.noteOn(midiCh, msg.getNoteNumber(), msg.getFloatVelocity());
        }
        else if (msg.isNoteOff())
        {
            engine_.noteOff(midiCh, msg.getNoteNumber());
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            engine_.allNotesOff();
        }
        else if (msg.isPitchWheel())
        {
            float semitones = (static_cast<float>(msg.getPitchWheelValue() - 8192) / 8192.0f) * 2.0f;
            engine_.setPitchBend(midiCh, semitones);
        }
        else if (msg.isController())
        {
            if (msg.getControllerNumber() == 64) // Sustain pedal
            {
                engine_.setSustainPedal(midiCh, msg.getControllerValue() >= 64);
            }
            else if (msg.getControllerNumber() == 120 || msg.getControllerNumber() == 123)
            {
                engine_.allNotesOff();
            }
        }
    }

    if (timePos < numSamples)
    {
        const int remaining = numSamples - timePos;
        const float* subInL = (inL != nullptr) ? (inL + timePos) : nullptr;
        const float* subInR = (inR != nullptr) ? (inR + timePos) : nullptr;
        engine_.processBlockMultiOut(subInL, subInR, makeSubOuts(timePos), remaining);
    }

    // Master Trim (default 0.0 dB) applied across Main Out and any enabled Aux Stems
    float trimDb = *apvts_.getRawParameterValue("masterTrim");
    float trimLinear = juce::Decibels::decibelsToGain(trimDb);

    if (std::abs(trimLinear - 1.0f) > 0.001f)
    {
        buffer.applyGain(trimLinear);
    }

    if (auto* editor = dynamic_cast<KindnesAudioProcessorEditor*>(getActiveEditor()))
    {
        if (!anyAuxConnected)
        {
            editor->pushScopeSamples(baseOuts.mainL, numSamples);
        }
        else
        {
            // Sum Main + active Aux stems for CRT oscilloscope display so visual feedback stays alive in Multi-Out
            std::array<float, 256> scopeChunk{};
            int pos = 0;
            while (pos < numSamples)
            {
                const int chunk = std::min(256, numSamples - pos);
                for (int k = 0; k < chunk; ++k)
                {
                    float s = baseOuts.mainL[pos + k];
                    for (size_t u = 0; u < KindnesDSP::KindnesEngine::kNumNesVoices; ++u)
                        if (baseOuts.auxConnected[u] && baseOuts.auxL[u] != nullptr)
                            s += baseOuts.auxL[u][pos + k];
                    scopeChunk[static_cast<size_t>(k)] = s;
                }
                editor->pushScopeSamples(scopeChunk.data(), chunk);
                pos += chunk;
            }
        }
    }
}

void KindnesAudioProcessor::loadPreset(int index)
{
    const auto& presets = KindnesAudio::getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentProgram_ = index;
    const auto& p = presets[static_cast<size_t>(index)];

    auto setParam = [this](const juce::String& paramId, float value) {
        if (auto* param = apvts_.getParameter(paramId))
        {
            float norm = param->convertTo0to1(value);
            param->setValueNotifyingHost(norm);
        }
    };

    setParam("playMode", static_cast<float>(p.playMode));
    setParam("authenticDac", p.authenticDAC ? 1.0f : 0.0f);
    setParam("analogFilter", p.analogFilter ? 1.0f : 0.0f);
    setParam("filterTone", p.filterTone);

    setParam("filterMode", static_cast<float>(p.filterMode));
    setParam("cutoff", p.cutoffHz);
    setParam("resonance", p.resonance);

    setParam("useAdsr", p.useAdsr ? 1.0f : 0.0f);
    setParam("attack", p.attackMs);
    setParam("decay", p.decayMs);
    setParam("sustain", p.sustainLevel);
    setParam("release", p.releaseMs);

    setParam("lfoRate", p.lfoRateHz);
    setParam("vibrato", p.vibratoCents);
    setParam("lfoPwm", p.lfoPwmDepth);
    setParam("glide", p.glideMs);

    setParam("pulse1Duty", static_cast<float>(p.pulse1Duty));
    setParam("pulse2Duty", static_cast<float>(p.pulse2Duty));
    setParam("continuousPWM", p.continuousPWM);

    setParam("pulse1Vol", static_cast<float>(p.pulse1Vol));
    setParam("pulse2Vol", static_cast<float>(p.pulse2Vol));
    setParam("triVol", static_cast<float>(p.triVol));
    setParam("noiseVol", static_cast<float>(p.noiseVol));
    setParam("noiseMode", static_cast<float>(p.noiseMode));
    setParam("noisePeriod", static_cast<float>(p.noisePeriod));

    setParam("dpcmSample", static_cast<float>(p.dpcmSample));
    setParam("dpcmChromatic", p.dpcmChromatic ? 1.0f : 0.0f);
    setParam("dpcmDeltaStep", static_cast<float>(p.dpcmDeltaStep));
    setParam("dpcmRate", static_cast<float>(p.dpcmRateIndex));
    setParam("dpcmVol", static_cast<float>(p.dpcmVol));
    setParam("dpcmDrumPads", p.dpcmDrumPads ? 1.0f : 0.0f);
    setParam("dpcmVelToSlew", p.dpcmVelToSlew);
    setParam("throughDpcm", p.throughDpcm ? 1.0f : 0.0f);

    setParam("arpEnabled", p.arpEnabled ? 1.0f : 0.0f);
    setParam("arpRate", static_cast<float>(p.arpRateMode));
    setParam("arpPattern", static_cast<float>(p.arpPattern));
    customArpPattern_ = juce::String(KindnesDSP::formatArpPattern(p.arpSteps));

    setParam("vrc6Enabled", p.vrc6Enabled ? 1.0f : 0.0f);
    setParam("vrc6SawVol", static_cast<float>(p.vrc6SawVol));

    setParam("fdsEnabled", p.fdsEnabled ? 1.0f : 0.0f);
    setParam("fdsWave", static_cast<float>(p.fdsWave));
    setParam("fdsVol", static_cast<float>(p.fdsVol));
    setParam("fdsModSpeed", p.fdsModSpeed);
    setParam("fdsModDepth", p.fdsModDepth);
    setParam("fdsModWave", static_cast<float>(p.fdsModWave));
    setParam("fdsSteppedDac", p.fdsSteppedDac ? 1.0f : 0.0f);

    setParam("scoopSemi", p.scoopSemi);
    setParam("scoopTime", p.scoopTime);
    setParam("delayedVibDelay", p.delayedVibDelay);
    setParam("delayedVibDepth", p.delayedVibDepth);
    setParam("dutyMorph", p.dutyMorph ? 1.0f : 0.0f);
    setParam("pseudoEcho", p.pseudoEcho ? 1.0f : 0.0f);
    setParam("pseudoEchoDelay", static_cast<float>(p.pseudoEchoDelay));
    setParam("pseudoEchoVol", p.pseudoEchoVol);

    setParam("unisonDetune", p.unisonDetune);
    setParam("stereoSpread", p.stereoSpread);

    // v0.0.5 NES Hardware Mode, Dual NES LFOs, & 2-Oscillator Echo
    setParam("nesMode", p.nesMode ? 1.0f : 0.0f);
    setParam("nesRegion", static_cast<float>(p.nesRegion));
    setParam("hwEnvMode", p.hwEnvMode ? 1.0f : 0.0f);
    setParam("hwEnvPeriod", static_cast<float>(p.hwEnvPeriod));
    setParam("p1SweepShift", static_cast<float>(p.p1SweepShift));
    setParam("p1SweepNeg", p.p1SweepNeg ? 1.0f : 0.0f);
    setParam("p2SweepShift", static_cast<float>(p.p2SweepShift));
    setParam("p2SweepNeg", p.p2SweepNeg ? 1.0f : 0.0f);
    setParam("triKickAttack", p.triKickAttack);

    setParam("sqLfoWave", static_cast<float>(p.sqLfoWave));
    setParam("sqLfoSync", static_cast<float>(p.sqLfoSync));
    setParam("sqLfoRate", p.sqLfoRate);
    setParam("sqLfoPitch", p.sqLfoPitch);
    setParam("sqLfoDuty", p.sqLfoDuty);
    setParam("sqLfoDelay", p.sqLfoDelay);
    setParam("sqLfoTarget", static_cast<float>(p.sqLfoTarget));

    setParam("triLfoWave", static_cast<float>(p.triLfoWave));
    setParam("triLfoSync", static_cast<float>(p.triLfoSync));
    setParam("triLfoRate", p.triLfoRate);
    setParam("triLfoPitch", p.triLfoPitch);
    setParam("triLfoDelay", p.triLfoDelay);

    const float resolvedEchoMs = (p.echoTimeMs >= 10.0f)
        ? p.echoTimeMs
        : std::clamp(static_cast<float>(p.pseudoEchoDelay) * (1000.0f / 60.0988f), 10.0f, 1000.0f);
    setParam("echoSyncMode", static_cast<float>(p.echoSyncMode));
    setParam("echoNoteDiv", static_cast<float>(p.echoNoteDiv));
    setParam("echoTimeMs", resolvedEchoMs);
    setParam("echoRepeats", static_cast<float>(p.echoRepeats));
    setParam("echoDuty", static_cast<float>(p.echoDuty));
    setParam("echoPitchSemi", static_cast<float>(p.echoPitchSemi));
    setParam("echoDetune", p.echoDetune);

    // MANDATORY STANDARD: Master trim strictly 0.0 dB
    setParam("masterTrim", 0.0f);
    setParam("drumMidiMode", 0.0f);

    // Sync DSP engine immediately
    engine_.getDPCM().setDemoBeatEnabled(false);
    updateEngineParameters();
}

juce::AudioProcessorValueTreeState::ParameterLayout KindnesAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Modes & Switches
    params.push_back(std::make_unique<juce::AudioParameterChoice>("playMode", "Play Mode",
        juce::StringArray{ "Classic APU (Mono)", "Polyphonic", "Unison Stereo", "5-Voice NES (Ch 1-5)" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterBool>("authenticDac", "Authentic 2A03 DAC", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>("analogFilter", "Motherboard Filter", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("filterTone", "Filter Tone",
        juce::NormalisableRange<float>(0.0f, 1.0f), 0.5f));

    // Modern Resonant SVF
    params.push_back(std::make_unique<juce::AudioParameterChoice>("filterMode", "Filter Type",
        juce::StringArray{ "LowPass", "HighPass", "BandPass", "Notch", "Bypass" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("cutoff", "Cutoff Hz",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.35f), 18000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("resonance", "Resonance Q",
        juce::NormalisableRange<float>(0.1f, 8.0f, 0.01f), 0.707f));

    // ADSR Envelope
    params.push_back(std::make_unique<juce::AudioParameterBool>("useAdsr", "ADSR Envelope", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("attack", "Attack",
        juce::NormalisableRange<float>(0.5f, 1000.0f, 0.1f, 0.35f), 5.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("decay", "Decay",
        juce::NormalisableRange<float>(1.0f, 2000.0f, 1.0f, 0.35f), 150.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("sustain", "Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f), 0.8f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("release", "Release",
        juce::NormalisableRange<float>(1.0f, 3000.0f, 1.0f, 0.35f), 200.0f));

    // Modulation & Glide
    params.push_back(std::make_unique<juce::AudioParameterFloat>("lfoRate", "LFO Speed",
        juce::NormalisableRange<float>(0.1f, 20.0f, 0.1f, 0.5f), 5.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("vibrato", "Vibrato Depth",
        juce::NormalisableRange<float>(0.0f, 50.0f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("lfoPwm", "LFO PWM Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("glide", "Portamento Glide",
        juce::NormalisableRange<float>(0.0f, 250.0f), 0.0f));

    // Pulse 1 & 2
    params.push_back(std::make_unique<juce::AudioParameterChoice>("pulse1Duty", "Pulse 1 Duty",
        juce::StringArray{ "12.5%", "25.0%", "50.0%", "75.0%", "Continuous PWM" }, 2));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("pulse2Duty", "Pulse 2 Duty",
        juce::StringArray{ "12.5%", "25.0%", "50.0%", "75.0%", "Continuous PWM" }, 1));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("continuousPWM", "Continuous PWM",
        juce::NormalisableRange<float>(0.01f, 0.99f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterInt>("pulse1Vol", "Pulse 1 Vol", 0, 15, 15));
    params.push_back(std::make_unique<juce::AudioParameterInt>("pulse2Vol", "Pulse 2 Vol", 0, 15, 12));
    params.push_back(std::make_unique<juce::AudioParameterInt>("triVol", "Triangle Vol", 0, 15, 15));
    params.push_back(std::make_unique<juce::AudioParameterInt>("noiseVol", "Noise Vol", 0, 15, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>("noiseMode", "Noise Mode",
        juce::StringArray{ "White (Mode 0)", "Metallic (Mode 1)" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>("noisePeriod", "Noise Period", 0, 15, 0));

    // DPCM Sampler & 32-Voice Drum ROM
    params.push_back(std::make_unique<juce::AudioParameterChoice>("dpcmSample", "DPCM Sample",
        juce::StringArray{
            "01. Punch Bass Drum", "02. Mega Crisp Snare", "03. Closed Hi-Hat", "04. Open Hi-Hat",
            "05. 8-Bit Hand Clap", "06. High Rack Tom", "07. Low Floor Tom", "08. Arcade Crash Cymbal",
            "09. VRC6 Overdriven Kick", "10. 93-Step Metallic Snare", "11. Chiptune Rimshot", "12. 8-Bit Arcade Cowbell",
            "13. FDS 2C33 FM Simmons Tom", "14. Gated Boss Battle Snare", "15. Chiptune Shaker", "16. FDS Metallic Ride Bell",
            "17. 1-Bit Slap Bass (Pop)", "18. 1-Bit Slap Bass (Thumb)", "19. Orchestra Hit (Major)", "20. Orchestra Hit (Minor)",
            "21. Dramatic 1-Bit Timpani", "22. 2A03 Deep Sub-Boom Kick", "23. Slope-Overload Fuzz Snare", "24. 1-Bit Vinyl Scratch",
            "25. Speech: KINDNES", "26. Speech: POWER UP", "27. Retro Laser Zapper", "28. Coin Chime (B5-E6)",
            "29. Jump Spring Boing", "30. Boss Explosion Rumble", "31. UFO Warp Siren", "32. Power-Down Glitch",
            "33. User Sample"
        }, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>("dpcmChromatic", "DPCM Chromatic Pitch", false));
    params.push_back(std::make_unique<juce::AudioParameterInt>("dpcmDeltaStep", "DPCM Delta Slew", 1, 8, 2));
    params.push_back(std::make_unique<juce::AudioParameterInt>("dpcmRate", "DPCM Rate Index", 0, 15, 15));
    params.push_back(std::make_unique<juce::AudioParameterBool>("dpcmLoop", "DPCM Loop", false));
    params.push_back(std::make_unique<juce::AudioParameterInt>("dpcmVol", "DPCM Vol", 0, 15, 12));

    // Arpeggiator Macro
    params.push_back(std::make_unique<juce::AudioParameterBool>("arpEnabled", "Arp Enabled", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("arpRate", "Arp Rate",
        juce::StringArray{ "60Hz (NTSC)", "50Hz (PAL)", "1/16 Beat", "1/32 Beat", "1/64 Beat" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("arpPattern", "Arp Pattern",
        juce::StringArray{ "Major", "Minor", "Octaves", "Sus4", "Fifth", "Chug", "Custom" }, 0));

    // VRC6
    params.push_back(std::make_unique<juce::AudioParameterBool>("vrc6Enabled", "VRC6 Expansion", false));
    params.push_back(std::make_unique<juce::AudioParameterInt>("vrc6SawVol", "VRC6 Saw Vol", 0, 15, 0));

    // Unison & Stereo
    params.push_back(std::make_unique<juce::AudioParameterFloat>("unisonDetune", "Unison Detune",
        juce::NormalisableRange<float>(0.0f, 30.0f), 6.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("stereoSpread", "Stereo Spread",
        juce::NormalisableRange<float>(0.0f, 1.0f), 0.5f));

    // Chiptune Embellishments
    params.push_back(std::make_unique<juce::AudioParameterFloat>("scoopSemi", "Pitch Scoop",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("scoopTime", "Scoop Time Ms",
        juce::NormalisableRange<float>(5.0f, 150.0f, 1.0f), 50.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("delayedVibDelay", "Delayed Vib Delay",
        juce::NormalisableRange<float>(0.0f, 500.0f, 1.0f), 150.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("delayedVibDepth", "Delayed Vib Depth",
        juce::NormalisableRange<float>(0.0f, 50.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("dutyMorph", "Duty Attack Morph", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("pseudoEcho", "Chiptune Pseudo-Echo", false));
    params.push_back(std::make_unique<juce::AudioParameterInt>("pseudoEchoDelay", "Echo Delay Frames", 1, 16, 4));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("pseudoEchoVol", "Echo Volume",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    // 1-Bit DPCM Sampler Expansion
    params.push_back(std::make_unique<juce::AudioParameterBool>("dpcmDrumPads", "DPCM Drum Pads Mode", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("dpcmVelToSlew", "Vel to Slew Grit",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("throughDpcm", "Real-Time Through DPCM", false));

    // FDS 2C33 Wavetable & FM
    params.push_back(std::make_unique<juce::AudioParameterBool>("fdsEnabled", "FDS 2C33 Enable", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("fdsWave", "FDS Wavetable",
        juce::StringArray{
            "01. Sine", "02. Triangle", "03. Sawtooth", "04. 25% Pulse",
            "05. FDS Organ", "06. FDS Bell", "07. Formant Aah", "08. Heroic Fantasy Lead"
        }, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>("fdsVol", "FDS Vol", 0, 15, 15));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fdsModSpeed", "FDS FM Speed",
        juce::NormalisableRange<float>(0.1f, 50.0f, 0.1f), 6.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fdsModDepth", "FDS FM Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("fdsModWave", "FDS FM Table",
        juce::StringArray{ "01. Vibrato", "02. Metallic FM", "03. Laser Sweep" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>("fdsSteppedDac", "FDS Stepped DAC", true));

    // Master Trim (default strictly 0.0 dB)
    params.push_back(std::make_unique<juce::AudioParameterFloat>("masterTrim", "Master Trim",
        juce::NormalisableRange<float>(-24.0f, 12.0f), 0.0f));

    // =========================================================================
    // Advanced Drum Sound Design Parameters (Easy Macros vs Flexible Deep)
    // =========================================================================
    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumDesignMode", "Drum Design Mode",
        juce::StringArray{ "Easy (Macro)", "Flexible (Deep)" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumTemplate", "Drum Template",
        juce::StringArray{
            "Custom User Drum",
            "01. Punch Kick", "02. Mega Snare", "03. Closed Hi-Hat", "04. Open Hi-Hat",
            "05. 8-Bit Hand Clap", "06. High Rack Tom", "07. Low Floor Tom", "08. Arcade Crash Cymbal",
            "09. VRC6 Overdriven Kick", "10. 93-Step Metallic Snare", "11. Chiptune Rimshot", "12. 8-Bit Arcade Cowbell",
            "13. FDS FM Simmons Tom", "14. Gated Boss Battle Snare", "15. Laser Zapper FX",
            "16. Boss Defeat Cataclysm", "17. Comic Spring Boing"
        }, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumMidiMode", "Drum MIDI Play Mode",
        juce::StringArray{ "Audition Button Only", "MIDI Note 36 (C1 Kick / D1 Snare)", "Tuned Chromatic Synth" }, 0));

    // Easy Macros (0.0 to 1.0)
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumMacroPunch", "Punch (Pitch Drop)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.70f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumMacroBody", "Body Length (Decay)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumMacroSnappy", "Snappy (Noise Burst)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.40f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumMacroGrit", "1-Bit Grit (Slew Distortion)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.20f));

    // Flexible / Deep Controls
    // Tonal Body & Pitch Curves
    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumPitchCurve", "Pitch Modulation Curve",
        juce::StringArray{ "Exponential Drop", "Dual-Stage Click Dive", "Laser Linear Sweep", "Pitch Scoop Rise", "FM Chirp Modulation" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumPitchTimeMs", "Pitch Sweep Time",
        juce::NormalisableRange<float>(5.0f, 300.0f, 1.0f, 0.5f), 60.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumFmRateHz", "FM Modulation Rate",
        juce::NormalisableRange<float>(10.0f, 300.0f, 1.0f, 0.5f), 120.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumFmDepthHz", "FM Modulation Depth",
        juce::NormalisableRange<float>(0.0f, 400.0f, 1.0f, 0.5f), 150.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumBodyStartPitch", "Body Start Freq",
        juce::NormalisableRange<float>(30.0f, 800.0f, 1.0f, 0.5f), 215.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumBodyEndPitch", "Body End Freq",
        juce::NormalisableRange<float>(20.0f, 300.0f, 1.0f, 0.5f), 47.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumBodyDecayMs", "Body Decay Time",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.4f), 120.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumBodyWave", "Body Waveform",
        juce::StringArray{ "2A03 4-Bit Triangle", "Saturated Sine", "VRC6 Saw Overdrive", "2A03 25% Pulse" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumBodyLevel", "Body Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.95f));

    // Transient Click Layer
    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumClickType", "Transient Click Type",
        juce::StringArray{ "Off", "2A03 Impulse Spike", "Square Pop", "Noise Snap" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumClickLevel", "Click Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.40f));

    // Noise Layer
    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumNoiseMode", "Noise LFSR Mode",
        juce::StringArray{ "Mode 0: White Noise (32767-step)", "Mode 1: Metallic Timbre (93-step)" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>("drumNoisePeriod", "Noise Pitch Period", 0, 15, 3));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumNoiseDecayMs", "Noise Decay Time",
        juce::NormalisableRange<float>(5.0f, 4000.0f, 1.0f, 0.4f), 80.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumNoisePattern", "Noise Envelope Pattern",
        juce::StringArray{ "Single Fast Burst", "Multi-Flam Clap (3 Bursts)", "Gated Snare Plateau", "Low-Rumble Swell (Explosion)", "Glitch Frame Stutter" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumNoiseLevel", "Noise Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.50f));

    // DPCM Hardware Crusher & Blend
    params.push_back(std::make_unique<juce::AudioParameterInt>("drumDpcmDelta", "DPCM Delta Step", 1, 8, 2));
    params.push_back(std::make_unique<juce::AudioParameterInt>("drumDpcmRate", "DPCM Rate Index", 0, 15, 15));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumDpcmGrit", "DPCM Slope Overload Grit",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.20f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumDpcmBlend", "Synth vs DPCM Blend",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterInt>("drumDpcmVoice", "DPCM Paired ROM Voice", 0, 31, 0));

    // =========================================================================
    // v0.0.5: Pure NES Hardware Mode, Dual NES LFOs & 2-Oscillator Echo
    // =========================================================================
    params.push_back(std::make_unique<juce::AudioParameterBool>("nesMode", "Pure NES Hardware Mode", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("nesRegion", "NES Console Region",
        juce::StringArray{ "NTSC 60Hz (2A03)", "PAL 50Hz (2A07)" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>("hwEnvMode", "2A03 240Hz Hardware Decay", false));
    params.push_back(std::make_unique<juce::AudioParameterInt>("hwEnvPeriod", "2A03 Decay Period", 0, 15, 6));
    params.push_back(std::make_unique<juce::AudioParameterInt>("p1SweepShift", "Pulse 1 Hardware Sweep", 0, 7, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>("p1SweepNeg", "Pulse 1 Sweep Up", false));
    params.push_back(std::make_unique<juce::AudioParameterInt>("p2SweepShift", "Pulse 2 Hardware Sweep", 0, 7, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>("p2SweepNeg", "Pulse 2 Sweep Up", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("triKickAttack", "Triangle Kick Attack",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));

    // Square NES LFO (Shared by Pulse 1 & Pulse 2)
    const juce::StringArray kNesLfoWaves{
        "NES Stepped Tri", "Square Trill (+)", "Square (+/-)", "NES Saw Fall", "LFSR Glitch S&H", "Smooth Sine"
    };
    const juce::StringArray kNesLfoSyncs{
        "Free Hz", "2f Trill (30Hz)", "4f Fast (15Hz)", "8f Vib (7.5Hz)", "12f Med (5Hz)",
        "1/4 Beat", "1/8 Beat", "1/8T Beat", "1/16 Beat", "1/16T Beat", "1/32 Beat"
    };

    params.push_back(std::make_unique<juce::AudioParameterChoice>("sqLfoWave", "Square LFO Wave", kNesLfoWaves, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("sqLfoSync", "Square LFO Sync", kNesLfoSyncs, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("sqLfoRate", "Square LFO Rate",
        juce::NormalisableRange<float>(0.1f, 30.0f, 0.1f, 0.5f), 6.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("sqLfoPitch", "Square LFO Pitch Depth",
        juce::NormalisableRange<float>(0.0f, 1200.0f, 1.0f, 0.4f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("sqLfoDuty", "Square LFO Duty Mod",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("sqLfoDelay", "Square LFO Delay",
        juce::NormalisableRange<float>(0.0f, 1000.0f, 1.0f, 0.5f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("sqLfoTarget", "Square LFO Target",
        juce::StringArray{ "P1 + P2", "P1 Only", "P2 Only", "P1 + P2 Inv" }, 0));

    // Triangle NES LFO
    params.push_back(std::make_unique<juce::AudioParameterChoice>("triLfoWave", "Triangle LFO Wave", kNesLfoWaves, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("triLfoSync", "Triangle LFO Sync", kNesLfoSyncs, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("triLfoRate", "Triangle LFO Rate",
        juce::NormalisableRange<float>(0.1f, 30.0f, 0.1f, 0.5f), 5.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("triLfoPitch", "Triangle LFO Pitch Depth",
        juce::NormalisableRange<float>(0.0f, 1200.0f, 1.0f, 0.4f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("triLfoDelay", "Triangle LFO Delay",
        juce::NormalisableRange<float>(0.0f, 1000.0f, 1.0f, 0.5f), 0.0f));

    // 2-Oscillator Artificial Echo (Pulse 1 -> Pulse 2)
    params.push_back(std::make_unique<juce::AudioParameterChoice>("echoSyncMode", "Echo Sync Mode",
        juce::StringArray{ "Tempo Sync", "Time (ms)" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("echoNoteDiv", "Echo Note Value",
        juce::StringArray{ "1/64", "1/32T", "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8", "1/8D", "1/4T", "1/4" }, 8));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("echoTimeMs", "Echo Time (ms)",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.45f), 180.0f));
    params.push_back(std::make_unique<juce::AudioParameterInt>("echoRepeats", "Echo Repeats", 1, 4, 2));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("echoDuty", "Echo Pulse 2 Duty",
        juce::StringArray{ "Match P1", "12.5% Thin", "25.0%", "50.0%", "75.0%" }, 1));
    params.push_back(std::make_unique<juce::AudioParameterInt>("echoPitchSemi", "Echo Pitch Offset", -12, 12, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("echoDetune", "Echo Detune Cents",
        juce::NormalisableRange<float>(-25.0f, 25.0f, 0.1f), 3.0f));

    return { params.begin(), params.end() };
}

void KindnesAudioProcessor::setCustomArpPatternString(const juce::String& pattern)
{
    customArpPattern_ = pattern.trim();
    if (auto* param = apvts_.getParameter("arpPattern"))
    {
        param->setValueNotifyingHost(param->convertTo0to1(6.0f));
    }
}

juce::String KindnesAudioProcessor::getCustomArpPatternString() const
{
    return customArpPattern_;
}

juce::String KindnesAudioProcessor::getArpPatternStringForCurrentSetting() const
{
    auto patternIdx = static_cast<int>(*apvts_.getRawParameterValue("arpPattern"));
    switch (patternIdx)
    {
        case 0: return "0, 4, 7, 12";
        case 1: return "0, 3, 7, 12";
        case 2: return "0, 12, 24, 12";
        case 3: return "0, 5, 7, 12";
        case 4: return "0, 7, 12, 7";
        case 5: return "0, 12, 0, 12, 3, 12, 7, 12";
        case 6:
        default: return customArpPattern_;
    }
}

void KindnesAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts_.copyState();
    state.setProperty("customArpPattern", customArpPattern_, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void KindnesAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts_.state.getType()))
    {
        auto vt = juce::ValueTree::fromXml(*xmlState);
        apvts_.replaceState(vt);
        if (vt.hasProperty("customArpPattern"))
            customArpPattern_ = vt.getProperty("customArpPattern").toString();
    }
}

juce::AudioProcessorEditor* KindnesAudioProcessor::createEditor()
{
    return new KindnesAudioProcessorEditor(*this);
}

bool KindnesAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KindnesAudioProcessor();
}
