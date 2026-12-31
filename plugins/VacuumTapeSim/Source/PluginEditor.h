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
    void updateViewMode();
    void applyQuickTpMode(int tpModeIdx);

    VacuumTapeSimAudioProcessor& audioProcessor;
    vts::CarbonGoldLookAndFeel customLookAndFeel;
    juce::Component content;
    juce::TooltipWindow tooltipWindow { this, 500 };

    static constexpr int kBaseWidth = 960;
    static constexpr int kBaseHeight = 720;

    float leftReelAngle = 0.0f;
    float rightReelAngle = 0.25f;
    float tapePackPhase = 0.35f;
    float tubeGlow = 0.2f;
    float tubeSag = 0.0f;
    bool tpOverLatched = false;

    // Decaying peak-hold indicators for dual L/R header meter bridge
    float holdInL = 0.0f, holdInR = 0.0f;
    float holdOutL = 0.0f, holdOutR = 0.0f;

    juce::Rectangle<int> meterBridgeBounds;
    juce::Rectangle<int> leftReelBounds { 42, 271, 142, 142 };
    juce::Rectangle<int> rightReelBounds { kBaseWidth - 184, 271, 142, 142 };

    std::unique_ptr<vts::AnalysisPanelComponent> analysisPanel;

    // Header bar controls
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox   presetBox;
    juce::TextButton nextPresetBtn { ">" };

    juce::TextButton   slotABtn    { "A" };
    juce::TextButton   slotBBtn    { "B" };
    juce::TextButton   copyABBtn   { "A>B" };
    juce::ToggleButton deltaBtn    { "DELTA" };
    juce::ToggleButton hqBtn       { "HQ 8x" };
    juce::ToggleButton bypassBtn   { "BYP" };
    juce::ComboBox     zoomBox;

    // Recessed Deck-Plate Bays (v1.2.0 Mix-Bus & Mastering Transfer Console)
    juce::ComboBox ironModeBox;
    juce::Slider   ironDriveSlider, sagHpfSlider, hfReproSlider;
    juce::Label    ironDriveLabel, sagHpfLabel, hfReproLabel;

    juce::ComboBox matrixModeBox;
    juce::ComboBox monitorModeBox;
    juce::ComboBox tpModeBox;
    juce::Slider   sideDriveSlider, widthSlider, monoBassSlider, tpCeilingSlider;
    juce::Label    sideDriveLabel, widthLabel, monoBassLabel, tpCeilingLabel;

    // Easy-Mode Quick-Start Role Pills & Mastering Ceiling Buttons
    juce::TextButton easyProBtn    { "MODE: EASY" };
    juce::TextButton pillMixBus    { "MIX BUS GLUE" };
    juce::TextButton pillMaster    { "MASTER POLISH" };
    juce::TextButton pillWarm      { "WARM VINTAGE" };
    juce::TextButton pillLoFi      { "LO-FI TAPE" };
    juce::TextButton ceilStreamBtn { "LIMITER" };
    juce::TextButton ceilLoudBtn   { "SOFT CLIP" };
    juce::TextButton ceilOffBtn    { "OFF" };

    // Mode Strip controls
    juce::ComboBox     formulaBox;
    juce::Label        formulaLabel;
    juce::ComboBox     eqBox;
    juce::Label        eqLabel;
    juce::ComboBox     oversampleBox;
    juce::Label        oversampleLabel;
    juce::ToggleButton tzfButton      { "TZF" };
    juce::ToggleButton tapeStopButton { "TAPE STOP" };
    juce::ToggleButton mixLockButton  { "MIX LOCK" };
    juce::ToggleButton autoGainButton { "AUTO GAIN" };

    // 14 Precision Rotary Controls (7 + 7 Balanced Mastering Deck Grid)
    juce::Slider driveSlider, sagSlider, biasSlider, asymSlider, ipsSlider, headBumpSlider, hissSlider;
    juce::Slider wowSlider, flutterSlider, scrapeSlider, linkSlider, xtalkSlider, mixSlider, outputSlider;

    juce::Label driveLabel, sagLabel, biasLabel, asymLabel, ipsLabel, headBumpLabel, hissLabel;
    juce::Label wowLabel, flutterLabel, scrapeLabel, linkLabel, xtalkLabel, mixLabel, outputLabel;

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> driveAtt, sagAtt, biasAtt, asymAtt, ipsAtt, headBumpAtt, hissAtt;
    std::unique_ptr<SliderAttachment> wowAtt, flutterAtt, scrapeAtt, linkAtt, xtalkAtt, mixAtt, outputAtt;
    std::unique_ptr<SliderAttachment> ironDriveAtt, sagHpfAtt, hfReproAtt;
    std::unique_ptr<SliderAttachment> sideDriveAtt, widthAtt, monoBassAtt, tpCeilingAtt;
    std::unique_ptr<ButtonAttachment> autoGainAtt, tzfAtt, tapeStopAtt, deltaAtt, hqAtt, bypassAtt;
    std::unique_ptr<ComboBoxAttachment> formulaAtt, eqAtt, oversampleAtt;
    std::unique_ptr<ComboBoxAttachment> ironModeAtt, matrixModeAtt, monitorModeAtt, tpModeAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VacuumTapeSimAudioProcessorEditor)
};
