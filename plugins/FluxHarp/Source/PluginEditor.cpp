#include "PluginEditor.h"

FluxHarpAudioProcessorEditor::FluxHarpAudioProcessorEditor(FluxHarpAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      visualizer_(p.getEngine())
{
    setLookAndFeel(&lookAndFeel_);

    addAndMakeVisible(visualizer_);
    defaultHelpText_ = "TIP: Hover over any control for a plain-English guide  |  Click 'RND' in Bay 2 to roll a new 88-Reed Random Seed (#0001-#9999)!";
    registerHelp(visualizer_, "Interactive 2D Cantilever Scope & 88-Reed Seed Map: Shows live reed overtone skew (gold), bark gap (cyan), and tuning curve (coral) for the active Reed Seed.");

    helpBarLabel_.setText(defaultHelpText_, juce::dontSendNotification);
    helpBarLabel_.setFont(juce::Font(11.5f, juce::Font::plain));
    helpBarLabel_.setColour(juce::Label::textColourId, juce::Colour(0xFFD9C8AE));
    helpBarLabel_.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(helpBarLabel_);

    auto setupHeaderLabel = [this](juce::Label& lbl, const juce::String& text) {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setFont(juce::Font(10.0f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xFFE5A93C));
        addAndMakeVisible(lbl);
    };

    // 1. Reed / Tine Architecture Selector
    setupHeaderLabel(modelLabel_, "REED / TINE");
    modelBox_.addItemList({
        "Iron Fork (73 Stage Tine)",
        "Bell Dyno (LA Hardened Tine)",
        "Amber Reed (200A Solder Reed)",
        "Velvet Reed (140B Vintage Reed)",
        "Dual Flux (Studio Billet)",
        "Sticky Pad (Plucked Pianet)",
        "Clav-Tine (Tangential Bar)",
        "Glass Celeste (Tuned Alloy)"
    }, 1);
    addAndMakeVisible(modelBox_);
    modelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "model", modelBox_);
    registerHelp(modelBox_, "Reed / Tine Model: Selects the physical vibrating metal element inside the electric piano (tines, flat solder reeds, adhesive plucked pads, clav bars, or celeste bars).");

    // 2. Pickup Sensor Selector
    setupHeaderLabel(pickupLabel_, "PICKUP SENSOR");
    pickupBox_.addItemList({
        "Matched (Auto per Reed)",
        "Alnico V Coil (2D Flux)",
        "Dyno FET Split-Flux",
        "150V Electrostatic Comb",
        "140B Tube Triode Comb",
        "Optical Beam Shutter",
        "Piezo Harp Bridge"
    }, 1);
    addAndMakeVisible(pickupBox_);
    pickupAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "pickupModel", pickupBox_);
    registerHelp(pickupBox_, "Pickup Sensor: Choose 'Matched' for each reed's classic pickup, or freely swap magnetic coils, 150V/Tube combs, zero-drag infrared optical beams, or harp-bridge piezos!");

    // 3. Touch / Velocity Curve Selector
    setupHeaderLabel(touchLabel_, "VELOCITY CURVE");
    touchBox_.addItemList({
        "Light Touch (Easy Bark)",
        "Natural Touch",
        "Heavy Touch (Weighted)",
        "Delicate pp (Soft Action)",
        "Firm Punchy (Fast Bark)"
    }, 1);
    addAndMakeVisible(touchBox_);
    touchAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "velCurve", touchBox_);
    registerHelp(touchBox_, "Velocity Curve: Shapes incoming MIDI velocity for BOTH reed tone/bark AND key-on felt/wood noises (use 'Delicate pp' for whisper-quiet soft notes, or 'Light/Firm' for synth keyboards).");

    // 4. Preset Browser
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
    registerHelp(presetBox_, "Factory Sound Presets: 24 studio-calibrated electric piano patches (each with its own Reed Random Seed and resting at 0.0 dB unity output trim).");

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

    // Bay 1: Reed & Pickup Sound
    setupKnob(pickupDistanceSlider_, pickupDistanceLabel_, "BARK / GAP",
              "Bark / Gap: Moves the pickup closer to the reed tip (higher % Bark = throatier growl on firm hits; lower % = wide, pure bell clean).");
    setupKnob(pickupSymmetrySlider_, pickupSymmetryLabel_, "BODY OFFSET",
              "Body Offset: Aligns the pickup vertically (0% = centered hollow octave character; 100% = deep, fat fundamental body).");
    setupKnob(coilInductanceSlider_, coilInductanceLabel_, "WARMTH",
              "Warmth: Controls pickup coil inductance & high-frequency damping (0% = bright open sparkle; 100% = dark, pillowy vintage warmth).");
    setupKnob(tonebarSustainSlider_, tonebarSustainLabel_, "SUSTAIN",
              "Sustain: Adjusts how long the steel tonebar or solder-weighted reed sings while keys or the sustain pedal are held.");
    setupKnob(chimeLevelSlider_,     chimeLevelLabel_,     "BELL CHIME",
              "Bell Chime: Controls the level & ring time of sparkling metallic upper overtones ('tink' and reed sizzle) on note attack.");

    pickupDistanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupDistance", pickupDistanceSlider_);
    pickupSymmetryAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupSymmetry", pickupSymmetrySlider_);
    coilInductanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "coilInductance", coilInductanceSlider_);
    tonebarSustainAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "tonebarSustain", tonebarSustainSlider_);
    chimeLevelAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "chimeLevel",     chimeLevelSlider_);

    // Bay 2 Header: Reed Randomness Style + Seed # Stepper + RND Dice Button
    reedStyleBox_.addItemList({
        "Balanced Vintage",
        "Quirky Boutique",
        "Road-Worn Tour",
        "Harmonic Pure"
    }, 1);
    addAndMakeVisible(reedStyleBox_);
    reedStyleAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "reedStyle", reedStyleBox_);
    registerHelp(reedStyleBox_, "Reed Randomness Style: Shapes how the Seed varies your 88 reeds (Balanced = classic; Quirky Boutique = rich timbre/bark variety with tight tuning; Road-Worn = outlier replacement reeds & drift; Pure = subtle).");

    reedSeedSlider_.setSliderStyle(juce::Slider::LinearBarVertical);
    reedSeedSlider_.setColour(juce::Slider::trackColourId, juce::Colour(0xFF282018));
    reedSeedSlider_.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFFFD88A));
    addAndMakeVisible(reedSeedSlider_);
    reedSeedAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "reedSeed", reedSeedSlider_);
    registerHelp(reedSeedSlider_, "Reed Random Seed (#0001 - #9999): Drag up/down or double-click to enter any seed number. Every seed builds a unique, repeatable 88-reed physical instrument!");

    seedPrevBtn_.onClick = [this]() { audioProcessor_.stepReedSeed(-1); visualizer_.repaint(); };
    seedNextBtn_.onClick = [this]() { audioProcessor_.stepReedSeed(+1); visualizer_.repaint(); };
    seedDiceBtn_.onClick = [this]() { audioProcessor_.randomizeReedSeed(); visualizer_.repaint(); };

    seedDiceBtn_.setColour(juce::TextButton::buttonColourId,  juce::Colour(0xFFC88A36));
    seedDiceBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFF14110E));

    addAndMakeVisible(seedPrevBtn_);
    addAndMakeVisible(seedNextBtn_);
    addAndMakeVisible(seedDiceBtn_);
    registerHelp(seedPrevBtn_, "Previous Seed (-): Steps to the previous 88-reed random seed.");
    registerHelp(seedNextBtn_, "Next Seed (+): Steps to the next 88-reed random seed.");
    registerHelp(seedDiceBtn_, "Randomize Seed (RND): Instantly rolls a fresh random seed (#0001-#9999) for a brand-new set of 88 physical reeds, solder weights, pickup gaps, and wear!");

    // Bay 2 Knobs: Hammer, Action & Seeded Reed Randomness
    setupKnob(hammerHardnessSlider_, hammerHardnessLabel_, "HAMMER TIP",
              "Hammer Tip: Adjusts physical felt/neoprene durometer in the moving-reed collision solver (0% = soft plush felt; 100% = snappy 90-duro tip).");
    setupKnob(bloomThresholdSlider_, bloomThresholdLabel_, "TOUCH BLOOM",
              "Touch Bloom: Controls dynamic thin-to-full body emergence (higher % makes feather-light ghost notes airy & delicate while firm hits bloom full).");
    setupKnob(keyWoodSlider_,        keyWoodLabel_,        "WOOD THUD",
              "Wood Thud: Adjusts the tactile wooden knock of sugar-pine keysticks bottoming into the front-rail felt and harp frame.");
    setupKnob(damperNoiseSlider_,    damperNoiseLabel_,    "DAMPER HALO",
              "Damper Halo: Controls sympathetic 88-key harp coupling and the soft bridle-strap felt damper mute when releasing keys.");
    setupKnob(unevennessSlider_,     unevennessLabel_,     "REED SPREAD",
              "Reed Spread: Scales how strongly the active Reed Seed (#0001-#9999) varies per-reed solder overtones, chime, bark magnetization, wood mass, and tuning.");
    setupKnob(strikeJitterSlider_,   strikeJitterLabel_,   "STRIKE VAR",
              "Strike Var: Organic hit-to-hit micro-randomness when repeating the same note (subtle hammer lateral tracking, felt patch density, and reed micro-drift).");

    hammerHardnessAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "hammerHardness", hammerHardnessSlider_);
    bloomThresholdAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bloomThreshold", bloomThresholdSlider_);
    keyWoodAttach_        = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "keyWoodLevel",   keyWoodSlider_);
    damperNoiseAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "damperNoise",    damperNoiseSlider_);
    unevennessAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "unevenness",     unevennessSlider_);
    strikeJitterAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "strikeJitter",   strikeJitterSlider_);

    // Bay 3: External Acoustic Piano Microphone (Mono / Stereo + 3 Knobs)
    auto setMicStereoParam = [this](bool stereo) {
        if (auto* param = audioProcessor_.getAPVTS().getParameter("micStereo"))
            param->setValueNotifyingHost(stereo ? 1.0f : 0.0f);
        syncMicModeButtons();
    };
    micMonoBtn_.onClick   = [setMicStereoParam]() { setMicStereoParam(false); };
    micStereoBtn_.onClick = [setMicStereoParam]() { setMicStereoParam(true); };
    addAndMakeVisible(micMonoBtn_);
    addAndMakeVisible(micStereoBtn_);
    registerHelp(micMonoBtn_,   "Mono Microphone: Places a single cardioid condenser mic centered over the middle of the electric piano for focused, intimate mono room capture.");
    registerHelp(micStereoBtn_, "Stereo Microphones: Places a spaced L/R pair of small-diaphragm condensers over the Bass and Treble harp with real acoustic time-of-flight width.");

    setupKnob(micLevelSlider_,     micLevelLabel_,     "MIC LEVEL",
              "Mic Level: Blends in an external studio microphone outside the piano (0% = pure DI jack; 35-55% = DI + Close Mic; 85-100% = unplugged late-night piano!).");
    setupKnob(micMovementsSlider_, micMovementsLabel_, "MOVEMENTS",
              "Movements: Controls how much key felt whisper, moving-reed hammer tap/scrub, key return clack, and sustain-pedal rod movement the mic picks up.");
    setupKnob(micAirSlider_,       micAirLabel_,       "FAINT REED",
              "Faint Reed: Controls the delicate, silvery unamplified acoustic singing of the vibrating metal reeds/tines radiated into the air.");

    micLevelAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micLevel",     micLevelSlider_);
    micMovementsAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micMovements", micMovementsSlider_);
    micAirAttach_       = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micAir",       micAirSlider_);

    // Bay 4: Tube Preamp & 3-Band EQ
    setupKnob(preampDriveSlider_, preampDriveLabel_, "TUBE DRIVE",
              "Tube Drive: Adds warm asymmetric vacuum-tube preamp saturation to the DI pickup signal (clean below 25%, rich harmonic crunch above 40%).");
    setupKnob(bassBoostSlider_,   bassBoostLabel_,   "BASS",
              "Bass EQ (115 Hz): Low-shelf tone control (+/- 11 dB) for deep Suitcase chest warmth or tight mix-ready low end.");
    setupKnob(midEqSlider_,       midEqLabel_,       "MID BITE",
              "Mid Bite EQ (850 Hz): Peaking bell (+/- 9.5 dB) centered on the signature electric piano bark zone — boost for punchy soul/rock cut, scoop for glassy cleans.");
    setupKnob(bellTrebleSlider_,  bellTrebleLabel_,  "TREBLE",
              "Bell Treble EQ (2.8 kHz): High-shelf presence control (+/- 11 dB) for crystalline Dyno bell air or smooth, mellow lo-fi roll-off.");

    preampDriveAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "preampDrive", preampDriveSlider_);
    bassBoostAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bassBoost",   bassBoostSlider_);
    midEqAttach_       = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "midEq",       midEqSlider_);
    bellTrebleAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bellTreble",  bellTrebleSlider_);

    // Bay 5: Motion, Space & Level
    setupKnob(vibRateSlider_,    vibRateLabel_,    "TREM SPEED",
              "Trem Speed: Modulation rate (0.2 to 14 Hz) of the incandescent lamp optocoupler vibrato/tremolo circuit.");
    setupKnob(vibDepthSlider_,   vibDepthLabel_,   "TREM DEPTH",
              "Trem Depth: Intensity of the warm filament-lagged optical tremolo/panning modulation.");
    setupKnob(vibStereoSlider_,  vibStereoLabel_,  "STEREO PAN",
              "Stereo Pan: Sweeps smoothly from authentic 200A Mono Tremolo (0%) to wide Suitcase Dual-Baffle Stereo Auto-Pan (100%).");
    setupKnob(chorusMixSlider_,  chorusMixLabel_,  "CHORUS",
              "Analog BBD Chorus: Warm late-70s stereo bucket-brigade chorus shimmer on the DI preamp path.");
    setupKnob(roomMixSlider_,    roomMixLabel_,    "SPACE",
              "Space: Blends studio room & vintage spring ambience around both the DI amplifier and the Acoustic Piano Microphone.");
    setupKnob(masterTrimSlider_, masterTrimLabel_, "TRIM",
              "Output Trim: Clean final master level adjustment (+/- 12 dB). All factory presets are calibrated at 0.0 dB unity.");

    vibRateAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibRate",    vibRateSlider_);
    vibDepthAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibDepth",   vibDepthSlider_);
    vibStereoAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibStereo",  vibStereoSlider_);
    chorusMixAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "chorusMix",  chorusMixSlider_);
    roomMixAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "roomMix",    roomMixSlider_);
    masterTrimAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "masterTrim", masterTrimSlider_);

    syncMicModeButtons();

    setSize(1120, 668);
    startTimerHz(30);
}

FluxHarpAudioProcessorEditor::~FluxHarpAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void FluxHarpAudioProcessorEditor::registerHelp(juce::Component& comp, const juce::String& helpText)
{
    helpMap_[&comp] = helpText;
    comp.addMouseListener(this, true);
}

void FluxHarpAudioProcessorEditor::setupKnob(juce::Slider& slider,
                                             juce::Label& label,
                                             const juce::String& name,
                                             const juce::String& helpText)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 18);
    addAndMakeVisible(slider);

    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(10.5f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xFFE5D4B8));
    addAndMakeVisible(label);

    registerHelp(slider, helpText);
    registerHelp(label, helpText);
}

void FluxHarpAudioProcessorEditor::mouseEnter(const juce::MouseEvent& e)
{
    const juce::Component* c = e.eventComponent;
    while (c != nullptr)
    {
        auto it = helpMap_.find(c);
        if (it != helpMap_.end())
        {
            helpBarLabel_.setText(it->second, juce::dontSendNotification);
            return;
        }
        c = c->getParentComponent();
    }
}

void FluxHarpAudioProcessorEditor::mouseExit(const juce::MouseEvent& /*e*/)
{
    helpBarLabel_.setText(defaultHelpText_, juce::dontSendNotification);
}

void FluxHarpAudioProcessorEditor::syncMicModeButtons()
{
    bool isStereo = (*audioProcessor_.getAPVTS().getRawParameterValue("micStereo") > 0.5f);
    lastSyncedStereoMic_ = isStereo;

    auto activeBg   = juce::Colour(0xFFC88A36);
    auto activeFg   = juce::Colour(0xFF14110E);
    auto inactiveBg = juce::Colour(0xFF241F1A);
    auto inactiveFg = juce::Colour(0xFFD8C7AE);

    micMonoBtn_.setColour(juce::TextButton::buttonColourId,  !isStereo ? activeBg : inactiveBg);
    micMonoBtn_.setColour(juce::TextButton::textColourOffId, !isStereo ? activeFg : inactiveFg);

    micStereoBtn_.setColour(juce::TextButton::buttonColourId,  isStereo ? activeBg : inactiveBg);
    micStereoBtn_.setColour(juce::TextButton::textColourOffId, isStereo ? activeFg : inactiveFg);

    micMonoBtn_.repaint();
    micStereoBtn_.repaint();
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

    visualizer_.repaint();
}

void FluxHarpAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient bgGrad(juce::Colour(0xFF1E1A16), 0.0f, 0.0f,
                                juce::Colour(0xFF110F0D), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    auto topBar = bounds.removeFromTop(56.0f);
    g.setColour(juce::Colour(0xFF28211A));
    g.fillRect(topBar);
    g.setColour(juce::Colour(0xFFC88A36));
    g.fillRect(0.0f, topBar.getBottom() - 2.0f, static_cast<float>(getWidth()), 2.0f);

    g.setColour(juce::Colour(0xFFFFD88A));
    g.setFont(juce::Font(22.0f, juce::Font::bold));
    g.drawText("FLUXHARP", 16, 7, 145, 26, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xFF7AE582));
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText("v0.3.1", 142, 11, 52, 20, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xFFBBA78C));
    g.setFont(juce::Font(10.5f, juce::Font::plain));
    g.drawText("MOVING-REED PIANO, SEEDED HARP & ACOUSTIC MIC", 16, 32, 265, 18, juce::Justification::centredLeft);

    juce::Rectangle<float> helpBox(12.0f, 260.0f, static_cast<float>(getWidth()) - 24.0f, 22.0f);
    g.setColour(juce::Colour(0xFF171411));
    g.fillRoundedRectangle(helpBox, 4.0f);
    g.setColour(juce::Colour(0xFF3A3024));
    g.drawRoundedRectangle(helpBox, 4.0f, 1.0f);

    auto drawBayBox = [&](juce::Rectangle<float> box, const juce::String& title, juce::Colour accentCol) {
        g.setColour(juce::Colour(0xFF181512));
        g.fillRoundedRectangle(box, 7.0f);
        g.setColour(juce::Colour(0xFF423628));
        g.drawRoundedRectangle(box, 7.0f, 1.3f);

        auto headerRect = box.removeFromTop(25.0f);
        g.setColour(juce::Colour(0xFF261F18));
        g.fillRoundedRectangle(headerRect.getX() + 1.0f, headerRect.getY() + 1.0f,
                               headerRect.getWidth() - 2.0f, headerRect.getHeight(), 6.0f);

        g.setColour(accentCol);
        g.setFont(juce::Font(11.2f, juce::Font::bold));
        g.drawText(title, headerRect.reduced(10.0f, 0.0f), juce::Justification::centredLeft);
    };

    float wTotal = static_cast<float>(getWidth()) - 24.0f;
    float row1Y = 288.0f;
    float row2Y = 478.0f;
    float bayH  = 178.0f;

    float halfW = (wTotal - 12.0f) * 0.5f;
    drawBayBox({ 12.0f, row1Y, halfW, bayH },
               "1. REED & PICKUP SOUND", juce::Colour(0xFFE5A93C));
    drawBayBox({ 24.0f + halfW, row1Y, halfW, bayH },
               "2. ACTION & REED SEED", juce::Colour(0xFFE5A93C));

    float usableRow2 = wTotal - 24.0f;
    float bay3W = std::round(usableRow2 * 0.255f);
    float bay4W = std::round(usableRow2 * 0.305f);
    float bay5W = usableRow2 - bay3W - bay4W;

    drawBayBox({ 12.0f, row2Y, bay3W, bayH },
               "3. ACOUSTIC MIC", juce::Colour(0xFF7AE582));
    drawBayBox({ 24.0f + bay3W, row2Y, bay4W, bayH },
               "4. TUBE PREAMP & EQ", juce::Colour(0xFFF4A261));
    drawBayBox({ 36.0f + bay3W + bay4W, row2Y, bay5W, bayH },
               "5. TREMOLO, CHORUS & SPACE", juce::Colour(0xFF5BC0BE));
}

void FluxHarpAudioProcessorEditor::resized()
{
    modelLabel_.setBounds(282, 5, 185, 14);
    modelBox_.setBounds(282, 20, 190, 26);

    pickupLabel_.setBounds(480, 5, 175, 14);
    pickupBox_.setBounds(480, 20, 180, 26);

    touchLabel_.setBounds(668, 5, 145, 14);
    touchBox_.setBounds(668, 20, 148, 26);

    prevPresetBtn_.setBounds(828, 20, 25, 26);
    presetBox_.setBounds(856, 20, 222, 26);
    nextPresetBtn_.setBounds(1081, 20, 25, 26);

    visualizer_.setBounds(12, 62, getWidth() - 24, 194);
    helpBarLabel_.setBounds(20, 260, getWidth() - 40, 22);

    float wTotal = static_cast<float>(getWidth()) - 24.0f;
    float row1Y = 288.0f;
    float row2Y = 478.0f;
    float bayH  = 178.0f;
    float halfW = (wTotal - 12.0f) * 0.5f;

    auto layoutKnobs = [](juce::Rectangle<float> box,
                          juce::Slider** sliders,
                          juce::Label** labels,
                          int count)
    {
        auto inner = box.withTrimmedTop(29.0f).reduced(6.0f, 4.0f);
        float w = inner.getWidth() / static_cast<float>(count);
        for (int i = 0; i < count; ++i)
        {
            auto col = inner.removeFromLeft(w);
            labels[i]->setBounds(col.removeFromTop(18.0f).toNearestInt());
            sliders[i]->setBounds(col.toNearestInt());
        }
    };

    // Row 1: Bay 1 (5 knobs)
    {
        juce::Slider* s[5] = { &pickupDistanceSlider_, &pickupSymmetrySlider_, &coilInductanceSlider_, &tonebarSustainSlider_, &chimeLevelSlider_ };
        juce::Label*  l[5] = { &pickupDistanceLabel_,  &pickupSymmetryLabel_,  &coilInductanceLabel_,  &tonebarSustainLabel_,  &chimeLevelLabel_ };
        layoutKnobs({ 12.0f, row1Y, halfW, bayH }, s, l, 5);
    }

    // Row 1: Bay 2 (Header Seed Strip + 6 knobs)
    {
        juce::Rectangle<float> bay2Box(24.0f + halfW, row1Y, halfW, bayH);
        int hdrY = static_cast<int>(row1Y + 3.0f);
        int rightEdge = static_cast<int>(bay2Box.getRight() - 6.0f);

        seedDiceBtn_.setBounds(rightEdge - 44, hdrY, 44, 19);
        seedNextBtn_.setBounds(rightEdge - 44 - 22, hdrY, 20, 19);
        reedSeedSlider_.setBounds(rightEdge - 44 - 22 - 64, hdrY, 62, 19);
        seedPrevBtn_.setBounds(rightEdge - 44 - 22 - 64 - 22, hdrY, 20, 19);
        reedStyleBox_.setBounds(rightEdge - 44 - 22 - 64 - 22 - 134, hdrY, 130, 19);

        juce::Slider* s[6] = { &hammerHardnessSlider_, &bloomThresholdSlider_, &keyWoodSlider_, &damperNoiseSlider_, &unevennessSlider_, &strikeJitterSlider_ };
        juce::Label*  l[6] = { &hammerHardnessLabel_,  &bloomThresholdLabel_,  &keyWoodLabel_,  &damperNoiseLabel_,  &unevennessLabel_,  &strikeJitterLabel_ };
        layoutKnobs(bay2Box, s, l, 6);
    }

    // Row 2: Bay 3 (Acoustic Mic + Mono/Stereo pills), Bay 4 (Preamp & EQ), Bay 5 (Motion, Space & Level)
    float usableRow2 = wTotal - 24.0f;
    float bay3W = std::round(usableRow2 * 0.255f);
    float bay4W = std::round(usableRow2 * 0.305f);
    float bay5W = usableRow2 - bay3W - bay4W;

    juce::Rectangle<float> bay3Box(12.0f, row2Y, bay3W, bayH);
    micMonoBtn_.setBounds(static_cast<int>(bay3Box.getRight() - 118.0f), static_cast<int>(row2Y + 3.0f), 54, 19);
    micStereoBtn_.setBounds(static_cast<int>(bay3Box.getRight() - 61.0f), static_cast<int>(row2Y + 3.0f), 55, 19);
    {
        juce::Slider* s[3] = { &micLevelSlider_, &micMovementsSlider_, &micAirSlider_ };
        juce::Label*  l[3] = { &micLevelLabel_,  &micMovementsLabel_,  &micAirLabel_ };
        layoutKnobs(bay3Box, s, l, 3);
    }
    {
        juce::Slider* s[4] = { &preampDriveSlider_, &bassBoostSlider_, &midEqSlider_, &bellTrebleSlider_ };
        juce::Label*  l[4] = { &preampDriveLabel_,  &bassBoostLabel_,  &midEqLabel_,  &bellTrebleLabel_ };
        layoutKnobs({ 24.0f + bay3W, row2Y, bay4W, bayH }, s, l, 4);
    }
    {
        juce::Slider* s[6] = { &vibRateSlider_, &vibDepthSlider_, &vibStereoSlider_, &chorusMixSlider_, &roomMixSlider_, &masterTrimSlider_ };
        juce::Label*  l[6] = { &vibRateLabel_,  &vibDepthLabel_,  &vibStereoLabel_,  &chorusMixLabel_,  &roomMixLabel_,  &masterTrimLabel_ };
        layoutKnobs({ 36.0f + bay3W + bay4W, row2Y, bay5W, bayH }, s, l, 6);
    }
}
