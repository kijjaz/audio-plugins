#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>
#include "../DSP/FluxHarpEngine.h"

namespace FluxHarpUI
{

class FluxHarpVisualizer : public juce::Component
{
public:
    explicit FluxHarpVisualizer(FluxHarpDSP::FluxHarpEngine& engine)
        : engine_(engine)
    {
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();

        // Split into Left (2D Magnetic Flux & Oscilloscope) and Right (88-Key Wood/Unevenness Map & Keyboard)
        auto leftArea = b.removeFromLeft(b.getWidth() * 0.48f).reduced(4.0f, 2.0f);
        auto rightArea = b.reduced(4.0f, 2.0f);

        drawFluxAndCantileverPanel(g, leftArea);
        drawKeybedAndUnevennessPanel(g, rightArea);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        triggerKeyAtPosition(e.position, true);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        triggerKeyAtPosition(e.position, false);
    }

    void mouseUp(const juce::MouseEvent& /*e*/) override
    {
        if (heldMouseNote_ >= 0)
        {
            engine_.noteOff(heldMouseNote_);
            heldMouseNote_ = -1;
            repaint();
        }
    }

private:
    void triggerKeyAtPosition(juce::Point<float> pos, bool isNewClick)
    {
        if (!keyboardBounds_.contains(pos))
            return;

        float relX = (pos.x - keyboardBounds_.getX()) / std::max(1.0f, keyboardBounds_.getWidth());
        float relY = (pos.y - keyboardBounds_.getY()) / std::max(1.0f, keyboardBounds_.getHeight());

        int midiNote = 21 + static_cast<int>(relX * 88.0f);
        midiNote = std::max(21, std::min(108, midiNote));

        // Vertical position on key determines velocity:
        // Top of key (relY ~ 0.05) -> Feather touch (vel ~ 0.14, Thin Fringe)
        // Middle of key (relY ~ 0.55) -> Sweet spot (vel ~ 0.62, Full Body Emergence)
        // Bottom of key (relY ~ 0.95) -> Hard strike (vel ~ 0.96, Magnetic Bark)
        float vel = std::max(0.08f, std::min(0.99f, 0.08f + 0.91f * relY));

        if (isNewClick || midiNote != heldMouseNote_)
        {
            if (heldMouseNote_ >= 0)
                engine_.noteOff(heldMouseNote_);
            heldMouseNote_ = midiNote;
            engine_.noteOn(midiNote, vel);
            repaint();
        }
    }

    void drawFluxAndCantileverPanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        // Background CRT bezel
        g.setColour(juce::Colour(0xFF100E0C));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(juce::Colour(0xFF473B2B));
        g.drawRoundedRectangle(area, 6.0f, 1.2f);

        const auto& vp = engine_.getVoiceParameters();
        float dispY = engine_.getLastDisplacementY();
        float bloom = engine_.getLastBloom();
        float lastVel = engine_.getLastVelocity();
        int lastNote = engine_.getLastMidiNote();

        // Header label
        g.setColour(juce::Colour(0xFFE5A93C));
        g.setFont(juce::Font(11.5f, juce::Font::bold));
        juce::String modelStr = "IRON FORK (2D INDUCTIVE FLUX)";
        if (vp.model == FluxHarpDSP::TransducerModel::BellDyno) modelStr = "BELL DYNO (FET + HIGH CANTILEVER)";
        else if (vp.model == FluxHarpDSP::TransducerModel::AmberReed) modelStr = "AMBER REED (150V ELECTROSTATIC COMB)";
        else if (vp.model == FluxHarpDSP::TransducerModel::VelvetReed) modelStr = "VELVET REED (TUBE COMB SATURATION)";
        else if (vp.model == FluxHarpDSP::TransducerModel::DualFlux) modelStr = "DUAL FLUX (COIL + COMB HYBRID)";

        g.drawText(modelStr + "  |  NOTE " + juce::String(lastNote) + "  VEL " + juce::String(static_cast<int>(lastVel * 127.0f)),
                   area.reduced(8.0f, 4.0f).removeFromTop(16.0f), juce::Justification::centredLeft);

        // Split inner area: Left half = Physical Tine + Pole Piece Diagram, Right half = Dual-Trace Scope
        auto inner = area.reduced(8.0f, 22.0f);
        auto diagramArea = inner.removeFromLeft(inner.getWidth() * 0.46f);
        auto scopeArea = inner.reduced(6.0f, 0.0f);

        // --- 1. Physical Cantilever Tine/Reed & Magnetic Pole Diagram ---
        float cy = diagramArea.getCentreY();
        float leftRootX = diagramArea.getX() + 8.0f;
        float tineTipX = diagramArea.getRight() - 48.0f - vp.pickupDistance * 18.0f;
        float poleFaceX = diagramArea.getRight() - 36.0f;
        float poleY = cy - (vp.pickupSymmetry - 0.25f) * 24.0f;

        // Draw magnetic flux glow concentric rings around pole piece
        for (int r = 4; r >= 1; --r)
        {
            float rad = static_cast<float>(r) * 11.0f;
            g.setColour(juce::Colour(0xFFE5A93C).withAlpha(0.06f * static_cast<float>(5 - r)));
            g.fillEllipse(poleFaceX - rad * 0.8f, poleY - rad * 0.65f, rad * 1.6f, rad * 1.3f);
        }

        // Draw Copper Pickup Coil & Alnico Pole Piece (or Electrostatic Comb)
        g.setColour(juce::Colour(0xFF7B848C));
        g.fillRoundedRectangle(poleFaceX, poleY - 5.0f, 28.0f, 10.0f, 2.0f);
        g.setColour(juce::Colour(0xFFC87533)); // Copper coil windings
        g.fillRoundedRectangle(poleFaceX + 7.0f, poleY - 12.0f, 16.0f, 24.0f, 3.0f);

        // Draw Twisted Steel Tonebar above the tine (for Fork models)
        if (vp.model != FluxHarpDSP::TransducerModel::AmberReed && vp.model != FluxHarpDSP::TransducerModel::VelvetReed)
        {
            g.setColour(juce::Colour(0xFF6B655E));
            g.fillRoundedRectangle(leftRootX, cy - 22.0f, (tineTipX - leftRootX) * 0.88f, 6.0f, 2.0f);
        }

        // Draw root block
        g.setColour(juce::Colour(0xFF3E3730));
        g.fillRect(leftRootX, cy - 24.0f, 10.0f, 36.0f);

        // Draw vibrating Cantilever Tine / Solder-Tipped Reed
        float tipDeflectionPx = std::max(-26.0f, std::min(26.0f, dispY * 18.0f));
        juce::Path tinePath;
        tinePath.startNewSubPath(leftRootX + 10.0f, cy);
        tinePath.quadraticTo((leftRootX + tineTipX) * 0.55f, cy + tipDeflectionPx * 0.25f,
                             tineTipX, cy + tipDeflectionPx);
        g.setColour(juce::Colour(0xFFFFDF9E));
        g.strokePath(tinePath, juce::PathStrokeType(2.4f));

        // --- 2. Dual-Trace Scope (Excursion y(t) & Induced EMF V = -dPhi/dt) ---
        std::array<float, FluxHarpDSP::FluxHarpEngine::kScopeSize> dispBuf{};
        std::array<float, FluxHarpDSP::FluxHarpEngine::kScopeSize> emfBuf{};
        engine_.copyScopeData(dispBuf, emfBuf);

        g.setColour(juce::Colour(0xFF1A1714));
        g.fillRoundedRectangle(scopeArea, 4.0f);

        juce::Path dispPath, emfPath;
        float sw = scopeArea.getWidth();
        float sh = scopeArea.getHeight();
        float scy = scopeArea.getCentreY();

        for (int i = 0; i < FluxHarpDSP::FluxHarpEngine::kScopeSize; ++i)
        {
            float px = scopeArea.getX() + (static_cast<float>(i) / static_cast<float>(FluxHarpDSP::FluxHarpEngine::kScopeSize - 1)) * sw;
            float pyDisp = scy - std::max(-1.0f, std::min(1.0f, dispBuf[static_cast<size_t>(i)] * 0.65f)) * (sh * 0.42f);
            float pyEmf  = scy - std::max(-1.0f, std::min(1.0f, emfBuf[static_cast<size_t>(i)] * 0.85f)) * (sh * 0.42f);

            if (i == 0)
            {
                dispPath.startNewSubPath(px, pyDisp);
                emfPath.startNewSubPath(px, pyEmf);
            }
            else
            {
                dispPath.lineTo(px, pyDisp);
                emfPath.lineTo(px, pyEmf);
            }
        }

        g.setColour(juce::Colour(0xFF5BC0BE).withAlpha(0.75f)); // Cyan: Mechanical Excursion y(t)
        g.strokePath(dispPath, juce::PathStrokeType(1.3f));

        g.setColour(juce::Colour(0xFFF4A261)); // Amber: Induced Pickup EMF V(t) = -dPhi/dt
        g.strokePath(emfPath, juce::PathStrokeType(1.7f));

        // --- 3. Bottom Regime Meter: Thin Fringe -> Sweet-Spot Body Bloom -> Flux Bark ---
        auto footer = area.reduced(8.0f, 3.0f).removeFromBottom(14.0f);
        juce::String regimeText = (bloom < 0.42f)
            ? "TOUCH REGIME: I. THIN FRINGE / WOOD TOUCH (LIGHT VEL)"
            : ((lastVel > 0.82f && vp.pickupDistance < 0.55f)
                ? "TOUCH REGIME: III. POLE-OVERRUN FLUX BARK (HARD VEL)"
                : "TOUCH REGIME: II. FULL TONEBAR & CORE BODY EMERGENCE");

        g.setColour(bloom < 0.42f ? juce::Colour(0xFF8ECAE6)
                                  : (lastVel > 0.82f ? juce::Colour(0xFFF48C06) : juce::Colour(0xFF90BE6D)));
        g.setFont(juce::Font(10.5f, juce::Font::bold));
        g.drawText(regimeText + "  (Bloom: " + juce::String( static_cast<int>(bloom * 100.0f) ) + "%)",
                   footer, juce::Justification::centredLeft);
    }

    void drawKeybedAndUnevennessPanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xFF100E0C));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(juce::Colour(0xFF473B2B));
        g.drawRoundedRectangle(area, 6.0f, 1.2f);

        auto header = area.reduced(8.0f, 4.0f).removeFromTop(16.0f);
        g.setColour(juce::Colour(0xFFE5A93C));
        g.setFont(juce::Font(11.5f, juce::Font::bold));
        g.drawText("88-KEY PINE KEYBED MASS, PICKUP TOLERANCE & VELOCITY BLOOM KEYBOARD (CLICK TOP=THIN, BOTTOM=FULL/BARK)",
                   header, juce::Justification::centredLeft);

        auto inner = area.reduced(8.0f, 22.0f);
        auto toleranceArea = inner.removeFromTop(inner.getHeight() * 0.46f);
        keyboardBounds_ = inner.reduced(0.0f, 2.0f);

        // 1. Draw 88-Key Physical Unevenness Bars (Wood Mass + Pickup Gap + Stretched Tuning)
        const auto& keybed = engine_.getKeybedProfile88();
        float unevenAmt = engine_.getVoiceParameters().unevenness;
        float keyW = toleranceArea.getWidth() / 88.0f;
        float midY = toleranceArea.getCentreY();

        g.setColour(juce::Colour(0xFF28221C));
        g.drawHorizontalLine(static_cast<int>(midY), toleranceArea.getX(), toleranceArea.getRight());

        for (int k = 0; k < 88; ++k)
        {
            int midi = 21 + k;
            const auto& prof = keybed.getProfile(midi);
            float x = toleranceArea.getX() + static_cast<float>(k) * keyW;

            // Wood mass deviation bar (Gold)
            float massDev = (prof.woodMassRatio - 1.0f) * unevenAmt * 12.0f;
            float barH = std::max(-1.0f, std::min(1.0f, massDev)) * (toleranceArea.getHeight() * 0.45f);
            g.setColour(juce::Colour(0xFFE5A93C).withAlpha(0.75f));
            if (barH >= 0.0f)
                g.fillRect(x + 0.5f, midY - barH, std::max(1.0f, keyW - 1.0f), barH);
            else
                g.fillRect(x + 0.5f, midY, std::max(1.0f, keyW - 1.0f), -barH);

            // Pickup gap deviation dot (Cyan)
            float gapY = midY - (prof.pickupGapDelta * unevenAmt * 3.5f) * (toleranceArea.getHeight() * 0.42f);
            g.setColour(juce::Colour(0xFF5BC0BE));
            g.fillEllipse(x + keyW * 0.2f, gapY - 1.5f, 3.0f, 3.0f);
        }

        // 2. Draw Interactive 88-Key Audition Keyboard
        float kw = keyboardBounds_.getWidth() / 88.0f;
        for (int k = 0; k < 88; ++k)
        {
            int midi = 21 + k;
            int pc = midi % 12;
            bool isBlack = (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
            float x = keyboardBounds_.getX() + static_cast<float>(k) * kw;
            float act = engine_.getKeyActivity(midi);

            juce::Colour baseCol = isBlack ? juce::Colour(0xFF221E1A) : juce::Colour(0xFFD8CBB8);
            if (act > 0.02f)
                baseCol = baseCol.interpolatedWith(juce::Colour(0xFFF4A261), std::min(1.0f, act * 1.2f));

            g.setColour(baseCol);
            float h = isBlack ? keyboardBounds_.getHeight() * 0.68f : keyboardBounds_.getHeight();
            g.fillRect(x + 0.4f, keyboardBounds_.getY(), std::max(1.0f, kw - 0.8f), h);
        }
    }

    FluxHarpDSP::FluxHarpEngine& engine_;
    juce::Rectangle<float> keyboardBounds_;
    int heldMouseNote_ = -1;
};

} // namespace FluxHarpUI

