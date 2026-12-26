#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <unordered_map>
#include "PluginProcessor.h"
#include "UI/TeppanyakiLookAndFeel.h"
#include "UI/TeppanyakiPlateView.h"

class TeppanyakiAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit TeppanyakiAudioProcessorEditor(TeppanyakiAudioProcessor&);
    ~TeppanyakiAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void timerCallback() override;

    // Headless UI preview helper for automated screenshot verification
    juce::Image renderHeadlessPreview();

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
                   const juce::String& text,
                   const juce::String& paramId,
                   juce::Colour accent,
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

    void rebuildPresetMenu(int categoryIdx, bool loadFirstInCat);
    void stepPreset(int delta);
    void syncModeButtons();
    void updateHoverInspector();
    void drawSubplateCard(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title, juce::Colour accent) const;
    void drawAnalogStrainMeter(juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawDamperMotorWindow(juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawTopologyStrip(juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawSignalGuideOverlay(juce::Graphics& g, juce::Rectangle<float> bounds) const;

    TeppanyakiAudioProcessor&           audioProcessor_;
    TeppanyakiUI::TeppanyakiLookAndFeel lookAndFeel_;
    TeppanyakiUI::TeppanyakiPlateView   plateView_;
    juce::TooltipWindow                 tooltipWindow_{ this, 420 };

    // Photorealistic Nano Banana Hardware Assets
    juce::Image chassisImg_;
    juce::Image strainMeterImg_;
    juce::Image damperMotorImg_;

    // Top Console Bar Controls
    juce::TextButton guideBtn_{ "? GUIDE" };
    static constexpr int kNumCats = 6;
    std::array<juce::TextButton, kNumCats> catBtns_;
    int activeCategoryIdx_ = 0;

    juce::TextButton prevPresetBtn_{ "<" };
    juce::ComboBox   presetBox_;
    juce::TextButton nextPresetBtn_{ ">" };

    juce::TextButton slotABtn_{ "A" };
    juce::TextButton slotBBtn_{ "B" };
    juce::TextButton copyABBtn_{ "A>B" };
    juce::TextButton bypassBtn_{ "BYP" };

    juce::Rectangle<int> headerBounds_;
    juce::Rectangle<int> meterBounds_;
    juce::Rectangle<int> inspectorBounds_;
    juce::Rectangle<int> strainMeterBounds_;
    juce::Rectangle<int> motorWindowBounds_;
    juce::Rectangle<int> topologyStripBounds_;
    juce::Rectangle<int> card1Bounds_, card2Bounds_, card3Bounds_;

    // Two-Line Signal Manual Inspector
    juce::String infoCategory_{ "SIGNAL MANUAL" };
    juce::Colour infoAccent_{ TeppanyakiUI::Palette::kTungstenGold };
    juce::String infoTitle_{ "HOVER OR ADJUST ANY CONTROL TO INSPECT ITS PLATE PHYSICS & STUDIO ROLE" };
    juce::String infoValueBadge_{ "v0.0.2" };
    juce::String infoDetail_{ "Drag the voice-coil Driver or L/R Piezo Pickups across the suspended metal sheet, drive VK SIZZLE into the red zone, or clamp DAMPER BRAKE." };
    std::unordered_map<const juce::Component*, HelpEntry> helpMap_;

    // Right Hardware Tower Controls
    juce::TextButton damperBrakeBtn_{ "DAMPER BRAKE (FELT CHOKE)" };
    juce::TextButton monoDrvBtn_{ "MONO COIL" };
    juce::TextButton dualDrvBtn_{ "DUAL STEREO" };
    juce::ComboBox   qualityBox_;
    juce::TextButton hqBounceBtn_{ "HQ 48K" };

    // Card 1: Plate Metallurgy & Geometry
    juce::ComboBox alloyBox_;
    juce::Slider   sizeSlider_, thicknessSlider_, tensionSlider_;
    juce::Label    sizeLabel_,  thicknessLabel_,  tensionLabel_;

    // Card 2: Porous Damper & Teppan Von Karman Sizzle
    juce::Slider lowDecaySlider_, highDecaySlider_, sizzleSlider_, airSlider_;
    juce::Label  lowDecayLabel_,  highDecayLabel_,  sizzleLabel_,  airLabel_;

    // Card 3: Studio Pre-Delay & Output
    juce::Slider preDelaySlider_, lowCutSlider_, widthSlider_, mixSlider_, trimSlider_;
    juce::Label  preDelayLabel_,  lowCutLabel_,  widthLabel_,  mixLabel_,  trimLabel_;

    bool  showGuideOverlay_ = false;
    float smoothNeedlePct_  = 0.0f;
    float smoothGapMm_      = 12.2f;
    TeppanyakiDSP::WavefieldSnapshot latestSnap_{};

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ComboBoxAttachment> alloyAttach_, qualityAttach_;
    std::unique_ptr<ButtonAttachment>   damperBrakeAttach_, hqBounceAttach_;
    std::unique_ptr<SliderAttachment>   sizeAttach_, thicknessAttach_, tensionAttach_;
    std::unique_ptr<SliderAttachment>   lowDecayAttach_, highDecayAttach_, sizzleAttach_, airAttach_;
    std::unique_ptr<SliderAttachment>   preDelayAttach_, lowCutAttach_, widthAttach_, mixAttach_, trimAttach_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TeppanyakiAudioProcessorEditor)
};
