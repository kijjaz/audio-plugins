#include "PluginEditor.h"
#include "DSP/DiodeModels.h"

FriedTofuAudioProcessorEditor::FriedTofuAudioProcessorEditor(FriedTofuAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      scopeComponent(p),
      transferCurveComponent(p)
{
    setLookAndFeel(&customLookAndFeel);
    content.setLookAndFeel(&customLookAndFeel);
    addAndMakeVisible(content);

    content.addAndMakeVisible(scopeComponent);
    content.addAndMakeVisible(transferCurveComponent);

    auto& apvts = audioProcessor.getAPVTS();

    auto setupKnob = [&](juce::Slider& s, juce::Label& l, const char* title, const char* suffix,
                         const char* paramId, double defVal, std::unique_ptr<SliderAtt>& att)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
        s.setTextValueSuffix(suffix);
        s.setDoubleClickReturnValue(true, defVal);
        s.setColour(juce::Slider::textBoxTextColourId, FriedTofuUI::FriedTofuLookAndFeel::textLight);
        s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff101416));
        s.setColour(juce::Slider::textBoxOutlineColourId, FriedTofuUI::FriedTofuLookAndFeel::lineBorder);
        content.addAndMakeVisible(s);

        l.setText(title, juce::dontSendNotification);
        l.setFont(juce::Font(10.0f, juce::Font::bold));
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, FriedTofuUI::FriedTofuLookAndFeel::textMuted);
        content.addAndMakeVisible(l);

        att = std::make_unique<SliderAtt>(apvts, paramId, s);
    };

    setupKnob(driveSlider,    driveLabel,    "DRIVE",    " dB",   "drive",    6.0,    driveAtt);
    setupKnob(networkZSlider, networkZLabel, "NET Z",    " Ohms", "networkZ", 1000.0, zAtt);
    setupKnob(capSlider,      capLabel,      "SNUB CAP", " pF",   "capPf",    120.0,  capAtt);
    setupKnob(tightSlider,    tightLabel,    "TIGHT HP", " Hz",   "tightHz",  20.0,   tightAtt);
    setupKnob(toneSlider,     toneLabel,     "TONE LP",  " Hz",   "tone",     16500.0,toneAtt);
    setupKnob(dynSlider,      dynLabel,      "DYN ENV",  " %",    "dynEnv",   0.0,    dynAtt);
    setupKnob(mixSlider,      mixLabel,      "WET/DRY",  " %",    "mix",      100.0,  mixAtt);
    setupKnob(trimSlider,     trimLabel,     "TRIM",     " dB",   "trim",     0.0,    trimAtt);

    // Selectors
    for (int i = 0; i < FriedTofuDSP::NumDiodeTypes; ++i)
    {
        diodeACombo.addItem(FriedTofuDSP::AvailableDiodes[i].name, i + 1);
        diodeBCombo.addItem(FriedTofuDSP::AvailableDiodes[i].name, i + 1);
    }
    oversampleCombo.addItemList({ "1x (Raw)", "2x", "4x (Clean)", "8x (Studio)" }, 1);
    routingCombo.addItemList({ "Stereo", "Mid Only", "Side Only" }, 1);

    auto setupCombo = [&](juce::ComboBox& c, juce::Label& l, const char* title, const char* paramId, std::unique_ptr<ComboAtt>& att, bool gold)
    {
        content.addAndMakeVisible(c);
        l.setText(title, juce::dontSendNotification);
        l.setFont(juce::Font(9.5f, juce::Font::bold));
        l.setColour(juce::Label::textColourId, gold ? FriedTofuUI::FriedTofuLookAndFeel::copperGold : FriedTofuUI::FriedTofuLookAndFeel::textMuted);
        content.addAndMakeVisible(l);
        att = std::make_unique<ComboAtt>(apvts, paramId, c);
    };

    setupCombo(diodeACombo,     diodeALabel,     "PATH A (+)",  "diodeA",     diodeAAtt,  true);
    setupCombo(diodeBCombo,     diodeBLabel,     "PATH B (-)",  "diodeB",     diodeBAtt,  true);
    setupCombo(oversampleCombo, oversampleLabel, "OVERSAMPLE",  "oversample", osAtt,      false);
    setupCombo(routingCombo,    routingLabel,    "ROUTING",     "routing",    routingAtt, false);

    content.addAndMakeVisible(autoGainBtn);
    autoGainAtt = std::make_unique<BtnAtt>(apvts, "autoGain", autoGainBtn);
    content.addAndMakeVisible(deltaBtn);
    deltaAtt = std::make_unique<BtnAtt>(apvts, "deltaMode", deltaBtn);

    // Preset Browser + Header Controls
    const auto& presets = FriedTofuDSP::getFactoryPresets();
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
    hqAtt = std::make_unique<BtnAtt>(apvts, "hqOffline", hqBtn);
    bypassAtt = std::make_unique<BtnAtt>(apvts, "softBypass", bypassBtn);

    zoomCombo.addItem("80%", 80); zoomCombo.addItem("90%", 90); zoomCombo.addItem("100%", 100);
    zoomCombo.addItem("115%", 115); zoomCombo.addItem("130%", 130); zoomCombo.addItem("140%", 140);
    zoomCombo.setSelectedId(audioProcessor.getUiZoomPercent(), juce::dontSendNotification);
    zoomCombo.onChange = [this] { if (zoomCombo.getSelectedId() >= 80) applyZoom(zoomCombo.getSelectedId()); };
    content.addAndMakeVisible(zoomCombo);

    // Quick Character Pills
    pillGlue.onClick = [this] { audioProcessor.loadPreset(0);  presetCombo.setSelectedId(1, juce::dontSendNotification); };
    pillMojo.onClick = [this] { audioProcessor.loadPreset(4);  presetCombo.setSelectedId(5, juce::dontSendNotification); };
    pillAsym.onClick = [this] { audioProcessor.loadPreset(5);  presetCombo.setSelectedId(6, juce::dontSendNotification); };
    pillLed.onClick  = [this] { audioProcessor.loadPreset(11); presetCombo.setSelectedId(12, juce::dontSendNotification); };
    content.addAndMakeVisible(pillGlue);
    content.addAndMakeVisible(pillMojo);
    content.addAndMakeVisible(pillAsym);
    content.addAndMakeVisible(pillLed);

    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    setResizeLimits(juce::roundToInt(kBaseWidth * 0.80f), juce::roundToInt(kBaseHeight * 0.80f),
                    juce::roundToInt(kBaseWidth * 1.40f), juce::roundToInt(kBaseHeight * 1.40f));
    content.setBounds(0, 0, kBaseWidth, kBaseHeight);
    applyZoom(audioProcessor.getUiZoomPercent());
    startTimerHz(30);
}

FriedTofuAudioProcessorEditor::~FriedTofuAudioProcessorEditor()
{
    stopTimer();
    content.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void FriedTofuAudioProcessorEditor::applyZoom(int z)
{
    z = juce::jlimit(80, 140, z);
    audioProcessor.setUiZoomPercent(z);
    setSize(juce::roundToInt(kBaseWidth * z / 100.0f), juce::roundToInt(kBaseHeight * z / 100.0f));
}

void FriedTofuAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    const juce::Point<int> pt(juce::roundToInt(e.x / scale), juce::roundToInt(e.y / scale));
    if (meterBounds.contains(pt))
    {
        clipLatched = false;
        repaint();
    }
}

void FriedTofuAudioProcessorEditor::timerCallback()
{
    const int cur = audioProcessor.getCurrentProgram();
    if (presetCombo.getSelectedId() != cur + 1)
        presetCombo.setSelectedId(cur + 1, juce::dontSendNotification);
    repaint();
}

void FriedTofuAudioProcessorEditor::paint(juce::Graphics& g)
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

    g.setFont(juce::Font(20.0f, juce::Font::bold));
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::copperGold);
    g.drawText("FRIED TOFU", 18, 9, 170, 22, juce::Justification::left);

    const auto& eng = audioProcessor.getEngine();
    const juce::String sub = "v1.2 | REACTIVE WDF (Rs+Cp) | "
                           + juce::String(eng.getActiveOversampleFactor()) + "x OS ("
                           + juce::String(eng.getLatencySamples()) + " smp)";
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::textMuted);
    g.drawText(sub, 18, 32, 260, 16, juce::Justification::left);

    // Meter Bridge
    const auto mb = meterBounds.toFloat();
    g.setColour(juce::Colour(0xff0b0e10));
    g.fillRoundedRectangle(mb, 4.0f);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::lineBorder);
    g.drawRoundedRectangle(mb, 4.0f, 1.0f);

    const float inMax = std::max(eng.getLiveInPeakL(), eng.getLiveInPeakR());
    const float outMax = std::max(eng.getLiveOutPeakL(), eng.getLiveOutPeakR());
    if (outMax >= 0.999f) clipLatched = true;

    auto drawBar = [&](float y, const char* lbl, float norm, juce::Colour col)
    {
        g.setColour(FriedTofuUI::FriedTofuLookAndFeel::textMuted);
        g.setFont(juce::Font(8.0f, juce::Font::bold));
        g.drawText(lbl, juce::roundToInt(mb.getX() + 4.0f), juce::roundToInt(y - 1.0f), 20, 9, juce::Justification::left);
        const juce::Rectangle<float> tr(mb.getX() + 26.0f, y + 1.0f, mb.getWidth() - 54.0f, 6.0f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(tr, 2.0f);
        g.setColour(col);
        g.fillRoundedRectangle(tr.getX(), tr.getY(), tr.getWidth() * juce::jlimit(0.0f, 1.0f, norm), tr.getHeight(), 2.0f);
    };
    drawBar(mb.getY() + 6.0f,  "IN",  juce::jmap(juce::Decibels::gainToDecibels(std::max(1e-4f, inMax)),  -42.0f, 3.0f, 0.0f, 1.0f), FriedTofuUI::FriedTofuLookAndFeel::copperGold);
    drawBar(mb.getY() + 17.0f, "OUT", juce::jmap(juce::Decibels::gainToDecibels(std::max(1e-4f, outMax)), -42.0f, 3.0f, 0.0f, 1.0f), FriedTofuUI::FriedTofuLookAndFeel::phosphorGreen);
    drawBar(mb.getY() + 28.0f, "GR",  eng.getLiveClipGrDb() / 18.0f, juce::Colour(0xffff6633));

    const juce::Rectangle<float> clipR(mb.getRight() - 25.0f, mb.getY() + 9.0f, 21.0f, 22.0f);
    g.setColour(clipLatched ? juce::Colour(0xffcc2222) : juce::Colour(0xff231616));
    g.fillRoundedRectangle(clipR, 2.5f);
    g.setColour(clipLatched ? juce::Colours::white : FriedTofuUI::FriedTofuLookAndFeel::textMuted.withAlpha(0.45f));
    g.setFont(juce::Font(7.0f, juce::Font::bold));
    g.drawText("CLP", clipR, juce::Justification::centred);

    // Control Card
    const juce::Rectangle<float> card(18.0f, 102.0f, static_cast<float>(kBaseWidth - 36), 210.0f);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::panelBg);
    g.fillRoundedRectangle(card, 5.0f);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::lineBorder);
    g.drawRoundedRectangle(card, 5.0f, 1.0f);

    // Visualizer Headers
    g.setFont(juce::Font(10.5f, juce::Font::bold));
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::phosphorGreen);
    g.drawText("OSCILLOSCOPE  (DRY vs CLIPPED WET)", 22, 322, 300, 16, juce::Justification::left);
    g.setColour(FriedTofuUI::FriedTofuLookAndFeel::copperGold);
    g.drawText("WDF TRANSFER CURVE & REACTIVE LOOP  (V_OUT vs V_IN)", 448, 322, 380, 16, juce::Justification::left);
}

void FriedTofuAudioProcessorEditor::resized()
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    content.setTransform(juce::AffineTransform::scale(scale));
    content.setBounds(0, 0, kBaseWidth, kBaseHeight);

    prevPresetBtn.setBounds(268, 15, 22, 28);
    presetCombo.setBounds(293, 15, 198, 28);
    nextPresetBtn.setBounds(494, 15, 22, 28);

    slotABtn.setBounds(524, 15, 24, 28);
    slotBBtn.setBounds(550, 15, 24, 28);
    copyABBtn.setBounds(576, 15, 34, 28);
    hqBtn.setBounds(616, 15, 58, 28);
    bypassBtn.setBounds(678, 15, 44, 28);
    zoomCombo.setBounds(726, 15, 56, 28);
    meterBounds = { 788, 9, 80, 40 };

    // Quick Character Pills Row (Y: 68)
    pillGlue.setBounds(20, 68, 96, 24);
    pillMojo.setBounds(122, 68, 96, 24);
    pillAsym.setBounds(224, 68, 102, 24);
    pillLed.setBounds(332, 68, 96, 24);

    // Diode & Engine Selector Strip inside Card (Top row of card Y: 112)
    diodeALabel.setBounds(32, 112, 160, 14);
    diodeACombo.setBounds(32, 127, 165, 24);

    diodeBLabel.setBounds(212, 112, 160, 14);
    diodeBCombo.setBounds(212, 127, 165, 24);

    oversampleLabel.setBounds(396, 112, 120, 14);
    oversampleCombo.setBounds(396, 127, 130, 24);

    routingLabel.setBounds(542, 112, 110, 14);
    routingCombo.setBounds(542, 127, 120, 24);

    autoGainBtn.setBounds(674, 127, 96, 24);
    deltaBtn.setBounds(776, 127, 76, 24);

    // 8 Rotary Knobs Row (Y: 174)
    juce::Slider* ks[8] = { &driveSlider, &networkZSlider, &capSlider, &tightSlider, &toneSlider, &dynSlider, &mixSlider, &trimSlider };
    juce::Label*  ls[8] = { &driveLabel,  &networkZLabel,  &capLabel,  &tightLabel,  &toneLabel,  &dynLabel,  &mixLabel,  &trimLabel };
    const int cardX = 24, cardW = kBaseWidth - 48;
    const int colW = cardW / 8;
    for (int i = 0; i < 8; ++i)
    {
        const int cx = cardX + i * colW + colW / 2;
        ls[i]->setBounds(cx - 42, 174, 84, 14);
        ks[i]->setBounds(cx - 42, 190, 84, 98);
    }

    // Visualizers (Y: 342, H: 218)
    const int visW = (kBaseWidth - 52) / 2;
    scopeComponent.setBounds(18, 342, visW, 218);
    transferCurveComponent.setBounds(18 + visW + 16, 342, visW, 218);
}
