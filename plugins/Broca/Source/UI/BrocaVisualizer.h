#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "../DSP/BrocaEngine.h"
#include "BrocaLookAndFeel.h"
#include <array>
#include <cmath>

namespace BrocaUI
{

/**
 * BrocaVisualizer renders the dual Neuro-Acoustic Speech Lab Monitor:
 *  - Left Pane:  Real-Time Mid-Sagittal Vocal Tract X-Ray (10-section pharynx-to-lips anatomy,
 *                velum nasal valve, Bezier tongue dorsum, lip aperture, and acoustic pressure waves)
 *  - Right Pane: Interactive 2D Cortical IPA Vowel & Latent Pad (Z1 Tongue Front-Back x Z0 Jaw Height)
 *                with live 28-frame neural phosphor trail + 8-bar Z0..Z7 activation meter
 */
class BrocaVisualizer : public juce::Component,
                        private juce::Timer
{
public:
    BrocaVisualizer(const BrocaDSP::BrocaEngine& engineRef,
                    juce::AudioProcessorValueTreeState& apvtsRef)
        : engine_(engineRef), apvts_(apvtsRef)
    {
        startTimerHz(30);
    }

    ~BrocaVisualizer() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        const auto full = getLocalBounds().toFloat();
        const float splitX = full.getWidth() * 0.56f;

        auto leftRect  = juce::Rectangle<float>(full.getX(), full.getY(), splitX - 5.0f, full.getHeight());
        auto rightRect = juce::Rectangle<float>(splitX + 5.0f, full.getY(), full.getWidth() - splitX - 5.0f, full.getHeight());

        drawSagittalXRay(g, leftRect);
        drawCorticalPad(g, rightRect);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        auto padRect = getPadBounds();
        if (padRect.contains(e.position))
        {
            draggingPad_ = true;
            if (auto* p0 = apvts_.getParameter("latent_0")) p0->beginChangeGesture();
            if (auto* p1 = apvts_.getParameter("latent_1")) p1->beginChangeGesture();
            updateLatentsFromMouse(e.position, padRect);
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (draggingPad_)
            updateLatentsFromMouse(e.position, getPadBounds());
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (draggingPad_)
        {
            draggingPad_ = false;
            if (auto* p0 = apvts_.getParameter("latent_0")) p0->endChangeGesture();
            if (auto* p1 = apvts_.getParameter("latent_1")) p1->endChangeGesture();
        }
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (getPadBounds().contains(e.position))
        {
            if (auto* p0 = apvts_.getParameter("latent_0")) p0->setValueNotifyingHost(0.5f);
            if (auto* p1 = apvts_.getParameter("latent_1")) p1->setValueNotifyingHost(0.5f);
        }
    }

private:
    void timerCallback() override
    {
        telemetry_ = engine_.getTelemetry();
        wavePhase_ += 0.18f + 1.4f * std::min(1.0f, telemetry_.outputRms * 4.0f);
        if (wavePhase_ > 628.0f) wavePhase_ -= 628.0f;

        trail_[trailIdx_] = { telemetry_.latents[1], telemetry_.latents[0] };
        trailIdx_ = (trailIdx_ + 1) % kTrailLen;
        repaint();
    }

    juce::Rectangle<float> getPadBounds() const
    {
        const auto full = getLocalBounds().toFloat();
        const float splitX = full.getWidth() * 0.56f;
        auto rightRect = juce::Rectangle<float>(splitX + 5.0f, full.getY(), full.getWidth() - splitX - 5.0f, full.getHeight());
        return rightRect.reduced(12.0f, 28.0f).withTrimmedBottom(38.0f);
    }

    void updateLatentsFromMouse(juce::Point<float> pt, juce::Rectangle<float> pad)
    {
        if (pad.getWidth() < 10.0f || pad.getHeight() < 10.0f) return;
        // X: Left = Back (-3), Right = Front (+3) -> latent_1
        // Y: Top = Closed (-3), Bottom = Open (+3) -> latent_0
        float normX = std::clamp((pt.x - pad.getX()) / pad.getWidth(), 0.0f, 1.0f);
        float normY = std::clamp((pt.y - pad.getY()) / pad.getHeight(), 0.0f, 1.0f);

        if (auto* p1 = apvts_.getParameter("latent_1")) p1->setValueNotifyingHost(normX);
        if (auto* p0 = apvts_.getParameter("latent_0")) p0->setValueNotifyingHost(normY);
    }

    void drawSagittalXRay(juce::Graphics& g, juce::Rectangle<float> r)
    {
        // CRT Lab Screen Frame
        g.setColour(BrocaLookAndFeel::kPanelRecess);
        g.fillRoundedRectangle(r, 7.0f);

        // Subtle diagnostic grid
        g.setColour(BrocaLookAndFeel::kPhosphorCyan.withAlpha(0.055f));
        for (float gx = r.getX() + 24.0f; gx < r.getRight(); gx += 24.0f)
            g.drawVerticalLine(static_cast<int>(gx), r.getY() + 4.0f, r.getBottom() - 4.0f);
        for (float gy = r.getY() + 24.0f; gy < r.getBottom(); gy += 24.0f)
            g.drawHorizontalLine(static_cast<int>(gy), r.getX() + 4.0f, r.getRight() - 4.0f);

        g.setColour(BrocaLookAndFeel::kBorderSteel);
        g.drawRoundedRectangle(r, 7.0f, 1.2f);

        // Header telemetry title
        g.setColour(BrocaLookAndFeel::kPhosphorCyan);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawText("SAGITTAL VOCAL TRACT X-RAY  //  10-SEC WAVEGUIDE",
                   r.reduced(12.0f, 7.0f).removeFromTop(16.0f), juce::Justification::centredLeft);

        // Build anatomical centerline from Glottis (bottom-left pharynx) -> Velum bend -> Lips (mid-right)
        const float x0 = r.getX() + r.getWidth() * 0.22f;
        const float y0 = r.getBottom() - 28.0f;
        const float bendX = r.getX() + r.getWidth() * 0.26f;
        const float bendY = r.getY() + r.getHeight() * 0.36f;
        const float lipX  = r.getX() + r.getWidth() * 0.78f;
        const float lipY  = r.getY() + r.getHeight() * 0.48f;

        std::array<juce::Point<float>, 10> centerPts;
        std::array<juce::Point<float>, 10> normals;

        for (int i = 0; i < 10; ++i)
        {
            float t = static_cast<float>(i) / 9.0f;
            // Quadratic Bezier centerline curving up pharynx then forward to lips
            float u = 1.0f - t;
            float cx = u * u * x0 + 2.0f * u * t * bendX + t * t * lipX;
            float cy = u * u * y0 + 2.0f * u * t * bendY + t * t * lipY;
            centerPts[static_cast<size_t>(i)] = { cx, cy };
        }

        for (int i = 0; i < 10; ++i)
        {
            auto pPrev = centerPts[static_cast<size_t>(std::max(0, i - 1))];
            auto pNext = centerPts[static_cast<size_t>(std::min(9, i + 1))];
            float dx = pNext.x - pPrev.x;
            float dy = pNext.y - pPrev.y;
            float len = std::max(0.001f, std::hypot(dx, dy));
            // Outward dorsal/roof normal pointing up/left
            normals[static_cast<size_t>(i)] = { dy / len, -dx / len };
        }

        // Nasal Cavity Roof & Movable Soft Palate (Velum Valve)
        const float velumGap = 4.0f + 16.0f * telemetry_.velumOpen;
        juce::Path nasalPath;
        nasalPath.startNewSubPath(bendX + 6.0f, bendY - 14.0f);
        nasalPath.quadraticTo(bendX + 55.0f, bendY - 38.0f, lipX - 6.0f, bendY - 18.0f);
        nasalPath.lineTo(lipX - 10.0f, bendY - 6.0f);
        nasalPath.quadraticTo(bendX + 48.0f, bendY - 18.0f + velumGap * 0.45f, bendX + 12.0f, bendY - 2.0f + velumGap * 0.45f);
        nasalPath.closeSubPath();

        g.setColour(BrocaLookAndFeel::kCorticalAmb.withAlpha(0.07f + 0.22f * telemetry_.velumOpen));
        g.fillPath(nasalPath);
        g.setColour(BrocaLookAndFeel::kCorticalAmb.withAlpha(0.35f + 0.55f * telemetry_.velumOpen));
        g.strokePath(nasalPath, juce::PathStrokeType(1.4f));

        // Construct Vocal Tract Upper (Palate/Pharynx Wall) & Lower (Tongue/Jaw) Polygons from live tractAreas[0..9]
        juce::Path tractChamber;
        juce::Path upperWall;
        juce::Path tongueContour;

        for (int i = 0; i < 10; ++i)
        {
            float halfW = 6.5f + 7.2f * std::sqrt(std::max(0.1f, telemetry_.tractAreas[static_cast<size_t>(i)]));
            auto c = centerPts[static_cast<size_t>(i)];
            auto n = normals[static_cast<size_t>(i)];
            juce::Point<float> upPt { c.x + n.x * halfW * 0.85f, c.y + n.y * halfW * 0.85f };
            if (i == 0) { tractChamber.startNewSubPath(upPt); upperWall.startNewSubPath(upPt); }
            else        { tractChamber.lineTo(upPt);          upperWall.lineTo(upPt); }
        }

        for (int i = 9; i >= 0; --i)
        {
            float halfW = 6.5f + 7.2f * std::sqrt(std::max(0.1f, telemetry_.tractAreas[static_cast<size_t>(i)]));
            auto c = centerPts[static_cast<size_t>(i)];
            auto n = normals[static_cast<size_t>(i)];
            juce::Point<float> loPt { c.x - n.x * halfW * 1.05f, c.y - n.y * halfW * 1.05f };
            tractChamber.lineTo(loPt);
            if (i == 9) tongueContour.startNewSubPath(loPt);
            else        tongueContour.lineTo(loPt);
        }
        tractChamber.closeSubPath();

        // Fill glowing X-ray lumen
        juce::ColourGradient lumenGrad(BrocaLookAndFeel::kPhosphorCyan.withAlpha(0.26f), x0, y0,
                                       BrocaLookAndFeel::kPhosphorCyan.withAlpha(0.08f), lipX, lipY, false);
        g.setGradientFill(lumenGrad);
        g.fillPath(tractChamber);

        // Draw internal 10-section scattering junction ribs & standing pressure waves
        const float energy = std::clamp(telemetry_.outputRms * 5.0f, 0.05f, 1.0f);
        for (int i = 0; i < 10; ++i)
        {
            float halfW = 6.5f + 7.2f * std::sqrt(std::max(0.1f, telemetry_.tractAreas[static_cast<size_t>(i)]));
            auto c = centerPts[static_cast<size_t>(i)];
            auto n = normals[static_cast<size_t>(i)];
            float wave = 0.5f + 0.5f * std::sin(wavePhase_ - static_cast<float>(i) * 0.65f);
            g.setColour(BrocaLookAndFeel::kPhosphorCyan.withAlpha(0.15f + 0.45f * energy * wave));
            g.drawLine(c.x + n.x * halfW * 0.82f, c.y + n.y * halfW * 0.82f,
                       c.x - n.x * halfW * 1.02f, c.y - n.y * halfW * 1.02f, 1.3f);
        }

        //Radiating acoustic wavefront arcs outside the lips
        for (int ring = 1; ring <= 3; ++ring)
        {
            float rad = 10.0f + ring * 13.0f + std::fmod(wavePhase_ * 3.0f, 13.0f);
            float alpha = std::max(0.0f, (0.45f - ring * 0.11f) * energy);
            juce::Path waveArc;
            waveArc.addCentredArc(lipX + 6.0f, lipY, rad, rad, 0.0f, 0.95f, 2.20f, true);
            g.setColour(BrocaLookAndFeel::kPhosphorCyan.withAlpha(alpha));
            g.strokePath(waveArc, juce::PathStrokeType(1.5f));
        }

        // Stroke anatomical walls
        g.setColour(BrocaLookAndFeel::kPhosphorCyan.withAlpha(0.90f));
        g.strokePath(upperWall, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(BrocaLookAndFeel::kCorticalAmb.withAlpha(0.92f));
        g.strokePath(tongueContour, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Glottis & Anatomical Labels + Live Telemetry Readouts (right column inside X-ray panel)
        g.setFont(juce::Font(juce::FontOptions(10.5f)));
        g.setColour(BrocaLookAndFeel::kTextMuted);
        g.drawText("GLOTTIS", static_cast<int>(x0 - 30.0f), static_cast<int>(y0 + 3.0f), 64, 14, juce::Justification::centred);
        g.drawText("VELUM",   static_cast<int>(bendX - 8.0f), static_cast<int>(bendY - 36.0f), 54, 14, juce::Justification::centredLeft);
        g.drawText("LIPS",    static_cast<int>(lipX + 8.0f), static_cast<int>(lipY + 14.0f), 42, 14, juce::Justification::centredLeft);

        // Right-side numeric telemetry + MIDI Poly / Note Lock readout + IN/OUT meters
        static constexpr const char* kNoteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        float midiFloat = 69.0f + 12.0f * std::log2(std::max(30.0f, telemetry_.trackedPitchHz) / 440.0f);
        int midiNote = std::clamp(static_cast<int>(std::round(midiFloat)), 12, 108);
        juce::String noteStr = juce::String(kNoteNames[midiNote % 12]) + juce::String((midiNote / 12) - 1);
        juce::String pitchLine;
        if (telemetry_.activeMidiVoices > 0)
            pitchLine = "MIDI: " + juce::String(telemetry_.activeMidiVoices) + " voice(s)";
        else
            pitchLine = "f0: " + juce::String(static_cast<int>(std::round(telemetry_.trackedPitchHz))) + "Hz"
                      + ((telemetry_.pitchConfidence >= 0.62f) ? (" [" + noteStr + "]") : "");

        auto statsArea = r.reduced(12.0f, 28.0f).removeFromRight(116.0f);
        g.setColour(BrocaLookAndFeel::kTextBright);
        g.setFont(juce::Font(juce::FontOptions(10.8f)));
        juce::String info;
        info << "Tract: " << juce::String(telemetry_.effectiveTractCm, 1) << " cm\n"
             << pitchLine << "\n"
             << "Jaw:   " << juce::String(static_cast<int>(telemetry_.jawOpen * 100.0f)) << "%\n"
             << "Velum: " << juce::String(static_cast<int>(telemetry_.velumOpen * 100.0f)) << "%\n"
             << "Voice: " << juce::String(static_cast<int>(telemetry_.voicedRatio * 100.0f)) << "%";
        g.drawMultiLineText(info, static_cast<int>(statsArea.getX()), static_cast<int>(statsArea.getY() + 10.0f),
                            static_cast<int>(statsArea.getWidth()));

        // Compact IN / OUT Level Bars at bottom-right of X-ray screen
        auto meterArea = statsArea.removeFromBottom(48.0f);
        drawMiniMeter(g, meterArea.removeFromTop(18.0f), "IN",  telemetry_.inputRms,  BrocaLookAndFeel::kPhosphorCyan);
        meterArea.removeFromTop(6.0f);
        drawMiniMeter(g, meterArea.removeFromTop(18.0f), "OUT", telemetry_.outputRms, BrocaLookAndFeel::kCorticalAmb);
    }

    static void drawMiniMeter(juce::Graphics& g, juce::Rectangle<float> area, const char* label, float rms, juce::Colour col)
    {
        g.setColour(BrocaLookAndFeel::kTextMuted);
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(label, area.removeFromLeft(26.0f), juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff080c11));
        g.fillRoundedRectangle(area, 3.0f);
        g.setColour(BrocaLookAndFeel::kBorderSteel);
        g.drawRoundedRectangle(area, 3.0f, 1.0f);

        float db = 20.0f * std::log10(std::max(1e-5f, rms));
        float norm = std::clamp((db + 48.0f) / 48.0f, 0.0f, 1.0f);
        auto fill = area.reduced(2.0f);
        fill.setWidth(fill.getWidth() * norm);
        g.setColour(col.withAlpha(0.85f));
        g.fillRoundedRectangle(fill, 2.0f);
    }

    void drawCorticalPad(juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour(BrocaLookAndFeel::kPanelRecess);
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(BrocaLookAndFeel::kBorderSteel);
        g.drawRoundedRectangle(r, 7.0f, 1.2f);

        g.setColour(BrocaLookAndFeel::kCorticalAmb);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawText("CORTICAL IPA LATENT PAD  (DRAG Z1 x Z0)",
                   r.reduced(12.0f, 7.0f).removeFromTop(16.0f), juce::Justification::centredLeft);

        auto pad = getPadBounds();
        g.setColour(juce::Colour(0xff090d13));
        g.fillRoundedRectangle(pad, 5.0f);
        g.setColour(BrocaLookAndFeel::kBorderSteel.withAlpha(0.8f));
        g.drawRoundedRectangle(pad, 5.0f, 1.0f);

        // Crosshairs & IPA Vowel Trapezoid Landmarks
        g.setColour(BrocaLookAndFeel::kBorderSteel.withAlpha(0.45f));
        g.drawHorizontalLine(static_cast<int>(pad.getCentreY()), pad.getX(), pad.getRight());
        g.drawVerticalLine(static_cast<int>(pad.getCentreX()), pad.getY(), pad.getBottom());

        struct VowelLandmark { const char* sym; float nx; float ny; };
        constexpr std::array<VowelLandmark, 7> kVowels = {{
            { "/i/", 0.86f, 0.16f }, // High Front
            { "/e/", 0.78f, 0.44f }, // Mid Front
            { "/ae/",0.70f, 0.82f }, // Low Front
            { "/a/", 0.30f, 0.86f }, // Low Back
            { "/o/", 0.20f, 0.48f }, // Mid Back
            { "/u/", 0.16f, 0.18f }, // High Back
            { "/@/", 0.50f, 0.50f }  // Central Schwa
        }};

        // Connect trapezoid outline
        juce::Path trap;
        trap.startNewSubPath(pad.getX() + pad.getWidth() * kVowels[0].nx, pad.getY() + pad.getHeight() * kVowels[0].ny);
        trap.lineTo(pad.getX() + pad.getWidth() * kVowels[2].nx, pad.getY() + pad.getHeight() * kVowels[2].ny);
        trap.lineTo(pad.getX() + pad.getWidth() * kVowels[3].nx, pad.getY() + pad.getHeight() * kVowels[3].ny);
        trap.lineTo(pad.getX() + pad.getWidth() * kVowels[5].nx, pad.getY() + pad.getHeight() * kVowels[5].ny);
        trap.closeSubPath();
        g.setColour(BrocaLookAndFeel::kPhosphorCyan.withAlpha(0.14f));
        g.strokePath(trap, juce::PathStrokeType(1.1f));

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.setColour(BrocaLookAndFeel::kTextMuted.withAlpha(0.75f));
        for (const auto& vw : kVowels)
        {
            float vx = pad.getX() + pad.getWidth() * vw.nx;
            float vy = pad.getY() + pad.getHeight() * vw.ny;
            g.drawText(vw.sym, static_cast<int>(vx - 14.0f), static_cast<int>(vy - 7.0f), 28, 14, juce::Justification::centred);
        }

        // Phosphor neural trajectory trail (live cortical latent motion)
        for (size_t k = 1; k < kTrailLen; ++k)
        {
            size_t i0 = (trailIdx_ + k - 1) % kTrailLen;
            size_t i1 = (trailIdx_ + k) % kTrailLen;
            float x0 = pad.getX() + pad.getWidth()  * ((trail_[i0].x + 3.0f) / 6.0f);
            float y0 = pad.getY() + pad.getHeight() * ((trail_[i0].y + 3.0f) / 6.0f);
            float x1 = pad.getX() + pad.getWidth()  * ((trail_[i1].x + 3.0f) / 6.0f);
            float y1 = pad.getY() + pad.getHeight() * ((trail_[i1].y + 3.0f) / 6.0f);
            float alpha = static_cast<float>(k) / static_cast<float>(kTrailLen);
            g.setColour(BrocaLookAndFeel::kPhosphorCyan.withAlpha(0.65f * alpha));
            g.drawLine(x0, y0, x1, y1, 1.8f);
        }

        // Live cortical dot
        float liveX = pad.getX() + pad.getWidth()  * ((telemetry_.latents[1] + 3.0f) / 6.0f);
        float liveY = pad.getY() + pad.getHeight() * ((telemetry_.latents[0] + 3.0f) / 6.0f);
        g.setColour(BrocaLookAndFeel::kPhosphorCyan.withAlpha(0.30f));
        g.fillEllipse(liveX - 9.0f, liveY - 9.0f, 18.0f, 18.0f);
        g.setColour(BrocaLookAndFeel::kPhosphorCyan);
        g.fillEllipse(liveX - 4.2f, liveY - 4.2f, 8.4f, 8.4f);

        // User Bias Target Crosshair (Amber)
        float biasZ0 = *apvts_.getRawParameterValue("latent_0");
        float biasZ1 = *apvts_.getRawParameterValue("latent_1");
        float bx = pad.getX() + pad.getWidth()  * ((biasZ1 + 3.0f) / 6.0f);
        float by = pad.getY() + pad.getHeight() * ((biasZ0 + 3.0f) / 6.0f);
        g.setColour(BrocaLookAndFeel::kCorticalAmb);
        g.drawEllipse(bx - 6.5f, by - 6.5f, 13.0f, 13.0f, 1.6f);
        g.drawLine(bx - 10.0f, by, bx + 10.0f, by, 1.2f);
        g.drawLine(bx, by - 10.0f, bx, by + 10.0f, 1.2f);

        // Bottom 8-Bar Bipolar Latent Telemetry Strip (Z0..Z7)
        auto barStrip = juce::Rectangle<float>(pad.getX(), pad.getBottom() + 6.0f, pad.getWidth(), 30.0f);
        const float slotW = barStrip.getWidth() / 8.0f;
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        for (int i = 0; i < 8; ++i)
        {
            auto slot = juce::Rectangle<float>(barStrip.getX() + i * slotW + 2.0f, barStrip.getY(), slotW - 4.0f, barStrip.getHeight());
            auto labelArea = slot.removeFromBottom(12.0f);
            g.setColour(BrocaLookAndFeel::kTextMuted);
            g.drawText("Z" + juce::String(i), labelArea, juce::Justification::centred);

            g.setColour(juce::Colour(0xff090d13));
            g.fillRoundedRectangle(slot, 2.0f);
            float midY = slot.getCentreY();
            float zNorm = std::clamp(telemetry_.latents[static_cast<size_t>(i)] / 3.0f, -1.0f, 1.0f);
            float h = std::abs(zNorm) * (slot.getHeight() * 0.48f);
            float topY = (zNorm >= 0.0f) ? (midY - h) : midY;
            g.setColour(zNorm >= 0.0f ? BrocaLookAndFeel::kPhosphorCyan : BrocaLookAndFeel::kCorticalAmb);
            g.fillRect(slot.getX() + 2.0f, topY, slot.getWidth() - 4.0f, std::max(1.5f, h));
        }
    }

    static constexpr size_t kTrailLen = 28;
    const BrocaDSP::BrocaEngine& engine_;
    juce::AudioProcessorValueTreeState& apvts_;

    BrocaDSP::BrocaTelemetry telemetry_;
    std::array<juce::Point<float>, kTrailLen> trail_ = {};
    size_t trailIdx_ = 0;
    float wavePhase_ = 0.0f;
    bool draggingPad_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BrocaVisualizer)
};

} // namespace BrocaUI
