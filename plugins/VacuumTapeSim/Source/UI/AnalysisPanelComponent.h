#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/TapeDSP.h"

namespace vts
{

class AnalysisPanelComponent : public juce::Component
{
public:
    explicit AnalysisPanelComponent(StereoTapeEngine* enginePtr) : engine(enginePtr) {}

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        // Smoked-Glass CRT Telemetry Housing
        g.setColour(juce::Colour(0xff0e1013));
        g.fillRoundedRectangle(bounds, 7.0f);
        g.setColour(juce::Colour(0xffd4af37).withAlpha(0.55f));
        g.drawRoundedRectangle(bounds, 7.0f, 1.4f);

        // Oscilloscope graticule
        g.setColour(juce::Colour(0xffd4af37).withAlpha(0.055f));
        for (int i = 1; i < 24; ++i)
        {
            const float gx = bounds.getX() + bounds.getWidth() * (static_cast<float>(i) / 24.0f);
            g.drawVerticalLine(juce::roundToInt(gx), bounds.getY(), bounds.getBottom());
        }
        for (int i = 1; i < 8; ++i)
        {
            const float gy = bounds.getY() + bounds.getHeight() * (static_cast<float>(i) / 8.0f);
            g.drawHorizontalLine(juce::roundToInt(gy), bounds.getX(), bounds.getRight());
        }

        auto inner = bounds.reduced(10.0f, 8.0f);
        const float totalW = inner.getWidth();

        auto freqArea     = inner.removeFromLeft(totalW * 0.34f).reduced(4.0f, 2.0f);
        auto hystArea     = inner.removeFromLeft(totalW * 0.28f).reduced(4.0f, 2.0f);
        auto orbitArea    = inner.removeFromLeft(totalW * 0.18f).reduced(4.0f, 2.0f);
        auto dynamicsArea = inner.reduced(4.0f, 2.0f);

        // Vertical dividers
        g.setColour(juce::Colour(0xffd4af37).withAlpha(0.16f));
        g.drawVerticalLine(juce::roundToInt(freqArea.getRight() + 4.0f), bounds.getY() + 8.0f, bounds.getBottom() - 8.0f);
        g.drawVerticalLine(juce::roundToInt(hystArea.getRight() + 4.0f), bounds.getY() + 8.0f, bounds.getBottom() - 8.0f);
        g.drawVerticalLine(juce::roundToInt(orbitArea.getRight() + 4.0f), bounds.getY() + 8.0f, bounds.getBottom() - 8.0f);

        drawFrequencyResponse(g, freqArea);
        drawHysteresisLoop(g, hystArea);
        drawFlutterOrbit(g, orbitArea);
        drawDynamicsMeters(g, dynamicsArea);
    }

private:
    StereoTapeEngine* engine = nullptr;

    void drawFrequencyResponse(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xffd4af37));
        g.setFont(juce::Font(10.5f, juce::Font::bold));
        g.drawText("HEAD BUMP & WALLACE RESPONSE", area.removeFromTop(16.0f), juce::Justification::centredLeft);

        if (engine == nullptr || area.getWidth() < 10.0f) return;

        const float plotBottom = area.getBottom() - 14.0f;
        const juce::Rectangle<float> plot(area.getX(), area.getY() + 2.0f, area.getWidth(), plotBottom - area.getY() - 2.0f);

        const float zeroY = plot.getY() + juce::jmap(0.0f, -15.0f, 12.0f, 1.0f, 0.0f) * plot.getHeight();
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawHorizontalLine(juce::roundToInt(zeroY), plot.getX(), plot.getRight());

        juce::Path curve, fillP;
        const float minF = 20.0f, maxF = 20000.0f;
        const int steps = std::max(32, static_cast<int>(plot.getWidth() * 0.5f));

        for (int i = 0; i <= steps; ++i)
        {
            const float norm = static_cast<float>(i) / static_cast<float>(steps);
            const float px = plot.getX() + norm * plot.getWidth();
            const double freq = static_cast<double>(minF) * std::pow(static_cast<double>(maxF / minF), static_cast<double>(norm));
            const float mag = engine->getMagnitudeAtFrequency(freq);
            const float db = juce::Decibels::gainToDecibels(std::max(1e-4f, mag));
            const float yNorm = juce::jmap(db, -15.0f, 12.0f, 1.0f, 0.0f);
            const float py = juce::jlimit(plot.getY(), plot.getBottom(), plot.getY() + yNorm * plot.getHeight());

            if (i == 0)
            {
                curve.startNewSubPath(px, py);
                fillP.startNewSubPath(px, zeroY);
                fillP.lineTo(px, py);
            }
            else
            {
                curve.lineTo(px, py);
                fillP.lineTo(px, py);
            }
        }
        fillP.lineTo(plot.getRight(), zeroY);
        fillP.closeSubPath();

        juce::ColourGradient fillGrad(juce::Colour(0xffd4af37).withAlpha(0.22f), plot.getCentreX(), plot.getY(),
                                      juce::Colour(0xffd4af37).withAlpha(0.01f), plot.getCentreX(), plot.getBottom(), false);
        g.setGradientFill(fillGrad);
        g.fillPath(fillP);

        g.setColour(juce::Colour(0xfff5e7b2));
        g.strokePath(curve, juce::PathStrokeType(1.9f));

        g.setFont(juce::Font(9.0f));
        g.setColour(juce::Colours::white.withAlpha(0.45f));
        g.drawText("30Hz", juce::roundToInt(plot.getX() + 4.0f), juce::roundToInt(plotBottom), 36, 12, juce::Justification::left);
        g.drawText("1kHz", juce::roundToInt(plot.getCentreX() - 18.0f), juce::roundToInt(plotBottom), 36, 12, juce::Justification::centred);
        g.drawText("18kHz", juce::roundToInt(plot.getRight() - 42.0f), juce::roundToInt(plotBottom), 40, 12, juce::Justification::right);
    }

    void drawHysteresisLoop(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xffd4af37));
        g.setFont(juce::Font(10.5f, juce::Font::bold));
        g.drawText("JILES-ATHERTON B-H LOOP", area.removeFromTop(16.0f), juce::Justification::centredLeft);

        if (engine == nullptr) return;

        auto plot = area.withTrimmedBottom(12.0f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawHorizontalLine(juce::roundToInt(plot.getCentreY()), plot.getX(), plot.getRight());
        g.drawVerticalLine(juce::roundToInt(plot.getCentreX()), plot.getY(), plot.getBottom());

        // Static anhysteretic reference backbone
        juce::Path anhyst;
        const int N = 48;
        for (int i = 0; i <= N; ++i)
        {
            const float normX = (static_cast<float>(i) / static_cast<float>(N)) * 2.0f - 1.0f;
            const float yVal = engine->getTransferFunction(normX);
            const float px = plot.getX() + (normX * 0.5f + 0.5f) * plot.getWidth();
            const float py = juce::jlimit(plot.getY(), plot.getBottom(),
                                          plot.getY() + juce::jmap(yVal, -1.35f, 1.35f, 1.0f, 0.0f) * plot.getHeight());
            if (i == 0) anhyst.startNewSubPath(px, py);
            else        anhyst.lineTo(px, py);
        }
        g.setColour(juce::Colour(0xffd4af37).withAlpha(0.45f));
        g.strokePath(anhyst, juce::PathStrokeType(1.4f));

        // Live stateful ferromagnetic B-H hysteresis loop trajectory
        std::array<StereoTapeEngine::HysteresisPoint, StereoTapeEngine::kHysteresisTracePoints> trace {};
        engine->copyHysteresisTrace(trace);

        juce::Path loopPath;
        bool started = false;
        float lastPx = plot.getCentreX(), lastPy = plot.getCentreY();
        for (size_t i = 0; i < trace.size(); ++i)
        {
            const float hNorm = juce::jlimit(-1.0f, 1.0f, trace[i].H / 3.0f);
            const float mNorm = juce::jlimit(-1.35f, 1.35f, trace[i].M);
            const float px = plot.getCentreX() + hNorm * (plot.getWidth() * 0.46f);
            const float py = plot.getY() + juce::jmap(mNorm, -1.35f, 1.35f, 1.0f, 0.0f) * plot.getHeight();
            if (!started) { loopPath.startNewSubPath(px, py); started = true; }
            else          { loopPath.lineTo(px, py); }
            lastPx = px;
            lastPy = py;
        }
        g.setColour(juce::Colour(0xffff9d3b).withAlpha(0.82f));
        g.strokePath(loopPath, juce::PathStrokeType(1.6f));

        // Live glowing magnetic domain head marker
        g.setColour(juce::Colour(0xffff9d3b).withAlpha(0.32f));
        g.fillEllipse(lastPx - 6.0f, lastPy - 6.0f, 12.0f, 12.0f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(lastPx - 2.5f, lastPy - 2.5f, 5.0f, 5.0f);

        g.setFont(juce::Font(9.0f));
        g.setColour(juce::Colour(0xffffb35c));
        g.drawText("H (FIELD) <-> M (FLUX)", juce::roundToInt(area.getX()), juce::roundToInt(area.getBottom() - 12.0f),
                   juce::roundToInt(area.getWidth()), 12, juce::Justification::centred);
    }

    void drawFlutterOrbit(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xffd4af37));
        g.setFont(juce::Font(10.5f, juce::Font::bold));
        g.drawText("CAPSTAN ORBIT", area.removeFromTop(16.0f), juce::Justification::centredLeft);

        if (engine == nullptr) return;
        auto plot = area.withTrimmedBottom(12.0f);
        const auto c = plot.getCentre();
        const float r = std::min(plot.getWidth(), plot.getHeight()) * 0.43f;

        g.setColour(juce::Colour(0xffd4af37).withAlpha(0.14f));
        g.drawEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.0f);
        g.drawEllipse(c.x - r * 0.5f, c.y - r * 0.5f, r, r, 1.0f);
        g.drawLine(c.x - r, c.y, c.x + r, c.y, 1.0f);
        g.drawLine(c.x, c.y - r, c.x, c.y + r, 1.0f);

        const float wow = engine->getLiveWow();
        const float angle = static_cast<float>(juce::Time::getMillisecondCounter() % 6283) * 0.002f;
        const float orbR = r * (0.35f + juce::jlimit(-0.55f, 0.55f, wow * 4.5f));
        const float ox = c.x + orbR * std::cos(angle);
        const float oy = c.y + orbR * std::sin(angle);

        g.setColour(juce::Colour(0xffd4af37).withAlpha(0.35f));
        g.drawLine(c.x, c.y, ox, oy, 1.4f);
        g.setColour(juce::Colour(0xffff9924));
        g.fillEllipse(ox - 4.5f, oy - 4.5f, 9.0f, 9.0f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(ox - 1.8f, oy - 1.8f, 3.6f, 3.6f);

        g.setFont(juce::Font(9.0f));
        g.setColour(juce::Colours::white.withAlpha(0.5f));
        g.drawText("WOW / SCRAPE", juce::roundToInt(area.getX()), juce::roundToInt(area.getBottom() - 12.0f),
                   juce::roundToInt(area.getWidth()), 12, juce::Justification::centred);
    }

    void drawDynamicsMeters(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xffd4af37));
        g.setFont(juce::Font(10.5f, juce::Font::bold));
        g.drawText("TUBE & OXIDE METERS", area.removeFromTop(16.0f), juce::Justification::centredLeft);

        if (engine == nullptr) return;

        const float gap = 6.0f;
        const float colW = (area.getWidth() - 3.0f * gap) / 4.0f;
        const float barH = area.getHeight() - 26.0f;

        auto drawBar = [&](int idx, float normVal, juce::Colour cTop, juce::Colour cBot, const char* lbl, const juce::String& valTxt)
        {
            const float bx = area.getX() + static_cast<float>(idx) * (colW + gap);
            const juce::Rectangle<float> barRect(bx, area.getY() + 2.0f, colW, barH);
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.fillRoundedRectangle(barRect, 2.0f);
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.drawRoundedRectangle(barRect, 2.0f, 1.0f);

            const float clamped = juce::jlimit(0.0f, 1.0f, normVal);
            const float fh = barRect.getHeight() * clamped;
            const juce::Rectangle<float> fill(barRect.getX() + 1.0f, barRect.getBottom() - fh, barRect.getWidth() - 2.0f, fh);
            juce::ColourGradient grad(cTop, fill.getX(), fill.getY(), cBot, fill.getX(), fill.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRect(fill);

            g.setFont(juce::Font(8.5f, juce::Font::bold));
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.drawText(lbl, juce::roundToInt(bx - 3.0f), juce::roundToInt(area.getBottom() - 21.0f),
                       juce::roundToInt(colW + 6.0f), 10, juce::Justification::centred);
            g.setColour(juce::Colour(0xfff5e7b2));
            g.drawText(valTxt, juce::roundToInt(bx - 5.0f), juce::roundToInt(area.getBottom() - 11.0f),
                       juce::roundToInt(colW + 10.0f), 10, juce::Justification::centred);
        };

        const float inPeak = std::max(engine->getLiveInputPeakL(), engine->getLiveInputPeakR());
        const float outPeak = std::max(engine->getLiveOutputPeakL(), engine->getLiveOutputPeakR());
        const float inDb = juce::Decibels::gainToDecibels(std::max(1e-4f, inPeak));
        const float outDb = juce::Decibels::gainToDecibels(std::max(1e-4f, outPeak));
        const float sagDb = engine->getLiveSagDb();
        const float satPct = juce::jlimit(0.0f, 100.0f, engine->getLiveTHD() * 180.0f);

        drawBar(0, juce::jmap(inDb, -42.0f, 3.0f, 0.0f, 1.0f),  juce::Colour(0xfff5e7b2), juce::Colour(0xff9e7b1c), "IN",  juce::String(inDb, 0));
        drawBar(1, juce::jmap(sagDb, 0.0f, -12.0f, 0.0f, 1.0f), juce::Colour(0xffff5533), juce::Colour(0xffaa3300), "SAG", juce::String(sagDb, 1));
        drawBar(2, satPct * 0.01f,                              juce::Colour(0xffffb347), juce::Colour(0xffcc6600), "SAT", juce::String(juce::roundToInt(satPct)) + "%");
        drawBar(3, juce::jmap(outDb, -42.0f, 3.0f, 0.0f, 1.0f), juce::Colour(0xff6fe6a0), juce::Colour(0xff238855), "OUT", juce::String(outDb, 0));
    }
};

} // namespace vts
