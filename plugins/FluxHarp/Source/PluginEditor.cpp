#include "PluginEditor.h"

FluxHarpAudioProcessorEditor::FluxHarpAudioProcessorEditor(FluxHarpAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      visualizer_(p.getEngine())
{
    setLookAndFeel(&lookAndFeel_);
    tooltipWindow_.setLookAndFeel(&lookAndFeel_);

    addAndMakeVisible(visualizer_);
    defaultHelpText_ = "HOVER OVER ANY CONTROL FOR EXPLANATION & PARTIAL HIGHLIGHT  |  Center graph shows live Harmonics, Inharmonics & PM Sidebands";
    registerHelp(visualizer_,
                 "Reed Cross-Section | Harmonics/Inharmonics/PM Analyzer | 88-Key Audition",
                 "Left: live reed motion, strike point & pickup waveform. Center: real-time Harmonic (1f..5f), Inharmonic Bell Partials, PM Bessel Sidebands, filter curve & Bell Decay tails. Right: 88-Reed Seed & clickable keys (Shift+Click = hold sustain so you can test moving-reed soft absorption vs hard hits!).");

    helpBarLabel_.setText(defaultHelpText_, juce::dontSendNotification);
    helpBarLabel_.setFont(juce::Font(12.2f, juce::Font::bold));
    helpBarLabel_.setColour(juce::Label::textColourId, juce::Colour(0xFFF3E2C3));
    helpBarLabel_.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(helpBarLabel_);

    auto setupMiniTopLabel = [this](juce::Label& lbl, const juce::String& text) {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setFont(juce::Font(10.0f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xFFE5A93C));
        addAndMakeVisible(lbl);
    };

    auto setupInlineSubLabel = [this](juce::Label& lbl, const juce::String& text) {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setFont(juce::Font(10.5f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xFFCBB89D));
        addAndMakeVisible(lbl);
    };

    // =========================================================================
    // TOP HEADER BAR: Preset Browser, Stereo Width, Output Trim & Panic
    // =========================================================================
    const auto& presets = FluxHarpAudio::getFactoryPresets();
    setupMiniTopLabel(presetTopLabel_, "SOUND PRESET (" + juce::String(presets.size()) + " PATCHES)");
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        presetBox_.addItem(presets[static_cast<size_t>(i)].name, i + 1);
    lastSyncedProgram_ = audioProcessor_.getCurrentProgram();
    presetBox_.setSelectedId(lastSyncedProgram_ + 1, juce::dontSendNotification);
    presetBox_.onChange = [this]() {
        int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0 && idx != audioProcessor_.getCurrentProgram())
        {
            audioProcessor_.loadPreset(idx);
            lastSyncedProgram_ = idx;
            syncMicModeButtons();
        }
    };
    addAndMakeVisible(presetBox_);
    registerHelp(presetBox_, "Sound Preset Browser (Sorted by Sound Generation Type)",
                 "Choose from 52 calibrated sound presets sorted by sound generation architecture ([TINE], [REED], [WIRE/CLAV], [FM/PM BELL], [MALLET/PLUCK], [BOW/GLASS], [MIC/LO-FI]), all resting at 0.0 dB unity master trim.");

    prevPresetBtn_.onClick = [this]() {
        int n = audioProcessor_.getNumPrograms();
        int cur = (audioProcessor_.getCurrentProgram() - 1 + n) % n;
        audioProcessor_.loadPreset(cur);
        lastSyncedProgram_ = cur;
        presetBox_.setSelectedId(cur + 1, juce::dontSendNotification);
        syncMicModeButtons();
    };
    nextPresetBtn_.onClick = [this]() {
        int n = audioProcessor_.getNumPrograms();
        int cur = (audioProcessor_.getCurrentProgram() + 1) % n;
        audioProcessor_.loadPreset(cur);
        lastSyncedProgram_ = cur;
        presetBox_.setSelectedId(cur + 1, juce::dontSendNotification);
        syncMicModeButtons();
    };
    addAndMakeVisible(prevPresetBtn_);
    addAndMakeVisible(nextPresetBtn_);
    registerHelp(prevPresetBtn_, "Previous Preset", "Loads the previous factory sound preset.");
    registerHelp(nextPresetBtn_, "Next Preset", "Loads the next factory sound preset.");

    setupMiniTopLabel(stereoWidthTopLabel_, "STEREO WIDTH");
    stereoWidthSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    stereoWidthSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 20);
    addAndMakeVisible(stereoWidthSlider_);
    stereoWidthAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "stereoWidth", stereoWidthSlider_);
    registerHelp(stereoWidthSlider_, "Stereo Harp Width",
                 "Controls overall stereo spread across the 88-key harp, stereo microphones, chorus, and room. Set to 0% for an authentic vintage mono instrument, 100% for natural stereo, or 150% for wide cinema stage.",
                 "stereoWidth");
    registerHelp(stereoWidthTopLabel_, "Stereo Harp Width",
                 "Controls overall stereo spread (0% = Pure Mono, 100% = Natural Stereo, 150% = Wide Stereo).", "stereoWidth");

    setupMiniTopLabel(masterTrimTopLabel_, "OUTPUT LEVEL");
    masterTrimSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    masterTrimSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 20);
    addAndMakeVisible(masterTrimSlider_);
    masterTrimAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "masterTrim", masterTrimSlider_);
    registerHelp(masterTrimSlider_, "Master Output Level (Trim)",
                 "Clean final output volume adjustment (+/- 12 dB). Every factory preset rests at 0.0 dB unity gain for consistent headroom.",
                 "masterTrim");
    registerHelp(masterTrimTopLabel_, "Master Output Level (Trim)",
                 "Clean final output volume adjustment (+/- 12 dB).", "masterTrim");

    panicBtn_.onClick = [this]() {
        audioProcessor_.getEngine().allNotesOff();
        visualizer_.repaint();
    };
    addAndMakeVisible(panicBtn_);
    registerHelp(panicBtn_, "All Notes Off (MIDI Panic)",
                 "Immediately releases all held notes and resets the sustain pedal if your MIDI controller ever drops a note-off message.");

    // =========================================================================
    // RIBBON LEFT: PM TONE & BELL LAYER (Mixable 2-Op Phase Modulation)
    // =========================================================================
    setupInlineSubLabel(pmRatioInlineLabel_, "RATIO:");
    pmRatioBox_.addItemList({
        "1:1 Warm Organ",
        "1:2 Tine Octave",
        "1:3 Woody Fifth",
        "1:4 Glass Bell",
        "1:7 Classic DX",
        "1:11 Sparkle",
        "1:14 Music-Box",
        "1:3.5 Gong Bell"
    }, 1);
    addAndMakeVisible(pmRatioBox_);
    pmRatioAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "pmRatio", pmRatioBox_);
    registerHelp(pmRatioBox_, "PM Modulator Frequency Ratio (C:M)",
                 "Chooses the Phase-Modulation modulator ratio relative to the note fundamental: 1:1 = warm synth/organ, 1:2 = octave tine, 1:3 = woody hollow fifth, 1:4 = glassy bell, 1:7/1:11/1:14 = classic 80s DX crystal EP & music-box chimes, 1:3.5 = inharmonic tubular gong!",
                 "pmRatio");

    setupInlineSubLabel(pmMixInlineLabel_, "PM MIX:");
    pmMixSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    pmMixSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 20);
    addAndMakeVisible(pmMixSlider_);
    pmMixAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pmMix", pmMixSlider_);
    registerHelp(pmMixSlider_, "Phase-Modulation (FM-Style) Tone & Bell Mix",
                 "Blends the parallel 2-Operator Phase-Modulation tone/bell generator continuously with ANY physical reed, tine, wire, mallet, or glass resonator! 0% = pure physical resonator; 30-60% = lush DX-layered hybrid EP; 100% = pure phase-modulated tone/bell (obeying soft-hit energy absorption!).",
                 "pmMix");
    registerHelp(pmMixInlineLabel_, "Phase-Modulation Tone & Bell Mix",
                 "Blends the 2-Op Phase-Modulation tone/bell layer (0% to 100%) with the current physical sound style.", "pmMix");

    setupInlineSubLabel(pmIndexInlineLabel_, "PM BITE:");
    pmIndexSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    pmIndexSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 20);
    addAndMakeVisible(pmIndexSlider_);
    pmIndexAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pmIndex", pmIndexSlider_);
    registerHelp(pmIndexSlider_, "PM Modulation Depth / Bite (Index beta)",
                 "Controls how brightly the modulator bends the carrier phase (sideband richness in light blue on the center analyzer!). Decays naturally according to your BELL DECAY time and responds smoothly to VEL > TONE.",
                 "pmIndex");
    registerHelp(pmIndexInlineLabel_, "PM Modulation Depth / Bite",
                 "Controls Phase-Modulation index depth and upper Bessel sideband brightness.", "pmIndex");

    // =========================================================================
    // RIBBON RIGHT: VELOCITY CURVE & PER-PARAMETER VELOCITY MATRIX
    // =========================================================================
    touchBox_.addItemList({
        "Curve: Light",
        "Curve: Natural",
        "Curve: Heavy 88",
        "Curve: Delicate",
        "Curve: Firm Bark"
    }, 1);
    addAndMakeVisible(touchBox_);
    touchAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "velCurve", touchBox_);
    registerHelp(touchBox_, "Master Keyboard Velocity Curve",
                 "Shapes incoming MIDI velocity before the 4 per-parameter velocity depths: 'Delicate' for whisper-soft pp control, 'Heavy 88' for weighted piano keys, 'Natural' for linear response, or 'Light/Firm' for easy bark.",
                 "velCurve");

    auto setupVelBar = [this](juce::Slider& sl, juce::Label& lbl, const juce::String& title,
                              const juce::String& paramId, const juce::String& helpTitle, const juce::String& helpDesc)
    {
        lbl.setText(title, juce::dontSendNotification);
        lbl.setFont(juce::Font(9.2f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xFFE5C494));
        lbl.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(lbl);

        sl.setSliderStyle(juce::Slider::LinearBar);
        sl.setColour(juce::Slider::trackColourId, juce::Colour(0xFF8C5A23));
        sl.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFFFE5B4));
        addAndMakeVisible(sl);

        registerHelp(sl,  helpTitle, helpDesc, paramId);
        registerHelp(lbl, helpTitle, helpDesc, paramId);
    };

    setupVelBar(velLevelSlider_, velLevelLabel_, "VEL > LEVEL", "velToLevel",
                "Velocity -> Note Loudness Depth",
                "Controls how much key velocity changes overall note volume & physical hammer momentum. 100% = full concert pp-to-ff dynamic range; 0% = fixed organ/harpsichord/clav volume at every velocity!");
    setupVelBar(velToneSlider_, velToneLabel_, "VEL > TONE", "velToTone",
                "Velocity -> Tone, Bark & PM Bite",
                "Controls how much velocity drives Touch Bloom, pickup bark growl, and PM modulation bite. Turn down for warm full-bodied tone even on whisper-light touches, or up for expressive pp-to-ff bark!");
    setupVelBar(velBellSlider_, velBellLabel_, "VEL > BELL", "velToBell",
                "Velocity -> Bell Chime & Overtones",
                "Controls how strongly hard strikes accentuate upper bell overtones relative to the fundamental. 100% = dark mellow pp that sparkles on ff; 0% = consistent chime shimmer across all velocities.");
    setupVelBar(velActionSlider_, velActionLabel_, "VEL > ACTION", "velToAction",
                "Velocity -> Key-On Wood & Felt Action",
                "Controls whether key-on wooden thud and felt scrape scale dynamically with velocity (100% = whisper-quiet on soft notes) or stay audible at a steady mechanical level (0%).");

    velLevelAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "velToLevel",  velLevelSlider_);
    velToneAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "velToTone",   velToneSlider_);
    velBellAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "velToBell",   velBellSlider_);
    velActionAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "velToAction", velActionSlider_);

    // =========================================================================
    // SECTION 1: REED, PICKUP & BELL (16 Resonator Models, 7 Pickups & Bell Decay)
    // =========================================================================
    modelBox_.addItemList({
        "Tine: Iron Fork (73 Stage)",
        "Tine: Bell Dyno (LA Studio)",
        "Reed: Amber 200A (Solder)",
        "Reed: Velvet 140B (Vintage)",
        "Hybrid: Dual Flux (Billet)",
        "Pluck: Sticky Pad (Pianet)",
        "Clav: Clav-Tine (Tangent Bar)",
        "Mallet: Glass Celeste (Alloy)",
        "Wire: Electric Grand (CP-80)",
        "FM-Tine: Crystal FM-Flux",
        "Pluck: Kalimba Gourd & Buzz",
        "Bow: E-Flux Magnetic Sustain",
        "Mallet: Vibraphone (Motor)",
        "Mallet: Rosewood Marimba",
        "Clav: Clavinet String (D6)",
        "Glass: Singing Harmonica"
    }, 1);
    addAndMakeVisible(modelBox_);
    modelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "model", modelBox_);
    registerHelp(modelBox_, "Physical Resonator Model (16 Sound Architectures)",
                 "Selects the vibrating physical structure: classic tines & reeds, plucked sticky-pad & Kalimba gourd, CP-80 wire-bar, D6 Clavinet tensioned string, undercut Vibraphone with 5.6 Hz motor vane, Honduras Rosewood Marimba tube, Crystal FM-Tine, E-Flux Magnetic Bow, or Singing Glass Harmonica bowls!",
                 "model");

    pickupBox_.addItemList({
        "Pickup: Matched (Auto)",
        "Pickup: Alnico V Coil",
        "Pickup: Dyno FET Split",
        "Pickup: 150V Comb",
        "Pickup: 140B Tube Comb",
        "Pickup: Optical Shutter",
        "Pickup: Piezo Bridge"
    }, 1);
    addAndMakeVisible(pickupBox_);
    pickupAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "pickupModel", pickupBox_);
    registerHelp(pickupBox_, "Pickup Transducer Sensor",
                 "Chooses how reed vibration is turned into electricity: 'Matched' picks each resonator's signature pickup automatically, or mix-and-match magnetic coils, 150V/Tube combs, zero-drag optical light beams, or ceramic harp-bridge piezos.",
                 "pickupModel");

    setupKnob(pickupDistanceSlider_, pickupDistanceLabel_, "PICKUP GAP", "pickupDistance",
              "Pickup Gap (Nonlinear Bark / Vibe Motor Depth)",
              "Distance in mm between resonator and pickup (0.4 mm = chewy Rhodes bark or Wurlitzer comb-slot rasp; 3.0 mm = glassy clarity). On Vibraphone Bar, controls 5.6 Hz Butterfly Motor Fan depth (0.4 mm = Jazz Club motor shimmer, 3.0 mm = Still-Fan Concert Vibe)!");
    setupKnob(pickupSymmetrySlider_, pickupSymmetryLabel_, "BODY / OCT", "pickupSymmetry",
              "Pickup Symmetry & Clavinet D6 Dual-Pickup Phase",
              "On Tines/Reeds: LEFT (0%) boosts 2f octave hollow bark; RIGHT (100%) boosts deep 1f fundamental. On Clavinet D6 String: morphs the C/D rocker switches from Out-of-Phase Nasal Funk (0% = C-D) -> Pure Bridge Bite (34% = D) -> Full Dual-Coil Rock (100% = C+D)!");
    setupKnob(coilInductanceSlider_, coilInductanceLabel_, "WARMTH", "coilInductance",
              "Pickup Warmth (High-Overtone Roll-off)",
              "Models pickup coil inductance (amber filter curve in the center analyzer). Turn LEFT (0%) for open studio sparkle; turn RIGHT (100%) for warm vintage high-overtone roll-off.");
    setupKnob(chimeLevelSlider_, chimeLevelLabel_, "BELL CHIME", "chimeLevel",
              "Upper Overtone & Bell Chime Level",
              "Controls the initial loudness of upper overtones, metallic bell partials, Crystal FM sidebands, or Kalimba buzz-ring shimmer when a key is struck.");
    setupKnob(bellDecaySlider_, bellDecayLabel_, "BELL DECAY", "bellDecay",
              "Independent Bell & Overtone Decay Time (10 ms - 6.0 s)",
              "Controls how long upper overtone/bell partials AND the PM Bell modulator keep ringing! Short (10-35 ms) = dry woody neo-soul knock; Medium (120-300 ms) = classic tine 'tink'; Long (1-6 s) = shimmering vibraphone, music-box & crystal bell tails!");

    pickupDistanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupDistance", pickupDistanceSlider_);
    pickupSymmetryAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupSymmetry", pickupSymmetrySlider_);
    coilInductanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "coilInductance", coilInductanceSlider_);
    chimeLevelAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "chimeLevel",     chimeLevelSlider_);
    bellDecayAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bellDecay",      bellDecaySlider_);

    // =========================================================================
    // SECTION 2: INHARMONICS & ENVELOPE (6 Algorithms + 5 Quick Ratio Buttons!)
    // =========================================================================
    inharmAlgoBox_.addItemList({
        "Algo: Model Beam",
        "Algo: Piano Wire",
        "Algo: Free Bar",
        "Algo: Gamelan",
        "Algo: Octaves",
        "Algo: Odd 1:3:5"
    }, 1);
    addAndMakeVisible(inharmAlgoBox_);
    inharmAlgoAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "inharmAlgo", inharmAlgoBox_);
    registerHelp(inharmAlgoBox_, "Inharmonicity Generation Algorithm (6 Dispersion Models)",
                 "Selects how upper partial frequencies are generated: 'Model Beam' = true clamped tine/reed physics; 'Piano Wire' = stiff string B*n^2 stretch; 'Free Bar' = tubular/mallet 1:2.76:5.40; 'Gamelan' = bronze gong plate 1:2.14:3.41; 'Octaves' = cathedral 1:2:4:8:12; 'Odd 1:3:5' = hollow clarinet 1:3:5:7:9!",
                 "inharmAlgo");

    auto applyInharmPreset = [this](int algoIdx, float inharmVal) {
        if (auto* pAlgo = audioProcessor_.getAPVTS().getParameter("inharmAlgo"))
            pAlgo->setValueNotifyingHost(pAlgo->convertTo0to1(static_cast<float>(algoIdx)));
        if (auto* pInh = audioProcessor_.getAPVTS().getParameter("inharmonicity"))
            pInh->setValueNotifyingHost(pInh->convertTo0to1(inharmVal));
    };

    ratio123Btn_.onClick  = [applyInharmPreset]() { applyInharmPreset(0, 0.00f); };
    ratio135Btn_.onClick  = [applyInharmPreset]() { applyInharmPreset(5, 0.00f); };
    ratio124Btn_.onClick  = [applyInharmPreset]() { applyInharmPreset(4, 0.50f); };
    ratioNatBtn_.onClick  = [applyInharmPreset]() { applyInharmPreset(0, 0.50f); };
    ratioBellBtn_.onClick = [applyInharmPreset]() { applyInharmPreset(2, 0.82f); };

    addAndMakeVisible(ratio123Btn_);
    addAndMakeVisible(ratio135Btn_);
    addAndMakeVisible(ratio124Btn_);
    addAndMakeVisible(ratioNatBtn_);
    addAndMakeVisible(ratioBellBtn_);

    registerHelp(ratio123Btn_,  "Quick Ratio 1:2:3:4:5 (Pure Harmonic Series)",
                 "One-click locks all partials onto exact integer string/pipe harmonics (1f, 2f, 3f, 4f, 5f) for sweet, consonant chord voicings.");
    registerHelp(ratio135Btn_,  "Quick Ratio 1:3:5:7:9 (Odd Hollow Clarinet / Square)",
                 "One-click selects the Odd Hollow algorithm at pure odd integer ratios (1f, 3f, 5f, 7f, 9f) for woody, hollow reed & vintage synth-clav tones.");
    registerHelp(ratio124Btn_,  "Quick Ratio 1:2:4:8:12 (Octave & Quint Cathedral Stack)",
                 "One-click aligns upper partials onto pure octave & twelfth multiples (1f, 2f, 4f, 8f, 12f) like tuned undercut mallet bars and organ stops.");
    registerHelp(ratioNatBtn_,  "Quick Ratio NAT (True Physical Resonator Beam)",
                 "Restores the active resonator model's authentic Euler-Bernoulli cantilever beam or wire partial ratios (e.g. 6.27x / 17.55x on Iron Fork).");
    registerHelp(ratioBellBtn_, "Quick Ratio BELL (Stretched Metallic Chime / Bar)",
                 "Configures wide free-bar metallic bell inharmonicity for sparkling tubular chimes, gamelan gongs, and ice-bell electric pianos.");

    setupKnob(inharmonicitySlider_, inharmonicityLabel_, "INHARMONIC", "inharmonicity",
              "Harmonic vs Inharmonic Partial Stretch",
              "Morphs upper partial frequencies continuously! Turn LEFT (100% Harm) to lock partials onto pure integer harmonics (1f, 2f, 3f, 4f, 5f) like strings/pipes; CENTER (Natural) uses true reed/tine beam physics; RIGHT (+100% Bell) stretches into wide metallic tubular bells & gamelan chimes!");
    setupKnob(hammerHardnessSlider_, hammerHardnessLabel_, "HAMMER TIP", "hammerHardness",
              "Hammer Tip Hardness (Attack Overtone Excitation)",
              "Hardness of the hammer felt or pluck edge. Turn LEFT (0%) for plush wool-felt attacks that mute high partials; turn RIGHT (100%) for crisp 90-durometer snap that strongly excites upper overtones.");
    setupKnob(bloomThresholdSlider_, bloomThresholdLabel_, "TOUCH BLOOM", "bloomThreshold",
              "Dynamic Touch Bloom (pp to mf)",
              "Models how softly played notes sound thin and airy before blossoming into full 1f fundamental body on firmer hits. Turn LEFT (0%) for full body at every velocity; turn RIGHT (100%) for wide expressive contrast.");
    setupKnob(tonebarSustainSlider_, tonebarSustainLabel_, "SUSTAIN", "tonebarSustain",
              "Held Fundamental Sustain Time",
              "Controls how many seconds the core fundamental keeps ringing while keys or the sustain pedal are held (or controls electromagnetic bow intensity on 'Bow: E-Flux Magnetic Sustain').");
    setupKnob(releaseTimeSlider_, releaseTimeLabel_, "RELEASE", "releaseTime",
              "Key-Off Damper Release Time",
              "Controls how fast the wool damper pad brakes the reed when you release a key (8 ms tight funk staccato -> 80 ms vintage felt -> 2.20 s dreamy half-damped floating tail).");

    inharmonicityAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "inharmonicity",  inharmonicitySlider_);
    hammerHardnessAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "hammerHardness", hammerHardnessSlider_);
    bloomThresholdAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bloomThreshold", bloomThresholdSlider_);
    tonebarSustainAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "tonebarSustain", tonebarSustainSlider_);
    releaseTimeAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "releaseTime",    releaseTimeSlider_);

    // =========================================================================
    // SECTION 3: MECHANICS & REED SEED (Physical Noises & 88-Reed Randomness)
    // =========================================================================
    reedStyleBox_.addItemList({
        "Balanced Vintage",
        "Quirky Boutique",
        "Road-Worn Tour",
        "Harmonic Pure"
    }, 1);
    addAndMakeVisible(reedStyleBox_);
    reedStyleAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "reedStyle", reedStyleBox_);
    registerHelp(reedStyleBox_, "Reed Randomness Style",
                 "Controls how the Seed customizes all 88 reeds: 'Balanced Vintage' = classic workshop tolerances; 'Quirky Boutique' = colorful per-reed timbre/bark variety while staying tightly in tune; 'Road-Worn Tour' = heavy wear & outlier replacement reeds; 'Harmonic Pure' = subtle modern precision.",
                 "reedStyle");

    reedSeedSlider_.setSliderStyle(juce::Slider::LinearBarVertical);
    reedSeedSlider_.setColour(juce::Slider::trackColourId, juce::Colour(0xFF282018));
    reedSeedSlider_.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFFFD88A));
    addAndMakeVisible(reedSeedSlider_);
    reedSeedAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "reedSeed", reedSeedSlider_);
    registerHelp(reedSeedSlider_, "88-Reed Random Seed (#0001 to #9999)",
                 "Drag up/down or double-click to type any 4-digit seed number. Every seed deterministically builds a unique, 100% repeatable 88-reed instrument with its own solder weights, overtone skew, bark gaps, and wear!",
                 "reedSeed");

    seedPrevBtn_.onClick = [this]() { audioProcessor_.stepReedSeed(-1); visualizer_.repaint(); };
    seedNextBtn_.onClick = [this]() { audioProcessor_.stepReedSeed(+1); visualizer_.repaint(); };
    seedDiceBtn_.onClick = [this]() { audioProcessor_.randomizeReedSeed(); visualizer_.repaint(); };
    seedDiceBtn_.setColour(juce::TextButton::buttonColourId,  juce::Colour(0xFFC88A36));
    seedDiceBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFF14110E));

    addAndMakeVisible(seedPrevBtn_);
    addAndMakeVisible(seedNextBtn_);
    addAndMakeVisible(seedDiceBtn_);
    registerHelp(seedPrevBtn_, "Previous Reed Seed (-)", "Steps backward by 1 seed number to audition another 88-reed setup.");
    registerHelp(seedNextBtn_, "Next Reed Seed (+)", "Steps forward by 1 seed number to audition another 88-reed setup.");
    registerHelp(seedDiceBtn_, "Roll Random Seed (RND)", "Instantly generates a brand-new random 88-reed seed (#0001-#9999) and updates the 88-reed fingerprint graph above!");

    setupKnob(strikePositionSlider_, strikePositionLabel_, "STRIKE POS",   "strikePosition",
              "Hammer / Tangent / Mallet Strike Position",
              "Moves where the exciter strikes along the bar or string! Turn LEFT (Root/Bridge) for harpsichord/clav upper-harmonic bite; CENTER (Classic) for balanced tone; RIGHT (Center Node) to cancel even 2f harmonics for a woody, hollow reed!");
    setupKnob(keyWoodSlider_,      keyWoodLabel_,      "KEY-ON",         "keyWoodLevel",
              "Model-Aware Key-On / Mallet / Tangent Transient",
              "Automatically adapts to the active instrument: wooden keybed thud on Electric Pianos, snappy rubber-tangent click on Clavinet D6, yarn/wood mallet-head puff on Vibraphone & Marimba, thumbnail tap on Kalimba, or airy finger touch on Glass Harmonica!");
    setupKnob(damperNoiseSlider_,  damperNoiseLabel_,  "KEY-OFF",        "damperNoise",
              "Key-Off Damper & String Release Snap",
              "Controls note-off damper felt graze (or signature Hohner Clavinet D6 yarn string-damper 'chk' release snap!) plus sympathetic harp halo -- strictly proportional to remaining vibration energy!");
    setupKnob(pedalNoiseSlider_,   pedalNoiseLabel_,   "PEDAL",          "pedalNoise",
              "Sustain Pedal Push-Rod & 88-Damper Felt Level",
              "Dedicated volume control for the physical sustain-pedal push-rod thump (in DI) and 88-key felt damper-bar lift/drop whoosh (in Acoustic Mic). Set to 0% for completely silent pedaling!");
    setupKnob(unevennessSlider_,   unevennessLabel_,   "SPREAD",         "unevenness",
              "88-Reed Seed Tolerance Spread",
              "How strongly the active Reed Seed (#0001-#9999) differentiates the 88 notes. 0% = uniform concert blueprint; 100% = full vintage note-to-note character in overtones, bark, decay, and tuning.");
    setupKnob(strikeJitterSlider_, strikeJitterLabel_, "HIT VAR",        "strikeJitter",
              "Hit-to-Hit Organic Variation",
              "Adds subtle, natural round-robin micro-variations when pressing the exact same key repeatedly (slight hammer/mallet lateral tracking, felt texture, and sub-cent air drift).");

    strikePositionAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "strikePosition", strikePositionSlider_);
    keyWoodAttach_        = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "keyWoodLevel",   keyWoodSlider_);
    damperNoiseAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "damperNoise",    damperNoiseSlider_);
    pedalNoiseAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pedalNoise",     pedalNoiseSlider_);
    unevennessAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "unevenness",     unevennessSlider_);
    strikeJitterAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "strikeJitter",   strikeJitterSlider_);

    // =========================================================================
    // SECTION 4: ACOUSTIC PIANO MIC (External Mono / Stereo Condenser Capture)
    // =========================================================================
    setupInlineSubLabel(micModeInlineLabel_, "MIC MODE:");
    auto setMicStereoParam = [this](bool stereo) {
        if (auto* param = audioProcessor_.getAPVTS().getParameter("micStereo"))
            param->setValueNotifyingHost(stereo ? 1.0f : 0.0f);
        syncMicModeButtons();
    };
    micMonoBtn_.onClick   = [setMicStereoParam]() { setMicStereoParam(false); };
    micStereoBtn_.onClick = [setMicStereoParam]() { setMicStereoParam(true); };
    addAndMakeVisible(micMonoBtn_);
    addAndMakeVisible(micStereoBtn_);
    registerHelp(micMonoBtn_,   "Mono Center Microphone",
                 "Places a single cardioid studio condenser microphone centered above Middle D for focused, phase-coherent mono acoustic capture of key movements and faint reed chime.");
    registerHelp(micStereoBtn_, "Stereo Spaced Harp Microphones",
                 "Places a matched Left/Right pair of small-diaphragm condensers above the Bass and Treble harp with realistic 0.56 ms acoustic time-of-flight stereo imaging.");

    setupKnob(micLevelSlider_,     micLevelLabel_,     "MIC MIX",        "micLevel",
              "External Acoustic Microphone Mix",
              "Blends in a studio microphone placed outside the electric piano. 0% = pure DI cable only; 25-55% = lush studio DI + Close Mic blend; 85-100% = intimate late-night unplugged electric piano in the room!");
    setupKnob(micMovementsSlider_, micMovementsLabel_, "MOVEMENTS",      "micMovements",
              "Microphone Mechanical Movements",
              "How much physical movement the microphone captures: key felt whispers, moving-reed hammer tap/scrub, wooden keybed thocks, damper release, and sustain-pedal push-rod action.");
    setupKnob(micAirSlider_,       micAirLabel_,       "FAINT REED",     "micAir",
              "Microphone Faint Acoustic Reed Sound",
              "Captures the delicate, silvery, music-box-like unamplified acoustic singing radiated directly into the air by the vibrating metal reeds and tines.");
    setupKnob(micToneSlider_,      micToneLabel_,      "LID / AIR TONE", "micTone",
              "Microphone Lid Position & Tone Tilt",
              "Tilts the microphone tone from warm, woody Under-Lid close placement (-100% Wood) to bright, airy Open-Lid overhead condenser shimmer (+100% Air).");

    micLevelAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micLevel",     micLevelSlider_);
    micMovementsAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micMovements", micMovementsSlider_);
    micAirAttach_       = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micAir",       micAirSlider_);
    micToneAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micTone",      micToneSlider_);

    // =========================================================================
    // SECTION 5: PREAMP, PHASER & TONE EQ (Amp Circuit, 70s Phaser & 3-Band EQ)
    // =========================================================================
    setupInlineSubLabel(preampInlineLabel_, "CIRCUIT:");
    preampModelBox_.addItemList({
        "12AX7 Warm Tube Preamp",
        "Studio JFET Clean Buffer",
        "Suitcase 2x12 Speaker Amp",
        "Vintage Tape & Capstan Wow"
    }, 1);
    addAndMakeVisible(preampModelBox_);
    preampModelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "preampModel", preampModelBox_);
    registerHelp(preampModelBox_, "Analog Preamp, Cabinet & Tape Circuit",
                 "Selects the DI amplifier topology: '12AX7 Warm Tube' for creamy triode harmonics, 'Studio JFET Clean' for wide 80s transient sparkle, 'Suitcase 2x12 Speaker Amp' for paper-cone punch, or 'Vintage Tape & Capstan Wow' for warm ferric tape compression and organic pitch wow/flutter!",
                 "preampModel");

    setupKnob(preampDriveSlider_, preampDriveLabel_, "AMP DRIVE", "preampDrive",
              "Preamp Saturation & Overdrive (Adds Harmonics)",
              "Drives the selected amp/tape circuit from clean headroom (0-20%) into warm even/odd harmonic saturation (30-60%) and gritty soul crunch (65-100%) -- also deepens tape wow/flutter when Vintage Tape is selected.");
    setupKnob(phaserMixSlider_,   phaserMixLabel_,   "PHASER",    "phaserMix",
              "70s 4-Stage Optical Phaser",
              "Blends in a lush 1970s 4-stage analog optical all-pass phaser with warm stereo notch movement -- iconic for neo-soul, psychedelic funk, and floating electric piano pads.");
    setupKnob(bassBoostSlider_,   bassBoostLabel_,   "BASS",      "bassBoost",
              "Bass Shelf EQ (115 Hz)",
              "Boosts or cuts low-end fundamental warmth (+/- 11 dB at 115 Hz). Watch the amber spectral curve in the center analyzer tilt as you adjust!");
    setupKnob(midEqSlider_,       midEqLabel_,       "MID BITE",  "midEq",
              "Midrange Bark Bell EQ (850 Hz)",
              "Focused peaking EQ (+/- 9.5 dB at 850 Hz) right on the electric piano growl & 2f-4f harmonic region.");
    setupKnob(bellTrebleSlider_,  bellTrebleLabel_,  "TREBLE",    "bellTreble",
              "Bell Treble Shelf EQ (2.8 kHz)",
              "Shapes high-frequency air and upper inharmonic bell presence (+/- 11 dB).");

    preampDriveAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "preampDrive", preampDriveSlider_);
    phaserMixAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "phaserMix",   phaserMixSlider_);
    bassBoostAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bassBoost",   bassBoostSlider_);
    midEqAttach_       = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "midEq",       midEqSlider_);
    bellTrebleAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bellTreble",  bellTrebleSlider_);

    // =========================================================================
    // SECTION 6: TREMOLO, CHORUS & SPACE (Quick Mode Buttons + 5 Knobs)
    // =========================================================================
    auto applyTremPreset = [this](float depth, float stereoPan) {
        if (auto* pDepth = audioProcessor_.getAPVTS().getParameter("vibDepth"))
            pDepth->setValueNotifyingHost(pDepth->convertTo0to1(depth));
        if (auto* pPan = audioProcessor_.getAPVTS().getParameter("vibStereo"))
            pPan->setValueNotifyingHost(pPan->convertTo0to1(stereoPan));
    };
    tremOffBtn_.onClick      = [applyTremPreset]() { applyTremPreset(0.0f, 0.90f); };
    tremMonoBtn_.onClick     = [this, applyTremPreset]() {
        float curD = *audioProcessor_.getAPVTS().getRawParameterValue("vibDepth");
        applyTremPreset(curD < 0.05f ? 0.34f : curD, 0.0f);
    };
    tremSuitcaseBtn_.onClick = [this, applyTremPreset]() {
        float curD = *audioProcessor_.getAPVTS().getRawParameterValue("vibDepth");
        applyTremPreset(curD < 0.05f ? 0.45f : curD, 1.0f);
    };
    addAndMakeVisible(tremOffBtn_);
    addAndMakeVisible(tremMonoBtn_);
    addAndMakeVisible(tremSuitcaseBtn_);
    registerHelp(tremOffBtn_,      "Tremolo Off Shortcut", "Bypasses tremolo/auto-pan modulation (sets Trem Depth to 0%).");
    registerHelp(tremMonoBtn_,     "Classic Mono Tremolo Shortcut", "Configures authentic 200A-style mono volume tremolo (Auto-Pan = 0%).");
    registerHelp(tremSuitcaseBtn_, "Suitcase Stereo Auto-Pan Shortcut", "Configures wide Suitcase dual-baffle incandescent lamp stereo auto-panning (Auto-Pan = 100%).");

    setupKnob(vibRateSlider_,   vibRateLabel_,   "SPEED",    "vibRate",
              "Tremolo / Auto-Pan Speed",
              "Modulation rate in Hz (0.2 Hz slow drift up to 14.0 Hz fast vintage shimmer) for the incandescent lamp optocoupler circuit.");
    setupKnob(vibDepthSlider_,  vibDepthLabel_,  "DEPTH",    "vibDepth",
              "Tremolo / Auto-Pan Depth",
              "Intensity of the warm filament-smoothed volume tremolo or stereo auto-panning modulation (0% = Off).");
    setupKnob(vibStereoSlider_, vibStereoLabel_, "AUTO-PAN", "vibStereo",
              "Mono Tremolo vs Stereo Auto-Pan",
              "At 0% both speakers pulse together (classic 200A mono tremolo); at 100% sound glides smoothly left-to-right between speakers (Suitcase stereo vibrato).");
    setupKnob(chorusMixSlider_, chorusMixLabel_, "CHORUS",   "chorusMix",
              "Analog BBD Stereo Chorus",
              "Blends in a warm late-1970s stereo bucket-brigade analog chorus for lush 80s LA studio width and dreamy detuned shimmer.");
    setupKnob(roomMixSlider_,   roomMixLabel_,   "REVERB",   "roomMix",
              "Studio Room & Spring Ambience",
              "Places both the electric piano amplifier and the external Acoustic Piano Microphone inside a warm studio room & vintage spring reverb space.");

    vibRateAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibRate",   vibRateSlider_);
    vibDepthAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibDepth",  vibDepthSlider_);
    vibStereoAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibStereo", vibStereoSlider_);
    chorusMixAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "chorusMix", chorusMixSlider_);
    roomMixAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "roomMix",   roomMixSlider_);

    syncMicModeButtons();

    setSize(1280, 812);
    startTimerHz(30);
}

FluxHarpAudioProcessorEditor::~FluxHarpAudioProcessorEditor()
{
    stopTimer();
    tooltipWindow_.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void FluxHarpAudioProcessorEditor::registerHelp(juce::Component& comp,
                                                const juce::String& helpTitle,
                                                const juce::String& helpBody,
                                                const juce::String& paramId)
{
    helpMap_[&comp] = { helpTitle, helpBody, paramId };

    if (auto* tipClient = dynamic_cast<juce::SettableTooltipClient*>(&comp))
        tipClient->setTooltip(helpTitle + ": " + helpBody);
}

void FluxHarpAudioProcessorEditor::setupKnob(juce::Slider& slider,
                                             juce::Label& label,
                                             const juce::String& name,
                                             const juce::String& paramId,
                                             const juce::String& helpTitle,
                                             const juce::String& helpBody)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
    addAndMakeVisible(slider);

    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(10.5f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xFFEBDAC0));
    addAndMakeVisible(label);

    registerHelp(slider, helpTitle, helpBody, paramId);
    registerHelp(label,  helpTitle, helpBody, paramId);
}

void FluxHarpAudioProcessorEditor::syncMicModeButtons()
{
    bool isStereo = (*audioProcessor_.getAPVTS().getRawParameterValue("micStereo") > 0.5f);
    lastSyncedStereoMic_ = isStereo;

    auto activeBg   = juce::Colour(0xFF52B788);
    auto activeFg   = juce::Colour(0xFF0E1511);
    auto inactiveBg = juce::Colour(0xFF221E1A);
    auto inactiveFg = juce::Colour(0xFFD8C7AE);

    micMonoBtn_.setColour(juce::TextButton::buttonColourId,  !isStereo ? activeBg : inactiveBg);
    micMonoBtn_.setColour(juce::TextButton::textColourOffId, !isStereo ? activeFg : inactiveFg);

    micStereoBtn_.setColour(juce::TextButton::buttonColourId,  isStereo ? activeBg : inactiveBg);
    micStereoBtn_.setColour(juce::TextButton::textColourOffId, isStereo ? activeFg : inactiveFg);

    micMonoBtn_.repaint();
    micStereoBtn_.repaint();
}

void FluxHarpAudioProcessorEditor::updateHoverInspector()
{
    const juce::Component* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
    while (c != nullptr)
    {
        auto it = helpMap_.find(c);
        if (it != helpMap_.end())
        {
            const auto& entry = it->second;
            visualizer_.setHoveredParam(entry.paramId);

            juce::String valBadge;
            if (entry.paramId.isNotEmpty())
            {
                if (auto* p = audioProcessor_.getAPVTS().getParameter(entry.paramId))
                    valBadge = "  [" + p->getCurrentValueAsText() + "]";
            }

            juce::String formatted = "> " + entry.title.toUpperCase() + valBadge + "  --  " + entry.description;
            if (helpBarLabel_.getText() != formatted)
                helpBarLabel_.setText(formatted, juce::dontSendNotification);
            return;
        }
        c = c->getParentComponent();
    }

    visualizer_.setHoveredParam({});
    if (helpBarLabel_.getText() != defaultHelpText_)
        helpBarLabel_.setText(defaultHelpText_, juce::dontSendNotification);
}

void FluxHarpAudioProcessorEditor::timerCallback()
{
    int curProg = audioProcessor_.getCurrentProgram();
    if (curProg != lastSyncedProgram_)
    {
        lastSyncedProgram_ = curProg;
        presetBox_.setSelectedId(curProg + 1, juce::dontSendNotification);
    }

    bool isStereo = (*audioProcessor_.getAPVTS().getRawParameterValue("micStereo") > 0.5f);
    if (isStereo != lastSyncedStereoMic_)
        syncMicModeButtons();

    // Highlight active Tremolo shortcut pill dynamically
    float vDepth = *audioProcessor_.getAPVTS().getRawParameterValue("vibDepth");
    float vPan   = *audioProcessor_.getAPVTS().getRawParameterValue("vibStereo");
    auto cyanOn  = juce::Colour(0xFF5BC0BE);
    auto darkOff = juce::Colour(0xFF221E1A);
    tremOffBtn_.setColour(juce::TextButton::buttonColourId,      (vDepth < 0.01f) ? cyanOn : darkOff);
    tremOffBtn_.setColour(juce::TextButton::textColourOffId,     (vDepth < 0.01f) ? juce::Colour(0xFF0E1415) : juce::Colour(0xFFD8C7AE));
    tremMonoBtn_.setColour(juce::TextButton::buttonColourId,     (vDepth >= 0.01f && vPan < 0.25f) ? cyanOn : darkOff);
    tremMonoBtn_.setColour(juce::TextButton::textColourOffId,    (vDepth >= 0.01f && vPan < 0.25f) ? juce::Colour(0xFF0E1415) : juce::Colour(0xFFD8C7AE));
    tremSuitcaseBtn_.setColour(juce::TextButton::buttonColourId, (vDepth >= 0.01f && vPan >= 0.25f) ? cyanOn : darkOff);
    tremSuitcaseBtn_.setColour(juce::TextButton::textColourOffId,(vDepth >= 0.01f && vPan >= 0.25f) ? juce::Colour(0xFF0E1415) : juce::Colour(0xFFD8C7AE));

    // Highlight active Quick Inharmonic Ratio pill dynamically
    int curAlgo = static_cast<int>(std::round(*audioProcessor_.getAPVTS().getRawParameterValue("inharmAlgo")));
    float curInh = *audioProcessor_.getAPVTS().getRawParameterValue("inharmonicity");
    auto amberOn = juce::Colour(0xFFF4A261);
    auto setPillState = [&](juce::TextButton& btn, bool active) {
        btn.setColour(juce::TextButton::buttonColourId,  active ? amberOn : darkOff);
        btn.setColour(juce::TextButton::textColourOffId, active ? juce::Colour(0xFF14100C) : juce::Colour(0xFFD8C7AE));
    };
    setPillState(ratio123Btn_,  (curAlgo == 0 || curAlgo == 1) && curInh < 0.05f);
    setPillState(ratio135Btn_,  curAlgo == 5 && curInh < 0.08f);
    setPillState(ratio124Btn_,  curAlgo == 4 && std::abs(curInh - 0.50f) < 0.08f);
    setPillState(ratioNatBtn_,  curAlgo == 0 && std::abs(curInh - 0.50f) < 0.05f);
    setPillState(ratioBellBtn_, curInh > 0.75f);

    updateHoverInspector();
    visualizer_.repaint();
}

void FluxHarpAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient bgGrad(juce::Colour(0xFF1D1915), 0.0f, 0.0f,
                                juce::Colour(0xFF100E0C), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Top Master Header Bar
    auto topBar = bounds.removeFromTop(54.0f);
    g.setColour(juce::Colour(0xFF261F18));
    g.fillRect(topBar);
    g.setColour(juce::Colour(0xFFC88A36));
    g.fillRect(0.0f, topBar.getBottom() - 2.0f, static_cast<float>(getWidth()), 2.0f);

    g.setColour(juce::Colour(0xFFFFD88A));
    g.setFont(juce::Font(22.0f, juce::Font::bold));
    g.drawText("FLUXHARP", 16, 7, 140, 26, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xFF7AE582));
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText("v0.6.1", 142, 11, 54, 20, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xFFBBA78C));
    g.setFont(juce::Font(10.5f, juce::Font::plain));
    g.drawText("PHYSICAL REED, PM BELL & HARMONIC SYNTH", 16, 31, 260, 18, juce::Justification::centredLeft);

    // Dedicated Hover Explanation Inspector Card
    juce::Rectangle<float> helpBox(12.0f, 254.0f, static_cast<float>(getWidth()) - 24.0f, 30.0f);
    g.setColour(juce::Colour(0xFF1C1712));
    g.fillRoundedRectangle(helpBox, 5.0f);
    g.setColour(juce::Colour(0xFF705634));
    g.drawRoundedRectangle(helpBox, 5.0f, 1.2f);

    // Draw Dual Horizontal Strip Cards (PM Tone/Bell Layer + Velocity Response Matrix)
    auto drawRibbonCard = [&](juce::Rectangle<float> box,
                              const juce::String& title,
                              const juce::String& subtitle,
                              juce::Colour accentCol)
    {
        g.setColour(juce::Colour(0xFF171411));
        g.fillRoundedRectangle(box, 6.5f);
        g.setColour(juce::Colour(0xFF3E3326));
        g.drawRoundedRectangle(box, 6.5f, 1.25f);

        auto titleRect = box.removeFromTop(21.0f);
        g.setColour(juce::Colour(0xFF251E17));
        g.fillRoundedRectangle(titleRect.getX() + 1.0f, titleRect.getY() + 1.0f,
                               titleRect.getWidth() - 2.0f, titleRect.getHeight(), 5.5f);

        g.setColour(accentCol);
        g.fillRoundedRectangle(titleRect.getX() + 7.0f, titleRect.getY() + 4.5f, 3.5f, 12.0f, 1.5f);
        g.setFont(juce::Font(11.0f, juce::Font::bold));
        g.drawText(title, titleRect.withTrimmedLeft(16.0f).withTrimmedRight(8.0f), juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xFFA7957E));
        g.setFont(juce::Font(9.6f, juce::Font::plain));
        g.drawText(subtitle, titleRect.reduced(10.0f, 0.0f), juce::Justification::centredRight);
    };

    float wTotal = static_cast<float>(getWidth()) - 24.0f;
    float halfW  = (wTotal - 12.0f) * 0.5f;
    drawRibbonCard({ 12.0f, 290.0f, halfW, 66.0f },
                   "PM TONE & BELL LAYER (FM-STYLE)",
                   "Mixable 2-Op Phase Modulation",
                   juce::Colour(0xFF38BDF8));
    drawRibbonCard({ 12.0f + halfW + 12.0f, 290.0f, halfW, 66.0f },
                   "VELOCITY TOUCH & MAPPING MATRIX",
                   "Curve & Per-Parameter Velocity Depth",
                   juce::Colour(0xFFF48C06));

    // Draw 6 Clean, Equal-Width Logical Sections (3 Columns x 2 Rows)
    auto drawSectionCard = [&](juce::Rectangle<float> box,
                               const juce::String& title,
                               const juce::String& subtitle,
                               juce::Colour accentCol)
    {
        g.setColour(juce::Colour(0xFF171411));
        g.fillRoundedRectangle(box, 7.0f);
        g.setColour(juce::Colour(0xFF3E3326));
        g.drawRoundedRectangle(box, 7.0f, 1.3f);

        // Title Row (top 23 px)
        auto titleRect = box.removeFromTop(23.0f);
        g.setColour(juce::Colour(0xFF251E17));
        g.fillRoundedRectangle(titleRect.getX() + 1.0f, titleRect.getY() + 1.0f,
                               titleRect.getWidth() - 2.0f, titleRect.getHeight(), 6.0f);

        // Colored left accent pill
        g.setColour(accentCol);
        g.fillRoundedRectangle(titleRect.getX() + 7.0f, titleRect.getY() + 5.0f, 3.5f, 13.0f, 1.5f);

        g.setFont(juce::Font(11.5f, juce::Font::bold));
        g.drawText(title, titleRect.withTrimmedLeft(16.0f).withTrimmedRight(8.0f), juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xFFA7957E));
        g.setFont(juce::Font(10.0f, juce::Font::plain));
        g.drawText(subtitle, titleRect.reduced(10.0f, 0.0f), juce::Justification::centredRight);

        // Sub-header shelf background (next 28 px, where card-specific dropdowns/buttons live cleanly!)
        auto subShelf = box.removeFromTop(28.0f).reduced(2.0f, 0.0f);
        g.setColour(juce::Colour(0xFF13100E));
        g.fillRect(subShelf);
        g.setColour(juce::Colour(0xFF2B231B));
        g.drawHorizontalLine(static_cast<int>(subShelf.getBottom()), subShelf.getX(), subShelf.getRight());
    };

    float colW = (wTotal - 24.0f) / 3.0f;
    float x1 = 12.0f;
    float x2 = x1 + colW + 12.0f;
    float x3 = x2 + colW + 12.0f;

    float row1Y = 364.0f;
    float row2Y = 587.0f;
    float cardH = 213.0f;

    drawSectionCard({ x1, row1Y, colW, cardH }, "1. REED, PICKUP & BELL",    "16 Models | Bell Decay",       juce::Colour(0xFFE5A93C));
    drawSectionCard({ x2, row1Y, colW, cardH }, "2. INHARMONICS & ENVELOPE", "Ratios | Sustain | Release",   juce::Colour(0xFFF4A261));
    drawSectionCard({ x3, row1Y, colW, cardH }, "3. ACTION, PEDAL & SEED",   "Strike | Pedal | 88-Seed",     juce::Colour(0xFFE9C46A));

    drawSectionCard({ x1, row2Y, colW, cardH }, "4. ACOUSTIC PIANO MIC",     "Room & Movement Mic",          juce::Colour(0xFF52B788));
    drawSectionCard({ x2, row2Y, colW, cardH }, "5. PREAMP, PHASER & EQ",    "Amp | Phaser | 3-Band EQ",     juce::Colour(0xFFE76F51));
    drawSectionCard({ x3, row2Y, colW, cardH }, "6. TREMOLO, CHORUS & SPACE","Motion & Reverb",              juce::Colour(0xFF5BC0BE));
}

void FluxHarpAudioProcessorEditor::resized()
{
    // Top Header Bar (1280 px wide)
    presetTopLabel_.setBounds(280, 4, 260, 14);
    prevPresetBtn_.setBounds(280, 19, 26, 26);
    presetBox_.setBounds(309, 19, 360, 26);
    nextPresetBtn_.setBounds(672, 19, 26, 26);

    stereoWidthTopLabel_.setBounds(718, 4, 175, 14);
    stereoWidthSlider_.setBounds(714, 19, 196, 26);

    masterTrimTopLabel_.setBounds(930, 4, 185, 14);
    masterTrimSlider_.setBounds(926, 19, 210, 26);

    panicBtn_.setBounds(1156, 17, 108, 28);

    // Middle 3-Panel Visualizer & Live Hover Inspector Bar
    visualizer_.setBounds(12, 58, getWidth() - 24, 192);
    helpBarLabel_.setBounds(22, 254, getWidth() - 44, 30);

    float wTotal = static_cast<float>(getWidth()) - 24.0f;
    float halfW  = (wTotal - 12.0f) * 0.5f;

    // Dual Horizontal Ribbon: Left = PM Tone/Bell Layer, Right = Velocity Touch & Mapping Matrix
    {
        juce::Rectangle<float> pmBody(12.0f, 312.0f, halfW, 42.0f);
        auto r = pmBody.reduced(10.0f, 8.0f);
        pmRatioInlineLabel_.setBounds(r.removeFromLeft(44.0f).toNearestInt());
        pmRatioBox_.setBounds(r.removeFromLeft(144.0f).toNearestInt());
        r.removeFromLeft(10.0f);
        pmMixInlineLabel_.setBounds(r.removeFromLeft(50.0f).toNearestInt());
        pmMixSlider_.setBounds(r.removeFromLeft(146.0f).toNearestInt());
        r.removeFromLeft(10.0f);
        pmIndexInlineLabel_.setBounds(r.removeFromLeft(54.0f).toNearestInt());
        pmIndexSlider_.setBounds(r.toNearestInt());
    }
    {
        juce::Rectangle<float> velBody(12.0f + halfW + 12.0f, 312.0f, halfW, 42.0f);
        auto r = velBody.reduced(10.0f, 3.0f);
        touchBox_.setBounds(r.removeFromLeft(134.0f).reduced(0.0f, 5.0f).toNearestInt());
        r.removeFromLeft(8.0f);

        juce::Slider* vSliders[4] = { &velLevelSlider_, &velToneSlider_, &velBellSlider_, &velActionSlider_ };
        juce::Label*  vLabels[4]  = { &velLevelLabel_,  &velToneLabel_,  &velBellLabel_,  &velActionLabel_ };
        float cellW = (r.getWidth() - 15.0f) / 4.0f;
        for (int i = 0; i < 4; ++i)
        {
            auto cell = r.removeFromLeft(cellW);
            vLabels[i]->setBounds(cell.removeFromTop(13.0f).toNearestInt());
            vSliders[i]->setBounds(cell.reduced(0.0f, 1.0f).toNearestInt());
            if (i < 3)
                r.removeFromLeft(5.0f);
        }
    }

    // 3x2 Card Grid
    float colW = (wTotal - 24.0f) / 3.0f;
    float x1 = 12.0f;
    float x2 = x1 + colW + 12.0f;
    float x3 = x2 + colW + 12.0f;

    float row1Y = 364.0f;
    float row2Y = 587.0f;
    float cardH = 213.0f;

    auto layoutCardKnobs = [](juce::Rectangle<float> cardBox,
                              juce::Slider** sliders,
                              juce::Label** labels,
                              int count)
    {
        auto inner = cardBox.withTrimmedTop(55.0f).reduced(5.0f, 4.0f);
        float w = inner.getWidth() / static_cast<float>(count);
        for (int i = 0; i < count; ++i)
        {
            auto col = inner.removeFromLeft(w);
            labels[i]->setBounds(col.removeFromTop(18.0f).toNearestInt());
            sliders[i]->setBounds(col.toNearestInt());
        }
    };

    // Card 1: Reed, Pickup & Bell (16 Models + 7 Pickups + 5 Knobs)
    {
        juce::Rectangle<float> box(x1, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        float halfShelf = (shelf.getWidth() - 6.0f) * 0.5f;
        modelBox_.setBounds(shelf.removeFromLeft(halfShelf + 14.0f).toNearestInt());
        shelf.removeFromLeft(6.0f);
        pickupBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[5] = { &pickupDistanceSlider_, &pickupSymmetrySlider_, &coilInductanceSlider_, &chimeLevelSlider_, &bellDecaySlider_ };
        juce::Label*  l[5] = { &pickupDistanceLabel_,  &pickupSymmetryLabel_,  &coilInductanceLabel_,  &chimeLevelLabel_,  &bellDecayLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }

    // Card 2: Inharmonics & Envelope (Inharm Algo Dropdown + 5 Quick Ratio Pills + 5 Knobs!)
    {
        juce::Rectangle<float> box(x2, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        inharmAlgoBox_.setBounds(shelf.removeFromLeft(156.0f).toNearestInt());
        shelf.removeFromLeft(6.0f);

        juce::TextButton* pills[5] = { &ratio123Btn_, &ratio135Btn_, &ratio124Btn_, &ratioNatBtn_, &ratioBellBtn_ };
        float pillW = (shelf.getWidth() - 12.0f) / 5.0f;
        for (int i = 0; i < 5; ++i)
        {
            pills[i]->setBounds(shelf.removeFromLeft(pillW).toNearestInt());
            if (i < 4)
                shelf.removeFromLeft(3.0f);
        }

        juce::Slider* s[5] = { &inharmonicitySlider_, &hammerHardnessSlider_, &bloomThresholdSlider_, &tonebarSustainSlider_, &releaseTimeSlider_ };
        juce::Label*  l[5] = { &inharmonicityLabel_,  &hammerHardnessLabel_,  &bloomThresholdLabel_,  &tonebarSustainLabel_,  &releaseTimeLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }

    // Card 3: Strike, Action & Reed Seed (5 Knobs including STRIKE POS!)
    {
        juce::Rectangle<float> box(x3, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        seedDiceBtn_.setBounds(shelf.removeFromRight(46.0f).toNearestInt());
        shelf.removeFromRight(4.0f);
        seedNextBtn_.setBounds(shelf.removeFromRight(22.0f).toNearestInt());
        shelf.removeFromRight(2.0f);
        reedSeedSlider_.setBounds(shelf.removeFromRight(66.0f).toNearestInt());
        shelf.removeFromRight(2.0f);
        seedPrevBtn_.setBounds(shelf.removeFromRight(22.0f).toNearestInt());
        shelf.removeFromRight(6.0f);
        reedStyleBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[6] = { &strikePositionSlider_, &keyWoodSlider_, &damperNoiseSlider_, &pedalNoiseSlider_, &unevennessSlider_, &strikeJitterSlider_ };
        juce::Label*  l[6] = { &strikePositionLabel_,  &keyWoodLabel_,  &damperNoiseLabel_,  &pedalNoiseLabel_,  &unevennessLabel_,  &strikeJitterLabel_ };
        layoutCardKnobs(box, s, l, 6);
    }

    // Card 4: Acoustic Piano Mic (4 Knobs)
    {
        juce::Rectangle<float> box(x1, row2Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        micModeInlineLabel_.setBounds(shelf.removeFromLeft(68.0f).toNearestInt());
        float btnW = (shelf.getWidth() - 6.0f) * 0.5f;
        micMonoBtn_.setBounds(shelf.removeFromLeft(btnW).toNearestInt());
        shelf.removeFromLeft(6.0f);
        micStereoBtn_.setBounds(shelf.toNearestInt());

        juce::Slider* s[4] = { &micLevelSlider_, &micMovementsSlider_, &micAirSlider_, &micToneSlider_ };
        juce::Label*  l[4] = { &micLevelLabel_,  &micMovementsLabel_,  &micAirLabel_,  &micToneLabel_ };
        layoutCardKnobs(box, s, l, 4);
    }

    // Card 5: Preamp, Phaser & Tone EQ (5 Knobs including PHASER!)
    {
        juce::Rectangle<float> box(x2, row2Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        preampInlineLabel_.setBounds(shelf.removeFromLeft(58.0f).toNearestInt());
        preampModelBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[5] = { &preampDriveSlider_, &phaserMixSlider_, &bassBoostSlider_, &midEqSlider_, &bellTrebleSlider_ };
        juce::Label*  l[5] = { &preampDriveLabel_,  &phaserMixLabel_,  &bassBoostLabel_,  &midEqLabel_,  &bellTrebleLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }

    // Card 6: Tremolo, Chorus & Space
    {
        juce::Rectangle<float> box(x3, row2Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        float pillW = (shelf.getWidth() - 12.0f) / 3.0f;
        tremOffBtn_.setBounds(shelf.removeFromLeft(pillW).toNearestInt());
        shelf.removeFromLeft(6.0f);
        tremMonoBtn_.setBounds(shelf.removeFromLeft(pillW).toNearestInt());
        shelf.removeFromLeft(6.0f);
        tremSuitcaseBtn_.setBounds(shelf.toNearestInt());

        juce::Slider* s[5] = { &vibRateSlider_, &vibDepthSlider_, &vibStereoSlider_, &chorusMixSlider_, &roomMixSlider_ };
        juce::Label*  l[5] = { &vibRateLabel_,  &vibDepthLabel_,  &vibStereoLabel_,  &chorusMixLabel_,  &roomMixLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }
}
