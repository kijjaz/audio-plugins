#include "ScopeComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

namespace FriedTofuUI
{

ScopeComponent::ScopeComponent(FriedTofuAudioProcessor& processor)
    : audioProcessor(processor)
{
    wetBuffer.fill(0.0f);
    dryBuffer.fill(0.0f);
    startTimerHz(30);
}

ScopeComponent::~ScopeComponent() { stopTimer(); }

void ScopeComponent::timerCallback()
{
    audioProcessor.getScopeSamples(wetBuffer.data(), dryBuffer.data(), ScopePoints);
    repaint();
}

void ScopeComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colour::fromRGB(0x0c, 0x10, 0x12));
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(FriedTofuLookAndFeel::lineBorder);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    const float w = bounds.getWidth();
    const float h = bounds.getHeight();
    g.setColour(FriedTofuLookAndFeel::phosphorGreen.withAlpha(0.07f));
    for (int i = 1; i < 4; ++i)
        g.drawHorizontalLine(static_cast<int>(h * static_cast<float>(i) / 4.0f), 0.0f, w);
    for (int i = 1; i < 8; ++i)
        g.drawVerticalLine(static_cast<int>(w * static_cast<float>(i) / 8.0f), 0.0f, h);

    const float cy = h * 0.5f;
    const float sy = h * 0.42f;

    // Dry reference trace (dim copper)
    juce::Path dryPath, wetPath;
    for (int i = 0; i < ScopePoints; ++i)
    {
        const float x = w * static_cast<float>(i) / static_cast<float>(ScopePoints - 1);
        const float yD = cy - std::clamp(dryBuffer[static_cast<size_t>(i)], -1.4f, 1.4f) * sy;
        const float yW = cy - std::clamp(wetBuffer[static_cast<size_t>(i)], -1.4f, 1.4f) * sy;
        if (i == 0) { dryPath.startNewSubPath(x, yD); wetPath.startNewSubPath(x, yW); }
        else        { dryPath.lineTo(x, yD);          wetPath.lineTo(x, yW); }
    }

    g.setColour(FriedTofuLookAndFeel::copperGold.withAlpha(0.32f));
    g.strokePath(dryPath, juce::PathStrokeType(1.1f));
    g.setColour(FriedTofuLookAndFeel::phosphorGreen.withAlpha(0.22f));
    g.strokePath(wetPath, juce::PathStrokeType(3.2f));
    g.setColour(FriedTofuLookAndFeel::phosphorGreen);
    g.strokePath(wetPath, juce::PathStrokeType(1.5f));

    // Vector badge legends (zero UTF-8 font glyph reliance)
    g.setFont(juce::Font(9.0f, juce::Font::bold));
    g.setColour(FriedTofuLookAndFeel::phosphorGreen);
    g.fillEllipse(8.0f, 8.0f, 6.0f, 6.0f);
    g.drawText("WET", 17, 5, 36, 12, juce::Justification::left);
    g.setColour(FriedTofuLookAndFeel::copperGold.withAlpha(0.8f));
    g.fillEllipse(52.0f, 8.0f, 6.0f, 6.0f);
    g.drawText("DRY", 61, 5, 36, 12, juce::Justification::left);
}

} // namespace FriedTofuUI
