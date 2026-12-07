#include "PluginEditor.h"

FluxHarpAudioProcessorEditor::FluxHarpAudioProcessorEditor(FluxHarpAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      visualizer_(p.getEngine())
{
    setLookAndFeel(&lookAndFeel_);

    addAndMakeVisible(visualizer_);

    // Transducer Model Selector
    modelLabel_.setText("TRANSDUCER ARCHITECTURE", juce::dontSendNotification);
    modelLabel_.setFont(juce::Font(11.0f, juce::Font::bold));
    modelLabel_.setColour(juce::Label::textColourId, juce::Colour(0xFFE5A93C));
    addAndMakeVisible(modelLabel_);

    modelBox_.addItemList({
        "Iron Fork (Inductive Tine)",
        "Bell Dyno (FET Tine)",
        "Amber Reed (200A Comb)",
        "Velvet Reed (140B Tube)",
        "Dual Flux (Fork + Comb)"
    }, 1);
    addAndMakeVisible(modelBox_);
    modelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "model", modelBox_);

    // Preset Selector
    const auto& presets = FluxHarpAudio::getFactoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        presetBox_.addItem(presets[static_cast<size_t>(i)].name, i + 1);
    presetBox_.setSelectedId(audioProcessor_.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox_.onChange = [this]() {
        int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor_.loadPreset(idx);
    };
    addAndMakeVisible(presetBox_);

    prevPresetBtn_.onClick = [this]() {
        int n = audioProcessor_.getNumPrograms();
        int cur = (audioProcessor_.getCurrentProgram() - 1 + n) % n;
        audioProcessor_.loadPreset(cur);
        presetBox_.setSelectedId(cur + 1, juce::dontSendNotification);
    };
    nextPresetBtn_.onClick = [this]() {
        int n = audioProcessor_.getNumPrograms();
        int cur = (audioProcessor_.getCurrentProgram() + 1) % n;
        audioProcessor_.loadPreset(cur);
        presetBox_.setSelectedId(cur + 1, juce::dontSendNotification);
    };
    addAndMakeVisible(prevPresetBtn_);
    addAndMakeVisible(nextPresetBtn_);

    // Bay 1: Flux Pickup & Cantilever
    setupKnob(pickupDistanceSlider_, pickupDistanceLabel_, "PICKUP GAP (BARK)");
    setupKnob(pickupSymmetrySlider_, pickupSymmetryLabel_, "POLE VOICING");
    setupKnob(coilInductanceSlider_, coilInductanceLabel_, "HF DAMPING (WARM)");
    setupKnob(tonebarSustainSlider_, tonebarSustainLabel_, "TONEBAR SUSTAIN");

    pickupDistanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupDistance", pickupDistanceSlider_);
    pickupSymmetryAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupSymmetry", pickupSymmetrySlider_);
    coilInductanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "coilInductance", coilInductanceSlider_);
    tonebarSustainAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "tonebarSustain", tonebarSustainSlider_);

    // Bay 2: Wooden Key & Action Mechanics
    setupKnob(keyWoodSlider_,        keyWoodLabel_,        "PINE KEY & THUD");
    setupKnob(hammerHardnessSlider_, hammerHardnessLabel_, "HAMMER DUROMETER");
    setupKnob(bloomThresholdSlider_, bloomThresholdLabel_, "BODY EMERGENCE");
    setupKnob(damperNoiseSlider_,    damperNoiseLabel_,    "SYMPATHETIC HARP");

    keyWoodAttach_        = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "keyWoodLevel",   keyWoodSlider_);
    hammerHardnessAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "hammerHardness", hammerHardnessSlider_);
    bloomThresholdAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bloomThreshold", bloomThresholdSlider_);
    damperNoiseAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "damperNoise",    damperNoiseSlider_);

    // Bay 3: 88-Key Unevenness & Preamp Tone
    setupKnob(unevennessSlider_,  unevennessLabel_,  "88-KEY UNEVENNESS");
    setupKnob(preampDriveSlider_, preampDriveLabel_, "PREAMP DRIVE");
    setupKnob(bassBoostSlider_,   bassBoostLabel_,   "BASS BOOST (115Hz)");
    setupKnob(bellTrebleSlider_,  bellTrebleLabel_,  "BELL AIR (3.2kHz)");

    unevennessAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "unevenness",  unevennessSlider_);
    preampDriveAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "preampDrive", preampDriveSlider_);
    bassBoostAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bassBoost",   bassBoostSlider_);
    bellTrebleAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bellTreble",  bellTrebleSlider_);

    // Bay 4: Incandescent Lamp Vibrato & Master
    setupKnob(vibRateSlider_,    vibRateLabel_,    "VIBRATO RATE");
    setupKnob(vibDepthSlider_,   vibDepthLabel_,   "VIBRATO DEPTH");
    setupKnob(vibStereoSlider_,  vibStereoLabel_,  "LAMP STEREO PAN");
    setupKnob(roomMixSlider_,    roomMixLabel_,    "SPRING / ROOM");
    setupKnob(masterTrimSlider_, masterTrimLabel_, "MASTER TRIM (dB)");

    vibRateAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibRate",    vibRateSlider_);
    vibDepthAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibDepth",   vibDepthSlider_);
    vibStereoAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibStereo",  vibStereoSlider_);
    roomMixAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "roomMix",    roomMixSlider_);
    masterTrimAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "masterTrim", masterTrimSlider_);

    setSize(980, 620);
    startTimerHz(30);
}

FluxHarpAudioProcessorEditor::~FluxHarpAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void FluxHarpAudioProcessorEditor::setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& name)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    addAndMakeVisible(slider);

    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(11.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xFFE5D4B8));
    addAndMakeVisible(label);
}

void FluxHarpAudioProcessorEditor::timerCallback()
{
    visualizer_.repaint();
}

void FluxHarpAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Brushed dark bronze/charcoal chassis background
    juce::ColourGradient bgGrad(juce::Colour(0xFF1E1A16), 0.0f, 0.0f,
                                juce::Colour(0xFF12100E), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Top anodized copper/gold trim bar
    auto topBar = bounds.removeFromTop(54.0f);
    g.setColour(juce::Colour(0xFF28211A));
    g.fillRect(topBar);
    g.setColour(juce::Colour(0xFFC88A36));
    g.fillRect(0.0f, topBar.getBottom() - 2.0f, bounds.getWidth(), 2.0f);

    // Title & Subtitle
    g.setColour(juce::Colour(0xFFFFD88A));
    g.setFont(juce::Font(22.0f, juce::Font::bold));
    g.drawText("FLUXHARP", 18, 8, 220, 26, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xFFBBA78C));
    g.setFont(juce::Font(11.0f, juce::Font::plain));
    g.drawText("ELECTRO-MECHANICAL CANTILEVER, PINE KEYBED & 2D MAGNETIC FLUX ENGINE", 18, 31, 460, 18, juce::Justification::centredLeft);

    // Draw 4 Control Bays in the lower half
    float bayTop = 276.0f;
    float bayH   = 160.0f;
    float halfW  = (bounds.getWidth() - 36.0f) * 0.5f;

    auto drawBayBox = [&](juce::Rectangle<float> box, const juce::String& title) {
        g.setColour(juce::Colour(0xFF181512));
        g.fillRoundedRectangle(box, 7.0f);
        g.setColour(juce::Colour(0xFF423628));
        g.drawRoundedRectangle(box, 7.0f, 1.3f);

        auto headerRect = box.removeFromTop(24.0f);
        g.setColour(juce::Colour(0xFF282018));
        g.fillRoundedRectangle(headerRect.getX() + 1.0f, headerRect.getY() + 1.0f,
                               headerRect.getWidth() - 2.0f, headerRect.getHeight(), 6.0f);

        g.setColour(juce::Colour(0xFFE5A93C));
        g.setFont(juce::Font(11.5f, juce::Font::bold));
        g.drawText(title, headerRect.reduced(10.0f, 0.0f), juce::Justification::centredLeft);
    };

    drawBayBox({ 12.0f, bayTop, halfW, bayH },
               "1. 2D MAGNETIC / ELECTROSTATIC PICKUP & CANTILEVER");
    drawBayBox({ 24.0f + halfW, bayTop, halfW, bayH },
               "2. WOODEN KEYSTICK, FELT ACTION & BODY EMERGENCE");
    drawBayBox({ 12.0f, bayTop + bayH + 10.0f, halfW, bayH },
               "3. 88-KEY UNEVENNESS TOLERANCE & PREAMP TONE STACK");
    drawBayBox({ 24.0f + halfW, bayTop + bayH + 10.0f, halfW, bayH },
               "4. INCANDESCENT LAMP STEREO VIBRATO & MASTER");
}

void FluxHarpAudioProcessorEditor::resized()
{
    // Top bar controls
    modelLabel_.setBounds(440, 6, 210, 16);
    modelBox_.setBounds(440, 22, 215, 24);

    prevPresetBtn_.setBounds(670, 20, 26, 26);
    presetBox_.setBounds(700, 20, 236, 26);
    nextPresetBtn_.setBounds(940, 20, 26, 26);

    // Middle Visualizer (2D Magnetic Flux Scope + 88-Key Wood/Tolerance Map & Keyboard)
    visualizer_.setBounds(12, 62, getWidth() - 24, 206);

    float bayTop1 = 276.0f;
    float bayTop2 = 446.0f;
    float bayH    = 160.0f;
    float halfW   = (static_cast<float>(getWidth()) - 36.0f) * 0.5f;

    auto layoutRow4 = [](juce::Rectangle<float> box,
                         juce::Slider& s1, juce::Label& l1,
                         juce::Slider& s2, juce::Label& l2,
                         juce::Slider& s3, juce::Label& l3,
                         juce::Slider& s4, juce::Label& l4)
    {
        auto inner = box.withTrimmedTop(28.0f).reduced(8.0f, 4.0f);
        float w = inner.getWidth() / 4.0f;
        juce::Slider* sliders[4] = { &s1, &s2, &s3, &s4 };
        juce::Label*  labels[4]  = { &l1, &l2, &l3, &l4 };
        for (int i = 0; i < 4; ++i)
        {
            auto col = inner.removeFromLeft(w);
            labels[i]->setBounds(col.removeFromTop(18.0f).toNearestInt());
            sliders[i]->setBounds(col.toNearestInt());
        }
    };

    layoutRow4({ 12.0f, bayTop1, halfW, bayH },
               pickupDistanceSlider_, pickupDistanceLabel_,
               pickupSymmetrySlider_, pickupSymmetryLabel_,
               coilInductanceSlider_, coilInductanceLabel_,
               tonebarSustainSlider_, tonebarSustainLabel_);

    layoutRow4({ 24.0f + halfW, bayTop1, halfW, bayH },
               keyWoodSlider_,        keyWoodLabel_,
               hammerHardnessSlider_, hammerHardnessLabel_,
               bloomThresholdSlider_, bloomThresholdLabel_,
               damperNoiseSlider_,    damperNoiseLabel_);

    layoutRow4({ 12.0f, bayTop2, halfW, bayH },
               unevennessSlider_,  unevennessLabel_,
               preampDriveSlider_, preampDriveLabel_,
               bassBoostSlider_,   bassBoostLabel_,
               bellTrebleSlider_,  bellTrebleLabel_);

    // Bay 4 has 5 knobs
    {
        juce::Rectangle<float> box(24.0f + halfW, bayTop2, halfW, bayH);
        auto inner = box.withTrimmedTop(28.0f).reduced(6.0f, 4.0f);
        float w = inner.getWidth() / 5.0f;
        juce::Slider* sliders[5] = { &vibRateSlider_, &vibDepthSlider_, &vibStereoSlider_, &roomMixSlider_, &masterTrimSlider_ };
        juce::Label*  labels[5]  = { &vibRateLabel_,  &vibDepthLabel_,  &vibStereoLabel_,  &roomMixLabel_,  &masterTrimLabel_ };
        for (int i = 0; i < 5; ++i)
        {
            auto col = inner.removeFromLeft(w);
            labels[i]->setBounds(col.removeFromTop(18.0f).toNearestInt());
            sliders[i]->setBounds(col.toNearestInt());
        }
    }
}

