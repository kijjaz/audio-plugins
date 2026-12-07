#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "UI/BrocaLookAndFeel.h"
#include "UI/BrocaVisualizer.h"
#include <array>
#include <memory>

class BrocaAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit BrocaAudioProcessorEditor(BrocaAudioProcessor&);
    ~BrocaAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct KnobControl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob(KnobControl& kc, const juce::String& paramId, const juce::String& title, const juce::String& suffix = {});
    void refreshHeaderState();
    void promptLoadBroca();
    void promptSaveBroca();

    BrocaAudioProcessor& processor_;
    BrocaUI::BrocaLookAndFeel lnf_;
    BrocaUI::BrocaVisualizer visualizer_;

    // Header Controls
    juce::ComboBox voiceCombo_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> voiceAttachment_;
    juce::TextButton loadModelBtn_ { "LOAD" };
    juce::TextButton saveModelBtn_ { "SAVE" };
    juce::ComboBox presetCombo_;

    juce::TextButton btnA_ { "A" };
    juce::TextButton btnB_ { "B" };
    juce::TextButton btnCopyAB_ { "A>B" };

    juce::TextButton holdBtn_   { "HOLD" };
    juce::TextButton ecoBtn_    { "ECO" };
    juce::TextButton bypassBtn_ { "BYP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> holdAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ecoAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment_;

    juce::TextButton zeroLatentsBtn_ { "ZERO Z" };

    // Pitch & MIDI Controls
    juce::ComboBox pitchModeCombo_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> pitchModeAttachment_;
    juce::Label pitchSemiLabel_;
    juce::Slider pitchSemiSlider_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchSemiAttachment_;
    juce::Label pitchCentsLabel_;
    juce::Slider pitchCentsSlider_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchCentsAttachment_;

    // Advanced Monophonic Controls
    juce::ComboBox monoPriorityCombo_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> monoPriorityAttachment_;
    juce::Label monoGlideLabel_;
    juce::Slider monoGlideSlider_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> monoGlideAttachment_;
    juce::TextButton monoLegatoBtn_  { "LEGATO" };
    juce::TextButton monoRetrigBtn_  { "RETRIG" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoLegatoAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoRetrigAttachment_;

    // Pitch Bend & Vibrato Controls
    juce::Label pbRangeLabel_, vibRateLabel_, vibDepthLabel_, mwVibLabel_;
    juce::Slider pbRangeSlider_, vibRateSlider_, vibDepthSlider_, mwVibSlider_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pbRangeAttachment_, vibRateAttachment_, vibDepthAttachment_, mwVibAttachment_;

    // 8 Cortical Latent Knobs (Z0..Z7)
    std::array<KnobControl, 8> latentKnobs_;

    // 8 Acoustic & Output Conditioning Knobs
    std::array<KnobControl, 8> macroKnobs_;

    std::unique_ptr<juce::FileChooser> fileChooser_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BrocaAudioProcessorEditor)
};
