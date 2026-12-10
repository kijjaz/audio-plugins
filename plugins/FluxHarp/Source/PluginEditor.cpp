#include "PluginEditor.h"

FluxHarpAudioProcessorEditor::FluxHarpAudioProcessorEditor(FluxHarpAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      visualizer_(p.getEngine())
{
    setLookAndFeel(&lookAndFeel_);
    tooltipWindow_.setLookAndFeel(&lookAndFeel_);

    addAndMakeVisible(visualizer_);
    defaultHelpText_ = "HOVER OVER ANY CONTROL FOR EXPLANATION & PARTIAL HIGHLIGHT  •  Center graph shows live Harmonics (1f..5f) vs Inharmonic Bell Partials & Decay";
    registerHelp(visualizer_,
                 "Reed Cross-Section • Harmonics/Overtones/Inharmonics Analyzer • 88-Key Audition",
                 "Left: live reed motion, strike point & pickup waveform. Center: real-time Harmonic (1f..5f) vs Inharmonic Bell Partial ratios, filter curve & Bell Decay tails (reacts as you turn knobs!). Right: 88-Reed Seed & clickable keys (Shift+Click = hold sustain).");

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
    registerHelp(presetBox_, "Sound Preset Browser",
                 "Choose from 36 calibrated sound styles spanning vintage tines, solder reeds, CP-80 Electric Grand wires, DX Crystal FM-Flux tines, Kalimba gourd lamellas, infinite E-Flux Magnetic Bow pads, 70s Phaser, and Lo-Fi Tape Wow (all at 0.0 dB unity trim).");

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
    // SECTION 1: REED, PICKUP & BELL (Core Resonator, Pickup & Bell Decay)
    // =========================================================================
    modelBox_.addItemList({
        "Reed: Iron Fork (73 Tine)",
        "Reed: Bell Dyno (LA Tine)",
        "Reed: Amber 200A (Solder)",
        "Reed: Velvet 140B (Vintage)",
        "Reed: Dual Flux (Billet)",
        "Reed: Sticky Pad (Pianet)",
        "Reed: Clav-Tine (Tangent)",
        "Reed: Glass Celeste (Alloy)",
        "Wire: Electric Grand (CP)",
        "Flux: Crystal FM-Tine (DX)",
        "Pluck: Kalimba Gourd & Buzz",
        "Bow: E-Flux Magnetic Sustain"
    }, 1);
    addAndMakeVisible(modelBox_);
    modelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "model", modelBox_);
    registerHelp(modelBox_, "Physical Resonator Model (12 Styles)",
                 "Selects the vibrating element: classic tines & reeds (Iron Fork, Bell Dyno, Amber 200A, Velvet 140B, Sticky Pad, Clav-Tine, Glass Celeste), harmonic CP Electric Grand wire-bars, DX-style Crystal FM-Flux tines, thumb-plucked Kalimba gourd lamellas, or infinite E-Flux Magnetic Bow sustain!",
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
              "Pickup Gap (Nonlinear Bark Harmonics)",
              "Distance in mm between resonator tip and pickup. Turn LEFT (0.4 mm) to boost nonlinear 2f–5f bark harmonics and growl on hard hits; turn RIGHT (3.0 mm) for pure, glassy fundamental + bell clarity.");
    setupKnob(pickupSymmetrySlider_, pickupSymmetryLabel_, "BODY / OCT", "pickupSymmetry",
              "Pickup Symmetry (1f Fundamental vs 2f Octave)",
              "Shifts pickup alignment. Turn LEFT (0%) to boost the even 2f octave harmonic for a woody, hollow tone; turn RIGHT (100%) to maximize deep 1f fundamental body (watch 1f vs 2f in the center graph!).");
    setupKnob(coilInductanceSlider_, coilInductanceLabel_, "WARMTH", "coilInductance",
              "Pickup Warmth (High-Overtone Roll-off)",
              "Models pickup coil inductance (amber filter curve in the center analyzer). Turn LEFT (0%) for open studio sparkle; turn RIGHT (100%) for warm vintage high-overtone roll-off.");
    setupKnob(chimeLevelSlider_, chimeLevelLabel_, "BELL CHIME", "chimeLevel",
              "Upper Overtone & Bell Chime Level",
              "Controls the initial loudness of upper overtones, metallic bell partials, Crystal FM sidebands, or Kalimba buzz-ring shimmer when a key is struck.");
    setupKnob(bellDecaySlider_, bellDecayLabel_, "BELL DECAY", "bellDecay",
              "Independent Bell & Overtone Decay Time (10 ms – 6.0 s)",
              "Controls how long upper overtone/bell partials keep ringing independently of the fundamental! Short (10–35 ms) = dry woody neo-soul knock; Medium (120–300 ms) = classic tine 'tink'; Long (1–6 s) = shimmering vibraphone, music-box & crystal bell tails!");

    pickupDistanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupDistance", pickupDistanceSlider_);
    pickupSymmetryAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupSymmetry", pickupSymmetrySlider_);
    coilInductanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "coilInductance", coilInductanceSlider_);
    chimeLevelAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "chimeLevel",     chimeLevelSlider_);
    bellDecayAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bellDecay",      bellDecaySlider_);

    // =========================================================================
    // SECTION 2: HARMONICS & ENVELOPE (Inharmonicity, Attack, Sustain, Release)
    // =========================================================================
    setupInlineSubLabel(touchInlineLabel_, "VELOCITY:");
    touchBox_.addItemList({
        "Light Touch (Easy Bark)",
        "Natural Touch (Balanced)",
        "Heavy Touch (Weighted 88)",
        "Delicate pp (Soft Action)",
        "Firm Punchy (Fast Bark)"
    }, 1);
    addAndMakeVisible(touchBox_);
    touchAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "velCurve", touchBox_);
    registerHelp(touchBox_, "Keyboard Velocity Curve",
                 "Shapes how your MIDI keyboard velocity drives BOTH reed loudness/bark AND key-on mechanical noises. Use 'Delicate pp' for whisper-quiet soft notes, 'Heavy' for weighted hammer keyboards, or 'Light/Firm' for unweighted synth keys.",
                 "velCurve");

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
    registerHelp(seedDiceBtn_, "Roll Random Seed (RND)", "Instantly generates a brand-new random 88-reed seed (#0001–#9999) and updates the 88-reed fingerprint graph above!");

    setupKnob(strikePositionSlider_, strikePositionLabel_, "STRIKE POS",   "strikePosition",
              "Hammer / Pluck Strike Position (Root vs Center Node)",
              "Moves where the hammer strikes along the resonator! Turn LEFT (100% Root) for sharp clav/koto upper-harmonic bite near the bridge; CENTER (Classic) for balanced EP tone; RIGHT (+100% Node) to cancel even 2f harmonics for a woody, hollow clarinet-like reed!");
    setupKnob(keyWoodSlider_,      keyWoodLabel_,      "KEY-ON THUD",    "keyWoodLevel",
              "Key-On Wooden Thud",
              "Volume of the physical wooden keystick bottoming into the pine keybed and front-rail felt on note attack (automatically scales softly at light velocities and firmer on hard hits).");
    setupKnob(damperNoiseSlider_,  damperNoiseLabel_,  "KEY-OFF DAMPER", "damperNoise",
              "Key-Off Damper Felt & Harp Halo",
              "Controls sympathetic 88-key harp resonance and the subtle felt-on-metal graze when releasing a vibrating reed (automatically silent if the note has already faded out!).");
    setupKnob(unevennessSlider_,   unevennessLabel_,   "REED SPREAD",    "unevenness",
              "88-Reed Seed Tolerance Spread",
              "How strongly the active Reed Seed (#0001–#9999) differentiates the 88 reeds. 0% = uniform factory blueprint; 100% = full vintage reed-to-reed character in overtones, bark, decay, and tuning.");
    setupKnob(strikeJitterSlider_, strikeJitterLabel_, "HIT VARIATION",  "strikeJitter",
              "Hit-to-Hit Organic Variation",
              "Adds subtle, natural round-robin micro-variations when pressing the exact same key repeatedly (slight hammer lateral tracking, felt patch texture, and sub-cent reed air drift).");

    strikePositionAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "strikePosition", strikePositionSlider_);
    keyWoodAttach_        = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "keyWoodLevel",   keyWoodSlider_);
    damperNoiseAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "damperNoise",    damperNoiseSlider_);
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
              "Blends in a studio microphone placed outside the electric piano. 0% = pure DI cable only; 25–55% = lush studio DI + Close Mic blend; 85–100% = intimate late-night unplugged electric piano in the room!");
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
              "Drives the selected amp/tape circuit from clean headroom (0–20%) into warm even/odd harmonic saturation (30–60%) and gritty soul crunch (65–100%) — also deepens tape wow/flutter when Vintage Tape is selected.");
    setupKnob(phaserMixSlider_,   phaserMixLabel_,   "PHASER",    "phaserMix",
              "70s 4-Stage Optical Phaser",
              "Blends in a lush 1970s 4-stage analog optical all-pass phaser with warm stereo notch movement — iconic for neo-soul, psychedelic funk, and floating electric piano pads.");
    setupKnob(bassBoostSlider_,   bassBoostLabel_,   "BASS",      "bassBoost",
              "Bass Shelf EQ (115 Hz)",
              "Boosts or cuts low-end fundamental warmth (+/- 11 dB at 115 Hz). Watch the amber spectral curve in the center analyzer tilt as you adjust!");
    setupKnob(midEqSlider_,       midEqLabel_,       "MID BITE",  "midEq",
              "Midrange Bark Bell EQ (850 Hz)",
              "Focused peaking EQ (+/- 9.5 dB at 850 Hz) right on the electric piano growl & 2f–4f harmonic region.");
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

    setSize(1228, 744);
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

            juce::String formatted = "► " + entry.title.toUpperCase() + valBadge + "  —  " + entry.description;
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
    g.drawText("v0.5.1", 142, 11, 54, 20, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xFFBBA78C));
    g.setFont(juce::Font(10.5f, juce::Font::plain));
    g.drawText("PHYSICAL REED, HARMONIC & BELL SYNTHESIS", 16, 31, 256, 18, juce::Justification::centredLeft);

    // Dedicated Hover Explanation Inspector Card
    juce::Rectangle<float> helpBox(12.0f, 260.0f, static_cast<float>(getWidth()) - 24.0f, 30.0f);
    g.setColour(juce::Colour(0xFF1C1712));
    g.fillRoundedRectangle(helpBox, 5.0f);
    g.setColour(juce::Colour(0xFF705634));
    g.drawRoundedRectangle(helpBox, 5.0f, 1.2f);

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

    float wTotal = static_cast<float>(getWidth()) - 24.0f;
    float colW   = (wTotal - 24.0f) / 3.0f;
    float x1 = 12.0f;
    float x2 = x1 + colW + 12.0f;
    float x3 = x2 + colW + 12.0f;

    float row1Y = 298.0f;
    float row2Y = 521.0f;
    float cardH = 213.0f;

    drawSectionCard({ x1, row1Y, colW, cardH }, "1. REED, PICKUP & BELL",    "Tone & Bell Decay",          juce::Colour(0xFFE5A93C));
    drawSectionCard({ x2, row1Y, colW, cardH }, "2. HARMONICS & ENVELOPE",   "Partials • Sustain • Release",juce::Colour(0xFFF4A261));
    drawSectionCard({ x3, row1Y, colW, cardH }, "3. STRIKE, ACTION & SEED",  "Strike Pos & 88-Reed Seed",  juce::Colour(0xFFE9C46A));

    drawSectionCard({ x1, row2Y, colW, cardH }, "4. ACOUSTIC PIANO MIC",     "Room & Movement Mic",        juce::Colour(0xFF52B788));
    drawSectionCard({ x2, row2Y, colW, cardH }, "5. PREAMP, PHASER & EQ",    "Amp • Phaser • 3-Band EQ",   juce::Colour(0xFFE76F51));
    drawSectionCard({ x3, row2Y, colW, cardH }, "6. TREMOLO, CHORUS & SPACE","Motion & Reverb",            juce::Colour(0xFF5BC0BE));
}

void FluxHarpAudioProcessorEditor::resized()
{
    // Top Header Bar
    presetTopLabel_.setBounds(280, 4, 240, 14);
    prevPresetBtn_.setBounds(280, 19, 26, 26);
    presetBox_.setBounds(309, 19, 326, 26);
    nextPresetBtn_.setBounds(638, 19, 26, 26);

    stereoWidthTopLabel_.setBounds(688, 4, 175, 14);
    stereoWidthSlider_.setBounds(684, 19, 192, 26);

    masterTrimTopLabel_.setBounds(894, 4, 185, 14);
    masterTrimSlider_.setBounds(890, 19, 206, 26);

    panicBtn_.setBounds(1114, 17, 100, 28);

    // Middle 3-Panel Visualizer (Reed + Harmonics/Inharmonics + 88-Key Seed) & Live Hover Inspector Bar
    visualizer_.setBounds(12, 58, getWidth() - 24, 196);
    helpBarLabel_.setBounds(22, 260, getWidth() - 44, 30);

    // 3x2 Card Grid
    float wTotal = static_cast<float>(getWidth()) - 24.0f;
    float colW   = (wTotal - 24.0f) / 3.0f;
    float x1 = 12.0f;
    float x2 = x1 + colW + 12.0f;
    float x3 = x2 + colW + 12.0f;

    float row1Y = 298.0f;
    float row2Y = 521.0f;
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

    // Card 1: Reed, Pickup & Bell (5 Knobs including BELL DECAY!)
    {
        juce::Rectangle<float> box(x1, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        float halfShelf = (shelf.getWidth() - 6.0f) * 0.5f;
        modelBox_.setBounds(shelf.removeFromLeft(halfShelf).toNearestInt());
        shelf.removeFromLeft(6.0f);
        pickupBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[5] = { &pickupDistanceSlider_, &pickupSymmetrySlider_, &coilInductanceSlider_, &chimeLevelSlider_, &bellDecaySlider_ };
        juce::Label*  l[5] = { &pickupDistanceLabel_,  &pickupSymmetryLabel_,  &coilInductanceLabel_,  &chimeLevelLabel_,  &bellDecayLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }

    // Card 2: Harmonics & Envelope (5 Knobs including INHARMONIC & RELEASE!)
    {
        juce::Rectangle<float> box(x2, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        touchInlineLabel_.setBounds(shelf.removeFromLeft(68.0f).toNearestInt());
        touchBox_.setBounds(shelf.toNearestInt());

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

        juce::Slider* s[5] = { &strikePositionSlider_, &keyWoodSlider_, &damperNoiseSlider_, &unevennessSlider_, &strikeJitterSlider_ };
        juce::Label*  l[5] = { &strikePositionLabel_,  &keyWoodLabel_,  &damperNoiseLabel_,  &unevennessLabel_,  &strikeJitterLabel_ };
        layoutCardKnobs(box, s, l, 5);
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
