#include "TransferCurveComponent.h"
#include "../PluginProcessor.h"
#include "../DSP/WDFDiodeClipper.h"
#include "LookAndFeel.h"

namespace FriedTofuUI
{

TransferCurveComponent::TransferCurveComponent(FriedTofuAudioProcessor& processor)
    : audioProcessor(processor)
{
    vInPoints.resize(NumPoints);
    vOutPoints.resize(NumPoints);
    updateCurveData();
    startTimerHz(30);
}

TransferCurveComponent::~TransferCurveComponent() { stopTimer(); }

void TransferCurveComponent::timerCallback()
{
    const int dA = audioProcessor.getDiodeIndexA();
    const int dB = audioProcessor.getDiodeIndexB();
    const float z = audioProcessor.getNetworkZOhms();
    if (dA != lastDiodeA || dB != lastDiodeB || std::abs(z - lastNetworkZ) > 1.0f)
        updateCurveData();
    repaint();
}

void TransferCurveComponent::updateCurveData()
{
    lastDiodeA = audioProcessor.getDiodeIndexA();
    lastDiodeB = audioProcessor.getDiodeIndexB();
    lastNetworkZ = audioProcessor.getNetworkZOhms();

    double warm = 0.0;
    for (int i = 0; i < NumPoints; ++i)
    {
        const double vIn = -3.0 + 6.0 * static_cast<double>(i) / static_cast<double>(NumPoints - 1);
        const double vOut = FriedTofuDSP::WDFDiodeClipper::solveStatic(vIn, lastNetworkZ, lastDiodeA, lastDiodeB, warm);
        warm = vOut;
        vInPoints[static_cast<size_t>(i)]  = static_cast<float>(vIn);
        vOutPoints[static_cast<size_t>(i)] = static_cast<float>(vOut);
    }
}

void TransferCurveComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(juce::Colour::fromRGB(0x0c, 0x10, 0x12));
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(FriedTofuLookAndFeel::lineBorder);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    const float w = bounds.getWidth();
    const float h = bounds.getHeight();
    g.setColour(FriedTofuLookAndFeel::lineBorder.withAlpha(0.55f));
    g.drawHorizontalLine(static_cast<int>(h * 0.5f), 0.0f, w);
    g.drawVerticalLine(static_cast<int>(w * 0.5f), 0.0f, h);

    // Unity diagonal reference
    juce::Path unity;
    unity.startNewSubPath(0.0f, h);
    unity.lineTo(w, 0.0f);
    const float dashes[] = { 4.0f, 4.0f };
    juce::Path dashed;
    juce::PathStrokeType(1.0f).createDashedStroke(dashed, unity, dashes, 2);
    g.setColour(FriedTofuLookAndFeel::lineBorder.brighter(0.25f));
    g.strokePath(dashed, juce::PathStrokeType(1.0f));

    // Static DC curve
    juce::Path curve;
    for (int i = 0; i < NumPoints; ++i)
    {
        const float x = w * static_cast<float>(i) / static_cast<float>(NumPoints - 1);
        const float normY = (vOutPoints[static_cast<size_t>(i)] + 3.0f) / 6.0f;
        const float y = h * (1.0f - std::clamp(normY, 0.0f, 1.0f));
        if (i == 0) curve.startNewSubPath(x, y);
        else        curve.lineTo(x, y);
    }
    g.setColour(FriedTofuLookAndFeel::copperGold.withAlpha(0.25f));
    g.strokePath(curve, juce::PathStrokeType(3.5f));
    g.setColour(FriedTofuLookAndFeel::copperGold);
    g.strokePath(curve, juce::PathStrokeType(1.8f));

    // Live reactive WDF dynamic trajectory (shows capacitive loop opening!)
    std::array<FriedTofuDSP::FriedTofuEngine::TrajectoryPoint, FriedTofuDSP::FriedTofuEngine::kTrajectoryPoints> traj {};
    audioProcessor.getEngine().copyTrajectory(traj);

    juce::Path livePath;
    float lastX = w * 0.5f, lastY = h * 0.5f;
    for (size_t i = 0; i < traj.size(); ++i)
    {
        const float nx = (std::clamp(traj[i].vIn, -3.0f, 3.0f) + 3.0f) / 6.0f;
        const float ny = (std::clamp(traj[i].vOut, -3.0f, 3.0f) + 3.0f) / 6.0f;
        const float px = w * nx;
        const float py = h * (1.0f - ny);
        if (i == 0) livePath.startNewSubPath(px, py);
        else        livePath.lineTo(px, py);
        lastX = px;
        lastY = py;
    }
    g.setColour(FriedTofuLookAndFeel::phosphorGreen.withAlpha(0.65f));
    g.strokePath(livePath, juce::PathStrokeType(1.4f));

    g.setColour(FriedTofuLookAndFeel::phosphorGreen.withAlpha(0.32f));
    g.fillEllipse(lastX - 6.0f, lastY - 6.0f, 12.0f, 12.0f);
    g.setColour(juce::Colours::white);
    g.fillEllipse(lastX - 2.5f, lastY - 2.5f, 5.0f, 5.0f);

    g.setFont(juce::Font(9.0f, juce::Font::bold));
    g.setColour(FriedTofuLookAndFeel::textMuted);
    g.drawText(lastDiodeA == lastDiodeB ? "ODD SYM" : "ODD+EVEN ASYM",
               static_cast<int>(w) - 104, 6, 98, 12, juce::Justification::right);
}

void TransferCurveComponent::resized() {}

} // namespace FriedTofuUI
