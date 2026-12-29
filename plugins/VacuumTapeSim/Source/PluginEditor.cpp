#include "PluginProcessor.h"
#include "PluginEditor.h"

VacuumTapeSimAudioProcessorEditor::VacuumTapeSimAudioProcessorEditor(VacuumTapeSimAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    // Instance-scoped LookAndFeel (safe across multiple open plugin windows)
    setLookAndFeel(&customLookAndFeel);
    content.setLookAndFeel(&customLookAndFeel);
    addAndMakeVisible(content);

    auto setupKnob = [this](juce::Slider& s, juce::Label& l, const char* title, const char* suffix,
                            const char* paramId, double defaultVal, std::unique_ptr<SliderAttachment>& att)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 18);
        s.setTextValueSuffix(suffix);
        s.setDoubleClickReturnValue(true, defaultVal);
        s.setVelocityBasedMode(false);
        content.addAndMakeVisible(s);

        l.setText(title, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::Font(10.5f, juce::Font::bold));
        l.setColour(juce::Label::textColourId, vts::CarbonGoldLookAndFeel::textOffWhite);
        content.addAndMakeVisible(l);

        att = std::make_unique<SliderAttachment>(audioProcessor.apvts, paramId, s);
    };

    // Row 1: Tube & Magnetic Oxide Stage (6 knobs)
    setupKnob(driveSlider, driveLabel, "DRIVE",      "x",    "drive",     1.0,  driveAtt);
    setupKnob(sagSlider,   sagLabel,   "B+ SAG",     "",     "sag",       0.25, sagAtt);
    setupKnob(biasSlider,  biasLabel,  "AC BIAS",    "",     "bias",      0.0,  biasAtt);
    setupKnob(asymSlider,  asymLabel,  "ASYMMETRY",  "",     "asymmetry", 0.04, asymAtt);
    setupKnob(ipsSlider,   ipsLabel,   "SPEED",      " IPS", "ips",       15.0, ipsAtt);
    setupKnob(hissSlider,  hissLabel,  "BARKHAUSEN", "",     "hiss",      0.0,  hissAtt);

    // Row 2: Mechanical Transport, Stereo & Master (7 knobs)
    setupKnob(wowSlider,     wowLabel,     "WOW",         "",    "wow",         0.02,  wowAtt);
    setupKnob(flutterSlider, flutterLabel, "FLUTTER",     "",    "flutter",     0.01,  flutterAtt);
    setupKnob(scrapeSlider,  scrapeLabel,  "SCRAPE",      "",    "scrape",      0.06,  scrapeAtt);
    setupKnob(linkSlider,    linkLabel,    "STEREO LINK", " %",  "stereo_link", 90.0,  linkAtt);
    setupKnob(xtalkSlider,   xtalkLabel,   "CROSSTALK",   "",    "crosstalk",   0.12,  xtalkAtt);
    setupKnob(mixSlider,     mixLabel,     "MIX",         " %",  "mix",         100.0, mixAtt);
    setupKnob(outputSlider,  outputLabel,  "OUTPUT",      " dB", "output",      0.0,   outputAtt);

    // Mode Strip Selectors
    auto setupSelector = [this](juce::ComboBox& box, juce::Label& lbl, const char* title, const juce::StringArray& items)
    {
        box.addItemList(items, 1);
        content.addAndMakeVisible(box);
        lbl.setText(title, juce::dontSendNotification);
        lbl.setFont(juce::Font(10.0f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, vts::CarbonGoldLookAndFeel::textMuted);
        lbl.setJustificationType(juce::Justification::centredRight);
        content.addAndMakeVisible(lbl);
    };

    setupSelector(formulaBox,    formulaLabel,    "OXIDE:", { "456 Grand", "GP9 Modern", "250 Vintage", "Fe2O3 Cassette" });
    setupSelector(eqBox,         eqLabel,         "EQ:",    { "NAB (US)", "CCIR (EU)", "FLAT" });
    setupSelector(oversampleBox, oversampleLabel, "OS:",    { "1x", "2x", "4x", "8x" });

    formulaAtt    = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "tape_formula", formulaBox);
    eqAtt         = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "eq_mode",      eqBox);
    oversampleAtt = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "oversample",   oversampleBox);

    content.addAndMakeVisible(autoGainButton);
    autoGainAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "auto_gain", autoGainButton);

    // Top Broadcast Header Controls
    const auto& presets = vts::getFactoryPresets();
    for (size_t i = 0; i < presets.size(); ++i)
        presetBox.addItem(presets[i].name, static_cast<int>(i + 1));
    presetBox.setSelectedId(audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.setCurrentProgram(idx);
    };
    content.addAndMakeVisible(presetBox);

    prevPresetBtn.onClick = [this]
    {
        const int n = audioProcessor.getNumPrograms();
        const int idx = (audioProcessor.getCurrentProgram() - 1 + n) % n;
        audioProcessor.setCurrentProgram(idx);
        presetBox.setSelectedId(idx + 1, juce::dontSendNotification);
    };
    nextPresetBtn.onClick = [this]
    {
        const int n = audioProcessor.getNumPrograms();
        const int idx = (audioProcessor.getCurrentProgram() + 1) % n;
        audioProcessor.setCurrentProgram(idx);
        presetBox.setSelectedId(idx + 1, juce::dontSendNotification);
    };
    content.addAndMakeVisible(prevPresetBtn);
    content.addAndMakeVisible(nextPresetBtn);

    slotABtn.setClickingTogglesState(false);
    slotBBtn.setClickingTogglesState(false);
    slotABtn.setToggleState(audioProcessor.getActiveSlot() == 0, juce::dontSendNotification);
    slotBBtn.setToggleState(audioProcessor.getActiveSlot() == 1, juce::dontSendNotification);
    slotABtn.onClick = [this]
    {
        audioProcessor.switchSlot(0);
        slotABtn.setToggleState(true, juce::dontSendNotification);
        slotBBtn.setToggleState(false, juce::dontSendNotification);
    };
    slotBBtn.onClick = [this]
    {
        audioProcessor.switchSlot(1);
        slotABtn.setToggleState(false, juce::dontSendNotification);
        slotBBtn.setToggleState(true, juce::dontSendNotification);
    };
    copyABBtn.onClick = [this]
    {
        audioProcessor.copyActiveToOtherSlot();
        copyABBtn.setButtonText(audioProcessor.getActiveSlot() == 0 ? "A>B" : "B>A");
    };
    content.addAndMakeVisible(slotABtn);
    content.addAndMakeVisible(slotBBtn);
    content.addAndMakeVisible(copyABBtn);

    content.addAndMakeVisible(hqBtn);
    content.addAndMakeVisible(bypassBtn);
    hqAtt     = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "hq_offline",  hqBtn);
    bypassAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "soft_bypass", bypassBtn);

    zoomBox.addItem("80%",  80);
    zoomBox.addItem("90%",  90);
    zoomBox.addItem("100%", 100);
    zoomBox.addItem("115%", 115);
    zoomBox.addItem("130%", 130);
    zoomBox.addItem("140%", 140);
    zoomBox.setSelectedId(audioProcessor.getUiZoomPercent(), juce::dontSendNotification);
    zoomBox.onChange = [this]
    {
        if (zoomBox.getSelectedId() >= 80)
            applyZoom(zoomBox.getSelectedId());
    };
    content.addAndMakeVisible(zoomBox);

    analysisPanel = std::make_unique<vts::AnalysisPanelComponent>(&audioProcessor.tapeEngine);
    content.addAndMakeVisible(analysisPanel.get());

    // Aspect-locked corner resizing (80% .. 140%)
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    setResizeLimits(juce::roundToInt(kBaseWidth * 0.80f), juce::roundToInt(kBaseHeight * 0.80f),
                    juce::roundToInt(kBaseWidth * 1.40f), juce::roundToInt(kBaseHeight * 1.40f));

    content.setBounds(0, 0, kBaseWidth, kBaseHeight);
    applyZoom(audioProcessor.getUiZoomPercent());
    startTimerHz(30);
}

VacuumTapeSimAudioProcessorEditor::~VacuumTapeSimAudioProcessorEditor()
{
    stopTimer();
    content.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void VacuumTapeSimAudioProcessorEditor::applyZoom(int zoomPct)
{
    zoomPct = juce::jlimit(80, 140, zoomPct);
    audioProcessor.setUiZoomPercent(zoomPct);
    const int newW = juce::roundToInt(static_cast<float>(kBaseWidth) * (static_cast<float>(zoomPct) / 100.0f));
    const int newH = juce::roundToInt(static_cast<float>(kBaseHeight) * (static_cast<float>(zoomPct) / 100.0f));
    setSize(newW, newH);
}

void VacuumTapeSimAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    const juce::Point<int> basePt(juce::roundToInt(static_cast<float>(e.x) / scale),
                                  juce::roundToInt(static_cast<float>(e.y) / scale));
    if (meterBridgeBounds.contains(basePt))
    {
        clipLatched = false;
        repaint();
    }
}

void VacuumTapeSimAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    juce::Graphics::ScopedSaveState state(g);
    g.addTransform(juce::AffineTransform::scale(scale));

    // Brushed Carbon Chassis Background
    juce::ColourGradient chassisGrad(juce::Colour(0xff23262b), 0.0f, 0.0f,
                                     juce::Colour(0xff141619), 0.0f, static_cast<float>(kBaseHeight), false);
    g.setGradientFill(chassisGrad);
    g.fillRect(0, 0, kBaseWidth, kBaseHeight);

    // Top Broadcast Console Bar (0 .. 56)
    g.setColour(vts::CarbonGoldLookAndFeel::carbonDark);
    g.fillRect(0, 0, kBaseWidth, 56);
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.35f));
    g.drawLine(0.0f, 56.0f, static_cast<float>(kBaseWidth), 56.0f, 1.5f);

    // Brand Title & Live Oversampling/PDC Status
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent);
    g.setFont(juce::Font(18.5f, juce::Font::bold));
    g.drawText("VACUUM TAPE SIM", 18, 8, 220, 22, juce::Justification::centredLeft);

    const int osFactor = audioProcessor.tapeEngine.getActiveOversampleFactor();
    const int pdcSmp   = audioProcessor.tapeEngine.getLatencySamples();
    const juce::String sub = "v1.1 | JILES-ATHERTON & B+ TRIODE | "
                           + juce::String(osFactor) + "x LIN-FIR (" + juce::String(pdcSmp) + " smp)";
    g.setColour(vts::CarbonGoldLookAndFeel::textMuted);
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.drawText(sub, 18, 31, 275, 16, juce::Justification::centredLeft);

    // Stereo Peak-Hold Meter Bridge in Header (right zone)
    const auto mb = meterBridgeBounds.toFloat();
    g.setColour(juce::Colour(0xff0b0d0f));
    g.fillRoundedRectangle(mb, 4.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.32f));
    g.drawRoundedRectangle(mb, 4.0f, 1.0f);

    const float inMax  = std::max(audioProcessor.tapeEngine.getLiveInputPeakL(), audioProcessor.tapeEngine.getLiveInputPeakR());
    const float outL   = audioProcessor.tapeEngine.getLiveOutputPeakL();
    const float outR   = audioProcessor.tapeEngine.getLiveOutputPeakR();
    if (std::max(outL, outR) >= 0.999f)
        clipLatched = true;

    auto drawHorizMeter = [&](float y, const char* lbl, float linVal, juce::Colour col)
    {
        g.setColour(vts::CarbonGoldLookAndFeel::textMuted);
        g.setFont(juce::Font(8.5f, juce::Font::bold));
        g.drawText(lbl, juce::roundToInt(mb.getX() + 5.0f), juce::roundToInt(y - 1.0f), 24, 10, juce::Justification::left);

        const juce::Rectangle<float> track(mb.getX() + 30.0f, y + 1.0f, mb.getWidth() - 62.0f, 6.5f);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(track, 2.0f);

        const float db = juce::Decibels::gainToDecibels(std::max(1e-4f, linVal));
        const float norm = juce::jlimit(0.0f, 1.0f, juce::jmap(db, -42.0f, 3.0f, 0.0f, 1.0f));
        g.setColour(col);
        g.fillRoundedRectangle(track.getX(), track.getY(), track.getWidth() * norm, track.getHeight(), 2.0f);
    };

    drawHorizMeter(mb.getY() + 6.0f,  "IN",  inMax, juce::Colour(0xffd4af37));
    drawHorizMeter(mb.getY() + 17.0f, "OUT", std::max(outL, outR), juce::Colour(0xff6fe6a0));
    const float sagNorm = juce::jlimit(0.0f, 1.0f, -audioProcessor.tapeEngine.getLiveSagDb() / 10.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::textMuted);
    g.setFont(juce::Font(8.5f, juce::Font::bold));
    g.drawText("SAG", juce::roundToInt(mb.getX() + 5.0f), juce::roundToInt(mb.getY() + 27.0f), 24, 10, juce::Justification::left);
    const juce::Rectangle<float> sagTrack(mb.getX() + 30.0f, mb.getY() + 28.0f, mb.getWidth() - 62.0f, 6.5f);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.fillRoundedRectangle(sagTrack, 2.0f);
    g.setColour(juce::Colour(0xffff6633));
    g.fillRoundedRectangle(sagTrack.getX(), sagTrack.getY(), sagTrack.getWidth() * sagNorm, sagTrack.getHeight(), 2.0f);

    // CLIP LED badge
    const juce::Rectangle<float> clipRect(mb.getRight() - 28.0f, mb.getY() + 8.0f, 23.0f, 24.0f);
    g.setColour(clipLatched ? juce::Colour(0xffdd2222) : juce::Colour(0xff251616));
    g.fillRoundedRectangle(clipRect, 3.0f);
    g.setColour(clipLatched ? juce::Colours::white : vts::CarbonGoldLookAndFeel::textMuted.withAlpha(0.45f));
    g.setFont(juce::Font(7.5f, juce::Font::bold));
    g.drawText("CLIP", clipRect, juce::Justification::centred);

    // Middle Mechanical Reel-to-Reel & Dual-Triode Deck (Y: 266 .. 426)
    const juce::Rectangle<float> deckCard(24.0f, 266.0f, static_cast<float>(kBaseWidth - 48), 154.0f);
    g.setColour(juce::Colour(0xff17191d));
    g.fillRoundedRectangle(deckCard, 7.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.24f));
    g.drawRoundedRectangle(deckCard, 7.0f, 1.0f);

    const juce::Rectangle<float> leftReelRect(110.0f, 271.0f, 142.0f, 142.0f);
    const juce::Rectangle<float> rightReelRect(static_cast<float>(kBaseWidth) - 252.0f, 271.0f, 142.0f, 142.0f);

    // Magnetic tape ribbon path across tension rollers & head block
    const float rollerLY = 382.0f, rollerRY = 382.0f;
    const float rollerLX = 295.0f, rollerRX = static_cast<float>(kBaseWidth) - 295.0f;
    const float headX = static_cast<float>(kBaseWidth) * 0.5f;
    const float headY = 392.0f;

    g.setColour(juce::Colour(0xff523b28));
    juce::Path ribbon;
    ribbon.startNewSubPath(leftReelRect.getCentreX(), leftReelRect.getBottom() - 22.0f);
    ribbon.lineTo(rollerLX, rollerLY);
    ribbon.lineTo(headX - 44.0f, headY);
    ribbon.lineTo(headX + 44.0f, headY);
    ribbon.lineTo(rollerRX, rollerRY);
    ribbon.lineTo(rightReelRect.getCentreX(), rightReelRect.getBottom() - 22.0f);
    g.strokePath(ribbon, juce::PathStrokeType(2.2f));

    // Tension rollers & brushed brass head shield
    g.setColour(vts::CarbonGoldLookAndFeel::goldHighlight);
    g.fillEllipse(rollerLX - 7.0f, rollerLY - 7.0f, 14.0f, 14.0f);
    g.fillEllipse(rollerRX - 7.0f, rollerRY - 7.0f, 14.0f, 14.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::carbonDark);
    g.fillEllipse(rollerLX - 3.0f, rollerLY - 3.0f, 6.0f, 6.0f);
    g.fillEllipse(rollerRX - 3.0f, rollerRY - 3.0f, 6.0f, 6.0f);

    const juce::Rectangle<float> headBlock(headX - 42.0f, headY - 11.0f, 84.0f, 18.0f);
    g.setColour(juce::Colour(0xff2c2f36));
    g.fillRoundedRectangle(headBlock, 3.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.65f));
    g.drawRoundedRectangle(headBlock, 3.0f, 1.0f);
    g.setFont(juce::Font(8.5f, juce::Font::bold));
    g.drawText("3-HEAD REC/REPRO", headBlock, juce::Justification::centred);

    // Draw Supply & Take-Up Reels + Center Glowing Dual-Triode Valve
    vts::CarbonGoldLookAndFeel::drawTapeReel(g, leftReelRect, leftReelAngle, 0.72f - 0.18f * tapePackPhase);
    vts::CarbonGoldLookAndFeel::drawTapeReel(g, rightReelRect, rightReelAngle, 0.54f + 0.18f * tapePackPhase);

    const juce::Rectangle<float> tubeBounds(headX - 40.0f, 270.0f, 80.0f, 106.0f);
    vts::CarbonGoldLookAndFeel::drawVacuumTube(g, tubeBounds, tubeGlow, tubeSag);

    // Lower Control Console Card (Y: 430 .. 704)
    const juce::Rectangle<float> knobCard(24.0f, 430.0f, static_cast<float>(kBaseWidth - 48), 272.0f);
    g.setColour(juce::Colour(0xff191c20));
    g.fillRoundedRectangle(knobCard, 7.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.26f));
    g.drawRoundedRectangle(knobCard, 7.0f, 1.0f);

    // Subtle divider between selector strip and rotary banks
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.14f));
    g.drawLine(36.0f, 470.0f, static_cast<float>(kBaseWidth - 36), 470.0f, 1.0f);
}

void VacuumTapeSimAudioProcessorEditor::timerCallback()
{
    const bool bypassed = audioProcessor.apvts.getRawParameterValue("soft_bypass")->load() > 0.5f;
    const float ips     = audioProcessor.apvts.getRawParameterValue("ips")->load();
    const float drive   = audioProcessor.apvts.getRawParameterValue("drive")->load();
    const float wowLive = audioProcessor.tapeEngine.getLiveWow();

    if (!bypassed)
    {
        const float omega = (ips * 0.0042f) * (1.0f + 0.35f * wowLive);
        leftReelAngle  += omega * 0.94f;
        rightReelAngle += omega * 1.06f;
        if (leftReelAngle >= juce::MathConstants<float>::twoPi)  leftReelAngle -= juce::MathConstants<float>::twoPi;
        if (rightReelAngle >= juce::MathConstants<float>::twoPi) rightReelAngle -= juce::MathConstants<float>::twoPi;
        tapePackPhase = 0.5f + 0.5f * std::sin(leftReelAngle * 0.05f);
    }

    const float vRail = audioProcessor.tapeEngine.getLiveTubeVoltage();
    tubeSag  = juce::jlimit(0.0f, 1.0f, (1.0f - vRail) * 1.8f);
    tubeGlow = juce::jlimit(0.12f, 1.0f, 0.16f + (drive / 10.0f) * 0.55f + tubeSag * 0.45f);

    const int curProg = audioProcessor.getCurrentProgram();
    if (presetBox.getSelectedId() != curProg + 1)
        presetBox.setSelectedId(curProg + 1, juce::dontSendNotification);

    if (analysisPanel)
        analysisPanel->repaint();
    repaint();
}

void VacuumTapeSimAudioProcessorEditor::resized()
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    content.setTransform(juce::AffineTransform::scale(scale));
    content.setBounds(0, 0, kBaseWidth, kBaseHeight);

    // Top Broadcast Console Bar (Y: 14, H: 28)
    prevPresetBtn.setBounds(296, 14, 24, 28);
    presetBox.setBounds(323, 14, 212, 28);
    nextPresetBtn.setBounds(538, 14, 24, 28);

    slotABtn.setBounds(572, 14, 26, 28);
    slotBBtn.setBounds(600, 14, 26, 28);
    copyABBtn.setBounds(628, 14, 36, 28);
    hqBtn.setBounds(670, 14, 58, 28);
    bypassBtn.setBounds(732, 14, 48, 28);
    zoomBox.setBounds(784, 14, 62, 28);

    meterBridgeBounds = { 852, 9, 96, 38 };

    // 4-Column Smoked-Glass Telemetry CRT (Y: 66, H: 192)
    if (analysisPanel)
        analysisPanel->setBounds(24, 66, kBaseWidth - 48, 192);

    // Mode Selector Strip inside Lower Console Card (Y: 438, H: 24)
    formulaLabel.setBounds(36, 438, 52, 24);
    formulaBox.setBounds(92, 438, 138, 24);

    eqLabel.setBounds(244, 438, 32, 24);
    eqBox.setBounds(280, 438, 114, 24);

    oversampleLabel.setBounds(408, 438, 30, 24);
    oversampleBox.setBounds(442, 438, 76, 24);

    autoGainButton.setBounds(kBaseWidth - 154, 438, 118, 24);

    // Row 1: 6 Dials (DRIVE, B+ SAG, AC BIAS, ASYMMETRY, SPEED, BARKHAUSEN)
    auto layoutRow = [](int count, int rowY, juce::Slider* sliders[], juce::Label* labels[])
    {
        const int cardLeft = 36;
        const int cardW = kBaseWidth - 72;
        const int colW = cardW / count;
        const int knobW = 78;
        const int knobH = 86;

        for (int i = 0; i < count; ++i)
        {
            const int cx = cardLeft + i * colW + colW / 2;
            labels[i]->setBounds(cx - 52, rowY, 104, 15);
            sliders[i]->setBounds(cx - knobW / 2, rowY + 15, knobW, knobH);
        }
    };

    juce::Slider* r1Sliders[6] = { &driveSlider, &sagSlider, &biasSlider, &asymSlider, &ipsSlider, &hissSlider };
    juce::Label*  r1Labels[6]  = { &driveLabel,  &sagLabel,  &biasLabel,  &asymLabel,  &ipsLabel,  &hissLabel };
    layoutRow(6, 478, r1Sliders, r1Labels);

    // Row 2: 7 Dials (WOW, FLUTTER, SCRAPE, STEREO LINK, CROSSTALK, MIX, OUTPUT)
    juce::Slider* r2Sliders[7] = { &wowSlider, &flutterSlider, &scrapeSlider, &linkSlider, &xtalkSlider, &mixSlider, &outputSlider };
    juce::Label*  r2Labels[7]  = { &wowLabel,  &flutterLabel,  &scrapeLabel,  &linkLabel,  &xtalkLabel,  &mixLabel,  &outputLabel };
    layoutRow(7, 590, r2Sliders, r2Labels);
}
