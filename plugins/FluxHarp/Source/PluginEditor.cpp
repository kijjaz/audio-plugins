#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    using namespace FluxHarpUI;

    bool presetMatchesCategory(const std::string& name, int catIdx)
    {
        switch (catIdx)
        {
            case 0: return true;
            case 1: return name.find("[TINE]") != std::string::npos;
            case 2: return name.find("[REED]") != std::string::npos;
            case 3: return name.find("[CLAV]") != std::string::npos || name.find("[WIRE]") != std::string::npos;
            case 4: return name.find("[MALLET]") != std::string::npos || name.find("[PLUCK]") != std::string::npos;
            case 5: return name.find("[FM/DX]") != std::string::npos;
            case 6: return name.find("[GLASS]") != std::string::npos || name.find("[BOW]") != std::string::npos;
            case 7: return name.find("[FANTASY]") != std::string::npos
                        || name.find("[MIC]") != std::string::npos
                        || name.find("[LO-FI]") != std::string::npos
                        || name.find("[REF]") != std::string::npos;
            default: return true;
        }
    }

    class SignalGuideModalOverlay : public juce::Component
    {
    public:
        std::function<void(juce::Graphics&, juce::Rectangle<float>)> onPaint;
        std::function<void()> onDismiss;

        void paint(juce::Graphics& g) override
        {
            if (onPaint)
                onPaint(g, getLocalBounds().toFloat());
        }

        void mouseDown(const juce::MouseEvent&) override
        {
            if (onDismiss)
                onDismiss();
        }
    };
} // namespace

FluxHarpAudioProcessorEditor::FluxHarpAudioProcessorEditor(FluxHarpAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor_(p),
      visualizer_(p.getEngine())
{
    setLookAndFeel(&lookAndFeel_);
    tooltipWindow_.setLookAndFeel(&lookAndFeel_);
    setWantsKeyboardFocus(true);

    chassisImage_ = juce::ImageCache::getFromMemory(BinaryData::fluxharp_walnut_rust_chassis_jpg,
                                                    BinaryData::fluxharp_walnut_rust_chassis_jpgSize);

    addAndMakeVisible(visualizer_);
    registerHelp(visualizer_, "VISUALIZER", Palette::kBellBrassHi,
                 "Physical Anatomy | Harmonics/Inharmonics/PM Analyzer | 88-Key Audition",
                 "Left: live instrument mechanism & waveform. Center: 1f Brass, Harmonics Teal, Inharmonic Rust Diamonds & PM Sidebands. Right: click [PEDAL] to hold notes & click keys (Top=soft pp absorb, Bottom=hard ff bark).");

    auto setupMiniTopLabel = [this](juce::Label& lbl, const juce::String& text) {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setFont(FluxHarpUI::makeFont(9.8f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, Palette::kBellBrassHi);
        addAndMakeVisible(lbl);
    };

    auto setupInlineSubLabel = [this](juce::Label& lbl, const juce::String& text) {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setFont(FluxHarpUI::makeFont(10.2f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, Palette::kParchment);
        addAndMakeVisible(lbl);
    };

    // =========================================================================
    // TOP HEADER BAR: Guide Button, Category Filter Pills, Preset Browser, Width, Output & Panic
    // =========================================================================
    guideBtn_.setColour(juce::TextButton::buttonColourId,  juce::Colour(0xFF332419));
    guideBtn_.setColour(juce::TextButton::textColourOffId, Palette::kBellBrassHi);
    guideBtn_.onClick = [this]() { toggleGuideOverlay(!showGuideOverlay_); };
    addAndMakeVisible(guideBtn_);
    registerHelp(guideBtn_, "SIGNAL GUIDE", Palette::kBellBrassHi,
                 "Interactive Signal-Flow Diagram & Quick Sound Recipes",
                 "Opens a visual map showing how Path A (Physical Resonator + DX PM -> Preamp -> EQ -> Phaser -> Space) and Path B (External Acoustic Mic) combine, plus 6 instant sound-design tips.");

    static const char* kCatLabels[kNumPresetCats] = {
        "ALL", "TINE", "REED", "CLAV", "MALLET", "FM/DX", "GLASS", "MIC"
    };
    static const char* kCatDescs[kNumPresetCats] = {
        "Shows all 52 factory presets across every sound family (all resting at 0.0 dB unity master trim).",
        "Filters to Rhodes Stage 73, Suitcase 88 & LA Dyno-My-Piano cantilever tine electric pianos (01-10).",
        "Filters to Wurlitzer 200A / 140B soldered flat steel reeds & Hohner Pianet sticky-pad reeds (11-17).",
        "Filters to Hohner Clavinet D6 dual-pickup funk strings, Baroque Harpsichord & Yamaha CP-80 Electric Grand (18-25).",
        "Filters to Jazz/Concert Vibraphone, Honduras Rosewood Marimba, Mustel Celesta, Gamelan, Chimes & Kalimba (26-33).",
        "Filters to 1983 DX-7 Dual-Branch FM electric pianos, organ keys & electro-acoustic DX stacks (34-40).",
        "Filters to Zero-Impact Franklin Singing Glass Harmonica bowls & E-Flux continuous magnetic bow pads (41-45).",
        "Filters to Creative Hybrids, Close Room / ASMR Pedal Microphones, Lo-Fi Cassette Tape & Calibration Reference (46-52)."
    };
    for (int c = 0; c < kNumPresetCats; ++c)
    {
        catBtns_[static_cast<size_t>(c)].setButtonText(kCatLabels[c]);
        catBtns_[static_cast<size_t>(c)].onClick = [this, c]() {
            rebuildPresetMenuForCategory(c, c != 0);
        };
        addAndMakeVisible(catBtns_[static_cast<size_t>(c)]);
        registerHelp(catBtns_[static_cast<size_t>(c)], "PRESET FILTER", Palette::kBellBrassHi,
                     juce::String("Filter Presets: ") + kCatLabels[c],
                     kCatDescs[c]);
    }

    lastSyncedProgram_ = audioProcessor_.getCurrentProgram();
    rebuildPresetMenuForCategory(0, false);

    presetBox_.onChange = [this]() {
        int idx = presetBox_.getSelectedId() - 1;
        if (idx >= 0 && idx != audioProcessor_.getCurrentProgram())
        {
            audioProcessor_.loadPreset(idx);
            lastSyncedProgram_ = idx;
            syncMicModeButtons();
            updateDynamicModelLabels(static_cast<int>(*audioProcessor_.getAPVTS().getRawParameterValue("model")));
            updateDependentControlDimming();
        }
    };
    addAndMakeVisible(presetBox_);
    registerHelp(presetBox_, "PRESETS", Palette::kBellBrassHi,
                 "52 Calibrated Factory Presets (0.0 dB Unity Trim)",
                 "Click the category tabs above (TINE, REED, CLAV/WIRE, MALLET, FM/DX, GLASS/BOW, MIC/FX) to filter by instrument family, or use < and > to audition patches.");

    prevPresetBtn_.onClick = [this]() { stepFilteredPreset(-1); };
    nextPresetBtn_.onClick = [this]() { stepFilteredPreset(+1); };
    addAndMakeVisible(prevPresetBtn_);
    addAndMakeVisible(nextPresetBtn_);
    registerHelp(prevPresetBtn_, "PRESETS", Palette::kBellBrassHi, "Previous Preset (<)", "Steps to the previous preset within the selected category filter.");
    registerHelp(nextPresetBtn_, "PRESETS", Palette::kBellBrassHi, "Next Preset (>)",     "Steps to the next preset within the selected category filter.");

    setupMiniTopLabel(a4TuningTopLabel_, "A4 TUNING");
    a4TuningSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    a4TuningSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 20);
    a4TuningSlider_.setDoubleClickReturnValue(true, 440.0);
    a4TuningSlider_.setColour(juce::Slider::trackColourId, Palette::kAmberWalnut);
    a4TuningSlider_.setColour(juce::Slider::thumbColourId, Palette::kAmberWalnutHi);
    addAndMakeVisible(a4TuningSlider_);
    a4TuningAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "a4Tuning", a4TuningSlider_);
    registerHelp(a4TuningSlider_, "TUNING (12-TET)", Palette::kAmberWalnutHi,
                 "A4 Reference Pitch (415.0 - 466.0 Hz, 12-TET Equal Temperament)",
                 "415.0 Hz = Baroque  |  432.0 Hz = Warm Verdi  |  440.0 Hz = Standard (click [440] or double-click)  |  442-443 Hz = Concert Orchestra. Preserved across preset changes!",
                 "a4Tuning");
    registerHelp(a4TuningTopLabel_, "TUNING (12-TET)", Palette::kAmberWalnutHi,
                 "A4 Reference Pitch (415.0 - 466.0 Hz)",
                 "Adjusts global 12-TET concert pitch (double-click slider or click [440] to reset to A4 = 440.0 Hz).", "a4Tuning");

    a4ResetBtn_.onClick = [this]() {
        if (auto* p = audioProcessor_.getAPVTS().getParameter("a4Tuning"))
            p->setValueNotifyingHost(p->convertTo0to1(440.0f));
    };
    addAndMakeVisible(a4ResetBtn_);
    registerHelp(a4ResetBtn_, "TUNING (12-TET)", Palette::kAmberWalnutHi,
                 "Reset A4 Tuning to 440.0 Hz",
                 "One-click snaps A4 Reference Pitch back to standard concert A = 440.0 Hz.");

    setupMiniTopLabel(stereoWidthTopLabel_, "STEREO WIDTH");
    stereoWidthSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    stereoWidthSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 20);
    stereoWidthSlider_.setColour(juce::Slider::trackColourId, Palette::kCopperTeal);
    stereoWidthSlider_.setColour(juce::Slider::thumbColourId, Palette::kCopperTealHi);
    addAndMakeVisible(stereoWidthSlider_);
    stereoWidthAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "stereoWidth", stereoWidthSlider_);
    registerHelp(stereoWidthSlider_, "MASTER OUT", Palette::kCopperTealHi,
                 "Master Stereo Harp Width",
                 "Left (0%) = Authentic Vintage Mono  |  Center (100%) = Natural Stereo Harp  |  Right (150%) = Wide Cinema Stage.",
                 "stereoWidth");
    registerHelp(stereoWidthTopLabel_, "MASTER OUT", Palette::kCopperTealHi,
                 "Master Stereo Harp Width",
                 "Left (0%) = Pure Mono  |  100% = Natural Stereo  |  Right (150%) = Wide Stage.", "stereoWidth");

    setupMiniTopLabel(masterTrimTopLabel_, "OUTPUT");
    masterTrimSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    masterTrimSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 20);
    masterTrimSlider_.setDoubleClickReturnValue(true, 0.0);
    masterTrimSlider_.setColour(juce::Slider::trackColourId, Palette::kBellBrass);
    masterTrimSlider_.setColour(juce::Slider::thumbColourId, Palette::kBellBrassHi);
    addAndMakeVisible(masterTrimSlider_);
    masterTrimAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "masterTrim", masterTrimSlider_);
    registerHelp(masterTrimSlider_, "MASTER OUT", Palette::kBellBrassHi,
                 "Master Output Trim (+/- 12 dB)",
                 "Clean final output level (all 52 presets stay < 0 dBFS even on strong ff cluster chords at 0.0 dB!). With CLIP: OFF, 32-bit float DAW signal stays 100% linear.",
                 "masterTrim");
    registerHelp(masterTrimTopLabel_, "MASTER OUT", Palette::kBellBrassHi,
                 "Master Output Trim", "Clean final output volume (+/- 12 dB). All factory presets rest at 0.0 dB.", "masterTrim");

    softClipBtn_.setClickingTogglesState(true);
    addAndMakeVisible(softClipBtn_);
    softClipAttach_ = std::make_unique<ButtonAttachment>(audioProcessor_.getAPVTS(), "outputClip", softClipBtn_);
    registerHelp(softClipBtn_, "MASTER OUT", Palette::kTubeEmberHi,
                 "Master Output Soft Ceiling (OFF = 100% Transparent Float)",
                 "CLIP: OFF (Default) = 100% transparent linear floating-point DAW output (no tanh limiting!). CLIP: SOFT = engages a gentle 0.95 tanh safety ceiling if boosting heavily in Standalone mode.",
                 "outputClip");

    panicBtn_.setColour(juce::TextButton::buttonColourId,  juce::Colour(0xFF3A1D16));
    panicBtn_.setColour(juce::TextButton::textColourOffId, Palette::kIvory);
    panicBtn_.onClick = [this]() {
        audioProcessor_.getEngine().allNotesOff();
        visualizer_.repaint();
    };
    addAndMakeVisible(panicBtn_);
    registerHelp(panicBtn_, "MIDI PANIC", Palette::kTubeEmberHi,
                 "All Notes Off & Sustain Reset",
                 "Immediately mutes all ringing voices and releases the sustain pedal if a MIDI controller ever drops a note-off event.");

    // =========================================================================
    // RIBBON LEFT: DUAL-BRANCH PM / DX TONE & BELL LAYER (Blued-Steel Accent)
    // =========================================================================
    setupInlineSubLabel(pmRatioInlineLabel_, "RATIO:");
    pmRatioBox_.addItemList({
        "1:1 Warm Organ",
        "1:2 Tine Octave",
        "1:3 Woody Fifth",
        "1:4 Glass Bell",
        "1:7 Classic DX",
        "1:11 Sparkle",
        "1:14 E.Piano 1",
        "1:3.5 Gong Bell"
    }, 1);
    addAndMakeVisible(pmRatioBox_);
    pmRatioAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "pmRatio", pmRatioBox_);
    registerHelp(pmRatioBox_, "PM / DX LAYER", Palette::kBluedSteelHi,
                 "Phase-Modulation C:M Ratio (+ Parallel 1:1 DX Body)",
                 "1:1 = Warm Organ, 1:2 = Octave, 1:3 = Hollow Square, 1:4 = Glass Bell, 1:7/1:11/1:14 = 1983 DX7 Crystal Tine + Warm 1:1 Body, 1:3.5 = Metallic Gong. (Raise PM MIX > 0% to hear!)",
                 "pmRatio");

    setupInlineSubLabel(pmMixInlineLabel_, "PM MIX:");
    pmMixSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    pmMixSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 20);
    pmMixSlider_.setColour(juce::Slider::trackColourId, Palette::kBluedSteel);
    pmMixSlider_.setColour(juce::Slider::thumbColourId, Palette::kBluedSteelHi);
    addAndMakeVisible(pmMixSlider_);
    pmMixAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pmMix", pmMixSlider_);
    registerHelp(pmMixSlider_, "PM / DX LAYER", Palette::kBluedSteelHi,
                 "Phase-Modulation (FM-Style) Layer Blend",
                 "Left (0%) = 100% Pure Physical Instrument  |  35-60% = Lush LA Studio Physical + DX7 Stack  |  Right (100%) = Pure Dual-Branch DX FM Synthesizer.",
                 "pmMix");
    registerHelp(pmMixInlineLabel_, "PM / DX LAYER", Palette::kBluedSteelHi,
                 "Phase-Modulation Layer Blend", "Blends the Dual-Branch DX Phase-Modulation synth (0% to 100%) with the active physical model.", "pmMix");

    setupInlineSubLabel(pmIndexInlineLabel_, "PM BITE:");
    pmIndexSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    pmIndexSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 20);
    pmIndexSlider_.setColour(juce::Slider::trackColourId, Palette::kBluedSteel);
    pmIndexSlider_.setColour(juce::Slider::thumbColourId, Palette::kBluedSteelHi);
    addAndMakeVisible(pmIndexSlider_);
    pmIndexAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pmIndex", pmIndexSlider_);
    registerHelp(pmIndexSlider_, "PM / DX LAYER", Palette::kBluedSteelHi,
                 "PM Modulation Index / Digital Bell Bite",
                 "Left (0%) = Pure Sine Warmth  |  Right (100%) = Crisp Metallic Bessel Sidebands (shown in Blued-Steel on the center analyzer; decays with BELL DECAY).",
                 "pmIndex");
    registerHelp(pmIndexInlineLabel_, "PM / DX LAYER", Palette::kBluedSteelHi,
                 "PM Modulation Index / Bite", "Controls Phase-Modulation brightness and upper sideband richness.", "pmIndex");

    // =========================================================================
    // RIBBON RIGHT: MASTER TOUCH CURVE & 4-WAY VELOCITY MATRIX (Oxide-Rust Accent)
    // =========================================================================
    touchBox_.addItemList({
        "Curve: Light",
        "Curve: Natural",
        "Curve: Heavy 88",
        "Curve: Delicate",
        "Curve: Firm Bark"
    }, 1);
    addAndMakeVisible(touchBox_);
    touchAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "velCurve", touchBox_);
    registerHelp(touchBox_, "TOUCH MATRIX", Palette::kOxideRustHi,
                 "Master MIDI Keyboard Velocity Feel Curve",
                 "Shapes your keyboard's raw velocity curve first: 'Delicate' expands soft pp nuance, 'Heavy 88' suits weighted actions, 'Natural' is linear, and 'Firm Bark' digs into growl easily.",
                 "velCurve");

    auto setupVelBar = [this](juce::Slider& sl, juce::Label& lbl, const juce::String& title,
                              const juce::String& paramId, const juce::String& helpTitle, const juce::String& helpDesc)
    {
        lbl.setText(title, juce::dontSendNotification);
        lbl.setFont(FluxHarpUI::makeFont(9.1f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, Palette::kParchment);
        lbl.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(lbl);

        sl.setSliderStyle(juce::Slider::LinearBar);
        sl.setColour(juce::Slider::trackColourId, Palette::kOxideRust.withAlpha(0.75f));
        sl.setColour(juce::Slider::textBoxTextColourId, Palette::kIvory);
        addAndMakeVisible(sl);

        registerHelp(sl,  "TOUCH MATRIX", Palette::kOxideRustHi, helpTitle, helpDesc, paramId);
        registerHelp(lbl, "TOUCH MATRIX", Palette::kOxideRustHi, helpTitle, helpDesc, paramId);
    };

    setupVelBar(velLevelSlider_, velLevelLabel_, "VEL > LEVEL", "velToLevel",
                "Velocity -> Note Volume & Momentum",
                "100% = Full acoustic pp-to-ff dynamic range  |  0% = Fixed terrace volume at every velocity (authentic Harpsichord, Jazz Organ & Clavinet consistency!).");
    setupVelBar(velToneSlider_, velToneLabel_, "VEL > TONE", "velToTone",
                "Velocity -> Touch Bloom, Bark & PM Bite",
                "100% = Soft hits stay airy while hard hits bark & bite  |  0% = Warm, full-bodied tone and steady bark regardless of how softly you play.");
    setupVelBar(velBellSlider_, velBellLabel_, "VEL > BELL", "velToBell",
                "Velocity -> Upper Bell Chime & Overtones",
                "100% = Mellow dark pp that sparkles brightly on ff accents  |  0% = Even bell overtone shimmer across soft and loud playing.");
    setupVelBar(velActionSlider_, velActionLabel_, "VEL > ACTION", "velToAction",
                "Velocity -> Key-On Wood, Mallet & Tangent Click",
                "100% = Whisper-quiet mechanics on soft touches, punchy thud on ff  |  0% = Steady mechanical attack presence on every note.");

    velLevelAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "velToLevel",  velLevelSlider_);
    velToneAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "velToTone",   velToneSlider_);
    velBellAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "velToBell",   velBellSlider_);
    velActionAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "velToAction", velActionSlider_);

    // =========================================================================
    // CARD 1: RESONATOR, PICKUP & BELL (Bell-Brass Knobs)
    // =========================================================================
    modelBox_.addItemList({
        "Tine: Iron Fork (73 Stage)",
        "Tine: Bell Dyno (LA Studio)",
        "Reed: Amber 200A (Solder)",
        "Reed: Velvet 140B (Vintage)",
        "Hybrid: Dual Flux (Billet)",
        "Pluck: Sticky Pad (Pianet)",
        "Clav: Clav-Tine (Tangent Bar)",
        "Mallet: Glass Celeste (Alloy)",
        "Wire: Electric Grand (CP-80)",
        "FM-Tine: Crystal FM-Flux",
        "Pluck: Kalimba Gourd & Buzz",
        "Bow: E-Flux Magnetic Sustain",
        "Mallet: Vibraphone (Motor)",
        "Mallet: Rosewood Marimba",
        "Clav: Clavinet String (D6)",
        "Glass: Singing Harmonica"
    }, 1);
    addAndMakeVisible(modelBox_);
    modelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "model", modelBox_);
    registerHelp(modelBox_, "1. RESONATOR", Palette::kBellBrassHi,
                 "Physical Resonator Model (16 Instrument Architectures)",
                 "Changes the vibrating physics AND updates the left anatomy diagram & multi-role knob labels: Tines, Soldered Reeds, Dual-Pickup D6 String, CP-80 Wire, f0-Tube Vibe/Marimba/Celesta, Kalimba, Bow & Rubbed Glass!",
                 "model");

    pickupBox_.addItemList({
        "Pickup: Matched (Auto)",
        "Pickup: Alnico V Coil",
        "Pickup: Dyno FET Split",
        "Pickup: 150V Slot Comb",
        "Pickup: 140B Tube Comb",
        "Pickup: Optical Shutter",
        "Pickup: Piezo Bridge"
    }, 1);
    addAndMakeVisible(pickupBox_);
    pickupAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "pickupModel", pickupBox_);
    registerHelp(pickupBox_, "1. RESONATOR", Palette::kBellBrassHi,
                 "Transducer / Radiation Path",
                 "'Matched (Auto)' uses each instrument's authentic transduction (e.g. clean acoustic tubes on Vibe/Marimba, dual coils on Clav D6, 150V slot on 200A), or override with any coil/comb/piezo for electro-acoustic hybrids!",
                 "pickupModel");

    setupKnob(pickupDistanceSlider_, pickupDistanceLabel_, "PICKUP GAP", "pickupDistance", Palette::kBellBrass, "1. RESONATOR",
              "Pickup Gap / Vibraphone 5.6 Hz Motor Fan Depth",
              "On Tines/Reeds: Left (0.4 mm) = Chewy Bark & 200A Slot Rasp  |  Right (3.0 mm) = Clean Clarity. On Vibraphone: Left = Full 5.6 Hz Jazz Butterfly Motor Shimmer  |  Right (3.0 mm) = Motor Fans Off (Still Concert Vibe)!");
    setupKnob(pickupSymmetrySlider_, pickupSymmetryLabel_, "BODY / OCT", "pickupSymmetry", Palette::kBellBrass, "1. RESONATOR",
              "Pickup Symmetry / Clavinet D6 Dual-Pickup C & D Phase",
              "On Tines/Reeds: Left (0%) = Hollow 2f Octave Bark  |  Right (100%) = Deep 1f Fundamental. On Clavinet D6: Left (0%) = Out-of-Phase Nasal Funk (C-D)  |  34% = Bridge D Bite  |  Right (100%) = Full Dual-Coil (C+D)!");
    setupKnob(coilInductanceSlider_, coilInductanceLabel_, "WARMTH", "coilInductance", Palette::kBellBrass, "1. RESONATOR",
              "Pickup Coil Inductance & High-Overtone Damping",
              "Left (0%) = Open Wideband Studio Sparkle  |  Right (100%) = Warm Vintage High-Frequency Roll-Off (watch the glowing filter curve in the center analyzer!).");
    setupKnob(chimeLevelSlider_, chimeLevelLabel_, "BELL CHIME", "chimeLevel", Palette::kBellBrass, "1. RESONATOR",
              "Upper Overtone & Metallic Bell Chime Level",
              "Left (0%) = Dry Mellow Fundamental Focus  |  Right (100%) = Sparkling Tine Tink, String Harmonics, Mallet Ring, or Kalimba Mbira Buzz.");
    setupKnob(bellDecaySlider_, bellDecayLabel_, "BELL DECAY", "bellDecay", Palette::kBellBrass, "1. RESONATOR",
              "Independent Bell & Overtone Decay Time (10 ms - 6.0 s)",
              "Left (10-35 ms) = Dry Woody Neo-Soul & Marimba Knock  |  Mid (140-300 ms) = Classic Tine 'Tink'  |  Right (1.5-6.0 s) = Long Vibraphone, Gamelan, Chime & DX Bell Shimmer!");

    pickupDistanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupDistance", pickupDistanceSlider_);
    pickupSymmetryAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pickupSymmetry", pickupSymmetrySlider_);
    coilInductanceAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "coilInductance", coilInductanceSlider_);
    chimeLevelAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "chimeLevel",     chimeLevelSlider_);
    bellDecayAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bellDecay",      bellDecaySlider_);

    auto basePickupDistText = pickupDistanceSlider_.textFromValueFunction;
    pickupDistanceSlider_.textFromValueFunction = [this, basePickupDistText](double val) -> juce::String {
        const auto m = static_cast<FluxHarpDSP::TransducerModel>(
            juce::jlimit(0, 15, static_cast<int>(std::round(audioProcessor_.getAPVTS().getRawParameterValue("model")->load()))));
        if (m == FluxHarpDSP::TransducerModel::VibraphoneBar)
        {
            int fanPct = static_cast<int>(std::round(std::max(0.0, 1.0 - 1.05 * val) * 100.0));
            return (fanPct <= 0) ? juce::String("Still") : (juce::String(fanPct) + "% Fan");
        }
        if (m == FluxHarpDSP::TransducerModel::RosewoodMarimba
         || m == FluxHarpDSP::TransducerModel::GlassCeleste
         || m == FluxHarpDSP::TransducerModel::GlassHarmonica
         || m == FluxHarpDSP::TransducerModel::MagneticBow)
        {
            int focusPct = static_cast<int>(std::round((1.0 - val) * 100.0));
            return juce::String(focusPct) + "% Foc";
        }
        return basePickupDistText ? basePickupDistText(val) : juce::String(0.4 + 2.6 * val, 1) + " mm";
    };

    auto basePickupSymText = pickupSymmetrySlider_.textFromValueFunction;
    pickupSymmetrySlider_.textFromValueFunction = [this, basePickupSymText](double val) -> juce::String {
        const auto m = static_cast<FluxHarpDSP::TransducerModel>(
            juce::jlimit(0, 15, static_cast<int>(std::round(audioProcessor_.getAPVTS().getRawParameterValue("model")->load()))));
        if (m == FluxHarpDSP::TransducerModel::ClavinetString)
        {
            if (val < 0.28)
            {
                int outPct = static_cast<int>(std::round(((0.34 - val) / 0.34) * 100.0));
                return "C-D " + juce::String(juce::jlimit(0, 100, outPct)) + "%";
            }
            if (val <= 0.40)
                return "D Bridge";
            int inPct = static_cast<int>(std::round(((val - 0.34) / 0.66) * 100.0));
            return "C+D " + juce::String(juce::jlimit(0, 100, inPct)) + "%";
        }
        return basePickupSymText ? basePickupSymText(val) : (juce::String(static_cast<int>(std::round(val * 100.0))) + "%");
    };

    // =========================================================================
    // CARD 2: INHARMONICS & ENVELOPE (Oxide-Rust Knobs)
    // =========================================================================
    inharmAlgoBox_.addItemList({
        "Algo: Model Beam",
        "Algo: Piano Wire",
        "Algo: Free Bar",
        "Algo: Gamelan",
        "Algo: Octaves",
        "Algo: Odd 1:3:5"
    }, 1);
    addAndMakeVisible(inharmAlgoBox_);
    inharmAlgoAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "inharmAlgo", inharmAlgoBox_);
    registerHelp(inharmAlgoBox_, "2. INHARMONICS", Palette::kOxideRustHi,
                 "Overtone Dispersion Algorithm (6 Tuning Laws)",
                 "Model Beam = clamped tine/reed physics; Piano Wire = stiff string B*n^2 stretch; Free Bar = tubular chime 1:2.76:5.40; Gamelan = bronze gong 1:2.14:3.41; Octaves = 1:2:4:8:12; Odd 1:3:5 = hollow clarinet 1:3:5:7:9!",
                 "inharmAlgo");

    auto applyInharmPreset = [this](int algoIdx, float inharmVal) {
        if (auto* pAlgo = audioProcessor_.getAPVTS().getParameter("inharmAlgo"))
            pAlgo->setValueNotifyingHost(pAlgo->convertTo0to1(static_cast<float>(algoIdx)));
        if (auto* pInh = audioProcessor_.getAPVTS().getParameter("inharmonicity"))
            pInh->setValueNotifyingHost(pInh->convertTo0to1(inharmVal));
    };

    ratio123Btn_.onClick  = [applyInharmPreset]() { applyInharmPreset(0, 0.00f); };
    ratio135Btn_.onClick  = [applyInharmPreset]() { applyInharmPreset(5, 0.00f); };
    ratio124Btn_.onClick  = [applyInharmPreset]() { applyInharmPreset(4, 0.50f); };
    ratioNatBtn_.onClick  = [applyInharmPreset]() { applyInharmPreset(0, 0.50f); };
    ratioBellBtn_.onClick = [applyInharmPreset]() { applyInharmPreset(2, 0.82f); };

    addAndMakeVisible(ratio123Btn_);
    addAndMakeVisible(ratio135Btn_);
    addAndMakeVisible(ratio124Btn_);
    addAndMakeVisible(ratioNatBtn_);
    addAndMakeVisible(ratioBellBtn_);

    registerHelp(ratio123Btn_,  "2. INHARMONICS", Palette::kOxideRustHi, "Quick Ratio 1:2:3:4:5 (Pure Harmonics)",      "Locks upper partials onto exact integer string/pipe harmonics (1f, 2f, 3f, 4f, 5f) for pure, consonant chords.");
    registerHelp(ratio135Btn_,  "2. INHARMONICS", Palette::kOxideRustHi, "Quick Ratio 1:3:5:7:9 (Hollow Odd Partials)", "Locks partials onto odd integer multiples (1f, 3f, 5f, 7f, 9f) for woody clarinet/square-wave hollowness.");
    registerHelp(ratio124Btn_,  "2. INHARMONICS", Palette::kOxideRustHi, "Quick Ratio 1:2:4:8:12 (Octave Mallet/Organ)","Aligns partials onto pure octave & quint multiples like undercut concert vibraphones and cathedral stops.");
    registerHelp(ratioNatBtn_,  "2. INHARMONICS", Palette::kOxideRustHi, "Quick Ratio NAT (True Physical Beam)",        "Restores the active resonator's natural physical partial ratios (e.g. 6.27x / 17.55x on Stage 73 Iron Fork).");
    registerHelp(ratioBellBtn_, "2. INHARMONICS", Palette::kOxideRustHi, "Quick Ratio BELL (Stretched Metallic Chime)", "Applies wide free-bar metallic bell stretch (rust diamonds shift off the dashed grid lines in the analyzer!).");

    setupKnob(inharmonicitySlider_, inharmonicityLabel_, "INHARMONIC", "inharmonicity", Palette::kOxideRust, "2. INHARMONICS",
              "Harmonic-to-Inharmonic Partial Stretch",
              "Left (-100% Harm) = Pure Integer Harmonics on grid  |  Center (Natural) = Authentic Model Physics  |  Right (+100% Bell) = Wide Stretched Metallic Chime & Gong Partials!");
    setupKnob(hammerHardnessSlider_, hammerHardnessLabel_, "HAMMER TIP", "hammerHardness", Palette::kOxideRust, "2. INHARMONICS",
              "Exciter Tip Durometer (Soft Felt/Yarn <-> Hard Rattan/90-Duro)",
              "Left (0%) = Soft Wool Felt or Yarn Mallet (gentle warm attack)  |  Right (100%) = Hard 90-Duro Neoprene, Rattan Mallet or Crisp Plectrum Bite.");
    setupKnob(bloomThresholdSlider_, bloomThresholdLabel_, "TOUCH BLOOM", "bloomThreshold", Palette::kOxideRust, "2. INHARMONICS",
              "Dynamic Touch Bloom Pivot (pp Airy -> mf Full Body)",
              "Left (0%) = Full 1f Fundamental Body even at whisper-soft pp  |  Right (100%) = Delicate thin pp notes that blossom into thick chesty body as you dig in.");
    setupKnob(tonebarSustainSlider_, tonebarSustainLabel_, "SUSTAIN", "tonebarSustain", Palette::kOxideRust, "2. INHARMONICS",
              "Held Note Sustain Time / Continuous Bow Drive",
              "Left (0%) = Short Dry Decay (~0.35 s)  |  Right (100%) = Long 14 s Singing Tonebar Ring (or stronger continuous friction swell on Glass Harmonica & E-Flux Bow).");
    setupKnob(releaseTimeSlider_, releaseTimeLabel_, "RELEASE", "releaseTime", Palette::kOxideRust, "2. INHARMONICS",
              "Key-Off Damper Brake Release Time (8 ms - 2.20 s)",
              "Left (8 ms) = Tight Staccato Clav/Wurli Funk Mute  |  Mid (80 ms) = Classic Felt Damper  |  Right (2.20 s) = Lush Half-Damped Ambient Halo.");

    inharmonicityAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "inharmonicity",  inharmonicitySlider_);
    hammerHardnessAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "hammerHardness", hammerHardnessSlider_);
    bloomThresholdAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bloomThreshold", bloomThresholdSlider_);
    tonebarSustainAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "tonebarSustain", tonebarSustainSlider_);
    releaseTimeAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "releaseTime",    releaseTimeSlider_);

    auto baseSustainText = tonebarSustainSlider_.textFromValueFunction;
    tonebarSustainSlider_.textFromValueFunction = [this, baseSustainText](double val) -> juce::String {
        const auto m = static_cast<FluxHarpDSP::TransducerModel>(
            juce::jlimit(0, 15, static_cast<int>(std::round(audioProcessor_.getAPVTS().getRawParameterValue("model")->load()))));
        if (m == FluxHarpDSP::TransducerModel::GlassHarmonica || m == FluxHarpDSP::TransducerModel::MagneticBow)
            return juce::String(static_cast<int>(std::round(val * 100.0))) + "% Bow";
        return baseSustainText ? baseSustainText(val) : juce::String(val, 2);
    };

    // =========================================================================
    // CARD 3: ACTION, PEDAL & 88-SEED (Amber-Walnut Knobs)
    // =========================================================================
    reedStyleBox_.addItemList({
        "Balanced Vintage",
        "Quirky Boutique",
        "Road-Worn Tour",
        "Harmonic Pure"
    }, 1);
    addAndMakeVisible(reedStyleBox_);
    reedStyleAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "reedStyle", reedStyleBox_);
    registerHelp(reedStyleBox_, "3. ACTION & SEED", Palette::kAmberWalnutHi,
                 "88-Reed Tolerance Personality",
                 "Balanced Vintage = authentic 70s shop tolerances; Quirky Boutique = rich per-note timbre variety with tight pitch; Road-Worn Tour = aged wear & replacement reeds; Harmonic Pure = studio precision.",
                 "reedStyle");

    reedSeedSlider_.setSliderStyle(juce::Slider::LinearBarVertical);
    reedSeedSlider_.setColour(juce::Slider::trackColourId, juce::Colour(0xFF261C14));
    reedSeedSlider_.setColour(juce::Slider::textBoxTextColourId, Palette::kBellBrassHi);
    addAndMakeVisible(reedSeedSlider_);
    reedSeedAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "reedSeed", reedSeedSlider_);
    registerHelp(reedSeedSlider_, "3. ACTION & SEED", Palette::kAmberWalnutHi,
                 "Deterministic 88-Reed Instrument Seed (#0001 - #9999)",
                 "Drag up/down or double-click to enter any seed. Each number builds a unique, 100% repeatable 88-note instrument (watch the top-right 88-key tolerance fingerprint update!).",
                 "reedSeed");

    seedPrevBtn_.onClick = [this]() { audioProcessor_.stepReedSeed(-1); visualizer_.repaint(); };
    seedNextBtn_.onClick = [this]() { audioProcessor_.stepReedSeed(+1); visualizer_.repaint(); };
    seedDiceBtn_.onClick = [this]() { audioProcessor_.randomizeReedSeed(); visualizer_.repaint(); };
    seedDiceBtn_.setColour(juce::TextButton::buttonColourId,  Palette::kAmberWalnut);
    seedDiceBtn_.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFF140E09));

    addAndMakeVisible(seedPrevBtn_);
    addAndMakeVisible(seedNextBtn_);
    addAndMakeVisible(seedDiceBtn_);
    registerHelp(seedPrevBtn_, "3. ACTION & SEED", Palette::kAmberWalnutHi, "Previous Seed (-)", "Steps back by 1 seed number to audition another 88-key setup.");
    registerHelp(seedNextBtn_, "3. ACTION & SEED", Palette::kAmberWalnutHi, "Next Seed (+)",     "Steps forward by 1 seed number to audition another 88-key setup.");
    registerHelp(seedDiceBtn_, "3. ACTION & SEED", Palette::kAmberWalnutHi, "Roll New 88-Reed Seed (RND)", "Rolls a fresh random 88-reed setup (#0001-#9999) for instant organic variation.");

    setupKnob(strikePositionSlider_, strikePositionLabel_, "STRIKE POS", "strikePosition", Palette::kAmberWalnut, "3. ACTION & SEED",
              "Physical Strike / Pluck Position Along Bar or String",
              "Left (0% Root/Bridge) = Crisp Harpsichord/Clav Upper Bite  |  Center (50%) = Classic Sweet Spot  |  Right (100% Center Node) = Cancels 2f Octave for Woody Clarinet Hollowness!");
    setupKnob(keyWoodSlider_, keyWoodLabel_, "WOOD THUD", "keyWoodLevel", Palette::kAmberWalnut, "3. ACTION & SEED",
              "Model-Aware Key-On Exciter Transient",
              "Adapts automatically per model: Pine Keybed Thud (EPs), Snappy Rubber-Tangent Click (Clavinet D6), Pitched Yarn/Wood Mallet Puff (Vibe/Marimba), Thumbnail Pluck (Kalimba), or Airy Finger Touch (Glass)!");
    setupKnob(damperNoiseSlider_, damperNoiseLabel_, "FELT DAMP", "damperNoise", Palette::kAmberWalnut, "3. ACTION & SEED",
              "Energy-Proportional Note-Off Damper & Harp Halo",
              "Scales strictly with remaining reed/string vibration (silent on decayed notes!): Felt Damper Graze on EPs, or signature Hohner Clavinet D6 Yarn String-Damper 'chk' Release Snap!");
    setupKnob(pedalNoiseSlider_, pedalNoiseLabel_, "PEDAL", "pedalNoise", Palette::kAmberWalnut, "3. ACTION & SEED",
              "Sustain Pedal Push-Rod Thump & 88-Damper Felt Whoosh",
              "Left (0%) = Completely Silent Sustain Pedaling  |  Right (100%) = Intimate Push-Rod Oak-Rail Thump (DI) & 88-Felt Damper Lift/Drop Whoosh (click [PEDAL] above to audition!).");
    setupKnob(unevennessSlider_, unevennessLabel_, "SPREAD", "unevenness", Palette::kAmberWalnut, "3. ACTION & SEED",
              "88-Key Seed Tolerance Spread",
              "Left (0%) = Uniform Factory Blueprint Across All 88 Keys  |  Right (100%) = Full Vintage Per-Key Character in Solder Skew, Bark Gap, Decay & Micro-Tuning.");
    setupKnob(strikeJitterSlider_, strikeJitterLabel_, "HIT VAR", "strikeJitter", Palette::kAmberWalnut, "3. ACTION & SEED",
              "Hit-to-Hit Round-Robin Organic Micro-Variation",
              "Left (0%) = Identical Repeat Strikes  |  Right (100%) = Subtle Human Hammer Tracking, Felt Texture & Sub-Cent Air Drift on Repeated Notes.");

    strikePositionAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "strikePosition", strikePositionSlider_);
    keyWoodAttach_        = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "keyWoodLevel",   keyWoodSlider_);
    damperNoiseAttach_    = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "damperNoise",    damperNoiseSlider_);
    pedalNoiseAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "pedalNoise",     pedalNoiseSlider_);
    unevennessAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "unevenness",     unevennessSlider_);
    strikeJitterAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "strikeJitter",   strikeJitterSlider_);

    // =========================================================================
    // CARD 4: ACOUSTIC PIANO MICROPHONE (Verdigris Patina Knobs)
    // =========================================================================
    setupInlineSubLabel(micModeInlineLabel_, "CAPSULE:");
    auto setMicStereoParam = [this](bool stereo) {
        if (auto* param = audioProcessor_.getAPVTS().getParameter("micStereo"))
            param->setValueNotifyingHost(stereo ? 1.0f : 0.0f);
        syncMicModeButtons();
    };
    micMonoBtn_.onClick   = [setMicStereoParam]() { setMicStereoParam(false); };
    micStereoBtn_.onClick = [setMicStereoParam]() { setMicStereoParam(true); };
    addAndMakeVisible(micMonoBtn_);
    addAndMakeVisible(micStereoBtn_);
    registerHelp(micMonoBtn_,   "4. ACOUSTIC MIC", Palette::kVerdigrisHi, "Mono Center Cardioid Condenser", "Single studio cardioid condenser centered over Middle D for focused, phase-solid mono capture of movements and acoustic reed chime.");
    registerHelp(micStereoBtn_, "4. ACOUSTIC MIC", Palette::kVerdigrisHi, "Stereo Spaced AB Harp Pair",     "Matched Left/Right small-diaphragm condensers over Bass & Treble harp with realistic 0.56 ms Haas acoustic time-of-flight width.");

    setupKnob(micLevelSlider_, micLevelLabel_, "MIC MIX", "micLevel", Palette::kVerdigris, "4. ACOUSTIC MIC",
              "External Studio Acoustic Microphone Blend (Path B)",
              "Left (0%) = Pure Internal DI Cable Only  |  25-55% = Rich Studio DI + Close Mic Blend  |  Right (85-100%) = Intimate Unplugged Acoustic Harp in the Room!");
    setupKnob(micMovementsSlider_, micMovementsLabel_, "MOVEMENTS", "micMovements", Palette::kVerdigris, "4. ACOUSTIC MIC",
              "Microphone Physical Action & Pedal Movements",
              "Controls how much physical key felt, moving-reed hammer scrub, pine keybed knock, damper release, and sustain-pedal whoosh the external mic picks up. (Raise MIC MIX > 0% to hear!)");
    setupKnob(micAirSlider_, micAirLabel_, "FAINT REED", "micAir", Palette::kVerdigris, "4. ACOUSTIC MIC",
              "Microphone Unamplified Acoustic Reed / Tine Singing",
              "Captures the delicate, silvery dipole air vibration radiated directly off the physical metal tines, reeds, strings, or bars. (Raise MIC MIX > 0% to hear!)");
    setupKnob(micToneSlider_, micToneLabel_, "LID / AIR", "micTone", Palette::kVerdigris, "4. ACOUSTIC MIC",
              "Microphone Placement Tilt (Bipolar 12-o'clock Center)",
              "Left (-100%) = Warm Woody Under-Lid Close Placement  |  Center (0%) = Balanced Studio  |  Right (+100%) = Bright Open-Lid Condenser Air.",
              true);

    micLevelAttach_     = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micLevel",     micLevelSlider_);
    micMovementsAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micMovements", micMovementsSlider_);
    micAirAttach_       = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micAir",       micAirSlider_);
    micToneAttach_      = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "micTone",      micToneSlider_);

    // =========================================================================
    // CARD 5: PREAMP, PHASER & BIPOLAR 3-BAND EQ (12AX7 Tube-Ember Knobs)
    // =========================================================================
    setupInlineSubLabel(preampInlineLabel_, "CIRCUIT:");
    preampModelBox_.addItemList({
        "12AX7 Warm Tube Preamp",
        "Studio JFET Clean Buffer",
        "Suitcase 2x12 Speaker Amp",
        "Vintage Tape & Capstan Wow"
    }, 1);
    addAndMakeVisible(preampModelBox_);
    preampModelAttach_ = std::make_unique<ComboBoxAttachment>(audioProcessor_.getAPVTS(), "preampModel", preampModelBox_);
    registerHelp(preampModelBox_, "5. PREAMP & EQ", Palette::kTubeEmberHi,
                 "Analog Preamp, Speaker Baffle & Tape Transport",
                 "12AX7 Tube = creamy even/odd triode warmth; Studio JFET = crisp 80s LA headroom; Suitcase 2x12 = punchy paper-cone speaker cabinet; Vintage Tape = ferric compression + capstan wow/flutter!",
                 "preampModel");

    setupKnob(preampDriveSlider_, preampDriveLabel_, "AMP DRIVE", "preampDrive", Palette::kTubeEmber, "5. PREAMP & EQ",
              "Preamp Saturation & Tape Wow Depth (Loudness-Compensated)",
              "Left (0-20%) = Clean Headroom  |  Mid (30-60%) = Warm Harmonic Glow  |  Right (70-100%) = Gritty Soul Overdrive (and deeper tape wow when Vintage Tape is active).");
    setupKnob(phaserMixSlider_, phaserMixLabel_, "PHASER", "phaserMix", Palette::kTubeEmber, "5. PREAMP & EQ",
              "1970s 4-Stage Optical All-Pass Phaser",
              "Left (0%) = Bypassed  |  Mid (35-65%) = Liquid Neo-Soul Movement  |  Right (80-100%) = Deep Mutron / Small-Stone Funk & Suitcase Swirl.");
    setupKnob(bassBoostSlider_, bassBoostLabel_, "BASS", "bassBoost", Palette::kTubeEmber, "5. PREAMP & EQ",
              "115 Hz Low-Shelf EQ (+/- 11 dB, Bipolar Center = 0 dB)",
              "Left = Tightens Low-End Mud  |  12 o'clock (0 dB) = Flat  |  Right = Boosts Deep Tonebar & Resonator-Tube Fundamental Chest.",
              true);
    setupKnob(midEqSlider_, midEqLabel_, "MID BITE", "midEq", Palette::kTubeEmber, "5. PREAMP & EQ",
              "850 Hz Bark Bell EQ (+/- 9.5 dB, Bipolar Center = 0 dB)",
              "Left = Scoops Midrange for Glassy 80s Dyno Clean  |  12 o'clock (0 dB) = Flat  |  Right = Punches Out Vocal 2f-4f Reed & Clav Growl.",
              true);
    setupKnob(bellTrebleSlider_, bellTrebleLabel_, "TREBLE", "bellTreble", Palette::kTubeEmber, "5. PREAMP & EQ",
              "High-Shelf Bell Treble EQ (+/- 11 dB, Bipolar Center = 0 dB)",
              "Left = Smooth Dark Jazz Roll-Off  |  12 o'clock (0 dB) = Flat  |  Right = Lifts Shimmering Bell Air & Tine Sparkle.",
              true);

    preampDriveAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "preampDrive", preampDriveSlider_);
    phaserMixAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "phaserMix",   phaserMixSlider_);
    bassBoostAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bassBoost",   bassBoostSlider_);
    midEqAttach_       = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "midEq",       midEqSlider_);
    bellTrebleAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "bellTreble",  bellTrebleSlider_);

    // =========================================================================
    // CARD 6: TREMOLO, CHORUS & SPACE (Weathered Copper-Teal Knobs)
    // =========================================================================
    auto applyTremPreset = [this](float depth, float stereoPan) {
        if (auto* pDepth = audioProcessor_.getAPVTS().getParameter("vibDepth"))
            pDepth->setValueNotifyingHost(pDepth->convertTo0to1(depth));
        if (auto* pPan = audioProcessor_.getAPVTS().getParameter("vibStereo"))
            pPan->setValueNotifyingHost(pPan->convertTo0to1(stereoPan));
    };
    tremOffBtn_.onClick      = [applyTremPreset]() { applyTremPreset(0.0f, 0.90f); };
    tremMonoBtn_.onClick     = [this, applyTremPreset]() {
        float curD = *audioProcessor_.getAPVTS().getRawParameterValue("vibDepth");
        applyTremPreset(curD < 0.05f ? 0.34f : curD, 0.0f);
    };
    tremSuitcaseBtn_.onClick = [this, applyTremPreset]() {
        float curD = *audioProcessor_.getAPVTS().getRawParameterValue("vibDepth");
        applyTremPreset(curD < 0.05f ? 0.45f : curD, 1.0f);
    };
    addAndMakeVisible(tremOffBtn_);
    addAndMakeVisible(tremMonoBtn_);
    addAndMakeVisible(tremSuitcaseBtn_);
    registerHelp(tremOffBtn_,      "6. MOD & SPACE", Palette::kCopperTealHi, "Tremolo Off Shortcut",          "Sets Tremolo Depth to 0% for steady unmodulated output.");
    registerHelp(tremMonoBtn_,     "6. MOD & SPACE", Palette::kCopperTealHi, "Wurlitzer 200A Mono Tremolo",   "Enables classic mono optocoupler volume pulsing (both L/R channels pulse together, Auto-Pan = 0%).");
    registerHelp(tremSuitcaseBtn_, "6. MOD & SPACE", Palette::kCopperTealHi, "Suitcase Lamp Stereo Auto-Pan", "Enables iconic dual-baffle incandescent lamp stereo auto-panning (glides smoothly Left <-> Right, Auto-Pan = 100%).");

    setupKnob(vibRateSlider_, vibRateLabel_, "SPEED", "vibRate", Palette::kCopperTeal, "6. MOD & SPACE",
              "Optocoupler Tremolo / Auto-Pan Speed (0.2 - 14.0 Hz)",
              "Modulation speed in Hz for the filament-lagged lamp optocoupler (3.5-4.5 Hz = classic Suitcase drift; 5.3-5.6 Hz = classic 200A mono pulse).");
    setupKnob(vibDepthSlider_, vibDepthLabel_, "DEPTH", "vibDepth", Palette::kCopperTeal, "6. MOD & SPACE",
              "Tremolo / Stereo Auto-Pan Intensity",
              "Left (0%) = Off (dims Speed & Auto-Pan)  |  Right (100%) = Deep Warm Filament-Smoothed Tremolo or Stereo Auto-Pan.");
    setupKnob(vibStereoSlider_, vibStereoLabel_, "AUTO-PAN", "vibStereo", Palette::kCopperTeal, "6. MOD & SPACE",
              "Mono Tremolo vs. Stereo Lamp Auto-Pan Phase",
              "Left (0%) = In-Phase Mono Tremolo (200A)  |  Right (100%) = 180-Degree Stereo Auto-Panning Between Left & Right Speakers (Suitcase 88).");
    setupKnob(chorusMixSlider_, chorusMixLabel_, "CHORUS", "chorusMix", Palette::kCopperTeal, "6. MOD & SPACE",
              "Analog Bucket-Brigade (BBD) Stereo Chorus",
              "Left (0%) = Dry  |  Mid (30-55%) = Lush 80s LA Dyno / CP-80 / DX7 Stereo Shimmer  |  Right (100%) = Deep Detuned Ensemble.");
    setupKnob(roomMixSlider_, roomMixLabel_, "REVERB", "roomMix", Palette::kCopperTeal, "6. MOD & SPACE",
              "4-Line Hadamard Studio Room & Vintage Spring Space",
              "Places both Path A (DI Amp) and Path B (External Acoustic Mic) inside a warm, natural wooden studio room & vintage spring tank.");

    vibRateAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibRate",   vibRateSlider_);
    vibDepthAttach_  = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibDepth",  vibDepthSlider_);
    vibStereoAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "vibStereo", vibStereoSlider_);
    chorusMixAttach_ = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "chorusMix", chorusMixSlider_);
    roomMixAttach_   = std::make_unique<SliderAttachment>(audioProcessor_.getAPVTS(), "roomMix",   roomMixSlider_);

    // Top-Most Modal Signal Guide Overlay (Intercepts clicks cleanly when open!)
    auto overlay = std::make_unique<SignalGuideModalOverlay>();
    overlay->onPaint   = [this](juce::Graphics& g, juce::Rectangle<float> b) { drawSignalGuideOverlay(g, b); };
    overlay->onDismiss = [this]() { toggleGuideOverlay(false); };
    overlay->setVisible(false);
    addChildComponent(*overlay);
    guideOverlay_ = std::move(overlay);

    syncMicModeButtons();
    updateDynamicModelLabels(static_cast<int>(*audioProcessor_.getAPVTS().getRawParameterValue("model")));
    updateDependentControlDimming();

    setSize(1280, 856);
    startTimerHz(30);
}

FluxHarpAudioProcessorEditor::~FluxHarpAudioProcessorEditor()
{
    stopTimer();
    tooltipWindow_.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void FluxHarpAudioProcessorEditor::toggleGuideOverlay(bool shouldShow)
{
    showGuideOverlay_ = shouldShow;
    if (guideOverlay_ != nullptr)
    {
        guideOverlay_->setVisible(shouldShow);
        if (shouldShow)
            guideOverlay_->toFront(false);
    }
    guideBtn_.setColour(juce::TextButton::buttonColourId,
                        shouldShow ? Palette::kOxideRust : juce::Colour(0xFF332419));
    guideBtn_.setColour(juce::TextButton::textColourOffId,
                        shouldShow ? juce::Colour(0xFFFFF4E0) : Palette::kBellBrassHi);
    repaint();
}

bool FluxHarpAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (showGuideOverlay_ && key == juce::KeyPress::escapeKey)
    {
        toggleGuideOverlay(false);
        return true;
    }
    return false;
}

void FluxHarpAudioProcessorEditor::mouseDown(const juce::MouseEvent&)
{
    if (showGuideOverlay_)
        toggleGuideOverlay(false);
}

void FluxHarpAudioProcessorEditor::paintOverChildren(juce::Graphics&)
{
}

void FluxHarpAudioProcessorEditor::registerHelp(juce::Component& comp,
                                                const juce::String& category,
                                                juce::Colour accent,
                                                const juce::String& helpTitle,
                                                const juce::String& helpBody,
                                                const juce::String& paramId)
{
    helpMap_[&comp] = { category, accent, helpTitle, helpBody, paramId };

    if (auto* tipClient = dynamic_cast<juce::SettableTooltipClient*>(&comp))
        tipClient->setTooltip(helpTitle + ": " + helpBody);
}

void FluxHarpAudioProcessorEditor::setupKnob(juce::Slider& slider,
                                             juce::Label& label,
                                             const juce::String& name,
                                             const juce::String& paramId,
                                             juce::Colour arcColour,
                                             const juce::String& category,
                                             const juce::String& helpTitle,
                                             const juce::String& helpBody,
                                             bool bipolar)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 17);
    slider.setColour(juce::Slider::rotarySliderFillColourId, arcColour);
    slider.getProperties().set("bipolar", bipolar);
    addAndMakeVisible(slider);

    label.setText(name, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(FluxHarpUI::makeFont(10.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, Palette::kIvory);
    addAndMakeVisible(label);

    juce::Colour hiCol = arcColour.brighter(0.25f);
    registerHelp(slider, category, hiCol, helpTitle, helpBody, paramId);
    registerHelp(label,  category, hiCol, helpTitle, helpBody, paramId);
}

void FluxHarpAudioProcessorEditor::rebuildPresetMenuForCategory(int categoryIdx, bool jumpToFirstInCat)
{
    activeCategoryIdx_ = juce::jlimit(0, kNumPresetCats - 1, categoryIdx);

    for (int c = 0; c < kNumPresetCats; ++c)
    {
        bool active = (c == activeCategoryIdx_);
        catBtns_[static_cast<size_t>(c)].setColour(juce::TextButton::buttonColourId,
                                                   active ? Palette::kOxideRust : juce::Colour(0xFF1E1712));
        catBtns_[static_cast<size_t>(c)].setColour(juce::TextButton::textColourOffId,
                                                   active ? juce::Colour(0xFFFFF4E0) : Palette::kParchment);
    }

    const auto& presets = FluxHarpAudio::getFactoryPresets();
    presetBox_.clear(juce::dontSendNotification);

    int firstMatchIdx = -1;
    bool currentInList = false;
    int curProg = audioProcessor_.getCurrentProgram();

    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
    {
        if (presetMatchesCategory(presets[static_cast<size_t>(i)].name, activeCategoryIdx_))
        {
            // Store global DAW program index + 1 as ComboBox item ID so host program indices stay 100% intact!
            presetBox_.addItem(presets[static_cast<size_t>(i)].name, i + 1);
            if (firstMatchIdx < 0)
                firstMatchIdx = i;
            if (i == curProg)
                currentInList = true;
        }
    }

    if (jumpToFirstInCat && !currentInList && firstMatchIdx >= 0)
    {
        audioProcessor_.loadPreset(firstMatchIdx);
        lastSyncedProgram_ = firstMatchIdx;
        presetBox_.setSelectedId(firstMatchIdx + 1, juce::dontSendNotification);
        syncMicModeButtons();
        updateDynamicModelLabels(static_cast<int>(*audioProcessor_.getAPVTS().getRawParameterValue("model")));
        updateDependentControlDimming();
    }
    else
    {
        presetBox_.setSelectedId(curProg + 1, juce::dontSendNotification);
    }
}

void FluxHarpAudioProcessorEditor::stepFilteredPreset(int delta)
{
    int count = presetBox_.getNumItems();
    if (count <= 0)
        return;

    int curIdx = presetBox_.getSelectedItemIndex();
    int nextIdx = (curIdx < 0) ? 0 : ((curIdx + delta + count) % count);
    int progIdx = presetBox_.getItemId(nextIdx) - 1;
    if (progIdx >= 0)
    {
        audioProcessor_.loadPreset(progIdx);
        lastSyncedProgram_ = progIdx;
        presetBox_.setSelectedId(progIdx + 1, juce::dontSendNotification);
        syncMicModeButtons();
        updateDynamicModelLabels(static_cast<int>(*audioProcessor_.getAPVTS().getRawParameterValue("model")));
        updateDependentControlDimming();
    }
}

void FluxHarpAudioProcessorEditor::updateDynamicModelLabels(int modelIdx)
{
    if (modelIdx == lastDynamicModelIdx_)
        return;
    lastDynamicModelIdx_ = modelIdx;

    const auto m = static_cast<FluxHarpDSP::TransducerModel>(juce::jlimit(0, 15, modelIdx));
    const auto exc = FluxHarpDSP::CantileverVoice::resolveExciterFamily(m);

    // 1. pickupDistance role
    if (m == FluxHarpDSP::TransducerModel::VibraphoneBar)
        pickupDistanceLabel_.setText("MOTOR FANS", juce::dontSendNotification);
    else if (m == FluxHarpDSP::TransducerModel::RosewoodMarimba || m == FluxHarpDSP::TransducerModel::GlassCeleste)
        pickupDistanceLabel_.setText("TUBE FOCUS", juce::dontSendNotification);
    else if (m == FluxHarpDSP::TransducerModel::GlassHarmonica || m == FluxHarpDSP::TransducerModel::MagneticBow)
        pickupDistanceLabel_.setText("BOW FOCUS", juce::dontSendNotification);
    else
        pickupDistanceLabel_.setText("PICKUP GAP", juce::dontSendNotification);

    // 2. pickupSymmetry role
    if (m == FluxHarpDSP::TransducerModel::ClavinetString)
        pickupSymmetryLabel_.setText("D6 PHASE C/D", juce::dontSendNotification);
    else if (m == FluxHarpDSP::TransducerModel::ElectricGrand)
        pickupSymmetryLabel_.setText("WIRE BODY", juce::dontSendNotification);
    else
        pickupSymmetryLabel_.setText("BODY / OCT", juce::dontSendNotification);

    // 3. keyWoodLevel & damperNoise role by ExciterFamily
    switch (exc)
    {
        case FluxHarpDSP::ExciterFamily::ClavRubberTangent:
            keyWoodLabel_.setText("TANGENT", juce::dontSendNotification);
            damperNoiseLabel_.setText("YARN CHK", juce::dontSendNotification);
            break;
        case FluxHarpDSP::ExciterFamily::AcousticMallet:
            keyWoodLabel_.setText("MALLET PUFF", juce::dontSendNotification);
            damperNoiseLabel_.setText("BAR DAMP", juce::dontSendNotification);
            break;
        case FluxHarpDSP::ExciterFamily::PluckNailPad:
            keyWoodLabel_.setText("PLUCK TAP", juce::dontSendNotification);
            damperNoiseLabel_.setText("PAD DAMP", juce::dontSendNotification);
            break;
        case FluxHarpDSP::ExciterFamily::ContinuousFrictionBow:
            keyWoodLabel_.setText("AIR TOUCH", juce::dontSendNotification);
            damperNoiseLabel_.setText("RELEASE AIR", juce::dontSendNotification);
            break;
        case FluxHarpDSP::ExciterFamily::EpFeltHammer:
        default:
            keyWoodLabel_.setText("WOOD THUD", juce::dontSendNotification);
            damperNoiseLabel_.setText("FELT DAMP", juce::dontSendNotification);
            break;
    }

    // 4. tonebarSustain role
    if (m == FluxHarpDSP::TransducerModel::GlassHarmonica || m == FluxHarpDSP::TransducerModel::MagneticBow)
        tonebarSustainLabel_.setText("BOW DRIVE", juce::dontSendNotification);
    else
        tonebarSustainLabel_.setText("SUSTAIN", juce::dontSendNotification);

    pickupDistanceSlider_.updateText();
    pickupSymmetrySlider_.updateText();
    tonebarSustainSlider_.updateText();
}

void FluxHarpAudioProcessorEditor::updateDependentControlDimming()
{
    const float pmMix  = *audioProcessor_.getAPVTS().getRawParameterValue("pmMix");
    const float micMix = *audioProcessor_.getAPVTS().getRawParameterValue("micLevel");
    const float vDepth = *audioProcessor_.getAPVTS().getRawParameterValue("vibDepth");

    const float pmAlpha = (pmMix > 0.005f) ? 1.0f : 0.44f;
    pmRatioInlineLabel_.setAlpha(pmAlpha);
    pmRatioBox_.setAlpha(pmAlpha);
    pmIndexInlineLabel_.setAlpha(pmAlpha);
    pmIndexSlider_.setAlpha(pmAlpha);

    const float micAlpha = (micMix > 0.005f) ? 1.0f : 0.44f;
    micModeInlineLabel_.setAlpha(micAlpha);
    micMonoBtn_.setAlpha(micAlpha);
    micStereoBtn_.setAlpha(micAlpha);
    micMovementsSlider_.setAlpha(micAlpha);
    micMovementsLabel_.setAlpha(micAlpha);
    micAirSlider_.setAlpha(micAlpha);
    micAirLabel_.setAlpha(micAlpha);
    micToneSlider_.setAlpha(micAlpha);
    micToneLabel_.setAlpha(micAlpha);

    const float tremAlpha = (vDepth > 0.005f) ? 1.0f : 0.46f;
    vibRateSlider_.setAlpha(tremAlpha);
    vibRateLabel_.setAlpha(tremAlpha);
    vibStereoSlider_.setAlpha(tremAlpha);
    vibStereoLabel_.setAlpha(tremAlpha);
}

void FluxHarpAudioProcessorEditor::syncMicModeButtons()
{
    bool isStereo = (*audioProcessor_.getAPVTS().getRawParameterValue("micStereo") > 0.5f);
    lastSyncedStereoMic_ = isStereo;

    auto activeBg   = Palette::kVerdigris;
    auto activeFg   = juce::Colour(0xFF0C1411);
    auto inactiveBg = juce::Colour(0xFF1E1813);
    auto inactiveFg = Palette::kParchment;

    micMonoBtn_.setColour(juce::TextButton::buttonColourId,  !isStereo ? activeBg : inactiveBg);
    micMonoBtn_.setColour(juce::TextButton::textColourOffId, !isStereo ? activeFg : inactiveFg);

    micStereoBtn_.setColour(juce::TextButton::buttonColourId,  isStereo ? activeBg : inactiveBg);
    micStereoBtn_.setColour(juce::TextButton::textColourOffId, isStereo ? activeFg : inactiveFg);

    micMonoBtn_.repaint();
    micStereoBtn_.repaint();
}

void FluxHarpAudioProcessorEditor::updateHoverInspector()
{
    auto mouseSource = juce::Desktop::getInstance().getMainMouseSource();
    const juce::Component* c = mouseSource.getComponentUnderMouse();

    // Check special interactive sub-zones inside the 3-panel visualizer first
    if (c == &visualizer_)
    {
        auto localPt = visualizer_.getLocalPoint(nullptr, mouseSource.getScreenPosition()).toFloat();
        if (visualizer_.isHoveringPedalButton(localPt))
        {
            bool down = audioProcessor_.getEngine().isSustainPedalDown();
            visualizer_.setHoveredParam("pedalNoise");
            infoCategory_   = "SUSTAIN PEDAL";
            infoAccent_     = Palette::kAmberWalnutHi;
            infoTitle_      = "ON-SCREEN SUSTAIN PEDAL LATCH (CC64)";
            infoValueBadge_ = down ? "HOLDING NOTES" : "PEDAL UP";
            infoDetail_     = "Click to toggle the damper bar up/down (triggers real PEDAL thump/whoosh!) and hold notes open so you can test soft vs. hard re-strikes.";
            return;
        }
        if (visualizer_.isHoveringKeyboard(localPt))
        {
            visualizer_.setHoveredParam({});
            infoCategory_   = "88-KEY AUDITION";
            infoAccent_     = Palette::kBellBrassHi;
            infoTitle_      = "VELOCITY-SENSITIVE 88-KEY HARP AUDITION STRIP";
            infoValueBadge_ = "TOP = pp  |  BTM = ff";
            infoDetail_     = "Click near the BOTTOM of a key for hard ff bark; while it rings (with [PEDAL: HOLD] or Shift), click near the TOP for soft pp felt energy absorption!";
            return;
        }
    }

    while (c != nullptr)
    {
        auto it = helpMap_.find(c);
        if (it != helpMap_.end())
        {
            const auto& entry = it->second;
            visualizer_.setHoveredParam(entry.paramId);

            juce::String valBadge;
            if (entry.paramId.isNotEmpty())
            {
                if (auto* p = audioProcessor_.getAPVTS().getParameter(entry.paramId))
                    valBadge = p->getCurrentValueAsText();
            }

            infoCategory_   = entry.category;
            infoAccent_     = entry.accent;
            infoTitle_      = entry.title.toUpperCase();
            infoValueBadge_ = valBadge;
            infoDetail_     = entry.description;
            return;
        }
        c = c->getParentComponent();
    }

    visualizer_.setHoveredParam({});
    infoCategory_   = "SIGNAL MANUAL";
    infoAccent_     = Palette::kBellBrassHi;
    infoTitle_      = "HOVER OR TURN ANY CONTROL TO INSPECT ITS PHYSICAL MECHANISM & SOUND ROLE";
    infoValueBadge_ = {};
    infoDetail_     = "Tip: Filter presets by instrument type above, click [PEDAL: UP] on the right keyboard to hold notes, or click [? GUIDE] for signal routing.";
}

void FluxHarpAudioProcessorEditor::timerCallback()
{
    int curProg = audioProcessor_.getCurrentProgram();
    if (curProg != lastSyncedProgram_)
    {
        lastSyncedProgram_ = curProg;
        const auto& presets = FluxHarpAudio::getFactoryPresets();
        if (curProg >= 0 && curProg < static_cast<int>(presets.size())
            && !presetMatchesCategory(presets[static_cast<size_t>(curProg)].name, activeCategoryIdx_))
        {
            rebuildPresetMenuForCategory(0, false);
        }
        else
        {
            presetBox_.setSelectedId(curProg + 1, juce::dontSendNotification);
        }
    }

    int curModel = static_cast<int>(std::round(*audioProcessor_.getAPVTS().getRawParameterValue("model")));
    updateDynamicModelLabels(curModel);
    updateDependentControlDimming();

    bool isStereo = (*audioProcessor_.getAPVTS().getRawParameterValue("micStereo") > 0.5f);
    if (isStereo != lastSyncedStereoMic_)
        syncMicModeButtons();

    // Smooth Stereo Output Meter Ballistics
    float rawL = audioProcessor_.getEngine().getOutputPeakL();
    float rawR = audioProcessor_.getEngine().getOutputPeakR();
    smoothMeterL_ = (rawL > smoothMeterL_) ? rawL : (smoothMeterL_ * 0.84f);
    smoothMeterR_ = (rawR > smoothMeterR_) ? rawR : (smoothMeterR_ * 0.84f);

    // Highlight active Tremolo shortcut pill
    float vDepth = *audioProcessor_.getAPVTS().getRawParameterValue("vibDepth");
    float vPan   = *audioProcessor_.getAPVTS().getRawParameterValue("vibStereo");
    auto tealOn  = Palette::kCopperTeal;
    auto darkOff = juce::Colour(0xFF1E1712);
    tremOffBtn_.setColour(juce::TextButton::buttonColourId,      (vDepth < 0.01f) ? tealOn : darkOff);
    tremOffBtn_.setColour(juce::TextButton::textColourOffId,     (vDepth < 0.01f) ? juce::Colour(0xFFFFF4E0) : Palette::kParchment);
    tremMonoBtn_.setColour(juce::TextButton::buttonColourId,     (vDepth >= 0.01f && vPan < 0.25f) ? tealOn : darkOff);
    tremMonoBtn_.setColour(juce::TextButton::textColourOffId,    (vDepth >= 0.01f && vPan < 0.25f) ? juce::Colour(0xFFFFF4E0) : Palette::kParchment);
    tremSuitcaseBtn_.setColour(juce::TextButton::buttonColourId, (vDepth >= 0.01f && vPan >= 0.25f) ? tealOn : darkOff);
    tremSuitcaseBtn_.setColour(juce::TextButton::textColourOffId,(vDepth >= 0.01f && vPan >= 0.25f) ? juce::Colour(0xFFFFF4E0) : Palette::kParchment);

    // Highlight active Quick Inharmonic Ratio pill
    int curAlgo  = static_cast<int>(std::round(*audioProcessor_.getAPVTS().getRawParameterValue("inharmAlgo")));
    float curInh = *audioProcessor_.getAPVTS().getRawParameterValue("inharmonicity");
    auto rustOn  = Palette::kOxideRust;
    auto setPillState = [&](juce::TextButton& btn, bool active) {
        btn.setColour(juce::TextButton::buttonColourId,  active ? rustOn : darkOff);
        btn.setColour(juce::TextButton::textColourOffId, active ? juce::Colour(0xFFFFF4E0) : Palette::kParchment);
    };
    setPillState(ratio123Btn_,  (curAlgo == 0 || curAlgo == 1) && curInh < 0.05f);
    setPillState(ratio135Btn_,  curAlgo == 5 && curInh < 0.08f);
    setPillState(ratio124Btn_,  curAlgo == 4 && std::abs(curInh - 0.50f) < 0.08f);
    setPillState(ratioNatBtn_,  curAlgo == 0 && std::abs(curInh - 0.50f) < 0.05f);
    setPillState(ratioBellBtn_, curInh > 0.75f);

    // Sync [440] tuning badge & [CLIP: OFF / SOFT] button visuals
    const float curA4   = audioProcessor_.getAPVTS().getRawParameterValue("a4Tuning")->load();
    const bool  is440   = (std::abs(curA4 - 440.0f) < 0.05f);
    a4ResetBtn_.setColour(juce::TextButton::buttonColourId,  is440 ? juce::Colour(0xFF1E1712) : Palette::kAmberWalnut);
    a4ResetBtn_.setColour(juce::TextButton::textColourOffId, is440 ? Palette::kMutedBronze    : juce::Colour(0xFF120C08));

    const bool softClipOn = (audioProcessor_.getAPVTS().getRawParameterValue("outputClip")->load() > 0.5f);
    softClipBtn_.setButtonText(softClipOn ? "CLIP: SOFT" : "CLIP: OFF");
    softClipBtn_.setColour(juce::TextButton::buttonColourId,   juce::Colour(0xFF1E1712));
    softClipBtn_.setColour(juce::TextButton::buttonOnColourId, Palette::kTubeEmber);
    softClipBtn_.setColour(juce::TextButton::textColourOffId,  Palette::kParchment);
    softClipBtn_.setColour(juce::TextButton::textColourOnId,   juce::Colour(0xFFFFF4E0));

    juce::String prevTitle = infoTitle_;
    juce::String prevVal   = infoValueBadge_;
    updateHoverInspector();
    visualizer_.advanceVisualPhase(1.0f / 30.0f);
    visualizer_.repaint();

    if (prevTitle != infoTitle_ || prevVal != infoValueBadge_ || smoothMeterL_ > 0.002f || smoothMeterR_ > 0.002f)
        repaint();
}

void FluxHarpAudioProcessorEditor::paint(juce::Graphics& g)
{
    using namespace FluxHarpUI;
    auto bounds = getLocalBounds();

    // 1. Smart-Processed 1:1 Oiled Walnut Side-Cheeks, Tarnished-Brass Seam & Rusted-Iron Faceplate
    if (chassisImage_.isValid())
    {
        g.drawImageAt(chassisImage_, 0, 0);
    }
    else
    {
        juce::ColourGradient bgGrad(juce::Colour(0xFF241D18), 0.0f, 0.0f,
                                    juce::Colour(0xFF14100D), 0.0f, static_cast<float>(bounds.getHeight()), false);
        g.setGradientFill(bgGrad);
        g.fillAll();
    }

    // 2. Top Master Console Bar (Inset cleanly inside the 22 px Walnut + Brass Frame!)
    juce::Rectangle<float> topBar(24.0f, 4.0f, static_cast<float>(getWidth()) - 48.0f, 56.0f);
    juce::ColourGradient topGrad(juce::Colour(0xEE261C15), topBar.getX(), topBar.getY(),
                                 juce::Colour(0xF416110D), topBar.getX(), topBar.getBottom(), false);
    g.setGradientFill(topGrad);
    g.fillRoundedRectangle(topBar, 6.0f);
    g.setColour(Palette::kBezelBrass);
    g.drawRoundedRectangle(topBar, 6.0f, 1.35f);

    // Brand Plate & Version Badge
    g.setColour(Palette::kBellBrassHi);
    g.setFont(makeFont(21.5f, juce::Font::bold));
    g.drawText("FLUXHARP", 34, 8, 122, 24, juce::Justification::centredLeft);

    g.setColour(Palette::kOxideRustHi);
    g.setFont(makeFont(10.8f, juce::Font::bold));
    g.drawText("v0.6.2", 150, 11, 46, 18, juce::Justification::centredLeft);

    g.setColour(Palette::kParchment);
    g.setFont(makeFont(9.4f, juce::Font::bold));
    g.drawText("ELECTROMECHANICAL & HARMONIC WORKSHOP", 34, 34, 236, 16, juce::Justification::centredLeft);

    // Live Stereo Output Meter in Top Bar
    if (!outputMeterBounds_.isEmpty())
    {
        auto mb = outputMeterBounds_.toFloat();
        g.setColour(Palette::kSmokedGlass);
        g.fillRoundedRectangle(mb, 4.0f);
        g.setColour(Palette::kBezelBrass);
        g.drawRoundedRectangle(mb, 4.0f, 1.0f);

        g.setColour(Palette::kParchment);
        g.setFont(makeFont(8.2f, juce::Font::bold));
        g.drawText("L", static_cast<int>(mb.getX() + 3.0f), static_cast<int>(mb.getY() + 4.0f),  10, 12, juce::Justification::centred);
        g.drawText("R", static_cast<int>(mb.getX() + 3.0f), static_cast<int>(mb.getY() + 21.0f), 10, 12, juce::Justification::centred);

        auto drawBar = [&](float yPos, float levelLin) {
            float db = 20.0f * std::log10(std::max(1e-4f, levelLin));
            float norm = juce::jlimit(0.0f, 1.0f, (db + 42.0f) / 42.0f);
            float bx = mb.getX() + 14.0f;
            float bw = mb.getWidth() - 18.0f;
            g.setColour(juce::Colour(0xFF211A14));
            g.fillRoundedRectangle(bx, yPos, bw, 8.5f, 2.0f);
            if (norm > 0.01f)
            {
                juce::Colour barCol = (levelLin > 0.85f) ? Palette::kTubeEmberHi
                                    : ((levelLin > 0.45f) ? Palette::kBellBrassHi : Palette::kVerdigrisHi);
                g.setColour(barCol);
                g.fillRoundedRectangle(bx, yPos, bw * norm, 8.5f, 2.0f);
            }
        };
        drawBar(mb.getY() + 6.0f,  smoothMeterL_);
        drawBar(mb.getY() + 23.0f, smoothMeterR_);
    }

    // 3. Two-Line Recessed "Signal Manual" Inspector Strip (48 px, Zero Truncation!)
    if (!inspectorBounds_.isEmpty())
    {
        auto ir = inspectorBounds_.toFloat();
        g.setColour(juce::Colours::black.withAlpha(0.42f));
        g.fillRoundedRectangle(ir.translated(0.0f, 2.0f), 6.0f);

        juce::ColourGradient stripGrad(juce::Colour(0xF51A1511), ir.getX(), ir.getY(),
                                       juce::Colour(0xF80F0C0A), ir.getX(), ir.getBottom(), false);
        g.setGradientFill(stripGrad);
        g.fillRoundedRectangle(ir, 6.0f);
        g.setColour(Palette::kBezelBrass);
        g.drawRoundedRectangle(ir, 6.0f, 1.3f);

        // Left Stage Category Badge
        juce::Rectangle<float> badge(ir.getX() + 8.0f, ir.getY() + 7.0f, 114.0f, ir.getHeight() - 14.0f);
        g.setColour(infoAccent_.withAlpha(0.18f));
        g.fillRoundedRectangle(badge, 4.0f);
        g.setColour(infoAccent_.withAlpha(0.85f));
        g.drawRoundedRectangle(badge, 4.0f, 1.15f);
        g.setColour(infoAccent_);
        g.setFont(makeFont(10.0f, juce::Font::bold));
        g.drawText(infoCategory_, badge.toNearestInt(), juce::Justification::centred);

        // Line 1: Bold Ivory Control Title + Live Value Pill
        float textX = badge.getRight() + 12.0f;
        float textW = ir.getRight() - textX - 10.0f;
        juce::Rectangle<float> line1(textX, ir.getY() + 5.0f, textW, 19.0f);
        juce::Rectangle<float> line2(textX, ir.getY() + 25.0f, textW, 18.0f);

        if (infoValueBadge_.isNotEmpty())
        {
            juce::String badgeStr = "  " + infoValueBadge_ + "  ";
            float pillW = juce::jlimit(64.0f, 190.0f, static_cast<float>(badgeStr.length()) * 6.8f + 12.0f);
            auto valPill = line1.removeFromRight(pillW).reduced(0.0f, 1.0f);
            g.setColour(infoAccent_.withAlpha(0.20f));
            g.fillRoundedRectangle(valPill, 3.5f);
            g.setColour(infoAccent_);
            g.drawRoundedRectangle(valPill, 3.5f, 1.0f);
            g.setFont(makeFont(10.4f, juce::Font::bold));
            g.drawText(infoValueBadge_, valPill.toNearestInt(), juce::Justification::centred);
            line1.removeFromRight(8.0f);
        }

        g.setColour(Palette::kIvory);
        g.setFont(makeFont(11.8f, juce::Font::bold));
        g.drawText(infoTitle_, line1.toNearestInt(), juce::Justification::centredLeft);

        // Line 2: Calm Parchment Plain-English Effect & Left/Right Direction Tip
        g.setColour(Palette::kParchment);
        g.setFont(makeFont(11.0f, juce::Font::plain));
        g.drawText(infoDetail_, line2.toNearestInt(), juce::Justification::centredLeft);
    }

    // Helper for Oxidized-Brass Corner Rivets on Hardware Cards
    auto drawCornerRivets = [&](juce::Rectangle<float> box) {
        const float off = 5.0f;
        const juce::Point<float> pts[4] = {
            { box.getX() + off,     box.getY() + off },
            { box.getRight() - off, box.getY() + off },
            { box.getX() + off,     box.getBottom() - off },
            { box.getRight() - off, box.getBottom() - off }
        };
        for (auto pt : pts)
        {
            g.setColour(juce::Colour(0xFF0C0907));
            g.fillEllipse(pt.x - 2.1f, pt.y - 2.1f, 4.2f, 4.2f);
            g.setColour(juce::Colour(0xFF755539).withAlpha(0.75f));
            g.drawEllipse(pt.x - 1.8f, pt.y - 1.8f, 3.6f, 3.6f, 0.7f);
        }
    };

    const float pmMixVal  = audioProcessor_.getAPVTS().getRawParameterValue("pmMix")->load();
    const float micMixVal = audioProcessor_.getAPVTS().getRawParameterValue("micLevel")->load();
    const float phaserVal = audioProcessor_.getAPVTS().getRawParameterValue("phaserMix")->load();
    const float driveVal  = audioProcessor_.getAPVTS().getRawParameterValue("preampDrive")->load();
    const float modActive = std::max({ audioProcessor_.getAPVTS().getRawParameterValue("vibDepth")->load(),
                                       audioProcessor_.getAPVTS().getRawParameterValue("chorusMix")->load(),
                                       audioProcessor_.getAPVTS().getRawParameterValue("roomMix")->load() });
    const bool  voiceRinging = (smoothMeterL_ + smoothMeterR_ > 0.008f);

    // 4. Dual Expressive Ribbons (PM Tone/Bell Layer + Velocity Response Matrix)
    auto drawRibbonCard = [&](juce::Rectangle<float> box,
                              const juce::String& title,
                              const juce::String& statusText,
                              juce::Colour accentCol,
                              bool stageActive)
    {
        g.setColour(juce::Colours::black.withAlpha(0.38f));
        g.fillRoundedRectangle(box.translated(0.0f, 2.0f), 6.5f);
        g.setColour(Palette::kCastIronCard);
        g.fillRoundedRectangle(box, 6.5f);
        g.setColour(Palette::kBezelBrass);
        g.drawRoundedRectangle(box, 6.5f, 1.25f);

        auto titleRect = box.removeFromTop(21.0f);
        juce::ColourGradient hdrGrad(juce::Colour(0xFF281E17), titleRect.getX(), titleRect.getY(),
                                     juce::Colour(0xFF1A1410), titleRect.getX(), titleRect.getBottom(), false);
        g.setGradientFill(hdrGrad);
        g.fillRoundedRectangle(titleRect.getX() + 1.0f, titleRect.getY() + 1.0f,
                               titleRect.getWidth() - 2.0f, titleRect.getHeight(), 5.5f);

        // Live Signal Activity Jewel LED
        float ledX = titleRect.getX() + 8.5f;
        float ledY = titleRect.getCentreY();
        g.setColour(stageActive ? accentCol.brighter(0.25f) : juce::Colour(0xFF3E3228));
        g.fillEllipse(ledX - 3.2f, ledY - 3.2f, 6.4f, 6.4f);

        g.setColour(accentCol.brighter(0.20f));
        g.setFont(makeFont(10.8f, juce::Font::bold));
        g.drawText(title, titleRect.withTrimmedLeft(18.0f).withTrimmedRight(8.0f), juce::Justification::centredLeft);

        g.setColour(stageActive ? Palette::kParchment : Palette::kMutedBronze);
        g.setFont(makeFont(9.4f, juce::Font::bold));
        g.drawText(statusText, titleRect.reduced(10.0f, 0.0f), juce::Justification::centredRight);
    };

    const float xInner = 28.0f;
    const float wTotal = static_cast<float>(getWidth()) - 56.0f; // 1224 px cleanly inside brass trim!
    const float halfW  = (wTotal - 12.0f) * 0.5f;

    juce::String pmStatus = (pmMixVal > 0.005f)
        ? ("ACTIVE: " + juce::String(static_cast<int>(std::round(pmMixVal * 100.0f))) + "% DX BLEND")
        : "OFF (RAISE PM MIX TO LAYER)";
    drawRibbonCard({ xInner, 316.0f, halfW, 66.0f },
                   "PM / DX TONE & BELL LAYER",
                   pmStatus,
                   Palette::kBluedSteel,
                   pmMixVal > 0.005f);

    drawRibbonCard({ xInner + halfW + 12.0f, 316.0f, halfW, 66.0f },
                   "VELOCITY TOUCH & 4-WAY MATRIX",
                   "Per-Dimension Dynamic Depth",
                   Palette::kOxideRust,
                   true);

    // 5. Six Cast-Iron & Tarnished-Brass Functional Module Cards (3 x 2 Grid)
    auto drawSectionCard = [&](juce::Rectangle<float> box,
                               const juce::String& title,
                               const juce::String& subtitle,
                               juce::Colour accentCol,
                               bool stageActive)
    {
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(box.translated(0.0f, 2.5f), 7.0f);

        g.setColour(Palette::kCastIronCard);
        g.fillRoundedRectangle(box, 7.0f);
        g.setColour(Palette::kBezelBrass);
        g.drawRoundedRectangle(box, 7.0f, 1.35f);
        g.setColour(accentCol.withAlpha(0.22f));
        g.drawRoundedRectangle(box.reduced(1.3f), 6.0f, 0.8f);

        auto fullBox = box;
        auto titleRect = box.removeFromTop(23.0f);
        juce::ColourGradient hdrGrad(juce::Colour(0xFF2B2018), titleRect.getX(), titleRect.getY(),
                                     juce::Colour(0xFF1B1410), titleRect.getX(), titleRect.getBottom(), false);
        g.setGradientFill(hdrGrad);
        g.fillRoundedRectangle(titleRect.getX() + 1.0f, titleRect.getY() + 1.0f,
                               titleRect.getWidth() - 2.0f, titleRect.getHeight(), 6.0f);

        // Colored hardware stripe + live jewel indicator
        g.setColour(accentCol);
        g.fillRoundedRectangle(titleRect.getX() + 7.0f, titleRect.getY() + 5.0f, 3.6f, 13.0f, 1.5f);

        if (voiceRinging && stageActive)
        {
            g.setColour(accentCol.brighter(0.35f).withAlpha(0.45f));
            g.fillEllipse(titleRect.getX() + 4.5f, titleRect.getY() + 7.5f, 8.5f, 8.5f);
        }

        g.setColour(accentCol.brighter(0.22f));
        g.setFont(makeFont(11.2f, juce::Font::bold));
        g.drawText(title, titleRect.withTrimmedLeft(16.0f).withTrimmedRight(8.0f), juce::Justification::centredLeft);

        g.setColour(stageActive ? Palette::kParchment : Palette::kMutedBronze);
        g.setFont(makeFont(9.5f, juce::Font::bold));
        g.drawText(subtitle, titleRect.reduced(10.0f, 0.0f), juce::Justification::centredRight);

        // Sunken Control Sub-Shelf (28 px)
        auto subShelf = box.removeFromTop(28.0f).reduced(2.0f, 0.0f);
        g.setColour(Palette::kRecessedShelf);
        g.fillRect(subShelf);
        g.setColour(Palette::kDividerLine);
        g.drawHorizontalLine(static_cast<int>(subShelf.getBottom()), subShelf.getX(), subShelf.getRight());

        drawCornerRivets(fullBox);
    };

    float colW  = (wTotal - 24.0f) / 3.0f; // 400.0 px each
    float x1    = xInner;
    float x2    = x1 + colW + 12.0f;
    float x3    = x2 + colW + 12.0f;
    float row1Y = 390.0f;
    float row2Y = 620.0f;
    float cardH = 222.0f;

    juce::String micSubtitle = (micMixVal > 0.005f)
        ? ("ACTIVE: " + juce::String(static_cast<int>(std::round(micMixVal * 100.0f))) + "% ROOM MIC")
        : "DI ONLY (RAISE MIC MIX)";

    drawSectionCard({ x1, row1Y, colW, cardH }, "1. RESONATOR, PICKUP & BELL", "16 Models | Bell Decay",     Palette::kBellBrass,   true);
    drawSectionCard({ x2, row1Y, colW, cardH }, "2. INHARMONICS & ENVELOPE",   "Ratios | Sustain | Release", Palette::kOxideRust,   true);
    drawSectionCard({ x3, row1Y, colW, cardH }, "3. ACTION, PEDAL & 88-SEED",  "Strike | Pedal | Seed",      Palette::kAmberWalnut, true);

    drawSectionCard({ x1, row2Y, colW, cardH }, "4. ACOUSTIC PIANO MIC",       micSubtitle,                  Palette::kVerdigris,   micMixVal > 0.005f);
    drawSectionCard({ x2, row2Y, colW, cardH }, "5. PREAMP, PHASER & EQ",      "Amp | Phaser | Bipolar EQ",  Palette::kTubeEmber,   (driveVal > 0.01f || phaserVal > 0.01f));
    drawSectionCard({ x3, row2Y, colW, cardH }, "6. TREMOLO, CHORUS & SPACE",  "Optocoupler | BBD | Room",   Palette::kCopperTeal,  modActive > 0.01f);
}

void FluxHarpAudioProcessorEditor::drawSignalGuideOverlay(juce::Graphics& g, juce::Rectangle<float> fullBounds)
{
    using namespace FluxHarpUI;

    // Dimmed Smoked Backdrop
    g.setColour(juce::Colour(0xDC0B0806));
    g.fillRect(fullBounds);

    auto sheet = fullBounds.reduced(68.0f, 56.0f);
    g.setColour(juce::Colour(0xFA19130F));
    g.fillRoundedRectangle(sheet, 10.0f);
    g.setColour(Palette::kBellBrassHi);
    g.drawRoundedRectangle(sheet, 10.0f, 2.0f);
    g.setColour(Palette::kOxideRust);
    g.drawRoundedRectangle(sheet.reduced(3.5f), 8.0f, 1.0f);

    auto inner = sheet.reduced(24.0f, 18.0f);

    // Header
    auto hdr = inner.removeFromTop(34.0f);
    g.setColour(Palette::kBellBrassHi);
    g.setFont(makeFont(18.0f, juce::Font::bold));
    g.drawText("FLUXHARP v0.6.2  --  VISUAL SIGNAL ROUTING & QUICK SOUND GUIDE", hdr, juce::Justification::centredLeft);

    g.setColour(Palette::kOxideRustHi);
    g.setFont(makeFont(11.0f, juce::Font::bold));
    g.drawText("[CLICK ANYWHERE OR PRESS ESC TO CLOSE]", hdr, juce::Justification::centredRight);

    g.setColour(Palette::kBezelBrass);
    g.drawHorizontalLine(static_cast<int>(inner.getY()), inner.getX(), inner.getRight());
    inner.removeFromTop(12.0f);

    // 1. Visual Dual-Path Signal-Flow Diagram Box
    auto diagBox = inner.removeFromTop(224.0f);
    g.setColour(Palette::kSmokedGlass);
    g.fillRoundedRectangle(diagBox, 7.0f);
    g.setColour(Palette::kBezelBrass);
    g.drawRoundedRectangle(diagBox, 7.0f, 1.2f);

    g.setColour(Palette::kParchment);
    g.setFont(makeFont(10.8f, juce::Font::bold));
    g.drawText("DUAL-PATH ARCHITECTURE:  PATH A (INTERNAL PICKUP DI + DX PM)   +   PATH B (EXTERNAL ACOUSTIC PIANO MIC)",
               diagBox.reduced(14.0f, 8.0f).removeFromTop(16.0f), juce::Justification::centredLeft);

    auto drawNode = [&](juce::Rectangle<float> r, const juce::String& t1, const juce::String& t2, juce::Colour col) {
        g.setColour(col.withAlpha(0.16f));
        g.fillRoundedRectangle(r, 5.5f);
        g.setColour(col);
        g.drawRoundedRectangle(r, 5.5f, 1.5f);
        g.setColour(Palette::kIvory);
        g.setFont(makeFont(10.6f, juce::Font::bold));
        g.drawText(t1, r.withTrimmedBottom(r.getHeight() * 0.45f).toNearestInt(), juce::Justification::centred);
        g.setColour(Palette::kParchment);
        g.setFont(makeFont(9.3f, juce::Font::plain));
        g.drawText(t2, r.withTrimmedTop(r.getHeight() * 0.50f).toNearestInt(), juce::Justification::centred);
    };

    auto drawArrow = [&](float x0, float y0, float x1, float y1, juce::Colour col) {
        g.setColour(col);
        g.drawLine(x0, y0, x1, y1, 1.8f);
        juce::Path head;
        head.addTriangle(x1, y1, x1 - 6.5f, y1 - 3.6f, x1 - 6.5f, y1 + 3.6f);
        g.fillPath(head);
    };

    float dx = diagBox.getX() + 18.0f;
    float dyTop = diagBox.getY() + 36.0f;
    float dyBot = diagBox.getY() + 146.0f;

    juce::Rectangle<float> nMidi  (dx,          dyTop + 32.0f, 152.0f, 52.0f);
    juce::Rectangle<float> nPhys  (dx + 176.0f, dyTop,         184.0f, 52.0f);
    juce::Rectangle<float> nPm    (dx + 176.0f, dyTop + 62.0f, 184.0f, 44.0f);
    juce::Rectangle<float> nAmp   (dx + 386.0f, dyTop + 14.0f, 192.0f, 54.0f);
    juce::Rectangle<float> nMod   (dx + 604.0f, dyTop + 14.0f, 192.0f, 54.0f);
    juce::Rectangle<float> nMic   (dx + 386.0f, dyBot,         410.0f, 52.0f);
    juce::Rectangle<float> nOut   (dx + 824.0f, dyTop + 56.0f, 228.0f, 70.0f);

    drawNode(nMidi, "MIDI + A4 TUNING",   "415-466Hz + 4-Way Touch + 88-Seed", Palette::kAmberWalnutHi);
    drawNode(nPhys, "16 PHYSICAL MODELS",  "Soft-Hit Absorb + 7 Pickups/Tubes", Palette::kBellBrassHi);
    drawNode(nPm,   "DUAL-BRANCH DX PM",   "1:1 Body + C:M Tine (PM MIX)",      Palette::kBluedSteelHi);
    drawNode(nAmp,  "PATH A: PREAMP & EQ", "12AX7/JFET/2x12/Tape + Phaser + EQ",Palette::kTubeEmberHi);
    drawNode(nMod,  "TREMOLO & BBD CHORUS","200A Mono / Suitcase Pan + Chorus", Palette::kCopperTealHi);
    drawNode(nMic,  "PATH B: EXTERNAL ACOUSTIC MIC (MONO / STEREO)", "Captures Key/Mallet/Tangent Movements + Pedal Whoosh + Faint Reed Air", Palette::kVerdigrisHi);
    drawNode(nOut,  "CONSOLE + ROOM FDN",  "Room -> Width -> Pure Float / Soft Clip", Palette::kOxideRustHi);

    drawArrow(nMidi.getRight(), nMidi.getCentreY() - 10.0f, nPhys.getX(), nPhys.getCentreY(), Palette::kBellBrassHi);
    drawArrow(nMidi.getRight(), nMidi.getCentreY() + 10.0f, nPm.getX(),   nPm.getCentreY(),   Palette::kBluedSteelHi);
    drawArrow(nPhys.getRight(), nPhys.getCentreY(),         nAmp.getX(),  nAmp.getCentreY() - 8.0f, Palette::kBellBrassHi);
    drawArrow(nPm.getRight(),   nPm.getCentreY(),           nAmp.getX(),  nAmp.getCentreY() + 10.0f, Palette::kBluedSteelHi);
    drawArrow(nAmp.getRight(),  nAmp.getCentreY(),          nMod.getX(),  nMod.getCentreY(),  Palette::kTubeEmberHi);
    drawArrow(nMod.getRight(),  nMod.getCentreY(),          nOut.getX(),  nOut.getCentreY() - 12.0f, Palette::kCopperTealHi);

    // Path B arrow from Physical Action/Reed down into External Acoustic Mic -> Console
    g.setColour(Palette::kVerdigrisHi);
    g.drawLine(nMidi.getCentreX(), nMidi.getBottom(), nMidi.getCentreX(), nMic.getCentreY(), 1.6f);
    drawArrow(nMidi.getCentreX(), nMic.getCentreY(), nMic.getX(), nMic.getCentreY(), Palette::kVerdigrisHi);
    drawArrow(nMic.getRight(), nMic.getCentreY(), nOut.getX(), nOut.getCentreY() + 16.0f, Palette::kVerdigrisHi);

    inner.removeFromTop(14.0f);

    // 2. Analyzer Legend Strip
    auto legBox = inner.removeFromTop(54.0f);
    g.setColour(juce::Colour(0xFF130F0C));
    g.fillRoundedRectangle(legBox, 6.0f);
    g.setColour(Palette::kDividerLine);
    g.drawRoundedRectangle(legBox, 6.0f, 1.0f);

    g.setColour(Palette::kBellBrassHi);
    g.setFont(makeFont(10.8f, juce::Font::bold));
    g.drawText("CENTER ANALYZER COLOR KEY:", legBox.reduced(14.0f, 6.0f).removeFromTop(16.0f), juce::Justification::centredLeft);

    g.setColour(Palette::kIvory);
    g.setFont(makeFont(10.4f, juce::Font::plain));
    g.drawText("BRASS STEM (1f) = Core Fundamental   |   COPPER-TEAL CIRCLES = Integer Harmonics (2f..5f)   |   RUST DIAMONDS = Stretched Inharmonic Modes   |   BLUED-STEEL = DX PM Sidebands   |   EMBER CURVE = Warmth + EQ Filter",
               legBox.reduced(14.0f, 6.0f).withTrimmedTop(18.0f), juce::Justification::centredLeft);

    inner.removeFromTop(14.0f);

    // 3. Six Instant Workshop Sound-Design Recipes (2 Columns x 3 Rows)
    g.setColour(Palette::kBellBrassHi);
    g.setFont(makeFont(12.2f, juce::Font::bold));
    g.drawText("QUICK SOUND-DESIGN RECIPES (TRY THESE IN 3 SECONDS):", inner.removeFromTop(20.0f), juce::Justification::centredLeft);
    inner.removeFromTop(4.0f);

    struct Recipe { const char* title; const char* body; juce::Colour col; };
    const Recipe recipes[6] = {
        { "1. Chewy Neo-Soul Rhodes Bark",
          "Select 'Iron Fork', set PICKUP GAP to 0.6 mm, BELL DECAY to 25 ms (dry woody tock), AMP DRIVE to 38% (12AX7), and dig into ff!\nAdd 15% ACOUSTIC PIANO MIC (STEREO HARP) for intimate studio hammer & pedal thump.",
          Palette::kBellBrassHi },
        { "2. Superstition Out-of-Phase Clavinet D6",
          "Select 'Clavinet String (D6)' + Matched Pickup, turn D6 PHASE C/D left to C-D 94% (Nasal Out-of-Phase Funk), RELEASE to 8 ms, YARN CHK to 65%!\nTurn D6 PHASE C/D right to C+D 100% for thick dual-pickup rock clav.",
          Palette::kOxideRustHi },
        { "3. Jazz vs. Concert Vibraphone Motor Fans",
          "Select 'Vibraphone (Motor)': turn MOTOR FANS left (77-100% Fan) to spin the 5.6 Hz tube butterfly fans; turn right (Still) for Concert Vibe!\nUse [PEDAL: HOLD] or CC64 sustain pedal to let the aluminum arch bars ring freely.",
          Palette::kCopperTealHi },
        { "4. Wurlitzer 200A Reedy Midrange Rasp",
          "Select 'Amber 200A', keep BELL CHIME low (20%) & BELL DECAY short (35 ms), click MONO TREM (5.5 Hz), and boost MID BITE (+2.5 dB)!\nLower PICKUP GAP toward 0.7 mm so hard chords bite the 150V comb slot.",
          Palette::kTubeEmberHi },
        { "5. 1983 LA Studio Stage 73 + DX7 Stack",
          "Start on any Stage 73 / Dyno Tine or CP-80 Wire preset, set PM RATIO to '1:14 E.Piano 1', raise PM MIX to 45%, and add BBD CHORUS!\nAdjust VEL > TONE in the 4-Way Velocity Matrix to control how fiercely hard strikes trigger DX bite.",
          Palette::kBluedSteelHi },
        { "6. Moving-Reed Soft-Hammer Absorption & Tuning",
          "Click [PEDAL: HOLD] on the top-right keyboard, click the BOTTOM of Middle C (loud ff), then click the TOP of Middle C (soft pp absorbs ~25%!).\nUse A4 TUNING (415-466 Hz) & [CLIP: OFF] in the top bar for 100% linear floating-point DAW output.",
          Palette::kVerdigrisHi }
    };

    float rColW = (inner.getWidth() - 16.0f) * 0.5f;
    float rRowH = (inner.getHeight() - 16.0f) / 3.0f;
    for (int i = 0; i < 6; ++i)
    {
        int col = i % 2;
        int row = i / 2;
        juce::Rectangle<float> rc(inner.getX() + static_cast<float>(col) * (rColW + 16.0f),
                                  inner.getY() + static_cast<float>(row) * (rRowH + 8.0f),
                                  rColW, rRowH);
        g.setColour(juce::Colour(0xFF14100D));
        g.fillRoundedRectangle(rc, 5.0f);
        g.setColour(recipes[i].col.withAlpha(0.55f));
        g.drawRoundedRectangle(rc, 5.0f, 1.1f);

        auto rIn = rc.reduced(12.0f, 7.0f);
        g.setColour(recipes[i].col);
        g.setFont(makeFont(12.0f, juce::Font::bold));
        g.drawText(recipes[i].title, rIn.removeFromTop(19.0f), juce::Justification::centredLeft);
        rIn.removeFromTop(2.0f);

        g.setColour(Palette::kParchment);
        g.setFont(makeFont(10.8f, juce::Font::plain));
        g.drawFittedText(recipes[i].body, rIn.toNearestInt(), juce::Justification::topLeft, 3);
    }
}

void FluxHarpAudioProcessorEditor::resized()
{
    if (guideOverlay_ != nullptr)
        guideOverlay_->setBounds(getLocalBounds());

    // Top Header Bar (Inset cleanly inside 22 px Walnut + Brass Frame)
    guideBtn_.setBounds(196, 10, 64, 22);

    // 8 Preset Category Quick-Filter Pills (x = 268 .. 664, width = 396 px)
    {
        float catX = 268.0f;
        float catW = 396.0f;
        float gap  = 3.0f;
        float pillW = (catW - gap * static_cast<float>(kNumPresetCats - 1)) / static_cast<float>(kNumPresetCats);
        for (int c = 0; c < kNumPresetCats; ++c)
        {
            catBtns_[static_cast<size_t>(c)].setBounds(
                juce::Rectangle<float>(catX + static_cast<float>(c) * (pillW + gap), 8.0f, pillW, 18.0f).toNearestInt());
        }
    }

    prevPresetBtn_.setBounds(268, 29, 24, 25);
    presetBox_.setBounds(295, 29, 342, 25);
    nextPresetBtn_.setBounds(640, 29, 24, 25);

    a4TuningTopLabel_.setBounds(674, 8, 96, 14);
    a4ResetBtn_.setBounds(776, 7, 38, 17);
    a4TuningSlider_.setBounds(672, 27, 144, 26);

    stereoWidthTopLabel_.setBounds(826, 8, 126, 14);
    stereoWidthSlider_.setBounds(822, 27, 132, 26);

    masterTrimTopLabel_.setBounds(964, 8, 66, 14);
    softClipBtn_.setBounds(1034, 7, 82, 17);
    masterTrimSlider_.setBounds(960, 27, 158, 26);

    outputMeterBounds_ = { 1126, 12, 46, 40 };
    panicBtn_.setBounds(1178, 18, 68, 28);

    const float xInner = 28.0f;
    const float wTotal = static_cast<float>(getWidth()) - 56.0f; // 1224 px
    const float halfW  = (wTotal - 12.0f) * 0.5f;

    // 3-Panel Interactive Visualizer & 2-Line Signal Manual Inspector Strip
    visualizer_.setBounds(static_cast<int>(xInner), 66, static_cast<int>(wTotal), 190);
    inspectorBounds_ = { static_cast<int>(xInner), 262, static_cast<int>(wTotal), 48 };

    // Dual Horizontal Ribbons (y = 316, h = 66)
    {
        juce::Rectangle<float> pmBody(xInner, 338.0f, halfW, 42.0f);
        auto r = pmBody.reduced(10.0f, 8.0f);
        pmRatioInlineLabel_.setBounds(r.removeFromLeft(44.0f).toNearestInt());
        pmRatioBox_.setBounds(r.removeFromLeft(138.0f).toNearestInt());
        r.removeFromLeft(8.0f);
        pmMixInlineLabel_.setBounds(r.removeFromLeft(50.0f).toNearestInt());
        pmMixSlider_.setBounds(r.removeFromLeft(142.0f).toNearestInt());
        r.removeFromLeft(8.0f);
        pmIndexInlineLabel_.setBounds(r.removeFromLeft(54.0f).toNearestInt());
        pmIndexSlider_.setBounds(r.toNearestInt());
    }
    {
        juce::Rectangle<float> velBody(xInner + halfW + 12.0f, 338.0f, halfW, 42.0f);
        auto r = velBody.reduced(10.0f, 3.0f);
        touchBox_.setBounds(r.removeFromLeft(132.0f).reduced(0.0f, 5.0f).toNearestInt());
        r.removeFromLeft(8.0f);

        juce::Slider* vSliders[4] = { &velLevelSlider_, &velToneSlider_, &velBellSlider_, &velActionSlider_ };
        juce::Label*  vLabels[4]  = { &velLevelLabel_,  &velToneLabel_,  &velBellLabel_,  &velActionLabel_ };
        float cellW = (r.getWidth() - 15.0f) / 4.0f;
        for (int i = 0; i < 4; ++i)
        {
            auto cell = r.removeFromLeft(cellW);
            vLabels[i]->setBounds(cell.removeFromTop(13.0f).toNearestInt());
            vSliders[i]->setBounds(cell.reduced(0.0f, 1.0f).toNearestInt());
            if (i < 3)
                r.removeFromLeft(5.0f);
        }
    }

    // 3x2 Functional Module Card Grid
    float colW  = (wTotal - 24.0f) / 3.0f;
    float x1    = xInner;
    float x2    = x1 + colW + 12.0f;
    float x3    = x2 + colW + 12.0f;
    float row1Y = 390.0f;
    float row2Y = 620.0f;
    float cardH = 222.0f;

    auto layoutCardKnobs = [](juce::Rectangle<float> cardBox,
                              juce::Slider** sliders,
                              juce::Label** labels,
                              int count)
    {
        auto inner = cardBox.withTrimmedTop(55.0f).reduced(5.0f, 5.0f);
        float w = inner.getWidth() / static_cast<float>(count);
        for (int i = 0; i < count; ++i)
        {
            auto col = inner.removeFromLeft(w);
            labels[i]->setBounds(col.removeFromTop(17.0f).toNearestInt());
            sliders[i]->setBounds(col.toNearestInt());
        }
    };

    // Card 1: Resonator, Pickup & Bell (5 Knobs)
    {
        juce::Rectangle<float> box(x1, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        float halfShelf = (shelf.getWidth() - 6.0f) * 0.5f;
        modelBox_.setBounds(shelf.removeFromLeft(halfShelf + 14.0f).toNearestInt());
        shelf.removeFromLeft(6.0f);
        pickupBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[5] = { &pickupDistanceSlider_, &pickupSymmetrySlider_, &coilInductanceSlider_, &chimeLevelSlider_, &bellDecaySlider_ };
        juce::Label*  l[5] = { &pickupDistanceLabel_,  &pickupSymmetryLabel_,  &coilInductanceLabel_,  &chimeLevelLabel_,  &bellDecayLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }

    // Card 2: Inharmonics & Envelope (5 Knobs)
    {
        juce::Rectangle<float> box(x2, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        inharmAlgoBox_.setBounds(shelf.removeFromLeft(148.0f).toNearestInt());
        shelf.removeFromLeft(5.0f);

        juce::TextButton* pills[5] = { &ratio123Btn_, &ratio135Btn_, &ratio124Btn_, &ratioNatBtn_, &ratioBellBtn_ };
        float pillW = (shelf.getWidth() - 12.0f) / 5.0f;
        for (int i = 0; i < 5; ++i)
        {
            pills[i]->setBounds(shelf.removeFromLeft(pillW).toNearestInt());
            if (i < 4)
                shelf.removeFromLeft(3.0f);
        }

        juce::Slider* s[5] = { &inharmonicitySlider_, &hammerHardnessSlider_, &bloomThresholdSlider_, &tonebarSustainSlider_, &releaseTimeSlider_ };
        juce::Label*  l[5] = { &inharmonicityLabel_,  &hammerHardnessLabel_,  &bloomThresholdLabel_,  &tonebarSustainLabel_,  &releaseTimeLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }

    // Card 3: Action, Pedal & 88-Seed (6 Knobs)
    {
        juce::Rectangle<float> box(x3, row1Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        seedDiceBtn_.setBounds(shelf.removeFromRight(44.0f).toNearestInt());
        shelf.removeFromRight(4.0f);
        seedNextBtn_.setBounds(shelf.removeFromRight(22.0f).toNearestInt());
        shelf.removeFromRight(2.0f);
        reedSeedSlider_.setBounds(shelf.removeFromRight(62.0f).toNearestInt());
        shelf.removeFromRight(2.0f);
        seedPrevBtn_.setBounds(shelf.removeFromRight(22.0f).toNearestInt());
        shelf.removeFromRight(6.0f);
        reedStyleBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[6] = { &strikePositionSlider_, &keyWoodSlider_, &damperNoiseSlider_, &pedalNoiseSlider_, &unevennessSlider_, &strikeJitterSlider_ };
        juce::Label*  l[6] = { &strikePositionLabel_,  &keyWoodLabel_,  &damperNoiseLabel_,  &pedalNoiseLabel_,  &unevennessLabel_,  &strikeJitterLabel_ };
        layoutCardKnobs(box, s, l, 6);
    }

    // Card 4: Acoustic Piano Mic (4 Knobs)
    {
        juce::Rectangle<float> box(x1, row2Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        micModeInlineLabel_.setBounds(shelf.removeFromLeft(66.0f).toNearestInt());
        float btnW = (shelf.getWidth() - 6.0f) * 0.5f;
        micMonoBtn_.setBounds(shelf.removeFromLeft(btnW).toNearestInt());
        shelf.removeFromLeft(6.0f);
        micStereoBtn_.setBounds(shelf.toNearestInt());

        juce::Slider* s[4] = { &micLevelSlider_, &micMovementsSlider_, &micAirSlider_, &micToneSlider_ };
        juce::Label*  l[4] = { &micLevelLabel_,  &micMovementsLabel_,  &micAirLabel_,  &micToneLabel_ };
        layoutCardKnobs(box, s, l, 4);
    }

    // Card 5: Preamp, Phaser & Bipolar 3-Band EQ (5 Knobs)
    {
        juce::Rectangle<float> box(x2, row2Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        preampInlineLabel_.setBounds(shelf.removeFromLeft(58.0f).toNearestInt());
        preampModelBox_.setBounds(shelf.toNearestInt());

        juce::Slider* s[5] = { &preampDriveSlider_, &phaserMixSlider_, &bassBoostSlider_, &midEqSlider_, &bellTrebleSlider_ };
        juce::Label*  l[5] = { &preampDriveLabel_,  &phaserMixLabel_,  &bassBoostLabel_,  &midEqLabel_,  &bellTrebleLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }

    // Card 6: Tremolo, Chorus & Space (5 Knobs)
    {
        juce::Rectangle<float> box(x3, row2Y, colW, cardH);
        auto shelf = box.withTrimmedTop(23.0f).removeFromTop(28.0f).reduced(8.0f, 3.0f);
        float pillW = (shelf.getWidth() - 12.0f) / 3.0f;
        tremOffBtn_.setBounds(shelf.removeFromLeft(pillW).toNearestInt());
        shelf.removeFromLeft(6.0f);
        tremMonoBtn_.setBounds(shelf.removeFromLeft(pillW).toNearestInt());
        shelf.removeFromLeft(6.0f);
        tremSuitcaseBtn_.setBounds(shelf.toNearestInt());

        juce::Slider* s[5] = { &vibRateSlider_, &vibDepthSlider_, &vibStereoSlider_, &chorusMixSlider_, &roomMixSlider_ };
        juce::Label*  l[5] = { &vibRateLabel_,  &vibDepthLabel_,  &vibStereoLabel_,  &chorusMixLabel_,  &roomMixLabel_ };
        layoutCardKnobs(box, s, l, 5);
    }
}
