#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"
#include "UI/MultibandCrossoverView.h"
#include "UI/ScopeComponent.h"
#include "UI/TransferCurveComponent.h"

class FriedTofuMBAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit FriedTofuMBAudioProcessorEditor(FriedTofuMBAudioProcessor&);
    ~FriedTofuMBAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

    int getSelectedBand() const noexcept { return selectedBand; }
    void setSelectedBand(int band);

private:
    void timerCallback() override;
    void updateBandControls();
    void applyZoom(int zoomPct);
    void applyBandLinkDelta(const juce::String& suffix, float newVal, float& prevVal);

    FriedTofuMBAudioProcessor& audioProcessor;
    FriedTofuUI::FriedTofuLookAndFeel customLookAndFeel;
    juce::Component content;

    static constexpr int kBaseWidth = 940;
    static constexpr int kBaseHeight = 680;
    int selectedBand { 1 };
    bool clipLatched { false };
    bool isApplyingLink { false };
    float prevLinkDrive = 0.0f, prevLinkZ = 0.0f, prevLinkCap = 0.0f, prevLinkTone = 20000.0f;
    float prevLinkDyn = 0.0f, prevLinkWidth = 100.0f, prevLinkGain = 0.0f;
    juce::Rectangle<int> meterBounds;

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

    // Visualizers
    FriedTofuUI::MultibandCrossoverView crossoverView;
    FriedTofuUI::ScopeComponent scopeComponent;
    FriedTofuUI::TransferCurveComponent transferCurveComponent;

    // Band Selector Bar
    juce::TextButton bandSelectButtons[3];
    juce::ToggleButton bandLinkBtn { "LINK BANDS" };

    // Active Band Controls
    juce::Slider bandDriveSlider, bandNetworkZSlider, bandCapSlider, bandToneSlider, bandDynSlider, bandWidthSlider, bandGainSlider;
    juce::Label  bandDriveLabel, bandNetworkZLabel, bandCapLabel, bandToneLabel, bandDynLabel, bandWidthLabel, bandGainLabel;
    juce::ComboBox diodeACombo, diodeBCombo, bandRoutingCombo;
    juce::Label diodeALabel, diodeBLabel, bandRoutingLabel;
    juce::ToggleButton muteToggle { "MUTE" };
    juce::ToggleButton soloToggle { "SOLO" };
    juce::ToggleButton bypassToggle { "BYPASS" };

    // Master Bottom Bar
    juce::Slider xoverLowSlider, xoverHighSlider, masterDriveSlider, masterMixSlider, masterTrimSlider;
    juce::Label  xoverLowLabel, xoverHighLabel, masterDriveLabel, masterMixLabel, masterTrimLabel;
    juce::ComboBox oversampleCombo, crossoverModeCombo;
    juce::Label oversampleLabel, crossoverModeLabel;
    juce::ToggleButton autoGainBtn { "AUTO GAIN" };
    juce::ToggleButton deltaBtn { "DELTA" };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BtnAtt    = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAtt> masterDriveAtt, masterTrimAtt, masterMixAtt, xoverLowAtt, xoverHighAtt;
    std::unique_ptr<ComboAtt> osAtt, xoverModeAtt;
    std::unique_ptr<BtnAtt> autoGainAtt, deltaAtt, bandLinkAtt, hqAtt, softBypassAtt;

    std::unique_ptr<SliderAtt> bandDriveAtt, bandZAtt, bandCapAtt, bandToneAtt, bandDynAtt, bandWidthAtt, bandGainAtt;
    std::unique_ptr<ComboAtt> diodeAAtt, diodeBAtt, bandRoutingAtt;
    std::unique_ptr<BtnAtt> muteAtt, soloAtt, bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FriedTofuMBAudioProcessorEditor)
};
