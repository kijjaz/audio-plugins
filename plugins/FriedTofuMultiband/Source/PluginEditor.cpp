#include "PluginEditor.h"
#include "DSP/DiodeModels.h"

FriedTofuMBAudioProcessorEditor::FriedTofuMBAudioProcessorEditor(FriedTofuMBAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      crossoverView(p, [this] { return selectedBand; }, [this](int b) { setSelectedBand(b); }),
      scopeComponent(p),
      transferCurveComponent(p, *this)
{
    setLookAndFeel(&customLookAndFeel);
    content.setLookAndFeel(&customLookAndFeel);
    addAndMakeVisible(content);

    content.addAndMakeVisible(crossoverView);
    content.addAndMakeVisible(scopeComponent);
    content.addAndMakeVisible(transferCurveComponent);

    auto& apvts = audioProcessor.getAPVTS();

    auto setupKnob = [this](juce::Slider& s, juce::Label& l, const char* title, const char* suffix)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 17);
        s.setTextValueSuffix(suffix);
        s.setColour(juce::Slider::textBoxTextColourId, FriedTofuUI::FriedTofuLookAndFeel::textLight);
        s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff101416));
        s.setColour(juce::Slider::textBoxOutlineColourId, FriedTofuUI::FriedTofuLookAndFeel::lineBorder);
        content.addAndMakeVisible(s);

        l.setText(title, juce::dontSendNotification);
        l.setFont(juce::Font(9.5f, juce::Font::bold));
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, FriedTofuUI::FriedTofuLookAndFeel::textMuted);
        content.addAndMakeVisible(l);
    };

    // Active Band Knobs (7 knobs)
    setupKnob(bandDriveSlider,    bandDriveLabel,    "BAND DRIVE", " dB");
    setupKnob(bandNetworkZSlider, bandNetworkZLabel, "NET Z",      " Ohms");
    setupKnob(bandCapSlider,      bandCapLabel,      "SNUB CAP",   " pF");
    setupKnob(bandToneSlider,     bandToneLabel,     "TONE LP",    " Hz");
    setupKnob(bandDynSlider,      bandDynLabel,      "DYN ENV",    " %");
    setupKnob(bandWidthSlider,    bandWidthLabel,    "WIDTH",      " %");
    setupKnob(bandGainSlider,     bandGainLabel,     "LEVEL",      " dB");

    bandDriveSlider.onValueChange    = [this] { applyBandLinkDelta("drive",    static_cast<float>(bandDriveSlider.getValue()),    prevLinkDrive); };
    bandNetworkZSlider.onValueChange = [this] { applyBandLinkDelta("networkZ", static_cast<float>(bandNetworkZSlider.getValue()), prevLinkZ); };
    bandCapSlider.onValueChange      = [this] { applyBandLinkDelta("capPf",    static_cast<float>(bandCapSlider.getValue()),      prevLinkCap); };
    bandToneSlider.onValueChange     = [this] { applyBandLinkDelta("tone",     static_cast<float>(bandToneSlider.getValue()),     prevLinkTone); };
    bandDynSlider.onValueChange      = [this] { applyBandLinkDelta("dynEnv",   static_cast<float>(bandDynSlider.getValue()),      prevLinkDyn); };
    bandWidthSlider.onValueChange    = [this] { applyBandLinkDelta("width",    static_cast<float>(bandWidthSlider.getValue()),    prevLinkWidth); };
    bandGainSlider.onValueChange     = [this] { applyBandLinkDelta("gain",     static_cast<float>(bandGainSlider.getValue()),     prevLinkGain); };

    // Master & Crossover Knobs
    setupKnob(xoverLowSlider,    xoverLowLabel,    "XOVER LOW",   " Hz");
    setupKnob(xoverHighSlider,   xoverHighLabel,   "XOVER HIGH",  " Hz");
    setupKnob(masterDriveSlider, masterDriveLabel, "MST DRIVE",   " dB");
    setupKnob(masterMixSlider,   masterMixLabel,   "WET / DRY",   " %");
    setupKnob(masterTrimSlider,  masterTrimLabel,  "MST TRIM",    " dB");

    // Band Select Buttons + Link
    const char* bTitles[3] = { "LOW BAND", "MID BAND", "HIGH BAND" };
    for (int b = 0; b < 3; ++b)
    {
        bandSelectButtons[b].setButtonText(bTitles[b]);
        bandSelectButtons[b].onClick = [this, b] { setSelectedBand(b); };
        content.addAndMakeVisible(bandSelectButtons[b]);
    }
    content.addAndMakeVisible(bandLinkBtn);

    // Diodes & Toggles
    for (int i = 0; i < FriedTofuDSP::NumDiodeTypes; ++i)
    {
        diodeACombo.addItem(FriedTofuDSP::AvailableDiodes[i].name, i + 1);
        diodeBCombo.addItem(FriedTofuDSP::AvailableDiodes[i].name, i + 1);
    }
    content.addAndMakeVisible(diodeACombo);
    content.addAndMakeVisible(diodeBCombo);
    bandRoutingCombo.addItemList({ "Stereo", "Mid Only", "Side Only" }, 1);
    content.addAndMakeVisible(bandRoutingCombo);

    diodeALabel.setText("PATH A (+)", juce::dontSendNotification);
    diodeALabel.setFont(juce::Font(9.5f, juce::Font::bold));
    diodeALabel.setColour(juce::Label::textColourId, FriedTofuUI::FriedTofuLookAndFeel::copperGold);
    content.addAndMakeVisible(diodeALabel);
    diodeBLabel.setText("PATH B (-)", juce::dontSendNotification);
    diodeBLabel.setFont(juce::Font(9.5f, juce::Font::bold));
    diodeBLabel.setColour(juce::Label::textColourId, FriedTofuUI::FriedTofuLookAndFeel::copperGold);
    content.addAndMakeVisible(diodeBLabel);
    bandRoutingLabel.setText("ROUTING", juce::dontSendNotification);
    bandRoutingLabel.setFont(juce::Font(9.5f, juce::Font::bold));
    bandRoutingLabel.setColour(juce::Label::textColourId, FriedTofuUI::FriedTofuLookAndFeel::textMuted);
    content.addAndMakeVisible(bandRoutingLabel);

    content.addAndMakeVisible(muteToggle);
    content.addAndMakeVisible(soloToggle);
    content.addAndMakeVisible(bypassToggle);

    oversampleCombo.addItemList({ "1x (Raw)", "2x", "4x (Clean)", "8x (Studio)" }, 1);
    content.addAndMakeVisible(oversampleCombo);
    oversampleLabel.setText("OVERSAMPLE", juce::dontSendNotification);
    oversampleLabel.setFont(juce::Font(9.5f, juce::Font::bold));
    oversampleLabel.setJustificationType(juce::Justification::centred);
    oversampleLabel.setColour(juce::Label::textColourId, FriedTofuUI::FriedTofuLookAndFeel::textMuted);
    content.addAndMakeVisible(oversampleLabel);

    crossoverModeCombo.addItemList({ "Linear Phase", "Min Phase (0-Lat)" }, 1);
    content.addAndMakeVisible(crossoverModeCombo);
    crossoverModeLabel.setText("XOVER MODE", juce::dontSendNotification);
    crossoverModeLabel.setFont(juce::Font(9.5f, juce::Font::bold));
    crossoverModeLabel.setJustificationType(juce::Justification::centred);
    crossoverModeLabel.setColour(juce::Label::textColourId, FriedTofuUI::FriedTofuLookAndFeel::textMuted);
    content.addAndMakeVisible(crossoverModeLabel);

    content.addAndMakeVisible(autoGainBtn);
    content.addAndMakeVisible(deltaBtn);

    // Header Bar
    const auto& presets = FriedTofuDSP::getMBFactoryPresets();
    for (size_t i = 0; i < presets.size(); ++i)
        presetCombo.addItem(presets[i].name, static_cast<int>(i + 1));
    presetCombo.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetCombo.onChange = [this] {
        const int idx = presetCombo.getSelectedId() - 1;
        if (idx >= 0) audioProcessor.setCurrentProgram(idx);
    };
    prevPresetBtn.onClick = [this] {
        const int n = audioProcessor.getNumPrograms();
        const int idx = (audioProcessor.getCurrentProgram() - 1 + n) % n;
        audioProcessor.setCurrentProgram(idx);
        presetCombo.setSelectedId(idx + 1, juce::dontSendNotification);
    };
    nextPresetBtn.onClick = [this] {
        const int n = audioProcessor.getNumPrograms();
        const int idx = (audioProcessor.getCurrentProgram() + 1) % n;
        audioProcessor.setCurrentProgram(idx);
        presetCombo.setSelectedId(idx + 1, juce::dontSendNotification);
    };
    content.addAndMakeVisible(prevPresetBtn);
    content.addAndMakeVisible(presetCombo);
    content.addAndMakeVisible(nextPresetBtn);

    slotABtn.setToggleState(audioProcessor.getActiveSlot() == 0, juce::dontSendNotification);
    slotBBtn.setToggleState(audioProcessor.getActiveSlot() == 1, juce::dontSendNotification);
    slotABtn.onClick = [this] { audioProcessor.switchSlot(0); slotABtn.setToggleState(true, juce::dontSendNotification); slotBBtn.setToggleState(false, juce::dontSendNotification); };
    slotBBtn.onClick = [this] { audioProcessor.switchSlot(1); slotABtn.setToggleState(false, juce::dontSendNotification); slotBBtn.setToggleState(true, juce::dontSendNotification); };
    copyABBtn.onClick = [this] { audioProcessor.copyActiveToOtherSlot(); copyABBtn.setButtonText(audioProcessor.getActiveSlot() == 0 ? "A>B" : "B>A"); };
    content.addAndMakeVisible(slotABtn);
    content.addAndMakeVisible(slotBBtn);
    content.addAndMakeVisible(copyABBtn);
    content.addAndMakeVisible(hqBtn);
    content.addAndMakeVisible(bypassBtn);

    zoomCombo.addItem("80%", 80); zoomCombo.addItem("90%", 90); zoomCombo.addItem("100%", 100);
    zoomCombo.addItem("115%", 115); zoomCombo.addItem("130%", 130); zoomCombo.addItem("140%", 140);
    zoomCombo.setSelectedId(audioProcessor.getUiZoomPercent(), juce::dontSendNotification);
    zoomCombo.onChange = [this] { if (zoomCombo.getSelectedId() >= 80) applyZoom(zoomCombo.getSelectedId()); };
    content.addAndMakeVisible(zoomCombo);

    // Master Attachments
    masterDriveAtt = std::make_unique<SliderAtt>(apvts, "masterDrive", masterDriveSlider);
    masterTrimAtt  = std::make_unique<SliderAtt>(apvts, "masterTrim",  masterTrimSlider);
    masterMixAtt   = std::make_unique<SliderAtt>(apvts, "masterMix",   masterMixSlider);
    xoverLowAtt    = std::make_unique<SliderAtt>(apvts, "crossoverLow",  xoverLowSlider);
    xoverHighAtt   = std::make_unique<SliderAtt>(apvts, "crossoverHigh", xoverHighSlider);
    osAtt          = std::make_unique<ComboAtt>(apvts, "oversample",    oversampleCombo);
    xoverModeAtt   = std::make_unique<ComboAtt>(apvts, "crossoverMode", crossoverModeCombo);
    autoGainAtt    = std::make_unique<BtnAtt>(apvts, "autoGain",        autoGainBtn);
    deltaAtt       = std::make_unique<BtnAtt>(apvts, "deltaMode",       deltaBtn);
    bandLinkAtt    = std::make_unique<BtnAtt>(apvts, "bandLink",        bandLinkBtn);
    hqAtt          = std::make_unique<BtnAtt>(apvts, "hqOffline",       hqBtn);
    softBypassAtt  = std::make_unique<BtnAtt>(apvts, "softBypass",      bypassBtn);

    setSelectedBand(1);

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    setResizeLimits(juce::roundToInt(kBaseWidth * 0.80f), juce::roundToInt(kBaseHeight * 0.80f),
                    juce::roundToInt(kBaseWidth * 1.40f), juce::roundToInt(kBaseHeight * 1.40f));
    content.setBounds(0, 0, kBaseWidth, kBaseHeight);
    applyZoom(audioProcessor.getUiZoomPercent());
    startTimerHz(30);
}

FriedTofuMBAudioProcessorEditor::~FriedTofuMBAudioProcessorEditor()
{
    stopTimer();
    content.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void FriedTofuMBAudioProcessorEditor::applyZoom(int z)
{
    z = juce::jlimit(80, 140, z);
    audioProcessor.setUiZoomPercent(z);
    setSize(juce::roundToInt(kBaseWidth * z / 100.0f), juce::roundToInt(kBaseHeight * z / 100.0f));
}

void FriedTofuMBAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    const juce::Point<int> pt(juce::roundToInt(e.x / scale), juce::roundToInt(e.y / scale));
    if (meterBounds.contains(pt))
    {
        clipLatched = false;
        repaint();
    }
}

void FriedTofuMBAudioProcessorEditor::setSelectedBand(int band)
{
    selectedBand = std::clamp(band, 0, 2);
    updateBandControls();
    for (int b = 0; b < 3; ++b)
    {
        const bool sel = (b == selectedBand);
        bandSelectButtons[b].setColour(juce::TextButton::buttonColourId,
            sel ? FriedTofuUI::FriedTofuLookAndFeel::copperGold.withAlpha(0.32f) : juce::Colour(0xff21262d));
        bandSelectButtons[b].setColour(juce::TextButton::textColourOffId,
            sel ? FriedTofuUI::FriedTofuLookAndFeel::copperGold : FriedTofuUI::FriedTofuLookAndFeel::textLight);
    }
    repaint();
}

void FriedTofuMBAudioProcessorEditor::applyBandLinkDelta(const juce::String& suffix, float newVal, float& prevVal)
{
    const float delta = newVal - prevVal;
    prevVal = newVal;
    if (isApplyingLink || std::abs(delta) < 1e-6f)
        return;
    if (auto* linkP = audioProcessor.getAPVTS().getRawParameterValue("bandLink"))
    {
        if (linkP->load() <= 0.5f)
            return;
    }
    isApplyingLink = true;
    const juce::String prefixes[3] = { "low_", "mid_", "high_" };
    auto& apvts = audioProcessor.getAPVTS();
    for (int b = 0; b < 3; ++b)
    {
        if (b == selectedBand) continue;
        if (auto* rp = apvts.getParameter(prefixes[b] + suffix))
        {
            const float cur = rp->convertFrom0to1(rp->getValue());
            rp->setValueNotifyingHost(rp->convertTo0to1(cur + delta));
        }
    }
    isApplyingLink = false;
}

void FriedTofuMBAudioProcessorEditor::updateBandControls()
{
    auto& apvts = audioProcessor.getAPVTS();
    const juce::String prefixes[3] = { "low_", "mid_", "high_" };
    const juce::String p = prefixes[selectedBand];

    isApplyingLink = true;
    bandDriveAtt.reset(); bandZAtt.reset(); bandCapAtt.reset(); bandToneAtt.reset();
    bandDynAtt.reset(); bandWidthAtt.reset(); bandGainAtt.reset();
    diodeAAtt.reset(); diodeBAtt.reset(); bandRoutingAtt.reset();
    muteAtt.reset(); soloAtt.reset(); bypassAtt.reset();

    bandDriveAtt   = std::make_unique<SliderAtt>(apvts, p + "drive",    bandDriveSlider);
    bandZAtt       = std::make_unique<SliderAtt>(apvts, p + "networkZ", bandNetworkZSlider);
    bandCapAtt     = std::make_unique<SliderAtt>(apvts, p + "capPf",    bandCapSlider);
    bandToneAtt    = std::make_unique<SliderAtt>(apvts, p + "tone",     bandToneSlider);
    bandDynAtt     = std::make_unique<SliderAtt>(apvts, p + "dynEnv",   bandDynSlider);
    bandWidthAtt   = std::make_unique<SliderAtt>(apvts, p + "width",    bandWidthSlider);
    bandGainAtt    = std::make_unique<SliderAtt>(apvts, p + "gain",     bandGainSlider);
    diodeAAtt      = std::make_unique<ComboAtt>(apvts,  p + "diodeA",   diodeACombo);
    diodeBAtt      = std::make_unique<ComboAtt>(apvts,  p + "diodeB",   diodeBCombo);
    bandRoutingAtt = std::make_unique<ComboAtt>(apvts,  p + "routing",  bandRoutingCombo);
    muteAtt        = std::make_unique<BtnAtt>(apvts,    p + "mute",     muteToggle);
    soloAtt        = std::make_unique<BtnAtt>(apvts,    p + "solo",     soloToggle);
    bypassAtt      = std::make_unique<BtnAtt>(apvts,    p + "bypass",   bypassToggle);

    prevLinkDrive = static_cast<float>(bandDriveSlider.getValue());
    prevLinkZ     = static_cast<float>(bandNetworkZSlider.getValue());
    prevLinkCap   = static_cast<float>(bandCapSlider.getValue());
    prevLinkTone  = static_cast<float>(bandToneSlider.getValue());
    prevLinkDyn   = static_cast<float>(bandDynSlider.getValue());
    prevLinkWidth = static_cast<float>(bandWidthSlider.getValue());
    prevLinkGain  = static_cast<float>(bandGainSlider.getValue());
    isApplyingLink = false;
}

void FriedTofuMBAudioProcessorEditor::timerCallback()
{
    const int cur = audioProcessor.getCurrentProgram();
    if (presetCombo.getSelectedId() != cur + 1)
        presetCombo.setSelectedId(cur + 1, juce::dontSendNotification);
    crossoverView.repaint();
    repaint();
}

void FriedTofuMBAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    juce::Graphics::ScopedSaveState state(g);
    g.addTransform(juce::AffineTransform::scale(scale));

    g.fillAll(FriedTofuUI::FriedTofuLookAndFeel::bgDark);

    // Header
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::panelBg);
    g.fillRect(0, 0, kBaseWidth, 58);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::lineBorder);
    g.drawHorizontalLine(58, 0.0f, static_cast<float>(kBaseWidth));

    g.setFont(juce::Font(17.5f, juce::Font::bold));
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::copperGold);
    g.drawText("FRIED TOFU MULTIBAND", 18, 9, 250, 22, juce::Justification::left);

    const auto& eng = audioProcessor.getEngine();
    const juce::String xModeStr = (eng.getCrossoverLatencySamples() == 0) ? "MIN-PH" : "LIN-PH";
    const juce::String sub = "v1.2 | " + xModeStr + " 3B | " + juce::String(eng.getActiveOversampleFactor())
                           + "x OS (" + juce::String(eng.getLatencySamples()) + " smp PDC)";
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::textMuted);
    g.drawText(sub, 18, 32, 275, 16, juce::Justification::left);

    // Meter Bridge
    const auto mb = meterBounds.toFloat();
    g.setColour(juce::Colour(0xff0b0e10));
    g.fillRoundedRectangle(mb, 4.0f);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::lineBorder);
    g.drawRoundedRectangle(mb, 4.0f, 1.0f);

    const float inMax  = eng.getLiveInPeak();
    const float outMax = eng.getLiveOutPeak();
    if (outMax >= 0.999f) clipLatched = true;

    auto drawBar = [&](float y, const char* lbl, float norm, juce::Colour col)
    {
        g.setColour(FriedTofuUI::FriedTofuLookAndFeel::textMuted);
        g.setFont(juce::Font(8.0f, juce::Font::bold));
        g.drawText(lbl, juce::roundToInt(mb.getX() + 4.0f), juce::roundToInt(y - 1.0f), 22, 9, juce::Justification::left);
        const juce::Rectangle<float> tr(mb.getX() + 26.0f, y + 1.0f, mb.getWidth() - 54.0f, 6.5f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(tr, 2.0f);
        g.setColour(col);
        g.fillRoundedRectangle(tr.getX(), tr.getY(), tr.getWidth() * juce::jlimit(0.0f, 1.0f, norm), tr.getHeight(), 2.0f);
    };
    drawBar(mb.getY() + 9.0f,  "IN",  juce::jmap(juce::Decibels::gainToDecibels(std::max(1e-4f, inMax)),  -42.0f, 3.0f, 0.0f, 1.0f), FriedTofuUI::FriedTofuLookAndFeel::copperGold);
    drawBar(mb.getY() + 23.0f, "OUT", juce::jmap(juce::Decibels::gainToDecibels(std::max(1e-4f, outMax)), -42.0f, 3.0f, 0.0f, 1.0f), FriedTofuUI::FriedTofuLookAndFeel::phosphorGreen);

    const juce::Rectangle<float> clipR(mb.getRight() - 25.0f, mb.getY() + 9.0f, 21.0f, 22.0f);
    g.setColour(clipLatched ? juce::Colour(0xffcc2222) : juce::Colour(0xff231616));
    g.fillRoundedRectangle(clipR, 2.5f);
    g.setColour(clipLatched ? juce::Colours::white : FriedTofuUI::FriedTofuLookAndFeel::textMuted.withAlpha(0.45f));
    g.setFont(juce::Font(7.0f, juce::Font::bold));
    g.drawText("CLP", clipR, juce::Justification::centred);

    // Band Matrix Card
    const juce::Rectangle<float> bandCard(18.0f, 368.0f, static_cast<float>(kBaseWidth - 36), 148.0f);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::panelBg);
    g.fillRoundedRectangle(bandCard, 6.0f);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::lineBorder);
    g.drawRoundedRectangle(bandCard, 6.0f, 1.0f);

    const char* bandTitles[3] = { "LOW BAND REACTIVE WDF MATRIX", "MID BAND REACTIVE WDF MATRIX", "HIGH BAND REACTIVE WDF MATRIX" };
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::copperGold);
    g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.drawText(bandTitles[selectedBand], 28, 374, 300, 14, juce::Justification::left);

    // Master Bar Card
    const juce::Rectangle<float> mstCard(18.0f, 526.0f, static_cast<float>(kBaseWidth - 36), 138.0f);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::panelBg);
    g.fillRoundedRectangle(mstCard, 6.0f);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::lineBorder);
    g.drawRoundedRectangle(mstCard, 6.0f, 1.0f);

    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::textMuted);
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.drawText("CROSSOVER & MASTER SECTION", 28, 532, 260, 14, juce::Justification::left);
}

void FriedTofuMBAudioProcessorEditor::resized()
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    content.setTransform(juce::AffineTransform::scale(scale));
    content.setBounds(0, 0, kBaseWidth, kBaseHeight);

    prevPresetBtn.setBounds(298, 15, 22, 28);
    presetCombo.setBounds(323, 15, 224, 28);
    nextPresetBtn.setBounds(550, 15, 22, 28);
    slotABtn.setBounds(580, 15, 24, 28);
    slotBBtn.setBounds(606, 15, 24, 28);
    copyABBtn.setBounds(632, 15, 34, 28);
    hqBtn.setBounds(672, 15, 58, 28);
    bypassBtn.setBounds(734, 15, 44, 28);
    zoomCombo.setBounds(782, 15, 56, 28);
    meterBounds = { 844, 9, 82, 40 };

    // Top Interactive Crossover View (Y: 68, H: 122)
    crossoverView.setBounds(18, 68, kBaseWidth - 36, 122);

    // Scope & Band Transfer Curve (Y: 198, H: 128)
    const int visW = (kBaseWidth - 48) / 2;
    scopeComponent.setBounds(18, 198, visW, 128);
    transferCurveComponent.setBounds(18 + visW + 12, 198, visW, 128);

    // Band Select Buttons + Link (Y: 334, H: 26)
    const int linkW = 104;
    const int btnW = (kBaseWidth - 60 - linkW) / 3;
    for (int b = 0; b < 3; ++b)
        bandSelectButtons[b].setBounds(18 + b * (btnW + 8), 334, btnW, 26);
    bandLinkBtn.setBounds(kBaseWidth - 18 - linkW, 334, linkW, 26);

    // Active Band Knobs (7 knobs: Y: 396)
    juce::Slider* bks[7] = { &bandDriveSlider, &bandNetworkZSlider, &bandCapSlider, &bandToneSlider, &bandDynSlider, &bandWidthSlider, &bandGainSlider };
    juce::Label*  bls[7] = { &bandDriveLabel,  &bandNetworkZLabel,  &bandCapLabel,  &bandToneLabel,  &bandDynLabel,  &bandWidthLabel,  &bandGainLabel };
    for (int i = 0; i < 7; ++i)
    {
        const int x = 24 + i * 74;
        bls[i]->setBounds(x, 396, 72, 14);
        bks[i]->setBounds(x, 412, 72, 92);
    }

    diodeALabel.setBounds(546, 384, 175, 12);
    diodeACombo.setBounds(546, 397, 178, 22);
    diodeBLabel.setBounds(546, 423, 175, 12);
    diodeBCombo.setBounds(546, 436, 178, 22);
    bandRoutingLabel.setBounds(546, 462, 175, 12);
    bandRoutingCombo.setBounds(546, 475, 178, 22);

    muteToggle.setBounds(740, 398, 170, 26);
    soloToggle.setBounds(740, 432, 170, 26);
    bypassToggle.setBounds(740, 466, 170, 26);

    // Master & Crossover Bar (Y: 554)
    juce::Slider* mks[5] = { &xoverLowSlider, &xoverHighSlider, &masterDriveSlider, &masterMixSlider, &masterTrimSlider };
    juce::Label*  mls[5] = { &xoverLowLabel,  &xoverHighLabel,  &masterDriveLabel,  &masterMixLabel,  &masterTrimLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 24 + i * 112 + (i >= 2 ? 16 : 0);
        mls[i]->setBounds(x, 554, 92, 14);
        mks[i]->setBounds(x, 570, 92, 88);
    }

    oversampleLabel.setBounds(612, 554, 142, 14);
    oversampleCombo.setBounds(612, 570, 142, 24);
    crossoverModeLabel.setBounds(764, 554, 148, 14);
    crossoverModeCombo.setBounds(764, 570, 148, 24);

    autoGainBtn.setBounds(612, 612, 142, 26);
    deltaBtn.setBounds(764, 612, 148, 26);
}
