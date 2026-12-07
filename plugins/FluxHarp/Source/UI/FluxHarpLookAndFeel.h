#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace FluxHarpUI
{

class FluxHarpLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FluxHarpLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFF3E5AB));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xFF141210));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xFF3A3228));

        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF181512));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xFFF5E6C8));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF5C4B36));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xFFE5A93C));

        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xFF181512));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xFFF5E6C8));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xFF4A3820));

        setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF241F1A));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xFFEAD7B7));
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& /*slider*/) override
    {
        auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                             static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
        float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        float cx = bounds.getCentreX();
        float cy = bounds.getCentreY();
        float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Outer track arc
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, radius * 0.88f, radius * 0.88f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xFF2A241E));
        g.strokePath(bgArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active amber/copper value arc
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius * 0.88f, radius * 0.88f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(juce::Colour(0xFFE5A93C));
        g.strokePath(valArc, juce::PathStrokeType(3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Brushed aluminum/bronze skirted vintage knob body
        float knobR = radius * 0.68f;
        juce::ColourGradient bodyGrad(juce::Colour(0xFF3A332C), cx - knobR * 0.4f, cy - knobR * 0.5f,
                                      juce::Colour(0xFF171411), cx + knobR * 0.6f, cy + knobR * 0.6f, true);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

        //Metallic cap ring
        g.setColour(juce::Colour(0xFF735E44));
        g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.4f);

        // Inner cap
        float capR = knobR * 0.72f;
        g.setColour(juce::Colour(0xFF241F1B));
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // Pointer line
        juce::Path pointer;
        float pLen = knobR * 0.88f;
        pointer.addRoundedRectangle(-1.6f, -pLen, 3.2f, pLen * 0.55f, 1.2f);
        g.setColour(juce::Colour(0xFFFFD27D));
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }
};

} // namespace FluxHarpUI

