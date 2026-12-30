#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../DSP/TapeDSP.h"

namespace vts
{

class AnalysisPanelComponent : public juce::Component
{
public:
    explicit AnalysisPanelComponent(StereoTapeEngine* enginePtr) : engine(enginePtr) {}

    void setTargetCeilingDb(float ceilDb) noexcept { ceilingDb = ceilDb; }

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

        auto freqArea     = inner.removeFromLeft(totalW * 0.32f).reduced(4.0f, 2.0f);
        auto hystArea     = inner.removeFromLeft(totalW * 0.25f).reduced(4.0f, 2.0f);
        auto orbitArea    = inner.removeFromLeft(totalW * 0.17f).reduced(4.0f, 2.0f);
        auto dynamicsArea = inner.reduced(4.0f, 2.0f);

        // Vertical dividers
        g.setColour(juce::Colour(0xffd4af37).withAlpha(0.16f));
        g.drawVerticalLine(juce::roundToInt(freqArea.getRight() + 4.0f), bounds.getY() + 8.0f, bounds.getBottom() - 8.0f);
        g.drawVerticalLine(juce::roundToInt(hystArea.getRight() + 4.0f), bounds.getY() + 8.0f, bounds.getBottom() - 8.0f);
        g.drawVerticalLine(juce::roundToInt(orbitArea.getRight() + 4.0f), bounds.getY() + 8.0f, bounds.getBottom() - 8.0f);

        drawFrequencyResponse(g, freqArea);
        drawHysteresisLoop(g, hystArea);
        drawFlutterOrbit(g, orbitArea);
        drawMasteringMeters(g, dynamicsArea);
    }

private:
    StereoTapeEngine* engine = nullptr;
    float ceilingDb = -1.0f;

    void drawFrequencyResponse(juce::Graphics& g, juce::Rectangle<float> area)
    {
        auto headerRow = area.removeFromTop(16.0f);
        g.setColour(juce::Colour(0xffd4af37));
        g.setFont(juce::Font(10.2f, juce::Font::bold));
        g.drawText("IRON, HEAD BUMP & REPRO", headerRow, juce::Justification::centredLeft);

        // Vector legend: dashed REC EMPH vs solid NET (pure 7-bit ASCII + Graphics primitives)
        g.setFont(juce::Font(8.0f, juce::Font::bold));
        const float legRight = headerRow.getRight();
        g.setColour(juce::Colour(0xffff9d3b).withAlpha(0.75f));
        g.drawLine(legRight - 92.0f, headerRow.getCentreY(), legRight - 87.0f, headerRow.getCentreY(), 1.3f);
        g.drawLine(legRight - 84.0f, headerRow.getCentreY(), legRight - 79.0f, headerRow.getCentreY(), 1.3f);
        g.drawText("REC", juce::roundToInt(legRight - 76.0f), juce::roundToInt(headerRow.getY()), 24, 16, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xfff5e7b2));
        g.drawLine(legRight - 48.0f, headerRow.getCentreY(), legRight - 36.0f, headerRow.getCentreY(), 1.8f);
        g.drawText("NET", juce::roundToInt(legRight - 33.0f), juce::roundToInt(headerRow.getY()), 32, 16, juce::Justification::centredLeft);

        if (engine == nullptr || area.getWidth() < 10.0f) return;

        const float plotBottom = area.getBottom() - 14.0f;
        const juce::Rectangle<float> plot(area.getX(), area.getY() + 2.0f, area.getWidth(), plotBottom - area.getY() - 2.0f);

        const float zeroY = plot.getY() + juce::jmap(0.0f, -15.0f, 12.0f, 1.0f, 0.0f) * plot.getHeight();
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawHorizontalLine(juce::roundToInt(zeroY), plot.getX(), plot.getRight());

        juce::Path preCurve, curve, fillP;
        const float minF = 20.0f, maxF = 20000.0f;
        const int steps = std::max(32, static_cast<int>(plot.getWidth() * 0.5f));

        for (int i = 0; i <= steps; ++i)
        {
            const float norm = static_cast<float>(i) / static_cast<float>(steps);
            const float px = plot.getX() + norm * plot.getWidth();
            const double freq = static_cast<double>(minF) * std::pow(static_cast<double>(maxF / minF), static_cast<double>(norm));

            const float preMag = engine->getPreEmphasisMagnitudeAt(freq);
            const float preDb = juce::Decibels::gainToDecibels(std::max(1e-4f, preMag));
            const float preYNorm = juce::jmap(preDb, -15.0f, 12.0f, 1.0f, 0.0f);
            const float prePy = juce::jlimit(plot.getY(), plot.getBottom(), plot.getY() + preYNorm * plot.getHeight());

            const float mag = engine->getMagnitudeAtFrequency(freq);
            const float db = juce::Decibels::gainToDecibels(std::max(1e-4f, mag));
            const float yNorm = juce::jmap(db, -15.0f, 12.0f, 1.0f, 0.0f);
            const float py = juce::jlimit(plot.getY(), plot.getBottom(), plot.getY() + yNorm * plot.getHeight());

            if (i == 0)
            {
                preCurve.startNewSubPath(px, prePy);
                curve.startNewSubPath(px, py);
                fillP.startNewSubPath(px, zeroY);
                fillP.lineTo(px, py);
            }
            else
            {
                preCurve.lineTo(px, prePy);
                curve.lineTo(px, py);
                fillP.lineTo(px, py);
            }
        }
        fillP.lineTo(plot.getRight(), zeroY);
        fillP.closeSubPath();

        juce::Path dashedPre;
        const float dashLengths[2] = { 4.0f, 3.5f };
        juce::PathStrokeType(1.25f).createDashedStroke(dashedPre, preCurve, dashLengths, 2);
        g.setColour(juce::Colour(0xffff9d3b).withAlpha(0.55f));
        g.fillPath(dashedPre);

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
        g.setFont(juce::Font(10.2f, juce::Font::bold));
        g.drawText("JILES-ATHERTON B-H LOOP", area.removeFromTop(16.0f), juce::Justification::centredLeft);

        if (engine == nullptr) return;

        auto plot = area.withTrimmedBottom(12.0f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawHorizontalLine(juce::roundToInt(plot.getCentreY()), plot.getX(), plot.getRight());
        g.drawVerticalLine(juce::roundToInt(plot.getCentreX()), plot.getY(), plot.getBottom());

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
        g.setFont(juce::Font(10.2f, juce::Font::bold));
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
        const float capSpeed = engine->getLiveCapstanSpeed();
        const float angle = static_cast<float>(juce::Time::getMillisecondCounter() % 6283) * 0.002f * capSpeed;
        const float orbR = r * (0.35f + juce::jlimit(-0.55f, 0.55f, wow * 4.5f)) * capSpeed;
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

    void drawMasteringMeters(juce::Graphics& g, juce::Rectangle<float> area)
    {
        auto hdr = area.removeFromTop(16.0f);
        g.setColour(juce::Colour(0xffd4af37));
        g.setFont(juce::Font(10.2f, juce::Font::bold));
        g.drawText("LUFS, dBTP & MASTERING", hdr, juce::Justification::centredLeft);

        if (engine == nullptr) return;

        const float gap = 5.0f;
        const float colW = (area.getWidth() - 4.0f * gap) / 5.0f;
        const float barH = area.getHeight() - 26.0f;

        auto drawUnipolarBar = [&](int idx, float normVal, float tickNorm, juce::Colour tickCol,
                                   juce::Colour cTop, juce::Colour cBot, const char* lbl, const juce::String& valTxt)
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

            if (tickNorm >= 0.0f && tickNorm <= 1.0f)
            {
                const float ty = barRect.getBottom() - barRect.getHeight() * tickNorm;
                g.setColour(tickCol);
                g.drawHorizontalLine(juce::roundToInt(ty), barRect.getX() + 1.0f, barRect.getRight() - 1.0f);
            }

            g.setFont(juce::Font(8.2f, juce::Font::bold));
            g.setColour(juce::Colours::white.withAlpha(0.82f));
            g.drawText(lbl, juce::roundToInt(bx - 3.0f), juce::roundToInt(area.getBottom() - 21.0f),
                       juce::roundToInt(colW + 6.0f), 10, juce::Justification::centred);
            g.setColour(juce::Colour(0xfff5e7b2));
            g.drawText(valTxt, juce::roundToInt(bx - 5.0f), juce::roundToInt(area.getBottom() - 11.0f),
                       juce::roundToInt(colW + 10.0f), 10, juce::Justification::centred);
        };

        const float lufsS = engine->getLiveShortTermLufs();
        const float lufsM = engine->getLiveMomentaryLufs();
        const float tpMax = std::max(engine->getLiveTruePeakL(), engine->getLiveTruePeakR());
        const float tpDb  = juce::Decibels::gainToDecibels(std::max(1e-4f, tpMax));
        const float sagDb = engine->getLiveSagDb();
        const float limGr = engine->getLiveLimiterGrDb();
        const float corr  = engine->getLiveStereoCorr();

        const float lufsNorm  = juce::jmap(lufsS, -36.0f, 0.0f, 0.0f, 1.0f);
        const float lufsMNorm = (lufsM > -65.0f) ? juce::jlimit(0.0f, 1.0f, juce::jmap(lufsM, -36.0f, 0.0f, 0.0f, 1.0f)) : -1.0f;
        const juce::String lufsTxt = (lufsS > -65.0f) ? juce::String(lufsS, 1) : juce::String("--");

        const float tpNorm   = juce::jmap(tpDb, -36.0f, 3.0f, 0.0f, 1.0f);
        const float ceilNorm = juce::jlimit(0.0f, 1.0f, juce::jmap(ceilingDb, -36.0f, 3.0f, 0.0f, 1.0f));
        const juce::String tpTxt = (tpDb > -59.0f) ? juce::String(tpDb, 1) : juce::String("--");

        drawUnipolarBar(0, lufsNorm, lufsMNorm, juce::Colours::white.withAlpha(0.85f),
                        juce::Colour(0xfff5e7b2), juce::Colour(0xff9e7b1c), "LUFS", lufsTxt);
        // -14 LUFS streaming reference tick on LUFS bar
        {
            const float bx0 = area.getX();
            const float ref14Y = (area.getY() + 2.0f) + barH * (1.0f - juce::jmap(-14.0f, -36.0f, 0.0f, 0.0f, 1.0f));
            g.setColour(juce::Colour(0xff6fe6a0).withAlpha(0.75f));
            g.drawHorizontalLine(juce::roundToInt(ref14Y), bx0 + 1.0f, bx0 + colW - 1.0f);
        }

        drawUnipolarBar(1, tpNorm, ceilNorm, juce::Colour(0xffff6644),
                        juce::Colour(0xff6fe6a0), juce::Colour(0xff238855), "dBTP", tpTxt);
        drawUnipolarBar(2, juce::jmap(sagDb, 0.0f, -12.0f, 0.0f, 1.0f), -1.0f, juce::Colours::transparentBlack,
                        juce::Colour(0xffff5533), juce::Colour(0xffaa3300), "SAG", juce::String(sagDb, 1));
        drawUnipolarBar(3, juce::jmap(limGr, 0.0f, -9.0f, 0.0f, 1.0f), -1.0f, juce::Colours::transparentBlack,
                        juce::Colour(0xffffb347), juce::Colour(0xffcc6600), "TP GR", juce::String(limGr, 1));

        // Column 4: Bipolar Stereo Phase Correlation (-1 .. 0 .. +1)
        {
            const float bx = area.getX() + 4.0f * (colW + gap);
            const juce::Rectangle<float> barRect(bx, area.getY() + 2.0f, colW, barH);
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.fillRoundedRectangle(barRect, 2.0f);
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.drawRoundedRectangle(barRect, 2.0f, 1.0f);

            const float midY = barRect.getCentreY();
            g.setColour(juce::Colours::white.withAlpha(0.28f));
            g.drawHorizontalLine(juce::roundToInt(midY), barRect.getX() + 1.0f, barRect.getRight() - 1.0f);

            const float cClamp = juce::jlimit(-1.0f, 1.0f, corr);
            const float halfH = barRect.getHeight() * 0.5f;
            if (cClamp >= 0.0f)
            {
                const float fh = halfH * cClamp;
                g.setColour(juce::Colour(0xff6fe6a0));
                g.fillRect(barRect.getX() + 1.0f, midY - fh, barRect.getWidth() - 2.0f, fh);
            }
            else
            {
                const float fh = halfH * (-cClamp);
                g.setColour(juce::Colour(0xffff5544));
                g.fillRect(barRect.getX() + 1.0f, midY, barRect.getWidth() - 2.0f, fh);
            }

            g.setFont(juce::Font(8.2f, juce::Font::bold));
            g.setColour(juce::Colours::white.withAlpha(0.82f));
            g.drawText("CORR", juce::roundToInt(bx - 3.0f), juce::roundToInt(area.getBottom() - 21.0f),
                       juce::roundToInt(colW + 6.0f), 10, juce::Justification::centred);
            g.setColour(cClamp >= 0.0f ? juce::Colour(0xfff5e7b2) : juce::Colour(0xffff8877));
            g.drawText(juce::String(cClamp, 2), juce::roundToInt(bx - 5.0f), juce::roundToInt(area.getBottom() - 11.0f),
                       juce::roundToInt(colW + 10.0f), 10, juce::Justification::centred);
        }
    }
};

} // namespace vts
