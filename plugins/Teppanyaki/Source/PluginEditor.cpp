#include "PluginEditor.h"
#include "BinaryData.h"

using namespace TeppanyakiUI;

namespace
{
    static constexpr std::array<float, 6> kZoomPresets = {{ 0.80f, 0.90f, 1.00f, 1.15f, 1.25f, 1.40f }};
    static constexpr std::array<const char*, 6> kZoomLabels = {{ "80%", "90%", "100%", "115%", "125%", "140%" }};
}

TeppanyakiAudioProcessorEditor::TeppanyakiAudioProcessorEditor(TeppanyakiAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      canvas_(*this),
      plateView_(p.getAPVTS())
{
    setLookAndFeel(&lookAndFeel_);
    addAndMakeVisible(canvas_);
    canvas_.setBounds(0, 0, kBaseWidth, kBaseHeight);

    // Load Retina Nano Banana Hardware Assets
    chassisImg_     = juce::ImageCache::getFromMemory(BinaryData::teppanyaki_chassis_jpg,  BinaryData::teppanyaki_chassis_jpgSize);
    strainMeterImg_ = juce::ImageCache::getFromMemory(BinaryData::strain_meter_bezel_jpg,  BinaryData::strain_meter_bezel_jpgSize);
    damperMotorImg_ = juce::ImageCache::getFromMemory(BinaryData::damper_motor_window_jpg, BinaryData::damper_motor_window_jpgSize);

    // --- Interactive 2D Plate View ---
    canvas_.addAndMakeVisible(plateView_);
    plateView_.onHoverInfo = [this](const juce::String& title, const juce::String& badge, const juce::String& detail)
    {
        infoCategory_   = "2D TRANSDUCERS";
        infoAccent_     = Palette::kSteelCyan;
        infoTitle_      = title;
        infoValueBadge_ = badge;
        infoDetail_     = detail;
        canvas_.repaint(inspectorBounds_);
    };
    registerHelp(plateView_, "2D PLATE ARENA", Palette::kSteelCyan,
                 "3D LIQUID-METAL KIRCHHOFF-LOVE & VON KARMAN SHEET",
                 "Hover or drag [DRIVER] / [DRV L] / [DRV R] or [L] / [R] piezo contact mics to inspect live dispersive bending-wave ray paths (ms)!");

    // --- 4-Zone Top Broadcast Console Bar: Category Filter, Wide Preset Browser, Mix Lock, A/B, Zoom & Guide ---
    catBox_.getProperties().set("isCompact", true);
    catBox_.addItemList({ "ALL (24)", "EMT 140", "GOLD 240", "SIZZLE", "TIGHT", "EXOTIC" }, 1);
    catBox_.setSelectedId(1, juce::dontSendNotification);
    catBox_.onChange = [this]()
    {
        const int idx = juce::jlimit(0, 5, catBox_.getSelectedId() - 1);
        if (idx != activeCategoryIdx_)
            rebuildPresetMenu(idx, true);
    };
    canvas_.addAndMakeVisible(catBox_);
    registerHelp(catBox_, "PRESETS", Palette::kSteelCyan, "PRESET ROLE & ALLOY FILTER",
                 "Filters the 24 unity-trim factory presets by studio role (ALL, Classic EMT 140, Gold Foil 240, Von Karman Sizzle, Tight Drum, Exotic/20s).");

    prevPresetBtn_.onClick = [this]() { stepPreset(-1); };
    nextPresetBtn_.onClick = [this]() { stepPreset(+1); };
    canvas_.addAndMakeVisible(prevPresetBtn_);
    canvas_.addAndMakeVisible(nextPresetBtn_);
    registerHelp(prevPresetBtn_, "PRESETS", Palette::kTungstenGold, "PREVIOUS FACTORY PRESET",
                 "Steps backward through the active preset category.");
    registerHelp(nextPresetBtn_, "PRESETS", Palette::kTungstenGold, "NEXT FACTORY PRESET",
                 "Steps forward through the active preset category.");

    presetBox_.onChange = [this]()
    {
        const int selId = presetBox_.getSelectedId();
        if (selId > 0)
            audioProcessor_.setCurrentProgram(selId - 1);
    };
    canvas_.addAndMakeVisible(presetBox_);
    rebuildPresetMenu(0, false);
    registerHelp(presetBox_, "PRESETS", Palette::kTungstenGold, "FACTORY PRESET BROWSER (24 UNITY-TRIM PRESETS)",
                 "24 calibrated multi-alloy plate presets grouped by studio role. Every factory preset rests at 0.0 dB master trim.");

    mixLockBtn_.setClickingTogglesState(true);
    mixLockBtn_.getProperties().set("isMini", true);
    mixLockBtn_.getProperties().set("isLock", true);
    mixLockBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    mixLockBtn_.onClick = [this]()
    {
        audioProcessor_.setMixLocked(mixLockBtn_.getToggleState());
    };
    canvas_.addAndMakeVisible(mixLockBtn_);
    registerHelp(mixLockBtn_, "MIX LOCK", Palette::kTungstenGold, "LOCK DRY/WET MIX & DUCK ACROSS PRESETS",
                 "Preserves 100% Wet on an Aux Send bus (or keeps your custom vocal insert Mix & Duck) while browsing all 24 factory presets.");

    slotABtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    slotBBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    copyABBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    bypassBtn_.setClickingTogglesState(true);
    bypassBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTeppanHot);

    slotABtn_.onClick  = [this]() { audioProcessor_.selectSlotAB(0); syncModeButtons(); };
    slotBBtn_.onClick  = [this]() { audioProcessor_.selectSlotAB(1); syncModeButtons(); };
    copyABBtn_.onClick = [this]() { audioProcessor_.copyActiveSlotToOther(); };
    bypassBtn_.onClick = [this]() { audioProcessor_.setSoftBypass(bypassBtn_.getToggleState()); };

    canvas_.addAndMakeVisible(slotABtn_);
    canvas_.addAndMakeVisible(slotBBtn_);
    canvas_.addAndMakeVisible(copyABBtn_);
    canvas_.addAndMakeVisible(bypassBtn_);

    registerHelp(slotABtn_,  "COMPARE", Palette::kTungstenGold, "STATE SLOT A", "Switches smoothly to comparison snapshot A.");
    registerHelp(slotBBtn_,  "COMPARE", Palette::kTungstenGold, "STATE SLOT B", "Switches smoothly to comparison snapshot B.");
    registerHelp(copyABBtn_, "COMPARE", Palette::kTungstenGold, "COPY A <-> B", "Copies the active plate setup into the inactive comparison slot.");
    registerHelp(bypassBtn_, "COMPARE", Palette::kTeppanHot,    "CLICK-FREE SOFT BYPASS", "Smoothly crossfades to dry signal with zero latency jump.");

    zoomBox_.getProperties().set("isCompact", true);
    for (int i = 0; i < static_cast<int>(kZoomLabels.size()); ++i)
        zoomBox_.addItem(kZoomLabels[static_cast<size_t>(i)], i + 1);
    zoomBox_.onChange = [this]()
    {
        if (suppressZoomHandler_)
            return;
        const int idx = zoomBox_.getSelectedId() - 1;
        if (idx >= 0 && idx < static_cast<int>(kZoomPresets.size()))
            applyZoomScale(kZoomPresets[static_cast<size_t>(idx)]);
    };
    canvas_.addAndMakeVisible(zoomBox_);
    registerHelp(zoomBox_, "UI SCALE", Palette::kBezelBrassHi, "ASPECT-LOCKED HARDWARE CONSOLE ZOOM (80% - 140%)",
                 "Scales the 1120x700 Retina hardware console cleanly for laptop screens or 4K/5K Studio Displays, or drag the bottom-right corner.");

    guideBtn_.setClickingTogglesState(true);
    guideBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    guideBtn_.onClick = [this]()
    {
        showGuideOverlay_ = guideBtn_.getToggleState();
        canvas_.repaint();
    };
    canvas_.addAndMakeVisible(guideBtn_);
    registerHelp(guideBtn_, "MANUAL", Palette::kTungstenGold, "INTERACTIVE SIGNAL & PHYSICS GUIDE (v0.0.4)",
                 "Opens the v0.0.4 visual signal-flow schematic, Maxwell-Debye RT60 physics, V54/162 preamp guide, and mixing shortcuts.");

    // --- Right Hardware Tower: [MECH | CURVE] Mode Pills, Damper Brake, Cryo Freeze, Stereo Driver & Tier ---
    mechViewBtn_.getProperties().set("isMini", true);
    curveViewBtn_.getProperties().set("isMini", true);
    mechViewBtn_.setColour(juce::TextButton::buttonOnColourId,  Palette::kTungstenGold);
    curveViewBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kDamperSage);

    mechViewBtn_.onClick = [this]()
    {
        curveViewPinned_ = false;
        curvePeekFrames_ = 0;
        syncModeButtons();
        canvas_.repaint(motorWindowBounds_);
    };
    curveViewBtn_.onClick = [this]()
    {
        curveViewPinned_ = !curveViewPinned_;
        if (!curveViewPinned_)
            curvePeekFrames_ = 0;
        syncModeButtons();
        canvas_.repaint(motorWindowBounds_);
    };
    canvas_.addAndMakeVisible(mechViewBtn_);
    canvas_.addAndMakeVisible(curveViewBtn_);
    registerHelp(mechViewBtn_, "INSPECTION", Palette::kTungstenGold, "EMT WORM-GEAR DAMPER CARRIAGE VIEW",
                 "Displays the mechanical lead-screw felt damper caliper (0.0 - 38.0 mm) and jewel pilot lamp; auto-peeks CURVE when turning Decay/Tone.");
    registerHelp(curveViewBtn_, "ANALYZER", Palette::kDamperSage, "PIN CALIBRATED DUAL-TRACE RT60(f) & TONE EQ SCREEN",
                 "Pins the 20 Hz - 20 kHz analytical RT60(f) decay curve (green, seconds) and Abbey/EMT Tone + Preamp EQ curve (gold, dB).");

    damperBrakeBtn_.setClickingTogglesState(true);
    damperBrakeBtn_.getProperties().set("isBrake", true);
    canvas_.addAndMakeVisible(damperBrakeBtn_);
    damperBrakeAttach_ = std::make_unique<ButtonAttachment>(audioProcessor_.getAPVTS(), "damperBrake", damperBrakeBtn_);
    registerHelp(damperBrakeBtn_, "DAMPER BRAKE", Palette::kTeppanHot,
                 "MECHANICAL FELT DAMPER CLAMP (PLATE CHOKE)",
                 "Drives the worm-gear carriage to 0.0 mm, clamping porous felt flush onto the sheet to choke even a 20s tail in ~100 ms.");

    freezeBtn_.setClickingTogglesState(true);
    freezeBtn_.getProperties().set("isFreeze", true);
    canvas_.addAndMakeVisible(freezeBtn_);
    freezeAttach_ = std::make_unique<ButtonAttachment>(audioProcessor_.getAPVTS(), "freeze", freezeBtn_);
    registerHelp(freezeBtn_, "CRYO FREEZE", Palette::kCryoIce,
                 "CRYOGENIC ZERO-LOSS WAVEFIELD SUSTAIN HOLD",
                 "Gates new driver input and suspends the live 2D bending wavefield + 8x8 FDN in lossless symplectic motion. Drag L/R pickups across the frozen sheet!");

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
    canvas_.addAndMakeVisible(monoDrvBtn_);
    canvas_.addAndMakeVisible(dualDrvBtn_);
    registerHelp(monoDrvBtn_, "DRIVER TOPOLOGY", Palette::kTeppanEmber, "CLASSIC SINGLE MOVING-COIL DRIVER",
                 "Authentically sums L+R into one electromagnetic voice coil (classic EMT 140), relying on asymmetric L/R piezo pickups for stereo width.");
    registerHelp(dualDrvBtn_, "DRIVER TOPOLOGY", Palette::kTeppanEmber, "DUAL-DRIVER TRUE STEREO COUPLING",
                 "Excites two draggable mirrored voice coils (DRV L & DRV R) on the same sheet so Left and Right wavefields cross-modulate nonlinearly.");

    qualityBox_.addItemList({ "Eco (12k L1)", "Studio (16k L1)", "Ultra (24k)", "Supreme (48k Full)" }, 1);
    canvas_.addAndMakeVisible(qualityBox_);
    qualityAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "quality", qualityBox_);
    registerHelp(qualityBox_, "FDTD ENGINE", Palette::kSteelCyan, "L1-RESIDENT 2D FDTD GRID RESOLUTION",
                 "Eco (12k L1 ~1.6% CPU), Studio (16k L1 ~4.0% CPU default), Ultra (24k ~16% CPU), or Supreme (48k full 2D PDE for master/bounce).", "quality");

    hqBounceBtn_.setClickingTogglesState(true);
    hqBounceBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kSteelCyan);
    canvas_.addAndMakeVisible(hqBounceBtn_);
    hqBounceAttach_ = std::make_unique<ButtonAttachment>(audioProcessor_.getAPVTS(), "hqBounce", hqBounceBtn_);
    registerHelp(hqBounceBtn_, "FDTD ENGINE", Palette::kSteelCyan, "AUTO SUPREME 48K OFFLINE DAW BOUNCE",
                 "Automatically upgrades to the full-bandwidth 48 kHz 2D FDTD grid whenever your DAW performs an offline audio export/bounce.");

    // --- Card 1: Plate Metallurgy & Geometry ---
    alloyBox_.addItemList({ "Cold-Rolled Steel (140)", "24k Gold Foil (240)", "Titanium (Ti-6Al-4V)", "Phosphor Bronze (C510)" }, 1);
    canvas_.addAndMakeVisible(alloyBox_);
    alloyAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "alloy", alloyBox_);
    registerHelp(alloyBox_, "METALLURGY", Palette::kSteelCyan, "SHEET METAL ALLOY (E, RHO, POISSON)",
                 "Steel 140 = classic Abbey liquid whip | Gold Foil 240 = dense dark 80um leaf | Titanium = fast glassy snap | Bronze = smoky bell warmth.", "alloy");

    setupKnob(sizeSlider_, sizeLabel_, "SIZE", "DIMENSIONS", "sizeScale", Palette::kSteelCyan,
              "METALLURGY", "PLATE DIMENSIONS (LX x LY)",
              "Scales physical sheet length and width (50% - 150%) with warm-seeded wavefield continuity across geometry changes.");
    setupKnob(thicknessSlider_, thicknessLabel_, "THICK", "STIFFNESS", "thicknessScale", Palette::kSteelCyan,
              "METALLURGY", "SHEET THICKNESS (BENDING KAPPA)",
              "Scales sheet thickness (0.50x - 2.00x). Thinner metal bends more easily, increasing high-frequency dispersion chirp and Von Karman sizzle.");
    setupKnob(tensionSlider_, tensionLabel_, "TENSION", "SPRINGS", "tensionScale", Palette::kSteelCyan,
              "METALLURGY", "CORNER SPRING SUSPENSION TENSION",
              "Adjusts perimeter spring tension live in-place (25% - 250%) with zero grid rebuilds for smooth continuous physical pitch/attack tuning.");

    sizeAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "sizeScale",      sizeSlider_);
    thicknessAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "thicknessScale", thicknessSlider_);
    tensionAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "tensionScale",   tensionSlider_);

    // --- Card 2: 3-DoF Reverb Time & Von Karman Sizzle ---
    setupKnob(decaySlider_, decayLabel_, "DECAY", "1KHZ RT60", "decayTime", Palette::kDamperSage,
              "REVERB TIME", "MASTER 1 KHZ REVERB TIME (0.15 - 20.0 S)",
              "Primary motorized porous damper distance setting midrange 1 kHz RT60 from tight 150 ms percussive booth up to 20.0 s ambient horizon.",
              false, true, true);
    setupKnob(bassMultSlider_, bassMultLabel_, "BASS x", "<250 HZ", "bassMult", Palette::kDamperSage,
              "REVERB TIME", "MAXWELL-DEBYE BASS DECAY MULTIPLIER (0.35 - 2.00x)",
              "Scales <250 Hz low-frequency decay relative to DECAY via a C1-continuous viscoelastic PDE field (<1.0x clears mud; >1.0x blooms bass).",
              false, true);
    setupKnob(highDampSlider_, highDampLabel_, "HI DAMP", "FELT PAD", "highDamp", Palette::kDamperSage,
              "REVERB TIME", "POROUS FELT & THERMOELASTIC TREBLE DAMPING (0 - 100%)",
              "Controls high-frequency absorption slope and FDN porous shelf cutoff (2.3 - 11.5 kHz). Higher values yield dark, velvety vintage Motown tails.",
              false, true);
    setupKnob(sizzleSlider_, sizzleLabel_, "SIZZLE", "VK STRAIN", "sizzleDrive", Palette::kTeppanEmber,
              "VON KARMAN", "VON KARMAN NONLINEAR IRON SIZZLE",
              "Drives cubic geometric in-plane stretching! Watch the live crimson strain halo pulse around the dial as transients bend pitch (+cents).",
              false, false, true, 1);
    setupKnob(airSlider_, airLabel_, "DISP AIR", "HF CHIRP", "airShimmer", Palette::kTungstenGold,
              "DISPERSION", "HIGH-FREQUENCY BENDING-WAVE AIR",
              "Controls top-octave dispersive bending-wave whip (omega ~ kappa * k^2), where treble ripples race ahead of bass waves across the metal.");

    decayAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "decayTime",   decaySlider_);
    bassMultAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bassMult",    bassMultSlider_);
    highDampAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "highDamp",    highDampSlider_);
    sizzleAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "sizzleDrive", sizzleSlider_);
    airAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "airShimmer",  airSlider_);

    // --- Card 3: Abbey / EMT Tone Strip, Preamp Electronics & Bloom ---
    for (auto* btn : { &preCleanBtn_, &preV54Btn_, &pre162Btn_ })
    {
        btn->getProperties().set("isMini", true);
        canvas_.addAndMakeVisible(*btn);
    }
    preCleanBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kSteelCyan);
    preV54Btn_.setColour(juce::TextButton::buttonOnColourId,   Palette::kTeppanEmber);
    pre162Btn_.setColour(juce::TextButton::buttonOnColourId,   Palette::kTungstenGold);

    preCleanBtn_.onClick = [this]() { selectPreampModel(0); triggerCurvePeek(); };
    preV54Btn_.onClick   = [this]() { selectPreampModel(1); triggerCurvePeek(); };
    pre162Btn_.onClick   = [this]() { selectPreampModel(2); triggerCurvePeek(); };

    registerHelp(preCleanBtn_, "PREAMP", Palette::kSteelCyan, "CLEAN DIRECT PIEZO BUFFER",
                 "Click-free crossfade to an uncolored audiophile direct impedance buffer from the piezoelectric contact pickups.");
    registerHelp(preV54Btn_, "PREAMP", Palette::kTeppanEmber, "1957 EMT V54 VACUUM TUBE + HAUFE IRON",
                 "Click-free crossfade to EF804S/ECC81 asymmetric triode 2nd-harmonic glow + 78 Hz Haufe iron weight and 14.8 kHz eddy-current silk.");
    registerHelp(pre162Btn_, "PREAMP", Palette::kTungstenGold, "1967 EMT 162 SOLID-STATE CLASS-A FET",
                 "Click-free crossfade to fast symmetric JFET soft-knee transient punch with crisp 2.8 kHz broadcast presence focus.");

    setupKnob(lowCutSlider_, lowCutLabel_, "LOW CUT", "12DB HPF", "lowCutHz", Palette::kTungstenGold,
              "TONE STRIP", "12 DB/OCT TPT INPUT MUD-CUT HPF (20 - 800 HZ)",
              "Per-sample smoothed Abbey Road 2-pole Butterworth HPF before the voice coil. Roll to 160 - 220 Hz to clear vocal/kick boom cleanly.",
              false, true);
    setupKnob(tiltSlider_, tiltLabel_, "TILT", "PIEZO EQ", "toneTiltDb", Palette::kTeppanEmber,
              "TONE STRIP", "PHYSICAL PIEZO CURVATURE & 950 HZ BAXANDALL TILT (-6 .. +6 DB)",
              "Blends physical piezo velocity vs. surface bending-curvature (-nabla^2 v) with a gain-matched 950 Hz spectral tilt (-dB warm, +dB crisp).",
              true, true, true);
    setupKnob(highCutSlider_, highCutLabel_, "HI CUT", "12DB LPF", "highCutHz", Palette::kTungstenGold,
              "TONE STRIP", "12 DB/OCT TPT RETURN HIGH-CUT LPF (1.5 - 20.0 KHZ)",
              "Per-sample smoothed 2-pole Butterworth LPF on the plate return. Tucks sizzling tails cleanly behind bright lead vocals without harshness.",
              false, true);
    setupKnob(bloomSlider_, bloomLabel_, "BLOOM", "ATTACK", "bloom", Palette::kSteelCyan,
              "ENVELOPE", "EARLY LASER-WHIP <-> VELVET ATTACK SWELL (0 - 100%)",
              "0% delivers instant ballistic EMT 140 transient whip; turning up softens sharp pick/snare transients into a creamy, diffused ambient swell.");

    lowCutAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "lowCutHz",   lowCutSlider_);
    tiltAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "toneTiltDb", tiltSlider_);
    highCutAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "highCutHz",  highCutSlider_);
    bloomAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bloom",      bloomSlider_);

    // --- Card 4: Tempo Pre-Delay, Sidechain Ducker & Output ---
    syncBtn_.setClickingTogglesState(true);
    syncBtn_.getProperties().set("isMini", true);
    syncBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTungstenGold);
    canvas_.addAndMakeVisible(syncBtn_);
    syncAttach_ = std::make_unique<ButtonAttachment>(audioProcessor_.getAPVTS(), "preDelaySync", syncBtn_);
    registerHelp(syncBtn_, "PRE-DELAY", Palette::kTungstenGold, "DAW HOST BPM TEMPO SYNC",
                 "Locks Pre-Delay to DAW song tempo across 10 musical note subdivisions (1/64 through 1/4) with zero-Doppler dual-tap crossfading.");

    setupKnob(preDelaySlider_, preDelayLabel_, "PRE-DLY", "GAP TIME", "preDelayMs", Palette::kTungstenGold,
              "DYNAMICS", "DUAL-TAP CROSSFADING PRE-DELAY (0 - 500 MS)",
              "Separates dry vocal or drum attack from the onset of plate reflections with zero Doppler pitch swoop when jumping across large times.");

    preDelayDivSlider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    preDelayDivSlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 18);
    preDelayDivSlider_.setVelocityModeParameters(1.0, 1, 0.08, true, juce::ModifierKeys::shiftModifier);
    preDelayDivSlider_.setColour(juce::Slider::rotarySliderFillColourId, Palette::kTungstenGold);
    preDelayDivSlider_.getProperties().set("defaultNorm", 4.0 / 9.0);
    canvas_.addAndMakeVisible(preDelayDivSlider_);
    registerHelp(preDelayDivSlider_, "PRE-DELAY", Palette::kTungstenGold, "TEMPO-SYNCED PRE-DELAY SUBDIVISION",
                 "Selects musical note division (1/64, 1/32T, 1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/8D, 1/4) locked to DAW BPM.", "preDelayDiv");

    setupKnob(duckSlider_, duckLabel_, "DUCK", "AUTO GR", "duck", Palette::kTeppanEmber,
              "DYNAMICS", "INPUT-SIDECHAIN WET TAIL AUTO-DUCKER (0 - 100%)",
              "Attenuates the wet tail while dry vocals/drums speak (shown live on the knob counter-arc & header DK bar), then blooms between phrases.",
              false, false, false, 2);
    setupKnob(widthSlider_, widthLabel_, "WIDTH", "STEREO M/S", "stereoWidth", Palette::kTungstenGold,
              "STUDIO MIX", "STEREO PICKUP M/S WIDTH (0 - 150%)",
              "0% collapses wet plate pickups to mono; 100% (brass detent) preserves natural L/R piezo geometry; 150% expands stereo side width.");
    setupKnob(mixSlider_, mixLabel_, "MIX", "DRY / WET", "mix", Palette::kTungstenGold,
              "STUDIO MIX", "EQUAL-POWER DRY / WET BLEND",
              "Gain-calibrated equal-power curve so sweeping from 0% Dry to 100% Wet Aux maintains consistent perceived program loudness.",
              false, false, true);
    setupKnob(trimSlider_, trimLabel_, "TRIM", "UNITY 0DB", "trimDb", Palette::kTungstenGold,
              "STUDIO MIX", "MASTER OUTPUT TRIM (0.0 DB UNITY)",
              "Clean post-mix gain trim (-12 to +12 dB). All 24 factory presets rest at the 0.0 dB brass detent with internal component calibration.",
              true);

    preDelayAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "preDelayMs",  preDelaySlider_);
    preDelayDivAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "preDelayDiv", preDelayDivSlider_);
    duckAttach_        = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "duck",        duckSlider_);
    widthAttach_       = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "stereoWidth", widthSlider_);
    mixAttach_         = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "mix",         mixSlider_);
    trimAttach_        = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "trimDb",      trimSlider_);

    // Configure Double-Click Return-to-Default & Brass Detent Positions from APVTS Defaults
    auto configureDefaultDetent = [this](juce::Slider& s, const char* paramId)
    {
        if (auto* rangedParam = dynamic_cast<juce::RangedAudioParameter*>(audioProcessor_.getAPVTS().getParameter(paramId)))
        {
            const float defNorm  = rangedParam->getDefaultValue();
            const float defPlain = rangedParam->convertFrom0to1(defNorm);
            s.setDoubleClickReturnValue(true, static_cast<double>(defPlain));
            s.getProperties().set("defaultNorm", static_cast<double>(defNorm));
        }
    };

    configureDefaultDetent(sizeSlider_,        "sizeScale");
    configureDefaultDetent(thicknessSlider_,   "thicknessScale");
    configureDefaultDetent(tensionSlider_,     "tensionScale");
    configureDefaultDetent(decaySlider_,       "decayTime");
    configureDefaultDetent(bassMultSlider_,    "bassMult");
    configureDefaultDetent(highDampSlider_,    "highDamp");
    configureDefaultDetent(sizzleSlider_,      "sizzleDrive");
    configureDefaultDetent(airSlider_,         "airShimmer");
    configureDefaultDetent(lowCutSlider_,      "lowCutHz");
    configureDefaultDetent(tiltSlider_,        "toneTiltDb");
    configureDefaultDetent(highCutSlider_,     "highCutHz");
    configureDefaultDetent(bloomSlider_,       "bloom");
    configureDefaultDetent(preDelaySlider_,    "preDelayMs");
    configureDefaultDetent(preDelayDivSlider_, "preDelayDiv");
    configureDefaultDetent(duckSlider_,        "duck");
    configureDefaultDetent(widthSlider_,       "stereoWidth");
    configureDefaultDetent(mixSlider_,         "mix");
    configureDefaultDetent(trimSlider_,        "trimDb");

    layoutCanvas();

    // Aspect-Locked Corner Resizing (80% = 896x560 .. 140% = 1568x980, Default 100% = 1120x700)
    // Capture persisted scale BEFORE setResizeLimits() (which clamps 0x0 -> 896x560 during construction!)
    const float savedScale = juce::jlimit(0.80f, 1.40f, audioProcessor_.getUiScale());
    setResizable(true, true);
    setResizeLimits(896, 560, 1568, 980);
    if (auto* editorConstrainer = getConstrainer())
        editorConstrainer->setFixedAspectRatio(static_cast<double>(kBaseWidth) / static_cast<double>(kBaseHeight));

    editorReady_ = true;
    setSize(juce::roundToInt(static_cast<float>(kBaseWidth) * savedScale),
            juce::roundToInt(static_cast<float>(kBaseHeight) * savedScale));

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

void TeppanyakiAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(Palette::kChassisOuter);
}

void TeppanyakiAudioProcessorEditor::resized()
{
    const float scale = juce::jlimit(0.80f, 1.40f, static_cast<float>(getWidth()) / static_cast<float>(kBaseWidth));
    canvas_.setTransform(juce::AffineTransform::scale(scale));
    if (editorReady_)
    {
        audioProcessor_.setUiScale(scale);
        syncZoomBoxToScale(scale);
    }
}

void TeppanyakiAudioProcessorEditor::applyZoomScale(float newScale)
{
    const float clamped = juce::jlimit(0.80f, 1.40f, newScale);
    audioProcessor_.setUiScale(clamped);
    setSize(juce::roundToInt(static_cast<float>(kBaseWidth) * clamped),
            juce::roundToInt(static_cast<float>(kBaseHeight) * clamped));
}

void TeppanyakiAudioProcessorEditor::syncZoomBoxToScale(float scale)
{
    int bestIdx = -1;
    float bestDiff = 0.035f;
    for (int i = 0; i < static_cast<int>(kZoomPresets.size()); ++i)
    {
        const float d = std::abs(scale - kZoomPresets[static_cast<size_t>(i)]);
        if (d < bestDiff)
        {
            bestDiff = d;
            bestIdx = i;
        }
    }

    suppressZoomHandler_ = true;
    if (bestIdx >= 0)
        zoomBox_.setSelectedId(bestIdx + 1, juce::dontSendNotification);
    else
        zoomBox_.setText(juce::String(juce::roundToInt(scale * 100.0f)) + "%", juce::dontSendNotification);
    suppressZoomHandler_ = false;
}

juce::Image TeppanyakiAudioProcessorEditor::renderHeadlessPreview(bool forceCurveView, bool forceRayView)
{
    plateView_.setForceRayOverlay(forceRayView);
    if (forceCurveView)
    {
        curveViewPinned_ = true;
        curveBlend_      = 1.0f;
    }
    else
    {
        curveViewPinned_ = false;
        curvePeekFrames_ = 0;
        curveBlend_      = 0.0f;
    }
    timerCallback();
    if (forceCurveView)
        curveBlend_ = 1.0f;
    syncModeButtons();
    canvas_.repaint();
    repaint();
    auto snap = createComponentSnapshot(getLocalBounds(), true, 1.0f);
    plateView_.setForceRayOverlay(false);
    return snap;
}

void TeppanyakiAudioProcessorEditor::setupKnob(juce::Slider& slider,
                                               juce::Label& label,
                                               const juce::String& text,
                                               const juce::String& subCaption,
                                               const juce::String& paramId,
                                               juce::Colour accent,
                                               const juce::String& category,
                                               const juce::String& helpTitle,
                                               const juce::String& helpBody,
                                               bool bipolar,
                                               bool triggersCurvePeek,
                                               bool isHero,
                                               int modType)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    // Editable click-to-type smoked-glass OLED readout box snugly below the dial!
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 18);
    // Shift-drag engages 10x fine velocity precision
    slider.setVelocityModeParameters(1.0, 1, 0.08, true, juce::ModifierKeys::shiftModifier);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    slider.getProperties().set("bipolar", bipolar);
    slider.getProperties().set("isHero",  isHero);
    slider.getProperties().set("modType", modType);

    if (triggersCurvePeek)
    {
        slider.onValueChange = [this]() { triggerCurvePeek(); };
        slider.onDragStart   = [this]() { triggerCurvePeek(); };
    }
    canvas_.addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(isHero ? 10.2f : 9.7f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, isHero ? Palette::kTextPrimary : Palette::kTextPrimary.withAlpha(0.90f));
    canvas_.addAndMakeVisible(label);

    knobCaptions_.push_back({ &slider, subCaption, accent });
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
    activeCategoryIdx_ = juce::jlimit(0, 5, categoryIdx);
    if (catBox_.getSelectedId() != activeCategoryIdx_ + 1)
        catBox_.setSelectedId(activeCategoryIdx_ + 1, juce::dontSendNotification);

    presetBox_.clear(juce::dontSendNotification);
    const auto& presets = TeppanyakiDSP::getFactoryPresets();
    int firstMatchIdx = -1;

    static constexpr std::array<const char*, 6> kSectionNames = {{
        "All Presets",
        "Classic EMT 140 Steel",
        "Compact 24k Gold Foil (240)",
        "Von Karman Hot Iron Sizzle",
        "Tight Drum & Rhythm Plates",
        "Exotic Alloys, 20s & Aux Sends"
    }};

    auto* menu = presetBox_.getRootMenu();
    if (activeCategoryIdx_ == 0)
    {
        for (int cat = 1; cat <= 5; ++cat)
        {
            menu->addSectionHeader(kSectionNames[static_cast<size_t>(cat)]);
            for (int i = 0; i < static_cast<int>(presets.size()); ++i)
            {
                if (static_cast<int>(presets[static_cast<size_t>(i)].category) == cat)
                {
                    menu->addItem(i + 1, presets[static_cast<size_t>(i)].name);
                    if (firstMatchIdx < 0)
                        firstMatchIdx = i;
                }
            }
        }
    }
    else
    {
        menu->addSectionHeader(kSectionNames[static_cast<size_t>(activeCategoryIdx_)]);
        for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        {
            if (static_cast<int>(presets[static_cast<size_t>(i)].category) == activeCategoryIdx_)
            {
                menu->addItem(i + 1, presets[static_cast<size_t>(i)].name);
                if (firstMatchIdx < 0)
                    firstMatchIdx = i;
            }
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
    const auto& presets = TeppanyakiDSP::getFactoryPresets();
    std::vector<int> matchingIds;
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
    {
        const int cat = static_cast<int>(presets[static_cast<size_t>(i)].category);
        if (activeCategoryIdx_ == 0 || cat == activeCategoryIdx_)
            matchingIds.push_back(i + 1);
    }
    if (matchingIds.empty())
        return;

    const int curId = presetBox_.getSelectedId();
    int curPos = 0;
    for (int i = 0; i < static_cast<int>(matchingIds.size()); ++i)
    {
        if (matchingIds[static_cast<size_t>(i)] == curId)
        {
            curPos = i;
            break;
        }
    }
    const int n = static_cast<int>(matchingIds.size());
    const int nextPos = (curPos + delta + n) % n;
    presetBox_.setSelectedId(matchingIds[static_cast<size_t>(nextPos)], juce::sendNotification);
}

void TeppanyakiAudioProcessorEditor::selectPreampModel(int modelIdx)
{
    if (auto* param = audioProcessor_.getAPVTS().getParameter("preampModel"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modelIdx)));
        param->endChangeGesture();
    }
    syncModeButtons();
}

void TeppanyakiAudioProcessorEditor::syncModeButtons()
{
    const int ab = audioProcessor_.getActiveSlotAB();
    slotABtn_.setToggleState(ab == 0, juce::dontSendNotification);
    slotBBtn_.setToggleState(ab == 1, juce::dontSendNotification);
    bypassBtn_.setToggleState(audioProcessor_.isSoftBypassed(), juce::dontSendNotification);
    mixLockBtn_.setToggleState(audioProcessor_.isMixLocked(), juce::dontSendNotification);

    const bool showCurve = (curveViewPinned_ || curvePeekFrames_ > 0);
    mechViewBtn_.setToggleState(!showCurve, juce::dontSendNotification);
    curveViewBtn_.setToggleState(showCurve, juce::dontSendNotification);

    auto rd = [this](const char* id, float fb) -> float
    {
        if (auto* v = audioProcessor_.getAPVTS().getRawParameterValue(id))
            return v->load(std::memory_order_relaxed);
        return fb;
    };

    const bool isTrueStereo = rd("trueStereo", 0.0f) > 0.5f;
    monoDrvBtn_.setToggleState(!isTrueStereo, juce::dontSendNotification);
    dualDrvBtn_.setToggleState(isTrueStereo,  juce::dontSendNotification);

    const int preamp = static_cast<int>(std::round(rd("preampModel", 1.0f)));
    preCleanBtn_.setToggleState(preamp == 0, juce::dontSendNotification);
    preV54Btn_.setToggleState(preamp == 1,   juce::dontSendNotification);
    pre162Btn_.setToggleState(preamp == 2,   juce::dontSendNotification);

    const bool isSync = rd("preDelaySync", 0.0f) > 0.5f;
    preDelaySlider_.setVisible(!isSync);
    preDelayDivSlider_.setVisible(isSync);
    preDelayLabel_.setText(isSync ? "SYNC DIV" : "PRE-DLY", juce::dontSendNotification);
}

void TeppanyakiAudioProcessorEditor::updateHoverInspector()
{
    const auto mousePos = juce::Desktop::getInstance().getMainMouseSource().getScreenPosition();
    const auto localPt  = canvas_.getLocalPoint(nullptr, mousePos).roundToInt();

    if (!canvas_.getLocalBounds().contains(localPt))
        return;

    if (meterBounds_.contains(localPt))
    {
        const juce::String badge = audioProcessor_.hasOutputClipped() ? "CLIP [CLICK RESET]"
                                 : ("OUT " + juce::String(std::max(audioProcessor_.getOutputPeakHoldDbL(),
                                                                   audioProcessor_.getOutputPeakHoldDbR()), 1) + " dB");
        if (infoTitle_ != "CALIBRATED STEREO IN / OUT PEAK-HOLD & DUCK METER BRIDGE" || infoValueBadge_ != badge)
        {
            infoCategory_   = "METERING";
            infoAccent_     = audioProcessor_.hasOutputClipped() ? Palette::kTeppanHot : Palette::kDamperSage;
            infoTitle_      = "CALIBRATED STEREO IN / OUT PEAK-HOLD & DUCK METER BRIDGE";
            infoValueBadge_ = badge;
            infoDetail_     = "Stereo IN & OUT bars with 1.2s peak-hold needles, amber DUCK gain-reduction bar (0..-12 dB), and click-to-clear CLIP indicator.";
            canvas_.repaint(inspectorBounds_);
        }
        return;
    }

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
            canvas_.repaint(inspectorBounds_);
        }
        return;
    }

    if (motorWindowBounds_.contains(localPt)
        && !mechViewBtn_.getBounds().contains(localPt)
        && !curveViewBtn_.getBounds().contains(localPt))
    {
        const bool clamped = (latestSnap_.damperGapMm <= 0.05f && !latestSnap_.isFrozen);
        const juce::String badge = latestSnap_.isFrozen ? "CRYO FREEZE"
                                 : clamped              ? "0.0 mm [CLAMP]"
                                                        : (juce::String(latestSnap_.damperGapMm, 1) + " mm");
        if (infoTitle_ != "EMT DAMPER CARRIAGE & DUAL-TRACE RT60 / EQ WINDOW" || infoValueBadge_ != badge)
        {
            infoCategory_   = "INSPECTION";
            infoAccent_     = Palette::kDamperSage;
            infoTitle_      = "EMT DAMPER CARRIAGE & DUAL-TRACE RT60 / EQ WINDOW";
            infoValueBadge_ = badge;
            infoDetail_     = "Toggle [MECH | CURVE] to view the worm-gear felt damper caliper or the calibrated 20 Hz - 20 kHz RT60(f) + Tone EQ broadcast screen.";
            canvas_.repaint(inspectorBounds_);
        }
        return;
    }

    auto* comp = canvas_.getComponentAt(localPt);
    while (comp != nullptr && comp != &canvas_)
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
                canvas_.repaint(inspectorBounds_);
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

    const int   alloy    = static_cast<int>(std::round(rd("alloy", 0.0f)));
    const float sizeSc   = rd("sizeScale", 1.0f);
    const bool  trueSt   = rd("trueStereo", 0.0f) > 0.5f;
    const bool  brakeOn  = rd("damperBrake", 0.0f) > 0.5f;
    const bool  freezeOn = rd("freeze", 0.0f) > 0.5f;

    const float targetPct = juce::jlimit(0.0f, 100.0f, latestSnap_.strainPct);
    const float needleAlpha = (targetPct > smoothNeedlePct_) ? 0.38f : 0.14f;
    smoothNeedlePct_ += needleAlpha * (targetPct - smoothNeedlePct_);

    const float decTime = rd("decayTime", 3.0f);
    const float normPad = std::min(1.0f, std::log2(1.0f + std::max(0.0f, decTime)) / std::log2(21.0f));
    const float targetGap = brakeOn ? 0.0f : (freezeOn ? 30.4f : (30.4f * normPad));
    smoothGapMm_ += 0.28f * (targetGap - smoothGapMm_);

    // Update live modulation halo arcs on SIZZLE (Von Karman strain) and DUCK (sidechain GR)
    const float sizzleMod = juce::jlimit(0.0f, 1.0f, smoothNeedlePct_ / 100.0f);
    const float duckMod   = juce::jlimit(0.0f, 1.0f, latestSnap_.duckReductionDb / 10.0f);
    if (std::abs(static_cast<float>(sizzleSlider_.getProperties().getWithDefault("liveMod", 0.0)) - sizzleMod) > 0.005f)
    {
        sizzleSlider_.getProperties().set("liveMod", static_cast<double>(sizzleMod));
        sizzleSlider_.repaint();
    }
    if (std::abs(static_cast<float>(duckSlider_.getProperties().getWithDefault("liveMod", 0.0)) - duckMod) > 0.005f)
    {
        duckSlider_.getProperties().set("liveMod", static_cast<double>(duckMod));
        duckSlider_.repaint();
    }

    // Auto-peek Dual-Trace RT60(f) + Tone EQ overlay countdown & smooth blend
    if (curvePeekFrames_ > 0)
        --curvePeekFrames_;
    const float targetCurve = (curveViewPinned_ || curvePeekFrames_ > 0) ? 1.0f : 0.0f;
    curveBlend_ += 0.26f * (targetCurve - curveBlend_);

    // Keep preset selector synchronized when host DAW changes programs externally
    const int hostProgId = audioProcessor_.getCurrentProgram() + 1;
    if (!presetBox_.isPopupActive() && presetBox_.getSelectedId() != hostProgId)
    {
        if (presetBox_.indexOfItemId(hostProgId) < 0)
            rebuildPresetMenu(0, false);
        else
            presetBox_.setSelectedId(hostProgId, juce::dontSendNotification);
    }

    plateView_.updateSnapshot(latestSnap_, alloy, sizeSc, trueSt, brakeOn, freezeOn);
    syncModeButtons();
    updateHoverInspector();

    canvas_.repaint(meterBounds_);
    canvas_.repaint(strainMeterBounds_);
    canvas_.repaint(motorWindowBounds_);
    canvas_.repaint(topologyStripBounds_);
    canvas_.repaint(juce::Rectangle<int>(card2Bounds_.getX() + 6, card2Bounds_.getY() + 29, card2Bounds_.getWidth() - 12, 26));
    canvas_.repaint(dynPillBounds_);
}

void TeppanyakiAudioProcessorEditor::layoutCanvas()
{
    constexpr int kInnerX = 74;
    constexpr int kInnerW = kBaseWidth - 2 * kInnerX; // 972 px

    headerBounds_    = { kInnerX, 10, kInnerW, 50 };
    inspectorBounds_ = { kInnerX, 66, kInnerW, 48 };

    // 4-Zone Clean Top Broadcast Console Bar
    const int hy = headerBounds_.getY() + 12;

    // Zone 2: Categorized Preset Browser + Mix Lock (x = 272 .. 644)
    catBox_.setBounds(272, hy, 78, 26);
    prevPresetBtn_.setBounds(353, hy, 22, 26);
    presetBox_.setBounds(377, hy, 198, 26);
    nextPresetBtn_.setBounds(577, hy, 22, 26);
    mixLockBtn_.setBounds(603, hy, 44, 26);

    // Zone 3: Compare, Bypass, UI Zoom & Signal Manual (x = 657 .. 853)
    slotABtn_.setBounds(657, hy, 22, 26);
    slotBBtn_.setBounds(681, hy, 22, 26);
    copyABBtn_.setBounds(705, hy, 31, 26);
    bypassBtn_.setBounds(739, hy, 34, 26);
    zoomBox_.setBounds(776, hy, 53, 26);
    guideBtn_.setBounds(832, hy, 23, 26);

    // Zone 4: Wide Calibrated Peak-Hold Broadcast Meter Bridge (178 px wide!)
    meterBounds_ = { 862, headerBounds_.getY() + 7, headerBounds_.getRight() - 862 - 6, 36 };

    // Centerpiece: Left 2D Plate Arena + Right Hardware Telemetry Tower
    plateView_.setBounds(kInnerX, 122, 646, 342);

    const int towerX = kInnerX + 646 + 8; // 728
    const int towerW = kInnerW - 646 - 8; // 318
    strainMeterBounds_ = { towerX, 122, towerW, 150 };
    motorWindowBounds_ = { towerX, 278, towerW, 108 };

    mechViewBtn_.setBounds(motorWindowBounds_.getRight() - 91, motorWindowBounds_.getY() + 5, 41, 16);
    curveViewBtn_.setBounds(motorWindowBounds_.getRight() - 48, motorWindowBounds_.getY() + 5, 43, 16);

    // Split Mechanical Action Bar: [DAMPER BRAKE (CHOKE)] + [CRYO FREEZE]
    damperBrakeBtn_.setBounds(towerX, 390, 198, 25);
    freezeBtn_.setBounds(towerX + 204, 390, 114, 25);

    topologyStripBounds_ = { towerX, 419, towerW, 45 };

    const int halfStripW = (towerW - 18) / 2;
    monoDrvBtn_.setBounds(towerX + 6, 422, halfStripW, 18);
    dualDrvBtn_.setBounds(monoDrvBtn_.getRight() + 6, 422, halfStripW, 18);

    qualityBox_.setBounds(towerX + 6, 443, 186, 19);
    hqBounceBtn_.setBounds(qualityBox_.getRight() + 6, 443, towerW - 12 - 192 - 22, 19);

    // Bottom 4 Symmetrical Riveted Sub-Plates (176 + 6 + 278 + 6 + 224 + 6 + 276 = 972 px)
    card1Bounds_ = { kInnerX,       472, 176, 216 };
    card2Bounds_ = { kInnerX + 182, 472, 278, 216 };
    card3Bounds_ = { kInnerX + 466, 472, 224, 216 };
    card4Bounds_ = { kInnerX + 696, 472, 276, 216 };

    // Re-proportioned Dial & Snug Readout Geometry (Zero Vertical Dead Space!)
    //   y = 537..551 (14 px): Engraved Knob Title
    //   y = 552..646 (94 px): 76 px Rotary Dial Area + 18 px Editable Smoked-Glass Readout Box
    //   y = 651..665 (14 px): Engraved Sub-Caption Role Legend
    const int labelY = 472 + 65; // 537
    const int knobY  = 472 + 80; // 552
    const int knobH  = 94;

    // Card 1: Alloy Dropdown + 3 Knobs (Size, Thick, Tension)
    alloyBox_.setBounds(card1Bounds_.getX() + 8, card1Bounds_.getY() + 31, card1Bounds_.getWidth() - 16, 23);
    {
        const int kw = 54;
        const int startX = card1Bounds_.getX() + 5;
        const int stepX  = 56;
        juce::Slider* knobs[3] = { &sizeSlider_, &thicknessSlider_, &tensionSlider_ };
        juce::Label*  labs[3]  = { &sizeLabel_,  &thicknessLabel_,  &tensionLabel_  };
        for (int i = 0; i < 3; ++i)
        {
            labs[i]->setBounds(startX + i * stepX, labelY, kw, 14);
            knobs[i]->setBounds(startX + i * stepX, knobY, kw, knobH);
        }
    }

    // Card 2: Live 3-Band RT60 Telemetry Pill + 5 Knobs (Decay, Bass x, Hi Damp, Sizzle, Disp Air)
    {
        const int kw = 53;
        const int startX = card2Bounds_.getX() + 5;
        const int stepX  = 54;
        juce::Slider* knobs[5] = { &decaySlider_, &bassMultSlider_, &highDampSlider_, &sizzleSlider_, &airSlider_ };
        juce::Label*  labs[5]  = { &decayLabel_,  &bassMultLabel_,  &highDampLabel_,  &sizzleLabel_,  &airLabel_  };
        for (int i = 0; i < 5; ++i)
        {
            labs[i]->setBounds(startX + i * stepX, labelY, kw, 14);
            knobs[i]->setBounds(startX + i * stepX, knobY, kw, knobH);
        }
    }

    // Card 3: 3-Way Preamp Pill Bar + 4 Knobs (Low Cut, Tilt, Hi Cut, Bloom)
    {
        const int py = card3Bounds_.getY() + 31;
        int px = card3Bounds_.getX() + 7;
        preCleanBtn_.setBounds(px, py, 64, 23); px += 67;
        preV54Btn_.setBounds(px, py, 74, 23);   px += 77;
        pre162Btn_.setBounds(px, py, 66, 23);

        const int kw = 53;
        const int startX = card3Bounds_.getX() + 5;
        const int stepX  = 54;
        juce::Slider* knobs[4] = { &lowCutSlider_, &tiltSlider_, &highCutSlider_, &bloomSlider_ };
        juce::Label*  labs[4]  = { &lowCutLabel_,  &tiltLabel_,  &highCutLabel_,  &bloomLabel_  };
        for (int i = 0; i < 4; ++i)
        {
            labs[i]->setBounds(startX + i * stepX, labelY, kw, 14);
            knobs[i]->setBounds(startX + i * stepX, knobY, kw, knobH);
        }
    }

    // Card 4: [SYNC] Toggle + Dynamics Telemetry Pill + 5 Knobs (Pre-Delay/Div, Duck, Width, Mix, Trim)
    {
        const int py = card4Bounds_.getY() + 31;
        syncBtn_.setBounds(card4Bounds_.getX() + 7, py, 48, 23);
        dynPillBounds_ = { card4Bounds_.getX() + 59, py, card4Bounds_.getWidth() - 66, 23 };

        const int kw = 53;
        const int startX = card4Bounds_.getX() + 5;
        const int stepX  = 53;
        preDelayLabel_.setBounds(startX, labelY, kw, 14);
        preDelaySlider_.setBounds(startX, knobY, kw, knobH);
        preDelayDivSlider_.setBounds(startX, knobY, kw, knobH);

        juce::Slider* knobs[4] = { &duckSlider_, &widthSlider_, &mixSlider_, &trimSlider_ };
        juce::Label*  labs[4]  = { &duckLabel_,  &widthLabel_,  &mixLabel_,  &trimLabel_  };
        for (int i = 0; i < 4; ++i)
        {
            labs[i]->setBounds(startX + (i + 1) * stepX, labelY, kw, 14);
            knobs[i]->setBounds(startX + (i + 1) * stepX, knobY, kw, knobH);
        }
    }
}

void TeppanyakiAudioProcessorEditor::drawSubplateCard(juce::Graphics& g,
                                                      juce::Rectangle<int> bounds,
                                                      const juce::String& title,
                                                      juce::Colour accent) const
{
    const auto r = bounds.toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.48f));
    g.fillRoundedRectangle(r.translated(1.5f, 2.5f), 6.0f);

    juce::ColourGradient cardGrad(Palette::kCardBg, r.getX(), r.getY(),
                                  Palette::kCardBgBottom, r.getX(), r.getBottom(), false);
    g.setGradientFill(cardGrad);
    g.fillRoundedRectangle(r, 6.0f);

    const auto hdr = juce::Rectangle<float>(r.getX(), r.getY(), r.getWidth(), 26.0f);
    g.setColour(Palette::kCardHeader);
    g.fillRoundedRectangle(hdr, 6.0f);
    g.fillRect(r.getX(), r.getY() + 18.0f, r.getWidth(), 8.0f);

    g.setColour(accent);
    g.fillRoundedRectangle(r.getX() + 17.5f, r.getY() + 7.0f, 3.2f, 12.0f, 1.5f);

    g.setFont(juce::FontOptions(10.4f, juce::Font::bold));
    g.setColour(Palette::kTextPrimary);
    g.drawText(title, juce::Rectangle<float>(r.getX() + 25.0f, r.getY(), r.getWidth() - 42.0f, 26.0f).toNearestInt(),
               juce::Justification::centredLeft, false);

    // Subtle machined lower brass pinstripe framing the sub-captions
    g.setColour(Palette::kBezelBrass.withAlpha(0.22f));
    g.drawHorizontalLine(static_cast<int>(r.getBottom() - 22.0f), r.getX() + 16.0f, r.getRight() - 16.0f);

    g.setColour(Palette::kBezelBrass.withAlpha(0.65f));
    g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.15f);
    g.drawHorizontalLine(static_cast<int>(r.getY() + 26.0f), r.getX() + 1.0f, r.getRight() - 1.0f);

    drawHardwareScrew(g, r.getX() + 9.0f,      r.getY() + 13.0f, 3.1f, -0.30f);
    drawHardwareScrew(g, r.getRight() - 9.5f,  r.getY() + 13.0f, 3.1f, 0.35f);
    drawHardwareScrew(g, r.getX() + 9.0f,      r.getBottom() - 9.0f, 3.1f, 1.10f);
    drawHardwareScrew(g, r.getRight() - 9.5f,  r.getBottom() - 9.0f, 3.1f, -0.55f);
}

void TeppanyakiAudioProcessorEditor::drawKnobSubCaptions(juce::Graphics& g) const
{
    g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
    for (const auto& item : knobCaptions_)
    {
        if (item.slider == nullptr)
            continue;
        const auto sb = item.slider->getBounds();
        juce::String cap = item.caption;
        if (item.slider == &preDelaySlider_ && preDelayDivSlider_.isVisible())
            cap = "TEMPO GRID";

        g.setColour(item.accent.withAlpha(0.72f));
        g.drawText(cap, sb.getX() - 1, sb.getBottom() + 4, sb.getWidth() + 2, 13,
                   juce::Justification::centred, false);
    }
}

void TeppanyakiAudioProcessorEditor::drawBroadcastMeterBridge(juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    const auto mb = bounds.toFloat();
    g.setColour(Palette::kSmokedGlass);
    g.fillRoundedRectangle(mb, 4.2f);
    g.setColour(Palette::kBezelBrass.withAlpha(0.72f));
    g.drawRoundedRectangle(mb, 4.2f, 1.0f);

    const float bx = mb.getX() + 24.0f;
    const float bw = std::max(40.0f, mb.getWidth() - 42.0f);

    auto dbToNorm = [](float db) noexcept -> float
    {
        return juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 48.0f);
    };

    // Subtle vertical dB reticle ticks (-36, -18, -6, 0 dB)
    for (float tickDb : { -36.0f, -18.0f, -6.0f, 0.0f })
    {
        const float tx = bx + bw * dbToNorm(tickDb);
        g.setColour(juce::Colours::white.withAlpha(tickDb == 0.0f ? 0.18f : 0.08f));
        g.drawVerticalLine(static_cast<int>(tx), mb.getY() + 2.5f, mb.getBottom() - 2.5f);
    }

    auto drawStereoRow = [&](float yOff, const char* tag,
                             float dbL, float dbR,
                             float holdL, float holdR,
                             juce::Colour baseCol)
    {
        g.setFont(juce::FontOptions(7.9f, juce::Font::bold));
        g.setColour(Palette::kTextSecondary);
        g.drawText(tag, static_cast<int>(mb.getX() + 4.0f), static_cast<int>(mb.getY() + yOff - 1.0f),
                   19, 10, juce::Justification::centredLeft);

        auto drawBar = [&](float by, float db, float holdDb, juce::Colour col)
        {
            g.setColour(juce::Colour(0xff19201d));
            g.fillRoundedRectangle(bx, by, bw, 3.6f, 1.2f);

            const float norm = dbToNorm(db);
            if (norm > 0.005f)
            {
                juce::Colour barCol = (db > -1.0f) ? Palette::kTeppanHot
                                    : (db > -6.0f) ? Palette::kTungstenGold
                                                   : col;
                g.setColour(barCol);
                g.fillRoundedRectangle(bx, by, bw * norm, 3.6f, 1.2f);
            }

            const float holdNorm = dbToNorm(holdDb);
            if (holdNorm > 0.02f)
            {
                const float hx = bx + bw * holdNorm;
                g.setColour(holdDb > -0.5f ? Palette::kTeppanHot.brighter(0.3f) : Palette::kTextPrimary);
                g.fillRect(hx - 1.0f, by - 0.3f, 1.6f, 4.2f);
            }
        };

        drawBar(mb.getY() + yOff + 0.3f, dbL, holdL, baseCol);
        drawBar(mb.getY() + yOff + 4.8f, dbR, holdR, baseCol.interpolatedWith(Palette::kSteelCyan, 0.35f));
    };

    drawStereoRow(3.2f,  "IN",
                  audioProcessor_.getInputLevelDbL(),    audioProcessor_.getInputLevelDbR(),
                  audioProcessor_.getInputPeakHoldDbL(), audioProcessor_.getInputPeakHoldDbR(),
                  Palette::kDamperSage);

    drawStereoRow(14.0f, "OUT",
                  audioProcessor_.getOutputLevelDbL(),    audioProcessor_.getOutputLevelDbR(),
                  audioProcessor_.getOutputPeakHoldDbL(), audioProcessor_.getOutputPeakHoldDbR(),
                  Palette::kSteelCyan);

    // Sidechain DUCK Gain-Reduction Bar (0 .. -12 dB right-to-left)
    g.setFont(juce::FontOptions(7.9f, juce::Font::bold));
    g.setColour(latestSnap_.duckReductionDb > 0.3f ? Palette::kTeppanEmber.brighter(0.25f) : Palette::kTextSecondary);
    g.drawText("DK", static_cast<int>(mb.getX() + 4.0f), static_cast<int>(mb.getY() + 24.0f),
               19, 10, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff19201d));
    g.fillRoundedRectangle(bx, mb.getY() + 26.5f, bw, 4.2f, 1.3f);
    const float duckNorm = juce::jlimit(0.0f, 1.0f, latestSnap_.duckReductionDb / 12.0f);
    if (duckNorm > 0.008f)
    {
        g.setColour(Palette::kTeppanEmber);
        g.fillRoundedRectangle(bx + bw * (1.0f - duckNorm), mb.getY() + 26.5f, bw * duckNorm, 4.2f, 1.3f);
    }

    // Right-Edge CLIP Indicator Lamp & Scale Hints
    const bool clipped = audioProcessor_.hasOutputClipped();
    const float clipCx = mb.getRight() - 9.0f;
    const float clipCy = mb.getY() + 18.0f;
    if (clipped)
    {
        g.setColour(Palette::kTeppanHot.withAlpha(0.38f));
        g.fillEllipse(clipCx - 5.5f, clipCy - 5.5f, 11.0f, 11.0f);
    }
    g.setColour(clipped ? Palette::kTeppanHot : juce::Colour(0xff252c28));
    g.fillEllipse(clipCx - 3.2f, clipCy - 3.2f, 6.4f, 6.4f);
    g.setColour(Palette::kBezelBrass.withAlpha(0.55f));
    g.drawEllipse(clipCx - 3.2f, clipCy - 3.2f, 6.4f, 6.4f, 0.7f);

    g.setFont(juce::FontOptions(6.8f, juce::Font::bold));
    g.setColour(clipped ? Palette::kTeppanHot.brighter(0.3f) : Palette::kTextMuted);
    g.drawText("0", static_cast<int>(clipCx - 6.0f), static_cast<int>(mb.getY() + 3.0f), 12, 9, juce::Justification::centred);
    g.drawText("CL", static_cast<int>(clipCx - 7.0f), static_cast<int>(mb.getY() + 24.5f), 14, 9, juce::Justification::centred);
}

void TeppanyakiAudioProcessorEditor::drawDecayTelemetryPill(juce::Graphics& g, juce::Rectangle<int> cardBounds) const
{
    const auto pill = juce::Rectangle<float>(static_cast<float>(cardBounds.getX() + 8),
                                             static_cast<float>(cardBounds.getY() + 31),
                                             static_cast<float>(cardBounds.getWidth() - 16), 23.0f);
    g.setColour(Palette::kSmokedGlass);
    g.fillRoundedRectangle(pill, 3.8f);

    auto rd = [this](const char* id, float fb) -> float
    {
        if (auto* v = audioProcessor_.getAPVTS().getRawParameterValue(id))
            return v->load(std::memory_order_relaxed);
        return fb;
    };

    const bool frozen = latestSnap_.isFrozen;
    const juce::Colour borderCol = frozen ? Palette::kCryoIce : Palette::kDamperSage;
    g.setColour(borderCol.withAlpha(0.55f));
    g.drawRoundedRectangle(pill, 3.8f, 0.9f);

    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.setColour(frozen ? Palette::kCryoIce : Palette::kDamperSage.brighter(0.25f));

    if (frozen)
    {
        g.drawText("CRYO FREEZE: INFINITE 3-BAND SUSTAIN", pill.toNearestInt(), juce::Justification::centred, false);
    }
    else
    {
        const float dec  = rd("decayTime", 3.0f);
        const float bMul = rd("bassMult", 1.05f);
        const float hDmp = rd("highDamp", 0.48f);
        const float tLow = juce::jlimit(0.09f, 36.0f, dec * bMul);
        const float t8k  = std::max(0.08f, dec * static_cast<float>(TeppanyakiDSP::computeHighDecayRatio(hDmp)));

        const juce::String txt = "LOW: " + juce::String(tLow, tLow >= 10.0f ? 1 : 2) + "s  |  "
                               + "1K: "  + juce::String(dec,  dec >= 10.0f  ? 1 : 2) + "s  |  "
                               + "8K: "  + juce::String(t8k,  t8k >= 10.0f  ? 1 : 2) + "s";
        g.drawText(txt, pill.toNearestInt(), juce::Justification::centred, false);
    }
}

void TeppanyakiAudioProcessorEditor::drawDynamicsTelemetryPill(juce::Graphics& g, juce::Rectangle<int> pillBounds) const
{
    const auto pill = pillBounds.toFloat();
    g.setColour(Palette::kSmokedGlass);
    g.fillRoundedRectangle(pill, 3.8f);
    g.setColour(Palette::kBezelBrass.withAlpha(0.55f));
    g.drawRoundedRectangle(pill, 3.8f, 0.9f);

    auto rd = [this](const char* id, float fb) -> float
    {
        if (auto* v = audioProcessor_.getAPVTS().getRawParameterValue(id))
            return v->load(std::memory_order_relaxed);
        return fb;
    };

    const bool isSync = rd("preDelaySync", 0.0f) > 0.5f;
    const double bpm  = audioProcessor_.getHostBpm();
    const int divIdx  = juce::jlimit(0, TeppanyakiDSP::kNumSyncDivisions - 1, static_cast<int>(std::round(rd("preDelayDiv", 4.0f))));
    const auto& div   = TeppanyakiDSP::getSyncDivisions()[static_cast<size_t>(divIdx)];
    const double effMs = isSync ? std::min(500.0, (60000.0 / std::max(20.0, bpm)) * div.quarterNoteBeats)
                                : static_cast<double>(rd("preDelayMs", 16.0f));

    const float duckGr = latestSnap_.duckReductionDb;
    juce::String txt;
    if (isSync)
        txt = juce::String(div.label) + " @ " + juce::String(juce::roundToInt(bpm)) + "BPM (" + juce::String(juce::roundToInt(effMs)) + "ms)";
    else
        txt = "PRE: " + (effMs >= 100.0 ? juce::String(juce::roundToInt(effMs)) : juce::String(effMs, 1)) + " ms";

    txt += " | DUCK: -" + juce::String(duckGr, 1) + " dB";

    g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
    g.setColour(duckGr > 0.4f ? Palette::kTeppanEmber.brighter(0.25f) : Palette::kTungstenGold);
    g.drawText(txt, pill.toNearestInt().reduced(3, 0), juce::Justification::centred, false);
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

    const auto glass = juce::Rectangle<float>(r.getX() + r.getWidth() * 0.112f,
                                              r.getY() + r.getHeight() * 0.178f,
                                              r.getWidth() * 0.776f,
                                              r.getHeight() * 0.640f);
    {
        juce::Graphics::ScopedSaveState clipGlass(g);
        juce::Path glassPath;
        glassPath.addRoundedRectangle(glass, 5.0f);
        g.reduceClipRegion(glassPath);

        const float sizzleGlow = juce::jlimit(0.0f, 1.0f, smoothNeedlePct_ / 75.0f);
        if (sizzleGlow > 0.02f || latestSnap_.isFrozen)
        {
            const juce::Colour glowCol = latestSnap_.isFrozen
                                       ? Palette::kCryoIce
                                       : Palette::kTungstenGold.interpolatedWith(Palette::kTeppanHot, sizzleGlow);
            const float gAmt = latestSnap_.isFrozen ? 0.25f : (0.32f * sizzleGlow);
            for (float lx : { glass.getX() + 18.0f, glass.getRight() - 18.0f })
            {
                const float ly = glass.getY() + 12.0f;
                juce::ColourGradient lamp(glowCol.withAlpha(gAmt), lx, ly,
                                          glowCol.withAlpha(0.0f), lx + 65.0f, ly, true);
                g.setGradientFill(lamp);
                g.fillEllipse(lx - 65.0f, ly - 65.0f, 130.0f, 130.0f);
            }
        }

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

        g.setColour(juce::Colours::black.withAlpha(0.26f));
        g.drawLine(x0 + 2.0f, y0 + 2.4f, x1 + 2.0f, y1 + 2.4f, 2.2f);

        g.setColour(pct >= 60.0f ? juce::Colour(0xffb81d13) : juce::Colour(0xff1b1917));
        g.drawLine(x0, y0, x1, y1, 1.95f);

        const float xSpade = pivX + std::cos(rad) * (rTip - 11.0f);
        const float ySpade = pivY + std::sin(rad) * (rTip - 11.0f);
        g.setColour(juce::Colour(0xffc9281a));
        g.drawLine(xSpade, ySpade, x1, y1, 2.35f);
    }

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

void TeppanyakiAudioProcessorEditor::drawDualTraceAnalyzerOverlay(juce::Graphics& g,
                                                                  juce::Rectangle<float> r,
                                                                  float alpha) const
{
    const auto screen = r.reduced(5.0f, 4.5f);
    g.setColour(juce::Colour(0xf40a0f0d).withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(screen, 5.0f);

    g.setColour(Palette::kBezelBrass.withAlpha(0.74f * alpha));
    g.drawRoundedRectangle(screen, 5.0f, 1.0f);

    const auto plot = juce::Rectangle<float>(screen.getX() + 25.0f, screen.getY() + 19.0f,
                                             screen.getWidth() - 50.0f, screen.getHeight() - 34.0f);

    // Log-frequency reticle (20 Hz .. 20 kHz: 3 decades)
    auto freqToX = [&](double fHz) -> float
    {
        const double norm = std::log10(std::max(20.0, std::min(20000.0, fHz)) / 20.0) / 3.0;
        return plot.getX() + static_cast<float>(norm) * plot.getWidth();
    };

    for (double fTick : { 100.0, 250.0, 1000.0, 4000.0, 10000.0 })
    {
        const float tx = freqToX(fTick);
        g.setColour(juce::Colours::white.withAlpha((fTick == 250.0 || fTick == 1000.0 ? 0.14f : 0.07f) * alpha));
        g.drawVerticalLine(static_cast<int>(tx), plot.getY(), plot.getBottom());
    }
    g.setColour(juce::Colours::white.withAlpha(0.10f * alpha));
    g.drawHorizontalLine(static_cast<int>(plot.getY() + plot.getHeight() * 0.46f), plot.getX(), plot.getRight()); // 0 dB EQ reference

    auto rd = [this](const char* id, float fb) -> float
    {
        if (auto* v = audioProcessor_.getAPVTS().getRawParameterValue(id))
            return v->load(std::memory_order_relaxed);
        return fb;
    };

    const double decMid   = std::max(0.15, static_cast<double>(rd("decayTime", 3.0f)));
    const double bassMul  = std::max(0.35, static_cast<double>(rd("bassMult", 1.05f)));
    const double hiDamp   = std::max(0.0,  static_cast<double>(rd("highDamp", 0.48f)));
    const double decLow   = juce::jlimit(0.09, 36.0, decMid * bassMul);
    const double dec8k    = std::max(0.08, decMid * TeppanyakiDSP::computeHighDecayRatio(static_cast<float>(hiDamp)));
    const bool   isFrozen = latestSnap_.isFrozen;

    const double lowCut   = std::max(20.0, static_cast<double>(rd("lowCutHz", 110.0f)));
    const double highCut  = std::max(1500.0, static_cast<double>(rd("highCutHz", 14800.0f)));
    const double tiltDb   = static_cast<double>(rd("toneTiltDb", 0.0f));
    const int    preamp   = static_cast<int>(std::round(rd("preampModel", 1.0f)));

    // Dotted cutoff markers for active Low Cut & High Cut
    const float dash[2] = { 2.5f, 2.5f };
    g.setColour(Palette::kTungstenGold.withAlpha(0.32f * alpha));
    if (lowCut > 24.0)
        g.drawDashedLine(juce::Line<float>(freqToX(lowCut), plot.getY(), freqToX(lowCut), plot.getBottom()), dash, 2, 0.9f);
    if (highCut < 19500.0)
        g.drawDashedLine(juce::Line<float>(freqToX(highCut), plot.getY(), freqToX(highCut), plot.getBottom()), dash, 2, 0.9f);

    const double ln10_3    = 3.0 * std::log(10.0);
    const double gammaMid0 = ln10_3 / decMid;
    const double gammaLow  = ln10_3 / decLow;
    const double gamma8k   = ln10_3 / dec8k;
    const double slopeHi   = std::max(0.0, (gamma8k - gammaMid0) / 7000.0);
    const double maxPlotT  = std::max(4.0, std::min(24.0, std::max(decMid, decLow) * 1.18));

    juce::Path t60Path, t60Fill;
    juce::Path eqPath;
    constexpr int kPts = 76;

    for (int i = 0; i < kPts; ++i)
    {
        const double normX = static_cast<double>(i) / static_cast<double>(kPts - 1);
        const double f     = 20.0 * std::pow(10.0, 3.0 * normX);
        const float  px    = plot.getX() + static_cast<float>(normX) * plot.getWidth();

        // 1. Analytical Maxwell-Debye + Porous Thermoelastic RT60(f)
        double t60AtF = maxPlotT;
        if (!isFrozen)
        {
            const double wRatio2 = (f / 250.0) * (f / 250.0);
            double gammaF = gammaMid0;
            if (bassMul < 1.0)
                gammaF = gammaMid0 + (gammaLow - gammaMid0) / (1.0 + wRatio2);
            else if (bassMul > 1.0)
                gammaF = gammaLow + (gammaMid0 - gammaLow) * (wRatio2 / (1.0 + wRatio2));

            gammaF += slopeHi * std::max(0.0, f - 250.0);
            t60AtF = ln10_3 / std::max(0.05, gammaF);
        }

        const double normT60 = isFrozen ? 0.94 : juce::jlimit(0.03, 0.97, std::log10(1.0 + t60AtF) / std::log10(1.0 + maxPlotT));
        const float  pyT60   = plot.getBottom() - static_cast<float>(normT60) * plot.getHeight();

        // 2. Composite Abbey/EMT Tone & Preamp Frequency Response (dB)
        const double rHp4 = std::pow(lowCut / f, 4.0);
        const double rLp4 = std::pow(f / highCut, 4.0);
        double magDb = -10.0 * std::log10(1.0 + rHp4) - 10.0 * std::log10(1.0 + rLp4);

        const double tiltShape = (f * f - 950.0 * 950.0) / (f * f + 950.0 * 950.0);
        magDb += 0.82 * tiltDb * tiltShape;

        if (preamp == 1)
            magDb += 1.15 / (1.0 + (f / 85.0) * (f / 85.0)) - 1.25 * (f * f) / (f * f + 14800.0 * 14800.0);
        else if (preamp == 2)
            magDb += 1.25 * (f * f) / (f * f + 2800.0 * 2800.0) - 10.0 * std::log10(1.0 + std::pow(34.0 / f, 2.0));

        const double normEq = juce::jlimit(0.02, 0.98, 0.54 + magDb / 26.0);
        const float  pyEq   = plot.getBottom() - static_cast<float>(normEq) * plot.getHeight();

        if (i == 0)
        {
            t60Path.startNewSubPath(px, pyT60);
            t60Fill.startNewSubPath(px, plot.getBottom());
            t60Fill.lineTo(px, pyT60);
            eqPath.startNewSubPath(px, pyEq);
        }
        else
        {
            t60Path.lineTo(px, pyT60);
            t60Fill.lineTo(px, pyT60);
            eqPath.lineTo(px, pyEq);
        }
    }
    t60Fill.lineTo(plot.getRight(), plot.getBottom());
    t60Fill.closeSubPath();

    const juce::Colour rtCol = isFrozen ? Palette::kCryoIce : Palette::kDamperSage;
    juce::ColourGradient fillGrad(rtCol.withAlpha(0.18f * alpha), plot.getX(), plot.getY(),
                                  rtCol.withAlpha(0.01f * alpha), plot.getX(), plot.getBottom(), false);
    g.setGradientFill(fillGrad);
    g.fillPath(t60Fill);

    g.setColour(rtCol.withAlpha(0.24f * alpha));
    g.strokePath(t60Path, juce::PathStrokeType(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(rtCol.withAlpha(0.96f * alpha));
    g.strokePath(t60Path, juce::PathStrokeType(1.85f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(Palette::kTungstenGold.withAlpha(0.22f * alpha));
    g.strokePath(eqPath, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Palette::kTungstenGold.withAlpha(0.96f * alpha));
    g.strokePath(eqPath, juce::PathStrokeType(1.65f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Top Legend, Calibrated Left (s) / Right (dB) Y-Axis Scales & Bottom Frequency Labels
    g.setFont(juce::FontOptions(8.4f, juce::Font::bold));
    g.setColour(rtCol.withAlpha(alpha));
    g.drawText("RT60(f)", static_cast<int>(screen.getX() + 8.0f), static_cast<int>(screen.getY() + 2.0f), 46, 13, juce::Justification::centredLeft);

    g.setColour(Palette::kTungstenGold.withAlpha(alpha));
    const char* preTag = (preamp == 1) ? "+ TONE [V54]" : (preamp == 2) ? "+ TONE [162]" : "+ TONE [CLN]";
    g.drawText(preTag, static_cast<int>(screen.getX() + 54.0f), static_cast<int>(screen.getY() + 2.0f), 115, 13, juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(7.5f, juce::Font::bold));
    g.setColour(rtCol.withAlpha(0.75f * alpha));
    const juce::String topSec = isFrozen ? "INF" : (juce::String(juce::roundToInt(maxPlotT)) + "s");
    g.drawText(topSec, static_cast<int>(screen.getX() + 2.0f), static_cast<int>(plot.getY() - 3.0f), 22, 10, juce::Justification::centredRight);
    g.drawText("1s",   static_cast<int>(screen.getX() + 2.0f), static_cast<int>(plot.getCentreY() - 2.0f), 22, 10, juce::Justification::centredRight);
    g.drawText("0s",   static_cast<int>(screen.getX() + 2.0f), static_cast<int>(plot.getBottom() - 8.0f), 22, 10, juce::Justification::centredRight);

    g.setColour(Palette::kTungstenGold.withAlpha(0.75f * alpha));
    g.drawText("+6",  static_cast<int>(plot.getRight() + 2.0f), static_cast<int>(plot.getY() + 2.0f), 22, 10, juce::Justification::centredLeft);
    g.drawText("0dB", static_cast<int>(plot.getRight() + 2.0f), static_cast<int>(plot.getY() + plot.getHeight() * 0.46f - 5.0f), 23, 10, juce::Justification::centredLeft);
    g.drawText("-12", static_cast<int>(plot.getRight() + 2.0f), static_cast<int>(plot.getBottom() - 9.0f), 22, 10, juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(7.8f, juce::Font::bold));
    g.setColour(Palette::kTextMuted.withAlpha(alpha));
    g.drawText("100", static_cast<int>(freqToX(100.0) - 14.0f),   static_cast<int>(plot.getBottom() + 1.0f), 28, 12, juce::Justification::centred);
    g.drawText("250", static_cast<int>(freqToX(250.0) - 14.0f),   static_cast<int>(plot.getBottom() + 1.0f), 28, 12, juce::Justification::centred);
    g.drawText("1k",  static_cast<int>(freqToX(1000.0) - 12.0f),  static_cast<int>(plot.getBottom() + 1.0f), 24, 12, juce::Justification::centred);
    g.drawText("4k",  static_cast<int>(freqToX(4000.0) - 12.0f),  static_cast<int>(plot.getBottom() + 1.0f), 24, 12, juce::Justification::centred);
    g.drawText("10k", static_cast<int>(freqToX(10000.0) - 14.0f), static_cast<int>(plot.getBottom() + 1.0f), 28, 12, juce::Justification::centred);
}

void TeppanyakiAudioProcessorEditor::drawDamperMotorAndCurveWindow(juce::Graphics& g, juce::Rectangle<int> bounds) const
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
    if (curveBlend_ < 0.98f)
    {
        const float mechAlpha = 1.0f - curveBlend_;
        const float gapNorm = juce::jlimit(0.0f, 1.0f, smoothGapMm_ / 30.4f);
        const float trackX0 = r.getX() + r.getWidth() * 0.425f;
        const float trackX1 = r.getX() + r.getWidth() * 0.735f;
        const float carrX   = trackX0 + gapNorm * (trackX1 - trackX0);
        const float carrY   = r.getY() + r.getHeight() * 0.49f;

        const bool frozen  = latestSnap_.isFrozen;
        const bool clamped = (!frozen && smoothGapMm_ <= 0.15f);
        const juce::Colour markerCol = frozen  ? Palette::kCryoIce
                                     : clamped ? Palette::kTeppanHot
                                               : Palette::kDamperSage;

        g.setColour(markerCol.withAlpha(0.30f * mechAlpha));
        g.fillRoundedRectangle(carrX - 5.0f, carrY - 15.0f, 10.0f, 30.0f, 2.5f);
        g.setColour(markerCol.withAlpha(mechAlpha));
        g.drawLine(carrX, carrY - 14.0f, carrX, carrY + 14.0f, 2.0f);

        // 2. Dynamic Faceted Jewel Pilot Lamp Glow on Right
        {
            juce::Graphics::ScopedSaveState clipLamp(g);
            g.reduceClipRegion(bounds.reduced(2));
            const float lampX = r.getX() + r.getWidth() * 0.846f;
            const float lampY = r.getY() + r.getHeight() * 0.500f;
            const float lampR = 32.0f;
            const float lampAlpha = (clamped || frozen ? 0.76f : juce::jlimit(0.14f, 0.62f, 0.18f + smoothNeedlePct_ * 0.006f)) * mechAlpha;
            const juce::Colour lampCol = frozen  ? Palette::kCryoIce
                                       : clamped ? juce::Colour(0xffff2e17)
                                                 : juce::Colour(0xffff8a2b);

            juce::ColourGradient jewelGlow(lampCol.withAlpha(lampAlpha), lampX, lampY,
                                           lampCol.withAlpha(0.0f), lampX + lampR, lampY, true);
            jewelGlow.addColour(0.38, lampCol.withAlpha(lampAlpha * 0.42f));
            g.setGradientFill(jewelGlow);
            g.fillEllipse(lampX - lampR, lampY - lampR, lampR * 2.0f, lampR * 2.0f);
        }

        // 3. Recessed Smoked-Glass Millimeter / Cryo Telemetry Strip
        const auto strip = juce::Rectangle<float>(r.getX() + 34.0f, r.getBottom() - 20.0f, r.getWidth() - 68.0f, 15.0f);
        g.setColour(Palette::kSmokedGlass.withMultipliedAlpha(mechAlpha));
        g.fillRoundedRectangle(strip, 3.0f);
        g.setColour((frozen ? Palette::kCryoIce : Palette::kBezelBrass).withAlpha(0.55f * mechAlpha));
        g.drawRoundedRectangle(strip, 3.0f, 0.85f);

        g.setFont(juce::FontOptions(9.3f, juce::Font::bold));
        g.setColour(markerCol.withAlpha(mechAlpha));
        const juce::String gapTxt = frozen  ? "CRYO FREEZE HOLD [0.0 LOSS SUSTAIN]"
                                  : clamped ? "DAMPER GAP: 0.0 mm [FELT CLAMPED]"
                                            : ("MOTORIZED PAD GAP: " + juce::String(smoothGapMm_, 1) + " mm");
        g.drawText(gapTxt, strip.toNearestInt(), juce::Justification::centred, false);
    }

    // 4. Auto-Peeking / Pinned Dual-Trace RT60(f) & Tone EQ Broadcast Analyzer
    if (curveBlend_ > 0.02f)
        drawDualTraceAnalyzerOverlay(g, r, curveBlend_);
}

void TeppanyakiAudioProcessorEditor::drawTopologyStrip(juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    const auto r = bounds.toFloat();
    g.setColour(Palette::kCardBg);
    g.fillRoundedRectangle(r, 5.0f);
    g.setColour(Palette::kBezelBrass.withAlpha(0.55f));
    g.drawRoundedRectangle(r.reduced(0.5f), 5.0f, 1.0f);

    const float ledCx = r.getRight() - 13.0f;
    const float ledCy = r.getBottom() - 12.5f;
    const bool asleep = latestSnap_.isSleeping;
    const juce::Colour ledCol = latestSnap_.isFrozen ? Palette::kCryoIce
                              : asleep               ? Palette::kDamperSage
                                                     : Palette::kTeppanEmber;

    g.setColour(ledCol.withAlpha(0.28f));
    g.fillEllipse(ledCx - 5.5f, ledCy - 5.5f, 11.0f, 11.0f);
    g.setColour(ledCol);
    g.fillEllipse(ledCx - 3.0f, ledCy - 3.0f, 6.0f, 6.0f);
}

void TeppanyakiAudioProcessorEditor::paintCanvas(juce::Graphics& g)
{
    if (chassisImg_.isValid())
        g.drawImageAt(chassisImg_, 0, 0);
    else
        g.fillAll(Palette::kChassisEnamel);

    // Top Master Broadcast Console Bar
    const auto hdr = headerBounds_.toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.50f));
    g.fillRoundedRectangle(hdr.translated(0.0f, 2.0f), 6.0f);

    juce::ColourGradient hdrGrad(Palette::kCardHeader, hdr.getX(), hdr.getY(),
                                 Palette::kCardBgBottom, hdr.getX(), hdr.getBottom(), false);
    g.setGradientFill(hdrGrad);
    g.fillRoundedRectangle(hdr, 6.0f);
    g.setColour(Palette::kBezelBrass);
    g.drawRoundedRectangle(hdr.reduced(0.5f), 6.0f, 1.25f);

    // Machined Vertical Brass Zone Dividers Across Top Console Bar
    g.setColour(Palette::kBezelBrass.withAlpha(0.42f));
    for (int divX : { 266, 651, 858 })
        g.drawVerticalLine(divX, hdr.getY() + 8.0f, hdr.getBottom() - 8.0f);

    // Zone 1: Engraved Brand Nameplate (TEPPANYAKI v0.0.4)
    g.setColour(Palette::kTeppanEmber);
    g.fillRoundedRectangle(hdr.getX() + 10.0f, hdr.getY() + 10.0f, 4.0f, 30.0f, 2.0f);

    g.setFont(juce::FontOptions(18.2f, juce::Font::bold));
    g.setColour(Palette::kTextPrimary);
    g.drawText("TEPPANYAKI", headerBounds_.getX() + 19, headerBounds_.getY() + 6, 124, 22, juce::Justification::centredLeft);

    const juce::Rectangle<float> verPill(hdr.getX() + 141.0f, hdr.getY() + 9.0f, 40.0f, 15.0f);
    g.setColour(Palette::kTeppanEmber.withAlpha(0.22f));
    g.fillRoundedRectangle(verPill, 3.0f);
    g.setColour(Palette::kTeppanEmber.withAlpha(0.82f));
    g.drawRoundedRectangle(verPill, 3.0f, 0.9f);
    g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
    g.setColour(Palette::kTungstenGold);
    g.drawText("v0.0.4", verPill.toNearestInt(), juce::Justification::centred, false);

    g.setFont(juce::FontOptions(8.3f, juce::Font::bold));
    g.setColour(Palette::kBezelBrassHi);
    g.drawText("KIRCHHOFF-LOVE & VON KARMAN PLATE", headerBounds_.getX() + 19, headerBounds_.getY() + 27, 170, 14, juce::Justification::centredLeft);

    // Zone 4: Wide Calibrated Peak-Hold Broadcast Meter Bridge
    drawBroadcastMeterBridge(g, meterBounds_);

    // Recessed Smoked-Glass Two-Line Signal Manual Hardware Inspector Strip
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
            const juce::Rectangle<float> valPill(ins.getRight() - 124.0f, ins.getY() + 6.0f, 115.0f, 17.0f);
            g.setColour(juce::Colour(0xff1c2320));
            g.fillRoundedRectangle(valPill, 3.5f);
            g.setColour(infoAccent_.withAlpha(0.58f));
            g.drawRoundedRectangle(valPill, 3.5f, 0.9f);
            g.setColour(infoAccent_);
            g.setFont(juce::FontOptions(9.8f, juce::Font::bold));
            g.drawText(infoValueBadge_, valPill.toNearestInt(), juce::Justification::centred, false);
        }

        g.setFont(juce::FontOptions(10.4f));
        g.setColour(Palette::kTextSecondary);
        g.drawText(infoDetail_,
                   juce::Rectangle<float>(ins.getX() + 11.0f, ins.getY() + 25.0f,
                                          ins.getWidth() - 22.0f, 18.0f).toNearestInt(),
                   juce::Justification::centredLeft, false);
    }

    // Right Hardware Telemetry Tower
    drawAnalogStrainMeter(g, strainMeterBounds_);
    drawDamperMotorAndCurveWindow(g, motorWindowBounds_);
    drawTopologyStrip(g, topologyStripBounds_);

    // Bottom 4 Symmetrical Riveted Brushed-Anodized Sub-Plates
    drawSubplateCard(g, card1Bounds_, "1. METALLURGY", Palette::kSteelCyan);
    drawSubplateCard(g, card2Bounds_, "2. DECAY & SIZZLE", Palette::kDamperSage);
    drawSubplateCard(g, card3Bounds_, "3. TONE & PREAMP", Palette::kTeppanEmber);
    drawSubplateCard(g, card4Bounds_, "4. DYNAMICS & MIX", Palette::kTungstenGold);

    drawKnobSubCaptions(g);
    drawDecayTelemetryPill(g, card2Bounds_);
    drawDynamicsTelemetryPill(g, dynPillBounds_);
}

void TeppanyakiAudioProcessorEditor::paintCanvasOverlay(juce::Graphics& g)
{
    if (showGuideOverlay_)
        drawSignalGuideOverlay(g, canvas_.getLocalBounds().toFloat().reduced(78.0f, 32.0f));
}

void TeppanyakiAudioProcessorEditor::handleCanvasMouseDown(const juce::MouseEvent& e)
{
    if (showGuideOverlay_)
    {
        showGuideOverlay_ = false;
        guideBtn_.setToggleState(false, juce::dontSendNotification);
        canvas_.repaint();
        return;
    }

    if (meterBounds_.contains(e.getPosition()))
    {
        audioProcessor_.clearOutputClip();
        canvas_.repaint(meterBounds_);
        return;
    }

    // Clicking inside the Damper/Curve glass window toggles pinned curve mode seamlessly
    if (motorWindowBounds_.contains(e.getPosition())
        && !mechViewBtn_.getBounds().contains(e.getPosition())
        && !curveViewBtn_.getBounds().contains(e.getPosition()))
    {
        curveViewPinned_ = !curveViewPinned_;
        if (!curveViewPinned_)
            curvePeekFrames_ = 0;
        syncModeButtons();
        canvas_.repaint(motorWindowBounds_);
    }
}

void TeppanyakiAudioProcessorEditor::drawSignalGuideOverlay(juce::Graphics& g, juce::Rectangle<float> box) const
{
    g.setColour(juce::Colours::black.withAlpha(0.82f));
    g.fillAll();

    g.setColour(juce::Colour(0xff181e1b));
    g.fillRoundedRectangle(box, 8.0f);
    g.setColour(Palette::kBezelBrassHi);
    g.drawRoundedRectangle(box, 8.0f, 1.8f);

    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.setColour(Palette::kTextPrimary);
    g.drawText("TEPPANYAKI v0.0.4 -- HARDWARE CONSOLE, PHYSICS & WORKFLOW GUIDE",
               juce::Rectangle<float>(box.getX() + 24.0f, box.getY() + 16.0f, box.getWidth() - 270.0f, 24.0f).toNearestInt(),
               juce::Justification::centredLeft);

    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.setColour(Palette::kBezelBrassHi);
    g.drawText("[CLICK ANYWHERE OR ? TO CLOSE]",
               juce::Rectangle<float>(box.getRight() - 255.0f, box.getY() + 16.0f, 231.0f, 24.0f).toNearestInt(),
               juce::Justification::centredRight);

    g.setColour(Palette::kBezelBrass.withAlpha(0.55f));
    g.drawHorizontalLine(static_cast<int>(box.getY() + 48.0f), box.getX() + 20.0f, box.getRight() - 20.0f);

    const float flowY = box.getY() + 66.0f;
    static constexpr std::array<const char*, 5> kStages = {{
        "1. DUAL-TAP PRE-DELAY,\n12dB LOW CUT & BLOOM",
        "2. L1 2D KIRCHHOFF +\nMAXWELL-DEBYE BASS",
        "3. VON KARMAN SIZZLE\n& 8x8 DISPERSIVE FDN",
        "4. PIEZO TILT, V54/162\nPREAMP & 12dB HI CUT",
        "5. AUTO-DUCK, WIDTH\n& 0.0 dB UNITY MIX"
    }};
    const std::array<juce::Colour, 5> kCols = {{
        Palette::kTungstenGold, Palette::kDamperSage, Palette::kTeppanEmber, Palette::kSteelCyan, Palette::kTungstenGold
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
        g.setFont(juce::FontOptions(9.8f, juce::Font::bold));
        g.setColour(Palette::kTextPrimary);
        g.drawFittedText(kStages[i], sr.toNearestInt().reduced(6), juce::Justification::centred, 2);
    }

    const int leftX  = static_cast<int>(box.getX() + 26.0f);
    const int rightX = static_cast<int>(box.getCentreX() + 14.0f);
    const int colW   = static_cast<int>(box.getWidth() * 0.5f - 40.0f);
    int ty = static_cast<int>(flowY + 80.0f);

    auto drawBlock = [&](int cx, int cy, const char* head, juce::Colour col, const char* body)
    {
        g.setFont(juce::FontOptions(11.4f, juce::Font::bold));
        g.setColour(col);
        g.drawText(head, cx, cy, colW, 18, juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(10.6f));
        g.setColour(Palette::kTextSecondary);
        g.drawFittedText(body, cx, cy + 20, colW, 70, juce::Justification::topLeft, 4);
    };

    drawBlock(leftX, ty, "3-DOF REVERB TIME & MAXWELL-DEBYE BASS FIELD", Palette::kDamperSage,
              "DECAY sets 1 kHz RT60 (0.15 - 20 s). BASS x couples a C1-smooth 250 Hz viscoelastic PDE relaxation field so bass clears faster (<1.0x for tight vocals/snares) or blooms longer (>1.0x). HI DAMP shapes porous felt treble absorption.");
    drawBlock(rightX, ty, "ABBEY / EMT TONE STRIP & V54 TUBE / 162 FET", Palette::kTeppanEmber,
              "12 dB/oct TPT Low & High Cuts frame a hybrid Piezo Velocity/Curvature + 950 Hz Baxandall TILT. Crossfade click-free between CLEAN piezo buffer, 1957 V54 Vacuum Tube + Haufe Iron warmth, or 1967 162 Class-A FET snap.");

    ty += 104;
    drawBlock(leftX, ty, "3D LIQUID-METAL ARENA, RAYS & CRYO FREEZE", Palette::kCryoIce,
              "Hover or drag [DRV L], [DRV R], [L], or [R] on the sheet to inspect live dispersive bending-wave ray paths (ms). Engage [CRYO FREEZE] for zero-loss infinite sustain while scanning L/R pickups across standing waves!");
    drawBlock(rightX, ty, "PRECISION DIALS, CLICK-TO-TYPE & CONSOLE ZOOM", Palette::kTungstenGold,
              "Click any smoked-glass value box to type exact settings, Shift-drag for 10x fine precision, double-click dials to snap to brass default detents, and scale the console from 80% to 140% via the header menu or corner grip.");
}
