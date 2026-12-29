#include "CarbonGoldLookAndFeel.h"
#include <cmath>

namespace vts
{

const juce::Colour CarbonGoldLookAndFeel::carbonMatte   = juce::Colour(0xff1a1c1f);
const juce::Colour CarbonGoldLookAndFeel::carbonDark    = juce::Colour(0xff111315);
const juce::Colour CarbonGoldLookAndFeel::carbonPanel   = juce::Colour(0xff22252a);
const juce::Colour CarbonGoldLookAndFeel::goldAccent    = juce::Colour(0xffd4af37);
const juce::Colour CarbonGoldLookAndFeel::goldHighlight = juce::Colour(0xfff5e7b2);
const juce::Colour CarbonGoldLookAndFeel::amberGlow     = juce::Colour(0xffff8c24);
const juce::Colour CarbonGoldLookAndFeel::textOffWhite  = juce::Colour(0xffe6e4de);
const juce::Colour CarbonGoldLookAndFeel::textMuted     = juce::Colour(0xff8e939c);

CarbonGoldLookAndFeel::CarbonGoldLookAndFeel()
{
    setColour(juce::Slider::rotarySliderFillColourId, goldAccent);
    setColour(juce::Slider::rotarySliderOutlineColourId, carbonDark);
    setColour(juce::Slider::thumbColourId, goldHighlight);
    setColour(juce::Slider::textBoxTextColourId, textOffWhite);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff121417));
    setColour(juce::Slider::textBoxOutlineColourId, goldAccent.withAlpha(0.22f));

    setColour(juce::Label::textColourId, textOffWhite);
    setColour(juce::ComboBox::backgroundColourId, carbonDark);
    setColour(juce::ComboBox::textColourId, goldHighlight);
    setColour(juce::ComboBox::outlineColourId, goldAccent.withAlpha(0.38f));

    setColour(juce::PopupMenu::backgroundColourId, carbonDark);
    setColour(juce::PopupMenu::textColourId, textOffWhite);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, goldAccent.withAlpha(0.28f));
    setColour(juce::PopupMenu::highlightedTextColourId, goldHighlight);

    setColour(juce::TextButton::buttonColourId, carbonPanel);
    setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff3a2f16));
    setColour(juce::TextButton::textColourOffId, textOffWhite);
    setColour(juce::TextButton::textColourOnId, goldHighlight);
}

juce::Label* CarbonGoldLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* l = juce::LookAndFeel_V4::createSliderTextBox(slider);
    l->setFont(juce::Font(11.0f, juce::Font::bold));
    l->setJustificationType(juce::Justification::centred);
    l->setColour(juce::Label::backgroundColourId, juce::Colour(0xff101214));
    l->setColour(juce::Label::outlineColourId, goldAccent.withAlpha(0.25f));
    l->setColour(juce::Label::textColourId, goldHighlight);
    l->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff101214));
    l->setColour(juce::TextEditor::textColourId, juce::Colours::white);
    l->setColour(juce::TextEditor::highlightColourId, goldAccent.withAlpha(0.4f));
    return l;
}

void CarbonGoldLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                             juce::Slider& slider)
{
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.5f - 4.0f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Outer recessed bezel shadow
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(cx - radius - 1.0f, cy - radius + 1.5f, (radius + 1.0f) * 2.0f, (radius + 1.0f) * 2.0f);

    // Track arc
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius - 1.5f, radius - 1.5f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff2d3138));
    g.strokePath(bgArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Bipolar vs unipolar active gold arc
    const bool isBipolar = (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0 && std::abs(slider.getMinimum() + slider.getMaximum()) < 0.01);
    const float startArc = isBipolar ? (rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle)) : rotaryStartAngle;
    if (std::abs(angle - startArc) > 0.005f)
    {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius - 1.5f, radius - 1.5f, 0.0f,
                             std::min(startArc, angle), std::max(startArc, angle), true);
        g.setColour(goldAccent);
        g.strokePath(valArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Brass default detent dot on outer ring
    if (slider.isDoubleClickReturnEnabled())
    {
        const double defNorm = slider.valueToProportionOfLength(slider.getDoubleClickReturnValue());
        const float defAngle = rotaryStartAngle + static_cast<float>(defNorm) * (rotaryEndAngle - rotaryStartAngle);
        const float dx = cx + (radius + 2.2f) * std::sin(defAngle);
        const float dy = cy - (radius + 2.2f) * std::cos(defAngle);
        g.setColour(goldHighlight.withAlpha(0.75f));
        g.fillEllipse(dx - 1.8f, dy - 1.8f, 3.6f, 3.6f);
    }

    // Fluted Bakelite + Spun-Brass Cap
    const float bodyR = radius - 6.5f;
    juce::ColourGradient bodyGrad(juce::Colour(0xff2c3036), cx - bodyR * 0.4f, cy - bodyR * 0.5f,
                                  juce::Colour(0xff131518), cx + bodyR * 0.5f, cy + bodyR * 0.6f, false);
    g.setGradientFill(bodyGrad);
    g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

    // Subtle fluted knurling ticks
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    for (int i = 0; i < 18; ++i)
    {
        const float ka = angle + static_cast<float>(i) * juce::MathConstants<float>::twoPi / 18.0f;
        g.drawLine(cx + (bodyR - 2.5f) * std::sin(ka), cy - (bodyR - 2.5f) * std::cos(ka),
                   cx + bodyR * std::sin(ka),          cy - bodyR * std::cos(ka), 1.0f);
    }

    g.setColour(goldAccent.withAlpha(0.45f));
    g.drawEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.1f);

    // Inner spun-brass center cap
    const float capR = bodyR * 0.48f;
    juce::ColourGradient capGrad(goldHighlight.withAlpha(0.32f), cx - capR, cy - capR,
                                 juce::Colour(0xff282318), cx + capR, cy + capR, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    // Precision pointer needle
    juce::Path needle;
    needle.addRoundedRectangle(-1.4f, -bodyR + 1.5f, 2.8f, bodyR * 0.58f, 1.0f);
    needle.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(goldHighlight);
    g.fillPath(needle);
}

void CarbonGoldLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                             bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
    const bool on = button.getToggleState();

    g.setColour(on ? juce::Colour(0xff332914) : carbonDark);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(on ? goldAccent : (shouldDrawButtonAsHighlighted ? goldAccent.withAlpha(0.55f) : goldAccent.withAlpha(0.25f)));
    g.drawRoundedRectangle(bounds, 4.0f, on ? 1.4f : 1.0f);

    // Status LED dot on left
    const float ledR = 3.0f;
    const float ledX = bounds.getX() + 9.0f;
    const float ledY = bounds.getCentreY();
    g.setColour(on ? goldHighlight : textMuted.withAlpha(0.35f));
    g.fillEllipse(ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);

    g.setColour(on ? goldHighlight : textOffWhite.withAlpha(0.72f));
    g.setFont(juce::Font(10.5f, juce::Font::bold));
    auto textRect = button.getLocalBounds().withTrimmedLeft(16);
    g.drawText(button.getButtonText(), textRect, juce::Justification::centred, false);
}

void CarbonGoldLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                 const juce::Colour&,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool shouldDrawButtonAsDown)
{
    auto r = button.getLocalBounds().toFloat().reduced(1.0f);
    const bool on = button.getToggleState();
    g.setColour(on ? juce::Colour(0xff3a2e14)
                   : (shouldDrawButtonAsDown ? carbonDark : (shouldDrawButtonAsHighlighted ? carbonPanel.brighter(0.12f) : carbonPanel)));
    g.fillRoundedRectangle(r, 3.5f);
    g.setColour(on ? goldAccent : (shouldDrawButtonAsHighlighted ? goldAccent.withAlpha(0.6f) : goldAccent.withAlpha(0.25f)));
    g.drawRoundedRectangle(r, 3.5f, on ? 1.4f : 1.0f);
}

void CarbonGoldLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                         int buttonX, int buttonY, int buttonW, int buttonH,
                                         juce::ComboBox&)
{
    const juce::Rectangle<float> boxBounds(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    g.setColour(carbonDark);
    g.fillRoundedRectangle(boxBounds, 3.5f);
    g.setColour(goldAccent.withAlpha(0.45f));
    g.drawRoundedRectangle(boxBounds, 3.5f, 1.0f);

    juce::Path arrow;
    const float ax = static_cast<float>(buttonX) + static_cast<float>(buttonW) * 0.5f;
    const float ay = static_cast<float>(buttonY) + static_cast<float>(buttonH) * 0.5f;
    arrow.addTriangle(ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour(goldAccent);
    g.fillPath(arrow);
}

void CarbonGoldLookAndFeel::drawTapeReel(juce::Graphics& g, juce::Rectangle<float> bounds, float rotationAngle, float tapeFillRatio)
{
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.46f;

    // Static shadow beneath flange
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.fillEllipse(cx - radius, cy - radius + 3.0f, radius * 2.0f, radius * 2.0f);

    juce::Graphics::ScopedSaveState state(g);
    g.addTransform(juce::AffineTransform::rotation(rotationAngle, cx, cy));

    // Brushed aluminum/gold flange base
    juce::ColourGradient flangeGrad(juce::Colour(0xff2c2f35), cx - radius, cy - radius,
                                    juce::Colour(0xff17191c), cx + radius, cy + radius, false);
    g.setGradientFill(flangeGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // Dark ferric oxide tape pack
    const float packR = radius * (0.45f + 0.38f * juce::jlimit(0.1f, 1.0f, tapeFillRatio));
    g.setColour(juce::Colour(0xff181210));
    g.fillEllipse(cx - packR, cy - packR, packR * 2.0f, packR * 2.0f);

    g.setColour(goldAccent.withAlpha(0.12f));
    for (int i = 1; i <= 8; ++i)
    {
        const float r = radius * 0.36f + (packR - radius * 0.36f) * (static_cast<float>(i) / 8.0f);
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 0.6f);
    }

    // 3 Precision NAB Cutout Windows + Metallic Flange Bridges
    for (int i = 0; i < 3; ++i)
    {
        const float baseA = static_cast<float>(i) * juce::MathConstants<float>::twoPi / 3.0f;
        juce::Path bridge;
        bridge.addPieSegment(cx - radius * 0.94f, cy - radius * 0.94f, radius * 1.88f, radius * 1.88f,
                             baseA - 0.30f, baseA + 0.30f, 0.36f);
        g.setColour(juce::Colour(0xff2d3036));
        g.fillPath(bridge);
        g.setColour(goldAccent.withAlpha(0.45f));
        g.strokePath(bridge, juce::PathStrokeType(1.0f));
    }

    // Outer gold rim
    g.setColour(goldAccent.withAlpha(0.85f));
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.8f);

    // Center NAB Trident Hub
    const float hubR = radius * 0.34f;
    juce::ColourGradient hubGrad(goldHighlight, cx - hubR * 0.5f, cy - hubR * 0.5f,
                                 goldAccent.darker(0.45f), cx + hubR, cy + hubR, false);
    g.setGradientFill(hubGrad);
    g.fillEllipse(cx - hubR, cy - hubR, hubR * 2.0f, hubR * 2.0f);

    g.setColour(carbonDark);
    g.fillEllipse(cx - hubR * 0.32f, cy - hubR * 0.32f, hubR * 0.64f, hubR * 0.64f);
    for (int i = 0; i < 3; ++i)
    {
        const float a = static_cast<float>(i) * juce::MathConstants<float>::twoPi / 3.0f;
        g.drawLine(cx, cy, cx + hubR * 0.56f * std::sin(a), cy - hubR * 0.56f * std::cos(a), 2.4f);
    }
}

void CarbonGoldLookAndFeel::drawVacuumTube(juce::Graphics& g, juce::Rectangle<float> bounds, float glowAmount, float sagAmount)
{
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float w = bounds.getWidth() * 0.62f;
    const float h = bounds.getHeight() * 0.86f;
    const float x = cx - w * 0.5f;
    const float y = cy - h * 0.5f;

    const float clampedGlow = juce::jlimit(0.05f, 1.0f, glowAmount);

    // Warm filament halo behind glass envelope
    juce::ColourGradient halo(amberGlow.withAlpha(0.18f + 0.52f * clampedGlow), cx, cy,
                              juce::Colours::transparentBlack, cx, cy - h * 0.78f, true);
    g.setGradientFill(halo);
    g.fillEllipse(cx - h * 0.8f, cy - h * 0.8f, h * 1.6f, h * 1.6f);

    // Glass envelope
    juce::Path bulb;
    bulb.startNewSubPath(x, y + h * 0.22f);
    bulb.lineTo(x, y + h * 0.88f);
    bulb.quadraticTo(x, y + h, x + w * 0.18f, y + h);
    bulb.lineTo(x + w * 0.82f, y + h);
    bulb.quadraticTo(x + w, y + h, x + w, y + h * 0.88f);
    bulb.lineTo(x + w, y + h * 0.22f);
    bulb.cubicTo(x + w, y - h * 0.04f, cx + w * 0.15f, y + h * 0.02f, cx + w * 0.08f, y - h * 0.10f);
    bulb.lineTo(cx, y - h * 0.18f);
    bulb.lineTo(cx - w * 0.08f, y - h * 0.10f);
    bulb.cubicTo(cx - w * 0.15f, y + h * 0.02f, x, y - h * 0.04f, x, y + h * 0.22f);

    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.fillPath(bulb);
    g.setColour(goldHighlight.withAlpha(0.35f));
    g.strokePath(bulb, juce::PathStrokeType(1.4f));

    // Dual triode anode plates
    const float px = cx - w * 0.32f;
    const float py = cy - h * 0.26f;
    const float pw = w * 0.64f;
    const float ph = h * 0.50f;
    g.setColour(juce::Colour(0xff2a2d33));
    g.fillRoundedRectangle(px, py, pw, ph, 2.0f);
    g.setColour(goldAccent.withAlpha(0.45f));
    g.drawRoundedRectangle(px, py, pw, ph, 2.0f, 1.0f);

    // Twin heater filaments (brighten with drive, breathe amber-red under B+ sag)
    const juce::Colour filCol = amberGlow.interpolatedWith(goldHighlight, 1.0f - juce::jlimit(0.0f, 1.0f, sagAmount));
    g.setColour(filCol.withAlpha(0.35f + 0.65f * clampedGlow));
    g.drawLine(cx - w * 0.11f, py + 4.0f, cx - w * 0.11f, py + ph - 4.0f, 2.2f + clampedGlow * 2.0f);
    g.drawLine(cx + w * 0.11f, py + 4.0f, cx + w * 0.11f, py + ph - 4.0f, 2.2f + clampedGlow * 2.0f);

    // Ceramic socket base & pins
    g.setColour(goldAccent.withAlpha(0.75f));
    for (int i = 0; i < 7; ++i)
    {
        const float pinX = x + w * 0.18f + (w * 0.64f * static_cast<float>(i) / 6.0f);
        g.drawLine(pinX, y + h, pinX, y + h + 7.0f, 1.8f);
    }
}

} // namespace vts
