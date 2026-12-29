#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/CarbonGoldLookAndFeel.h"
#include "UI/AnalysisPanelComponent.h"

class VacuumTapeSimAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit VacuumTapeSimAudioProcessorEditor(VacuumTapeSimAudioProcessor&);
    ~VacuumTapeSimAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void applyZoom(int zoomPct);

    VacuumTapeSimAudioProcessor& audioProcessor;
    vts::CarbonGoldLookAndFeel customLookAndFeel;
    juce::Component content;

    static constexpr int kBaseWidth = 960;
    static constexpr int kBaseHeight = 720;

    float leftReelAngle = 0.0f;
    float rightReelAngle = 0.25f;
    float tapePackPhase = 0.35f;
    float tubeGlow = 0.2f;
    float tubeSag = 0.0f;
    bool clipLatched = false;
    juce::Rectangle<int> meterBridgeBounds;

    std::unique_ptr<vts::AnalysisPanelComponent> analysisPanel;

    // Header bar controls
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox   presetBox;
    juce::TextButton nextPresetBtn { ">" };

    juce::TextButton slotABtn    { "A" };
    juce::TextButton slotBBtn    { "B" };
    juce::TextButton copyABBtn   { "A>B" };
    juce::ToggleButton hqBtn     { "HQ 8x" };
    juce::ToggleButton bypassBtn { "BYP" };
    juce::ComboBox   zoomBox;

    // Mode Strip controls
    juce::ComboBox formulaBox;
    juce::Label    formulaLabel;
    juce::ComboBox eqBox;
    juce::Label    eqLabel;
    juce::ComboBox oversampleBox;
    juce::Label    oversampleLabel;
    juce::ToggleButton autoGainButton { "AUTO GAIN" };

    // 13 Precision Rotary Controls
    juce::Slider driveSlider, sagSlider, biasSlider, asymSlider, ipsSlider, hissSlider;
    juce::Slider wowSlider, flutterSlider, scrapeSlider, linkSlider, xtalkSlider, mixSlider, outputSlider;

    juce::Label driveLabel, sagLabel, biasLabel, asymLabel, ipsLabel, hissLabel;
    juce::Label wowLabel, flutterLabel, scrapeLabel, linkLabel, xtalkLabel, mixLabel, outputLabel;

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> driveAtt, sagAtt, biasAtt, asymAtt, ipsAtt, hissAtt;
    std::unique_ptr<SliderAttachment> wowAtt, flutterAtt, scrapeAtt, linkAtt, xtalkAtt, mixAtt, outputAtt;
    std::unique_ptr<ButtonAttachment> autoGainAtt, hqAtt, bypassAtt;
    std::unique_ptr<ComboBoxAttachment> formulaAtt, eqAtt, oversampleAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VacuumTapeSimAudioProcessorEditor)
};
