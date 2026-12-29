#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>

namespace vts
{

class CarbonGoldLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CarbonGoldLookAndFeel();
    ~CarbonGoldLookAndFeel() override = default;

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    juce::Label* createSliderTextBox(juce::Slider& slider) override;

    static void drawTapeReel(juce::Graphics& g, juce::Rectangle<float> bounds, float rotationAngle, float tapeFillRatio);
    static void drawVacuumTube(juce::Graphics& g, juce::Rectangle<float> bounds, float glowAmount, float sagAmount);

    static const juce::Colour carbonMatte;
    static const juce::Colour carbonDark;
    static const juce::Colour carbonPanel;
    static const juce::Colour goldAccent;
    static const juce::Colour goldHighlight;
    static const juce::Colour amberGlow;
    static const juce::Colour textOffWhite;
    static const juce::Colour textMuted;
};

} // namespace vts
