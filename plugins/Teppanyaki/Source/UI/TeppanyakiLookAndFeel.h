#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace TeppanyakiUI
{

namespace Palette
{
    // 1960s German Broadcast Hammered Enamel, Tarnished Brass & Charred Cedar Palette
    static const juce::Colour kChassisOuter    { 0xff191e1c };
    static const juce::Colour kChassisEnamel   { 0xff28302c };
    static const juce::Colour kCardBg          { 0xe0181d1b };
    static const juce::Colour kCardBgBottom    { 0xec111513 };
    static const juce::Colour kCardHeader      { 0xf2222926 };
    static const juce::Colour kCardBorder      { 0xff4c5851 };
    static const juce::Colour kBezelBrass      { 0xff8f784d };
    static const juce::Colour kBezelBrassHi    { 0xffbfa26b };
    static const juce::Colour kBezelAluminum   { 0xff939f98 };
    static const juce::Colour kSmokedGlass     { 0xee101412 };

    // Functional Section Accents
    static const juce::Colour kSteelCyan       { 0xff75bcb6 }; // Plate Metallurgy & Pickups
    static const juce::Colour kDamperSage      { 0xff8fc98e }; // Porous Damper Decay
    static const juce::Colour kTeppanEmber     { 0xffe87d3e }; // Von Karman Sizzle / Strain
    static const juce::Colour kTeppanHot       { 0xffff4b26 }; // High Strain / Damper Brake
    static const juce::Colour kTungstenGold    { 0xffe6bd70 }; // Pre-Delay / Mix / Trim
    static const juce::Colour kPickupLeft      { 0xff6be3a2 }; // Left Piezo Contact Mic
    static const juce::Colour kPickupRight     { 0xfff2c25e }; // Right Piezo Contact Mic

    // Typography
    static const juce::Colour kTextPrimary     { 0xfff0ece1 }; // Warm Broadcast Ivory
    static const juce::Colour kTextSecondary   { 0xffb7bdb8 };
    static const juce::Colour kTextMuted       { 0xff7d8882 };
}

inline void drawHardwareScrew(juce::Graphics& g, float cx, float cy, float r = 3.6f, float slotAngle = 0.45f)
{
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(cx - r + 0.6f, cy - r + 1.0f, r * 2.0f, r * 2.0f);

    juce::ColourGradient headGrad(juce::Colour(0xff7d857f), cx - r * 0.5f, cy - r * 0.5f,
                                  juce::Colour(0xff2c322e), cx + r * 0.6f, cy + r * 0.6f, false);
    g.setGradientFill(headGrad);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

    g.setColour(juce::Colour(0xff151917));
    g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 0.8f);

    const float dx = std::cos(slotAngle) * (r * 0.72f);
    const float dy = std::sin(slotAngle) * (r * 0.72f);
    g.setColour(juce::Colour(0xff121513));
    g.drawLine(cx - dx, cy - dy, cx + dx, cy + dy, 1.35f);
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawLine(cx - dx, cy - dy + 0.7f, cx + dx, cy + dy + 0.7f, 0.6f);
}

class TeppanyakiLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TeppanyakiLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId,       Palette::kTungstenGold.brighter(0.25f));
        setColour(juce::Slider::textBoxOutlineColourId,    Palette::kBezelBrass.withAlpha(0.45f));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff121614));
        setColour(juce::ComboBox::backgroundColourId,      juce::Colour(0xff141917));
        setColour(juce::ComboBox::textColourId,            Palette::kTextPrimary);
        setColour(juce::ComboBox::outlineColourId,         Palette::kBezelBrass.withAlpha(0.65f));
        setColour(juce::PopupMenu::backgroundColourId,     juce::Colour(0xff181e1b));
        setColour(juce::PopupMenu::textColourId,           Palette::kTextPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff34413b));
        setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xff141917));
        setColour(juce::TooltipWindow::textColourId,       Palette::kTextPrimary);
        setColour(juce::TooltipWindow::outlineColourId,    Palette::kBezelBrass);
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos,
                          const float rotaryStartAngle,
                          const float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(3.0f, 2.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre  = bounds.getCentre();
        const float cx = centre.x;
        const float cy = centre.y;

        const juce::Colour accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const float toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // 1. Recessed machined dial well + engraved radial broadcast scale ticks
        const float arcR = radius - 3.0f;
        g.setColour(juce::Colour(0x880b0e0d));
        g.fillEllipse(cx - arcR - 1.0f, cy - arcR - 1.0f, (arcR + 1.0f) * 2.0f, (arcR + 1.0f) * 2.0f);

        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff0f1311));
        g.strokePath(bgArc, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        for (int t = 0; t <= 12; ++t)
        {
            const bool major = (t % 3 == 0);
            const float ang = rotaryStartAngle + (static_cast<float>(t) / 12.0f) * (rotaryEndAngle - rotaryStartAngle)
                            - juce::MathConstants<float>::halfPi;
            const float r0 = arcR + 2.0f;
            const float r1 = arcR + (major ? 4.8f : 3.4f);
            g.setColour(major ? Palette::kBezelBrassHi.withAlpha(0.65f) : Palette::kTextMuted.withAlpha(0.38f));
            g.drawLine(cx + std::cos(ang) * r0, cy + std::sin(ang) * r0,
                       cx + std::cos(ang) * r1, cy + std::sin(ang) * r1, major ? 1.35f : 0.85f);
        }

        // 2. Illuminated value arc (supports 12-o'clock bipolar origin for TRIM)
        const bool bipolar = slider.getProperties().getWithDefault("bipolar", false);
        const float originAngle = bipolar ? (0.5f * (rotaryStartAngle + rotaryEndAngle)) : rotaryStartAngle;
        if (std::abs(toAngle - originAngle) > 0.005f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f,
                                 std::min(originAngle, toAngle),
                                 std::max(originAngle, toAngle), true);
            g.setColour(accent.withAlpha(0.26f));
            g.strokePath(valArc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(accent);
            g.strokePath(valArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 3. Drop shadow + Fluted 1960s German Bakelite Skirted Dial
        const float bodyR = radius * 0.72f;
        g.setColour(juce::Colours::black.withAlpha(0.62f));
        g.fillEllipse(cx - bodyR + 1.4f, cy - bodyR + 2.8f, bodyR * 2.0f, bodyR * 2.0f);

        juce::ColourGradient bakeliteGrad(juce::Colour(0xff3b423e), cx - bodyR * 0.45f, cy - bodyR * 0.6f,
                                          juce::Colour(0xff141816), cx + bodyR * 0.55f, cy + bodyR * 0.7f, false);
        g.setGradientFill(bakeliteGrad);
        g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        // Knurled Bakelite finger flutes rotating with knob
        for (int k = 0; k < 12; ++k)
        {
            const float ka = toAngle + static_cast<float>(k) * (juce::MathConstants<float>::twoPi / 12.0f)
                           - juce::MathConstants<float>::halfPi;
            const float fx = cx + std::cos(ka) * (bodyR * 0.87f);
            const float fy = cy + std::sin(ka) * (bodyR * 0.87f);
            g.setColour(juce::Colour(0xff0b0e0d).withAlpha(0.75f));
            g.fillEllipse(fx - 1.5f, fy - 1.5f, 3.0f, 3.0f);
        }

        // Tarnished brass collar ring between Bakelite skirt and spun metal cap
        g.setColour(Palette::kBezelBrass.withAlpha(0.75f));
        g.drawEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.15f);

        // 4. Spun Brushed-Brass / Warm-Aluminum Center Cap
        const float capR = bodyR * 0.57f;
        juce::ColourGradient capGrad(juce::Colour(0xffc9bea8), cx - capR * 0.55f, cy - capR * 0.55f,
                                     juce::Colour(0xff625d52), cx + capR * 0.65f, cy + capR * 0.65f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(Palette::kBezelBrass.darker(0.45f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // 5. Engraved Ivory & Brass Pointer Line
        const float pAng = toAngle - juce::MathConstants<float>::halfPi;
        const float p0 = capR * 0.20f;
        const float p1 = bodyR * 0.93f;
        g.setColour(juce::Colour(0xff0e1110));
        g.drawLine(cx + std::cos(pAng) * p0, cy + std::sin(pAng) * p0,
                   cx + std::cos(pAng) * p1, cy + std::sin(pAng) * p1, 3.4f);
        g.setColour(Palette::kTextPrimary);
        g.drawLine(cx + std::cos(pAng) * p0, cy + std::sin(pAng) * p0,
                   cx + std::cos(pAng) * p1, cy + std::sin(pAng) * p1, 1.9f);
    }

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& /*backgroundColour*/,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        const auto r = button.getLocalBounds().toFloat().reduced(0.75f);
        const bool toggled = button.getToggleState();
        const bool isBrake = button.getProperties().getWithDefault("isBrake", false);
        const juce::Colour accent = isBrake ? Palette::kTeppanHot
                                            : button.findColour(juce::TextButton::buttonOnColourId);

        if (isBrake)
        {
            // Heavy Red Bakelite Mechanical Brake Paddle
            g.setColour(juce::Colours::black.withAlpha(0.50f));
            g.fillRoundedRectangle(r.translated(0.0f, 1.5f), 4.0f);

            juce::Colour topCol = toggled ? juce::Colour(0xffc92e1d) : juce::Colour(0xff4f1f1a);
            juce::Colour botCol = toggled ? juce::Colour(0xff7d180e) : juce::Colour(0xff2b110e);
            if (shouldDrawButtonAsHighlighted) { topCol = topCol.brighter(0.14f); botCol = botCol.brighter(0.10f); }
            if (shouldDrawButtonAsDown)        { topCol = topCol.darker(0.15f); }

            juce::ColourGradient brkGrad(topCol, r.getX(), r.getY(), botCol, r.getX(), r.getBottom(), false);
            g.setGradientFill(brkGrad);
            g.fillRoundedRectangle(r, 4.0f);

            g.setColour(toggled ? juce::Colour(0xffff856e) : Palette::kTeppanHot.withAlpha(0.70f));
            g.drawRoundedRectangle(r, 4.0f, toggled ? 1.6f : 1.1f);
            return;
        }

        juce::Colour baseBg = toggled ? accent.withAlpha(0.26f) : juce::Colour(0xff151a18);
        if (shouldDrawButtonAsHighlighted) baseBg = baseBg.brighter(0.12f);
        if (shouldDrawButtonAsDown)        baseBg = baseBg.darker(0.15f);

        g.setColour(baseBg);
        g.fillRoundedRectangle(r, 3.8f);

        g.setColour(toggled ? accent : Palette::kBezelBrass.withAlpha(0.52f));
        g.drawRoundedRectangle(r, 3.8f, toggled ? 1.45f : 0.95f);
    }

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool /*shouldDrawButtonAsHighlighted*/,
                        bool /*shouldDrawButtonAsDown*/) override
    {
        const bool toggled = button.getToggleState();
        const bool isBrake = button.getProperties().getWithDefault("isBrake", false);
        const juce::Colour accent = button.findColour(juce::TextButton::buttonOnColourId);

        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.setColour(isBrake ? (toggled ? juce::Colours::white : juce::Colour(0xffffc4b8))
                            : (toggled ? accent.brighter(0.40f) : Palette::kTextSecondary));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(3, 1),
                         juce::Justification::centred, 1);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                      juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.75f);
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(r, 3.8f);
        g.setColour(box.findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(r, 3.8f, 1.0f);

        const float ax = static_cast<float>(width) - 12.5f;
        const float ay = static_cast<float>(height) * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath(ax - 3.5f, ay - 1.8f);
        arrow.lineTo(ax, ay + 2.2f);
        arrow.lineTo(ax + 3.5f, ay - 1.8f);
        g.setColour(Palette::kBezelBrassHi);
        g.strokePath(arrow, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};

} // namespace TeppanyakiUI
