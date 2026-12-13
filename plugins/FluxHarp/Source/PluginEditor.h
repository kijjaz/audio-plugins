#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <unordered_map>
#include "PluginProcessor.h"
#include "UI/FluxHarpLookAndFeel.h"
#include "UI/FluxHarpVisualizer.h"

class FluxHarpAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit FluxHarpAudioProcessorEditor(FluxHarpAudioProcessor&);
    ~FluxHarpAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void timerCallback() override;

private:
    struct HelpEntry
    {
        juce::String category;
        juce::Colour accent;
        juce::String title;
        juce::String description;
        juce::String paramId;
    };

    void setupKnob(juce::Slider& slider,
                   juce::Label& label,
                   const juce::String& name,
                   const juce::String& paramId,
                   juce::Colour arcColour,
                   const juce::String& category,
                   const juce::String& helpTitle,
                   const juce::String& helpBody,
                   bool bipolar = false);

    void registerHelp(juce::Component& comp,
                      const juce::String& category,
                      juce::Colour accent,
                      const juce::String& helpTitle,
                      const juce::String& helpBody,
                      const juce::String& paramId = {});

    void rebuildPresetMenuForCategory(int categoryIdx, bool jumpToFirstInCat);
    void stepFilteredPreset(int delta);
    void syncMicModeButtons();
    void updateDynamicModelLabels(int modelIdx);
    void updateDependentControlDimming();
    void updateHoverInspector();
    void toggleGuideOverlay(bool shouldShow);
    void drawSignalGuideOverlay(juce::Graphics& g, juce::Rectangle<float> bounds);

    FluxHarpAudioProcessor& audioProcessor_;
    FluxHarpUI::FluxHarpLookAndFeel lookAndFeel_;
    FluxHarpUI::FluxHarpVisualizer visualizer_;
    std::unique_ptr<juce::Component> guideOverlay_;
    juce::TooltipWindow tooltipWindow_{ this, 380 };
    juce::Image chassisImage_;

    // Top Master Header Bar: Guide Toggle, Category Filter Pills, Preset Browser, Width, Output, Meter & Panic
    juce::TextButton guideBtn_{ "? GUIDE" };
    static constexpr int kNumPresetCats = 8;
    std::array<juce::TextButton, kNumPresetCats> catBtns_;
    int activeCategoryIdx_ = 0; // 0=ALL, 1=TINE, 2=REED, 3=CLAV/WIRE, 4=MALLET, 5=FM/DX, 6=GLASS/BOW, 7=MIC/FX

    juce::ComboBox   presetBox_;
    juce::TextButton prevPresetBtn_{ "<" };
    juce::TextButton nextPresetBtn_{ ">" };
    juce::Slider     a4TuningSlider_, stereoWidthSlider_, masterTrimSlider_;
    juce::Label      a4TuningTopLabel_, stereoWidthTopLabel_, masterTrimTopLabel_;
    juce::TextButton a4ResetBtn_{ "440" };
    juce::TextButton softClipBtn_{ "CLIP: OFF" };
    juce::TextButton panicBtn_{ "ALL OFF" };
    juce::Rectangle<int> outputMeterBounds_;

    // Two-Line Signal Manual Inspector State (Zero Truncation!)
    juce::Rectangle<int> inspectorBounds_;
    juce::String infoCategory_{ "SIGNAL MANUAL" };
    juce::Colour infoAccent_{ FluxHarpUI::Palette::kBellBrassHi };
    juce::String infoTitle_{ "HOVER OR TURN ANY CONTROL TO INSPECT ITS PHYSICAL MECHANISM & SOUND ROLE" };
    juce::String infoValueBadge_;
    juce::String infoDetail_{ "Tip: Filter presets by instrument type above, click [PEDAL: UP] on the right keyboard to hold notes, or click [? GUIDE] for signal routing." };
    std::unordered_map<const juce::Component*, HelpEntry> helpMap_;

    // Ribbon Left: Dual-Branch PM / DX Tone & Bell Layer
    juce::Label    pmRatioInlineLabel_, pmMixInlineLabel_, pmIndexInlineLabel_;
    juce::ComboBox pmRatioBox_;
    juce::Slider   pmMixSlider_, pmIndexSlider_;

    // Ribbon Right: Master Velocity Curve & 4-Way Velocity Mapping Matrix
    juce::ComboBox touchBox_;
    juce::Label    velLevelLabel_, velToneLabel_, velBellLabel_, velActionLabel_;
    juce::Slider   velLevelSlider_, velToneSlider_, velBellSlider_, velActionSlider_;

    // Card 1: Resonator, Pickup & Bell (16 Resonators + 7 Pickups + 5 Bell-Brass Knobs)
    juce::ComboBox modelBox_, pickupBox_;
    juce::Slider   pickupDistanceSlider_, pickupSymmetrySlider_, coilInductanceSlider_, chimeLevelSlider_, bellDecaySlider_;
    juce::Label    pickupDistanceLabel_,  pickupSymmetryLabel_,  coilInductanceLabel_,  chimeLevelLabel_,  bellDecayLabel_;

    // Card 2: Inharmonics & Envelope (6 Dispersion Algos + 5 Quick Ratio Pills + 5 Oxide-Rust Knobs)
    juce::ComboBox   inharmAlgoBox_;
    juce::TextButton ratio123Btn_{ "1:2:3" };
    juce::TextButton ratio135Btn_{ "1:3:5" };
    juce::TextButton ratio124Btn_{ "1:2:4" };
    juce::TextButton ratioNatBtn_{ "NAT" };
    juce::TextButton ratioBellBtn_{ "BELL" };
    juce::Slider     inharmonicitySlider_, hammerHardnessSlider_, bloomThresholdSlider_, tonebarSustainSlider_, releaseTimeSlider_;
    juce::Label      inharmonicityLabel_,  hammerHardnessLabel_,  bloomThresholdLabel_,  tonebarSustainLabel_,  releaseTimeLabel_;

    // Card 3: Strike, Action, Pedal & 88-Seed (6 Amber-Walnut Knobs)
    juce::ComboBox   reedStyleBox_;
    juce::TextButton seedPrevBtn_{ "-" };
    juce::Slider     reedSeedSlider_;
    juce::TextButton seedNextBtn_{ "+" };
    juce::TextButton seedDiceBtn_{ "RND" };
    juce::Slider     strikePositionSlider_, keyWoodSlider_, damperNoiseSlider_, pedalNoiseSlider_, unevennessSlider_, strikeJitterSlider_;
    juce::Label      strikePositionLabel_,  keyWoodLabel_,  damperNoiseLabel_,  pedalNoiseLabel_,  unevennessLabel_,  strikeJitterLabel_;

    // Card 4: Acoustic Piano Microphone (Mono / Stereo + 4 Verdigris Patina Knobs)
    juce::Label      micModeInlineLabel_;
    juce::TextButton micMonoBtn_{ "MONO (CENTER)" };
    juce::TextButton micStereoBtn_{ "STEREO (HARP)" };
    juce::Slider     micLevelSlider_, micMovementsSlider_, micAirSlider_, micToneSlider_;
    juce::Label      micLevelLabel_,  micMovementsLabel_,  micAirLabel_,  micToneLabel_;

    // Card 5: Preamp, Phaser & Bipolar 3-Band EQ (Preamp Selector + 5 Tube-Ember Knobs)
    juce::Label    preampInlineLabel_;
    juce::ComboBox preampModelBox_;
    juce::Slider   preampDriveSlider_, phaserMixSlider_, bassBoostSlider_, midEqSlider_, bellTrebleSlider_;
    juce::Label    preampDriveLabel_,  phaserMixLabel_,  bassBoostLabel_,  midEqLabel_,  bellTrebleLabel_;

    // Card 6: Tremolo, Chorus & Space (Quick Tremolo Pills + 5 Copper-Teal Knobs)
    juce::TextButton tremOffBtn_{ "TREM OFF" };
    juce::TextButton tremMonoBtn_{ "MONO TREM" };
    juce::TextButton tremSuitcaseBtn_{ "SUITCASE PAN" };
    juce::Slider     vibRateSlider_, vibDepthSlider_, vibStereoSlider_, chorusMixSlider_, roomMixSlider_;
    juce::Label      vibRateLabel_,  vibDepthLabel_,  vibStereoLabel_,  chorusMixLabel_,  roomMixLabel_;

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ComboBoxAttachment> modelAttach_, pickupAttach_, touchAttach_, reedStyleAttach_, preampModelAttach_;
    std::unique_ptr<ComboBoxAttachment> inharmAlgoAttach_, pmRatioAttach_;
    std::unique_ptr<SliderAttachment> pmMixAttach_, pmIndexAttach_;
    std::unique_ptr<SliderAttachment> velLevelAttach_, velToneAttach_, velBellAttach_, velActionAttach_;
    std::unique_ptr<SliderAttachment> reedSeedAttach_, a4TuningAttach_, stereoWidthAttach_, masterTrimAttach_;
    std::unique_ptr<ButtonAttachment> softClipAttach_;
    std::unique_ptr<SliderAttachment> pickupDistanceAttach_, pickupSymmetryAttach_, coilInductanceAttach_, chimeLevelAttach_, bellDecayAttach_;
    std::unique_ptr<SliderAttachment> inharmonicityAttach_, hammerHardnessAttach_, bloomThresholdAttach_, tonebarSustainAttach_, releaseTimeAttach_;
    std::unique_ptr<SliderAttachment> strikePositionAttach_, keyWoodAttach_, damperNoiseAttach_, pedalNoiseAttach_, unevennessAttach_, strikeJitterAttach_;
    std::unique_ptr<SliderAttachment> micLevelAttach_, micMovementsAttach_, micAirAttach_, micToneAttach_;
    std::unique_ptr<SliderAttachment> preampDriveAttach_, phaserMixAttach_, bassBoostAttach_, midEqAttach_, bellTrebleAttach_;
    std::unique_ptr<SliderAttachment> vibRateAttach_, vibDepthAttach_, vibStereoAttach_, chorusMixAttach_, roomMixAttach_;

    int   lastSyncedProgram_   = -1;
    int   lastDynamicModelIdx_ = -1;
    bool  lastSyncedStereoMic_ = true;
    bool  showGuideOverlay_    = false;
    float smoothMeterL_        = 0.0f;
    float smoothMeterR_        = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FluxHarpAudioProcessorEditor)
};
