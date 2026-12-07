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
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

private:
    void setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& name, const juce::String& helpText);
    void registerHelp(juce::Component& comp, const juce::String& helpText);
    void syncMicModeButtons();

    FluxHarpAudioProcessor& audioProcessor_;
    FluxHarpUI::FluxHarpLookAndFeel lookAndFeel_;
    FluxHarpUI::FluxHarpVisualizer visualizer_;

    // Top Header Selectors
    juce::ComboBox modelBox_, pickupBox_, touchBox_, presetBox_;
    juce::Label    modelLabel_, pickupLabel_, touchLabel_;
    juce::TextButton prevPresetBtn_{ "<" };
    juce::TextButton nextPresetBtn_{ ">" };

    // Live Plain-English Help Guide Bar
    juce::Label helpBarLabel_;
    juce::String defaultHelpText_;
    std::unordered_map<const juce::Component*, juce::String> helpMap_;

    // Bay 1: Reed & Pickup Sound (5 Knobs)
    juce::Slider pickupDistanceSlider_, pickupSymmetrySlider_, coilInductanceSlider_, tonebarSustainSlider_, chimeLevelSlider_;
    juce::Label  pickupDistanceLabel_,  pickupSymmetryLabel_,  coilInductanceLabel_,  tonebarSustainLabel_,  chimeLevelLabel_;

    // Bay 2: Hammer, Action & Seeded Reed Randomness (Header Seed Strip + 6 Knobs)
    juce::ComboBox   reedStyleBox_;
    juce::TextButton seedPrevBtn_{ "-" };
    juce::Slider     reedSeedSlider_;
    juce::TextButton seedNextBtn_{ "+" };
    juce::TextButton seedDiceBtn_{ "RND" };

    juce::Slider hammerHardnessSlider_, bloomThresholdSlider_, keyWoodSlider_, damperNoiseSlider_, unevennessSlider_, strikeJitterSlider_;
    juce::Label  hammerHardnessLabel_,  bloomThresholdLabel_,  keyWoodLabel_,  damperNoiseLabel_,  unevennessLabel_,  strikeJitterLabel_;

    // Bay 3: Acoustic Piano Microphone (Mono / Stereo buttons + 3 Knobs)
    juce::TextButton micMonoBtn_{ "MONO" };
    juce::TextButton micStereoBtn_{ "STEREO" };
    juce::Slider micLevelSlider_, micMovementsSlider_, micAirSlider_;
    juce::Label  micLevelLabel_,  micMovementsLabel_,  micAirLabel_;

    // Bay 4: Tube Preamp & 3-Band EQ (4 Knobs)
    juce::Slider preampDriveSlider_, bassBoostSlider_, midEqSlider_, bellTrebleSlider_;
    juce::Label  preampDriveLabel_,  bassBoostLabel_,  midEqLabel_,  bellTrebleLabel_;

    // Bay 5: Motion, Space & Level (6 Knobs)
    juce::Slider vibRateSlider_, vibDepthSlider_, vibStereoSlider_, chorusMixSlider_, roomMixSlider_, masterTrimSlider_;
    juce::Label  vibRateLabel_,  vibDepthLabel_,  vibStereoLabel_,  chorusMixLabel_,  roomMixLabel_,  masterTrimLabel_;

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboBoxAttachment> modelAttach_, pickupAttach_, touchAttach_, reedStyleAttach_;
    std::unique_ptr<SliderAttachment> reedSeedAttach_;
    std::unique_ptr<SliderAttachment> pickupDistanceAttach_, pickupSymmetryAttach_, coilInductanceAttach_, tonebarSustainAttach_, chimeLevelAttach_;
    std::unique_ptr<SliderAttachment> hammerHardnessAttach_, bloomThresholdAttach_, keyWoodAttach_, damperNoiseAttach_, unevennessAttach_, strikeJitterAttach_;
    std::unique_ptr<SliderAttachment> micLevelAttach_, micMovementsAttach_, micAirAttach_;
    std::unique_ptr<SliderAttachment> preampDriveAttach_, bassBoostAttach_, midEqAttach_, bellTrebleAttach_;
    std::unique_ptr<SliderAttachment> vibRateAttach_, vibDepthAttach_, vibStereoAttach_, chorusMixAttach_, roomMixAttach_, masterTrimAttach_;

    int lastSyncedProgram_ = -1;
    bool lastSyncedStereoMic_ = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FluxHarpAudioProcessorEditor)
};
