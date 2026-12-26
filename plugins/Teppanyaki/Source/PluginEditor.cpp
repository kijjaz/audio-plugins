#include "PluginEditor.h"
#include "BinaryData.h"

using namespace TeppanyakiUI;

TeppanyakiAudioProcessorEditor::TeppanyakiAudioProcessorEditor(TeppanyakiAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      plateView_(p.getAPVTS())
{
    setLookAndFeel(&lookAndFeel_);

    // Load Retina Nano Banana Hardware Assets
    chassisImg_     = juce::ImageCache::getFromMemory(BinaryData::teppanyaki_chassis_jpg,  BinaryData::teppanyaki_chassis_jpgSize);
    strainMeterImg_ = juce::ImageCache::getFromMemory(BinaryData::strain_meter_bezel_jpg,  BinaryData::strain_meter_bezel_jpgSize);
    damperMotorImg_ = juce::ImageCache::getFromMemory(BinaryData::damper_motor_window_jpg, BinaryData::damper_motor_window_jpgSize);

    // --- Interactive 2D Plate View ---
    addAndMakeVisible(plateView_);
    plateView_.onHoverInfo = [this](const juce::String& title, const juce::String& badge, const juce::String& detail)
    {
        infoCategory_   = "2D TRANSDUCERS";
        infoAccent_     = Palette::kSteelCyan;
        infoTitle_      = title;
        infoValueBadge_ = badge;
        infoDetail_     = detail;
        repaint(inspectorBounds_);
    };
    registerHelp(plateView_, "2D PLATE ARENA", Palette::kSteelCyan,
                 "SUSPENDED KIRCHHOFF-LOVE & VON KARMAN METAL SHEET",
                 "Live 3D-shaded 2D bending wavefield on 4 tension springs. Drag [DRIVER] or [L] / [R] piezo contact mics across the metal sheet.");

    // --- Top Console Bar: Guide, Category Filter Pills, Preset Browser, A/B & Bypass ---
    guideBtn_.setClickingTogglesState(true);
    guideBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    guideBtn_.onClick = [this]()
    {
        showGuideOverlay_ = guideBtn_.getToggleState();
        repaint();
    };
    addAndMakeVisible(guideBtn_);
    registerHelp(guideBtn_, "MANUAL", Palette::kTungstenGold, "INTERACTIVE SIGNAL & PHYSICS GUIDE",
                 "Opens the visual signal-flow schematic, Von Karman sizzle recipes, and 4-alloy metallurgy reference.");

    static constexpr std::array<const char*, kNumCats> kCatLabels = {{
        "ALL", "140", "240", "SIZZLE", "TIGHT", "EXOTIC"
    }};
    for (int i = 0; i < kNumCats; ++i)
    {
        catBtns_[static_cast<size_t>(i)].setButtonText(kCatLabels[static_cast<size_t>(i)]);
        catBtns_[static_cast<size_t>(i)].setClickingTogglesState(false);
        catBtns_[static_cast<size_t>(i)].setColour(juce::TextButton::buttonOnColourId, Palette::kSteelCyan);
        catBtns_[static_cast<size_t>(i)].onClick = [this, i]() { rebuildPresetMenu(i, true); };
        addAndMakeVisible(catBtns_[static_cast<size_t>(i)]);
        registerHelp(catBtns_[static_cast<size_t>(i)], "PRESETS", Palette::kSteelCyan,
                     juce::String("FILTER CATEGORY: ") + kCatLabels[static_cast<size_t>(i)],
                     "Filters the 18 factory presets by role (Classic EMT 140, Compact Gold 240, Von Karman Sizzle, Tight Drum, or Exotic Alloys).");
    }

    prevPresetBtn_.onClick = [this]() { stepPreset(-1); };
    nextPresetBtn_.onClick = [this]() { stepPreset(+1); };
    addAndMakeVisible(prevPresetBtn_);
    addAndMakeVisible(nextPresetBtn_);

    presetBox_.onChange = [this]()
    {
        const int selId = presetBox_.getSelectedId();
        if (selId > 0)
            audioProcessor_.setCurrentProgram(selId - 1);
    };
    addAndMakeVisible(presetBox_);
    rebuildPresetMenu(0, false);
    registerHelp(presetBox_, "PRESETS", Palette::kTungstenGold, "FACTORY PRESET BROWSER (0.0 dB UNITY TRIM)",
                 "18 calibrated multi-alloy plate presets. Every factory preset rests at 0.0 dB master trim for gain-matched auditioning.");

    slotABtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    slotBBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    copyABBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    bypassBtn_.setClickingTogglesState(true);
    bypassBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTeppanHot);

    slotABtn_.onClick  = [this]() { audioProcessor_.selectSlotAB(0); syncModeButtons(); };
    slotBBtn_.onClick  = [this]() { audioProcessor_.selectSlotAB(1); syncModeButtons(); };
    copyABBtn_.onClick = [this]() { audioProcessor_.copyActiveSlotToOther(); };
    bypassBtn_.onClick = [this]() { audioProcessor_.setSoftBypass(bypassBtn_.getToggleState()); };

    addAndMakeVisible(slotABtn_);
    addAndMakeVisible(slotBBtn_);
    addAndMakeVisible(copyABBtn_);
    addAndMakeVisible(bypassBtn_);

    registerHelp(slotABtn_,  "COMPARE", Palette::kTungstenGold, "STATE SLOT A", "Switches instantaneously to comparison snapshot A.");
    registerHelp(slotBBtn_,  "COMPARE", Palette::kTungstenGold, "STATE SLOT B", "Switches instantaneously to comparison snapshot B.");
    registerHelp(copyABBtn_, "COMPARE", Palette::kTungstenGold, "COPY A <-> B", "Copies the active plate setup into the inactive comparison slot.");
    registerHelp(bypassBtn_, "COMPARE", Palette::kTeppanHot,    "CLICK-FREE SOFT BYPASS", "Smoothly crossfades to dry signal with zero latency jump.");

    // --- Right Hardware Tower: Damper Brake, Stereo Driver Mode, FDTD Quality Tier & HQ Bounce ---
    damperBrakeBtn_.setClickingTogglesState(true);
    damperBrakeBtn_.getProperties().set("isBrake", true);
    addAndMakeVisible(damperBrakeBtn_);
    damperBrakeAttach_ = std::make_unique<ButtonAttachment>(audioProcessor_.getAPVTS(), "damperBrake", damperBrakeBtn_);
    registerHelp(damperBrakeBtn_, "DAMPER BRAKE", Palette::kTeppanHot,
                 "MECHANICAL FELT DAMPER CLAMP (PLATE CHOKE)",
                 "Drives the worm-gear motor carriage to 0.0 mm, clamping the porous felt pad onto the metal sheet to choke a 6s tail in ~100 ms.");

    monoDrvBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTeppanEmber);
    dualDrvBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTeppanEmber);
    monoDrvBtn_.onClick = [this]()
    {
        if (auto* param = audioProcessor_.getAPVTS().getParameter("trueStereo"))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(0.0f);
            param->endChangeGesture();
        }
        syncModeButtons();
    };
    dualDrvBtn_.onClick = [this]()
    {
        if (auto* param = audioProcessor_.getAPVTS().getParameter("trueStereo"))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(1.0f);
            param->endChangeGesture();
        }
        syncModeButtons();
    };
    addAndMakeVisible(monoDrvBtn_);
    addAndMakeVisible(dualDrvBtn_);
    registerHelp(monoDrvBtn_, "DRIVER TOPOLOGY", Palette::kTeppanEmber, "CLASSIC SINGLE MOVING-COIL DRIVER",
                 "Authentically sums L+R into one electromagnetic voice coil (classic EMT 140), relying on asymmetric L/R piezo pickups for stereo width.");
    registerHelp(dualDrvBtn_, "DRIVER TOPOLOGY", Palette::kTeppanEmber, "DUAL-DRIVER TRUE STEREO COUPLING",
                 "Excites two mirrored voice coils (DRV L & DRV R) on the same sheet so Left and Right stereo wavefields cross-modulate nonlinearly.");

    qualityBox_.addItemList({ "Eco (12k L1)", "Studio (16k L1)", "Ultra (24k)", "Supreme (48k Full)" }, 1);
    addAndMakeVisible(qualityBox_);
    qualityAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "quality", qualityBox_);
    registerHelp(qualityBox_, "FDTD ENGINE", Palette::kSteelCyan, "L1-RESIDENT 2D FDTD GRID RESOLUTION",
                 "Eco (12k L1 ~1.4% CPU), Studio (16k L1 ~3.3% CPU default), Ultra (24k ~14% CPU), or Supreme (48k full 2D PDE for master/bounce).", "quality");

    hqBounceBtn_.setClickingTogglesState(true);
    hqBounceBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kSteelCyan);
    addAndMakeVisible(hqBounceBtn_);
    hqBounceAttach_ = std::make_unique<ButtonAttachment>(audioProcessor_.getAPVTS(), "hqBounce", hqBounceBtn_);
    registerHelp(hqBounceBtn_, "FDTD ENGINE", Palette::kSteelCyan, "AUTO SUPREME 48K OFFLINE DAW BOUNCE",
                 "Automatically upgrades to the full-bandwidth 48 kHz 2D FDTD grid whenever your DAW performs an offline audio export/bounce.");

    // --- Card 1: Plate Metallurgy & Geometry ---
    alloyBox_.addItemList({ "Cold-Rolled Steel (140)", "24k Gold Foil (240)", "Titanium (Ti-6Al-4V)", "Phosphor Bronze (C510)" }, 1);
    addAndMakeVisible(alloyBox_);
    alloyAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "alloy", alloyBox_);
    registerHelp(alloyBox_, "METALLURGY", Palette::kSteelCyan, "SHEET METAL ALLOY (E, RHO, POISSON)",
                 "Steel 140 = classic Abbey liquid whip | Gold Foil 240 = dense dark 80um leaf | Titanium = fast glassy snap | Bronze = smoky bell warmth.", "alloy");

    setupKnob(sizeSlider_, sizeLabel_, "SIZE", "sizeScale", Palette::kSteelCyan,
              "METALLURGY", "PLATE DIMENSIONS (LX x LY)",
              "Scales physical sheet length and width (50% - 150%). Larger plates increase modal density (~18,000+ modes) and deepen low-frequency bloom.");
    setupKnob(thicknessSlider_, thicknessLabel_, "THICKNESS", "thicknessScale", Palette::kSteelCyan,
              "METALLURGY", "SHEET THICKNESS (BENDING KAPPA)",
              "Scales sheet thickness (0.50x - 2.00x). Thinner metal bends more easily, increasing high-frequency dispersion chirp and Von Karman sizzle.");
    setupKnob(tensionSlider_, tensionLabel_, "TENSION", "tensionScale", Palette::kSteelCyan,
              "METALLURGY", "CORNER SPRING SUSPENSION TENSION",
              "Adjusts perimeter spring tension (25% - 250%). Higher tension raises fundamental membrane wave speed c for tighter transient attack.");

    sizeAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "sizeScale",      sizeSlider_);
    thicknessAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "thicknessScale", thicknessSlider_);
    tensionAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "tensionScale",   tensionSlider_);

    // --- Card 2: Porous Damper & Teppan Sizzle ---
    setupKnob(lowDecaySlider_, lowDecayLabel_, "LOW T60", "t60Low", Palette::kDamperSage,
              "DAMPER PAD", "LOW-FREQUENCY DECAY TIME (RT60)",
              "Controls motorized porous felt pad distance (0.30 - 8.00 s). Sets frequency-independent viscous air damping (sigma_0) across the plate.");
    setupKnob(highDecaySlider_, highDecayLabel_, "HIGH 8K", "t60High", Palette::kDamperSage,
              "DAMPER PAD", "HIGH-FREQUENCY 8 KHZ DECAY (SIGMA_1)",
              "Controls thermoelastic & high-frequency porous absorption at 8 kHz (0.20 - 5.00 s). Lower values tame metallic sibilance; higher values shimmer.");
    setupKnob(sizzleSlider_, sizzleLabel_, "VK SIZZLE", "sizzleDrive", Palette::kTeppanEmber,
              "VON KARMAN", "VON KARMAN NONLINEAR IRON SIZZLE",
              "Drives cubic geometric in-plane stretching! Soft hits stay linear; hard transients kick the strain needle, bend pitch (+cents), and splash harmonics.");
    setupKnob(airSlider_, airLabel_, "DISP AIR", "airShimmer", Palette::kTungstenGold,
              "DISPERSION", "HIGH-FREQUENCY BENDING-WAVE AIR",
              "Controls top-octave dispersive bending-wave whip (omega ~ kappa * k^2), where treble ripples race ahead of bass waves across the metal.");

    lowDecayAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "t60Low",      lowDecaySlider_);
    highDecayAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "t60High",     highDecaySlider_);
    sizzleAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "sizzleDrive", sizzleSlider_);
    airAttach_       = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "airShimmer",  airSlider_);

    // --- Card 3: Studio Pre-Delay & Output ---
    setupKnob(preDelaySlider_, preDelayLabel_, "PRE-DLY", "preDelayMs", Palette::kTungstenGold,
              "STUDIO MIX", "TAPE / DIGITAL PRE-DELAY (0 - 250 MS)",
              "Separates dry vocal or drum attack from the onset of plate reflections (15 - 35 ms keeps lead vocals upfront in front of a lush tail).");
    setupKnob(lowCutSlider_, lowCutLabel_, "LOW CUT", "lowCutHz", Palette::kTungstenGold,
              "STUDIO MIX", "ABBEY MUD-CUT INPUT HPF (20 - 600 HZ)",
              "Shapes low-frequency energy entering the voice-coil driver. Roll up to 140 - 220 Hz to prevent kick/bass boom while keeping high-end sizzle.");
    setupKnob(widthSlider_, widthLabel_, "WIDTH", "stereoWidth", Palette::kTungstenGold,
              "STUDIO MIX", "STEREO PICKUP M/S WIDTH (0 - 150%)",
              "0% collapses wet plate pickups to mono; 100% preserves natural L/R piezo geometry; 150% expands stereo side decorrelation.");
    setupKnob(mixSlider_, mixLabel_, "MIX", "mix", Palette::kTungstenGold,
              "STUDIO MIX", "EQUAL-POWER DRY / WET BLEND",
              "Gain-calibrated equal-power curve so sweeping from 0% Dry to 100% Wet Aux maintains consistent perceived program loudness.");
    setupKnob(trimSlider_, trimLabel_, "TRIM", "trimDb", Palette::kTungstenGold,
              "STUDIO MIX", "MASTER OUTPUT TRIM (0.0 DB UNITY)",
              "Clean post-mix gain trim (-12 to +12 dB). All 18 factory presets rest at 0.0 dB unity with full internal component-level calibration.", true);

    preDelayAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "preDelayMs",  preDelaySlider_);
    lowCutAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "lowCutHz",    lowCutSlider_);
    widthAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "stereoWidth", widthSlider_);
    mixAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "mix",         mixSlider_);
    trimAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "trimDb",      trimSlider_);

    setSize(1120, 700);
    syncModeButtons();
    timerCallback();
    startTimerHz(30);
}

TeppanyakiAudioProcessorEditor::~TeppanyakiAudioProcessorEditor()
{
    stopTimer();
    tooltipWindow_.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

juce::Image TeppanyakiAudioProcessorEditor::renderHeadlessPreview()
{
    timerCallback();
    return createComponentSnapshot(getLocalBounds(), true, 1.0f);
}

void TeppanyakiAudioProcessorEditor::setupKnob(juce::Slider& slider,
                                               juce::Label& label,
                                               const juce::String& text,
                                               const juce::String& paramId,
                                               juce::Colour accent,
                                               const juce::String& category,
                                               const juce::String& helpTitle,
                                               const juce::String& helpBody,
                                               bool bipolar)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    slider.getProperties().set("bipolar", bipolar);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(10.2f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, Palette::kTextPrimary.withAlpha(0.88f));
    addAndMakeVisible(label);

    registerHelp(slider, category, accent, helpTitle, helpBody, paramId);
}

void TeppanyakiAudioProcessorEditor::registerHelp(juce::Component& comp,
                                                  const juce::String& category,
                                                  juce::Colour accent,
                                                  const juce::String& helpTitle,
                                                  const juce::String& helpBody,
                                                  const juce::String& paramId)
{
    helpMap_[&comp] = { category, accent, helpTitle, helpBody, paramId };
}

void TeppanyakiAudioProcessorEditor::rebuildPresetMenu(int categoryIdx, bool loadFirstInCat)
{
    activeCategoryIdx_ = juce::jlimit(0, kNumCats - 1, categoryIdx);
    for (int i = 0; i < kNumCats; ++i)
        catBtns_[static_cast<size_t>(i)].setToggleState(i == activeCategoryIdx_, juce::dontSendNotification);

    presetBox_.clear(juce::dontSendNotification);
    const auto& presets = TeppanyakiDSP::getFactoryPresets();
    int firstMatchIdx = -1;

    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
    {
        const auto cat = static_cast<int>(presets[static_cast<size_t>(i)].category);
        if (activeCategoryIdx_ == 0 || cat == activeCategoryIdx_)
        {
            presetBox_.addItem(presets[static_cast<size_t>(i)].name, i + 1);
            if (firstMatchIdx < 0)
                firstMatchIdx = i;
        }
    }

    if (loadFirstInCat && firstMatchIdx >= 0)
    {
        audioProcessor_.setCurrentProgram(firstMatchIdx);
        presetBox_.setSelectedId(firstMatchIdx + 1, juce::dontSendNotification);
    }
    else
    {
        presetBox_.setSelectedId(audioProcessor_.getCurrentProgram() + 1, juce::dontSendNotification);
    }
}

void TeppanyakiAudioProcessorEditor::stepPreset(int delta)
{
    const int numItems = presetBox_.getNumItems();
    if (numItems <= 0)
        return;

    int curIdx = presetBox_.getSelectedItemIndex();
    if (curIdx < 0)
        curIdx = 0;
    const int nextIdx = (curIdx + delta + numItems) % numItems;
    presetBox_.setSelectedItemIndex(nextIdx, juce::sendNotification);
}

void TeppanyakiAudioProcessorEditor::syncModeButtons()
{
    const int ab = audioProcessor_.getActiveSlotAB();
    slotABtn_.setToggleState(ab == 0, juce::dontSendNotification);
    slotBBtn_.setToggleState(ab == 1, juce::dontSendNotification);
    bypassBtn_.setToggleState(audioProcessor_.isSoftBypassed(), juce::dontSendNotification);

    bool isTrueStereo = false;
    if (auto* v = audioProcessor_.getAPVTS().getRawParameterValue("trueStereo"))
        isTrueStereo = (v->load(std::memory_order_relaxed) > 0.5f);

    monoDrvBtn_.setToggleState(!isTrueStereo, juce::dontSendNotification);
    dualDrvBtn_.setToggleState(isTrueStereo,  juce::dontSendNotification);
}

void TeppanyakiAudioProcessorEditor::updateHoverInspector()
{
    const auto mousePos = juce::Desktop::getInstance().getMainMouseSource().getScreenPosition();
    const auto localPt  = getLocalPoint(nullptr, mousePos).roundToInt();

    if (strainMeterBounds_.contains(localPt))
    {
        const juce::String badge = juce::String(latestSnap_.strainPct, 1) + "% (+" + juce::String(latestSnap_.shimmerCents, 1) + " ct)";
        if (infoTitle_ != "ILLUMINATED VON KARMAN STRAIN & SIZZLE METER" || infoValueBadge_ != badge)
        {
            infoCategory_   = "VON KARMAN";
            infoAccent_     = Palette::kTeppanEmber;
            infoTitle_      = "ILLUMINATED VON KARMAN STRAIN & SIZZLE METER";
            infoValueBadge_ = badge;
            infoDetail_     = "Ballistic moving-coil readout of live in-plane sheet stretching (% of CFL headroom) and dynamic Berger upward pitch glide (+cents @ 440 Hz).";
            repaint(inspectorBounds_);
        }
        return;
    }

    if (motorWindowBounds_.contains(localPt))
    {
        const bool clamped = (latestSnap_.damperGapMm <= 0.05f);
        const juce::String badge = clamped ? "0.0 mm [CLAMPED]" : (juce::String(latestSnap_.damperGapMm, 1) + " mm");
        if (infoTitle_ != "EMT WORM-GEAR DAMPER CARRIAGE & PILOT WINDOW" || infoValueBadge_ != badge)
        {
            infoCategory_   = "DAMPER MOTOR";
            infoAccent_     = Palette::kDamperSage;
            infoTitle_      = "EMT WORM-GEAR DAMPER CARRIAGE & PILOT WINDOW";
            infoValueBadge_ = badge;
            infoDetail_     = "Shows live mechanical lead-screw felt pad gap (0 - 30.4 mm) driven by LOW T60, and faceted red-amber jewel pilot lamp status.";
            repaint(inspectorBounds_);
        }
        return;
    }

    auto* comp = getComponentAt(localPt);
    while (comp != nullptr && comp != this)
    {
        const auto it = helpMap_.find(comp);
        if (it != helpMap_.end())
        {
            const auto& entry = it->second;
            juce::String badge;
            if (entry.paramId.isNotEmpty())
            {
                if (auto* param = audioProcessor_.getAPVTS().getParameter(entry.paramId))
                    badge = param->getCurrentValueAsText();
            }
            if (infoTitle_ != entry.title || infoValueBadge_ != badge)
            {
                infoCategory_   = entry.category;
                infoAccent_     = entry.accent;
                infoTitle_      = entry.title;
                infoValueBadge_ = badge;
                infoDetail_     = entry.description;
                repaint(inspectorBounds_);
            }
            return;
        }
        comp = comp->getParentComponent();
    }
}

void TeppanyakiAudioProcessorEditor::timerCallback()
{
    audioProcessor_.getLatestWavefieldSnapshot(latestSnap_);

    auto rd = [this](const char* id, float fb) -> float
    {
        if (auto* v = audioProcessor_.getAPVTS().getRawParameterValue(id))
            return v->load(std::memory_order_relaxed);
        return fb;
    };

    const int   alloy   = static_cast<int>(std::round(rd("alloy", 0.0f)));
    const float sizeSc  = rd("sizeScale", 1.0f);
    const bool  trueSt  = rd("trueStereo", 0.0f) > 0.5f;
    const bool  brakeOn = rd("damperBrake", 0.0f) > 0.5f;

    // Realistic Weston/Sifam moving-coil needle ballistics (snappy attack, damped release)
    const float targetPct = juce::jlimit(0.0f, 100.0f, latestSnap_.strainPct);
    const float needleAlpha = (targetPct > smoothNeedlePct_) ? 0.38f : 0.14f;
    smoothNeedlePct_ += needleAlpha * (targetPct - smoothNeedlePct_);

    const float targetGap = brakeOn ? 0.0f : std::min(30.4f, 3.8f * rd("t60Low", 3.2f));
    smoothGapMm_ += 0.28f * (targetGap - smoothGapMm_);

    // Keep preset selector synchronized when host DAW changes programs externally
    const int hostProgId = audioProcessor_.getCurrentProgram() + 1;
    if (!presetBox_.isPopupActive() && presetBox_.getSelectedId() != hostProgId)
    {
        if (presetBox_.indexOfItemId(hostProgId) < 0)
            rebuildPresetMenu(0, false);
        else
            presetBox_.setSelectedId(hostProgId, juce::dontSendNotification);
    }

    plateView_.updateSnapshot(latestSnap_, alloy, sizeSc, trueSt, brakeOn);
    syncModeButtons();
    updateHoverInspector();

    repaint(meterBounds_);
    repaint(strainMeterBounds_);
    repaint(motorWindowBounds_);
    repaint(topologyStripBounds_);
}

void TeppanyakiAudioProcessorEditor::resized()
{
    // Respect outer 64 px charred-cedar wood cheeks + tarnished-brass vertical inlay strips!
    constexpr int kInnerX = 74;
    constexpr int kInnerW = 1120 - 2 * kInnerX; // 972 px

    headerBounds_    = { kInnerX, 10, kInnerW, 50 };
    inspectorBounds_ = { kInnerX, 66, kInnerW, 48 };

    // Top Console Bar layout
    int hx = headerBounds_.getX() + 188;
    const int hy = headerBounds_.getY() + 12;
    guideBtn_.setBounds(hx, hy, 60, 26);
    hx += 66;

    for (int i = 0; i < kNumCats; ++i)
    {
        const int w = (i <= 2) ? 36 : 48;
        catBtns_[static_cast<size_t>(i)].setBounds(hx, hy, w, 26);
        hx += w + 3;
    }
    hx += 5;

    prevPresetBtn_.setBounds(hx, hy, 22, 26); hx += 24;
    presetBox_.setBounds(hx, hy, 188, 26);    hx += 190;
    nextPresetBtn_.setBounds(hx, hy, 22, 26); hx += 27;

    slotABtn_.setBounds(hx, hy, 24, 26);  hx += 26;
    slotBBtn_.setBounds(hx, hy, 24, 26);  hx += 26;
    copyABBtn_.setBounds(hx, hy, 34, 26); hx += 36;
    bypassBtn_.setBounds(hx, hy, 38, 26); hx += 42;

    meterBounds_ = { hx, headerBounds_.getY() + 9, headerBounds_.getRight() - hx - 8, 32 };

    // Centerpiece: Left 2D Plate Arena + Right Hardware Telemetry Tower
    plateView_.setBounds(kInnerX, 122, 646, 342);

    const int towerX = kInnerX + 646 + 8; // 728
    const int towerW = kInnerW - 646 - 8; // 318
    strainMeterBounds_   = { towerX, 122, towerW, 152 };
    motorWindowBounds_   = { towerX, 280, towerW, 106 };
    damperBrakeBtn_.setBounds(towerX, 390, towerW, 25);
    topologyStripBounds_ = { towerX, 419, towerW, 45 };

    // Controls inside Topology Strip (2 crisp rows)
    const int halfStripW = (towerW - 18) / 2;
    monoDrvBtn_.setBounds(towerX + 6, 422, halfStripW, 18);
    dualDrvBtn_.setBounds(monoDrvBtn_.getRight() + 6, 422, halfStripW, 18);

    qualityBox_.setBounds(towerX + 6, 443, 186, 19);
    hqBounceBtn_.setBounds(qualityBox_.getRight() + 6, 443, towerW - 12 - 192 - 22, 19);

    // Bottom 3 Riveted Brushed-Anodized Sub-Plates (total width = 304 + 8 + 326 + 8 + 326 = 972 px)
    card1Bounds_ = { kInnerX,       472, 304, 216 };
    card2Bounds_ = { kInnerX + 312, 472, 326, 216 };
    card3Bounds_ = { kInnerX + 646, 472, 326, 216 };

    // Card 1: Alloy Dropdown + 3 Knobs (Size, Thickness, Tension)
    alloyBox_.setBounds(card1Bounds_.getX() + 14, card1Bounds_.getY() + 34, card1Bounds_.getWidth() - 28, 25);
    {
        const int kw = 86, kh = 108;
        const int ky = card1Bounds_.getY() + 84;
        const int startX = card1Bounds_.getX() + 14;
        const int stepX  = 95;

        juce::Slider* knobs[3] = { &sizeSlider_, &thicknessSlider_, &tensionSlider_ };
        juce::Label*  labs[3]  = { &sizeLabel_,  &thicknessLabel_,  &tensionLabel_  };
        for (int i = 0; i < 3; ++i)
        {
            labs[i]->setBounds(startX + i * stepX, ky - 17, kw, 15);
            knobs[i]->setBounds(startX + i * stepX, ky, kw, kh);
        }
    }

    // Card 2: 4 Knobs (Low T60, High 8k, VK Sizzle, Disp Air)
    {
        const int kw = 72, kh = 126;
        const int ky = card2Bounds_.getY() + 68;
        const int startX = card2Bounds_.getX() + 11;
        const int stepX  = 78;

        juce::Slider* knobs[4] = { &lowDecaySlider_, &highDecaySlider_, &sizzleSlider_, &airSlider_ };
        juce::Label*  labs[4]  = { &lowDecayLabel_,  &highDecayLabel_,  &sizzleLabel_,  &airLabel_  };
        for (int i = 0; i < 4; ++i)
        {
            labs[i]->setBounds(startX + i * stepX, ky - 18, kw, 15);
            knobs[i]->setBounds(startX + i * stepX, ky, kw, kh);
        }
    }

    // Card 3: 5 Knobs (Pre-Delay, Low Cut, Width, Mix, Trim)
    {
        const int kw = 58, kh = 126;
        const int ky = card3Bounds_.getY() + 68;
        const int startX = card3Bounds_.getX() + 9;
        const int stepX  = 62;

        juce::Slider* knobs[5] = { &preDelaySlider_, &lowCutSlider_, &widthSlider_, &mixSlider_, &trimSlider_ };
        juce::Label*  labs[5]  = { &preDelayLabel_,  &lowCutLabel_,  &widthLabel_,  &mixLabel_,  &trimLabel_  };
        for (int i = 0; i < 5; ++i)
        {
            labs[i]->setBounds(startX + i * stepX, ky - 18, kw, 15);
            knobs[i]->setBounds(startX + i * stepX, ky, kw, kh);
        }
    }
}

void TeppanyakiAudioProcessorEditor::drawSubplateCard(juce::Graphics& g,
                                                      juce::Rectangle<int> bounds,
                                                      const juce::String& title,
                                                      juce::Colour accent) const
{
    const auto r = bounds.toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(r.translated(1.5f, 2.5f), 6.0f);

    juce::ColourGradient cardGrad(Palette::kCardBg, r.getX(), r.getY(),
                                  Palette::kCardBgBottom, r.getX(), r.getBottom(), false);
    g.setGradientFill(cardGrad);
    g.fillRoundedRectangle(r, 6.0f);

    // Top riveted title banner
    const auto hdr = juce::Rectangle<float>(r.getX(), r.getY(), r.getWidth(), 26.0f);
    g.setColour(Palette::kCardHeader);
    g.fillRoundedRectangle(hdr, 6.0f);
    g.fillRect(r.getX(), r.getY() + 18.0f, r.getWidth(), 8.0f);

    g.setColour(accent);
    g.fillRoundedRectangle(r.getX() + 18.0f, r.getY() + 7.0f, 3.5f, 12.0f, 1.5f);

    g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
    g.setColour(Palette::kTextPrimary);
    g.drawText(title, juce::Rectangle<float>(r.getX() + 27.0f, r.getY(), r.getWidth() - 48.0f, 26.0f).toNearestInt(),
               juce::Justification::centredLeft, false);

    g.setColour(Palette::kBezelBrass.withAlpha(0.62f));
    g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.15f);
    g.drawHorizontalLine(static_cast<int>(r.getY() + 26.0f), r.getX() + 1.0f, r.getRight() - 1.0f);

    // 4 Symmetrical Slotted Corner Mounting Screws
    drawHardwareScrew(g, r.getX() + 9.5f,      r.getY() + 13.0f, 3.2f, -0.30f);
    drawHardwareScrew(g, r.getRight() - 10.0f, r.getY() + 13.0f, 3.2f, 0.35f);
    drawHardwareScrew(g, r.getX() + 9.5f,      r.getBottom() - 9.0f, 3.2f, 1.10f);
    drawHardwareScrew(g, r.getRight() - 10.0f, r.getBottom() - 9.0f, 3.2f, -0.55f);
}

void TeppanyakiAudioProcessorEditor::drawAnalogStrainMeter(juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    const auto r = bounds.toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.58f));
    g.fillRoundedRectangle(r.translated(1.5f, 3.0f), 8.0f);

    if (strainMeterImg_.isValid())
    {
        juce::Graphics::ScopedSaveState clipBezel(g);
        juce::Path bezelPath;
        bezelPath.addRoundedRectangle(r, 7.0f);
        g.reduceClipRegion(bezelPath);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(strainMeterImg_, r, juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.setColour(juce::Colour(0xff181c1a));
        g.fillRoundedRectangle(r, 7.0f);
    }

    g.setColour(juce::Colour(0xff0b0d0c));
    g.drawRoundedRectangle(r, 7.0f, 1.4f);

    // Clip needle & dynamic tungsten/ember glow strictly inside the beveled meter glass window
    const auto glass = juce::Rectangle<float>(r.getX() + r.getWidth() * 0.112f,
                                              r.getY() + r.getHeight() * 0.178f,
                                              r.getWidth() * 0.776f,
                                              r.getHeight() * 0.640f);
    {
        juce::Graphics::ScopedSaveState clipGlass(g);
        juce::Path glassPath;
        glassPath.addRoundedRectangle(glass, 5.0f);
        g.reduceClipRegion(glassPath);

        // Dynamic incandescent corner lamp boost + red-zone sizzle glow as strain climbs
        const float sizzleGlow = juce::jlimit(0.0f, 1.0f, smoothNeedlePct_ / 75.0f);
        if (sizzleGlow > 0.02f)
        {
            const juce::Colour glowCol = Palette::kTungstenGold.interpolatedWith(Palette::kTeppanHot, sizzleGlow);
            for (float lx : { glass.getX() + 18.0f, glass.getRight() - 18.0f })
            {
                const float ly = glass.getY() + 12.0f;
                juce::ColourGradient lamp(glowCol.withAlpha(0.32f * sizzleGlow), lx, ly,
                                          glowCol.withAlpha(0.0f), lx + 65.0f, ly + 65.0f, true);
                g.setGradientFill(lamp);
                g.fillEllipse(lx - 65.0f, ly - 65.0f, 130.0f, 130.0f);
            }
        }

        // Exact sub-pixel calibrated arc pivot (verified against printed 0..100% dial ticks!)
        const float pct = juce::jlimit(0.0f, 100.0f, smoothNeedlePct_);
        const float deg = (pct <= 20.0f)
                        ? (-35.4f + (pct / 20.0f) * 17.4f)
                        : (-18.0f + ((pct - 20.0f) / 80.0f) * 53.3f);
        const float rad = juce::degreesToRadians(deg - 90.0f);

        const float pivX  = r.getX() + r.getWidth() * 0.4984f;
        const float pivY  = r.getY() + r.getHeight() * 1.3500f;
        const float rTip  = r.getHeight() * 0.945f;
        const float rBase = r.getHeight() * 0.500f;

        const float x0 = pivX + std::cos(rad) * rBase;
        const float y0 = pivY + std::sin(rad) * rBase;
        const float x1 = pivX + std::cos(rad) * rTip;
        const float y1 = pivY + std::sin(rad) * rTip;

        // Soft cast shadow on cream parchment dial face
        g.setColour(juce::Colours::black.withAlpha(0.26f));
        g.drawLine(x0 + 2.0f, y0 + 2.4f, x1 + 2.0f, y1 + 2.4f, 2.2f);

        // Tapered black/crimson anodized aluminum meter pointer needle
        g.setColour(pct >= 60.0f ? juce::Colour(0xffb81d13) : juce::Colour(0xff1b1917));
        g.drawLine(x0, y0, x1, y1, 1.95f);

        // Subtle red spade tip
        const float xSpade = pivX + std::cos(rad) * (rTip - 11.0f);
        const float ySpade = pivY + std::sin(rad) * (rTip - 11.0f);
        g.setColour(juce::Colour(0xffc9281a));
        g.drawLine(xSpade, ySpade, x1, y1, 2.35f);
    }

    // Recessed Pitch-Shimmer Readout Pill at Bottom-Right of Meter Bezel
    const auto centsPill = juce::Rectangle<float>(glass.getRight() - 84.0f, glass.getBottom() - 17.0f, 80.0f, 15.0f);
    g.setColour(Palette::kSmokedGlass);
    g.fillRoundedRectangle(centsPill, 3.0f);
    g.setColour(Palette::kBezelBrass.withAlpha(0.70f));
    g.drawRoundedRectangle(centsPill, 3.0f, 0.9f);
    g.setFont(juce::FontOptions(9.4f, juce::Font::bold));
    g.setColour(Palette::kTungstenGold);
    g.drawText("+" + juce::String(latestSnap_.shimmerCents, 1) + " ct",
               centsPill.toNearestInt(), juce::Justification::centred, false);
}

void TeppanyakiAudioProcessorEditor::drawDamperMotorWindow(juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    const auto r = bounds.toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillRoundedRectangle(r.translated(1.5f, 2.5f), 7.0f);

    if (damperMotorImg_.isValid())
    {
        juce::Graphics::ScopedSaveState clipWin(g);
        juce::Path winPath;
        winPath.addRoundedRectangle(r, 6.5f);
        g.reduceClipRegion(winPath);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(damperMotorImg_, r, juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.setColour(juce::Colour(0xff141816));
        g.fillRoundedRectangle(r, 6.5f);
    }

    g.setColour(juce::Colour(0xff0b0d0c));
    g.drawRoundedRectangle(r, 6.5f, 1.3f);

    // 1. Dynamic Glowing Brass Caliper Marker Sliding Along the Lead-Screw Track (0..30.4 mm)
    const float gapNorm = juce::jlimit(0.0f, 1.0f, smoothGapMm_ / 30.4f);
    const float trackX0 = r.getX() + r.getWidth() * 0.425f;
    const float trackX1 = r.getX() + r.getWidth() * 0.735f;
    const float carrX   = trackX0 + gapNorm * (trackX1 - trackX0);
    const float carrY   = r.getY() + r.getHeight() * 0.49f;

    const bool clamped = (smoothGapMm_ <= 0.15f);
    const juce::Colour markerCol = clamped ? Palette::kTeppanHot : Palette::kDamperSage;

    g.setColour(markerCol.withAlpha(0.30f));
    g.fillRoundedRectangle(carrX - 5.0f, carrY - 15.0f, 10.0f, 30.0f, 2.5f);
    g.setColour(markerCol);
    g.drawLine(carrX, carrY - 14.0f, carrX, carrY + 14.0f, 2.0f);

    // 2. Dynamic Faceted Red-Amber Jewel Pilot Lamp Glow on Right (Zero Hard Edge Clipping)
    {
        juce::Graphics::ScopedSaveState clipLamp(g);
        g.reduceClipRegion(bounds.reduced(2));
        const float lampX = r.getX() + r.getWidth() * 0.846f;
        const float lampY = r.getY() + r.getHeight() * 0.500f;
        const float lampR = 32.0f;
        const float lampAlpha = clamped ? 0.76f : juce::jlimit(0.14f, 0.62f, 0.18f + smoothNeedlePct_ * 0.006f);
        const juce::Colour lampCol = clamped ? juce::Colour(0xffff2e17) : juce::Colour(0xffff8a2b);

        juce::ColourGradient jewelGlow(lampCol.withAlpha(lampAlpha), lampX, lampY,
                                       lampCol.withAlpha(0.0f), lampX + lampR, lampY, true);
        jewelGlow.addColour(0.38, lampCol.withAlpha(lampAlpha * 0.42f));
        g.setGradientFill(jewelGlow);
        g.fillEllipse(lampX - lampR, lampY - lampR, lampR * 2.0f, lampR * 2.0f);
    }

    // 3. Recessed Smoked-Glass Millimeter Telemetry Strip at Bottom of Window
    const auto strip = juce::Rectangle<float>(r.getX() + 34.0f, r.getBottom() - 20.0f, r.getWidth() - 68.0f, 15.0f);
    g.setColour(Palette::kSmokedGlass);
    g.fillRoundedRectangle(strip, 3.0f);
    g.setColour(Palette::kBezelBrass.withAlpha(0.55f));
    g.drawRoundedRectangle(strip, 3.0f, 0.85f);

    g.setFont(juce::FontOptions(9.4f, juce::Font::bold));
    g.setColour(markerCol);
    const juce::String gapTxt = clamped ? "DAMPER GAP: 0.0 mm [FELT CLAMPED]"
                                        : ("MOTORIZED PAD GAP: " + juce::String(smoothGapMm_, 1) + " mm");
    g.drawText(gapTxt, strip.toNearestInt(), juce::Justification::centred, false);
}

void TeppanyakiAudioProcessorEditor::drawTopologyStrip(juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    const auto r = bounds.toFloat();
    g.setColour(Palette::kCardBg);
    g.fillRoundedRectangle(r, 5.0f);
    g.setColour(Palette::kBezelBrass.withAlpha(0.55f));
    g.drawRoundedRectangle(r.reduced(0.5f), 5.0f, 1.0f);

    // Smart L1 Auto-Sleep Eco Status LED on Bottom-Right
    const float ledCx = r.getRight() - 13.0f;
    const float ledCy = r.getBottom() - 12.5f;
    const bool asleep = latestSnap_.isSleeping;
    const juce::Colour ledCol = asleep ? Palette::kDamperSage : Palette::kTeppanEmber;

    g.setColour(ledCol.withAlpha(0.28f));
    g.fillEllipse(ledCx - 5.5f, ledCy - 5.5f, 11.0f, 11.0f);
    g.setColour(ledCol);
    g.fillEllipse(ledCx - 3.0f, ledCy - 3.0f, 6.0f, 6.0f);
}

void TeppanyakiAudioProcessorEditor::paint(juce::Graphics& g)
{
    // 1. Photorealistic 1:1 Charred Cedar, Tarnished Brass & 1960s Hammered EMT Steel Chassis
    if (chassisImg_.isValid())
    {
        g.drawImageAt(chassisImg_, 0, 0);
    }
    else
    {
        g.fillAll(Palette::kChassisEnamel);
    }

    // 2. Top Master Broadcast Console Bar
    const auto hdr = headerBounds_.toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.48f));
    g.fillRoundedRectangle(hdr.translated(0.0f, 2.0f), 6.0f);

    juce::ColourGradient hdrGrad(Palette::kCardHeader, hdr.getX(), hdr.getY(),
                                 Palette::kCardBgBottom, hdr.getX(), hdr.getBottom(), false);
    g.setGradientFill(hdrGrad);
    g.fillRoundedRectangle(hdr, 6.0f);
    g.setColour(Palette::kBezelBrass);
    g.drawRoundedRectangle(hdr.reduced(0.5f), 6.0f, 1.25f);

    // Engraved Brand Nameplate: TEPPANYAKI v0.0.2
    g.setColour(Palette::kTeppanEmber);
    g.fillRoundedRectangle(hdr.getX() + 10.0f, hdr.getY() + 10.0f, 4.0f, 30.0f, 2.0f);

    g.setFont(juce::FontOptions(18.5f, juce::Font::bold));
    g.setColour(Palette::kTextPrimary);
    g.drawText("TEPPANYAKI", headerBounds_.getX() + 20, headerBounds_.getY() + 6, 126, 22, juce::Justification::centredLeft);

    const juce::Rectangle<float> verPill(hdr.getX() + 143.0f, hdr.getY() + 9.0f, 40.0f, 15.0f);
    g.setColour(Palette::kTeppanEmber.withAlpha(0.22f));
    g.fillRoundedRectangle(verPill, 3.0f);
    g.setColour(Palette::kTeppanEmber.withAlpha(0.80f));
    g.drawRoundedRectangle(verPill, 3.0f, 0.9f);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.setColour(Palette::kTungstenGold);
    g.drawText("v0.0.2", verPill.toNearestInt(), juce::Justification::centred, false);

    g.setFont(juce::FontOptions(8.6f, juce::Font::bold));
    g.setColour(Palette::kBezelBrassHi);
    g.drawText("KIRCHHOFF-LOVE & VON KARMAN PLATE", headerBounds_.getX() + 20, headerBounds_.getY() + 27, 172, 14, juce::Justification::centredLeft);

    // Stereo Input / Output Smoked-Glass LED Bar Meters
    {
        const auto mb = meterBounds_.toFloat();
        g.setColour(Palette::kSmokedGlass);
        g.fillRoundedRectangle(mb, 4.0f);
        g.setColour(Palette::kBezelBrass.withAlpha(0.65f));
        g.drawRoundedRectangle(mb, 4.0f, 1.0f);

        auto drawBar = [&](float yOff, const char* tag, float dbL, float dbR)
        {
            g.setFont(juce::FontOptions(8.2f, juce::Font::bold));
            g.setColour(Palette::kTextSecondary);
            g.drawText(tag, static_cast<int>(mb.getX() + 4.0f), static_cast<int>(mb.getY() + yOff - 1.0f), 22, 12, juce::Justification::centredLeft);

            const float bx = mb.getX() + 26.0f;
            const float bw = std::max(10.0f, mb.getWidth() - 31.0f);
            const float normL = juce::jlimit(0.0f, 1.0f, (dbL + 54.0f) / 54.0f);
            const float normR = juce::jlimit(0.0f, 1.0f, (dbR + 54.0f) / 54.0f);

            g.setColour(juce::Colour(0xff1b211e));
            g.fillRect(bx, mb.getY() + yOff + 1.0f, bw, 4.0f);
            g.fillRect(bx, mb.getY() + yOff + 6.0f, bw, 4.0f);

            g.setColour(dbL > -0.5f ? Palette::kTeppanHot : Palette::kDamperSage);
            g.fillRect(bx, mb.getY() + yOff + 1.0f, bw * normL, 4.0f);
            g.setColour(dbR > -0.5f ? Palette::kTeppanHot : Palette::kSteelCyan);
            g.fillRect(bx, mb.getY() + yOff + 6.0f, bw * normR, 4.0f);
        };

        drawBar(4.0f,  "IN",  audioProcessor_.getInputLevelDbL(),  audioProcessor_.getInputLevelDbR());
        drawBar(17.0f, "OUT", audioProcessor_.getOutputLevelDbL(), audioProcessor_.getOutputLevelDbR());
    }

    // 3. Recessed Smoked-Glass Two-Line Signal Manual Hardware Inspector Strip
    {
        const auto ins = inspectorBounds_.toFloat();
        g.setColour(juce::Colours::black.withAlpha(0.42f));
        g.fillRoundedRectangle(ins.translated(0.0f, 2.0f), 5.5f);

        g.setColour(Palette::kSmokedGlass);
        g.fillRoundedRectangle(ins, 5.5f);
        g.setColour(Palette::kBezelBrass.withAlpha(0.75f));
        g.drawRoundedRectangle(ins, 5.5f, 1.15f);

        const juce::Rectangle<float> catPill(ins.getX() + 9.0f, ins.getY() + 6.0f, 108.0f, 17.0f);
        g.setColour(infoAccent_.withAlpha(0.20f));
        g.fillRoundedRectangle(catPill, 3.5f);
        g.setColour(infoAccent_.withAlpha(0.85f));
        g.drawRoundedRectangle(catPill, 3.5f, 1.0f);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.setColour(infoAccent_);
        g.drawText(infoCategory_, catPill.toNearestInt(), juce::Justification::centred, false);

        g.setFont(juce::FontOptions(11.4f, juce::Font::bold));
        g.setColour(Palette::kTextPrimary);
        g.drawText(infoTitle_,
                   juce::Rectangle<float>(catPill.getRight() + 10.0f, ins.getY() + 5.0f,
                                          ins.getWidth() - 245.0f, 18.0f).toNearestInt(),
                   juce::Justification::centredLeft, false);

        if (infoValueBadge_.isNotEmpty())
        {
            const juce::Rectangle<float> valPill(ins.getRight() - 122.0f, ins.getY() + 6.0f, 113.0f, 17.0f);
            g.setColour(juce::Colour(0xff1e2522));
            g.fillRoundedRectangle(valPill, 3.5f);
            g.setColour(infoAccent_.withAlpha(0.55f));
            g.drawRoundedRectangle(valPill, 3.5f, 0.9f);
            g.setColour(infoAccent_);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(infoValueBadge_, valPill.toNearestInt(), juce::Justification::centred, false);
        }

        g.setFont(juce::FontOptions(10.4f));
        g.setColour(Palette::kTextSecondary);
        g.drawText(infoDetail_,
                   juce::Rectangle<float>(ins.getX() + 11.0f, ins.getY() + 25.0f,
                                          ins.getWidth() - 22.0f, 18.0f).toNearestInt(),
                   juce::Justification::centredLeft, false);
    }

    // 4. Right Hardware Telemetry Tower (Analog Strain Meter + Motor Window + Topology Strip)
    drawAnalogStrainMeter(g, strainMeterBounds_);
    drawDamperMotorWindow(g, motorWindowBounds_);
    drawTopologyStrip(g, topologyStripBounds_);

    // 5. Bottom 3 Riveted Brushed-Anodized Sub-Plates
    drawSubplateCard(g, card1Bounds_, "1. PLATE METALLURGY & GEOMETRY", Palette::kSteelCyan);
    drawSubplateCard(g, card2Bounds_, "2. POROUS DAMPER & TEPPAN SIZZLE", Palette::kTeppanEmber);
    drawSubplateCard(g, card3Bounds_, "3. STUDIO PRE-DELAY & OUTPUT", Palette::kTungstenGold);
}

void TeppanyakiAudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    if (showGuideOverlay_)
        drawSignalGuideOverlay(g, getLocalBounds().toFloat().reduced(80.0f, 36.0f));
}

void TeppanyakiAudioProcessorEditor::mouseDown(const juce::MouseEvent&)
{
    if (showGuideOverlay_)
    {
        showGuideOverlay_ = false;
        guideBtn_.setToggleState(false, juce::dontSendNotification);
        repaint();
    }
}

void TeppanyakiAudioProcessorEditor::drawSignalGuideOverlay(juce::Graphics& g, juce::Rectangle<float> box) const
{
    g.setColour(juce::Colours::black.withAlpha(0.78f));
    g.fillAll();

    g.setColour(juce::Colour(0xff191f1c));
    g.fillRoundedRectangle(box, 8.0f);
    g.setColour(Palette::kBezelBrassHi);
    g.drawRoundedRectangle(box, 8.0f, 1.8f);

    g.setFont(juce::FontOptions(15.5f, juce::Font::bold));
    g.setColour(Palette::kTextPrimary);
    g.drawText("TEPPANYAKI v0.0.2 -- PHYSICAL PLATE ARCHITECTURE & STUDIO RECIPES",
               juce::Rectangle<float>(box.getX() + 24.0f, box.getY() + 16.0f, box.getWidth() - 280.0f, 24.0f).toNearestInt(),
               juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.setColour(Palette::kBezelBrassHi);
    g.drawText("[CLICK ANYWHERE OR ? GUIDE TO CLOSE]",
               juce::Rectangle<float>(box.getRight() - 260.0f, box.getY() + 16.0f, 236.0f, 24.0f).toNearestInt(),
               juce::Justification::centredRight);

    g.setColour(Palette::kBezelBrass.withAlpha(0.55f));
    g.drawHorizontalLine(static_cast<int>(box.getY() + 48.0f), box.getX() + 20.0f, box.getRight() - 20.0f);

    const float flowY = box.getY() + 68.0f;
    static constexpr std::array<const char*, 5> kStages = {{
        "1. PRE-DELAY &\nTPT MUD-CUT HPF",
        "2. VOICE-COIL\nDRIVER(S) XY",
        "3. L1 2D KIRCHHOFF\n+ VON KARMAN PDE",
        "4. 2D WHIP TAPS &\n8x8 DISPERSIVE FDN",
        "5. M/S WIDTH &\n0.0 dB UNITY MIX"
    }};
    const std::array<juce::Colour, 5> kCols = {{
        Palette::kTungstenGold, Palette::kTeppanEmber, Palette::kSteelCyan, Palette::kDamperSage, Palette::kTungstenGold
    }};

    const float sw = (box.getWidth() - 88.0f) / 5.0f;
    for (size_t i = 0; i < 5; ++i)
    {
        const float sx = box.getX() + 24.0f + static_cast<float>(i) * (sw + 10.0f);
        const juce::Rectangle<float> sr(sx, flowY, sw, 56.0f);
        g.setColour(kCols[i].withAlpha(0.16f));
        g.fillRoundedRectangle(sr, 5.0f);
        g.setColour(kCols[i]);
        g.drawRoundedRectangle(sr, 5.0f, 1.3f);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.setColour(Palette::kTextPrimary);
        g.drawFittedText(kStages[i], sr.toNearestInt().reduced(6), juce::Justification::centred, 2);
    }

    const int leftX  = static_cast<int>(box.getX() + 26.0f);
    const int rightX = static_cast<int>(box.getCentreX() + 14.0f);
    const int colW   = static_cast<int>(box.getWidth() * 0.5f - 40.0f);
    int ty = static_cast<int>(flowY + 82.0f);

    auto drawBlock = [&](int cx, int cy, const char* head, juce::Colour col, const char* body)
    {
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.setColour(col);
        g.drawText(head, cx, cy, colW, 18, juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(10.8f));
        g.setColour(Palette::kTextSecondary);
        g.drawFittedText(body, cx, cy + 20, colW, 68, juce::Justification::topLeft, 4);
    };

    drawBlock(leftX, ty, "KIRCHHOFF-LOVE BENDING DISPERSION", Palette::kSteelCyan,
              "Unlike rooms where all frequencies travel at 343 m/s, bending waves on a thin metal sheet obey omega ~ kappa * k^2: treble waves travel far faster than bass waves, creating the iconic liquid laser-whip attack of an EMT 140.");
    drawBlock(rightX, ty, "VON KARMAN TEPPAN IRON SIZZLE", Palette::kTeppanEmber,
              "Pushing VK SIZZLE engages Berger global tension + cubic near-driver stretching & v^3 cross-band sizzle. Watch the illuminated Strain Meter needle kick into the red zone as slammed hits bend pitch (+ct) and splash harmonics.");

    ty += 104;
    drawBlock(leftX, ty, "MULTI-ALLOY METALLURGY GUIDE", Palette::kTungstenGold,
              "STEEL 140 (2.0x1.0m, 0.5mm): Classic Abbey Road vocal & snare plate.\nGOLD 240 (0.45x0.38m, 0.08mm): Dense, creamy 24k foil without ring.\nTITANIUM: Fast modern glassy snap. | BRONZE: Warm smoky cymbal bloom.");
    drawBlock(rightX, ty, "L1-RESIDENT TIERS & DAMPER BRAKE", Palette::kDamperSage,
              "Eco (12k L1, ~1.4% CPU) & Studio (16k L1, ~3.3% CPU) run 30-74 instances per core with Smart Tail Auto-Sleep (0.008% idle). Hit [DAMPER BRAKE] to drive the worm-gear pad flush against the sheet for rhythmic reverb chokes!");
}
