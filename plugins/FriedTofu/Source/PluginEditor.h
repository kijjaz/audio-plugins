#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"
#include "UI/ScopeComponent.h"
#include "UI/TransferCurveComponent.h"

class FriedTofuAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FriedTofuAudioProcessorEditor(FriedTofuAudioProcessor&);
    ~FriedTofuAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void applyZoom(int zoomPct);

    FriedTofuAudioProcessor& audioProcessor;
    FriedTofuUI::FriedTofuLookAndFeel customLookAndFeel;
    juce::Component content;

    static constexpr int kBaseWidth = 880;
    static constexpr int kBaseHeight = 580;
    bool clipLatched = false;
    juce::Rectangle<int> meterBounds;

    FriedTofuUI::ScopeComponent scopeComponent;
    FriedTofuUI::TransferCurveComponent transferCurveComponent;

    // Header Bar
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox   presetCombo;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton slotABtn { "A" };
    juce::TextButton slotBBtn { "B" };
    juce::TextButton copyABBtn { "A>B" };
    juce::ToggleButton hqBtn { "HQ 8x" };
    juce::ToggleButton bypassBtn { "BYP" };
    juce::ComboBox   zoomCombo;

    // Quick Character Pills
    juce::TextButton pillGlue { "Glue SYM" };
    juce::TextButton pillMojo { "Mojo SYM" };
    juce::TextButton pillAsym { "Si+Ge ASYM" };
    juce::TextButton pillLed  { "LED Stack" };

    // Rotary Controls (8 knobs)
    juce::Slider driveSlider, networkZSlider, capSlider, tightSlider, toneSlider, dynSlider, mixSlider, trimSlider;
    juce::Label  driveLabel, networkZLabel, capLabel, tightLabel, toneLabel, dynLabel, mixLabel, trimLabel;

    // Selectors
    juce::ComboBox diodeACombo, diodeBCombo, oversampleCombo, routingCombo;
    juce::Label diodeALabel, diodeBLabel, oversampleLabel, routingLabel;
    juce::ToggleButton autoGainBtn { "AUTO GAIN" };
    juce::ToggleButton deltaBtn { "DELTA" };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BtnAtt    = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> driveAtt, zAtt, capAtt, tightAtt, toneAtt, dynAtt, mixAtt, trimAtt;
    std::unique_ptr<ComboAtt> diodeAAtt, diodeBAtt, osAtt, routingAtt;
    std::unique_ptr<BtnAtt> autoGainAtt, deltaAtt, hqAtt, bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FriedTofuAudioProcessorEditor)
};
