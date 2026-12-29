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
    static constexpr int kBaseWidth  = 1120;
    static constexpr int kBaseHeight = 700;

    explicit TeppanyakiAudioProcessorEditor(TeppanyakiAudioProcessor&);
    ~TeppanyakiAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    // Headless UI preview helpers for automated multi-state & multi-scale screenshot verification
    juce::Image renderHeadlessPreview(bool forceCurveView = false, bool forceRayView = false);

private:
    class CanvasComponent : public juce::Component
    {
    public:
        explicit CanvasComponent(TeppanyakiAudioProcessorEditor& owner) : owner_(owner) {}
        void paint(juce::Graphics& g) override             { owner_.paintCanvas(g); }
        void paintOverChildren(juce::Graphics& g) override { owner_.paintCanvasOverlay(g); }
        void mouseDown(const juce::MouseEvent& e) override { owner_.handleCanvasMouseDown(e); }
    private:
        TeppanyakiAudioProcessorEditor& owner_;
    };

    struct HelpEntry
    {
        juce::String category;
        juce::Colour accent;
        juce::String title;
        juce::String description;
        juce::String paramId;
    };

    void paintCanvas(juce::Graphics& g);
    void paintCanvasOverlay(juce::Graphics& g);
    void handleCanvasMouseDown(const juce::MouseEvent& e);
    void layoutCanvas();
    void applyZoomScale(float newScale);
    void syncZoomBoxToScale(float scale);

    void setupKnob(juce::Slider& slider,
                   juce::Label& label,
                   const juce::String& text,
                   const juce::String& subCaption,
                   const juce::String& paramId,
                   juce::Colour accent,
                   const juce::String& category,
                   const juce::String& helpTitle,
                   const juce::String& helpBody,
                   bool bipolar = false,
                   bool triggersCurvePeek = false,
                   bool isHero = false,
                   int modType = 0);

    void registerHelp(juce::Component& comp,
                      const juce::String& category,
                      juce::Colour accent,
                      const juce::String& helpTitle,
                      const juce::String& helpBody,
                      const juce::String& paramId = {});

    void rebuildPresetMenu(int categoryIdx, bool loadFirstInCat);
    void stepPreset(int delta);
    void selectPreampModel(int modelIdx);
    void syncModeButtons();
    void updateHoverInspector();
    void triggerCurvePeek() noexcept { curvePeekFrames_ = 58; }

    void drawSubplateCard(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title, juce::Colour accent) const;
    void drawKnobSubCaptions(juce::Graphics& g) const;
    void drawBroadcastMeterBridge(juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawAnalogStrainMeter(juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawDamperMotorAndCurveWindow(juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawDualTraceAnalyzerOverlay(juce::Graphics& g, juce::Rectangle<float> r, float alpha) const;
    void drawTopologyStrip(juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawDecayTelemetryPill(juce::Graphics& g, juce::Rectangle<int> cardBounds) const;
    void drawDynamicsTelemetryPill(juce::Graphics& g, juce::Rectangle<int> pillBounds) const;
    void drawSignalGuideOverlay(juce::Graphics& g, juce::Rectangle<float> bounds) const;

    struct KnobCaptionSpec
    {
        const juce::Slider* slider = nullptr;
        juce::String        caption;
        juce::Colour        accent;
    };

    TeppanyakiAudioProcessor&           audioProcessor_;
    TeppanyakiUI::TeppanyakiLookAndFeel lookAndFeel_;
    CanvasComponent                     canvas_;
    TeppanyakiUI::TeppanyakiPlateView   plateView_;
    juce::TooltipWindow                 tooltipWindow_{ &canvas_, 420 };

    // Photorealistic Nano Banana Hardware Assets
    juce::Image chassisImg_;
    juce::Image strainMeterImg_;
    juce::Image damperMotorImg_;

    // 4-Zone Top Master Broadcast Console Bar Controls
    juce::ComboBox   catBox_;
    int              activeCategoryIdx_ = 0;
    juce::TextButton prevPresetBtn_{ "<" };
    juce::ComboBox   presetBox_;
    juce::TextButton nextPresetBtn_{ ">" };
    juce::TextButton mixLockBtn_{ "LOCK" };

    juce::TextButton slotABtn_{ "A" };
    juce::TextButton slotBBtn_{ "B" };
    juce::TextButton copyABBtn_{ "A>B" };
    juce::TextButton bypassBtn_{ "BYP" };
    juce::ComboBox   zoomBox_;
    juce::TextButton guideBtn_{ "?" };

    juce::Rectangle<int> headerBounds_;
    juce::Rectangle<int> meterBounds_;
    juce::Rectangle<int> inspectorBounds_;
    juce::Rectangle<int> strainMeterBounds_;
    juce::Rectangle<int> motorWindowBounds_;
    juce::Rectangle<int> topologyStripBounds_;
    juce::Rectangle<int> card1Bounds_, card2Bounds_, card3Bounds_, card4Bounds_;
    juce::Rectangle<int> dynPillBounds_;

    // Two-Line Signal Manual Inspector
    juce::String infoCategory_{ "SIGNAL MANUAL" };
    juce::Colour infoAccent_{ TeppanyakiUI::Palette::kTungstenGold };
    juce::String infoTitle_{ "HOVER, DRAG, OR CLICK ANY VALUE READOUT TO TYPE EXACT SETTINGS" };
    juce::String infoValueBadge_{ "v0.0.4" };
    juce::String infoDetail_{ "Shift-drag for 10x fine precision, double-click knobs to snap to brass detents, or drag the bottom-right corner (80% - 140% zoom)." };
    std::unordered_map<const juce::Component*, HelpEntry> helpMap_;
    std::vector<KnobCaptionSpec>                          knobCaptions_;

    // Right Hardware Tower Controls
    juce::TextButton mechViewBtn_{ "MECH" };
    juce::TextButton curveViewBtn_{ "CURVE" };
    juce::TextButton damperBrakeBtn_{ "DAMPER BRAKE (CHOKE)" };
    juce::TextButton freezeBtn_{ "CRYO FREEZE" };
    juce::TextButton monoDrvBtn_{ "MONO COIL" };
    juce::TextButton dualDrvBtn_{ "DUAL STEREO" };
    juce::ComboBox   qualityBox_;
    juce::TextButton hqBounceBtn_{ "HQ 48K" };

    // Card 1: Plate Metallurgy & Geometry
    juce::ComboBox alloyBox_;
    juce::Slider   sizeSlider_, thicknessSlider_, tensionSlider_;
    juce::Label    sizeLabel_,  thicknessLabel_,  tensionLabel_;

    // Card 2: 3-DoF Reverb Time & Von Karman Sizzle
    juce::Slider decaySlider_, bassMultSlider_, highDampSlider_, sizzleSlider_, airSlider_;
    juce::Label  decayLabel_,  bassMultLabel_,  highDampLabel_,  sizzleLabel_,  airLabel_;

    // Card 3: Abbey / EMT Tone Strip, Preamp & Bloom
    juce::TextButton preCleanBtn_{ "CLEAN" };
    juce::TextButton preV54Btn_{ "V54 TUBE" };
    juce::TextButton pre162Btn_{ "162 FET" };
    juce::Slider     lowCutSlider_, tiltSlider_, highCutSlider_, bloomSlider_;
    juce::Label      lowCutLabel_,  tiltLabel_,  highCutLabel_,  bloomLabel_;

    // Card 4: Tempo Pre-Delay, Ducking & Output
    juce::TextButton syncBtn_{ "SYNC" };
    juce::Slider     preDelaySlider_, preDelayDivSlider_, duckSlider_, widthSlider_, mixSlider_, trimSlider_;
    juce::Label      preDelayLabel_,  duckLabel_,         widthLabel_, mixLabel_,    trimLabel_;

    bool  showGuideOverlay_    = false;
    bool  curveViewPinned_     = false;
    bool  suppressZoomHandler_ = false;
    bool  editorReady_         = false;
    int   curvePeekFrames_     = 0;
    float curveBlend_          = 0.0f;
    float smoothNeedlePct_     = 0.0f;
    float smoothGapMm_         = 16.0f;
    TeppanyakiDSP::WavefieldSnapshot latestSnap_{};

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ComboBoxAttachment> alloyAttach_, qualityAttach_;
    std::unique_ptr<ButtonAttachment>   damperBrakeAttach_, freezeAttach_, hqBounceAttach_, syncAttach_;
    std::unique_ptr<SliderAttachment>   sizeAttach_, thicknessAttach_, tensionAttach_;
    std::unique_ptr<SliderAttachment>   decayAttach_, bassMultAttach_, highDampAttach_, sizzleAttach_, airAttach_;
    std::unique_ptr<SliderAttachment>   lowCutAttach_, tiltAttach_, highCutAttach_, bloomAttach_;
    std::unique_ptr<SliderAttachment>   preDelayAttach_, preDelayDivAttach_, duckAttach_, widthAttach_, mixAttach_, trimAttach_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TeppanyakiAudioProcessorEditor)
};
