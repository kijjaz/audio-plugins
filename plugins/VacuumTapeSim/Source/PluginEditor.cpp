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
                            const char* paramId, double defaultVal, std::unique_ptr<SliderAttachment>& att,
                            int textBoxW = 68, int textBoxH = 18, float fontSize = 10.5f)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, textBoxW, textBoxH);
        s.setTextValueSuffix(suffix);
        s.setDoubleClickReturnValue(true, defaultVal);
        s.setMouseDragSensitivity(145);
        s.setVelocityBasedMode(false);
        s.setVelocityModeParameters(0.42, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        content.addAndMakeVisible(s);

        l.setText(title, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::Font(fontSize, juce::Font::bold));
        l.setColour(juce::Label::textColourId, vts::CarbonGoldLookAndFeel::textOffWhite);
        content.addAndMakeVisible(l);

        att = std::make_unique<SliderAttachment>(audioProcessor.apvts, paramId, s);
    };

    // Row 1: Tube, Head Contour & Magnetic Oxide Stage (7 knobs)
    setupKnob(driveSlider,    driveLabel,    "DRIVE",      "x",    "drive",     1.0,   driveAtt);
    setupKnob(sagSlider,      sagLabel,      "B+ SAG",     "",     "sag",       0.25,  sagAtt);
    setupKnob(biasSlider,     biasLabel,     "AC BIAS",    "",     "bias",      0.0,   biasAtt);
    setupKnob(asymSlider,     asymLabel,     "ASYMMETRY",  "",     "asymmetry", 0.04,  asymAtt);
    setupKnob(ipsSlider,      ipsLabel,      "SPEED",      " IPS", "ips",       15.0,  ipsAtt);
    setupKnob(headBumpSlider, headBumpLabel, "HEAD BUMP",  " %",   "head_bump", 100.0, headBumpAtt);
    setupKnob(hissSlider,     hissLabel,     "BARKHAUSEN", "",     "hiss",      0.0,   hissAtt);

    // Row 2: Mechanical Transport, Stereo & Master (7 knobs)
    setupKnob(wowSlider,     wowLabel,     "WOW",         "",    "wow",         0.02,  wowAtt);
    setupKnob(flutterSlider, flutterLabel, "FLUTTER",     "",    "flutter",     0.01,  flutterAtt);
    setupKnob(scrapeSlider,  scrapeLabel,  "SCRAPE",      "",    "scrape",      0.06,  scrapeAtt);
    setupKnob(linkSlider,    linkLabel,    "STEREO LINK", " %",  "stereo_link", 90.0,  linkAtt);
    setupKnob(xtalkSlider,   xtalkLabel,   "CROSSTALK",   "",    "crosstalk",   0.12,  xtalkAtt);
    setupKnob(mixSlider,     mixLabel,     "MIX",         " %",  "mix",         100.0, mixAtt);
    setupKnob(outputSlider,  outputLabel,  "OUTPUT",      " dB", "output",      0.0,   outputAtt);

    // Recessed Left Bay: Mix-Bus & Transformer Iron Calibration Trimpots
    ironModeBox.addItemList({ "Servo Direct", "Steel Bus", "Nickel Master" }, 1);
    content.addAndMakeVisible(ironModeBox);
    ironModeAtt = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "iron_mode", ironModeBox);

    setupKnob(ironDriveSlider, ironDriveLabel, "IRON",     "%",   "iron_drive", 0.0,  ironDriveAtt, 54, 15, 8.8f);
    setupKnob(sagHpfSlider,    sagHpfLabel,    "SAG HPF",  " Hz", "sag_hpf",    20.0, sagHpfAtt,    54, 15, 8.8f);
    setupKnob(hfReproSlider,   hfReproLabel,   "HF REPRO", " dB", "hf_repro",   0.0,  hfReproAtt,   54, 15, 8.8f);

    // Recessed Right Bay: Mastering Mid-Side Matrix, Monitor & True-Peak Limiter
    matrixModeBox.addItemList({ "L/R", "M/S" }, 1);
    monitorModeBox.addItemList({ "MON: ST", "MON: MID", "MON: SIDE", "MON: MONO" }, 1);
    tpModeBox.addItemList({ "TP: OFF", "TP: LIMIT", "TP: SOFT" }, 1);
    content.addAndMakeVisible(matrixModeBox);
    content.addAndMakeVisible(monitorModeBox);
    content.addAndMakeVisible(tpModeBox);

    matrixModeAtt  = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "matrix_mode",  matrixModeBox);
    monitorModeAtt = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "monitor_mode", monitorModeBox);
    tpModeAtt      = std::make_unique<ComboBoxAttachment>(audioProcessor.apvts, "tp_mode",      tpModeBox);

    setupKnob(sideDriveSlider, sideDriveLabel, "SIDE DRV", " dB", "side_drive",   0.0,   sideDriveAtt, 50, 15, 8.5f);
    setupKnob(widthSlider,     widthLabel,     "WIDTH",    "%",   "stereo_width", 100.0, widthAtt,     50, 15, 8.5f);
    setupKnob(monoBassSlider,  monoBassLabel,  "MONO Hz",  " Hz", "mono_bass",    20.0,  monoBassAtt,  50, 15, 8.5f);
    setupKnob(tpCeilingSlider, tpCeilingLabel, "CEILING",  " dB", "tp_ceiling",   -1.0,  tpCeilingAtt, 50, 15, 8.5f);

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

    content.addAndMakeVisible(tzfButton);
    content.addAndMakeVisible(tapeStopButton);
    content.addAndMakeVisible(mixLockButton);
    content.addAndMakeVisible(autoGainButton);

    tzfAtt      = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "tz_flange", tzfButton);
    tapeStopAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "tape_stop", tapeStopButton);
    autoGainAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "auto_gain", autoGainButton);

    mixLockButton.setToggleState(audioProcessor.isMixLocked(), juce::dontSendNotification);
    mixLockButton.onClick = [this]
    {
        audioProcessor.setMixLocked(mixLockButton.getToggleState());
    };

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

    content.addAndMakeVisible(deltaBtn);
    content.addAndMakeVisible(hqBtn);
    content.addAndMakeVisible(bypassBtn);
    deltaAtt  = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "delta_listen", deltaBtn);
    hqAtt     = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "hq_offline",   hqBtn);
    bypassAtt = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "soft_bypass",  bypassBtn);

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

    // Easy / Pro View Mode Toggle & Quick-Start Mix-Bus / Mastering Pills
    easyProBtn.onClick = [this]
    {
        audioProcessor.setEasyMode(!audioProcessor.isEasyMode());
        updateViewMode();
    };
    content.addAndMakeVisible(easyProBtn);

    auto setupQuickPresetPill = [this](juce::TextButton& btn, int presetIdx, const char* tip)
    {
        btn.setTooltip(tip);
        btn.onClick = [this, presetIdx]
        {
            audioProcessor.setCurrentProgram(presetIdx);
            presetBox.setSelectedId(presetIdx + 1, juce::dontSendNotification);
        };
        content.addAndMakeVisible(btn);
    };
    setupQuickPresetPill(pillMixBus, 18, "Load 808 Thrust Steel Mix Bus: punchy low-end iron glue with kick-safe tube sag.");
    setupQuickPresetPill(pillMaster, 16, "Load ATR-102 Servo Master: clean 30 IPS mastering polish with -1.0 dBTP ceiling.");
    setupQuickPresetPill(pillWarm,    5, "Load 2-Inch Mix Bus Slam: warm 15 IPS vintage tape weight and smooth saturation.");
    setupQuickPresetPill(pillLoFi,   12, "Load Wobbly Cassette Deck: nostalgic pitch drift, hiss, and narrow-track grit.");

    ceilStreamBtn.setTooltip("Engage 4x True-Peak Brickwall Limiter (normalled to -1.0 dBTP; adjust with CEILING knob).");
    ceilLoudBtn.setTooltip("Engage 0-latency 4x True-Peak Soft-Clipper (normalled to -1.0 dBTP; adjust with CEILING knob).");
    ceilOffBtn.setTooltip("Turn True-Peak Ceiling OFF (un-limited floating-point output; 4x dBTP meter stays active).");
    ceilStreamBtn.onClick = [this] { applyQuickTpMode(vts::kTpLimit); };
    ceilLoudBtn.onClick   = [this] { applyQuickTpMode(vts::kTpSoft); };
    ceilOffBtn.onClick    = [this] { applyQuickTpMode(vts::kTpOff); };
    content.addAndMakeVisible(ceilStreamBtn);
    content.addAndMakeVisible(ceilLoudBtn);
    content.addAndMakeVisible(ceilOffBtn);

    // Plain-English Hover Tooltips (pure 7-bit ASCII)
    easyProBtn.setTooltip("Switch between EASY (essential mix-bus & mastering controls) and PRO (full 21-knob calibration deck).");
    driveSlider.setTooltip("Input warmth & tape saturation intensity. Higher values add thicker harmonic glue.");
    sagSlider.setTooltip("Tube power-supply compression (B+ sag). Glues transients together smoothly.");
    biasSlider.setTooltip("Ultrasonic AC bias: higher = smoother velvet highs; lower = edgier rock grit.");
    asymSlider.setTooltip("Tube triode even-harmonic asymmetry for richer 2nd-order warmth.");
    ipsSlider.setTooltip("Tape speed (7.5 to 30 IPS): 30 IPS is cleanest/airiest, 15 IPS is punchy, 7.5 IPS is dark/vintage.");
    headBumpSlider.setTooltip("Low-frequency tape head-bump bass weight (100% = classic studio contour).");
    hissSlider.setTooltip("Analog magnetic Barkhausen tape hiss floor.");
    wowSlider.setTooltip("Slow capstan pitch drift (wow). Keep near 0 for clean mastering.");
    flutterSlider.setTooltip("Fast mechanical tape pitch modulation (flutter).");
    scrapeSlider.setTooltip("Subtle 3.1 kHz idler-roller scrape texture.");
    linkSlider.setTooltip("Stereo linking of tube compression between Left and Right channels.");
    xtalkSlider.setTooltip("Analog head/transformer bleed between Left and Right channels.");
    mixSlider.setTooltip("Parallel Wet/Dry blend (100% = full tape, 30-60% = parallel glue).");
    outputSlider.setTooltip("Master output trim in dB (0.0 dB = unity gain).");
    ironModeBox.setTooltip("Transformer electronics: Servo Direct (clean), Steel Bus (punchy lows), Nickel Master (silky air).");
    ironDriveSlider.setTooltip("Low-frequency transformer core saturation depth (active in Steel Bus & Nickel Master).");
    sagHpfSlider.setTooltip("High-pass on the tube sag detector so kicks and 808s punch through without pumping.");
    hfReproSlider.setTooltip("Post-tape high-frequency air/tone shelf (-4.5 to +4.5 dB).");
    matrixModeBox.setTooltip("Stereo L/R or Mid-Side (M/S) tape processing.");
    monitorModeBox.setTooltip("Audition Stereo, Mid, Side, or Mono (automatically forced to Stereo during DAW bounce).");
    tpModeBox.setTooltip("4x True-Peak finalizer: OFF, LIMIT (1.5 ms brickwall), or SOFT (zero-latency soft-clip).");
    sideDriveSlider.setTooltip("Extra tape saturation on the Stereo Sides (active when Matrix is M/S).");
    widthSlider.setTooltip("Stereo image width (100% = normal, <100% = narrower, >100% = wider).");
    monoBassSlider.setTooltip("Folds sub-bass below this frequency cleanly to mono (20 Hz = OFF).");
    tpCeilingSlider.setTooltip("Maximum inter-sample True-Peak ceiling in dBTP (active when TP is LIMIT or SOFT).");
    formulaBox.setTooltip("Magnetic tape oxide formulation: 456 Grand, GP9 Modern, 250 Vintage, or Fe2O3 Cassette.");
    eqBox.setTooltip("Tape emphasis EQ calibration standard: NAB (warm US), CCIR (airy EU), or FLAT.");
    oversampleBox.setTooltip("Internal oversampling rate for alias-free saturation (HQ 8x auto-engages on export).");
    tzfButton.setTooltip("Through-Zero Flanging: aligns dry deck center for classic 2-deck tape jet sweeps.");
    tapeStopButton.setTooltip("Inertial mechanical tape brake (you can also click the spinning reels).");
    mixLockButton.setTooltip("Keep your current Mix % locked while browsing presets.");
    autoGainButton.setTooltip("Automatically compensates loudness as you adjust Drive and Sag.");
    deltaBtn.setTooltip("Audition only the difference (Wet - Dry) added by the tape machine.");
    hqBtn.setTooltip("Automatically render at 8x oversampling during DAW offline bounce.");
    bypassBtn.setTooltip("Click-free latency-preserved soft bypass.");

    // Aspect-locked corner resizing (80% .. 140%)
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));
    setResizeLimits(juce::roundToInt(kBaseWidth * 0.80f), juce::roundToInt(kBaseHeight * 0.80f),
                    juce::roundToInt(kBaseWidth * 1.40f), juce::roundToInt(kBaseHeight * 1.40f));

    content.setBounds(0, 0, kBaseWidth, kBaseHeight);
    updateViewMode();
    applyZoom(audioProcessor.getUiZoomPercent());
    startTimerHz(30);
}

VacuumTapeSimAudioProcessorEditor::~VacuumTapeSimAudioProcessorEditor()
{
    stopTimer();
    content.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void VacuumTapeSimAudioProcessorEditor::applyQuickTpMode(int tpModeIdx)
{
    if (auto* pMode = audioProcessor.apvts.getParameter("tp_mode"))
        pMode->setValueNotifyingHost(pMode->convertTo0to1(static_cast<float>(tpModeIdx)));
}

void VacuumTapeSimAudioProcessorEditor::updateViewMode()
{
    const bool easy = audioProcessor.isEasyMode();
    easyProBtn.setButtonText(easy ? "EASY VIEW" : "PRO VIEW");
    easyProBtn.setColour(juce::TextButton::buttonColourId,
        easy ? vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.28f) : juce::Colour(0xff23262b));
    easyProBtn.setColour(juce::TextButton::textColourOffId,
        easy ? vts::CarbonGoldLookAndFeel::goldHighlight : vts::CarbonGoldLookAndFeel::textOffWhite);

    // Easy-only quick-start & ceiling pills
    pillMixBus.setVisible(easy);
    pillMaster.setVisible(easy);
    pillWarm.setVisible(easy);
    pillLoFi.setVisible(easy);
    ceilStreamBtn.setVisible(easy);
    ceilLoudBtn.setVisible(easy);
    ceilOffBtn.setVisible(easy);

    // Pro-only calibration controls (CEILING stays visible in Easy mode so user can adjust from -1.0 dBTP!)
    const bool pro = !easy;
    ironDriveSlider.setVisible(pro);  ironDriveLabel.setVisible(pro);
    sagHpfSlider.setVisible(pro);     sagHpfLabel.setVisible(pro);
    sideDriveSlider.setVisible(pro);  sideDriveLabel.setVisible(pro);
    tpCeilingSlider.setVisible(true); tpCeilingLabel.setVisible(true);
    tpModeBox.setVisible(pro);

    biasSlider.setVisible(pro);       biasLabel.setVisible(pro);
    asymSlider.setVisible(pro);       asymLabel.setVisible(pro);
    ipsSlider.setVisible(pro);        ipsLabel.setVisible(pro);
    hissSlider.setVisible(pro);       hissLabel.setVisible(pro);
    wowSlider.setVisible(pro);        wowLabel.setVisible(pro);
    flutterSlider.setVisible(pro);    flutterLabel.setVisible(pro);
    scrapeSlider.setVisible(pro);     scrapeLabel.setVisible(pro);
    linkSlider.setVisible(pro);       linkLabel.setVisible(pro);
    xtalkSlider.setVisible(pro);      xtalkLabel.setVisible(pro);

    eqBox.setVisible(pro);            eqLabel.setVisible(pro);
    oversampleBox.setVisible(pro);    oversampleLabel.setVisible(pro);
    tzfButton.setVisible(pro);
    tapeStopButton.setVisible(pro);

    // Friendly plain-English labels in Easy Mode vs hardware engineering labels in Pro Mode
    driveLabel.setText(easy    ? "WARMTH"       : "DRIVE",       juce::dontSendNotification);
    sagLabel.setText(easy      ? "TUBE GLUE"    : "B+ SAG",      juce::dontSendNotification);
    headBumpLabel.setText(easy ? "BASS WEIGHT"  : "HEAD BUMP",   juce::dontSendNotification);
    hfReproLabel.setText(easy  ? "AIR / TONE"   : "HF REPRO",    juce::dontSendNotification);
    widthLabel.setText(easy    ? "STEREO WIDTH" : "WIDTH",       juce::dontSendNotification);
    monoBassLabel.setText(easy ? "MONO BASS"    : "MONO Hz",     juce::dontSendNotification);
    mixLabel.setText(easy      ? "WET / DRY"    : "MIX",         juce::dontSendNotification);
    outputLabel.setText(easy   ? "OUTPUT"       : "OUTPUT",      juce::dontSendNotification);

    // Match text-box & label sizing cleanly between Easy (large knobs) and Pro (bay trimpots)
    for (auto* s : { &hfReproSlider, &widthSlider, &monoBassSlider })
        s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, easy ? 68 : 52, easy ? 18 : 15);
    for (auto* l : { &hfReproLabel, &widthLabel, &monoBassLabel })
        l->setFont(juce::Font(easy ? 10.5f : 8.6f, juce::Font::bold));

    resized();
    repaint();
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
        tpOverLatched = false;
        holdInL = holdInR = holdOutL = holdOutR = 0.0f;
        audioProcessor.tapeEngine.resetLoudnessMeters();
        repaint();
        return;
    }

    // Hands-on mechanical reel brake: clicking either reel toggles inertial Tape-Stop
    if (leftReelBounds.contains(basePt) || rightReelBounds.contains(basePt))
    {
        if (auto* param = audioProcessor.apvts.getParameter("tape_stop"))
        {
            const bool cur = param->getValue() > 0.5f;
            param->beginChangeGesture();
            param->setValueNotifyingHost(cur ? 0.0f : 1.0f);
            param->endChangeGesture();
        }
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
    g.setFont(juce::Font(18.0f, juce::Font::bold));
    g.drawText("VACUUM TAPE SIM", 16, 8, 230, 22, juce::Justification::centredLeft);

    const int osFactor = audioProcessor.tapeEngine.getActiveOversampleFactor();
    const int pdcSmp   = audioProcessor.tapeEngine.getLatencySamples();
    const juce::String sub = "v1.2.0 | JA, IRON & M/S | "
                           + juce::String(osFactor) + "x (" + juce::String(pdcSmp) + " smp)";
    g.setColour(vts::CarbonGoldLookAndFeel::textMuted);
    g.setFont(juce::Font(9.2f, juce::Font::bold));
    g.drawText(sub, 16, 31, 256, 16, juce::Justification::centredLeft);

    // Dual-Channel Stereo L/R + 4x True-Peak (dBTP) Meter Bridge in Header
    const auto mb = meterBridgeBounds.toFloat();
    g.setColour(juce::Colour(0xff0b0d0f));
    g.fillRoundedRectangle(mb, 4.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.32f));
    g.drawRoundedRectangle(mb, 4.0f, 1.0f);

    const float inL   = audioProcessor.tapeEngine.getLiveInputPeakL();
    const float inR   = audioProcessor.tapeEngine.getLiveInputPeakR();
    const float tpL   = audioProcessor.tapeEngine.getLiveTruePeakL();
    const float tpR   = audioProcessor.tapeEngine.getLiveTruePeakR();
    const int tpMode  = static_cast<int>(audioProcessor.apvts.getRawParameterValue("tp_mode")->load());
    const float ceilDb = audioProcessor.apvts.getRawParameterValue("tp_ceiling")->load();
    const float ceilLin = std::pow(10.0f, ceilDb / 20.0f);
    const float overThresh = (tpMode == vts::kTpOff) ? 0.999f : (ceilLin * 1.012f);
    if (std::max(tpL, tpR) >= overThresh)
        tpOverLatched = true;

    auto linToNorm = [](float linVal) noexcept -> float
    {
        const float db = juce::Decibels::gainToDecibels(std::max(1e-4f, linVal));
        return juce::jlimit(0.0f, 1.0f, juce::jmap(db, -42.0f, 3.0f, 0.0f, 1.0f));
    };

    auto drawDualHorizMeter = [&](float y, const char* lbl, float valL, float valR,
                                  float pkL, float pkR, juce::Colour col)
    {
        g.setColour(vts::CarbonGoldLookAndFeel::textMuted);
        g.setFont(juce::Font(8.0f, juce::Font::bold));
        g.drawText(lbl, juce::roundToInt(mb.getX() + 4.0f), juce::roundToInt(y), 23, 10, juce::Justification::left);

        const float trackX = mb.getX() + 28.0f;
        const float trackW = mb.getWidth() - 58.0f;
        const juce::Rectangle<float> trL(trackX, y + 1.0f, trackW, 3.6f);
        const juce::Rectangle<float> trR(trackX, y + 5.6f, trackW, 3.6f);

        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.fillRoundedRectangle(trL, 1.2f);
        g.fillRoundedRectangle(trR, 1.2f);

        g.setColour(col);
        g.fillRoundedRectangle(trL.getX(), trL.getY(), trL.getWidth() * linToNorm(valL), trL.getHeight(), 1.2f);
        g.fillRoundedRectangle(trR.getX(), trR.getY(), trR.getWidth() * linToNorm(valR), trR.getHeight(), 1.2f);

        // -18 dBFS (0 VU) mastering calibration tick
        const float vu18X = trackX + trackW * juce::jmap(-18.0f, -42.0f, 3.0f, 0.0f, 1.0f);
        g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.40f));
        g.drawVerticalLine(juce::roundToInt(vu18X), trL.getY(), trR.getBottom());

        g.setColour(juce::Colours::white.withAlpha(0.82f));
        const float hxL = trL.getX() + trL.getWidth() * linToNorm(pkL);
        const float hxR = trR.getX() + trR.getWidth() * linToNorm(pkR);
        if (pkL > 0.002f) g.drawVerticalLine(juce::roundToInt(hxL), trL.getY(), trL.getBottom());
        if (pkR > 0.002f) g.drawVerticalLine(juce::roundToInt(hxR), trR.getY(), trR.getBottom());
    };

    drawDualHorizMeter(mb.getY() + 4.0f,  "IN", inL, inR, holdInL,  holdInR,  juce::Colour(0xffd4af37));
    drawDualHorizMeter(mb.getY() + 16.5f, "TP", tpL, tpR, holdOutL, holdOutR, juce::Colour(0xff6fe6a0));

    const float sagNorm = juce::jlimit(0.0f, 1.0f, -audioProcessor.tapeEngine.getLiveSagDb() / 10.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::textMuted);
    g.setFont(juce::Font(8.0f, juce::Font::bold));
    g.drawText("SAG", juce::roundToInt(mb.getX() + 4.0f), juce::roundToInt(mb.getY() + 29.0f), 23, 10, juce::Justification::left);
    const juce::Rectangle<float> sagTrack(mb.getX() + 28.0f, mb.getY() + 31.0f, mb.getWidth() - 58.0f, 5.5f);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.fillRoundedRectangle(sagTrack, 1.8f);
    g.setColour(juce::Colour(0xffff6633));
    g.fillRoundedRectangle(sagTrack.getX(), sagTrack.getY(), sagTrack.getWidth() * sagNorm, sagTrack.getHeight(), 1.8f);

    // True-Peak Over / Active Limiter LED badge
    const bool limActive = (tpMode != vts::kTpOff) && (audioProcessor.tapeEngine.getLiveLimiterGrDb() < -0.15f);
    const juce::Rectangle<float> clipRect(mb.getRight() - 26.0f, mb.getY() + 7.0f, 22.0f, 28.0f);
    g.setColour(tpOverLatched ? juce::Colour(0xffdd2222)
                              : (limActive ? juce::Colour(0xff995511) : juce::Colour(0xff201a16)));
    g.fillRoundedRectangle(clipRect, 3.0f);
    g.setColour((tpOverLatched || limActive) ? juce::Colours::white : vts::CarbonGoldLookAndFeel::textMuted.withAlpha(0.45f));
    g.setFont(juce::Font(7.0f, juce::Font::bold));
    g.drawText(tpOverLatched ? "OVER" : (limActive ? "LIM" : "dBTP"), clipRect, juce::Justification::centred);

    // Middle Mechanical Reel-to-Reel, Recessed Mastering Bays & Dual-Triode Deck (Y: 266 .. 420)
    const juce::Rectangle<float> deckCard(24.0f, 266.0f, static_cast<float>(kBaseWidth - 48), 154.0f);
    g.setColour(juce::Colour(0xff17191d));
    g.fillRoundedRectangle(deckCard, 7.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.24f));
    g.drawRoundedRectangle(deckCard, 7.0f, 1.0f);

    // Recessed Brass Deck-Plate Calibration Bays flanking the center Vacuum Tube
    const juce::Rectangle<float> leftBay(192.0f, 272.0f, 242.0f, 108.0f);
    const juce::Rectangle<float> rightBay(526.0f, 272.0f, 242.0f, 108.0f);
    for (const auto& bay : { leftBay, rightBay })
    {
        g.setColour(juce::Colour(0xff111317));
        g.fillRoundedRectangle(bay, 5.0f);
        g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.28f));
        g.drawRoundedRectangle(bay, 5.0f, 1.0f);
    }
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent);
    g.setFont(juce::Font(8.5f, juce::Font::bold));
    const bool easy = audioProcessor.isEasyMode();
    g.drawText(easy ? "QUICK-START ROLES" : "MIX BUS & IRON", 200, 276, 120, 16, juce::Justification::centredLeft);
    if (easy)
        g.drawText("MASTER CEILING", 534, 276, 100, 16, juce::Justification::centredLeft);

    const auto leftReelRect = leftReelBounds.toFloat();
    const auto rightReelRect = rightReelBounds.toFloat();

    // Wide 1-Inch Mastering Magnetic Tape Ribbon across tension rollers & head block
    const float rollerLY = 392.0f, rollerRY = 392.0f;
    const float rollerLX = 212.0f, rollerRX = static_cast<float>(kBaseWidth) - 212.0f;
    const float headX = static_cast<float>(kBaseWidth) * 0.5f;
    const float headY = 393.0f;

    g.setColour(juce::Colour(0xff523b28));
    juce::Path ribbon;
    ribbon.startNewSubPath(leftReelRect.getCentreX(), leftReelRect.getBottom() - 20.0f);
    ribbon.lineTo(rollerLX, rollerLY);
    ribbon.lineTo(headX - 48.0f, headY);
    ribbon.lineTo(headX + 48.0f, headY);
    ribbon.lineTo(rollerRX, rollerRY);
    ribbon.lineTo(rightReelRect.getCentreX(), rightReelRect.getBottom() - 20.0f);
    g.strokePath(ribbon, juce::PathStrokeType(2.2f));

    // Tension rollers & brushed brass head shield
    g.setColour(vts::CarbonGoldLookAndFeel::goldHighlight);
    g.fillEllipse(rollerLX - 6.5f, rollerLY - 6.5f, 13.0f, 13.0f);
    g.fillEllipse(rollerRX - 6.5f, rollerRY - 6.5f, 13.0f, 13.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::carbonDark);
    g.fillEllipse(rollerLX - 2.8f, rollerLY - 2.8f, 5.6f, 5.6f);
    g.fillEllipse(rollerRX - 2.8f, rollerRY - 2.8f, 5.6f, 5.6f);

    const bool stopEngaged = audioProcessor.apvts.getRawParameterValue("tape_stop")->load() > 0.5f;
    const bool tzfEngaged  = audioProcessor.apvts.getRawParameterValue("tz_flange")->load() > 0.5f;
    const int  matMode     = static_cast<int>(audioProcessor.apvts.getRawParameterValue("matrix_mode")->load());

    const juce::Rectangle<float> headBlock(headX - 52.0f, headY - 10.0f, 104.0f, 17.0f);
    g.setColour(stopEngaged ? juce::Colour(0xff4a1c18) : juce::Colour(0xff2c2f36));
    g.fillRoundedRectangle(headBlock, 3.0f);
    g.setColour(stopEngaged ? juce::Colour(0xffff6644) : vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.65f));
    g.drawRoundedRectangle(headBlock, 3.0f, 1.0f);
    g.setFont(juce::Font(8.0f, juce::Font::bold));
    const char* headTxt = stopEngaged ? "BRAKE ENGAGED"
                        : (tzfEngaged ? "2-DECK TZF SYNC"
                        : (matMode == vts::kMatrixMidSide ? "M/S MASTER HEAD" : "3-HEAD REC/REPRO"));
    g.drawText(headTxt, headBlock, juce::Justification::centred);

    g.setFont(juce::Font(7.8f, juce::Font::bold));
    g.setColour(vts::CarbonGoldLookAndFeel::textMuted.withAlpha(0.45f));
    g.drawText("CLICK REELS TO BRAKE", juce::roundToInt(headX - 75.0f), juce::roundToInt(headY + 8.0f),
               150, 11, juce::Justification::centred);

    // Draw Supply & Take-Up Reels + Center Glowing Dual-Triode Valve
    vts::CarbonGoldLookAndFeel::drawTapeReel(g, leftReelRect, leftReelAngle, 0.72f - 0.18f * tapePackPhase);
    vts::CarbonGoldLookAndFeel::drawTapeReel(g, rightReelRect, rightReelAngle, 0.54f + 0.18f * tapePackPhase);

    const juce::Rectangle<float> tubeBounds(headX - 38.0f, 270.0f, 76.0f, 106.0f);
    vts::CarbonGoldLookAndFeel::drawVacuumTube(g, tubeBounds, tubeGlow, tubeSag);

    // Lower Control Console Card (Y: 430 .. 702)
    const juce::Rectangle<float> knobCard(24.0f, 430.0f, static_cast<float>(kBaseWidth - 48), 272.0f);
    g.setColour(juce::Colour(0xff191c20));
    g.fillRoundedRectangle(knobCard, 7.0f);
    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.26f));
    g.drawRoundedRectangle(knobCard, 7.0f, 1.0f);

    g.setColour(vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.14f));
    g.drawLine(36.0f, 470.0f, static_cast<float>(kBaseWidth - 36), 470.0f, 1.0f);
}

void VacuumTapeSimAudioProcessorEditor::timerCallback()
{
    const bool bypassed  = audioProcessor.apvts.getRawParameterValue("soft_bypass")->load() > 0.5f;
    const float ips      = audioProcessor.apvts.getRawParameterValue("ips")->load();
    const float drive    = audioProcessor.apvts.getRawParameterValue("drive")->load();
    const float wowLive  = audioProcessor.tapeEngine.getLiveWow();
    const float capSpeed = audioProcessor.tapeEngine.getLiveCapstanSpeed();

    if (!bypassed && capSpeed > 0.0005f)
    {
        const float omega = (ips * 0.0042f) * capSpeed * (1.0f + 0.35f * wowLive);
        leftReelAngle  += omega * 0.94f;
        rightReelAngle += omega * 1.06f;
        if (leftReelAngle >= juce::MathConstants<float>::twoPi)  leftReelAngle -= juce::MathConstants<float>::twoPi;
        if (rightReelAngle >= juce::MathConstants<float>::twoPi) rightReelAngle -= juce::MathConstants<float>::twoPi;
        tapePackPhase = 0.5f + 0.5f * std::sin(leftReelAngle * 0.05f);
    }

    constexpr float kHoldDecay = 0.968f;
    holdInL  = std::max(audioProcessor.tapeEngine.getLiveInputPeakL(), holdInL  * kHoldDecay);
    holdInR  = std::max(audioProcessor.tapeEngine.getLiveInputPeakR(), holdInR  * kHoldDecay);
    holdOutL = std::max(audioProcessor.tapeEngine.getLiveTruePeakL(),  holdOutL * kHoldDecay);
    holdOutR = std::max(audioProcessor.tapeEngine.getLiveTruePeakR(),  holdOutR * kHoldDecay);

    const float vRail = audioProcessor.tapeEngine.getLiveTubeVoltage();
    tubeSag  = juce::jlimit(0.0f, 1.0f, (1.0f - vRail) * 1.8f);
    tubeGlow = juce::jlimit(0.12f, 1.0f, 0.16f + (drive / 10.0f) * 0.55f + tubeSag * 0.45f);

    const int curProg = audioProcessor.getCurrentProgram();
    if (presetBox.getSelectedId() != curProg + 1)
        presetBox.setSelectedId(curProg + 1, juce::dontSendNotification);

    if (mixLockButton.getToggleState() != audioProcessor.isMixLocked())
        mixLockButton.setToggleState(audioProcessor.isMixLocked(), juce::dontSendNotification);

    // Dim context-inactive trimpots visually so users immediately know what is active
    const bool isMs = static_cast<int>(audioProcessor.apvts.getRawParameterValue("matrix_mode")->load()) == vts::kMatrixMidSide;
    sideDriveSlider.setAlpha(isMs ? 1.0f : 0.42f);
    sideDriveLabel.setAlpha(isMs ? 1.0f : 0.42f);

    const bool isServo = static_cast<int>(audioProcessor.apvts.getRawParameterValue("iron_mode")->load()) == vts::kIronServoDirect;
    ironDriveSlider.setAlpha(isServo ? 0.42f : 1.0f);
    ironDriveLabel.setAlpha(isServo ? 0.42f : 1.0f);

    const int tpMode = static_cast<int>(audioProcessor.apvts.getRawParameterValue("tp_mode")->load());
    const float ceilDb = audioProcessor.apvts.getRawParameterValue("tp_ceiling")->load();
    tpCeilingSlider.setAlpha(tpMode == vts::kTpOff ? 0.42f : 1.0f);
    tpCeilingLabel.setAlpha(tpMode == vts::kTpOff ? 0.42f : 1.0f);

    if (audioProcessor.isEasyMode())
    {
        auto styleCeil = [](juce::TextButton& b, bool active)
        {
            b.setColour(juce::TextButton::buttonColourId,
                active ? vts::CarbonGoldLookAndFeel::goldAccent.withAlpha(0.32f) : juce::Colour(0xff1e2126));
            b.setColour(juce::TextButton::textColourOffId,
                active ? vts::CarbonGoldLookAndFeel::goldHighlight : vts::CarbonGoldLookAndFeel::textOffWhite);
        };
        styleCeil(ceilStreamBtn, tpMode == vts::kTpLimit);
        styleCeil(ceilLoudBtn,   tpMode == vts::kTpSoft);
        styleCeil(ceilOffBtn,    tpMode == vts::kTpOff);
    }

    if (analysisPanel)
    {
        analysisPanel->setTargetCeilingDb(ceilDb);
        analysisPanel->repaint();
    }
    repaint();
}

void VacuumTapeSimAudioProcessorEditor::resized()
{
    const float scale = static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth);
    content.setTransform(juce::AffineTransform::scale(scale));
    content.setBounds(0, 0, kBaseWidth, kBaseHeight);

    // Top Broadcast Console Bar (Y: 14, H: 28)
    prevPresetBtn.setBounds(274, 14, 22, 28);
    presetBox.setBounds(298, 14, 198, 28);
    nextPresetBtn.setBounds(498, 14, 22, 28);

    slotABtn.setBounds(526, 14, 24, 28);
    slotBBtn.setBounds(552, 14, 24, 28);
    copyABBtn.setBounds(578, 14, 34, 28);
    deltaBtn.setBounds(616, 14, 52, 28);
    hqBtn.setBounds(670, 14, 54, 28);
    bypassBtn.setBounds(726, 14, 44, 28);
    zoomBox.setBounds(772, 14, 58, 28);

    meterBridgeBounds = { 836, 7, 110, 42 };

    // 4-Column Smoked-Glass Telemetry CRT (Y: 66, H: 192)
    if (analysisPanel)
        analysisPanel->setBounds(24, 66, kBaseWidth - 48, 192);

    // Recessed Deck-Plate Bays (Y: 272 .. 380)
    const bool easy = audioProcessor.isEasyMode();
    if (easy)
    {
        // Left Bay: 4 1-Click Quick-Start Role Pills (2x2 grid)
        pillMixBus.setBounds(200, 300, 108, 30);
        pillMaster.setBounds(316, 300, 108, 30);
        pillWarm.setBounds(200, 338, 108, 30);
        pillLoFi.setBounds(316, 338, 108, 30);

        // Right Bay: Matrix + Monitor in header, LIMITER/SOFT CLIP/OFF buttons + user-adjustable CEILING knob (normalled -1.0 dBTP)
        matrixModeBox.setBounds(630, 275, 56, 19);
        monitorModeBox.setBounds(690, 275, 72, 19);
        ceilStreamBtn.setBounds(534, 300, 146, 22);
        ceilLoudBtn.setBounds(534, 326, 146, 22);
        ceilOffBtn.setBounds(534, 352, 146, 22);
        tpCeilingLabel.setBounds(688, 296, 72, 12);
        tpCeilingSlider.setBounds(694, 307, 60, 69);

        // Mode Strip inside Lower Console Card (Y: 438, H: 24)
        easyProBtn.setBounds(36, 438, 86, 24);
        formulaLabel.setBounds(132, 438, 46, 24);
        formulaBox.setBounds(180, 438, 134, 24);
        ironModeBox.setBounds(326, 438, 134, 24);
        mixLockButton.setBounds(712, 438, 96, 24);
        autoGainButton.setBounds(818, 438, 106, 24);

        // Spacious 4 + 4 Easy Musical Knob Grid
        auto layoutEasyRow = [](int rowY, juce::Slider* sliders[], juce::Label* labels[])
        {
            const int cardLeft = 48;
            const int cardW = kBaseWidth - 96;
            const int colW = cardW / 4;
            const int knobW = 86;
            const int knobH = 88;
            for (int i = 0; i < 4; ++i)
            {
                const int cx = cardLeft + i * colW + colW / 2;
                labels[i]->setBounds(cx - 64, rowY, 128, 15);
                sliders[i]->setBounds(cx - knobW / 2, rowY + 15, knobW, knobH);
            }
        };
        juce::Slider* e1S[4] = { &driveSlider, &sagSlider, &headBumpSlider, &hfReproSlider };
        juce::Label*  e1L[4] = { &driveLabel,  &sagLabel,  &headBumpLabel,  &hfReproLabel };
        layoutEasyRow(478, e1S, e1L);

        juce::Slider* e2S[4] = { &widthSlider, &monoBassSlider, &mixSlider, &outputSlider };
        juce::Label*  e2L[4] = { &widthLabel,  &monoBassLabel,  &mixLabel,  &outputLabel };
        layoutEasyRow(590, e2S, e2L);
        return;
    }

    // PRO VIEW: Full 21-Knob Calibration Console
    // Left Bay (X: 192 .. 434): Iron Topology + 3 Mix-Bus Trimpots
    ironModeBox.setBounds(300, 275, 128, 19);
    {
        juce::Slider* lSliders[3] = { &ironDriveSlider, &sagHpfSlider, &hfReproSlider };
        juce::Label*  lLabels[3]  = { &ironDriveLabel,  &sagHpfLabel,  &hfReproLabel };
        const int startX = 196;
        const int colW = 78;
        for (int i = 0; i < 3; ++i)
        {
            const int cx = startX + i * colW + colW / 2;
            lLabels[i]->setBounds(cx - 38, 296, 76, 12);
            lSliders[i]->setBounds(cx - 30, 307, 60, 69);
        }
    }

    // Right Bay (X: 526 .. 768): M/S Matrix, Monitor, True-Peak Mode + 4 Mastering Trimpots
    matrixModeBox.setBounds(531, 275, 64, 19);
    monitorModeBox.setBounds(598, 275, 82, 19);
    tpModeBox.setBounds(683, 275, 80, 19);
    {
        juce::Slider* rSliders[4] = { &sideDriveSlider, &widthSlider, &monoBassSlider, &tpCeilingSlider };
        juce::Label*  rLabels[4]  = { &sideDriveLabel,  &widthLabel,  &monoBassLabel,  &tpCeilingLabel };
        const int startX = 529;
        const int colW = 59;
        for (int i = 0; i < 4; ++i)
        {
            const int cx = startX + i * colW + colW / 2;
            rLabels[i]->setBounds(cx - 30, 296, 60, 12);
            rSliders[i]->setBounds(cx - 28, 307, 56, 69);
        }
    }

    // Mode Selector & Transport Feature Strip inside Lower Console Card (Y: 438, H: 24)
    easyProBtn.setBounds(36, 438, 78, 24);
    formulaLabel.setBounds(118, 438, 44, 24);
    formulaBox.setBounds(164, 438, 122, 24);

    eqLabel.setBounds(290, 438, 24, 24);
    eqBox.setBounds(316, 438, 94, 24);

    oversampleLabel.setBounds(414, 438, 24, 24);
    oversampleBox.setBounds(440, 438, 60, 24);

    tzfButton.setBounds(508, 438, 52, 24);
    tapeStopButton.setBounds(566, 438, 86, 24);
    mixLockButton.setBounds(658, 438, 86, 24);
    autoGainButton.setBounds(818, 438, 106, 24);

    // Symmetric 7 + 7 Precision Rotary Knob Grid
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

    // Row 1: 7 Dials (DRIVE, B+ SAG, AC BIAS, ASYMMETRY, SPEED, HEAD BUMP, BARKHAUSEN)
    juce::Slider* r1Sliders[7] = { &driveSlider, &sagSlider, &biasSlider, &asymSlider, &ipsSlider, &headBumpSlider, &hissSlider };
    juce::Label*  r1Labels[7]  = { &driveLabel,  &sagLabel,  &biasLabel,  &asymLabel,  &ipsLabel,  &headBumpLabel,  &hissLabel };
    layoutRow(7, 478, r1Sliders, r1Labels);

    // Row 2: 7 Dials (WOW, FLUTTER, SCRAPE, STEREO LINK, CROSSTALK, MIX, OUTPUT)
    juce::Slider* r2Sliders[7] = { &wowSlider, &flutterSlider, &scrapeSlider, &linkSlider, &xtalkSlider, &mixSlider, &outputSlider };
    juce::Label*  r2Labels[7]  = { &wowLabel,  &flutterLabel,  &scrapeLabel,  &linkLabel,  &xtalkLabel,  &mixLabel,  &outputLabel };
    layoutRow(7, 590, r2Sliders, r2Labels);
}
