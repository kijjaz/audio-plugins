#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>

KindnesAudioProcessorEditor::KindnesAudioProcessorEditor(KindnesAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel_);

    // 1. Oscilloscope & 1-Bit DPCM Staircase Visualizer
    addAndMakeVisible(visualizer_);

    // 1b. Always-Visible Top Header Bar: Play Mode, 1-Click Pure NES Mode & Console Region
    setupComboBox(playModeBox_, playModeLabel_, "MODE", {
        "Classic APU (Mono)", "Polyphonic", "Unison Stereo", "5-Voice NES (Ch 1-5)"
    });
    playModeLabel_.setVisible(false);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "playMode", playModeBox_));

    nesModeBtn_.setClickingTogglesState(true);
    nesModeBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff231317));
    nesModeBtn_.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffD49B2A));
    nesModeBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffE5B869));
    nesModeBtn_.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff121316));
    addAndMakeVisible(nesModeBtn_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "nesMode", nesModeBtn_));
    nesModeBtn_.onClick = [this]() {
        if (nesModeBtn_.getToggleState())
        {
            // When user clicks PURE 2A03 NES MODE while in Polyphonic or Unison, switch immediately
            // to Classic APU (Mono) while leaving 5-Voice NES (Ch 1-5) intact if already selected!
            int curMode = playModeBox_.getSelectedId() - 1;
            if (curMode == 1 || curMode == 2)
            {
                if (auto* pm = audioProcessor.getAPVTS().getParameter("playMode"))
                    pm->setValueNotifyingHost(pm->convertTo0to1(0.0f));
            }
        }
        updateDeckVisibility();
        repaint();
    };

    nesRegionBox_.addItem("NTSC 60Hz", 1);
    nesRegionBox_.addItem("PAL 50Hz", 2);
    addAndMakeVisible(nesRegionBox_);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "nesRegion", nesRegionBox_));

    // 1c. Live 5-Voice NES Console Strip Mute & Solo Buttons
    for (int i = 0; i < 5; ++i)
    {
        const size_t u = static_cast<size_t>(i);
        voiceMuteBtns_[u].setButtonText("M");
        voiceMuteBtns_[u].setClickingTogglesState(true);
        voiceMuteBtns_[u].setToggleState(audioProcessor.getEngine().isVoiceMuted(i), juce::dontSendNotification);
        voiceMuteBtns_[u].setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1D2028));
        voiceMuteBtns_[u].setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffC83238));
        voiceMuteBtns_[u].setColour(juce::TextButton::textColourOffId, juce::Colour(0xff98A0AE));
        voiceMuteBtns_[u].setColour(juce::TextButton::textColourOnId, juce::Colour(0xffFFFFFF));
        voiceMuteBtns_[u].onClick = [this, i]() {
            audioProcessor.getEngine().setVoiceMuted(i, voiceMuteBtns_[static_cast<size_t>(i)].getToggleState());
            repaint();
        };
        addAndMakeVisible(voiceMuteBtns_[u]);

        voiceSoloBtns_[u].setButtonText("S");
        voiceSoloBtns_[u].setClickingTogglesState(true);
        voiceSoloBtns_[u].setToggleState(audioProcessor.getEngine().isVoiceSoloed(i), juce::dontSendNotification);
        voiceSoloBtns_[u].setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1D2028));
        voiceSoloBtns_[u].setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffE5B869));
        voiceSoloBtns_[u].setColour(juce::TextButton::textColourOffId, juce::Colour(0xff98A0AE));
        voiceSoloBtns_[u].setColour(juce::TextButton::textColourOnId, juce::Colour(0xff121316));
        voiceSoloBtns_[u].onClick = [this, i]() {
            audioProcessor.getEngine().setVoiceSoloed(i, voiceSoloBtns_[static_cast<size_t>(i)].getToggleState());
            repaint();
        };
        addAndMakeVisible(voiceSoloBtns_[u]);
    }

    // 2. Preset Bar
    addAndMakeVisible(presetBox_);
    const auto& presets = KindnesAudio::getFactoryPresets();
    for (size_t i = 0; i < presets.size(); ++i)
        presetBox_.addItem(presets[i].name, static_cast<int>(i + 1));
    presetBox_.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox_.onChange = [this]() {
        int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0)
        {
            audioProcessor.setCurrentProgram(idx);
            updateDpcmPreviews();
            arpPatternEditor_.setText(audioProcessor.getArpPatternStringForCurrentSetting(), false);
            updateDeckVisibility();
        }
    };

    addAndMakeVisible(prevPresetBtn_);
    prevPresetBtn_.onClick = [this]() {
        int idx = audioProcessor.getCurrentProgram() - 1;
        if (idx >= 0)
            presetBox_.setSelectedId(idx + 1, juce::sendNotificationSync);
    };

    addAndMakeVisible(nextPresetBtn_);
    nextPresetBtn_.onClick = [this]() {
        int maxIdx = static_cast<int>(KindnesAudio::getFactoryPresets().size()) - 1;
        int idx = audioProcessor.getCurrentProgram() + 1;
        if (idx <= maxIdx)
            presetBox_.setSelectedId(idx + 1, juce::sendNotificationSync);
    };

    // 3. Tabbed Deck Navigation
    auto setupTabButton = [this](juce::TextButton& btn, DeckTab tab) {
        btn.setClickingTogglesState(false);
        btn.onClick = [this, tab]() { selectDeckTab(tab); };
        addAndMakeVisible(btn);
    };
    setupTabButton(tabSynthBtn_, DeckTab::ApuSynth);
    setupTabButton(tabDrumsBtn_, DeckTab::DrumMachine);
    setupTabButton(tabDesignerBtn_, DeckTab::DrumDesigner);
    setupTabButton(tabTrackerBtn_, DeckTab::TrackerFx);
    setupTabButton(tabMasterBtn_, DeckTab::MasterDeck);

    // --- Tab 1 Card 1: Core 2A03 APU Voices, Sweep & Hardware Decay ---
    addAndMakeVisible(authenticDacToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "authenticDac", authenticDacToggle_));

    setupComboBox(pulse1DutyBox_, pulse1DutyLabel_, "P1 DUTY", { "12.5%", "25.0%", "50.0%", "75.0%", "PWM" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "pulse1Duty", pulse1DutyBox_));

    setupSlider(pulse1VolSlider_, pulse1VolLabel_, "P1 VOL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "pulse1Vol", pulse1VolSlider_));

    setupSlider(p1SweepSlider_, p1SweepLabel_, "P1 SWEEP");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "p1SweepShift", p1SweepSlider_));

    addAndMakeVisible(p1SweepUpToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "p1SweepNeg", p1SweepUpToggle_));

    setupComboBox(pulse2DutyBox_, pulse2DutyLabel_, "P2 DUTY", { "12.5%", "25.0%", "50.0%", "75.0%", "PWM" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "pulse2Duty", pulse2DutyBox_));

    setupSlider(pulse2VolSlider_, pulse2VolLabel_, "P2 VOL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "pulse2Vol", pulse2VolSlider_));

    setupSlider(p2SweepSlider_, p2SweepLabel_, "P2 SWEEP");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "p2SweepShift", p2SweepSlider_));

    addAndMakeVisible(p2SweepUpToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "p2SweepNeg", p2SweepUpToggle_));

    setupSlider(triVolSlider_, triVolLabel_, "TRI VOL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "triVol", triVolSlider_));

    setupSlider(triKickSlider_, triKickLabel_, "TRI KICK");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "triKickAttack", triKickSlider_));

    setupSlider(noiseVolSlider_, noiseVolLabel_, "NOISE VOL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "noiseVol", noiseVolSlider_));

    setupComboBox(noiseModeBox_, noiseModeLabel_, "NOISE LFSR", { "White (32k)", "Metallic (93)" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "noiseMode", noiseModeBox_));

    setupLinearSlider(noisePeriodSlider_, noisePeriodLabel_, "NOISE PERIOD (0-15)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "noisePeriod", noisePeriodSlider_));

    addAndMakeVisible(hwEnvToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "hwEnvMode", hwEnvToggle_));

    setupSlider(hwEnvPeriodSlider_, hwEnvPeriodLabel_, "HW DECAY");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "hwEnvPeriod", hwEnvPeriodSlider_));

    // --- Tab 1 Card 2: Built-In NES-Style LFOs (Square LFO & Triangle LFO) ---
    const juce::StringArray kLfoWaveItems{
        "Stepped Tri", "Sq Trill (+)", "Square (+/-)", "Saw Fall", "LFSR S&H", "Smooth Sine"
    };
    const juce::StringArray kLfoSyncItems{
        "Free Hz", "2f Trill", "4f Fast", "8f Vib", "12f Med",
        "1/4 Beat", "1/8 Beat", "1/8T", "1/16 Beat", "1/16T", "1/32 Beat"
    };

    setupComboBox(sqLfoWaveBox_, sqLfoWaveLabel_, "SQ WAVE", kLfoWaveItems);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "sqLfoWave", sqLfoWaveBox_));

    setupComboBox(sqLfoSyncBox_, sqLfoSyncLabel_, "SQ SYNC", kLfoSyncItems);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "sqLfoSync", sqLfoSyncBox_));

    setupComboBox(sqLfoTargetBox_, sqLfoTargetLabel_, "TARGET", { "P1 + P2", "P1 Only", "P2 Only", "P1/P2 Inv" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "sqLfoTarget", sqLfoTargetBox_));

    setupSlider(sqLfoRateSlider_, sqLfoRateLabel_, "SQ RATE");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "sqLfoRate", sqLfoRateSlider_));

    setupSlider(sqLfoPitchSlider_, sqLfoPitchLabel_, "SQ PITCH");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "sqLfoPitch", sqLfoPitchSlider_));

    setupSlider(sqLfoDutySlider_, sqLfoDutyLabel_, "SQ DUTY");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "sqLfoDuty", sqLfoDutySlider_));

    setupSlider(sqLfoDelaySlider_, sqLfoDelayLabel_, "SQ DELAY");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "sqLfoDelay", sqLfoDelaySlider_));

    setupComboBox(triLfoWaveBox_, triLfoWaveLabel_, "TRI WAVE", kLfoWaveItems);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "triLfoWave", triLfoWaveBox_));

    setupComboBox(triLfoSyncBox_, triLfoSyncLabel_, "TRI SYNC", kLfoSyncItems);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "triLfoSync", triLfoSyncBox_));

    setupSlider(triLfoRateSlider_, triLfoRateLabel_, "TRI RATE");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "triLfoRate", triLfoRateSlider_));

    setupSlider(triLfoPitchSlider_, triLfoPitchLabel_, "TRI PITCH");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "triLfoPitch", triLfoPitchSlider_));

    setupSlider(triLfoDelaySlider_, triLfoDelayLabel_, "TRI DELAY");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "triLfoDelay", triLfoDelaySlider_));

    // --- Tab 1 Card 3A: 2-Oscillator Artificial Echo (Pulse 1 -> Pulse 2) ---
    addAndMakeVisible(echoEnableTab1Toggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "pseudoEcho", echoEnableTab1Toggle_));

    setupComboBox(echoSyncModeBox_, echoSyncModeLabel_, "TIMING", { "Tempo Sync", "Time (ms)" });
    echoSyncModeLabel_.setVisible(false);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "echoSyncMode", echoSyncModeBox_));
    echoSyncModeBox_.onChange = [this]() {
        updateDeckVisibility();
    };

    setupComboBox(echoNoteDivBox_, echoNoteDivLabel_, "ECHO NOTE", {
        "1/64", "1/32T", "1/32", "1/16T", "1/16", "1/16D", "1/8T", "1/8", "1/8D", "1/4T", "1/4"
    });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "echoNoteDiv", echoNoteDivBox_));

    setupLinearSlider(echoTimeMsSlider_, echoTimeMsLabel_, "DELAY (ms)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "echoTimeMs", echoTimeMsSlider_));

    setupComboBox(echoDutyBox_, echoDutyLabel_, "ECHO DUTY", {
        "Match P1", "12.5% Thin", "25.0%", "50.0%", "75.0%"
    });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "echoDuty", echoDutyBox_));

    setupSlider(echoVolTab1Slider_, echoVolTab1Label_, "ECHO VOL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "pseudoEchoVol", echoVolTab1Slider_));

    setupSlider(echoRepeatsSlider_, echoRepeatsLabel_, "REPEATS");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "echoRepeats", echoRepeatsSlider_));

    setupSlider(echoPitchSemiSlider_, echoPitchSemiLabel_, "PITCH ST");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "echoPitchSemi", echoPitchSemiSlider_));

    setupSlider(echoDetuneSlider_, echoDetuneLabel_, "DETUNE");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "echoDetune", echoDetuneSlider_));

    // --- Tab 1 Card 3B: VRC6 & FDS 2C33 Expansions ---
    addAndMakeVisible(vrc6Toggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "vrc6Enabled", vrc6Toggle_));

    setupSlider(vrc6SawVolSlider_, vrc6SawVolLabel_, "VRC6 SAW");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "vrc6SawVol", vrc6SawVolSlider_));

    addAndMakeVisible(fdsToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "fdsEnabled", fdsToggle_));

    setupComboBox(fdsWaveBox_, fdsWaveLabel_, "FDS WAVE", {
        "Sine", "Triangle", "Sawtooth", "25% Pulse",
        "Organ", "Bell", "Formant Aah", "Heroic Fantasy"
    });
    fdsWaveLabel_.setVisible(false);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "fdsWave", fdsWaveBox_));

    setupSlider(fdsVolSlider_, fdsVolLabel_, "FDS VOL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "fdsVol", fdsVolSlider_));

    setupSlider(fdsModSpeedSlider_, fdsModSpeedLabel_, "FM SPEED");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "fdsModSpeed", fdsModSpeedSlider_));

    setupSlider(fdsModDepthSlider_, fdsModDepthLabel_, "FM DEPTH");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "fdsModDepth", fdsModDepthSlider_));

    setupComboBox(fdsModWaveBox_, fdsModWaveLabel_, "FM TABLE", { "Vibrato", "Metallic FM", "Laser Sweep" });
    fdsModWaveLabel_.setVisible(false);
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "fdsModWave", fdsModWaveBox_));

    // --- Tab 4: Chiptune Embellishments ---
    setupSlider(scoopSemiSlider_, scoopSemiLabel_, "PITCH SCOOP");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "scoopSemi", scoopSemiSlider_));

    setupSlider(scoopTimeSlider_, scoopTimeLabel_, "SCOOP TIME");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "scoopTime", scoopTimeSlider_));

    setupSlider(delayedVibDelaySlider_, delayedVibDelayLabel_, "VIB DELAY");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "delayedVibDelay", delayedVibDelaySlider_));

    setupSlider(delayedVibDepthSlider_, delayedVibDepthLabel_, "VIB DEPTH");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "delayedVibDepth", delayedVibDepthSlider_));

    addAndMakeVisible(dutyMorphToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "dutyMorph", dutyMorphToggle_));

    addAndMakeVisible(pseudoEchoToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "pseudoEcho", pseudoEchoToggle_));

    setupSlider(pseudoEchoDelaySlider_, pseudoEchoDelayLabel_, "ECHO (ms)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "echoTimeMs", pseudoEchoDelaySlider_));

    setupSlider(pseudoEchoVolSlider_, pseudoEchoVolLabel_, "ECHO VOL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "pseudoEchoVol", pseudoEchoVolSlider_));

    // --- Tab 2: Supercharged 1-Bit DPCM Sampler & 32-Sound Drum Machine (4 Banks x 8 Pads) ---
    setupComboBox(drumBankBox_, drumBankLabel_, "ACTIVE DRUM BANK", {
        "Bank 1: Classic 8-Bit Master Kit (01-08)",
        "Bank 2: VRC6 & FDS Synth Drums (09-16)",
        "Bank 3: Vintage 1-Bit Funk & Stabs (17-24)",
        "Bank 4: Retro Arcade Vocal & SFX (25-32)"
    });
    drumBankBox_.setSelectedId(1, juce::dontSendNotification);
    drumBankBox_.onChange = [this]() {
        int bankIdx = drumBankBox_.getSelectedId() - 1;
        if (bankIdx >= 0 && bankIdx < 4)
        {
            int firstSampleInBank = bankIdx * 8;
            dpcmSampleBox_.setSelectedId(firstSampleInBank + 1, juce::sendNotificationSync);
        }
    };

    setupComboBox(dpcmSampleBox_, dpcmSampleLabel_, "SAMPLE ROM VOICE (32)", {
        "01. Punch Bass Drum [Bank 1]", "02. Mega Crisp Snare [Bank 1]", "03. Closed Hi-Hat [Bank 1]", "04. Open Hi-Hat [Bank 1]",
        "05. 8-Bit Hand Clap [Bank 1]", "06. High Rack Tom [Bank 1]", "07. Low Floor Tom [Bank 1]", "08. Arcade Crash Cymbal [Bank 1]",
        "09. VRC6 Overdriven Kick [Bank 2]", "10. 93-Step Metallic Snare [Bank 2]", "11. Chiptune Rimshot [Bank 2]", "12. 8-Bit Arcade Cowbell [Bank 2]",
        "13. FDS 2C33 FM Simmons Tom [Bank 2]", "14. Gated Boss Battle Snare [Bank 2]", "15. Chiptune Shaker [Bank 2]", "16. FDS Metallic Ride Bell [Bank 2]",
        "17. 1-Bit Slap Bass Pop [Bank 3]", "18. 1-Bit Slap Bass Thumb [Bank 3]", "19. Orchestra Hit Major [Bank 3]", "20. Orchestra Hit Minor [Bank 3]",
        "21. Dramatic 1-Bit Timpani [Bank 3]", "22. 2A03 Deep Sub-Boom Kick [Bank 3]", "23. Slope-Overload Fuzz Snare [Bank 3]", "24. 1-Bit Vinyl Scratch [Bank 3]",
        "25. Speech: KINDNES [Bank 4]", "26. Speech: POWER UP [Bank 4]", "27. Retro Laser Zapper [Bank 4]", "28. Coin Chime B5-E6 [Bank 4]",
        "29. Jump Spring Boing [Bank 4]", "30. Boss Explosion Rumble [Bank 4]", "31. UFO Warp Siren [Bank 4]", "32. Power-Down Glitch [Bank 4]",
        "33. User Sample (Drag & Drop)"
    });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "dpcmSample", dpcmSampleBox_));
    dpcmSampleBox_.onChange = [this]() {
        updateDpcmPreviews();
    };

    addAndMakeVisible(dpcmChromaticToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "dpcmChromatic", dpcmChromaticToggle_));

    addAndMakeVisible(dpcmDrumPadsToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "dpcmDrumPads", dpcmDrumPadsToggle_));

    addAndMakeVisible(throughDpcmToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "throughDpcm", throughDpcmToggle_));

    demoBeatBtn_.setClickingTogglesState(true);
    demoBeatBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff28151A));
    demoBeatBtn_.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffB82830));
    demoBeatBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffFFD700));
    demoBeatBtn_.setColour(juce::TextButton::textColourOnId, juce::Colour(0xffFFFFFF));
    demoBeatBtn_.onClick = [this]() {
        bool on = demoBeatBtn_.getToggleState();
        if (on)
        {
            if (auto* p = audioProcessor.getAPVTS().getParameter("dpcmVol"))
            {
                if (p->getValue() < 0.2f)
                    p->setValueNotifyingHost(p->convertTo0to1(14.0f));
            }
        }
        audioProcessor.getEngine().getDPCM().setDemoBeatEnabled(on);
        demoBeatBtn_.setButtonText(on ? "STOP BEAT" : "AUTO BEAT");
    };
    addAndMakeVisible(demoBeatBtn_);

    setupLinearSlider(dpcmDeltaStepSlider_, dpcmDeltaStepLabel_, "SLEW (GRIT)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "dpcmDeltaStep", dpcmDeltaStepSlider_));

    setupLinearSlider(dpcmVelToSlewSlider_, dpcmVelToSlewLabel_, "VEL->SLEW");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "dpcmVelToSlew", dpcmVelToSlewSlider_));

    setupLinearSlider(dpcmRateSlider_, dpcmRateLabel_, "RATE INDEX");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "dpcmRate", dpcmRateSlider_));

    setupLinearSlider(dpcmVolSlider_, dpcmVolLabel_, "DPCM VOL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "dpcmVol", dpcmVolSlider_));

    static const char* kPadNames[8] = {
        "01. KICK [C]", "02. SNARE [C#]", "03. CL-HAT [D]", "04. OP-HAT [D#]",
        "05. CLAP [E]", "06. HI-TOM [F]", "07. LO-TOM [F#]", "08. CRASH [G]"
    };
    for (int i = 0; i < 8; ++i)
    {
        drumPads_[static_cast<size_t>(i)].setButtonText(kPadNames[i]);
        drumPads_[static_cast<size_t>(i)].setColour(juce::TextButton::buttonColourId, juce::Colour(0xff221418));
        drumPads_[static_cast<size_t>(i)].setColour(juce::TextButton::textColourOffId, juce::Colour(0xffE5B869));
        addAndMakeVisible(drumPads_[static_cast<size_t>(i)]);
        drumPads_[static_cast<size_t>(i)].onClick = [this, i]() {
            if (auto* p = audioProcessor.getAPVTS().getParameter("dpcmVol"))
            {
                if (p->getValue() < 0.2f)
                    p->setValueNotifyingHost(p->convertTo0to1(14.0f));
            }
            int bankBase = audioProcessor.getEngine().getActiveDrumBank() * 8;
            int sampleIdx = bankBase + i;
            audioProcessor.getEngine().triggerHybridDrumPad(sampleIdx, 1.0f);
            audioProcessor.getEngine().getDPCM().selectBuiltinSample(sampleIdx);
            dpcmSampleBox_.setSelectedId(sampleIdx + 1, juce::dontSendNotification);
            updateDpcmPreviews();
        };
    }

    // --- Tab 5: Filter, Envelope, Arp & Master ---
    setupComboBox(filterModeBox_, filterModeLabel_, "FILTER TYPE", { "LowPass", "HighPass", "BandPass", "Notch", "Bypass" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "filterMode", filterModeBox_));

    setupSlider(cutoffSlider_, cutoffLabel_, "CUTOFF");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "cutoff", cutoffSlider_));

    setupSlider(resonanceSlider_, resonanceLabel_, "RESONANCE");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "resonance", resonanceSlider_));

    addAndMakeVisible(adsrToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "useAdsr", adsrToggle_));

    setupSlider(attackSlider_, attackLabel_, "ATTACK");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "attack", attackSlider_));

    setupSlider(decaySlider_, decayLabel_, "DECAY");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "decay", decaySlider_));

    setupSlider(sustainSlider_, sustainLabel_, "SUSTAIN");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "sustain", sustainSlider_));

    setupSlider(releaseSlider_, releaseLabel_, "RELEASE");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "release", releaseSlider_));

    addAndMakeVisible(analogFilterToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "analogFilter", analogFilterToggle_));

    setupSlider(toneSlider_, toneLabel_, "TONE TILT");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "filterTone", toneSlider_));

    addAndMakeVisible(arpToggle_);
    buttonAttachments_.push_back(std::make_unique<ButtonAttachment>(audioProcessor.getAPVTS(), "arpEnabled", arpToggle_));

    setupComboBox(arpRateBox_, arpRateLabel_, "ARP SPEED", { "60Hz NTSC", "50Hz PAL", "1/16", "1/32", "1/64" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "arpRate", arpRateBox_));

    setupComboBox(arpPatternBox_, arpPatternLabel_, "ARP PATTERN",
                  { "Major", "Minor", "Octaves", "Sus4", "Fifth", "Chug", "Custom" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "arpPattern", arpPatternBox_));

    arpEditorLabel_.setFont(juce::Font(9.0f, juce::Font::bold));
    arpEditorLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff88a0b0));
    arpEditorLabel_.setText("PATTERN (STEPS & RESTS)", juce::dontSendNotification);
    addAndMakeVisible(arpEditorLabel_);

    arpPatternEditor_.setFont(juce::Font("Courier New", 12.0f, juce::Font::bold));
    arpPatternEditor_.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff121820));
    arpPatternEditor_.setColour(juce::TextEditor::textColourId, juce::Colour(0xff50e0ff));
    arpPatternEditor_.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff304050));
    arpPatternEditor_.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xff50e0ff));
    arpPatternEditor_.setText(audioProcessor.getArpPatternStringForCurrentSetting(), false);
    arpPatternEditor_.onReturnKey = [this]() {
        audioProcessor.setCustomArpPatternString(arpPatternEditor_.getText());
    };
    arpPatternEditor_.onFocusLost = [this]() {
        audioProcessor.setCustomArpPatternString(arpPatternEditor_.getText());
    };
    addAndMakeVisible(arpPatternEditor_);

    arpPatternBox_.onChange = [this]() {
        int id = arpPatternBox_.getSelectedId();
        if (id >= 1 && id <= 6)
            arpPatternEditor_.setText(audioProcessor.getArpPatternStringForCurrentSetting(), false);
        else if (id == 7)
            arpPatternEditor_.setText(audioProcessor.getCustomArpPatternString(), false);
    };

    setupSlider(vibratoSlider_, vibratoLabel_, "GLOBAL VIB");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "vibrato", vibratoSlider_));

    setupSlider(pwmDepthSlider_, pwmDepthLabel_, "AUTO-PWM");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "lfoPwm", pwmDepthSlider_));

    setupSlider(glideSlider_, glideLabel_, "GLIDE");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "glide", glideSlider_));

    setupSlider(detuneSlider_, detuneLabel_, "DETUNE");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "unisonDetune", detuneSlider_));

    setupSlider(spreadSlider_, spreadLabel_, "SPREAD");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "stereoSpread", spreadSlider_));

    setupSlider(masterTrimSlider_, masterTrimLabel_, "MASTER TRIM");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "masterTrim", masterTrimSlider_));

    // =========================================================================
    // Tab 3: Advanced Drum Sound Designer Setup
    // =========================================================================
    setupComboBox(drumDesignModeBox_, drumDesignModeLabel_, "DESIGN MODE", { "Easy (Macro)", "Flexible (Deep)" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumDesignMode", drumDesignModeBox_));
    drumDesignModeBox_.onChange = [this]() {
        updateDeckVisibility();
    };

    setupComboBox(drumTemplateBox_, drumTemplateLabel_, "DRUM TEMPLATE (17 PRESETS)", {
        "Custom User Drum",
        "01. Punch Kick", "02. Mega Snare", "03. Closed Hi-Hat", "04. Open Hi-Hat",
        "05. 8-Bit Hand Clap", "06. High Rack Tom", "07. Low Floor Tom", "08. Arcade Crash Cymbal",
        "09. VRC6 Overdriven Kick", "10. 93-Step Metallic Snare", "11. Chiptune Rimshot", "12. 8-Bit Arcade Cowbell",
        "13. FDS FM Simmons Tom", "14. Gated Boss Battle Snare", "15. Laser Zapper FX",
        "16. Boss Defeat Cataclysm", "17. Comic Spring Boing"
    });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumTemplate", drumTemplateBox_));
    drumTemplateBox_.onChange = [this]() {
        int idx = drumTemplateBox_.getSelectedId() - 1;
        if (idx > 0)
        {
            audioProcessor.getEngine().applyCustomDrumTemplate(idx);
            const auto& p = audioProcessor.getEngine().getCustomDrumParams();
            auto syncParam = [this](const char* id, float val) {
                if (auto* param = audioProcessor.getAPVTS().getParameter(id))
                    param->setValueNotifyingHost(param->convertTo0to1(val));
            };
            syncParam("drumPitchCurve", static_cast<float>(p.pitchCurve));
            syncParam("drumPitchTimeMs", p.pitchTimeMs);
            syncParam("drumClickType", static_cast<float>(p.clickType));
            syncParam("drumClickLevel", p.clickLevel);
            syncParam("drumFmRateHz", p.fmRateHz);
            syncParam("drumFmDepthHz", p.fmDepthHz);
            syncParam("drumBodyStartPitch", p.bodyStartPitchHz);
            syncParam("drumBodyEndPitch", p.bodyEndPitchHz);
            syncParam("drumBodyDecayMs", p.bodyDecayMs);
            syncParam("drumBodyWave", static_cast<float>(p.bodyWaveform));
            syncParam("drumBodyLevel", p.bodyLevel);
            syncParam("drumNoiseMode", static_cast<float>(p.noiseMode));
            syncParam("drumNoisePeriod", static_cast<float>(p.noisePeriod));
            syncParam("drumNoiseDecayMs", p.noiseDecayMs);
            syncParam("drumNoisePattern", static_cast<float>(p.noisePattern));
            syncParam("drumNoiseLevel", p.noiseLevel);
            syncParam("drumDpcmDelta", static_cast<float>(p.dpcmDeltaStep));
            syncParam("drumDpcmRate", static_cast<float>(p.dpcmRateIndex));
            syncParam("drumDpcmGrit", p.dpcmGrit);
            syncParam("drumDpcmBlend", p.dpcmBlend);
            syncParam("drumDpcmVoice", static_cast<float>(p.dpcmSampleVoice));
        }
    };

    setupComboBox(drumMidiModeBox_, drumMidiModeLabel_, "MIDI PLAY MODE", {
        "Audition Only", "MIDI Note 36 (C1 Kick / D1 Snare)", "Tuned Chromatic Synth"
    });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumMidiMode", drumMidiModeBox_));

    testDrumBtn_.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffC4323E));
    testDrumBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffFFFFFF));
    testDrumBtn_.onClick = [this]() {
        audioProcessor.triggerCustomDrum(1.0f);
    };
    addAndMakeVisible(testDrumBtn_);

    setupSlider(drumPunchSlider_, drumPunchLabel_, "PUNCH (DROP)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumMacroPunch", drumPunchSlider_));
    setupSlider(drumBodyMacroSlider_, drumBodyMacroLabel_, "BODY LENGTH");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumMacroBody", drumBodyMacroSlider_));
    setupSlider(drumSnappySlider_, drumSnappyLabel_, "SNAPPY (NOISE)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumMacroSnappy", drumSnappySlider_));
    setupSlider(drumGritSlider_, drumGritLabel_, "1-BIT GRIT");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumMacroGrit", drumGritSlider_));

    setupComboBox(drumPitchCurveBox_, drumPitchCurveLabel_, "PITCH CURVE", { "Exp Drop", "Dual Click Dive", "Laser Sweep", "Pitch Scoop", "FM Chirp" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumPitchCurve", drumPitchCurveBox_));
    setupLinearSlider(drumPitchTimeSlider_, drumPitchTimeLabel_, "SWEEP TIME (ms)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumPitchTimeMs", drumPitchTimeSlider_));

    setupSlider(drumBodyStartPitchSlider_, drumBodyStartPitchLabel_, "START FREQ (Hz)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumBodyStartPitch", drumBodyStartPitchSlider_));
    setupSlider(drumBodyEndPitchSlider_, drumBodyEndPitchLabel_, "END FREQ (Hz)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumBodyEndPitch", drumBodyEndPitchSlider_));
    setupSlider(drumBodyDecaySlider_, drumBodyDecayLabel_, "BODY DECAY (ms)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumBodyDecayMs", drumBodyDecaySlider_));
    setupComboBox(drumBodyWaveBox_, drumBodyWaveLabel_, "BODY WAVE", { "4-Bit Triangle", "Saturated Sine", "VRC6 Saw Overdrive", "25% Pulse" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumBodyWave", drumBodyWaveBox_));
    setupSlider(drumBodyLevelSlider_, drumBodyLevelLabel_, "BODY LEVEL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumBodyLevel", drumBodyLevelSlider_));

    setupComboBox(drumClickTypeBox_, drumClickTypeLabel_, "TRANSIENT CLICK", { "Off", "Impulse Spike", "Square Pop", "Noise Snap" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumClickType", drumClickTypeBox_));
    setupLinearSlider(drumClickLevelSlider_, drumClickLevelLabel_, "CLICK LEVEL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumClickLevel", drumClickLevelSlider_));

    setupComboBox(drumNoiseModeBox_, drumNoiseModeLabel_, "LFSR MODE", { "Mode 0: White (32k)", "Mode 1: Metal (93)" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumNoiseMode", drumNoiseModeBox_));
    setupSlider(drumNoisePeriodSlider_, drumNoisePeriodLabel_, "NOISE RATE (0-15)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumNoisePeriod", drumNoisePeriodSlider_));
    setupSlider(drumNoiseDecaySlider_, drumNoiseDecayLabel_, "NOISE DECAY (ms)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumNoiseDecayMs", drumNoiseDecaySlider_));
    setupComboBox(drumNoisePatternBox_, drumNoisePatternLabel_, "NOISE PATTERN", { "Single Burst", "Multi-Flam Clap", "Gated Snare", "Low-Rumble Swell", "Glitch Stutter" });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumNoisePattern", drumNoisePatternBox_));
    setupSlider(drumNoiseLevelSlider_, drumNoiseLevelLabel_, "NOISE LEVEL");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumNoiseLevel", drumNoiseLevelSlider_));

    setupSlider(drumDpcmDeltaSlider_, drumDpcmDeltaLabel_, "DELTA SLEW (1-8)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumDpcmDelta", drumDpcmDeltaSlider_));
    setupSlider(drumDpcmRateSlider_, drumDpcmRateLabel_, "RATE (0-15)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumDpcmRate", drumDpcmRateSlider_));
    setupSlider(drumDpcmGritSlider_, drumDpcmGritLabel_, "SLOPE OVERLOAD");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumDpcmGrit", drumDpcmGritSlider_));
    setupSlider(drumDpcmBlendSlider_, drumDpcmBlendLabel_, "SYNTH/DPCM BLEND");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumDpcmBlend", drumDpcmBlendSlider_));
    setupLinearSlider(drumFmRateSlider_, drumFmRateLabel_, "FM RATE (Hz)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumFmRateHz", drumFmRateSlider_));
    setupLinearSlider(drumFmDepthSlider_, drumFmDepthLabel_, "FM DEPTH (Hz)");
    sliderAttachments_.push_back(std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), "drumFmDepthHz", drumFmDepthSlider_));

    setupComboBox(drumDpcmVoiceBox_, drumDpcmVoiceLabel_, "ROM SAMPLE VOICE", {
        "01. Punch Kick", "02. Crisp Snare", "03. Closed Hat", "04. Open Hat",
        "05. Hand Clap", "06. High Tom", "07. Low Tom", "08. Crash Cymbal",
        "09. Overdrive Kick", "10. Metal Snare", "11. Rimshot", "12. Cowbell",
        "13. Simmons Tom", "14. Boss Snare", "15. Shaker", "16. Ride Bell",
        "17. Bass Pop", "18. Bass Thumb", "19. Orch Hit Maj", "20. Orch Hit Min",
        "21. Timpani", "22. Sub-Boom", "23. Fuzz Snare", "24. Vinyl Scratch",
        "25. Voice KINDNES", "26. Voice POWER UP", "27. Laser Zapper", "28. Coin Chime",
        "29. Jump Spring", "30. Boss Explosion", "31. UFO Siren", "32. Glitch"
    });
    comboAttachments_.push_back(std::make_unique<ComboBoxAttachment>(audioProcessor.getAPVTS(), "drumDpcmVoice", drumDpcmVoiceBox_));

    selectDeckTab(DeckTab::ApuSynth);
    setSize(1080, 680);
    updateDpcmPreviews();
    startTimerHz(30);
}

KindnesAudioProcessorEditor::~KindnesAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void KindnesAudioProcessorEditor::timerCallback()
{
    static const char* kBankPadNames[4][8] = {
        { "01. KICK [C]", "02. SNARE [C#]", "03. CL-HAT [D]", "04. OP-HAT [D#]",
          "05. CLAP [E]", "06. HI-TOM [F]", "07. LO-TOM [F#]", "08. CRASH [G]" },
        { "09. VRC-KCK [C]", "10. 93-SNR [C#]", "11. RIMSHOT [D]", "12. COWBELL [D#]",
          "13. FDS-TOM [E]", "14. GATESNR [F]", "15. SHAKER [F#]", "16. RIDEBEL [G]" },
        { "17. SLAP-POP [C]", "18. SLAP-SUB [C#]", "19. HIT-MAJ [D]", "20. HIT-MIN [D#]",
          "21. TIMPANI [E]", "22. SUB-KCK [F]", "23. FUZZSNR [F#]", "24. SCRATCH [G]" },
        { "25. KINDNES [C]", "26. POWERUP [C#]", "27. LASER [D]", "28. COIN [D#]",
          "29. SPRING [E]", "30. EXPLODE [F]", "31. SIREN [F#]", "32. GLITCH [G]" }
    };

    const auto& eng = audioProcessor.getEngine();
    if (presetBox_.getSelectedId() != audioProcessor.getCurrentProgram() + 1 && !presetBox_.isPopupActive())
        presetBox_.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);

    if (lastNesHardwareState_ != eng.isNesHardwareMode())
    {
        lastNesHardwareState_ = eng.isNesHardwareMode();
        updateDeckVisibility();
        repaint();
    }

    const auto& dpcm = eng.getDPCM();
    int bank = eng.getActiveDrumBank();
    if (drumBankBox_.getSelectedId() != bank + 1)
        drumBankBox_.setSelectedId(bank + 1, juce::dontSendNotification);

    for (int i = 0; i < 8; ++i)
    {
        drumPads_[static_cast<size_t>(i)].setButtonText(kBankPadNames[bank][i]);
        float act = dpcm.getPadActivity(i);
        auto baseCol = juce::Colour(0xff221418);
        auto activeCol = juce::Colour(0xffC83232);
        drumPads_[static_cast<size_t>(i)].setColour(
            juce::TextButton::buttonColourId,
            baseCol.interpolatedWith(activeCol, std::clamp(act, 0.0f, 1.0f)));
        drumPads_[static_cast<size_t>(i)].setColour(
            juce::TextButton::textColourOffId,
            act > 0.25f ? juce::Colour(0xffFFFFFF) : juce::Colour(0xffE5B869));
    }

    // Refresh 5-Voice Console Strip LEDs & Aux Badges
    repaint(648, 74, 422, 134);
}

void KindnesAudioProcessorEditor::pushScopeSamples(const float* samples, int numSamples)
{
    visualizer_.pushSamples(samples, numSamples);
}

void KindnesAudioProcessorEditor::selectDeckTab(DeckTab tab)
{
    activeTab_ = tab;

    auto updateTabStyle = [](juce::TextButton& btn, bool active) {
        if (active)
        {
            btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffA62432));
            btn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffFFFFFF));
        }
        else
        {
            btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1C1E23));
            btn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffA0A4B0));
        }
    };

    updateTabStyle(tabSynthBtn_, activeTab_ == DeckTab::ApuSynth);
    updateTabStyle(tabDrumsBtn_, activeTab_ == DeckTab::DrumMachine);
    updateTabStyle(tabDesignerBtn_, activeTab_ == DeckTab::DrumDesigner);
    updateTabStyle(tabTrackerBtn_, activeTab_ == DeckTab::TrackerFx);
    updateTabStyle(tabMasterBtn_, activeTab_ == DeckTab::MasterDeck);

    updateDeckVisibility();
    repaint();
}

void KindnesAudioProcessorEditor::updateDeckVisibility()
{
    const bool isSynth    = (activeTab_ == DeckTab::ApuSynth);
    const bool isDrums    = (activeTab_ == DeckTab::DrumMachine);
    const bool isDesigner = (activeTab_ == DeckTab::DrumDesigner);
    const bool isTracker  = (activeTab_ == DeckTab::TrackerFx);
    const bool isMaster   = (activeTab_ == DeckTab::MasterDeck);

    const bool isDesignerEasy = isDesigner && (drumDesignModeBox_.getSelectedId() <= 1);
    const bool isDesignerFlex = isDesigner && (drumDesignModeBox_.getSelectedId() == 2);
    const bool isEchoSync     = (echoSyncModeBox_.getSelectedId() <= 1);

    // --- Tab 1 Card 1: 2A03 APU Voices & Sweep ---
    pulse1DutyBox_.setVisible(isSynth);
    pulse1DutyLabel_.setVisible(isSynth);
    pulse1VolSlider_.setVisible(isSynth);
    pulse1VolLabel_.setVisible(isSynth);
    p1SweepSlider_.setVisible(isSynth);
    p1SweepLabel_.setVisible(isSynth);
    p1SweepUpToggle_.setVisible(isSynth);

    pulse2DutyBox_.setVisible(isSynth);
    pulse2DutyLabel_.setVisible(isSynth);
    pulse2VolSlider_.setVisible(isSynth);
    pulse2VolLabel_.setVisible(isSynth);
    p2SweepSlider_.setVisible(isSynth);
    p2SweepLabel_.setVisible(isSynth);
    p2SweepUpToggle_.setVisible(isSynth);

    triVolSlider_.setVisible(isSynth);
    triVolLabel_.setVisible(isSynth);
    triKickSlider_.setVisible(isSynth);
    triKickLabel_.setVisible(isSynth);

    noiseModeBox_.setVisible(isSynth);
    noiseModeLabel_.setVisible(isSynth);
    noisePeriodSlider_.setVisible(isSynth);
    noisePeriodLabel_.setVisible(isSynth);
    noiseVolSlider_.setVisible(isSynth);
    noiseVolLabel_.setVisible(isSynth);

    hwEnvToggle_.setVisible(isSynth);
    hwEnvPeriodSlider_.setVisible(isSynth);
    hwEnvPeriodLabel_.setVisible(isSynth);

    // --- Tab 1 Card 2: Square LFO & Triangle LFO ---
    sqLfoWaveBox_.setVisible(isSynth);
    sqLfoWaveLabel_.setVisible(isSynth);
    sqLfoSyncBox_.setVisible(isSynth);
    sqLfoSyncLabel_.setVisible(isSynth);
    sqLfoTargetBox_.setVisible(isSynth);
    sqLfoTargetLabel_.setVisible(isSynth);
    sqLfoRateSlider_.setVisible(isSynth);
    sqLfoRateLabel_.setVisible(isSynth);
    sqLfoPitchSlider_.setVisible(isSynth);
    sqLfoPitchLabel_.setVisible(isSynth);
    sqLfoDutySlider_.setVisible(isSynth);
    sqLfoDutyLabel_.setVisible(isSynth);
    sqLfoDelaySlider_.setVisible(isSynth);
    sqLfoDelayLabel_.setVisible(isSynth);

    triLfoWaveBox_.setVisible(isSynth);
    triLfoWaveLabel_.setVisible(isSynth);
    triLfoSyncBox_.setVisible(isSynth);
    triLfoSyncLabel_.setVisible(isSynth);
    triLfoRateSlider_.setVisible(isSynth);
    triLfoRateLabel_.setVisible(isSynth);
    triLfoPitchSlider_.setVisible(isSynth);
    triLfoPitchLabel_.setVisible(isSynth);
    triLfoDelaySlider_.setVisible(isSynth);
    triLfoDelayLabel_.setVisible(isSynth);

    // --- Tab 1 Card 3A: 2-Oscillator Echo ---
    echoEnableTab1Toggle_.setVisible(isSynth);
    echoSyncModeBox_.setVisible(isSynth);
    echoNoteDivBox_.setVisible(isSynth && isEchoSync);
    echoNoteDivLabel_.setVisible(isSynth && isEchoSync);
    echoTimeMsSlider_.setVisible(isSynth && !isEchoSync);
    echoTimeMsLabel_.setVisible(isSynth && !isEchoSync);
    echoDutyBox_.setVisible(isSynth);
    echoDutyLabel_.setVisible(isSynth);
    echoVolTab1Slider_.setVisible(isSynth);
    echoVolTab1Label_.setVisible(isSynth);
    echoRepeatsSlider_.setVisible(isSynth);
    echoRepeatsLabel_.setVisible(isSynth);
    echoPitchSemiSlider_.setVisible(isSynth);
    echoPitchSemiLabel_.setVisible(isSynth);
    echoDetuneSlider_.setVisible(isSynth);
    echoDetuneLabel_.setVisible(isSynth);

    // --- Tab 1 Card 3B: VRC6 & FDS 2C33 Expansions (hidden when Pure 2A03 NES Mode locks 5 voices) ---
    const bool showExpansions = isSynth && !audioProcessor.getEngine().isNesHardwareMode();
    vrc6Toggle_.setVisible(showExpansions);
    vrc6SawVolSlider_.setVisible(showExpansions);
    vrc6SawVolLabel_.setVisible(showExpansions);

    fdsToggle_.setVisible(showExpansions);
    fdsWaveBox_.setVisible(showExpansions);
    fdsVolSlider_.setVisible(showExpansions);
    fdsVolLabel_.setVisible(showExpansions);
    fdsModSpeedSlider_.setVisible(showExpansions);
    fdsModSpeedLabel_.setVisible(showExpansions);
    fdsModDepthSlider_.setVisible(showExpansions);
    fdsModDepthLabel_.setVisible(showExpansions);
    fdsModWaveBox_.setVisible(showExpansions);

    // --- Tab 2: Drum Machine & DPCM ---
    drumBankLabel_.setVisible(isDrums);
    drumBankBox_.setVisible(isDrums);
    dpcmSampleLabel_.setVisible(isDrums);
    dpcmSampleBox_.setVisible(isDrums);
    dpcmChromaticToggle_.setVisible(isDrums);
    dpcmDrumPadsToggle_.setVisible(isDrums);
    demoBeatBtn_.setVisible(isDrums);
    throughDpcmToggle_.setVisible(isDrums);
    dpcmDeltaStepLabel_.setVisible(isDrums);
    dpcmDeltaStepSlider_.setVisible(isDrums);
    dpcmVelToSlewLabel_.setVisible(isDrums);
    dpcmVelToSlewSlider_.setVisible(isDrums);
    dpcmRateLabel_.setVisible(isDrums);
    dpcmRateSlider_.setVisible(isDrums);
    dpcmVolLabel_.setVisible(isDrums);
    dpcmVolSlider_.setVisible(isDrums);
    for (auto& pad : drumPads_)
        pad.setVisible(isDrums);

    // --- Tab 3: Drum Sound Designer ---
    drumDesignModeLabel_.setVisible(isDesigner);
    drumDesignModeBox_.setVisible(isDesigner);
    drumTemplateLabel_.setVisible(isDesigner);
    drumTemplateBox_.setVisible(isDesigner);
    drumMidiModeLabel_.setVisible(isDesigner);
    drumMidiModeBox_.setVisible(isDesigner);
    testDrumBtn_.setVisible(isDesigner);

    drumPunchLabel_.setVisible(isDesignerEasy);
    drumPunchSlider_.setVisible(isDesignerEasy);
    drumBodyMacroLabel_.setVisible(isDesignerEasy);
    drumBodyMacroSlider_.setVisible(isDesignerEasy);
    drumSnappyLabel_.setVisible(isDesignerEasy);
    drumSnappySlider_.setVisible(isDesignerEasy);
    drumGritLabel_.setVisible(isDesignerEasy);
    drumGritSlider_.setVisible(isDesignerEasy);

    drumPitchCurveLabel_.setVisible(isDesignerFlex);
    drumPitchCurveBox_.setVisible(isDesignerFlex);
    drumPitchTimeLabel_.setVisible(isDesignerFlex);
    drumPitchTimeSlider_.setVisible(isDesignerFlex);
    drumBodyStartPitchLabel_.setVisible(isDesignerFlex);
    drumBodyStartPitchSlider_.setVisible(isDesignerFlex);
    drumBodyEndPitchLabel_.setVisible(isDesignerFlex);
    drumBodyEndPitchSlider_.setVisible(isDesignerFlex);
    drumBodyDecayLabel_.setVisible(isDesignerFlex);
    drumBodyDecaySlider_.setVisible(isDesignerFlex);
    drumBodyWaveLabel_.setVisible(isDesignerFlex);
    drumBodyWaveBox_.setVisible(isDesignerFlex);
    drumBodyLevelLabel_.setVisible(isDesignerFlex);
    drumBodyLevelSlider_.setVisible(isDesignerFlex);

    drumClickTypeLabel_.setVisible(isDesignerFlex);
    drumClickTypeBox_.setVisible(isDesignerFlex);
    drumClickLevelLabel_.setVisible(isDesignerFlex);
    drumClickLevelSlider_.setVisible(isDesignerFlex);
    drumNoiseModeLabel_.setVisible(isDesignerFlex);
    drumNoiseModeBox_.setVisible(isDesignerFlex);
    drumNoisePeriodLabel_.setVisible(isDesignerFlex);
    drumNoisePeriodSlider_.setVisible(isDesignerFlex);
    drumNoiseDecayLabel_.setVisible(isDesignerFlex);
    drumNoiseDecaySlider_.setVisible(isDesignerFlex);
    drumNoisePatternLabel_.setVisible(isDesignerFlex);
    drumNoisePatternBox_.setVisible(isDesignerFlex);
    drumNoiseLevelLabel_.setVisible(isDesignerFlex);
    drumNoiseLevelSlider_.setVisible(isDesignerFlex);

    drumDpcmDeltaLabel_.setVisible(isDesignerFlex);
    drumDpcmDeltaSlider_.setVisible(isDesignerFlex);
    drumDpcmRateLabel_.setVisible(isDesignerFlex);
    drumDpcmRateSlider_.setVisible(isDesignerFlex);
    drumDpcmGritLabel_.setVisible(isDesignerFlex);
    drumDpcmGritSlider_.setVisible(isDesignerFlex);
    drumDpcmBlendLabel_.setVisible(isDesignerFlex);
    drumDpcmBlendSlider_.setVisible(isDesignerFlex);
    drumFmRateLabel_.setVisible(isDesignerFlex);
    drumFmRateSlider_.setVisible(isDesignerFlex);
    drumFmDepthLabel_.setVisible(isDesignerFlex);
    drumFmDepthSlider_.setVisible(isDesignerFlex);
    drumDpcmVoiceLabel_.setVisible(isDesignerFlex);
    drumDpcmVoiceBox_.setVisible(isDesignerFlex);

    // --- Tab 4: Tracker Arp & Chiptune Embellishments ---
    arpToggle_.setVisible(isTracker);
    arpRateLabel_.setVisible(isTracker);
    arpRateBox_.setVisible(isTracker);
    arpPatternLabel_.setVisible(isTracker);
    arpPatternBox_.setVisible(isTracker);
    arpEditorLabel_.setVisible(isTracker);
    arpPatternEditor_.setVisible(isTracker);

    scoopSemiLabel_.setVisible(isTracker);
    scoopSemiSlider_.setVisible(isTracker);
    scoopTimeLabel_.setVisible(isTracker);
    scoopTimeSlider_.setVisible(isTracker);

    delayedVibDelayLabel_.setVisible(isTracker);
    delayedVibDelaySlider_.setVisible(isTracker);
    delayedVibDepthLabel_.setVisible(isTracker);
    delayedVibDepthSlider_.setVisible(isTracker);

    dutyMorphToggle_.setVisible(isTracker);
    pseudoEchoToggle_.setVisible(isTracker);
    pseudoEchoDelayLabel_.setVisible(isTracker);
    pseudoEchoDelaySlider_.setVisible(isTracker);
    pseudoEchoVolLabel_.setVisible(isTracker);
    pseudoEchoVolSlider_.setVisible(isTracker);

    // --- Tab 5: Master, SVF Filter, ADSR & Output ---
    authenticDacToggle_.setVisible(isMaster);
    filterModeLabel_.setVisible(isMaster);
    filterModeBox_.setVisible(isMaster);
    analogFilterToggle_.setVisible(isMaster);
    cutoffLabel_.setVisible(isMaster);
    cutoffSlider_.setVisible(isMaster);
    resonanceLabel_.setVisible(isMaster);
    resonanceSlider_.setVisible(isMaster);
    toneLabel_.setVisible(isMaster);
    toneSlider_.setVisible(isMaster);

    adsrToggle_.setVisible(isMaster);
    attackLabel_.setVisible(isMaster);
    attackSlider_.setVisible(isMaster);
    decayLabel_.setVisible(isMaster);
    decaySlider_.setVisible(isMaster);
    sustainLabel_.setVisible(isMaster);
    sustainSlider_.setVisible(isMaster);
    releaseLabel_.setVisible(isMaster);
    releaseSlider_.setVisible(isMaster);

    glideLabel_.setVisible(isMaster);
    glideSlider_.setVisible(isMaster);
    vibratoLabel_.setVisible(isMaster);
    vibratoSlider_.setVisible(isMaster);
    pwmDepthLabel_.setVisible(isMaster);
    pwmDepthSlider_.setVisible(isMaster);
    detuneLabel_.setVisible(isMaster);
    detuneSlider_.setVisible(isMaster);
    spreadLabel_.setVisible(isMaster);
    spreadSlider_.setVisible(isMaster);
    masterTrimLabel_.setVisible(isMaster);
    masterTrimSlider_.setVisible(isMaster);
}

void KindnesAudioProcessorEditor::updateDpcmPreviews()
{
    const auto& dpcm = audioProcessor.getEngine().getDPCM();
    visualizer_.setDpcmPreviews(dpcm.getOriginalPcmWaveform(), dpcm.getReconstructedWaveform());
}

void KindnesAudioProcessorEditor::setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 13);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(9.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xffC4C7CE));
    addAndMakeVisible(label);
}

void KindnesAudioProcessorEditor::setupLinearSlider(juce::Slider& slider, juce::Label& label, const juce::String& text)
{
    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centredLeft);
    label.setFont(juce::Font(9.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xffC4C7CE));
    addAndMakeVisible(label);
}

void KindnesAudioProcessorEditor::setupComboBox(juce::ComboBox& box, juce::Label& label, const juce::String& text, const juce::StringArray& items)
{
    for (int i = 0; i < items.size(); ++i)
        box.addItem(items[i], i + 1);
    addAndMakeVisible(box);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(9.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xffC4C7CE));
    addAndMakeVisible(label);
}

bool KindnesAudioProcessorEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        if (f.endsWithIgnoreCase(".wav") || f.endsWithIgnoreCase(".aif") || f.endsWithIgnoreCase(".aiff") || f.endsWithIgnoreCase(".mp3"))
            return true;
    }
    return false;
}

void KindnesAudioProcessorEditor::filesDropped(const juce::StringArray& files, int, int)
{
    if (files.isEmpty())
        return;

    juce::File file(files[0]);
    juce::AudioFormatManager formatMgr;
    formatMgr.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(formatMgr.createReaderFor(file));
    if (reader != nullptr)
    {
        juce::AudioBuffer<float> buffer(1, static_cast<int>(reader->lengthInSamples));
        reader->read(&buffer, 0, static_cast<int>(reader->lengthInSamples), 0, true, false);
        audioProcessor.getEngine().loadDPCMFile(buffer.getReadPointer(0), buffer.getNumSamples(), static_cast<float>(reader->sampleRate));
        dpcmSampleBox_.setSelectedId(33, juce::dontSendNotification);
        updateDpcmPreviews();
    }
}

void KindnesAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // 1. Matte Carbon Chassis Background
    g.setColour(juce::Colour(0xff121316));
    g.fillAll();

    juce::ColourGradient grad(juce::Colour(0xff16171C), 0, 0, juce::Colour(0xff0C0D10), 0, bounds.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRect(bounds);

    // 2. Vintage Famicom Crimson Header Bar
    auto headerBounds = bounds.removeFromTop(44.0f);
    g.setColour(juce::Colour(0xff8C1D24));
    g.fillRect(headerBounds);

    g.setColour(juce::Colour(0xffFFD700));
    g.fillRect(0.0f, 42.0f, bounds.getWidth(), 2.0f);

    // Title Badge (Pure 7-Bit ASCII Literals)
    g.setFont(juce::Font(20.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xffFFFFFF));
    g.drawText("KINDNES", 16, 6, 110, 32, juce::Justification::left, false);

    g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xffE5B869));
    g.drawText("v0.0.5 | 5-VOICE 2A03 MODULE, DUAL NES LFO & ECHO SYNTH", 122, 13, 450, 18, juce::Justification::left, false);

    // Helper for hardware rack cards
    auto drawCard = [&](juce::Rectangle<float> cardArea, const juce::String& title)
    {
        g.setColour(juce::Colour(0xff17181D));
        g.fillRoundedRectangle(cardArea, 4.0f);
        g.setColour(juce::Colour(0xff272A34));
        g.drawRoundedRectangle(cardArea, 4.0f, 1.0f);

        auto titleArea = cardArea.removeFromTop(20.0f);
        g.setColour(juce::Colour(0x18000000));
        g.fillRect(titleArea);

        g.setFont(juce::Font(9.5f, juce::Font::bold));
        g.setColour(juce::Colour(0xffE5B869));
        g.drawText(title, titleArea.reduced(8.0f, 0.0f), juce::Justification::centredLeft, false);
    };

    // 3. Live 5-Voice NES Console Strip (Right of Visualizer: x=652, y=76, w=414, h=128)
    {
        const auto& eng = audioProcessor.getEngine();
        const bool is5ChMode = (eng.getPlayMode() == KindnesDSP::KindnesEngine::PlayMode::Nes5VoiceModule);
        const juce::String stripTitle = is5ChMode
            ? "5-VOICE NES MODULE (MIDI CH 1-5 | MULTI-OUT)"
            : "2A03 5-CHANNEL CONSOLE STRIP & MULTI-OUT";
        drawCard(juce::Rectangle<float>(652.0f, 76.0f, 414.0f, 128.0f), stripTitle);

        static const char* kVoiceNames[5] = { "CH1 P1", "CH2 P2", "CH3 TRI", "CH4 NOI", "CH5 DMC" };
        static const char* kAuxLabels[5]  = { "OUT 2", "OUT 3", "OUT 4", "OUT 5", "OUT 6" };

        const float startX = 660.0f;
        const float colW   = 76.0f;
        const float gap    = 4.5f;

        for (int v = 0; v < 5; ++v)
        {
            const float cx = startX + static_cast<float>(v) * (colW + gap);
            juce::Rectangle<float> lane(cx, 100.0f, colW, 76.0f);
            g.setColour(juce::Colour(0xff101216));
            g.fillRoundedRectangle(lane, 3.0f);
            g.setColour(juce::Colour(0xff242832));
            g.drawRoundedRectangle(lane, 3.0f, 1.0f);

            // Channel Name
            g.setFont(juce::Font(8.5f, juce::Font::bold));
            g.setColour(juce::Colour(0xffD8DCE6));
            g.drawText(kVoiceNames[v], static_cast<int>(cx), 102, static_cast<int>(colW), 12, juce::Justification::centred, false);

            // Routing Badge (MAIN vs OUT 2..6 when Aux is enabled in DAW)
            const bool toAux = eng.isVoiceRoutedToAux(v);
            juce::Rectangle<float> badge(cx + 8.0f, 116.0f, colW - 16.0f, 13.0f);
            g.setColour(toAux ? juce::Colour(0x3000E5FF) : juce::Colour(0x22E5B869));
            g.fillRoundedRectangle(badge, 2.0f);
            g.setColour(toAux ? juce::Colour(0xff00E5FF) : juce::Colour(0xffE5B869));
            g.setFont(juce::Font(8.0f, juce::Font::bold));
            g.drawText(toAux ? kAuxLabels[v] : "MAIN", badge.toNearestInt(), juce::Justification::centred, false);

            // 8-Segment 4-Bit LED Level Bar (0..15)
            const float lvl4Bit = eng.getVoiceMeterLevel4Bit(v); // 0..15
            const int litSegs = std::clamp(static_cast<int>(std::ceil((lvl4Bit / 15.0f) * 8.0f)), 0, 8);
            const float barX = cx + 10.0f;
            const float barW = colW - 20.0f;
            for (int seg = 0; seg < 8; ++seg)
            {
                const float segY = 166.0f - static_cast<float>(seg) * 4.8f;
                juce::Rectangle<float> segRect(barX, segY, barW, 3.3f);
                if (seg < litSegs)
                {
                    g.setColour(seg >= 6 ? juce::Colour(0xffFF5252)
                              : (seg >= 4 ? juce::Colour(0xffFFD700) : juce::Colour(0xff38E58B)));
                }
                else
                {
                    g.setColour(juce::Colour(0xff1A1D24));
                }
                g.fillRect(segRect);
            }
        }
    }

    // 4. Draw Active Deck Cards (y = 246..654, h = 408)
    if (activeTab_ == DeckTab::ApuSynth)
    {
        drawCard(juce::Rectangle<float>(14, 246, 366, 408), "2A03 APU VOICES, SWEEP & 240Hz HW ENVELOPE");
        drawCard(juce::Rectangle<float>(388, 246, 342, 408), "NES-STYLE LFOs: SQUARE (P1+P2) & TRIANGLE");
        drawCard(juce::Rectangle<float>(738, 246, 328, 222), "2-OSC ARTIFICIAL ECHO (PULSE 1 -> PULSE 2)");
        drawCard(juce::Rectangle<float>(738, 476, 328, 178), "CARTRIDGE EXPANSIONS (VRC6 & FDS 2C33)");

        // Divider & sub-headers inside Card 2 (Square LFO vs Triangle LFO)
        g.setColour(juce::Colour(0xff272A34));
        g.drawLine(396.0f, 474.0f, 722.0f, 474.0f, 1.0f);

        g.setFont(juce::Font(8.8f, juce::Font::bold));
        g.setColour(juce::Colour(0xff50E0FF));
        g.drawText("SQUARE LFO (SHARED BY PULSE 1 & PULSE 2)", 398, 268, 320, 13, juce::Justification::centredLeft, false);
        g.drawText("TRIANGLE LFO (DEDICATED PITCH / TRILL)", 398, 480, 320, 13, juce::Justification::centredLeft, false);

        if (audioProcessor.getEngine().isNesHardwareMode())
        {
            juce::Rectangle<float> lockBox(748.0f, 506.0f, 308.0f, 136.0f);
            g.setColour(juce::Colour(0xff111318));
            g.fillRoundedRectangle(lockBox, 4.0f);
            g.setColour(juce::Colour(0x55E5B869));
            g.drawRoundedRectangle(lockBox, 4.0f, 1.0f);

            g.setColour(juce::Colour(0xffE5B869));
            g.setFont(juce::Font(10.5f, juce::Font::bold));
            g.drawText("PURE 2A03 HARDWARE LOCK ACTIVE", 756, 544, 292, 18, juce::Justification::centred, false);

            g.setColour(juce::Colour(0xff9AA0AE));
            g.setFont(juce::Font(9.0f, juce::Font::plain));
            g.drawText("Strict 5-Voice 2A03 Silicon (VRC6 & FDS Bypassed)", 756, 566, 292, 16, juce::Justification::centred, false);
            g.drawText("11-Bit Timer Quantization | 60/50Hz Frame LFOs", 756, 584, 292, 16, juce::Justification::centred, false);
        }
    }
    else if (activeTab_ == DeckTab::DrumMachine)
    {
        drawCard(juce::Rectangle<float>(14, 246, 1052, 120), "1-BIT DPCM HARDWARE SAMPLER & BANK SELECT (32 BUILT-IN VOICES)");
        drawCard(juce::Rectangle<float>(14, 374, 1052, 280), "8-PAD HYBRID CHIPTUNE DRUM MACHINE (PUNCH DIVE + NOISE TRANSIENT + 1-BIT DPCM)");
    }
    else if (activeTab_ == DeckTab::DrumDesigner)
    {
        const bool isEasy = (drumDesignModeBox_.getSelectedId() <= 1);
        if (isEasy)
        {
            drawCard(juce::Rectangle<float>(14, 246, 1052, 114), "ADVANCED DRUM ARCHITECTURE & INSTANT TEMPLATES");
            drawCard(juce::Rectangle<float>(14, 368, 1052, 286), "EASY MACRO SCULPTING (PUNCH, BODY, SNAPPY, 1-BIT GRIT)");
        }
        else
        {
            drawCard(juce::Rectangle<float>(14, 246, 1052, 74), "SURGICAL PARAMETERS & LIVE REAL-TIME AUDITION");
            drawCard(juce::Rectangle<float>(14, 328, 340, 326), "1. TONAL BODY & MULTI-CURVE PITCH ENGINE");
            drawCard(juce::Rectangle<float>(364, 328, 340, 326), "2. LFSR NOISE & TRANSIENT CLICK");
            drawCard(juce::Rectangle<float>(714, 328, 352, 326), "3. 1-BIT DPCM DELTA CRUSHER & FM");
        }
    }
    else if (activeTab_ == DeckTab::TrackerFx)
    {
        drawCard(juce::Rectangle<float>(14, 246, 518, 408), "60Hz / 50Hz FRAME SEQUENCER ARPEGGIATOR");
        drawCard(juce::Rectangle<float>(542, 246, 524, 408), "TRACKER CHIPTUNE EMBELLISHMENTS & ECHO MIRROR");
    }
    else if (activeTab_ == DeckTab::MasterDeck)
    {
        drawCard(juce::Rectangle<float>(14, 246, 518, 408), "SVF RESONANT FILTER & ANALOG MOTHERBOARD STAGE");
        drawCard(juce::Rectangle<float>(542, 246, 524, 408), "ADSR ENVELOPE, STEREO UNISON & OUTPUT STAGE");
    }

    // Drag & Drop Hint at bottom
    g.setFont(juce::Font(9.5f, juce::Font::italic));
    g.setColour(juce::Colour(0x60D0D2D6));
    g.drawText("DRAG & DROP ANY AUDIO FILE (.WAV / .AIF / .MP3) TO AUTO-ENCODE 1-BIT DELTA MODULATION",
               0, getHeight() - 20, getWidth(), 16, juce::Justification::centred, false);
}

void KindnesAudioProcessorEditor::resized()
{
    // 0. Always-Visible Top Header NES Mode Controls
    playModeBox_.setBounds(582, 10, 190, 24);
    nesModeBtn_.setBounds(780, 10, 162, 24);
    nesRegionBox_.setBounds(950, 10, 116, 24);

    // 1. Preset Selector Bar
    prevPresetBtn_.setBounds(14, 48, 28, 24);
    presetBox_.setBounds(46, 48, 988, 24);
    nextPresetBtn_.setBounds(1038, 48, 28, 24);

    // 2. Visualizer (Left) & 5-Voice Console Strip Mute/Solo Buttons (Right)
    visualizer_.setBounds(14, 76, 630, 128);

    {
        const int startX = 660;
        const int colW   = 76;
        const float gap  = 4.5f;
        for (int v = 0; v < 5; ++v)
        {
            const int cx = startX + static_cast<int>(std::round(static_cast<float>(v) * (static_cast<float>(colW) + gap)));
            const size_t u = static_cast<size_t>(v);
            voiceMuteBtns_[u].setBounds(cx + 4, 180, 32, 18);
            voiceSoloBtns_[u].setBounds(cx + 40, 180, 32, 18);
        }
    }

    // 3. Tabbed Deck Navigation Bar (y = 210, h = 30)
    const int tabY = 210;
    const int tabH = 30;
    const int tabGap = 8;
    const int tabW = (1052 - (4 * tabGap)) / 5; // 204px each
    tabSynthBtn_.setBounds(14 + 0 * (tabW + tabGap), tabY, tabW, tabH);
    tabDrumsBtn_.setBounds(14 + 1 * (tabW + tabGap), tabY, tabW, tabH);
    tabDesignerBtn_.setBounds(14 + 2 * (tabW + tabGap), tabY, tabW, tabH);
    tabTrackerBtn_.setBounds(14 + 3 * (tabW + tabGap), tabY, tabW, tabH);
    tabMasterBtn_.setBounds(14 + 4 * (tabW + tabGap), tabY, tabW, tabH);

    // =========================================================================
    // --- TAB 1: APU VOICES, DUAL NES LFOs & 2-OSC ECHO (y = 246, h = 408) ---
    // =========================================================================
    // Card 1 (x = 14, w = 366): 2A03 APU Voices, Sweep & Hardware Decay
    pulse1DutyLabel_.setBounds(24, 272, 102, 13);
    pulse1DutyBox_.setBounds(24, 286, 102, 22);
    pulse1VolLabel_.setBounds(24, 314, 102, 13);
    pulse1VolSlider_.setBounds(24, 328, 102, 74);

    pulse2DutyLabel_.setBounds(136, 272, 102, 13);
    pulse2DutyBox_.setBounds(136, 286, 102, 22);
    pulse2VolLabel_.setBounds(136, 314, 102, 13);
    pulse2VolSlider_.setBounds(136, 328, 102, 74);

    p1SweepLabel_.setBounds(246, 272, 60, 13);
    p1SweepSlider_.setBounds(246, 286, 60, 68);
    p1SweepUpToggle_.setBounds(246, 358, 62, 18);

    p2SweepLabel_.setBounds(310, 272, 60, 13);
    p2SweepSlider_.setBounds(310, 286, 60, 68);
    p2SweepUpToggle_.setBounds(310, 358, 62, 18);

    // Row 2: Triangle, Tri Kick->Bass, Noise Vol, HW Decay Period
    triVolLabel_.setBounds(22, 412, 82, 13);
    triVolSlider_.setBounds(22, 426, 82, 74);

    triKickLabel_.setBounds(108, 412, 82, 13);
    triKickSlider_.setBounds(108, 426, 82, 74);

    noiseVolLabel_.setBounds(194, 412, 82, 13);
    noiseVolSlider_.setBounds(194, 426, 82, 74);

    hwEnvPeriodLabel_.setBounds(280, 412, 86, 13);
    hwEnvPeriodSlider_.setBounds(280, 426, 86, 74);

    // Row 3: Noise LFSR Mode, Noise Period (0-15) & 240Hz Hardware Envelope Toggle
    noiseModeLabel_.setBounds(24, 514, 130, 13);
    noiseModeBox_.setBounds(24, 528, 130, 22);

    noisePeriodLabel_.setBounds(166, 514, 202, 13);
    noisePeriodSlider_.setBounds(166, 528, 202, 22);

    hwEnvToggle_.setBounds(24, 566, 200, 22);

    // Card 2 (x = 388, w = 342): Square LFO (top) & Triangle LFO (bottom)
    sqLfoWaveLabel_.setBounds(398, 286, 108, 12);
    sqLfoWaveBox_.setBounds(398, 300, 108, 22);
    sqLfoSyncLabel_.setBounds(512, 286, 104, 12);
    sqLfoSyncBox_.setBounds(512, 300, 104, 22);
    sqLfoTargetLabel_.setBounds(622, 286, 98, 12);
    sqLfoTargetBox_.setBounds(622, 300, 98, 22);

    sqLfoRateLabel_.setBounds(396, 332, 78, 13);
    sqLfoRateSlider_.setBounds(396, 346, 78, 74);
    sqLfoPitchLabel_.setBounds(478, 332, 78, 13);
    sqLfoPitchSlider_.setBounds(478, 346, 78, 74);
    sqLfoDutyLabel_.setBounds(560, 332, 78, 13);
    sqLfoDutySlider_.setBounds(560, 346, 78, 74);
    sqLfoDelayLabel_.setBounds(642, 332, 78, 13);
    sqLfoDelaySlider_.setBounds(642, 346, 78, 74);

    // Triangle LFO (y = 480..646)
    triLfoWaveLabel_.setBounds(398, 498, 154, 12);
    triLfoWaveBox_.setBounds(398, 512, 154, 22);
    triLfoSyncLabel_.setBounds(562, 498, 158, 12);
    triLfoSyncBox_.setBounds(562, 512, 158, 22);

    triLfoRateLabel_.setBounds(398, 544, 100, 13);
    triLfoRateSlider_.setBounds(398, 558, 100, 76);
    triLfoPitchLabel_.setBounds(508, 544, 100, 13);
    triLfoPitchSlider_.setBounds(508, 558, 100, 76);
    triLfoDelayLabel_.setBounds(618, 544, 100, 13);
    triLfoDelaySlider_.setBounds(618, 558, 100, 76);

    // Card 3A (x = 738, y = 246, w = 328, h = 222): 2-Oscillator Artificial Echo
    echoEnableTab1Toggle_.setBounds(748, 272, 142, 22);
    echoSyncModeBox_.setBounds(896, 272, 160, 22);

    echoNoteDivLabel_.setBounds(748, 300, 148, 12);
    echoNoteDivBox_.setBounds(748, 314, 148, 22);
    echoTimeMsLabel_.setBounds(748, 300, 148, 12);
    echoTimeMsSlider_.setBounds(748, 314, 148, 22);

    echoDutyLabel_.setBounds(906, 300, 150, 12);
    echoDutyBox_.setBounds(906, 314, 150, 22);

    echoVolTab1Label_.setBounds(746, 346, 74, 13);
    echoVolTab1Slider_.setBounds(746, 360, 74, 74);
    echoRepeatsLabel_.setBounds(824, 346, 74, 13);
    echoRepeatsSlider_.setBounds(824, 360, 74, 74);
    echoPitchSemiLabel_.setBounds(902, 346, 74, 13);
    echoPitchSemiSlider_.setBounds(902, 360, 74, 74);
    echoDetuneLabel_.setBounds(980, 346, 74, 13);
    echoDetuneSlider_.setBounds(980, 360, 74, 74);

    // Card 3B (x = 738, y = 476, w = 328, h = 178): VRC6 & FDS 2C33 Expansions
    vrc6Toggle_.setBounds(748, 498, 145, 20);
    fdsToggle_.setBounds(906, 498, 145, 20);
    fdsWaveBox_.setBounds(748, 522, 150, 20);
    fdsModWaveBox_.setBounds(906, 522, 150, 20);

    vrc6SawVolLabel_.setBounds(746, 548, 74, 13);
    vrc6SawVolSlider_.setBounds(746, 562, 74, 70);
    fdsVolLabel_.setBounds(824, 548, 74, 13);
    fdsVolSlider_.setBounds(824, 562, 74, 70);
    fdsModSpeedLabel_.setBounds(902, 548, 74, 13);
    fdsModSpeedSlider_.setBounds(902, 562, 74, 70);
    fdsModDepthLabel_.setBounds(980, 548, 74, 13);
    fdsModDepthSlider_.setBounds(980, 562, 74, 70);

    // =========================================================================
    // --- TAB 2: DRUM MACHINE & DPCM (y = 246, h = 408) ---
    // =========================================================================
    drumBankLabel_.setBounds(26, 272, 255, 13);
    drumBankBox_.setBounds(26, 287, 255, 24);

    dpcmSampleLabel_.setBounds(296, 272, 240, 13);
    dpcmSampleBox_.setBounds(296, 287, 240, 24);

    dpcmChromaticToggle_.setBounds(552, 272, 175, 20);
    dpcmDrumPadsToggle_.setBounds(552, 294, 175, 20);

    demoBeatBtn_.setBounds(740, 272, 150, 24);
    throughDpcmToggle_.setBounds(740, 298, 160, 20);

    dpcmDeltaStepLabel_.setBounds(26, 322, 110, 13);
    dpcmDeltaStepSlider_.setBounds(26, 336, 160, 22);

    dpcmVelToSlewLabel_.setBounds(206, 322, 110, 13);
    dpcmVelToSlewSlider_.setBounds(206, 336, 160, 22);

    dpcmRateLabel_.setBounds(386, 322, 110, 13);
    dpcmRateSlider_.setBounds(386, 336, 160, 22);

    dpcmVolLabel_.setBounds(566, 322, 110, 13);
    dpcmVolSlider_.setBounds(566, 336, 160, 22);

    const int gridStartX = 28;
    const int gridStartY = 404;
    const int padWidth = 244;
    const int padHeight = 108;
    const int padSpacingX = 16;
    const int padSpacingY = 16;

    for (int i = 0; i < 8; ++i)
    {
        int col = i % 4;
        int row = i / 4;
        drumPads_[static_cast<size_t>(i)].setBounds(
            gridStartX + col * (padWidth + padSpacingX),
            gridStartY + row * (padHeight + padSpacingY),
            padWidth,
            padHeight);
    }

    // =========================================================================
    // --- TAB 3: ADVANCED DRUM SOUND DESIGNER (y = 246, h = 408) ---
    // =========================================================================
    const bool isDesignerEasyMode = (drumDesignModeBox_.getSelectedId() <= 1);
    if (isDesignerEasyMode)
    {
        drumDesignModeLabel_.setBounds(26, 272, 155, 13);
        drumDesignModeBox_.setBounds(26, 287, 155, 24);

        drumTemplateLabel_.setBounds(194, 272, 225, 13);
        drumTemplateBox_.setBounds(194, 287, 225, 24);

        drumMidiModeLabel_.setBounds(432, 272, 225, 13);
        drumMidiModeBox_.setBounds(432, 287, 225, 24);

        testDrumBtn_.setBounds(674, 274, 376, 44);

        const int mY = 404;
        const int mW = 220;
        drumPunchLabel_.setBounds(40, mY, mW, 15);
        drumPunchSlider_.setBounds(40, mY + 18, mW, 180);

        drumBodyMacroLabel_.setBounds(296, mY, mW, 15);
        drumBodyMacroSlider_.setBounds(296, mY + 18, mW, 180);

        drumSnappyLabel_.setBounds(552, mY, mW, 15);
        drumSnappySlider_.setBounds(552, mY + 18, mW, 180);

        drumGritLabel_.setBounds(808, mY, mW, 15);
        drumGritSlider_.setBounds(808, mY + 18, mW, 180);
    }
    else
    {
        drumDesignModeLabel_.setBounds(26, 264, 155, 13);
        drumDesignModeBox_.setBounds(26, 278, 155, 24);

        drumTemplateLabel_.setBounds(194, 264, 225, 13);
        drumTemplateBox_.setBounds(194, 278, 225, 24);

        drumMidiModeLabel_.setBounds(432, 264, 225, 13);
        drumMidiModeBox_.setBounds(432, 278, 225, 24);

        testDrumBtn_.setBounds(674, 266, 376, 40);

        drumPitchCurveLabel_.setBounds(26, 352, 146, 13);
        drumPitchCurveBox_.setBounds(26, 366, 146, 22);
        drumPitchTimeLabel_.setBounds(186, 352, 154, 13);
        drumPitchTimeSlider_.setBounds(186, 366, 154, 22);

        drumBodyStartPitchLabel_.setBounds(26, 398, 146, 13);
        drumBodyStartPitchSlider_.setBounds(26, 412, 146, 72);
        drumBodyEndPitchLabel_.setBounds(186, 398, 146, 13);
        drumBodyEndPitchSlider_.setBounds(186, 412, 146, 72);

        drumBodyDecayLabel_.setBounds(26, 492, 146, 13);
        drumBodyDecaySlider_.setBounds(26, 506, 146, 72);
        drumBodyLevelLabel_.setBounds(186, 492, 146, 13);
        drumBodyLevelSlider_.setBounds(186, 506, 146, 72);

        drumBodyWaveLabel_.setBounds(26, 588, 306, 13);
        drumBodyWaveBox_.setBounds(26, 602, 306, 24);

        drumClickTypeLabel_.setBounds(376, 352, 146, 13);
        drumClickTypeBox_.setBounds(376, 366, 146, 22);
        drumClickLevelLabel_.setBounds(536, 352, 154, 13);
        drumClickLevelSlider_.setBounds(536, 366, 154, 22);

        drumNoiseModeLabel_.setBounds(376, 398, 146, 13);
        drumNoiseModeBox_.setBounds(376, 412, 146, 24);
        drumNoisePeriodLabel_.setBounds(536, 398, 146, 13);
        drumNoisePeriodSlider_.setBounds(536, 412, 146, 72);

        drumNoiseDecayLabel_.setBounds(376, 492, 146, 13);
        drumNoiseDecaySlider_.setBounds(376, 506, 146, 72);
        drumNoiseLevelLabel_.setBounds(536, 492, 146, 13);
        drumNoiseLevelSlider_.setBounds(536, 506, 146, 72);

        drumNoisePatternLabel_.setBounds(376, 588, 306, 13);
        drumNoisePatternBox_.setBounds(376, 602, 306, 24);

        drumFmRateLabel_.setBounds(726, 352, 156, 13);
        drumFmRateSlider_.setBounds(726, 366, 156, 22);
        drumFmDepthLabel_.setBounds(894, 352, 156, 13);
        drumFmDepthSlider_.setBounds(894, 366, 156, 22);

        drumDpcmDeltaLabel_.setBounds(726, 398, 156, 13);
        drumDpcmDeltaSlider_.setBounds(726, 412, 156, 72);
        drumDpcmRateLabel_.setBounds(894, 398, 156, 13);
        drumDpcmRateSlider_.setBounds(894, 412, 156, 72);

        drumDpcmGritLabel_.setBounds(726, 492, 156, 13);
        drumDpcmGritSlider_.setBounds(726, 506, 156, 72);
        drumDpcmBlendLabel_.setBounds(894, 492, 156, 13);
        drumDpcmBlendSlider_.setBounds(894, 506, 156, 72);

        drumDpcmVoiceLabel_.setBounds(726, 588, 324, 13);
        drumDpcmVoiceBox_.setBounds(726, 602, 324, 24);
    }

    // =========================================================================
    // --- TAB 4: TRACKER ARP & CHIPTUNE EMBELLISHMENTS (y = 246, h = 408) ---
    // =========================================================================
    arpToggle_.setBounds(26, 276, 140, 22);
    arpRateLabel_.setBounds(184, 276, 145, 13);
    arpRateBox_.setBounds(184, 291, 145, 22);

    arpPatternLabel_.setBounds(26, 324, 145, 13);
    arpPatternBox_.setBounds(26, 339, 145, 22);

    arpEditorLabel_.setBounds(26, 376, 480, 13);
    arpPatternEditor_.setBounds(26, 394, 480, 40);

    scoopSemiLabel_.setBounds(556, 276, 110, 13);
    scoopSemiSlider_.setBounds(556, 291, 110, 82);
    scoopTimeLabel_.setBounds(680, 276, 110, 13);
    scoopTimeSlider_.setBounds(680, 291, 110, 82);

    delayedVibDelayLabel_.setBounds(804, 276, 110, 13);
    delayedVibDelaySlider_.setBounds(804, 291, 110, 82);
    delayedVibDepthLabel_.setBounds(928, 276, 110, 13);
    delayedVibDepthSlider_.setBounds(928, 291, 110, 82);

    dutyMorphToggle_.setBounds(556, 392, 200, 22);
    pseudoEchoToggle_.setBounds(770, 392, 200, 22);

    pseudoEchoDelayLabel_.setBounds(556, 430, 150, 13);
    pseudoEchoDelaySlider_.setBounds(556, 444, 150, 82);
    pseudoEchoVolLabel_.setBounds(730, 430, 150, 13);
    pseudoEchoVolSlider_.setBounds(730, 444, 150, 82);

    // =========================================================================
    // --- TAB 5: MASTER, SVF FILTER, ADSR & OUTPUT (y = 246, h = 408) ---
    // =========================================================================
    filterModeLabel_.setBounds(26, 276, 145, 13);
    filterModeBox_.setBounds(26, 291, 145, 22);
    analogFilterToggle_.setBounds(186, 290, 165, 24);
    authenticDacToggle_.setBounds(358, 290, 155, 24);

    cutoffLabel_.setBounds(26, 330, 110, 13);
    cutoffSlider_.setBounds(26, 344, 110, 84);
    resonanceLabel_.setBounds(152, 330, 110, 13);
    resonanceSlider_.setBounds(152, 344, 110, 84);
    toneLabel_.setBounds(278, 330, 110, 13);
    toneSlider_.setBounds(278, 344, 110, 84);

    glideLabel_.setBounds(26, 456, 110, 13);
    glideSlider_.setBounds(26, 470, 110, 84);
    vibratoLabel_.setBounds(152, 456, 110, 13);
    vibratoSlider_.setBounds(152, 470, 110, 84);
    pwmDepthLabel_.setBounds(278, 456, 110, 13);
    pwmDepthSlider_.setBounds(278, 470, 110, 84);

    adsrToggle_.setBounds(556, 276, 165, 22);
    attackLabel_.setBounds(556, 310, 80, 13);
    attackSlider_.setBounds(556, 324, 80, 84);
    decayLabel_.setBounds(648, 310, 80, 13);
    decaySlider_.setBounds(648, 324, 80, 84);
    sustainLabel_.setBounds(740, 310, 80, 13);
    sustainSlider_.setBounds(740, 324, 80, 84);
    releaseLabel_.setBounds(832, 310, 80, 13);
    releaseSlider_.setBounds(832, 324, 80, 84);

    detuneLabel_.setBounds(556, 434, 110, 13);
    detuneSlider_.setBounds(556, 448, 110, 84);
    spreadLabel_.setBounds(680, 434, 110, 13);
    spreadSlider_.setBounds(680, 448, 110, 84);

    masterTrimLabel_.setBounds(824, 430, 180, 14);
    masterTrimSlider_.setBounds(824, 448, 180, 102);
}
