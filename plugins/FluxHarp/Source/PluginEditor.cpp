#include "PluginEditor.h"

FluxHarpAudioProcessorEditor::FluxHarpAudioProcessorEditor(FluxHarpAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      visualizer_(p.getEngine())
{
    setLookAndFeel(&lookAndFeel_);
    tooltipWindow_.setLookAndFeel(&lookAndFeel_);

    addAndMakeVisible(visualizer_);
    defaultHelpText_ = "HOVER OVER ANY KNOB OR MENU FOR EXPLANATION  •  1. Tone -> 2. Envelope & Release -> 3. Action & Seed -> 4. Acoustic Mic -> 5. Amp & EQ -> 6. Motion & Space";
    registerHelp(visualizer_,
                 "Interactive Reed Cross-Section & 88-Key Audition Keyboard",
                 "Left shows live reed motion, hammer collision, pickup field & microphone mode. Right shows your 88-Reed Seed fingerprint and clickable keyboard (top of key = soft touch, bottom = hard bark, Shift+Click = hold sustain).");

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
    setupMiniTopLabel(presetTopLabel_, "SOUND PRESET (28 PATCHES)");
    const auto& presets = FluxHarpAudio::getFactoryPresets();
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
                 "Choose from 28 ready-to-play electric piano presets covering vintage tines, reeds, plucked pads, close microphones, tight funk releases, and lush ambient tails (all calibrated at 0.0 dB unity trim).");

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
    // SECTION 1: REED & PICKUP TONE (What makes the core sound)
    // =========================================================================
    modelBox_.addItemList({
        "Reed: Iron Fork (73 Tine)",
        "Reed: Bell Dyno (LA Tine)",
        "Reed: Amber 200A (Solder)",
        "Reed: Velvet 140B (Vintage)",
        "Reed: Dual Flux (Billet)",
        "Reed: Sticky Pad (Pianet)",
        "Reed: Clav-Tine (Tangent)",
        "Reed: Glass Celeste (Alloy)"
    }, 1);
    addAndMakeVisible(modelBox_);
    modelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "model", modelBox_);
    registerHelp(modelBox_, "Reed / Tine Vibrating Element",
                 "Chooses the physical metal resonator inside the piano: round tines with tonebars (Iron Fork, Bell Dyno), flat solder-tipped reeds (Amber 200A, Velvet 140B), foam-plucked reeds (Sticky Pad), tangential Clav-Tines, or tuned Glass Celeste bars.",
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
                 "Chooses how reed vibration is turned into electricity: 'Matched' picks each reed's classic pickup automatically, or mix-and-match magnetic coils, 150V/Tube electrostatic combs, zero-drag optical light shutters, or ceramic harp-bridge piezos.",
                 "pickupModel");

    setupKnob(pickupDistanceSlider_, pickupDistanceLabel_, "PICKUP GAP", "pickupDistance",
              "Pickup Gap (Bark vs Clean)",
              "Physical distance in millimeters between the reed tip and the pickup. Turn LEFT (0.4 mm) for close, throaty bark and growl on hard hits; turn RIGHT (3.0 mm) for wide, pure, glassy bell tone.");
    setupKnob(pickupSymmetrySlider_, pickupSymmetryLabel_, "BODY / OCTAVE", "pickupSymmetry",
              "Pickup Vertical Alignment (Body vs Octave)",
              "Shifts the pickup pole relative to the reed tip. Turn LEFT (0%) for centered, woody hollow octave overtones; turn RIGHT (100%) for deep, warm fundamental chest body.");
    setupKnob(coilInductanceSlider_, coilInductanceLabel_, "WARMTH", "coilInductance",
              "Pickup Warmth (High-Frequency Roll-off)",
              "Models pickup coil inductance. Turn LEFT (0%) for bright, open modern studio sparkle; turn RIGHT (100%) for dark, mellow vintage high-frequency roll-off (automatically key-tracked so high notes stay clear).");
    setupKnob(chimeLevelSlider_, chimeLevelLabel_, "BELL CHIME", "chimeLevel",
              "Upper Overtone Bell Chime",
              "Controls the level and shimmer of the metallic upper-harmonic 'tink' (on tines/celeste) or bright reed sizzle when a note is struck.");

    pickupDistanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupDistance", pickupDistanceSlider_);
    pickupSymmetryAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupSymmetry", pickupSymmetrySlider_);
    coilInductanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "coilInductance", coilInductanceSlider_);
    chimeLevelAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "chimeLevel",     chimeLevelSlider_);

    // =========================================================================
    // SECTION 2: ENVELOPE & TOUCH (Attack, Sustain, Release & Velocity Feel)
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

    setupKnob(hammerHardnessSlider_, hammerHardnessLabel_, "HAMMER TIP", "hammerHardness",
              "Hammer Tip Hardness (Attack)",
              "Hardness of the hammer felt or neoprene tip hitting the moving reed. Turn LEFT (0%) for plush, rounded wool-felt attacks; turn RIGHT (100%) for crisp, percussive 90-durometer strike snap.");
    setupKnob(bloomThresholdSlider_, bloomThresholdLabel_, "TOUCH BLOOM", "bloomThreshold",
              "Dynamic Touch Bloom (pp to mf)",
              "Models how softly played notes sound thin and airy before blossoming into a full-bodied note on firmer hits. Turn LEFT (0%) for a full sound at every velocity; turn RIGHT (100%) for wide expressive contrast.");
    setupKnob(tonebarSustainSlider_, tonebarSustainLabel_, "SUSTAIN", "tonebarSustain",
              "Held Note Sustain Time",
              "Controls how many seconds notes continue ringing while you hold down keys or press the sustain pedal (from short 0.4 s plucks up to 14.0 s singing sustain).");
    setupKnob(releaseTimeSlider_, releaseTimeLabel_, "RELEASE", "releaseTime",
              "Key-Off Damper Release Time",
              "Controls how quickly notes fade out after you release a key (when the sustain pedal is up). Short (8–25 ms) gives tight funk/Wurli staccato cuts; medium (50–150 ms) gives gentle vintage felt; long (300 ms – 2.2 s) gives dreamy half-damped tails!");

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

    keyWoodAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "keyWoodLevel", keyWoodSlider_);
    damperNoiseAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "damperNoise",  damperNoiseSlider_);
    unevennessAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "unevenness",   unevennessSlider_);
    strikeJitterAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "strikeJitter", strikeJitterSlider_);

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
    // SECTION 5: PREAMP & TONE EQ (Analog Amp Circuit & 3-Band Tone Shaping)
    // =========================================================================
    setupInlineSubLabel(preampInlineLabel_, "CIRCUIT:");
    preampModelBox_.addItemList({
        "12AX7 Warm Tube Preamp",
        "Studio JFET Clean Buffer",
        "Suitcase 2x12 Speaker Amp"
    }, 1);
    addAndMakeVisible(preampModelBox_);
    preampModelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "preampModel", preampModelBox_);
    registerHelp(preampModelBox_, "Analog Preamp & Cabinet Circuit",
                 "Selects the DI amplifier topology: '12AX7 Warm Tube' for creamy asymmetric triode warmth, 'Studio JFET Clean' for wide 80s LA Dyno transient sparkle, or 'Suitcase 2x12 Speaker Amp' for vintage paper-cone cabinet punch and midrange bark.",
                 "preampModel");

    setupKnob(preampDriveSlider_, preampDriveLabel_, "AMP DRIVE", "preampDrive",
              "Preamp Saturation & Overdrive",
              "Drives the selected preamp circuit from pure clean headroom (0–20%) into warm harmonic compression (30–55%) and gritty rock/soul crunch (60–100%) with automatic loudness compensation.");
    setupKnob(bassBoostSlider_,   bassBoostLabel_,   "BASS",      "bassBoost",
              "Bass Shelf EQ (115 Hz)",
              "Boosts or cuts low-end chest warmth (+/- 11 dB at 115 Hz). Turn up for deep Suitcase fullness, or cut slightly to sit cleanly above a bass guitar.");
    setupKnob(midEqSlider_,       midEqLabel_,       "MID BITE",  "midEq",
              "Midrange Bark Bell EQ (850 Hz)",
              "Focused peaking EQ (+/- 9.5 dB at 850 Hz) right on the electric piano growl frequencies. Boost for throatier Wurlitzer/neo-soul cut; scoop slightly for glassy bell cleans.");
    setupKnob(bellTrebleSlider_,  bellTrebleLabel_,  "TREBLE",    "bellTreble",
              "Bell Treble Shelf EQ (2.8 kHz)",
              "Shapes high-frequency air and chime presence (+/- 11 dB). Boost for crystalline bell shimmer, or roll back for warm lo-fi tape character.");

    preampDriveAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "preampDrive", preampDriveSlider_);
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

    setSize(1180, 726);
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
    g.drawText("v0.4", 142, 11, 48, 20, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xFFBBA78C));
    g.setFont(juce::Font(10.5f, juce::Font::plain));
    g.drawText("PHYSICAL MOVING-REED ELECTRIC PIANO", 16, 31, 250, 18, juce::Justification::centredLeft);

    // Dedicated Hover Explanation Inspector Card
    juce::Rectangle<float> helpBox(12.0f, 248.0f, static_cast<float>(getWidth()) - 24.0f, 30.0f);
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

    float row1Y = 286.0f;
    float row2Y = 506.0f;
    float cardH = 210.0f;

    drawSectionCard({ x1, row1Y, colW, cardH }, "1. REED & PICKUP",         "Core Tone",            juce::Colour(0xFFE5A93C));
    drawSectionCard({ x2, row1Y, colW, cardH }, "2. ENVELOPE & TOUCH",      "Attack • Sustain • Release", juce::Colour(0xFFF4A261));
    drawSectionCard({ x3, row1Y, colW, cardH }, "3. MECHANICS & REED SEED", "Action & 88-Reed Seed",juce::Colour(0xFFE9C46A));

    drawSectionCard({ x1, row2Y, colW, cardH }, "4. ACOUSTIC PIANO MIC",    "Room & Movement Mic",  juce::Colour(0xFF52B788));
    drawSectionCard({ x2, row2Y, colW, cardH }, "5. PREAMP & TONE EQ",      "Amp & 3-Band EQ",      juce::Colour(0xFFE76F51));
    drawSectionCard({ x3, row2Y, colW, cardH }, "6. TREMOLO, CHORUS & SPACE","Motion & Reverb",     juce::Colour(0xFF5BC0BE));
}

void FluxHarpAudioProcessorEditor::resized()
{
    // Top Header Bar
    presetTopLabel_.setBounds(274, 4, 240, 14);
    prevPresetBtn_.setBounds(274, 19, 26, 26);
    presetBox_.setBounds(303, 19, 304, 26);
    nextPresetBtn_.setBounds(610, 19, 26, 26);

    stereoWidthTopLabel_.setBounds(664, 4, 175, 14);
    stereoWidthSlider_.setBounds(660, 19, 186, 26);

    masterTrimTopLabel_.setBounds(862, 4, 185, 14);
    masterTrimSlider_.setBounds(858, 19, 198, 26);

    panicBtn_.setBounds(1072, 17, 94, 28);

    // Middle Visualizer & Live Hover Inspector Bar
    visualizer_.setBounds(12, 59, getWidth() - 24, 183);
    helpBarLabel_.setBounds(22, 248, getWidth() - 44, 30);

    // 3x2 Card Grid
    float wTotal = static_cast<float>(getWidth()) - 24.0f;
    float colW   = (wTotal - 24.0f) / 3.0f;
    float x1 = 12.0f;
    float x2 = x1 + colW + 12.0f;
    float x3 = x2 + colW + 12.0f;

    float row1Y = 286.0f;
    float row2Y = 506.0f;
    float cardH = 210.0f;

    auto layoutCardKnobs = [](juce::Rectangle<float> cardBox,
                              juce::Slider** sliders,
                              juce::Label** labels,
                              int count)
    {
        auto inner = cardBox.withTrimmedTop(55.0f).reduced(6.0f, 4.0f);
        float w = inner.getWidth() / static_cast<float>(count);
        for (int i = 0; i < count; ++i)
        {
            auto col = inner.removeFromLeft(w);
            labels[i]->setBounds(col.removeFromTop(18.0f).toNearestInt());
            sliders[i]->setBounds(col.toNearestInt());
        }
    };

    // Card 1: Reed & Pickup
    {
        juce::Rectangle<float> box(x1, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        float halfShelf = (shelf.getWidth() - 6.0f) * 0.5f;
        modelBox_.setBounds(shelf.removeFromLeft(halfShelf).toNearestInt());
        shelf.removeFromLeft(6.0f);
        pickupBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[4] = { &pickupDistanceSlider_, &pickupSymmetrySlider_, &coilInductanceSlider_, &chimeLevelSlider_ };
        juce::Label*  l[4] = { &pickupDistanceLabel_,  &pickupSymmetryLabel_,  &coilInductanceLabel_,  &chimeLevelLabel_ };
        layoutCardKnobs(box, s, l, 4);
    }

    // Card 2: Envelope & Touch (includes RELEASE knob!)
    {
        juce::Rectangle<float> box(x2, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        touchInlineLabel_.setBounds(shelf.removeFromLeft(68.0f).toNearestInt());
        touchBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[4] = { &hammerHardnessSlider_, &bloomThresholdSlider_, &tonebarSustainSlider_, &releaseTimeSlider_ };
        juce::Label*  l[4] = { &hammerHardnessLabel_,  &bloomThresholdLabel_,  &tonebarSustainLabel_,  &releaseTimeLabel_ };
        layoutCardKnobs(box, s, l, 4);
    }

    // Card 3: Mechanics & Reed Seed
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

        juce::Slider* s[4] = { &keyWoodSlider_, &damperNoiseSlider_, &unevennessSlider_, &strikeJitterSlider_ };
        juce::Label*  l[4] = { &keyWoodLabel_,  &damperNoiseLabel_,  &unevennessLabel_,  &strikeJitterLabel_ };
        layoutCardKnobs(box, s, l, 4);
    }

    // Card 4: Acoustic Piano Mic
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

    // Card 5: Preamp & Tone EQ
    {
        juce::Rectangle<float> box(x2, row2Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        preampInlineLabel_.setBounds(shelf.removeFromLeft(58.0f).toNearestInt());
        preampModelBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[4] = { &preampDriveSlider_, &bassBoostSlider_, &midEqSlider_, &bellTrebleSlider_ };
        juce::Label*  l[4] = { &preampDriveLabel_,  &bassBoostLabel_,  &midEqLabel_,  &bellTrebleLabel_ };
        layoutCardKnobs(box, s, l, 4);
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
