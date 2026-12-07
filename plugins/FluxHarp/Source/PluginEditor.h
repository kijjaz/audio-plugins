#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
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
    void setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& name);

    FluxHarpAudioProcessor& audioProcessor_;
    FluxHarpUI::FluxHarpLookAndFeel lookAndFeel_;
    FluxHarpUI::FluxHarpVisualizer visualizer_;

    // Top Header Bar
    juce::ComboBox modelBox_;
    juce::Label modelLabel_;
    juce::ComboBox presetBox_;
    juce::TextButton prevPresetBtn_{ "<" };
    juce::TextButton nextPresetBtn_{ ">" };

    // Bay 1: Flux Pickup & Cantilever
    juce::Slider pickupDistanceSlider_, pickupSymmetrySlider_, coilInductanceSlider_, tonebarSustainSlider_;
    juce::Label  pickupDistanceLabel_,  pickupSymmetryLabel_,  coilInductanceLabel_,  tonebarSustainLabel_;

    // Bay 2: Wooden Key & Action Mechanics
    juce::Slider keyWoodSlider_, hammerHardnessSlider_, bloomThresholdSlider_, damperNoiseSlider_;
    juce::Label  keyWoodLabel_,  hammerHardnessLabel_,  bloomThresholdLabel_,  damperNoiseLabel_;

    // Bay 3: 88-Key Unevenness & Preamp Tone
    juce::Slider unevennessSlider_, preampDriveSlider_, bassBoostSlider_, bellTrebleSlider_;
    juce::Label  unevennessLabel_,  preampDriveLabel_,  bassBoostLabel_,  bellTrebleLabel_;

    // Bay 4: Incandescent Lamp Vibrato & Master
    juce::Slider vibRateSlider_, vibDepthSlider_, vibStereoSlider_, roomMixSlider_, masterTrimSlider_;
    juce::Label  vibRateLabel_,  vibDepthLabel_,  vibStereoLabel_,  roomMixLabel_,  masterTrimLabel_;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboBoxAttachment> modelAttach_;
    std::unique_ptr<SliderAttachment> pickupDistanceAttach_, pickupSymmetryAttach_, coilInductanceAttach_, tonebarSustainAttach_;
    std::unique_ptr<SliderAttachment> keyWoodAttach_, hammerHardnessAttach_, bloomThresholdAttach_, damperNoiseAttach_;
    std::unique_ptr<SliderAttachment> unevennessAttach_, preampDriveAttach_, bassBoostAttach_, bellTrebleAttach_;
    std::unique_ptr<SliderAttachment> vibRateAttach_, vibDepthAttach_, vibStereoAttach_, roomMixAttach_, masterTrimAttach_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FluxHarpAudioProcessorEditor)
};

