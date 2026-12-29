#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../PluginProcessor.h"
#include "LookAndFeel.h"
#include <functional>

namespace FriedTofuUI
{

/**
 * Interactive 3-Band Linear-Phase Crossover Display.
 * - Click band regions (LOW / MID / HIGH) to select active band matrix.
 * - Drag vertical split handles to adjust Crossover Low-Mid and Mid-High frequencies.
 * - Displays real-time per-band peak level & clip gain-reduction glow bars plus M/S/BYP badges.
 */
class MultibandCrossoverView : public juce::Component
{
public:
    MultibandCrossoverView(FriedTofuMBAudioProcessor& p,
                           std::function<int()> getSelected,
                           std::function<void(int)> onSelectBand)
        : proc(p), getSelBand(std::move(getSelected)), selectBandCb(std::move(onSelectBand))
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0b0f11));
        g.fillRoundedRectangle(bounds, 5.0f);
        g.setColour(FriedTofuLookAndFeel::lineBorder);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

        const float fc1 = proc.getAPVTS().getRawParameterValue("crossoverLow")->load();
        const float fc2 = proc.getAPVTS().getRawParameterValue("crossoverHigh")->load();
        const float x1 = freqToX(fc1, bounds);
        const float x2 = freqToX(fc2, bounds);
        const int sel = getSelBand ? getSelBand() : 1;

        const float xs[4] = { bounds.getX(), x1, x2, bounds.getRight() };
        const char* names[3] = { "LOW", "MID", "HIGH" };
        const juce::Colour cols[3] = {
            juce::Colour(0xffc9793d),
            juce::Colour(0xff6fe6a0),
            juce::Colour(0xff5cb8e4)
        };

        auto& eng = proc.getEngine();
        for (int b = 0; b < 3; ++b)
        {
            const juce::Rectangle<float> bandRect(xs[b], bounds.getY(), xs[b + 1] - xs[b], bounds.getHeight());
            const bool isSel = (b == sel);
            const bool isMute = proc.getBandMuted(b);
            const bool isSolo = proc.getBandSoloed(b);
            const bool isByp  = proc.getBandBypassed(b);

            if (isSel)
            {
                g.setColour(cols[b].withAlpha(0.11f));
                g.fillRect(bandRect.reduced(1.0f));
                g.setColour(cols[b].withAlpha(0.75f));
                g.fillRect(bandRect.getX() + 1.0f, bandRect.getY() + 1.0f, bandRect.getWidth() - 2.0f, 3.0f);
            }

            // Live peak energy fill from bottom
            const float peak = eng.getLiveBandPeak(b);
            const float peakDb = juce::Decibels::gainToDecibels(std::max(1e-4f, peak));
            const float peakNorm = juce::jlimit(0.0f, 1.0f, juce::jmap(peakDb, -48.0f, 0.0f, 0.0f, 1.0f));
            const float fh = (bandRect.getHeight() - 26.0f) * peakNorm;
            if (!isMute)
            {
                juce::ColourGradient grad(cols[b].withAlpha(0.32f), bandRect.getCentreX(), bandRect.getBottom() - fh,
                                          cols[b].withAlpha(0.04f), bandRect.getCentreX(), bandRect.getBottom(), false);
                g.setGradientFill(grad);
                g.fillRect(bandRect.getX() + 2.0f, bandRect.getBottom() - fh, bandRect.getWidth() - 4.0f, fh);
            }

            // Top clip-GR bar
            const float grNorm = juce::jlimit(0.0f, 1.0f, eng.getLiveBandGrDb(b) / 18.0f);
            if (grNorm > 0.01f && !isByp && !isMute)
            {
                g.setColour(juce::Colour(0xffff6633).withAlpha(0.65f));
                g.fillRect(bandRect.getX() + 2.0f, bandRect.getY() + 4.0f, (bandRect.getWidth() - 4.0f) * grNorm, 4.0f);
            }

            // Band title + compact live M/S/BYP status pills
            g.setFont(juce::Font(10.0f, juce::Font::bold));
            g.setColour(isMute ? FriedTofuLookAndFeel::textMuted : (isSel ? cols[b].brighter(0.25f) : FriedTofuLookAndFeel::textLight));
            g.drawText(names[b], bandRect.reduced(6.0f, 10.0f), juce::Justification::topLeft, false);

            juce::String tag;
            if (isMute) tag = "[M]";
            else if (isSolo) tag = "[S]";
            else if (isByp) tag = "[BYP]";
            if (tag.isNotEmpty())
            {
                g.setFont(juce::Font(9.0f, juce::Font::bold));
                g.setColour(isSolo ? juce::Colour(0xff6fe6a0) : (isMute ? juce::Colour(0xffff6633) : FriedTofuLookAndFeel::textMuted));
                g.drawText(tag, bandRect.reduced(6.0f, 10.0f), juce::Justification::topRight, false);
            }

            const float drvDb = proc.getBandDriveDb(b);
            g.setFont(juce::Font(9.0f));
            g.setColour(FriedTofuLookAndFeel::textMuted);
            g.drawText(juce::String(drvDb, 1) + " dB", bandRect.reduced(6.0f, 24.0f), juce::Justification::topLeft, false);
        }

        // Frequency grid labels
        g.setFont(juce::Font(8.5f));
        g.setColour(juce::Colours::white.withAlpha(0.32f));
        for (float f : { 60.0f, 120.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f })
        {
            const float gx = freqToX(f, bounds);
            g.drawVerticalLine(juce::roundToInt(gx), bounds.getY() + 18.0f, bounds.getBottom() - 14.0f);
            const juce::String lbl = (f >= 1000.0f) ? (juce::String(f / 1000.0f, 0) + "k") : juce::String(f, 0);
            g.drawText(lbl, juce::roundToInt(gx - 14.0f), juce::roundToInt(bounds.getBottom() - 13.0f), 28, 11, juce::Justification::centred);
        }

        // Draggable crossover split handles
        auto drawHandle = [&](float hx, float freqHz, bool active)
        {
            g.setColour(active ? juce::Colours::white : FriedTofuLookAndFeel::copperGold);
            g.drawLine(hx, bounds.getY(), hx, bounds.getBottom(), active ? 2.4f : 1.7f);
            const juce::Rectangle<float> pill(hx - 23.0f, bounds.getCentreY() - 9.0f, 46.0f, 18.0f);
            g.setColour(juce::Colour(0xff14191c));
            g.fillRoundedRectangle(pill, 3.0f);
            g.setColour(active ? juce::Colours::white : FriedTofuLookAndFeel::copperGold);
            g.drawRoundedRectangle(pill, 3.0f, 1.0f);
            g.setFont(juce::Font(8.5f, juce::Font::bold));
            const juce::String fTxt = (freqHz >= 1000.0f) ? (juce::String(freqHz / 1000.0f, 2) + "k") : (juce::String(freqHz, 0) + "Hz");
            g.drawText(fTxt, pill, juce::Justification::centred);
        };
        drawHandle(x1, fc1, dragTarget == 1);
        drawHandle(x2, fc2, dragTarget == 2);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const float fc1 = proc.getAPVTS().getRawParameterValue("crossoverLow")->load();
        const float fc2 = proc.getAPVTS().getRawParameterValue("crossoverHigh")->load();
        const float x1 = freqToX(fc1, bounds);
        const float x2 = freqToX(fc2, bounds);

        if (std::abs(e.x - x1) < 12.0f)      dragTarget = 1;
        else if (std::abs(e.x - x2) < 12.0f) dragTarget = 2;
        else
        {
            dragTarget = 0;
            if (selectBandCb)
            {
                if (e.x < x1)      selectBandCb(0);
                else if (e.x < x2) selectBandCb(1);
                else               selectBandCb(2);
            }
        }
        repaint();
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (dragTarget == 0) return;
        const auto bounds = getLocalBounds().toFloat();
        const float f = xToFreq(static_cast<float>(e.x), bounds);
        if (dragTarget == 1)
        {
            if (auto* p = proc.getAPVTS().getParameter("crossoverLow"))
                p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(60.0f, 1200.0f, f)));
        }
        else if (dragTarget == 2)
        {
            if (auto* p = proc.getAPVTS().getParameter("crossoverHigh"))
                p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(1200.0f, 12000.0f, f)));
        }
        repaint();
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        dragTarget = 0;
        repaint();
    }

private:
    static constexpr float kMinF = 30.0f;
    static constexpr float kMaxF = 18000.0f;

    static float freqToX(float f, juce::Rectangle<float> b) noexcept
    {
        const float n = std::log(std::clamp(f, kMinF, kMaxF) / kMinF) / std::log(kMaxF / kMinF);
        return b.getX() + n * b.getWidth();
    }

    static float xToFreq(float x, juce::Rectangle<float> b) noexcept
    {
        const float n = std::clamp((x - b.getX()) / std::max(1.0f, b.getWidth()), 0.0f, 1.0f);
        return kMinF * std::pow(kMaxF / kMinF, n);
    }

    FriedTofuMBAudioProcessor& proc;
    std::function<int()> getSelBand;
    std::function<void(int)> selectBandCb;
    int dragTarget = 0;
};

} // namespace FriedTofuUI
