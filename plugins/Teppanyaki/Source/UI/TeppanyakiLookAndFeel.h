#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cmath>

namespace TeppanyakiUI
{

namespace Palette
{
    // 1960s German Broadcast Hammered Enamel, Tarnished Brass & Charred Cedar Palette
    static const juce::Colour kChassisOuter    { 0xff191e1c };
    static const juce::Colour kChassisEnamel   { 0xff28302c };
    static const juce::Colour kCardBg          { 0xe6181e1b };
    static const juce::Colour kCardBgBottom    { 0xf0101412 };
    static const juce::Colour kCardHeader      { 0xf4222a26 };
    static const juce::Colour kCardBorder      { 0xff4c5851 };
    static const juce::Colour kBezelBrass      { 0xff947c50 };
    static const juce::Colour kBezelBrassHi    { 0xffc8aa72 };
    static const juce::Colour kBezelAluminum   { 0xff939f98 };
    static const juce::Colour kSmokedGlass     { 0xf00e1210 };

    // Functional Section Accents
    static const juce::Colour kSteelCyan       { 0xff75bcb6 }; // Plate Metallurgy & Pickups
    static const juce::Colour kCryoIce         { 0xff6ee7ff }; // Cryogenic Freeze Sustain
    static const juce::Colour kDamperSage      { 0xff8fc98e }; // Porous Damper Decay
    static const juce::Colour kTeppanEmber     { 0xffe87d3e }; // Von Karman Sizzle / V54 Tube
    static const juce::Colour kTeppanHot       { 0xffff4b26 }; // High Strain / Damper Brake
    static const juce::Colour kTungstenGold    { 0xffe8c074 }; // Tone / Pre-Delay / Mix / Trim
    static const juce::Colour kPickupLeft      { 0xff6be3a2 }; // Left Piezo Contact Mic
    static const juce::Colour kPickupRight     { 0xfff2c25e }; // Right Piezo Contact Mic

    // Typography
    static const juce::Colour kTextPrimary     { 0xfff3efe4 }; // Warm Broadcast Ivory
    static const juce::Colour kTextSecondary   { 0xffbbc2bd };
    static const juce::Colour kTextMuted       { 0xff7f8b84 };
}

inline void drawHardwareScrew(juce::Graphics& g, float cx, float cy, float r = 3.6f, float slotAngle = 0.45f)
{
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(cx - r + 0.6f, cy - r + 1.0f, r * 2.0f, r * 2.0f);

    juce::ColourGradient headGrad(juce::Colour(0xff838b85), cx - r * 0.5f, cy - r * 0.5f,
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
        setColour(juce::Slider::textBoxTextColourId,         Palette::kTungstenGold.brighter(0.32f));
        setColour(juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxHighlightColourId,    Palette::kTeppanEmber.withAlpha(0.38f));

        setColour(juce::TextEditor::backgroundColourId,      juce::Colour(0xff0b0f0d));
        setColour(juce::TextEditor::textColourId,            Palette::kTextPrimary);
        setColour(juce::TextEditor::highlightColourId,       Palette::kTeppanEmber.withAlpha(0.42f));
        setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
        setColour(juce::TextEditor::outlineColourId,         Palette::kBezelBrassHi);
        setColour(juce::TextEditor::focusedOutlineColourId,  Palette::kTungstenGold);
        setColour(juce::CaretComponent::caretColourId,       Palette::kTungstenGold);

        setColour(juce::ComboBox::backgroundColourId,        juce::Colour(0xff131816));
        setColour(juce::ComboBox::textColourId,              Palette::kTextPrimary);
        setColour(juce::ComboBox::outlineColourId,           Palette::kBezelBrass.withAlpha(0.70f));
        setColour(juce::PopupMenu::backgroundColourId,       juce::Colour(0xff161c19));
        setColour(juce::PopupMenu::textColourId,             Palette::kTextPrimary);
        setColour(juce::PopupMenu::headerTextColourId,       Palette::kTungstenGold);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff313f38));
        setColour(juce::TooltipWindow::backgroundColourId,   juce::Colour(0xff141917));
        setColour(juce::TooltipWindow::textColourId,         Palette::kTextPrimary);
        setColour(juce::TooltipWindow::outlineColourId,      Palette::kBezelBrass);
    }

    juce::Font getLabelFont(juce::Label& label) override
    {
        if (dynamic_cast<juce::Slider*>(label.getParentComponent()) != nullptr)
            return juce::Font(juce::FontOptions(10.6f, juce::Font::bold));
        return label.getFont();
    }

    juce::Font getComboBoxFont(juce::ComboBox& box) override
    {
        const bool isCompact = box.getProperties().getWithDefault("isCompact", false);
        return juce::Font(juce::FontOptions(isCompact ? 10.0f : 11.1f, juce::Font::bold));
    }

    juce::Font getPopupMenuFont() override
    {
        return juce::Font(juce::FontOptions(11.2f, juce::Font::plain));
    }

    void drawLabel(juce::Graphics& g, juce::Label& label) override
    {
        if (auto* ownerSlider = dynamic_cast<juce::Slider*>(label.getParentComponent()))
        {
            if (!label.isBeingEdited())
            {
                const auto r = label.getLocalBounds().toFloat().reduced(0.5f, 0.5f);
                const bool active = ownerSlider->isMouseOverOrDragging();
                const juce::Colour accent = ownerSlider->findColour(juce::Slider::rotarySliderFillColourId);

                // Recessed Smoked-Glass OLED Readout Well
                juce::ColourGradient well(juce::Colour(0xff0a0d0c), r.getX(), r.getY(),
                                          juce::Colour(0xff151b18), r.getX(), r.getBottom(), false);
                g.setGradientFill(well);
                g.fillRoundedRectangle(r, 3.2f);

                g.setColour(juce::Colours::black.withAlpha(0.55f));
                g.drawHorizontalLine(static_cast<int>(r.getY() + 1.0f), r.getX() + 2.0f, r.getRight() - 2.0f);

                g.setColour(active ? accent.withAlpha(0.88f) : Palette::kBezelBrass.withAlpha(0.55f));
                g.drawRoundedRectangle(r, 3.2f, active ? 1.15f : 0.85f);

                g.setFont(getLabelFont(label));
                g.setColour(active ? Palette::kTextPrimary : Palette::kTungstenGold.brighter(0.28f));
                g.drawFittedText(label.getText(), label.getLocalBounds().reduced(3, 1),
                                 juce::Justification::centred, 1);
                return;
            }
        }
        LookAndFeel_V4::drawLabel(g, label);
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos,
                          const float rotaryStartAngle,
                          const float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const bool isHero  = slider.getProperties().getWithDefault("isHero", false);
        const bool hovered = slider.isMouseOverOrDragging();
        const auto bounds  = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                    static_cast<float>(width), static_cast<float>(height))
                                 .reduced(isHero ? 1.0f : 2.2f, isHero ? 1.0f : 2.0f);
        const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre  = bounds.getCentre();
        const float cx = centre.x;
        const float cy = centre.y;

        const juce::Colour accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const float span    = rotaryEndAngle - rotaryStartAngle;
        const float toAngle = rotaryStartAngle + sliderPos * span;

        // 1. Recessed machined dial well + engraved radial broadcast scale ticks
        const float arcR = radius - 3.6f;
        g.setColour(juce::Colour(0xa0090c0b));
        g.fillEllipse(cx - arcR - 1.5f, cy - arcR - 1.5f, (arcR + 1.5f) * 2.0f, (arcR + 1.5f) * 2.0f);

        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff0d1110));
        g.strokePath(bgArc, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        for (int t = 0; t <= 12; ++t)
        {
            const bool major = (t % 3 == 0);
            const float ang = rotaryStartAngle + (static_cast<float>(t) / 12.0f) * span
                            - juce::MathConstants<float>::halfPi;
            const float r0 = arcR + 2.0f;
            const float r1 = arcR + (major ? 4.6f : 3.2f);
            g.setColour(major ? Palette::kBezelBrassHi.withAlpha(0.72f) : Palette::kTextMuted.withAlpha(0.42f));
            g.drawLine(cx + std::cos(ang) * r0, cy + std::sin(ang) * r0,
                       cx + std::cos(ang) * r1, cy + std::sin(ang) * r1, major ? 1.25f : 0.80f);
        }

        // Engraved Default-Value Brass Detent Pip
        const float defNorm = static_cast<float>(slider.getProperties().getWithDefault("defaultNorm", -1.0));
        if (defNorm >= 0.0f && defNorm <= 1.0f)
        {
            const float dAng = rotaryStartAngle + defNorm * span - juce::MathConstants<float>::halfPi;
            const float dx = cx + std::cos(dAng) * (arcR + 3.4f);
            const float dy = cy + std::sin(dAng) * (arcR + 3.4f);
            g.setColour(juce::Colour(0xff0c0f0e));
            g.fillEllipse(dx - 2.3f, dy - 2.3f, 4.6f, 4.6f);
            g.setColour(Palette::kTungstenGold);
            g.fillEllipse(dx - 1.5f, dy - 1.5f, 3.0f, 3.0f);
        }

        // 2. Illuminated value arc (supports 12-o'clock bipolar origin for TILT & TRIM)
        const bool bipolar = slider.getProperties().getWithDefault("bipolar", false);
        const float originAngle = bipolar ? (0.5f * (rotaryStartAngle + rotaryEndAngle)) : rotaryStartAngle;
        if (std::abs(toAngle - originAngle) > 0.005f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f,
                                 std::min(originAngle, toAngle),
                                 std::max(originAngle, toAngle), true);
            g.setColour(accent.withAlpha(hovered ? 0.36f : 0.25f));
            g.strokePath(valArc, juce::PathStrokeType(5.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(hovered ? accent.brighter(0.18f) : accent);
            g.strokePath(valArc, juce::PathStrokeType(2.75f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 2B. Live Hardware Modulation Halo Arcs (SIZZLE Strain & DUCK Gain Reduction)
        const int   modType = static_cast<int>(slider.getProperties().getWithDefault("modType", 0));
        const float liveMod = juce::jlimit(0.0f, 1.0f, static_cast<float>(slider.getProperties().getWithDefault("liveMod", 0.0)));
        if (modType == 1 && liveMod > 0.015f)
        {
            // Von Karman SIZZLE live crimson-ember strain halo
            const float mEnd = rotaryStartAngle + liveMod * span;
            juce::Path modArc;
            modArc.addCentredArc(cx, cy, arcR + 2.8f, arcR + 2.8f, 0.0f, rotaryStartAngle, mEnd, true);
            g.setColour(Palette::kTeppanHot.withAlpha(0.38f));
            g.strokePath(modArc, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(Palette::kTeppanHot.brighter(0.25f));
            g.strokePath(modArc, juce::PathStrokeType(1.65f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else if (modType == 2 && liveMod > 0.015f && sliderPos > 0.01f)
        {
            // Sidechain DUCK live amber gain-reduction breath counter-arc
            const float grSpan = std::min(toAngle - rotaryStartAngle, liveMod * span * 0.85f);
            if (grSpan > 0.01f)
            {
                juce::Path grArc;
                grArc.addCentredArc(cx, cy, arcR + 2.8f, arcR + 2.8f, 0.0f, toAngle - grSpan, toAngle, true);
                g.setColour(Palette::kTungstenGold.withAlpha(0.40f));
                g.strokePath(grArc, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour(juce::Colours::white.withAlpha(0.90f));
                g.strokePath(grArc, juce::PathStrokeType(1.65f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }

        // 3. Drop shadow + Fluted 1960s German Bakelite Skirted Dial
        const float bodyR = radius * (isHero ? 0.74f : 0.71f);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(cx - bodyR + 1.4f, cy - bodyR + 2.8f, bodyR * 2.0f, bodyR * 2.0f);

        juce::ColourGradient bakeliteGrad(hovered ? juce::Colour(0xff464f4a) : juce::Colour(0xff3c443f),
                                          cx - bodyR * 0.45f, cy - bodyR * 0.6f,
                                          juce::Colour(0xff131715),
                                          cx + bodyR * 0.55f, cy + bodyR * 0.7f, false);
        g.setGradientFill(bakeliteGrad);
        g.fillEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        for (int k = 0; k < 12; ++k)
        {
            const float ka = toAngle + static_cast<float>(k) * (juce::MathConstants<float>::twoPi / 12.0f)
                           - juce::MathConstants<float>::halfPi;
            const float fx = cx + std::cos(ka) * (bodyR * 0.87f);
            const float fy = cy + std::sin(ka) * (bodyR * 0.87f);
            g.setColour(juce::Colour(0xff0a0d0c).withAlpha(0.78f));
            g.fillEllipse(fx - 1.45f, fy - 1.45f, 2.9f, 2.9f);
        }

        g.setColour(hovered ? Palette::kBezelBrassHi.withAlpha(0.92f)
                            : (isHero ? Palette::kBezelBrassHi.withAlpha(0.80f) : Palette::kBezelBrass.withAlpha(0.74f)));
        g.drawEllipse(cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, isHero ? 1.35f : 1.05f);

        // 4. Spun Brushed-Brass / Warm-Aluminum Center Cap
        const float capR = bodyR * 0.58f;
        const juce::Colour capTop = isHero ? juce::Colour(0xffdfd0b4) : juce::Colour(0xffcbc0aa);
        const juce::Colour capBot = isHero ? juce::Colour(0xff706552) : juce::Colour(0xff605b50);
        juce::ColourGradient capGrad(hovered ? capTop.brighter(0.12f) : capTop, cx - capR * 0.55f, cy - capR * 0.55f,
                                     capBot, cx + capR * 0.65f, cy + capR * 0.65f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // Subtle concentric lathe highlight on cap
        g.setColour(juce::Colours::white.withAlpha(0.16f));
        g.drawEllipse(cx - capR * 0.62f, cy - capR * 0.62f, capR * 1.24f, capR * 1.24f, 0.7f);

        g.setColour(Palette::kBezelBrass.darker(0.45f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 0.95f);

        // 5. Engraved Ivory & Brass Pointer Line
        const float pAng = toAngle - juce::MathConstants<float>::halfPi;
        const float p0 = capR * 0.18f;
        const float p1 = bodyR * 0.94f;
        g.setColour(juce::Colour(0xff0d100f));
        g.drawLine(cx + std::cos(pAng) * p0, cy + std::sin(pAng) * p0,
                   cx + std::cos(pAng) * p1, cy + std::sin(pAng) * p1, 3.2f);
        g.setColour(Palette::kTextPrimary);
        g.drawLine(cx + std::cos(pAng) * p0, cy + std::sin(pAng) * p0,
                   cx + std::cos(pAng) * p1, cy + std::sin(pAng) * p1, 1.85f);
    }

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& /*backgroundColour*/,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        const auto r = button.getLocalBounds().toFloat().reduced(0.75f);
        const bool toggled  = button.getToggleState();
        const bool isBrake  = button.getProperties().getWithDefault("isBrake", false);
        const bool isFreeze = button.getProperties().getWithDefault("isFreeze", false);
        const juce::Colour accent = isBrake  ? Palette::kTeppanHot
                                  : isFreeze ? Palette::kCryoIce
                                             : button.findColour(juce::TextButton::buttonOnColourId);

        if (isBrake)
        {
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

        if (isFreeze)
        {
            g.setColour(juce::Colours::black.withAlpha(0.50f));
            g.fillRoundedRectangle(r.translated(0.0f, 1.5f), 4.0f);

            juce::Colour topCol = toggled ? juce::Colour(0xff1e7088) : juce::Colour(0xff172c33);
            juce::Colour botCol = toggled ? juce::Colour(0xff0f3f4f) : juce::Colour(0xff0e1a1f);
            if (shouldDrawButtonAsHighlighted) { topCol = topCol.brighter(0.15f); botCol = botCol.brighter(0.10f); }
            if (shouldDrawButtonAsDown)        { topCol = topCol.darker(0.15f); }

            juce::ColourGradient frzGrad(topCol, r.getX(), r.getY(), botCol, r.getX(), r.getBottom(), false);
            g.setGradientFill(frzGrad);
            g.fillRoundedRectangle(r, 4.0f);

            g.setColour(toggled ? Palette::kCryoIce : Palette::kCryoIce.withAlpha(0.55f));
            g.drawRoundedRectangle(r, 4.0f, toggled ? 1.6f : 1.05f);
            return;
        }

        juce::Colour baseBg = toggled ? accent.withAlpha(0.28f) : juce::Colour(0xff141917);
        if (shouldDrawButtonAsHighlighted) baseBg = baseBg.brighter(0.13f);
        if (shouldDrawButtonAsDown)        baseBg = baseBg.darker(0.15f);

        g.setColour(baseBg);
        g.fillRoundedRectangle(r, 3.6f);

        g.setColour(toggled ? accent : Palette::kBezelBrass.withAlpha(0.56f));
        g.drawRoundedRectangle(r, 3.6f, toggled ? 1.45f : 0.95f);
    }

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool /*shouldDrawButtonAsHighlighted*/,
                        bool /*shouldDrawButtonAsDown*/) override
    {
        const bool toggled  = button.getToggleState();
        const bool isBrake  = button.getProperties().getWithDefault("isBrake", false);
        const bool isFreeze = button.getProperties().getWithDefault("isFreeze", false);
        const bool isMini   = button.getProperties().getWithDefault("isMini", false);
        const bool isLock   = button.getProperties().getWithDefault("isLock", false);
        const juce::Colour accent = button.findColour(juce::TextButton::buttonOnColourId);

        g.setFont(juce::FontOptions(isMini ? 9.5f : 10.5f, juce::Font::bold));
        const juce::Colour textCol = isBrake  ? (toggled ? juce::Colours::white : juce::Colour(0xffffc4b8))
                                   : isFreeze ? (toggled ? juce::Colours::white : Palette::kCryoIce.brighter(0.25f))
                                              : (toggled ? accent.brighter(0.42f) : Palette::kTextSecondary);
        g.setColour(textCol);

        auto textArea = button.getLocalBounds().reduced(2, 1);
        if (isLock)
        {
            // Draw crisp vector padlock icon on left + "LOCK" label on right
            const float lx = static_cast<float>(textArea.getX()) + 5.5f;
            const float ly = static_cast<float>(textArea.getCentreY()) + 0.5f;
            g.fillRoundedRectangle(lx - 3.2f, ly - 0.5f, 6.4f, 5.2f, 1.2f);
            juce::Path shackle;
            shackle.addCentredArc(lx, ly - 1.0f, 2.1f, 2.4f, 0.0f,
                                  -juce::MathConstants<float>::halfPi * 1.0f,
                                  toggled ? juce::MathConstants<float>::halfPi * 1.0f : juce::MathConstants<float>::halfPi * 0.35f,
                                  true);
            g.strokePath(shackle, juce::PathStrokeType(1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            textArea.removeFromLeft(11);
        }

        g.drawFittedText(button.getButtonText(), textArea, juce::Justification::centred, 1);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                      juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.75f);
        const bool hovered = box.isMouseOver();
        g.setColour(hovered ? box.findColour(juce::ComboBox::backgroundColourId).brighter(0.08f)
                            : box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(r, 3.8f);
        g.setColour(hovered ? Palette::kBezelBrassHi.withAlpha(0.85f)
                            : box.findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(r, 3.8f, 1.0f);

        const float ax = static_cast<float>(width) - 9.5f;
        const float ay = static_cast<float>(height) * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath(ax - 3.0f, ay - 1.5f);
        arrow.lineTo(ax, ay + 1.9f);
        arrow.lineTo(ax + 3.0f, ay - 1.5f);
        g.setColour(Palette::kBezelBrassHi);
        g.strokePath(arrow, juce::PathStrokeType(1.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds(5, 1, std::max(10, box.getWidth() - 21), box.getHeight() - 2);
        label.setFont(getComboBoxFont(box));
    }

    void drawCornerResizer(juce::Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging) override
    {
        const juce::Colour col = (isMouseOver || isMouseDragging)
                               ? Palette::kTungstenGold
                               : Palette::kBezelBrassHi.withAlpha(0.72f);
        const float wf = static_cast<float>(w);
        const float hf = static_cast<float>(h);
        for (int i = 0; i < 3; ++i)
        {
            const float off = 4.0f + static_cast<float>(i) * 3.8f;
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.drawLine(wf - off + 0.8f, hf - 2.2f, wf - 2.2f, hf - off + 0.8f, 1.5f);
            g.setColour(col);
            g.drawLine(wf - off, hf - 2.8f, wf - 2.8f, hf - off, 1.25f);
        }
    }
};

} // namespace TeppanyakiUI
