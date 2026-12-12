#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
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
    void resized() override;
    void timerCallback() override;

private:
    struct HelpEntry
    {
        juce::String title;
        juce::String description;
        juce::String paramId; // Optional APVTS parameter ID for live current-value display
    };

    void setupKnob(juce::Slider& slider,
                   juce::Label& label,
                   const juce::String& name,
                   const juce::String& paramId,
                   const juce::String& helpTitle,
                   const juce::String& helpBody);

    void registerHelp(juce::Component& comp,
                      const juce::String& helpTitle,
                      const juce::String& helpBody,
                      const juce::String& paramId = {});

    void syncMicModeButtons();
    void updateHoverInspector();

    FluxHarpAudioProcessor& audioProcessor_;
    FluxHarpUI::FluxHarpLookAndFeel lookAndFeel_;
    FluxHarpUI::FluxHarpVisualizer visualizer_;
    juce::TooltipWindow tooltipWindow_{ this, 260 };

    // Top Master Bar: Preset Browser, Stereo Width, Output Trim & Panic
    juce::ComboBox   presetBox_;
    juce::TextButton prevPresetBtn_{ "<" };
    juce::TextButton nextPresetBtn_{ ">" };
    juce::Slider     stereoWidthSlider_, masterTrimSlider_;
    juce::Label      presetTopLabel_, stereoWidthTopLabel_, masterTrimTopLabel_;
    juce::TextButton panicBtn_{ "NOTES OFF" };

    // Dedicated Live Hover Explanation Banner (Zero-Flicker)
    juce::Label helpBarLabel_;
    juce::String defaultHelpText_;
    std::unordered_map<const juce::Component*, HelpEntry> helpMap_;

    // Ribbon Left: PM Tone & Bell Layer (Mixable 2-Op Phase Modulation)
    juce::Label    pmRatioInlineLabel_, pmMixInlineLabel_, pmIndexInlineLabel_;
    juce::ComboBox pmRatioBox_;
    juce::Slider   pmMixSlider_, pmIndexSlider_;

    // Ribbon Right: Velocity Curve & 4-Way Velocity Mapping Matrix
    juce::ComboBox touchBox_;
    juce::Label    velLevelLabel_, velToneLabel_, velBellLabel_, velActionLabel_;
    juce::Slider   velLevelSlider_, velToneSlider_, velBellSlider_, velActionSlider_;

    // Card 1: Reed, Pickup & Bell Tone (16 Resonators + 7 Pickups + 5 Knobs including BELL DECAY!)
    juce::ComboBox modelBox_, pickupBox_;
    juce::Slider   pickupDistanceSlider_, pickupSymmetrySlider_, coilInductanceSlider_, chimeLevelSlider_, bellDecaySlider_;
    juce::Label    pickupDistanceLabel_,  pickupSymmetryLabel_,  coilInductanceLabel_,  chimeLevelLabel_,  bellDecayLabel_;

    // Card 2: Inharmonics & Envelope (Inharm Algo Dropdown + 5 Quick Ratio Pills + 5 Knobs!)
    juce::ComboBox   inharmAlgoBox_;
    juce::TextButton ratio123Btn_{ "1:2:3" };
    juce::TextButton ratio135Btn_{ "1:3:5" };
    juce::TextButton ratio124Btn_{ "1:2:4" };
    juce::TextButton ratioNatBtn_{ "NAT" };
    juce::TextButton ratioBellBtn_{ "BELL" };
    juce::Slider     inharmonicitySlider_, hammerHardnessSlider_, bloomThresholdSlider_, tonebarSustainSlider_, releaseTimeSlider_;
    juce::Label      inharmonicityLabel_,  hammerHardnessLabel_,  bloomThresholdLabel_,  tonebarSustainLabel_,  releaseTimeLabel_;

    // Card 3: Strike Position, Action Mechanics, Pedal Noise & Seeded Reed Randomness (6 Knobs)
    juce::ComboBox   reedStyleBox_;
    juce::TextButton seedPrevBtn_{ "-" };
    juce::Slider     reedSeedSlider_;
    juce::TextButton seedNextBtn_{ "+" };
    juce::TextButton seedDiceBtn_{ "RND" };
    juce::Slider     strikePositionSlider_, keyWoodSlider_, damperNoiseSlider_, pedalNoiseSlider_, unevennessSlider_, strikeJitterSlider_;
    juce::Label      strikePositionLabel_,  keyWoodLabel_,  damperNoiseLabel_,  pedalNoiseLabel_,  unevennessLabel_,  strikeJitterLabel_;

    // Card 4: Acoustic Piano Microphone (Mono / Stereo Buttons + 4 Knobs)
    juce::Label      micModeInlineLabel_;
    juce::TextButton micMonoBtn_{ "MONO (CENTER)" };
    juce::TextButton micStereoBtn_{ "STEREO (HARP)" };
    juce::Slider     micLevelSlider_, micMovementsSlider_, micAirSlider_, micToneSlider_;
    juce::Label      micLevelLabel_,  micMovementsLabel_,  micAirLabel_,  micToneLabel_;

    // Card 5: Preamp Circuit, Phaser & 3-Band EQ (Preamp Dropdown + 5 Knobs)
    juce::Label    preampInlineLabel_;
    juce::ComboBox preampModelBox_;
    juce::Slider   preampDriveSlider_, phaserMixSlider_, bassBoostSlider_, midEqSlider_, bellTrebleSlider_;
    juce::Label    preampDriveLabel_,  phaserMixLabel_,  bassBoostLabel_,  midEqLabel_,  bellTrebleLabel_;

    // Card 6: Tremolo, Chorus & Space (Quick Tremolo Pills + 5 Knobs)
    juce::TextButton tremOffBtn_{ "TREM OFF" };
    juce::TextButton tremMonoBtn_{ "MONO TREM" };
    juce::TextButton tremSuitcaseBtn_{ "SUITCASE PAN" };
    juce::Slider     vibRateSlider_, vibDepthSlider_, vibStereoSlider_, chorusMixSlider_, roomMixSlider_;
    juce::Label      vibRateLabel_,  vibDepthLabel_,  vibStereoLabel_,  chorusMixLabel_,  roomMixLabel_;

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboBoxAttachment> modelAttach_, pickupAttach_, touchAttach_, reedStyleAttach_, preampModelAttach_;
    std::unique_ptr<ComboBoxAttachment> inharmAlgoAttach_, pmRatioAttach_;
    std::unique_ptr<SliderAttachment> pmMixAttach_, pmIndexAttach_;
    std::unique_ptr<SliderAttachment> velLevelAttach_, velToneAttach_, velBellAttach_, velActionAttach_;
    std::unique_ptr<SliderAttachment> reedSeedAttach_, stereoWidthAttach_, masterTrimAttach_;
    std::unique_ptr<SliderAttachment> pickupDistanceAttach_, pickupSymmetryAttach_, coilInductanceAttach_, chimeLevelAttach_, bellDecayAttach_;
    std::unique_ptr<SliderAttachment> inharmonicityAttach_, hammerHardnessAttach_, bloomThresholdAttach_, tonebarSustainAttach_, releaseTimeAttach_;
    std::unique_ptr<SliderAttachment> strikePositionAttach_, keyWoodAttach_, damperNoiseAttach_, pedalNoiseAttach_, unevennessAttach_, strikeJitterAttach_;
    std::unique_ptr<SliderAttachment> micLevelAttach_, micMovementsAttach_, micAirAttach_, micToneAttach_;
    std::unique_ptr<SliderAttachment> preampDriveAttach_, phaserMixAttach_, bassBoostAttach_, midEqAttach_, bellTrebleAttach_;
    std::unique_ptr<SliderAttachment> vibRateAttach_, vibDepthAttach_, vibStereoAttach_, chorusMixAttach_, roomMixAttach_;

    int lastSyncedProgram_ = -1;
    bool lastSyncedStereoMic_ = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FluxHarpAudioProcessorEditor)
};
