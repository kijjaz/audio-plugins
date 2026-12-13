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
double FluxHarpAudioProcessor::getTailLengthSeconds() const { return 6.0; }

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

    auto pctAttr = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction([](float v, int) { return juce::String(static_cast<int>(std::round(v * 100.0f))) + "%"; });

    auto eqDbAttr = [](float maxDb) {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([maxDb](float v, int) {
                float db = v * maxDb;
                return (db >= 0.0f ? "+" : "") + juce::String(db, 1) + " dB";
            });
    };

    // Section 1: Reed, Pickup & Bell Tone (16 Resonator Models)
    juce::StringArray modelChoices{
        "Iron Fork (73 Stage Tine)",
        "Bell Dyno (LA Hardened Tine)",
        "Amber Reed (200A Solder Reed)",
        "Velvet Reed (140B Vintage Reed)",
        "Dual Flux (Studio Billet)",
        "Sticky Pad (Plucked Pianet)",
        "Clav-Tine (Tangential Bar)",
        "Glass Celeste (Tuned Alloy)",
        "Electric Grand (CP Wire-Bar)",
        "Crystal FM-Flux (DX Tine)",
        "Kalimba Lamella (Gourd & Buzz)",
        "Magnetic Bow (E-Flux Sustainer)",
        "Vibraphone Bar (Motor Vane)",
        "Rosewood Marimba (Deep Tube)",
        "Clavinet String (D6 Tangent)",
        "Glass Harmonica (Rubbed Bowls)"
    };
    params.push_back(std::make_unique<juce::AudioParameterChoice>("model", "Reed / Resonator Model", modelChoices, 0));

    juce::StringArray pickupChoices{
        "Matched (Auto per Reed)",
        "Alnico V Coil (2D Flux)",
        "Dyno FET Split-Flux",
        "150V Electrostatic Comb",
        "140B Tube Triode Comb",
        "Optical Beam Shutter",
        "Piezo Harp Bridge"
    };
    params.push_back(std::make_unique<juce::AudioParameterChoice>("pickupModel", "Pickup Sensor", pickupChoices, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "pickupDistance", "Pickup Gap (Bark <-> Clean)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            float mm = 0.4f + 2.6f * v;
            return juce::String(mm, 1) + " mm";
        })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "pickupSymmetry", "Body / Octave Offset",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.38f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "coilInductance", "Warmth (HF Roll-off)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.66f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "chimeLevel", "Bell Chime (Overtones)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "bellDecay", "Bell Decay Time",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.38f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            float sec = 0.010f * std::pow(600.0f, v);
            if (sec < 1.0f)
                return juce::String(static_cast<int>(std::round(sec * 1000.0f))) + " ms";
            return juce::String(sec, 2) + " s";
        })));

    // PM Tone & Bell Layer (Parallel 2-Op Phase Modulation)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "pmMix", "PM Bell Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.00f, pctAttr));

    juce::StringArray pmRatioChoices{
        "1:1 Warm Organ",
        "1:2 Tine Octave",
        "1:3 Woody Fifth",
        "1:4 Glass Bell",
        "1:7 Classic DX Tine",
        "1:11 Chime Sparkle",
        "1:14 Music-Box Tine",
        "1:3.5 Tubular Gong"
    };
    params.push_back(std::make_unique<juce::AudioParameterChoice>("pmRatio", "PM Modulator Ratio", pmRatioChoices, 4));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "pmIndex", "PM Bite (Mod Depth)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.48f, pctAttr));

    // Velocity Matrix & Inharmonicity Algorithms
    juce::StringArray touchChoices{
        "Light Touch (Easy Bark)",
        "Natural Touch",
        "Heavy Touch (Weighted)",
        "Delicate pp (Soft Action)",
        "Firm Punchy (Fast Bark)"
    };
    params.push_back(std::make_unique<juce::AudioParameterChoice>("velCurve", "Velocity Curve", touchChoices, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "velToLevel", "Velocity -> Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 1.00f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "velToTone", "Velocity -> Tone / PM",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 1.00f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "velToBell", "Velocity -> Bell Chime",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 1.00f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "velToAction", "Velocity -> Key Action",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 1.00f, pctAttr));

    juce::StringArray inharmAlgoChoices{
        "Model / Cantilever Beam",
        "Stiff Piano Wire",
        "Free Bar / Tubular",
        "Gamelan / Gong Plate",
        "Octave Stack (1:2:4:8)",
        "Odd Hollow (1:3:5:7:9)"
    };
    params.push_back(std::make_unique<juce::AudioParameterChoice>("inharmAlgo", "Inharmonic Algorithm", inharmAlgoChoices, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "inharmonicity", "Inharmonicity (Harmonic <-> Bell)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            int pct = static_cast<int>(std::round((v - 0.5f) * 200.0f));
            if (std::abs(pct) <= 4) return juce::String("Natural");
            return (pct < 0) ? (juce::String(-pct) + "% Harm") : ("+" + juce::String(pct) + "% Bell");
        })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "hammerHardness", "Hammer Tip Hardness",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.36f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "bloomThreshold", "Touch Bloom (pp -> mf)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.52f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "tonebarSustain", "Sustain Time (Held)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.62f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            float sec = 0.35f + 13.65f * (v * v);
            return juce::String(sec, 1) + " s";
        })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "releaseTime", "Release Time (Key-Off)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.22f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            float sec = 0.008f * std::pow(275.0f, v);
            if (sec < 0.100f)
                return juce::String(static_cast<int>(std::round(sec * 1000.0f))) + " ms";
            if (sec < 1.0f)
                return juce::String(static_cast<int>(std::round(sec * 1000.0f))) + " ms";
            return juce::String(sec, 2) + " s";
        })));

    // Section 3: Action Mechanics & Seeded Reed Randomness
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "reedSeed", "Reed Random Seed",
        1, 9999, 1973,
        juce::AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) {
            return "#" + juce::String(v).paddedLeft('0', 4);
        })));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "reedStyle", "Reed Randomness Style",
        juce::StringArray{
            "Balanced Vintage",
            "Quirky Boutique (Tight Pitch)",
            "Road-Worn Tour (Outlier Reeds)",
            "Harmonic Pure (Subtle)"
        }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "strikePosition", "Strike Position (Root <-> Node)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            int pct = static_cast<int>(std::round((v - 0.5f) * 200.0f));
            if (std::abs(pct) <= 4) return juce::String("Classic");
            return (pct < 0) ? (juce::String(-pct) + "% Root") : ("+" + juce::String(pct) + "% Node");
        })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "keyWoodLevel", "Key-On Wood Thud",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.62f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "damperNoise", "Key-Off Damper & Harp",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.48f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "pedalNoise", "Sustain Pedal Noise",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "unevenness", "88-Reed Seed Spread",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.48f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "strikeJitter", "Hit-to-Hit Variation",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.24f, pctAttr));

    // Section 4: External Acoustic Piano Microphone (Mono / Stereo)
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "micStereo", "Acoustic Mic Mode",
        juce::StringArray{ "Mono (Center Mic)", "Stereo (Harp Pair)" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "micLevel", "Acoustic Mic Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.00f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "micMovements", "Mic Action Movements",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "micAir", "Mic Faint Reed Singing",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.60f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "micTone", "Mic Lid / Air Tone",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.00f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            int pct = static_cast<int>(std::round(v * 100.0f));
            if (std::abs(pct) <= 3) return juce::String("Balanced");
            return (pct > 0) ? ("+" + juce::String(pct) + "% Air") : (juce::String(pct) + "% Wood");
        })));

    // Section 5: Preamp Circuit, Phaser & 3-Band EQ
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "preampModel", "Preamp Circuit",
        juce::StringArray{
            "12AX7 Warm Tube",
            "Studio JFET Clean",
            "Suitcase 2x12 Cab Amp",
            "Vintage Tape & Wow"
        }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "preampDrive", "Preamp Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.12f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "phaserMix", "70s Optical Phaser",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.00f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "bassBoost", "Bass EQ (115 Hz)",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.22f, eqDbAttr(11.0f)));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "midEq", "Mid Bite EQ (850 Hz)",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.00f, eqDbAttr(9.5f)));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "bellTreble", "Treble EQ (2.8 kHz)",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), -0.12f, eqDbAttr(11.0f)));

    // Section 6: Modulation, Space & Stereo Master
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "vibRate", "Tremolo Speed",
        juce::NormalisableRange<float>(0.2f, 14.0f, 0.01f, 0.5f), 3.6f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return juce::String(v, 1) + " Hz";
        })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "vibDepth", "Tremolo Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.22f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "vibStereo", "Auto-Pan Stereo",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.90f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "chorusMix", "BBD Stereo Chorus",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.00f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "roomMix", "Room / Spring Reverb",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.18f, pctAttr));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "stereoWidth", "Stereo Harp Width",
        juce::NormalisableRange<float>(0.0f, 1.5f, 0.01f), 1.00f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            int pct = static_cast<int>(std::round(v * 100.0f));
            if (pct == 0) return juce::String("Mono");
            return juce::String(pct) + "%";
        })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "masterTrim", "Output Trim",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return (v >= 0.0f ? "+" : "") + juce::String(v, 1) + " dB";
        })));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "a4Tuning", "A4 Reference Tuning",
        juce::NormalisableRange<float>(415.0f, 466.0f, 0.1f), 440.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return juce::String(v, 1) + " Hz";
        })));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "outputClip", "Output Soft Ceiling", false));

    return { params.begin(), params.end() };
}

void FluxHarpAudioProcessor::updateEngineParameters()
{
    engine_.setTransducerModel(static_cast<int>(*apvts_.getRawParameterValue("model")));
    engine_.setPickupModel(static_cast<int>(*apvts_.getRawParameterValue("pickupModel")));
    engine_.setVelocityCurve(static_cast<int>(*apvts_.getRawParameterValue("velCurve")));
    engine_.setInharmAlgo(static_cast<int>(*apvts_.getRawParameterValue("inharmAlgo")));
    engine_.setPmMix(*apvts_.getRawParameterValue("pmMix"));
    engine_.setPmRatio(static_cast<int>(*apvts_.getRawParameterValue("pmRatio")));
    engine_.setPmIndex(*apvts_.getRawParameterValue("pmIndex"));
    engine_.setVelToLevel(*apvts_.getRawParameterValue("velToLevel"));
    engine_.setVelToTone(*apvts_.getRawParameterValue("velToTone"));
    engine_.setVelToBell(*apvts_.getRawParameterValue("velToBell"));
    engine_.setVelToAction(*apvts_.getRawParameterValue("velToAction"));

    engine_.setPickupDistance(*apvts_.getRawParameterValue("pickupDistance"));
    engine_.setPickupSymmetry(*apvts_.getRawParameterValue("pickupSymmetry"));
    engine_.setCoilInductance(*apvts_.getRawParameterValue("coilInductance"));
    engine_.setChimeLevel(*apvts_.getRawParameterValue("chimeLevel"));
    engine_.setBellDecay(*apvts_.getRawParameterValue("bellDecay"));
    engine_.setInharmonicity(*apvts_.getRawParameterValue("inharmonicity"));
    engine_.setStrikePosition(*apvts_.getRawParameterValue("strikePosition"));
    engine_.setKeyWoodLevel(*apvts_.getRawParameterValue("keyWoodLevel"));
    engine_.setHammerHardness(*apvts_.getRawParameterValue("hammerHardness"));
    engine_.setUnevenness(*apvts_.getRawParameterValue("unevenness"));
    engine_.setStrikeJitter(*apvts_.getRawParameterValue("strikeJitter"));
    engine_.setReedRandomSeed(static_cast<int>(std::round(*apvts_.getRawParameterValue("reedSeed"))),
                              static_cast<int>(std::round(*apvts_.getRawParameterValue("reedStyle"))));
    engine_.setTonebarSustain(*apvts_.getRawParameterValue("tonebarSustain"));
    engine_.setReleaseTime(*apvts_.getRawParameterValue("releaseTime"));
    engine_.setBloomThreshold(*apvts_.getRawParameterValue("bloomThreshold"));
    engine_.setDamperNoiseLevel(*apvts_.getRawParameterValue("damperNoise"));
    engine_.setPedalNoiseLevel(*apvts_.getRawParameterValue("pedalNoise"));

    bool stereoMic = (*apvts_.getRawParameterValue("micStereo") > 0.5f);
    engine_.setAcousticMic(*apvts_.getRawParameterValue("micLevel"),
                           *apvts_.getRawParameterValue("micMovements"),
                           *apvts_.getRawParameterValue("micAir"),
                           stereoMic,
                           *apvts_.getRawParameterValue("micTone"));

    engine_.setPreampModel(static_cast<int>(*apvts_.getRawParameterValue("preampModel")));
    engine_.setPreampDrive(*apvts_.getRawParameterValue("preampDrive"));
    engine_.setPhaserMix(*apvts_.getRawParameterValue("phaserMix"));
    engine_.setToneControls(*apvts_.getRawParameterValue("bassBoost"),
                            *apvts_.getRawParameterValue("bellTreble"),
                            *apvts_.getRawParameterValue("midEq"));

    engine_.setVibrato(*apvts_.getRawParameterValue("vibRate"),
                       *apvts_.getRawParameterValue("vibDepth"),
                       *apvts_.getRawParameterValue("vibStereo"));

    engine_.setChorusMix(*apvts_.getRawParameterValue("chorusMix"));
    engine_.setRoomMix(*apvts_.getRawParameterValue("roomMix"));
    engine_.setStereoWidth(*apvts_.getRawParameterValue("stereoWidth"));
    engine_.setMasterTrimDb(*apvts_.getRawParameterValue("masterTrim"));
    engine_.setA4TuningHz(*apvts_.getRawParameterValue("a4Tuning"));
    engine_.setOutputSoftClip(*apvts_.getRawParameterValue("outputClip") > 0.5f);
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
    setParam("pickupModel",    static_cast<float>(p.pickupModel));
    setParam("velCurve",       static_cast<float>(p.velCurve));
    setParam("inharmAlgo",     static_cast<float>(p.inharmAlgo));
    setParam("pmMix",          p.pmMix);
    setParam("pmRatio",        static_cast<float>(p.pmRatio));
    setParam("pmIndex",        p.pmIndex);
    setParam("velToLevel",     p.velToLevel);
    setParam("velToTone",      p.velToTone);
    setParam("velToBell",      p.velToBell);
    setParam("velToAction",    p.velToAction);
    setParam("reedSeed",       static_cast<float>(p.reedSeed));
    setParam("reedStyle",      static_cast<float>(p.reedStyle));
    setParam("pickupDistance", p.pickupDistance);
    setParam("pickupSymmetry", p.pickupSymmetry);
    setParam("coilInductance", p.coilInductance);
    setParam("chimeLevel",     p.chimeLevel);
    setParam("bellDecay",      p.bellDecay);
    setParam("inharmonicity",  p.inharmonicity);
    setParam("strikePosition", p.strikePosition);
    setParam("keyWoodLevel",   p.keyWoodLevel);
    setParam("hammerHardness", p.hammerHardness);
    setParam("unevenness",     p.unevenness);
    setParam("strikeJitter",   p.strikeJitter);
    setParam("tonebarSustain", p.tonebarSustain);
    setParam("releaseTime",    p.releaseTime);
    setParam("bloomThreshold", p.bloomThreshold);
    setParam("damperNoise",    p.damperNoiseLevel);
    setParam("pedalNoise",     p.pedalNoiseLevel);
    setParam("micStereo",      p.micStereo ? 1.0f : 0.0f);
    setParam("micLevel",       p.micLevel);
    setParam("micMovements",   p.micMovements);
    setParam("micAir",         p.micAir);
    setParam("micTone",        p.micTone);
    setParam("preampModel",    static_cast<float>(p.preampModel));
    setParam("preampDrive",    p.preampDrive);
    setParam("phaserMix",      p.phaserMix);
    setParam("bassBoost",      p.bassBoost);
    setParam("midEq",          p.midEq);
    setParam("bellTreble",     p.bellTreble);
    setParam("vibRate",        p.vibRateHz);
    setParam("vibDepth",       p.vibDepth);
    setParam("vibStereo",      p.vibStereo);
    setParam("chorusMix",      p.chorusMix);
    setParam("roomMix",        p.roomMix);
    setParam("stereoWidth",    p.stereoWidth);
    setParam("masterTrim",     p.masterTrimDb);

    updateEngineParameters();
}

void FluxHarpAudioProcessor::randomizeReedSeed()
{
    if (auto* param = apvts_.getParameter("reedSeed"))
    {
        int currentSeed = static_cast<int>(std::round(*apvts_.getRawParameterValue("reedSeed")));
        int newSeed = currentSeed;
        auto& rng = juce::Random::getSystemRandom();
        for (int tries = 0; tries < 8 && newSeed == currentSeed; ++tries)
            newSeed = 1 + rng.nextInt(9999);

        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(newSeed)));
        param->endChangeGesture();
        updateEngineParameters();
    }
}

void FluxHarpAudioProcessor::stepReedSeed(int delta)
{
    if (auto* param = apvts_.getParameter("reedSeed"))
    {
        int currentSeed = static_cast<int>(std::round(*apvts_.getRawParameterValue("reedSeed")));
        int wrapped = ((currentSeed - 1 + delta) % 9999 + 9999) % 9999 + 1;

        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(wrapped)));
        param->endChangeGesture();
        updateEngineParameters();
    }
}

void FluxHarpAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    updateEngineParameters();

    int numSamples = buffer.getNumSamples();
    int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    buffer.clear();

    float* outL = buffer.getWritePointer(0);
    std::vector<float> monoTempR;
    float* outR = nullptr;
    if (numChannels >= 2)
    {
        outR = buffer.getWritePointer(1);
    }
    else
    {
        monoTempR.assign(static_cast<size_t>(numSamples), 0.0f);
        outR = monoTempR.data();
    }

    int currentSample = 0;
    for (const auto metadata : midiMessages)
    {
        const int eventSample = std::max(currentSample, std::min(numSamples, metadata.samplePosition));
        if (eventSample > currentSample)
        {
            engine_.processBlock(outL + currentSample, outR + currentSample, eventSample - currentSample);
            currentSample = eventSample;
        }

        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            engine_.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            engine_.noteOff(msg.getNoteNumber());
        else if (msg.isSustainPedalOn())
            engine_.setSustainPedal(true);
        else if (msg.isSustainPedalOff())
            engine_.setSustainPedal(false);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            engine_.allNotesOff();
    }

    if (currentSample < numSamples)
    {
        engine_.processBlock(outL + currentSample, outR + currentSample, numSamples - currentSample);
    }

    if (numChannels == 1)
    {
        for (int i = 0; i < numSamples; ++i)
            outL[i] = 0.5f * (outL[i] + outR[i]);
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
