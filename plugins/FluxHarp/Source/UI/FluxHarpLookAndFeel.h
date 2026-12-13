#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace FluxHarpUI
{

namespace Palette
{
    // Chassis, Wood, Cast-Iron & Smoked Bakelite Surfaces
    inline const juce::Colour kCastIronCard   { 0xE8181411 };
    inline const juce::Colour kRecessedShelf  { 0xF2110E0C };
    inline const juce::Colour kSmokedGlass    { 0xFF0D0B09 };
    inline const juce::Colour kBezelBrass     { 0xFF6E4D30 };
    inline const juce::Colour kBezelRust      { 0xFF5A3320 };
    inline const juce::Colour kDividerLine    { 0xFF2E241C };

    // Silkscreened Vintage Ivory & Parchment Ink
    inline const juce::Colour kIvory          { 0xFFF4E5CA };
    inline const juce::Colour kParchment      { 0xFFC8B192 };
    inline const juce::Colour kMutedBronze    { 0xFF8F7960 };

    // Material-Grounded Section & Analyzer Accents (Zero Digital Neon)
    inline const juce::Colour kBellBrass      { 0xFFDF9A38 };
    inline const juce::Colour kBellBrassHi    { 0xFFF5BE62 };
    inline const juce::Colour kOxideRust      { 0xFFCF5628 };
    inline const juce::Colour kOxideRustHi    { 0xFFEA7342 };
    inline const juce::Colour kAmberWalnut    { 0xFFC27D38 };
    inline const juce::Colour kAmberWalnutHi  { 0xFFDDA059 };
    inline const juce::Colour kVerdigris      { 0xFF4A9B82 };
    inline const juce::Colour kVerdigrisHi    { 0xFF67BFA4 };
    inline const juce::Colour kTubeEmber      { 0xFFD64527 };
    inline const juce::Colour kTubeEmberHi    { 0xFFF26644 };
    inline const juce::Colour kCopperTeal     { 0xFF3E8A93 };
    inline const juce::Colour kCopperTealHi   { 0xFF5CB0BA };
    inline const juce::Colour kBluedSteel     { 0xFF5B93B5 };
    inline const juce::Colour kBluedSteelHi   { 0xFF7FB7DA };
} // namespace Palette

inline juce::Font makeFont(float height, int styleFlags = juce::Font::plain)
{
    return juce::Font(juce::FontOptions(height, styleFlags));
}

class FluxHarpLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FluxHarpLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId,       Palette::kIvory);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xFF100D0B));
        setColour(juce::Slider::textBoxOutlineColourId,    juce::Colour(0xFF433324));
        setColour(juce::Slider::trackColourId,             Palette::kBellBrass);
        setColour(juce::Slider::rotarySliderFillColourId,  Palette::kBellBrass);
        setColour(juce::Slider::backgroundColourId,        juce::Colour(0xFF231C17));
        setColour(juce::Slider::thumbColourId,             Palette::kBellBrassHi);

        setColour(juce::ComboBox::backgroundColourId,      juce::Colour(0xFF130F0C));
        setColour(juce::ComboBox::textColourId,            Palette::kIvory);
        setColour(juce::ComboBox::outlineColourId,         Palette::kBezelBrass);
        setColour(juce::ComboBox::arrowColourId,           Palette::kBellBrassHi);

        setColour(juce::PopupMenu::backgroundColourId,            juce::Colour(0xFF17130F));
        setColour(juce::PopupMenu::textColourId,                  Palette::kIvory);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xFF563820));
        setColour(juce::PopupMenu::highlightedTextColourId,       juce::Colour(0xFFFFF2DC));

        setColour(juce::TextButton::buttonColourId,   juce::Colour(0xFF211A15));
        setColour(juce::TextButton::buttonOnColourId, Palette::kOxideRust);
        setColour(juce::TextButton::textColourOffId,  Palette::kIvory);
        setColour(juce::TextButton::textColourOnId,   juce::Colour(0xFF120D0A));

        setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xFA16120E));
        setColour(juce::TooltipWindow::textColourId,       Palette::kIvory);
        setColour(juce::TooltipWindow::outlineColourId,    Palette::kBellBrass);
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override
    {
        return makeFont(11.6f, juce::Font::bold);
    }

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override
    {
        float sz = juce::jlimit(9.5f, 11.5f, static_cast<float>(buttonHeight) * 0.46f);
        return makeFont(sz, juce::Font::bold);
    }

    juce::Font getSliderPopupFont(juce::Slider&) override
    {
        return makeFont(11.5f, juce::Font::bold);
    }

    juce::Label* createSliderTextBox(juce::Slider& slider) override
    {
        auto* l = juce::LookAndFeel_V4::createSliderTextBox(slider);
        l->setFont(makeFont(10.6f, juce::Font::bold));
        l->setColour(juce::Label::textColourId, Palette::kIvory);
        l->setColour(juce::Label::backgroundColourId, juce::Colour(0xFF100D0B));
        l->setColour(juce::Label::outlineColourId, juce::Colour(0xFF473626));
        return l;
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                             static_cast<float>(width), static_cast<float>(height)).reduced(2.5f);
        float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        float cx = bounds.getCentreX();
        float cy = bounds.getCentreY();
        float angleSpan = rotaryEndAngle - rotaryStartAngle;
        float angle = rotaryStartAngle + sliderPosProportional * angleSpan;

        const juce::Colour accentCol = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const bool isBipolar = static_cast<bool>(slider.getProperties().getWithDefault("bipolar", false));
        const bool hovered   = slider.isMouseOverOrDragging();

        // 1. Silkscreened Scale Tick Dots (11 ticks around hardware dial)
        const float arcR = radius * 0.88f;
        const float tickR = radius * 0.965f;
        for (int t = 0; t <= 10; ++t)
        {
            float normT = static_cast<float>(t) / 10.0f;
            float ta = rotaryStartAngle + normT * angleSpan;
            float tx = cx + std::sin(ta) * tickR;
            float ty = cy - std::cos(ta) * tickR;
            bool isCenterTick = (t == 5 && isBipolar);
            g.setColour(isCenterTick ? Palette::kBellBrassHi : juce::Colour(0xFF6B5744).withAlpha(0.70f));
            float d = isCenterTick ? 2.6f : 1.5f;
            g.fillEllipse(tx - d * 0.5f, ty - d * 0.5f, d, d);
        }

        // 2. Recessed Outer Track Groove
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xFF0E0B09));
        g.strokePath(bgArc, juce::PathStrokeType(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xFF33281F));
        g.strokePath(bgArc, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 3. Active Section-Colored Value Arc (Bipolar sweeps from 12-o'clock center!)
        float startA = isBipolar ? (rotaryStartAngle + 0.5f * angleSpan) : rotaryStartAngle;
        float endA   = angle;
        if (std::abs(endA - startA) > 0.012f)
        {
            float a0 = std::min(startA, endA);
            float a1 = std::max(startA, endA);
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, a0, a1, true);

            if (hovered)
            {
                g.setColour(accentCol.withAlpha(0.32f));
                g.strokePath(valArc, juce::PathStrokeType(6.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setColour(hovered ? accentCol.brighter(0.24f) : accentCol);
            g.strokePath(valArc, juce::PathStrokeType(3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 4. Cast Drop Shadow Under Fluted Bakelite Knob Skirt
        float knobR = radius * 0.69f;
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillEllipse(cx - knobR + 1.0f, cy - knobR + 2.4f, knobR * 2.0f, knobR * 2.0f);

        // 5. Espresso / Oxblood Bakelite Knob Body + Subtle 12-Flute Grip Notches
        juce::ColourGradient skirtGrad(juce::Colour(0xFF32251E), cx - knobR * 0.45f, cy - knobR * 0.55f,
                                       juce::Colour(0xFF120D0A), cx + knobR * 0.60f, cy + knobR * 0.65f, true);
        g.setGradientFill(skirtGrad);
        g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

        g.setColour(hovered ? accentCol.withAlpha(0.85f) : juce::Colour(0xFF6B4E35));
        g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, hovered ? 1.5f : 1.15f);

        for (int f = 0; f < 12; ++f)
        {
            float fa = angle + static_cast<float>(f) * (6.2831853f / 12.0f);
            float fx = cx + std::sin(fa) * (knobR * 0.87f);
            float fy = cy - std::cos(fa) * (knobR * 0.87f);
            g.setColour(juce::Colour(0xFF0B0806).withAlpha(0.55f));
            g.fillEllipse(fx - 1.2f, fy - 1.2f, 2.4f, 2.4f);
        }

        // 6. Spun Tarnished-Copper / Brushed-Brass Inner Cap
        float capR = knobR * 0.66f;
        juce::ColourGradient capGrad(juce::Colour(0xFF6F5137), cx - capR * 0.5f, cy - capR * 0.5f,
                                     juce::Colour(0xFF281D14), cx + capR * 0.6f, cy + capR * 0.6f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colour(0xFF936E4C).withAlpha(0.65f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 0.9f);

        // 7. Silkscreened Ivory Pointer Line
        juce::Path pointer;
        float pOuter = knobR * 0.93f;
        float pInner = knobR * 0.28f;
        pointer.addRoundedRectangle(-1.55f, -pOuter, 3.1f, pOuter - pInner, 1.2f);
        g.setColour(juce::Colour(0xFFFFF0D4));
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                      juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
        bool hovered = box.isMouseOver();

        juce::ColourGradient bg(juce::Colour(isButtonDown ? 0xFF241B14 : 0xFF17120E), 0.0f, 0.0f,
                                juce::Colour(0xFF0E0B09), 0.0f, static_cast<float>(height), false);
        g.setGradientFill(bg);
        g.fillRoundedRectangle(r, 4.5f);

        g.setColour(hovered ? Palette::kBellBrassHi : box.findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(r, 4.5f, hovered ? 1.4f : 1.1f);

        // Crisp vector brass chevron arrow (pure vector, zero font dependency!)
        float ax = static_cast<float>(width) - 13.0f;
        float ay = static_cast<float>(height) * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath(ax - 4.0f, ay - 2.0f);
        arrow.lineTo(ax, ay + 2.5f);
        arrow.lineTo(ax + 4.0f, ay - 2.0f);
        g.setColour(Palette::kBellBrassHi);
        g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto r = button.getLocalBounds().toFloat().reduced(0.6f);
        juce::Colour base = backgroundColour;
        if (shouldDrawButtonAsDown)
            base = base.darker(0.18f);
        else if (shouldDrawButtonAsHighlighted)
            base = base.brighter(0.14f);

        juce::ColourGradient grad(base.brighter(0.08f), 0.0f, r.getY(),
                                  base.darker(0.14f),   0.0f, r.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r, 4.0f);

        g.setColour(shouldDrawButtonAsHighlighted ? Palette::kBellBrassHi : juce::Colour(0xFF5D442D));
        g.drawRoundedRectangle(r, 4.0f, shouldDrawButtonAsHighlighted ? 1.3f : 1.0f);
    }

    juce::Rectangle<int> getTooltipBounds(const juce::String& tipText,
                                          juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override
    {
        juce::AttributedString s = buildTooltipText(tipText);
        juce::TextLayout tl;
        tl.createLayoutWithBalancedLineLengths(s, 336.0f);

        int w = static_cast<int>(std::ceil(tl.getWidth())) + 24;
        int h = static_cast<int>(std::ceil(tl.getHeight())) + 18;

        return juce::Rectangle<int>(screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 18,
                                    screenPos.y + 18,
                                    w, h).constrainedWithin(parentArea.reduced(8));
    }

    void drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        juce::Rectangle<float> box(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);

        g.setColour(juce::Colour(0xF815110D));
        g.fillRoundedRectangle(box, 6.0f);

        g.setColour(Palette::kBellBrass);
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
        s.setLineSpacing(2.2f);

        int colonIdx = raw.indexOfChar(':');
        if (colonIdx > 0 && colonIdx < 54)
        {
            juce::String title = raw.substring(0, colonIdx).trim();
            juce::String body  = raw.substring(colonIdx + 1).trim();
            s.append(title + "\n", makeFont(12.6f, juce::Font::bold), Palette::kBellBrassHi);
            s.append(body,         makeFont(12.0f, juce::Font::plain), Palette::kIvory);
        }
        else
        {
            s.append(raw, makeFont(12.0f, juce::Font::plain), Palette::kIvory);
        }
        return s;
    }
};

} // namespace FluxHarpUI
