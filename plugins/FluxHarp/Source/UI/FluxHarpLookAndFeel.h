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
        setColour(juce::Slider::trackColourId, juce::Colour(0xFFE5A93C));
        setColour(juce::Slider::backgroundColourId, juce::Colour(0xFF28221C));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xFFFFD27D));

        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF161310));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xFFF5E6C8));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xFF5C4B36));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xFFE5A93C));

        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xFF181512));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xFFF5E6C8));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xFF4A3820));

        setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF241F1A));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xFFEAD7B7));

        setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xFA1A1612));
        setColour(juce::TooltipWindow::textColourId, juce::Colour(0xFFF7EBD2));
        setColour(juce::TooltipWindow::outlineColourId, juce::Colour(0xFFE5A93C));
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& /*slider*/) override
    {
        auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                             static_cast<float>(width), static_cast<float>(height)).reduced(3.5f);
        float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        float cx = bounds.getCentreX();
        float cy = bounds.getCentreY();
        float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Outer track arc
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, radius * 0.88f, radius * 0.88f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xFF2A241E));
        g.strokePath(bgArc, juce::PathStrokeType(3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active amber/copper value arc
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius * 0.88f, radius * 0.88f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(juce::Colour(0xFFE5A93C));
        g.strokePath(valArc, juce::PathStrokeType(3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Brushed aluminum/bronze skirted vintage knob body
        float knobR = radius * 0.68f;
        juce::ColourGradient bodyGrad(juce::Colour(0xFF3E362E), cx - knobR * 0.4f, cy - knobR * 0.5f,
                                      juce::Colour(0xFF171411), cx + knobR * 0.6f, cy + knobR * 0.6f, true);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

        // Metallic cap ring
        g.setColour(juce::Colour(0xFF7A6448));
        g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.3f);

        // Inner cap
        float capR = knobR * 0.72f;
        g.setColour(juce::Colour(0xFF241F1B));
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // Pointer line
        juce::Path pointer;
        float pLen = knobR * 0.88f;
        pointer.addRoundedRectangle(-1.6f, -pLen, 3.2f, pLen * 0.56f, 1.2f);
        g.setColour(juce::Colour(0xFFFFD27D));
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }

    juce::Rectangle<int> getTooltipBounds(const juce::String& tipText,
                                          juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override
    {
        juce::AttributedString s = buildTooltipText(tipText);
        juce::TextLayout tl;
        tl.createLayoutWithBalancedLineLengths(s, 330.0f);

        int w = static_cast<int>(std::ceil(tl.getWidth())) + 24;
        int h = static_cast<int>(std::ceil(tl.getHeight())) + 18;

        return juce::Rectangle<int>(screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 18,
                                    screenPos.y + 18,
                                    w, h).constrainedWithin(parentArea.reduced(6));
    }

    void drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        juce::Rectangle<float> box(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);

        g.setColour(juce::Colour(0xF717130F));
        g.fillRoundedRectangle(box, 6.0f);

        g.setColour(juce::Colour(0xFFE5A93C));
        g.drawRoundedRectangle(box, 6.0f, 1.4f);

        juce::AttributedString s = buildTooltipText(text);
        juce::TextLayout tl;
        tl.createLayoutWithBalancedLineLengths(s, static_cast<float>(width - 24));
        tl.draw(g, juce::Rectangle<float>(12.0f, 9.0f, static_cast<float>(width - 24), static_cast<float>(height - 18)));
    }

private:
    static juce::AttributedString buildTooltipText(const juce::String& raw)
    {
        juce::AttributedString s;
        s.setJustification(juce::Justification::topLeft);
        s.setLineSpacing(2.0f);

        int colonIdx = raw.indexOfChar(':');
        if (colonIdx > 0 && colonIdx < 48)
        {
            juce::String title = raw.substring(0, colonIdx).trim();
            juce::String body  = raw.substring(colonIdx + 1).trim();
            s.append(title + "\n", juce::Font(12.8f, juce::Font::bold), juce::Colour(0xFFFFD479));
            s.append(body, juce::Font(12.2f, juce::Font::plain), juce::Colour(0xFFF3E9D7));
        }
        else
        {
            s.append(raw, juce::Font(12.2f, juce::Font::plain), juce::Colour(0xFFF3E9D7));
        }
        return s;
    }
};

} // namespace FluxHarpUI
