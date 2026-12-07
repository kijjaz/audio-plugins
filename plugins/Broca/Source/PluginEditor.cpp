#include "PluginEditor.h"

BrocaAudioProcessorEditor::BrocaAudioProcessorEditor(BrocaAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor_(p),
      visualizer_(p.getEngine(), p.apvts)
{
    setLookAndFeel(&lnf_);

    addAndMakeVisible(visualizer_);

    // Voice Model Selector
    int itemId = 1;
    for (const auto& m : BrocaDSP::getFactoryVoiceModels())
        voiceCombo_.addItem(m.name, itemId++);
    addAndMakeVisible(voiceCombo_);
    voiceAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor_.apvts, "voice_model", voiceCombo_);

    addAndMakeVisible(loadModelBtn_);
    addAndMakeVisible(saveModelBtn_);
    loadModelBtn_.onClick = [this] { promptLoadBroca(); };
    saveModelBtn_.onClick = [this] { promptSaveBroca(); };

    // Factory Preset Selector
    for (int i = 0; i < processor_.getNumPrograms(); ++i)
        presetCombo_.addItem(processor_.getProgramName(i), i + 1);
    presetCombo_.setSelectedId(processor_.getCurrentProgram() + 1, juce::dontSendNotification);
    presetCombo_.onChange = [this]
    {
        const int idx = presetCombo_.getSelectedId() - 1;
        if (idx >= 0)
            processor_.setCurrentProgram(idx);
    };
    addAndMakeVisible(presetCombo_);

    // A / B Comparison Buttons
    for (auto* b : { &btnA_, &btnB_, &btnCopyAB_ })
        addAndMakeVisible(*b);
    btnA_.setClickingTogglesState(false);
    btnB_.setClickingTogglesState(false);
    btnA_.onClick = [this] { processor_.switchABSlot(false); refreshHeaderState(); };
    btnB_.onClick = [this] { processor_.switchABSlot(true);  refreshHeaderState(); };
    btnCopyAB_.onClick = [this] { processor_.copyActiveToOtherSlot(); };

    // Hold / Eco / Soft Bypass
    holdBtn_.setClickingTogglesState(true);
    ecoBtn_.setClickingTogglesState(true);
    bypassBtn_.setClickingTogglesState(true);
    holdBtn_.setComponentID("hold");
    bypassBtn_.setComponentID("bypass");

    addAndMakeVisible(holdBtn_);
    addAndMakeVisible(ecoBtn_);
    addAndMakeVisible(bypassBtn_);

    holdAttachment_   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor_.apvts, "freeze_hold", holdBtn_);
    ecoAttachment_    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor_.apvts, "eco_mode",    ecoBtn_);
    bypassAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor_.apvts, "soft_bypass", bypassBtn_);

    // Pitch & MIDI Controls
    pitchModeCombo_.addItem("Auto (YIN / MIDI)", 1);
    pitchModeCombo_.addItem("MIDI Poly", 2);
    pitchModeCombo_.addItem("MIDI Mono", 3);
    pitchModeCombo_.addItem("Fixed", 4);
    addAndMakeVisible(pitchModeCombo_);
    pitchModeAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor_.apvts, "pitch_mode", pitchModeCombo_);

    monoPriorityCombo_.addItem("Last Note", 1);
    monoPriorityCombo_.addItem("Low Note", 2);
    monoPriorityCombo_.addItem("High Note", 3);
    addAndMakeVisible(monoPriorityCombo_);
    monoPriorityAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor_.apvts, "mono_priority", monoPriorityCombo_);

    monoLegatoBtn_.setClickingTogglesState(true);
    monoRetrigBtn_.setClickingTogglesState(true);
    addAndMakeVisible(monoLegatoBtn_);
    addAndMakeVisible(monoRetrigBtn_);
    monoLegatoAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor_.apvts, "mono_legato", monoLegatoBtn_);
    monoRetrigAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor_.apvts, "mono_retrig", monoRetrigBtn_);

    auto setupLinearPitchSlider = [this](juce::Label& lbl, juce::Slider& sl, const juce::String& title,
                                         const juce::String& paramId, const juce::String& suffix,
                                         std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att)
    {
        lbl.setText(title, juce::dontSendNotification);
        lbl.setJustificationType(juce::Justification::centredRight);
        lbl.setColour(juce::Label::textColourId, BrocaUI::BrocaLookAndFeel::kTextMuted);
        lbl.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        addAndMakeVisible(lbl);

        sl.setSliderStyle(juce::Slider::LinearHorizontal);
        sl.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 20);
        sl.setTextValueSuffix(suffix);
        sl.setColour(juce::Slider::trackColourId, BrocaUI::BrocaLookAndFeel::kBorderSteel);
        sl.setColour(juce::Slider::thumbColourId, BrocaUI::BrocaLookAndFeel::kPhosphorCyan);
        addAndMakeVisible(sl);

        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor_.apvts, paramId, sl);
    };

    setupLinearPitchSlider(pitchSemiLabel_,  pitchSemiSlider_,  "SEMITONES", "pitch_semi",    " st", pitchSemiAttachment_);
    setupLinearPitchSlider(pitchCentsLabel_, pitchCentsSlider_, "FINE",      "pitch_cents",   " ct", pitchCentsAttachment_);
    setupLinearPitchSlider(monoGlideLabel_,  monoGlideSlider_,  "GLIDE",     "mono_glide",    " ms", monoGlideAttachment_);
    setupLinearPitchSlider(pbRangeLabel_,    pbRangeSlider_,    "PB +/-",    "pb_range",      " st", pbRangeAttachment_);
    setupLinearPitchSlider(vibRateLabel_,    vibRateSlider_,    "VIB RATE",  "vib_rate",      " Hz", vibRateAttachment_);
    setupLinearPitchSlider(vibDepthLabel_,   vibDepthSlider_,   "VIB DEPTH", "vib_depth",     " ct", vibDepthAttachment_);
    setupLinearPitchSlider(mwVibLabel_,      mwVibSlider_,      "MW->VIB",   "mod_wheel_vib", " ct", mwVibAttachment_);

    // Zero Z quick reset
    addAndMakeVisible(zeroLatentsBtn_);
    zeroLatentsBtn_.onClick = [this]
    {
        for (int i = 0; i < 8; ++i)
            if (auto* prm = processor_.apvts.getParameter("latent_" + juce::String(i)))
                prm->setValueNotifyingHost(0.5f);
    };

    // 8 Cortical Latent Knobs
    static constexpr const char* kLatentTitles[8] = {
        "Z0 JAW / F1", "Z1 TONGUE / F2", "Z2 LIP & NASAL", "Z3 SIBILANCE",
        "Z4 PROSODY",  "Z5 TENSION",     "Z6 TRACT LEN",   "Z7 THETA RATE"
    };
    for (int i = 0; i < 8; ++i)
    {
        juce::String id = "latent_" + juce::String(i);
        setupKnob(latentKnobs_[static_cast<size_t>(i)], id, kLatentTitles[i]);
        latentKnobs_[static_cast<size_t>(i)].slider.setComponentID(id);
    }

    // 8 Acoustic & Output Conditioning Knobs
    setupKnob(macroKnobs_[0], "drive_db",        "INPUT DRIVE",   " dB");
    setupKnob(macroKnobs_[1], "reactivity",      "REACTIVITY",    "x");
    setupKnob(macroKnobs_[2], "source_morph",    "SOURCE MORPH",  "");
    setupKnob(macroKnobs_[3], "consonant_crisp", "CONSONANTS",    "");
    setupKnob(macroKnobs_[4], "formant_shift",   "FORMANT SHIFT", " st");
    setupKnob(macroKnobs_[5], "stereo_width",    "STEREO TRACT",  "");
    setupKnob(macroKnobs_[6], "dry_wet",         "DRY / WET",     "");
    setupKnob(macroKnobs_[7], "master_trim",     "OUTPUT TRIM",   " dB");

    refreshHeaderState();
    setSize(920, 718);
}

BrocaAudioProcessorEditor::~BrocaAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void BrocaAudioProcessorEditor::setupKnob(KnobControl& kc,
                                          const juce::String& paramId,
                                          const juce::String& title,
                                          const juce::String& suffix)
{
    kc.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    kc.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 16);
    if (suffix.isNotEmpty())
        kc.slider.setTextValueSuffix(suffix);
    addAndMakeVisible(kc.slider);

    kc.label.setText(title, juce::dontSendNotification);
    kc.label.setJustificationType(juce::Justification::centred);
    kc.label.setColour(juce::Label::textColourId, BrocaUI::BrocaLookAndFeel::kTextMuted);
    kc.label.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    addAndMakeVisible(kc.label);

    kc.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts, paramId, kc.slider);
}

void BrocaAudioProcessorEditor::refreshHeaderState()
{
    const bool isB = processor_.isSlotBActive();
    btnA_.setToggleState(!isB, juce::dontSendNotification);
    btnB_.setToggleState(isB,  juce::dontSendNotification);
    presetCombo_.setSelectedId(processor_.getCurrentProgram() + 1, juce::dontSendNotification);
}

void BrocaAudioProcessorEditor::promptLoadBroca()
{
    fileChooser_ = std::make_unique<juce::FileChooser>(
        "Load Broca Voice Profile (.broca)", juce::File{}, "*.broca;*.json");
    fileChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
            {
                processor_.loadBrocaProfileFromFile(file);
                repaint();
            }
        });
}

void BrocaAudioProcessorEditor::promptSaveBroca()
{
    fileChooser_ = std::make_unique<juce::FileChooser>(
        "Export Broca Voice Profile (.broca)",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile("custom_voice.broca"),
        "*.broca");
    fileChooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file != juce::File{})
                processor_.saveBrocaProfileToFile(file);
        });
}

void BrocaAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(BrocaUI::BrocaLookAndFeel::kBgObsidian);

    const auto bounds = getLocalBounds().toFloat();

    // Header plate
    auto headerRect = bounds.withHeight(52.0f).reduced(8.0f, 6.0f);
    g.setColour(BrocaUI::BrocaLookAndFeel::kPanelSlate);
    g.fillRoundedRectangle(headerRect, 6.0f);
    g.setColour(BrocaUI::BrocaLookAndFeel::kBorderSteel);
    g.drawRoundedRectangle(headerRect, 6.0f, 1.0f);

    // Brand Title & Version
    g.setColour(BrocaUI::BrocaLookAndFeel::kPhosphorCyan);
    g.setFont(juce::Font(juce::FontOptions(20.0f).withStyle("Bold")));
    g.drawText("BROCA", 22, 11, 90, 22, juce::Justification::centredLeft);

    g.setColour(BrocaUI::BrocaLookAndFeel::kCorticalAmb);
    g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText("v0.1.1", 98, 14, 44, 18, juce::Justification::centredLeft);

    g.setColour(BrocaUI::BrocaLookAndFeel::kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(9.5f)));
    juce::String sub = processor_.hasCustomModelLoaded()
                     ? ("CUSTOM: " + processor_.getActiveModelName().toUpperCase())
                     : "CORTICAL & VOCAL TRACT RESYNTHESIZER";
    g.drawText(sub, 22, 30, 220, 14, juce::Justification::centredLeft);

    // Pitch & MIDI Control Strip (3 Rows: Pitch/Transpose + Mono Performance + Bend/Vibrato)
    auto pitchStrip = juce::Rectangle<float>(12.0f, 318.0f, bounds.getWidth() - 24.0f, 96.0f);
    g.setColour(BrocaUI::BrocaLookAndFeel::kPanelSlate);
    g.fillRoundedRectangle(pitchStrip, 6.0f);
    g.setColour(BrocaUI::BrocaLookAndFeel::kBorderSteel);
    g.drawRoundedRectangle(pitchStrip, 6.0f, 1.0f);

    g.setColour(BrocaUI::BrocaLookAndFeel::kPhosphorCyan);
    g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText("PITCH & MIDI", 24, 326, 95, 18, juce::Justification::centredLeft);

    g.setColour(BrocaUI::BrocaLookAndFeel::kCorticalAmb);
    g.drawText("MONO ENGINE", 24, 356, 95, 18, juce::Justification::centredLeft);

    g.setColour(BrocaUI::BrocaLookAndFeel::kPhosphorCyan);
    g.drawText("MOD & VIB", 24, 386, 95, 18, juce::Justification::centredLeft);

    // Cortical Latent Section Plate
    auto latentPlate = juce::Rectangle<float>(12.0f, 420.0f, bounds.getWidth() - 24.0f, 140.0f);
    g.setColour(BrocaUI::BrocaLookAndFeel::kPanelSlate);
    g.fillRoundedRectangle(latentPlate, 7.0f);
    g.setColour(BrocaUI::BrocaLookAndFeel::kBorderSteel);
    g.drawRoundedRectangle(latentPlate, 7.0f, 1.0f);

    g.setColour(BrocaUI::BrocaLookAndFeel::kCorticalAmb);
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.drawText("CORTICAL LATENT BIAS MATRIX  (8D ARTICULATORY SPACE)", 24, 426, 420, 16, juce::Justification::centredLeft);

    // Acoustic Conditioning & Output Section Plate
    auto macroPlate = juce::Rectangle<float>(12.0f, 568.0f, bounds.getWidth() - 24.0f, 140.0f);
    g.setColour(BrocaUI::BrocaLookAndFeel::kPanelSlate);
    g.fillRoundedRectangle(macroPlate, 7.0f);
    g.setColour(BrocaUI::BrocaLookAndFeel::kBorderSteel);
    g.drawRoundedRectangle(macroPlate, 7.0f, 1.0f);

    g.setColour(BrocaUI::BrocaLookAndFeel::kPhosphorCyan);
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.drawText("EXCITATION MORPH, VOCAL TRACT CONDITIONING & UNITY MASTER", 24, 574, 460, 16, juce::Justification::centredLeft);
}

void BrocaAudioProcessorEditor::resized()
{
    // Top Header Controls (y = 14, height = 28)
    int hx = 240;
    const int hy = 15;
    const int hh = 26;

    voiceCombo_.setBounds(hx, hy, 162, hh); hx += 166;
    loadModelBtn_.setBounds(hx, hy, 44, hh); hx += 47;
    saveModelBtn_.setBounds(hx, hy, 44, hh); hx += 52;

    presetCombo_.setBounds(hx, hy, 174, hh); hx += 180;

    btnA_.setBounds(hx, hy, 26, hh); hx += 28;
    btnB_.setBounds(hx, hy, 26, hh); hx += 28;
    btnCopyAB_.setBounds(hx, hy, 36, hh); hx += 42;

    holdBtn_.setBounds(hx, hy, 46, hh); hx += 50;
    ecoBtn_.setBounds(hx, hy, 42, hh);  hx += 46;
    bypassBtn_.setBounds(hx, hy, 44, hh);

    // Center Dual Lab Monitor
    visualizer_.setBounds(12, 56, getWidth() - 24, 256);

    // Pitch & MIDI Row 1
    pitchModeCombo_.setBounds(122, 323, 152, 24);
    pitchSemiLabel_.setBounds(284, 325, 72, 20);
    pitchSemiSlider_.setBounds(360, 323, 218, 24);
    pitchCentsLabel_.setBounds(588, 325, 44, 20);
    pitchCentsSlider_.setBounds(636, 323, 260, 24);

    // Pitch & MIDI Row 2 (Mono Engine)
    monoPriorityCombo_.setBounds(122, 353, 152, 24);
    monoGlideLabel_.setBounds(284, 355, 72, 20);
    monoGlideSlider_.setBounds(360, 353, 354, 24);
    monoLegatoBtn_.setBounds(730, 353, 78, 24);
    monoRetrigBtn_.setBounds(816, 353, 78, 24);

    // Pitch & MIDI Row 3 (Pitch Bend Range + Vibrato + Mod Wheel)
    pbRangeLabel_.setBounds(114, 385, 46, 20);
    pbRangeSlider_.setBounds(162, 383, 134, 24);
    vibRateLabel_.setBounds(302, 385, 58, 20);
    vibRateSlider_.setBounds(362, 383, 146, 24);
    vibDepthLabel_.setBounds(514, 385, 64, 20);
    vibDepthSlider_.setBounds(580, 383, 138, 24);
    mwVibLabel_.setBounds(722, 385, 56, 20);
    mwVibSlider_.setBounds(780, 383, 118, 24);

    // Zero Z button in top-right of Cortical Latent Plate
    zeroLatentsBtn_.setBounds(getWidth() - 82, 425, 58, 18);

    // 8 Cortical Latent Knobs Row
    const int rowW = getWidth() - 40;
    const int cellW = rowW / 8;
    for (int i = 0; i < 8; ++i)
    {
        int cx = 20 + i * cellW;
        latentKnobs_[static_cast<size_t>(i)].label.setBounds(cx, 446, cellW, 15);
        latentKnobs_[static_cast<size_t>(i)].slider.setBounds(cx + 6, 461, cellW - 12, 92);
    }

    // 8 Macro Conditioning Knobs Row
    for (int i = 0; i < 8; ++i)
    {
        int cx = 20 + i * cellW;
        macroKnobs_[static_cast<size_t>(i)].label.setBounds(cx, 594, cellW, 15);
        macroKnobs_[static_cast<size_t>(i)].slider.setBounds(cx + 6, 609, cellW - 12, 92);
    }
}
