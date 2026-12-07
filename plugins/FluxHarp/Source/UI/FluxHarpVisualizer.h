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

        auto leftArea = b.removeFromLeft(b.getWidth() * 0.48f).reduced(4.0f, 2.0f);
        auto rightArea = b.reduced(4.0f, 2.0f);

        drawFluxAndCantileverPanel(g, leftArea);
        drawKeybedAndUnevennessPanel(g, rightArea);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        triggerKeyAtPosition(e.position, true, e.mods.isShiftDown());
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        triggerKeyAtPosition(e.position, false, e.mods.isShiftDown());
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        // Hold Shift while clicking to leave note ringing so you can re-strike a moving reed with the mouse!
        if (heldMouseNote_ >= 0 && !e.mods.isShiftDown())
        {
            engine_.noteOff(heldMouseNote_);
            heldMouseNote_ = -1;
            repaint();
        }
    }

private:
    void triggerKeyAtPosition(juce::Point<float> pos, bool isNewClick, bool holdSustain)
    {
        if (!keyboardBounds_.contains(pos))
            return;

        float relX = (pos.x - keyboardBounds_.getX()) / std::max(1.0f, keyboardBounds_.getWidth());
        float relY = (pos.y - keyboardBounds_.getY()) / std::max(1.0f, keyboardBounds_.getHeight());

        int midiNote = 21 + static_cast<int>(relX * 88.0f);
        midiNote = std::max(21, std::min(108, midiNote));

        float vel = std::max(0.08f, std::min(0.99f, 0.08f + 0.91f * relY));

        if (isNewClick || midiNote != heldMouseNote_)
        {
            if (heldMouseNote_ >= 0 && midiNote != heldMouseNote_ && !holdSustain)
                engine_.noteOff(heldMouseNote_);
            heldMouseNote_ = midiNote;
            engine_.noteOn(midiNote, vel);
            repaint();
        }
    }

    void drawFluxAndCantileverPanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xFF100E0C));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(juce::Colour(0xFF473B2B));
        g.drawRoundedRectangle(area, 6.0f, 1.2f);

        const auto& vp = engine_.getVoiceParameters();
        const auto resolvedPickup = FluxHarpDSP::CantileverVoice::resolvePickupModel(vp.model, vp.pickupModel);
        const bool isDualHybrid = (vp.model == FluxHarpDSP::TransducerModel::DualFlux
                                && vp.pickupModel == FluxHarpDSP::PickupModel::AutoMatched);

        float dispY = engine_.getLastDisplacementY();
        float bloom = engine_.getLastBloom();
        float lastVel = engine_.getLastVelocity();
        int lastNote = engine_.getLastMidiNote();
        float hammerPos = engine_.getLastHammerPos();
        bool hammerHit = engine_.getLastHammerContact();
        float micLvl = engine_.getMicLevel();
        bool micStereo = engine_.isMicStereo();

        // Header label showing active Reed + Pickup + Note/Vel
        g.setColour(juce::Colour(0xFFE5A93C));
        g.setFont(juce::Font(11.0f, juce::Font::bold));

        juce::String reedStr = "IRON FORK";
        switch (vp.model)
        {
            case FluxHarpDSP::TransducerModel::IronFork:     reedStr = "IRON FORK"; break;
            case FluxHarpDSP::TransducerModel::BellDyno:     reedStr = "BELL DYNO"; break;
            case FluxHarpDSP::TransducerModel::AmberReed:    reedStr = "AMBER REED"; break;
            case FluxHarpDSP::TransducerModel::VelvetReed:   reedStr = "VELVET REED"; break;
            case FluxHarpDSP::TransducerModel::DualFlux:     reedStr = "DUAL BILLET"; break;
            case FluxHarpDSP::TransducerModel::StickyPad:    reedStr = "STICKY PAD"; break;
            case FluxHarpDSP::TransducerModel::ClavTine:     reedStr = "CLAV-TINE"; break;
            case FluxHarpDSP::TransducerModel::GlassCeleste: reedStr = "GLASS CELESTE"; break;
        }

        juce::String pickStr = "ALNICO COIL";
        if (isDualHybrid) pickStr = "COIL + COMB";
        else
        {
            switch (resolvedPickup)
            {
                case FluxHarpDSP::PickupModel::AlnicoCoil:      pickStr = "ALNICO COIL"; break;
                case FluxHarpDSP::PickupModel::DynoFetSplit:    pickStr = "DYNO FET"; break;
                case FluxHarpDSP::PickupModel::ElectroComb150V: pickStr = "150V COMB"; break;
                case FluxHarpDSP::PickupModel::TubeTriodeComb:  pickStr = "TUBE COMB"; break;
                case FluxHarpDSP::PickupModel::OpticalShutter:  pickStr = "OPTICAL BEAM"; break;
                case FluxHarpDSP::PickupModel::PiezoBridge:     pickStr = "PIEZO BRIDGE"; break;
                default: break;
            }
        }

        g.drawText(reedStr + " + " + pickStr + "  |  KEY " + juce::String(lastNote)
                   + "  VEL " + juce::String(static_cast<int>(lastVel * 127.0f)),
                   area.reduced(8.0f, 4.0f).removeFromTop(16.0f), juce::Justification::centredLeft);

        auto inner = area.reduced(8.0f, 22.0f);
        auto diagramArea = inner.removeFromLeft(inner.getWidth() * 0.47f);
        auto scopeArea = inner.reduced(6.0f, 0.0f);

        // --- 1. Physical Cross-Section: Reed/Tine + Hammer/StickyPad + Pickup + Acoustic Mic ---
        float cy = diagramArea.getCentreY() + 6.0f;
        float leftRootX = diagramArea.getX() + 8.0f;
        float tineTipX = diagramArea.getRight() - 46.0f - vp.pickupDistance * 16.0f;
        float poleFaceX = diagramArea.getRight() - 34.0f;
        float poleY = cy - (vp.pickupSymmetry - 0.25f) * 22.0f;

        // Draw Acoustic Microphone Badge(s) floating above the harp when Mic Level > 0
        if (micLvl > 0.01f)
        {
            float micY = diagramArea.getY() + 9.0f;
            float alpha = 0.35f + 0.65f * micLvl;
            juce::Colour micCol = juce::Colour(0xFF7AE582).withAlpha(alpha);
            g.setColour(micCol);
            g.setFont(juce::Font(9.5f, juce::Font::bold));

            if (micStereo)
            {
                float m1x = diagramArea.getX() + diagramArea.getWidth() * 0.30f;
                float m2x = diagramArea.getX() + diagramArea.getWidth() * 0.64f;
                g.fillRoundedRectangle(m1x - 5.0f, micY - 3.0f, 10.0f, 6.0f, 2.5f);
                g.fillRoundedRectangle(m2x - 5.0f, micY - 3.0f, 10.0f, 6.0f, 2.5f);
                juce::Path wave;
                wave.addCentredArc(m1x, micY + 4.0f, 7.5f, 5.0f, 0.0f, 2.15f, 4.13f, true);
                wave.addCentredArc(m2x, micY + 4.0f, 7.5f, 5.0f, 0.0f, 2.15f, 4.13f, true);
                g.strokePath(wave, juce::PathStrokeType(1.2f));
                g.drawText("STEREO MICS", m1x - 16.0f, micY + 8.0f, 96.0f, 11.0f, juce::Justification::centredLeft);
            }
            else
            {
                float mcx = diagramArea.getX() + diagramArea.getWidth() * 0.46f;
                g.fillRoundedRectangle(mcx - 6.0f, micY - 3.0f, 12.0f, 6.0f, 2.5f);
                juce::Path wave;
                wave.addCentredArc(mcx, micY + 4.0f, 8.5f, 5.5f, 0.0f, 2.15f, 4.13f, true);
                g.strokePath(wave, juce::PathStrokeType(1.3f));
                g.drawText("MONO MIC", mcx - 26.0f, micY + 8.0f, 64.0f, 11.0f, juce::Justification::centred);
            }
        }

        // Draw Pickup Sensor Geometry based on resolvedPickup
        juce::Colour glowCol = (resolvedPickup == FluxHarpDSP::PickupModel::OpticalShutter)
            ? juce::Colour(0xFF5BC0BE)
            : ((resolvedPickup == FluxHarpDSP::PickupModel::PiezoBridge)
                ? juce::Colour(0xFFE76F51)
                : juce::Colour(0xFFE5A93C));

        for (int r = 4; r >= 1; --r)
        {
            float rad = static_cast<float>(r) * 10.5f;
            g.setColour(glowCol.withAlpha(0.06f * static_cast<float>(5 - r)));
            float gx = (resolvedPickup == FluxHarpDSP::PickupModel::PiezoBridge) ? (leftRootX + 12.0f) : poleFaceX;
            g.fillEllipse(gx - rad * 0.8f, poleY - rad * 0.65f, rad * 1.6f, rad * 1.3f);
        }

        if (resolvedPickup == FluxHarpDSP::PickupModel::OpticalShutter)
        {
            // Optical LED + Photocell Beam
            g.setColour(juce::Colour(0xFF354F52));
            g.fillRoundedRectangle(poleFaceX + 2.0f, poleY - 22.0f, 18.0f, 8.0f, 2.0f);
            g.fillRoundedRectangle(poleFaceX + 2.0f, poleY + 14.0f, 18.0f, 8.0f, 2.0f);
            g.setColour(juce::Colour(0xFF64DFDF).withAlpha(0.65f));
            g.fillRect(poleFaceX + 8.0f, poleY - 14.0f, 5.0f, 28.0f);
        }
        else if (resolvedPickup == FluxHarpDSP::PickupModel::ElectroComb150V
              || resolvedPickup == FluxHarpDSP::PickupModel::TubeTriodeComb)
        {
            // Electrostatic Comb Slot
            g.setColour(juce::Colour(0xFFD4A373));
            g.fillRoundedRectangle(poleFaceX, poleY - 13.0f, 24.0f, 7.0f, 2.0f);
            g.fillRoundedRectangle(poleFaceX, poleY + 6.0f,  24.0f, 7.0f, 2.0f);
            g.setColour(juce::Colour(0xFF8D5B4C));
            g.fillRect(poleFaceX + 18.0f, poleY - 13.0f, 6.0f, 26.0f);
        }
        else
        {
            // Magnetic Pole Piece + Copper Coil Windings
            g.setColour(juce::Colour(0xFF7B848C));
            g.fillRoundedRectangle(poleFaceX, poleY - 4.5f, 26.0f, 9.0f, 2.0f);
            g.setColour(juce::Colour(0xFFC87533));
            g.fillRoundedRectangle(poleFaceX + 6.0f, poleY - 11.0f, 15.0f, 22.0f, 3.0f);
        }

        // Draw Tonebar / Celeste Resonator Box above the tine
        bool hasTonebar = (vp.model == FluxHarpDSP::TransducerModel::IronFork
                        || vp.model == FluxHarpDSP::TransducerModel::BellDyno
                        || vp.model == FluxHarpDSP::TransducerModel::DualFlux
                        || vp.model == FluxHarpDSP::TransducerModel::GlassCeleste);
        if (hasTonebar)
        {
            g.setColour(vp.model == FluxHarpDSP::TransducerModel::GlassCeleste
                        ? juce::Colour(0xFF4D6A6D) : juce::Colour(0xFF6B655E));
            g.fillRoundedRectangle(leftRootX, cy - 20.0f, (tineTipX - leftRootX) * 0.86f, 6.0f, 2.0f);
        }

        // Draw Root Block (+ Ceramic Piezo Wafer if Piezo Bridge active)
        g.setColour(juce::Colour(0xFF3E3730));
        g.fillRect(leftRootX, cy - 22.0f, 10.0f, 34.0f);
        if (resolvedPickup == FluxHarpDSP::PickupModel::PiezoBridge)
        {
            g.setColour(juce::Colour(0xFFF4A261));
            g.fillRect(leftRootX + 9.0f, cy - 8.0f, 4.0f, 16.0f);
        }

        // Draw vibrating Cantilever Tine / Reed
        float tipDeflectionPx = std::max(-24.0f, std::min(24.0f, dispY * 18.0f));
        juce::Path tinePath;
        tinePath.startNewSubPath(leftRootX + 10.0f, cy);
        tinePath.quadraticTo((leftRootX + tineTipX) * 0.55f, cy + tipDeflectionPx * 0.25f,
                             tineTipX, cy + tipDeflectionPx);
        g.setColour(juce::Colour(0xFFFFDF9E));
        g.strokePath(tinePath, juce::PathStrokeType(2.4f));

        // Draw Hammer Tip (below reed) or Sticky Pad (above reed)
        float strikeX = leftRootX + 10.0f + (tineTipX - leftRootX - 10.0f) * 0.72f;
        if (vp.model == FluxHarpDSP::TransducerModel::StickyPad)
        {
            g.setColour(juce::Colour(0xFFE07A5F));
            g.fillRoundedRectangle(strikeX - 5.0f, cy - 11.0f + tipDeflectionPx * 0.5f, 10.0f, 6.0f, 2.0f);
        }
        else
        {
            float hOffsetPx = (hammerHit ? 2.0f : (14.0f - std::max(-0.35f, hammerPos) * 28.0f));
            hOffsetPx = std::max(2.0f, std::min(20.0f, hOffsetPx));
            g.setColour(hammerHit ? juce::Colour(0xFFFFB703) : juce::Colour(0xFF8D7B68));
            g.fillRoundedRectangle(strikeX - 5.0f, cy + hOffsetPx, 10.0f, 8.0f, 2.5f);
        }

        // --- 2. Dual-Trace Scope (Excursion y(t) & Induced Signal V(t)) ---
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

        g.setColour(juce::Colour(0xFF5BC0BE).withAlpha(0.75f));
        g.strokePath(dispPath, juce::PathStrokeType(1.3f));

        g.setColour(juce::Colour(0xFFF4A261));
        g.strokePath(emfPath, juce::PathStrokeType(1.7f));

        // --- 3. Bottom Regime Meter ---
        auto footer = area.reduced(8.0f, 3.0f).removeFromBottom(14.0f);
        juce::String regimeText = (bloom < 0.42f)
            ? "TOUCH: I. DELICATE FRINGE & WOOD (SOFT)"
            : ((lastVel > 0.82f && vp.pickupDistance < 0.55f)
                ? "TOUCH: III. POLE-OVERRUN BARK (HARD)"
                : "TOUCH: II. FULL TONEBAR BODY BLOOM");

        g.setColour(bloom < 0.42f ? juce::Colour(0xFF8ECAE6)
                                  : (lastVel > 0.82f ? juce::Colour(0xFFF48C06) : juce::Colour(0xFF90BE6D)));
        g.setFont(juce::Font(10.5f, juce::Font::bold));
        g.drawText(regimeText + "  •  BLOOM " + juce::String(static_cast<int>(bloom * 100.0f)) + "%",
                   footer, juce::Justification::centredLeft);
    }

    void drawKeybedAndUnevennessPanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xFF100E0C));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(juce::Colour(0xFF473B2B));
        g.drawRoundedRectangle(area, 6.0f, 1.2f);

        auto header = area.reduced(8.0f, 4.0f).removeFromTop(16.0f);
        const int curSeed = engine_.getReedSeed();
        const int curStyle = engine_.getReedVarianceStyle();
        juce::String styleName = "BALANCED";
        if (curStyle == 1)      styleName = "BOUTIQUE";
        else if (curStyle == 2) styleName = "ROAD-WORN";
        else if (curStyle == 3) styleName = "PURE";

        g.setColour(juce::Colour(0xFFE5A93C));
        g.setFont(juce::Font(10.8f, juce::Font::bold));
        g.drawText("88-REED SEED #" + juce::String(curSeed).paddedLeft('0', 4) + " [" + styleName
                   + "]  •  CLICK KEYS (TOP=SOFT, BOT=BARK, SHIFT=HOLD)",
                   header, juce::Justification::centredLeft);

        auto inner = area.reduced(8.0f, 22.0f);
        auto toleranceArea = inner.removeFromTop(inner.getHeight() * 0.44f);
        keyboardBounds_ = inner.reduced(0.0f, 2.0f);

        const auto& keybed = engine_.getKeybedProfile88();
        float unevenAmt = engine_.getVoiceParameters().unevenness;
        float keyW = toleranceArea.getWidth() / 88.0f;
        float midY = toleranceArea.getCentreY();

        g.setColour(juce::Colour(0xFF28221C));
        g.drawHorizontalLine(static_cast<int>(midY), toleranceArea.getX(), toleranceArea.getRight());

        juce::Path detunePath;
        for (int k = 0; k < 88; ++k)
        {
            int midi = 21 + k;
            const auto& prof = keybed.getProfile(midi);
            float x = toleranceArea.getX() + static_cast<float>(k) * keyW;

            // 1. Gold bar: Seeded Reed Solder-Tip Overtone Skew + Wood Mass deviation
            float reedSkew = ((prof.woodMassRatio - 1.0f) * 6.5f + prof.reedSolderTipSkew * 0.55f) * unevenAmt;
            float barH = std::max(-1.0f, std::min(1.0f, reedSkew)) * (toleranceArea.getHeight() * 0.45f);
            g.setColour(juce::Colour(0xFFE5A93C).withAlpha(0.75f));
            if (barH >= 0.0f)
                g.fillRect(x + 0.5f, midY - barH, std::max(1.0f, keyW - 1.0f), barH);
            else
                g.fillRect(x + 0.5f, midY, std::max(1.0f, keyW - 1.0f), -barH);

            // 2. Cyan dot: Seeded Pickup Gap & Pole Bark Magnetization
            float barkDev = (prof.pickupGapDelta * 2.6f - (prof.reedBarkVar - 1.0f) * 1.1f) * unevenAmt;
            float gapY = midY - std::max(-1.0f, std::min(1.0f, barkDev)) * (toleranceArea.getHeight() * 0.42f);
            g.setColour(juce::Colour(0xFF5BC0BE));
            g.fillEllipse(x + keyW * 0.2f, gapY - 1.5f, 3.0f, 3.0f);

            // 3. Coral trace: Seeded Per-Reed Tuning Drift + Stretched Curve
            float pitchNorm = std::max(-1.0f, std::min(1.0f, (prof.vintageDetuneCents * 0.14f) * unevenAmt));
            float py = midY - pitchNorm * (toleranceArea.getHeight() * 0.40f);
            if (k == 0)
                detunePath.startNewSubPath(x + keyW * 0.5f, py);
            else
                detunePath.lineTo(x + keyW * 0.5f, py);
        }
        g.setColour(juce::Colour(0xFFE76F51).withAlpha(0.70f));
        g.strokePath(detunePath, juce::PathStrokeType(1.1f));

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
