#include "ScopeComponent.h"
#include "../PluginProcessor.h"
#include "LookAndFeel.h"

namespace FriedTofuUI
{

ScopeComponent::ScopeComponent(FriedTofuMBAudioProcessor& p)
    : audioProcessor(p)
{
    startTimerHz(30);
}

ScopeComponent::~ScopeComponent()
{
    stopTimer();
}

void ScopeComponent::timerCallback()
{
    audioProcessor.getScopeSamples(displayBuffer.data(), dryBuffer.data(), ScopePoints);
    repaint();
}

void ScopeComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Dark screen background
    g.setColour(juce::Colour(0xff0d1117));
    g.fillRoundedRectangle(bounds, 6.0f);

    // Subtle grid lines
    g.setColour(juce::Colour(0x2230363d));
    g.drawHorizontalLine(static_cast<int>(bounds.getCentreY()), bounds.getX(), bounds.getRight());
    g.drawVerticalLine(static_cast<int>(bounds.getCentreX()), bounds.getY(), bounds.getBottom());

    // Dry reference (copper gold) + Wet/Delta waveform (phosphor green)
    juce::Path dryPath, wavePath;

    const float midY = bounds.getCentreY();
    const float scaleY = bounds.getHeight() * 0.43f;
    const float stepX = bounds.getWidth() / static_cast<float>(ScopePoints - 1);

    for (int i = 0; i < ScopePoints; ++i)
    {
        const float x  = bounds.getX() + i * stepX;
        const float yD = midY - std::clamp(dryBuffer[static_cast<size_t>(i)],     -1.4f, 1.4f) * scaleY;
        const float yW = midY - std::clamp(displayBuffer[static_cast<size_t>(i)], -1.4f, 1.4f) * scaleY;
        if (i == 0) { dryPath.startNewSubPath(x, yD); wavePath.startNewSubPath(x, yW); }
        else        { dryPath.lineTo(x, yD);          wavePath.lineTo(x, yW); }
    }

    g.setColour(FriedTofuLookAndFeel::copperGold.withAlpha(0.32f));
    g.strokePath(dryPath, juce::PathStrokeType(1.1f));
    g.setColour(FriedTofuLookAndFeel::phosphorGreen.withAlpha(0.22f));
    g.strokePath(wavePath, juce::PathStrokeType(3.0f));
    g.setColour(FriedTofuLookAndFeel::phosphorGreen);
    g.strokePath(wavePath, juce::PathStrokeType(1.5f));

    // Vector badge legends (pure 7-bit ASCII)
    g.setFont(juce::Font(9.0f, juce::Font::bold));
    g.setColour(FriedTofuLookAndFeel::phosphorGreen);
    g.fillEllipse(8.0f, 8.0f, 6.0f, 6.0f);
    g.drawText("WET", 17, 5, 36, 12, juce::Justification::left);
    g.setColour(FriedTofuLookAndFeel::copperGold.withAlpha(0.8f));
    g.fillEllipse(52.0f, 8.0f, 6.0f, 6.0f);
    g.drawText("DRY", 61, 5, 36, 12, juce::Justification::left);

    // Outer phosphor border
    g.setColour(juce::Colour(0x442ea043));
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
}

void ScopeComponent::resized()
{
}

} // namespace FriedTofuUI
