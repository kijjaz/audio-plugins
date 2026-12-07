#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace BrocaUI
{

class BrocaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour kBgObsidian   { 0xff0b0f15 };
    static inline const juce::Colour kPanelSlate   { 0xff131a24 };
    static inline const juce::Colour kPanelRecess  { 0xff0e141d };
    static inline const juce::Colour kBorderSteel  { 0xff253244 };
    static inline const juce::Colour kPhosphorCyan { 0xff38e2ff };
    static inline const juce::Colour kCorticalAmb  { 0xffffad3b };
    static inline const juce::Colour kAlertCoral   { 0xffff5468 };
    static inline const juce::Colour kTextBright   { 0xffe8f0f8 };
    static inline const juce::Colour kTextMuted    { 0xff8596ab };

    BrocaLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, kBgObsidian);
        setColour(juce::Slider::textBoxTextColourId, kTextBright);
        setColour(juce::Slider::textBoxBackgroundColourId, kPanelRecess);
        setColour(juce::Slider::textBoxOutlineColourId, kBorderSteel.withAlpha(0.6f));
        setColour(juce::ComboBox::backgroundColourId, kPanelRecess);
        setColour(juce::ComboBox::textColourId, kTextBright);
        setColour(juce::ComboBox::outlineColourId, kBorderSteel);
        setColour(juce::ComboBox::arrowColourId, kPhosphorCyan);
        setColour(juce::PopupMenu::backgroundColourId, kPanelSlate);
        setColour(juce::PopupMenu::textColourId, kTextBright);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, kPhosphorCyan.withAlpha(0.22f));
        setColour(juce::PopupMenu::highlightedTextColourId, kPhosphorCyan);
        setColour(juce::TextButton::buttonColourId, kPanelSlate);
        setColour(juce::TextButton::buttonOnColourId, kPhosphorCyan.withAlpha(0.24f));
        setColour(juce::TextButton::textColourOffId, kTextMuted);
        setColour(juce::TextButton::textColourOnId, kPhosphorCyan);
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float rx = centre.x - radius;
        const float ry = centre.y - radius;
        const float rw = radius * 2.0f;
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        const bool isLatent = slider.getComponentID().startsWith("latent");
        const juce::Colour accent = isLatent ? kCorticalAmb : kPhosphorCyan;

        // Outer track arc
        const float arcRadius = radius - 2.5f;
        juce::Path bgArc;
        bgArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(kBorderSteel.withAlpha(0.65f));
        g.strokePath(bgArc, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc (bipolar from 12 o'clock if symmetric around 0)
        const bool isBipolar = (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0
                             && std::abs(slider.getMinimum() + slider.getMaximum()) < 0.01);
        const float startValAngle = isBipolar ? (rotaryStartAngle + rotaryEndAngle) * 0.5f : rotaryStartAngle;

        juce::Path valArc;
        valArc.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f, startValAngle, angle, true);
        g.setColour(accent.withAlpha(0.28f));
        g.strokePath(valArc, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(accent);
        g.strokePath(valArc, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Machined anodized knob body
        const float bodyR = radius * 0.74f;
        juce::ColourGradient bodyGrad(juce::Colour(0xff232f40), centre.x - bodyR * 0.5f, centre.y - bodyR,
                                      juce::Colour(0xff0f151e), centre.x + bodyR * 0.5f, centre.y + bodyR, false);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        g.setColour(juce::Colour(0xff35465e));
        g.drawEllipse(centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

        // Pointer notch
        juce::Path pointer;
        const float pLen = bodyR * 0.82f;
        pointer.addRoundedRectangle(-1.3f, -pLen, 2.6f, bodyR * 0.52f, 1.2f);
        g.setColour(accent);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));

        juce::ignoreUnused(rx, ry, rw);
    }

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool toggled = button.getToggleState();
        const bool isBypass = (button.getComponentID() == "bypass");
        const bool isHold   = (button.getComponentID() == "hold");

        juce::Colour activeCol = isBypass ? kAlertCoral : (isHold ? kCorticalAmb : kPhosphorCyan);
        juce::Colour fill = toggled ? activeCol.withAlpha(0.22f) : backgroundColour;
        if (shouldDrawButtonAsDown)
            fill = fill.brighter(0.15f);
        else if (shouldDrawButtonAsHighlighted)
            fill = fill.brighter(0.08f);

        g.setColour(fill);
        g.fillRoundedRectangle(bounds, 4.5f);

        g.setColour(toggled ? activeCol : kBorderSteel);
        g.drawRoundedRectangle(bounds, 4.5f, toggled ? 1.4f : 1.0f);
    }
};

} // namespace BrocaUI
