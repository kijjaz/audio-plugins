#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>
#include <algorithm>
#include <vector>
#include "FluxHarpLookAndFeel.h"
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

    void setHoveredParam(const juce::String& paramId)
    {
        if (hoveredParam_ != paramId)
        {
            hoveredParam_ = paramId;
            repaint();
        }
    }

    void advanceVisualPhase(float dtSec)
    {
        fanVisualPhase_ += 6.2831853f * 5.6f * dtSec;
        if (fanVisualPhase_ > 6.2831853f)
            fanVisualPhase_ -= 6.2831853f;

        bowlVisualPhase_ += 6.2831853f * 1.35f * dtSec;
        if (bowlVisualPhase_ > 6.2831853f)
            bowlVisualPhase_ -= 6.2831853f;
    }

    bool isHoveringPedalButton(juce::Point<float> pos) const
    {
        return pedalBtnBounds_.contains(pos);
    }

    bool isHoveringKeyboard(juce::Point<float> pos) const
    {
        return keyboardBounds_.contains(pos);
    }

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();

        auto leftArea   = b.removeFromLeft(b.getWidth() * 0.295f).reduced(3.0f, 2.0f);
        auto centerArea = b.removeFromLeft(b.getWidth() * 0.555f).reduced(3.0f, 2.0f);
        auto rightArea  = b.reduced(3.0f, 2.0f);

        drawPhysicalAnatomyAndScopePanel(g, leftArea);
        drawHarmonicsAndInharmonicsPanel(g, centerArea);
        drawKeybedAndUnevennessPanel(g, rightArea);
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        bool overKb  = keyboardBounds_.contains(e.position);
        bool overPed = pedalBtnBounds_.contains(e.position);
        if (overKb != hoveringKeyboard_ || overPed != hoveringPedalBtn_)
        {
            hoveringKeyboard_ = overKb;
            hoveringPedalBtn_ = overPed;
            repaint();
        }
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        if (hoveringKeyboard_ || hoveringPedalBtn_)
        {
            hoveringKeyboard_ = false;
            hoveringPedalBtn_ = false;
            repaint();
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (pedalBtnBounds_.contains(e.position))
        {
            bool newState = !engine_.isSustainPedalDown();
            engine_.setSustainPedal(newState);
            repaint();
            return;
        }
        triggerKeyAtPosition(e.position, true, e.mods.isShiftDown());
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!pedalBtnBounds_.contains(e.position))
            triggerKeyAtPosition(e.position, false, e.mods.isShiftDown());
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (heldMouseNote_ >= 0 && !e.mods.isShiftDown())
        {
            engine_.noteOff(heldMouseNote_);
            heldMouseNote_ = -1;
            repaint();
        }
    }

private:
    static void drawHardwareWindowBezel(juce::Graphics& g, juce::Rectangle<float> area, juce::Colour borderCol)
    {
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(area.translated(0.0f, 2.0f), 6.5f);

        g.setColour(Palette::kSmokedGlass);
        g.fillRoundedRectangle(area, 6.5f);

        g.setColour(borderCol);
        g.drawRoundedRectangle(area, 6.5f, 1.35f);

        g.setColour(juce::Colour(0x28F5BE62));
        g.drawRoundedRectangle(area.reduced(1.3f), 5.5f, 0.8f);
    }

    void triggerKeyAtPosition(juce::Point<float> pos, bool isNewClick, bool holdSustain)
    {
        if (!keyboardBounds_.contains(pos))
            return;

        float relX = (pos.x - keyboardBounds_.getX()) / std::max(1.0f, keyboardBounds_.getWidth());
        float relY = (pos.y - keyboardBounds_.getY()) / std::max(1.0f, keyboardBounds_.getHeight());

        int midiNote = 21 + static_cast<int>(relX * 88.0f);
        midiNote = std::max(21, std::min(108, midiNote));

        // Top of key = whisper-soft pp (absorbs energy on moving reed!), Bottom of key = hard ff bark!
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

    static juce::String getModelShortName(FluxHarpDSP::TransducerModel m)
    {
        switch (m)
        {
            case FluxHarpDSP::TransducerModel::IronFork:        return "STAGE 73 TINE";
            case FluxHarpDSP::TransducerModel::BellDyno:        return "DYNO BELL TINE";
            case FluxHarpDSP::TransducerModel::AmberReed:       return "200A SOLDER REED";
            case FluxHarpDSP::TransducerModel::VelvetReed:      return "140B TUBE REED";
            case FluxHarpDSP::TransducerModel::DualFlux:        return "DUAL FLUX BILLET";
            case FluxHarpDSP::TransducerModel::StickyPad:       return "PIANET STICKY PAD";
            case FluxHarpDSP::TransducerModel::ClavTine:        return "CLAV-TINE BAR";
            case FluxHarpDSP::TransducerModel::GlassCeleste:    return "MUSTEL CELESTA";
            case FluxHarpDSP::TransducerModel::ElectricGrand:   return "CP-80 WIRE GRAND";
            case FluxHarpDSP::TransducerModel::CrystalFmFlux:   return "CRYSTAL FM TINE";
            case FluxHarpDSP::TransducerModel::KalimbaTine:     return "KALIMBA GOURD";
            case FluxHarpDSP::TransducerModel::MagneticBow:     return "E-FLUX MAG BOW";
            case FluxHarpDSP::TransducerModel::VibraphoneBar:   return "VIBRAPHONE TUBE";
            case FluxHarpDSP::TransducerModel::RosewoodMarimba: return "ROSEWOOD MARIMBA";
            case FluxHarpDSP::TransducerModel::ClavinetString:  return "CLAVINET D6 STR";
            case FluxHarpDSP::TransducerModel::GlassHarmonica:  return "GLASS HARMONICA";
        }
        return "STAGE 73 TINE";
    }

    // =========================================================================
    // PANEL 1: MODEL-ACCURATE PHYSICAL ANATOMY DIAGRAM + DUAL-TRACE OSCILLOSCOPE
    // =========================================================================
    void drawPhysicalAnatomyAndScopePanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        drawHardwareWindowBezel(g, area, Palette::kBezelBrass);

        const auto& vp = engine_.getVoiceParameters();
        const auto resolvedPickup = FluxHarpDSP::CantileverVoice::resolvePickupModel(vp.model, vp.pickupModel);
        const bool isDualHybrid = (vp.model == FluxHarpDSP::TransducerModel::DualFlux
                                && vp.pickupModel == FluxHarpDSP::PickupModel::AutoMatched);
        const bool isAcousticAuto = (vp.pickupModel == FluxHarpDSP::PickupModel::AutoMatched)
            && (vp.model == FluxHarpDSP::TransducerModel::VibraphoneBar
             || vp.model == FluxHarpDSP::TransducerModel::RosewoodMarimba
             || vp.model == FluxHarpDSP::TransducerModel::GlassCeleste
             || vp.model == FluxHarpDSP::TransducerModel::GlassHarmonica);

        float dispY     = engine_.getLastDisplacementY();
        float bloom     = engine_.getLastBloom();
        float lastVel   = engine_.getLastVelocity();
        int   lastNote  = engine_.getLastMidiNote();
        float hammerPos = engine_.getLastHammerPos();
        bool  hammerHit = engine_.getLastHammerContact();
        float micLvl    = engine_.getMicLevel();
        bool  micStereo = engine_.isMicStereo();
        bool  pedalDown = engine_.isSustainPedalDown();

        juce::String pickStr = "ALNICO";
        if (isDualHybrid)        pickStr = "COIL+COMB";
        else if (isAcousticAuto) pickStr = "ACOUSTIC";
        else if (vp.model == FluxHarpDSP::TransducerModel::ClavinetString && vp.pickupModel == FluxHarpDSP::PickupModel::AutoMatched)
            pickStr = (vp.pickupSymmetry < 0.18f) ? "C-D PHASE" : ((vp.pickupSymmetry < 0.55f) ? "BRIDGE D" : "C+D COILS");
        else
        {
            switch (resolvedPickup)
            {
                case FluxHarpDSP::PickupModel::AlnicoCoil:      pickStr = "ALNICO"; break;
                case FluxHarpDSP::PickupModel::DynoFetSplit:    pickStr = "DYNO FET"; break;
                case FluxHarpDSP::PickupModel::ElectroComb150V: pickStr = "150V SLOT"; break;
                case FluxHarpDSP::PickupModel::TubeTriodeComb:  pickStr = "140B TUBE"; break;
                case FluxHarpDSP::PickupModel::OpticalShutter:  pickStr = "OPTICAL"; break;
                case FluxHarpDSP::PickupModel::PiezoBridge:     pickStr = "PIEZO"; break;
                default: break;
            }
        }

        auto header = area.reduced(8.0f, 4.0f).removeFromTop(15.0f);
        g.setColour(Palette::kBellBrassHi);
        g.setFont(makeFont(10.2f, juce::Font::bold));
        g.drawText(getModelShortName(vp.model) + " [" + pickStr + "]  K" + juce::String(lastNote)
                   + " V" + juce::String(static_cast<int>(lastVel * 127.0f)),
                   header, juce::Justification::centredLeft);

        auto inner = area.reduced(7.0f, 20.0f);
        auto diagramArea = inner.removeFromLeft(inner.getWidth() * 0.57f);
        auto scopeArea   = inner.reduced(4.0f, 1.0f);

        g.setColour(juce::Colour(0xFF14110E));
        g.fillRoundedRectangle(diagramArea, 4.0f);
        g.setColour(juce::Colour(0xFF33271D));
        g.drawRoundedRectangle(diagramArea, 4.0f, 0.9f);

        // Hover-state flags for interactive anatomy highlighting!
        const bool hiGap    = (hoveredParam_ == "pickupDistance");
        const bool hiSym    = (hoveredParam_ == "pickupSymmetry");
        const bool hiStrike = (hoveredParam_ == "strikePosition" || hoveredParam_ == "hammerHardness" || hoveredParam_ == "keyWoodLevel");
        const bool hiDamper = (hoveredParam_ == "damperNoise" || hoveredParam_ == "releaseTime" || hoveredParam_ == "pedalNoise");
        const bool hiMic    = (hoveredParam_ == "micLevel" || hoveredParam_ == "micMovements" || hoveredParam_ == "micAir" || hoveredParam_ == "micTone");

        // Optional Overhead Studio Mic Capsule Indicator
        if (micLvl > 0.01f || hiMic)
        {
            float alpha = hiMic ? 1.0f : (0.38f + 0.62f * micLvl);
            g.setColour(Palette::kVerdigrisHi.withAlpha(alpha));
            g.fillRoundedRectangle(diagramArea.getX() + 6.0f, diagramArea.getY() + 4.0f, 12.0f, 6.0f, 2.0f);
            g.setFont(makeFont(8.4f, juce::Font::bold));
            g.drawText(micStereo ? "AB STEREO MIC" : "MONO CARDIOID",
                       diagramArea.getX() + 21.0f, diagramArea.getY() + 2.0f, diagramArea.getWidth() - 25.0f, 10.0f,
                       juce::Justification::centredLeft);
        }

        const float cy = diagramArea.getCentreY() + 3.0f;
        const float lx = diagramArea.getX() + 8.0f;
        const float rx = diagramArea.getRight() - 8.0f;
        const float defl = std::max(-16.0f, std::min(16.0f, dispY * 14.0f));
        juce::String anatomyCallout;

        // ---------------------------------------------------------------------
        // CASE 1: CLAVINET D6 DUAL-PICKUP STRING & CP-80 ELECTRIC GRAND WIRE
        // ---------------------------------------------------------------------
        if (vp.model == FluxHarpDSP::TransducerModel::ClavinetString
         || vp.model == FluxHarpDSP::TransducerModel::ElectricGrand)
        {
            const bool isClav = (vp.model == FluxHarpDSP::TransducerModel::ClavinetString);
            float pinX = lx + 4.0f;
            float brgX = rx - 6.0f;
            float strLen = brgX - pinX;

            // Left Yarn Damper Wrap (Clavinet signature "chk" mute!)
            g.setColour(hiDamper ? Palette::kBellBrassHi : juce::Colour(0xFFA44A3F));
            g.fillRoundedRectangle(pinX, cy - 5.0f, 15.0f, 10.0f, 2.0f);

            // Right Bridge Block
            g.setColour(juce::Colour(0xFF5D4632));
            g.fillRect(brgX - 4.0f, cy - 12.0f, 6.0f, 24.0f);

            if (isClav)
            {
                // Hohner D6 Neck Pickup C (x ~ 0.35) & Bridge Pickup D (x ~ 0.78)
                float cX = pinX + strLen * 0.42f;
                float dX = pinX + strLen * 0.78f;
                float neckWeight = (vp.pickupSymmetry - 0.34f) * 1.50f;

                // Neck Coil C (above string)
                juce::Colour cCol = (std::abs(neckWeight) < 0.12f)
                    ? juce::Colour(0xFF4A3E35)
                    : (neckWeight < 0.0f ? Palette::kOxideRustHi : Palette::kBellBrassHi);
                if (hiSym) cCol = cCol.brighter(0.3f);
                g.setColour(cCol);
                g.fillRoundedRectangle(cX - 7.0f, cy - 22.0f, 14.0f, 11.0f, 2.0f);
                g.setFont(makeFont(8.2f, juce::Font::bold));
                g.setColour(Palette::kIvory);
                g.drawText(neckWeight < -0.10f ? "C-" : "C+", static_cast<int>(cX - 9.0f), static_cast<int>(cy - 32.0f), 18, 10, juce::Justification::centred);

                // Bridge Coil D (below string)
                g.setColour(hiSym || hiGap ? Palette::kBellBrassHi : Palette::kBellBrass);
                float gapPx = 8.0f + vp.pickupDistance * 7.0f;
                g.fillRoundedRectangle(dX - 7.0f, cy + gapPx, 14.0f, 11.0f, 2.0f);
                g.setColour(Palette::kIvory);
                g.drawText("D+", static_cast<int>(dX - 9.0f), static_cast<int>(cy + gapPx + 10.0f), 18, 10, juce::Justification::centred);
            }
            else
            {
                // CP-80 Under-Saddle Ceramic Piezo Bridge Wafer
                g.setColour(hiSym || hiGap ? Palette::kOxideRustHi : Palette::kOxideRust);
                g.fillRect(brgX - 6.0f, cy - 8.0f, 4.0f, 16.0f);
            }

            // Vibrating Tensioned Steel String
            juce::Path strPath;
            strPath.startNewSubPath(pinX + 12.0f, cy);
            strPath.quadraticTo((pinX + brgX) * 0.52f, cy + defl, brgX - 4.0f, cy);
            g.setColour(Palette::kBellBrassHi);
            g.strokePath(strPath, juce::PathStrokeType(1.9f));

            // Rubber Tangent / Grand Hammer at Strike Position
            float sx = pinX + 18.0f + vp.strikePosition * (strLen * 0.36f);
            float hOff = hammerHit ? 1.5f : std::min(15.0f, 9.0f - std::max(-0.35f, hammerPos) * 18.0f);
            g.setColour((hammerHit || hiStrike) ? Palette::kOxideRustHi : Palette::kAmberWalnut);
            if (isClav)
                g.fillRect(sx - 2.5f, cy + hOff, 5.0f, 11.0f); // Flat rubber tangent blade
            else
                g.fillRoundedRectangle(sx - 5.0f, cy + hOff, 10.0f, 7.5f, 3.0f);

            if (hiSym && isClav)
                anatomyCallout = (vp.pickupSymmetry < 0.18f) ? "C-D NASAL FUNK" : ((vp.pickupSymmetry < 0.52f) ? "BRIDGE D SOLO" : "C+D FULL COILS");
            else if (hiDamper && isClav)
                anatomyCallout = "YARN DAMPER 'CHK'";
        }
        // ---------------------------------------------------------------------
        // CASE 2: VIBRAPHONE, ROSEWOOD MARIMBA & MUSTEL CELESTA (ARCH BAR + f0 TUBE)
        // ---------------------------------------------------------------------
        else if (vp.model == FluxHarpDSP::TransducerModel::VibraphoneBar
              || vp.model == FluxHarpDSP::TransducerModel::RosewoodMarimba
              || vp.model == FluxHarpDSP::TransducerModel::GlassCeleste)
        {
            const bool isVibe    = (vp.model == FluxHarpDSP::TransducerModel::VibraphoneBar);
            const bool isMarimba = (vp.model == FluxHarpDSP::TransducerModel::RosewoodMarimba);
            float barL = lx + 6.0f;
            float barR = rx - 6.0f;
            float barY = cy - 11.0f;

            // Vertical f0 Quarter-Wave Resonator Tube (or Mustel Wood Box) under Arch Bar
            float tubeCx = (barL + barR) * 0.5f;
            float tubeW  = (vp.model == FluxHarpDSP::TransducerModel::GlassCeleste) ? 42.0f : 22.0f;
            float tubeTop = barY + 9.0f;
            float tubeH   = std::max(18.0f, diagramArea.getBottom() - tubeTop - 6.0f);
            juce::Colour tubeCol = isVibe ? Palette::kCopperTeal : (isMarimba ? Palette::kAmberWalnut : juce::Colour(0xFF6F4E34));
            g.setColour(tubeCol.withAlpha(0.32f));
            g.fillRoundedRectangle(tubeCx - tubeW * 0.5f, tubeTop, tubeW, tubeH, 2.5f);
            g.setColour((hiGap || hiSym) ? Palette::kBellBrassHi : tubeCol.brighter(0.25f));
            g.drawRoundedRectangle(tubeCx - tubeW * 0.5f, tubeTop, tubeW, tubeH, 2.5f, 1.3f);

            // Vibraphone Rotating 5.6 Hz Butterfly Fan Disk inside Tube Mouth!
            if (isVibe)
            {
                float fanDepth = std::max(0.0f, 1.0f - 1.05f * vp.pickupDistance);
                float tilt = (fanDepth > 0.02f) ? (std::cos(fanVisualPhase_) * fanDepth) : 0.06f;
                float diskHalfW = (tubeW * 0.42f);
                float diskHalfH = std::max(1.2f, std::abs(tilt) * 4.5f);
                g.setColour(hiGap ? Palette::kBellBrassHi : Palette::kCopperTealHi);
                g.fillEllipse(tubeCx - diskHalfW, tubeTop + 3.5f - diskHalfH, diskHalfW * 2.0f, diskHalfH * 2.0f);
                if (hiGap)
                    anatomyCallout = (fanDepth < 0.05f) ? "FANS OFF (STILL)" : ("5.6Hz FAN: " + juce::String(static_cast<int>(fanDepth * 100.0f)) + "%");
            }

            // Undercut Arch Bar suspended at nodal points (0.224L and 0.776L)
            juce::Path archBar;
            float bDefl = defl * 0.45f;
            archBar.startNewSubPath(barL, barY + 4.0f - bDefl * 0.4f);
            archBar.lineTo(barR, barY + 4.0f - bDefl * 0.4f);
            archBar.lineTo(barR, barY - 2.0f - bDefl * 0.4f);
            archBar.lineTo(barL, barY - 2.0f - bDefl * 0.4f);
            archBar.closeSubPath();
            juce::Colour barCol = isMarimba ? Palette::kOxideRust : (isVibe ? juce::Colour(0xFFC9D1D5) : Palette::kBellBrassHi);
            g.setColour(barCol);
            g.fillRoundedRectangle(barL, barY - 2.5f + bDefl * 0.35f, barR - barL, 5.5f, 2.0f);

            // Nodal support cords
            float n1 = barL + (barR - barL) * 0.224f;
            float n2 = barL + (barR - barL) * 0.776f;
            g.setColour(Palette::kParchment);
            g.fillEllipse(n1 - 2.0f, barY + 3.0f, 4.0f, 4.0f);
            g.fillEllipse(n2 - 2.0f, barY + 3.0f, 4.0f, 4.0f);

            // Yarn / Cord / Felt Mallet Head striking from above
            float mx = barL + (0.18f + 0.32f * vp.strikePosition) * (barR - barL);
            float my = barY - (hammerHit ? 7.5f : 14.5f);
            g.setColour((hammerHit || hiStrike) ? Palette::kBellBrassHi : Palette::kOxideRustHi);
            g.drawLine(barL + 2.0f, my - 3.0f, mx, my + 2.0f, 1.3f);
            g.fillEllipse(mx - 5.0f, my - 2.0f, 10.0f, 7.5f);
        }
        // ---------------------------------------------------------------------
        // CASE 3: FRANKLIN GLASS HARMONICA (ROTATING RUBBED CRYSTAL BOWLS)
        // ---------------------------------------------------------------------
        else if (vp.model == FluxHarpDSP::TransducerModel::GlassHarmonica)
        {
            float bcx = diagramArea.getCentreX();
            float bcy = cy + 2.0f;

            // Brass Spindle Axle
            g.setColour(Palette::kBezelBrass);
            g.fillRect(lx + 4.0f, bcy - 1.5f, (rx - lx) - 8.0f, 3.0f);

            // Concentric Nested Crystal Bowls pulsing with pure friction swell
            float swellGlow = std::min(1.0f, std::abs(dispY) * 2.2f + (engine_.getLastModeAmp(0) * 1.8f));
            const float radii[3] = { 23.0f, 16.5f, 10.0f };
            for (int i = 0; i < 3; ++i)
            {
                float r = radii[i] + swellGlow * 1.2f * std::sin(bowlVisualPhase_ + static_cast<float>(i));
                g.setColour(Palette::kCopperTealHi.withAlpha(0.14f + 0.18f * swellGlow));
                g.fillEllipse(bcx - r * 0.72f, bcy - r, r * 1.44f, r * 2.0f);
                g.setColour(Palette::kBluedSteelHi.withAlpha(0.55f + 0.40f * swellGlow));
                g.drawEllipse(bcx - r * 0.72f, bcy - r, r * 1.44f, r * 2.0f, 1.35f);
            }

            // Wet-Finger Friction Contact Halo at Top Rim (ZERO hammer!)
            g.setColour(Palette::kBellBrassHi.withAlpha(0.35f + 0.55f * swellGlow));
            g.fillEllipse(bcx - 9.0f, bcy - 27.0f, 18.0f, 9.0f);
            anatomyCallout = "ZERO-IMPACT SWELL";
        }
        // ---------------------------------------------------------------------
        // CASE 4: SOLDERED REEDS (200A/140B/PIANET) & CANTILEVER TINES (RHODES/KALIMBA/BOW)
        // ---------------------------------------------------------------------
        else
        {
            const bool isFlatReed = (vp.model == FluxHarpDSP::TransducerModel::AmberReed
                                  || vp.model == FluxHarpDSP::TransducerModel::VelvetReed
                                  || vp.model == FluxHarpDSP::TransducerModel::StickyPad);
            const bool isKalimba  = (vp.model == FluxHarpDSP::TransducerModel::KalimbaTine);
            const bool isBow      = (vp.model == FluxHarpDSP::TransducerModel::MagneticBow);

            float leftRootX = lx + 2.0f;
            float tineTipX  = rx - 24.0f - vp.pickupDistance * 11.0f;
            float poleFaceX = rx - 16.0f;
            float poleY     = cy - (vp.pickupSymmetry - 0.30f) * 17.0f;

            if (isKalimba)
            {
                // Kalimba Wood Gourd Soundhole & Mbira Buzz Collar
                g.setColour(Palette::kAmberWalnut.withAlpha(0.38f));
                g.fillEllipse(leftRootX + 4.0f, cy + 5.0f, 42.0f, 19.0f);
                g.setColour(Palette::kAmberWalnutHi);
                g.drawEllipse(leftRootX + 4.0f, cy + 5.0f, 42.0f, 19.0f, 1.2f);
                g.setColour(Palette::kBellBrassHi);
                g.fillRect(leftRootX + 14.0f, cy - 3.5f, 3.5f, 7.0f); // Buzz ring!
            }
            else if (isBow)
            {
                float bowX = (leftRootX + tineTipX) * 0.55f;
                g.setColour(Palette::kCopperTealHi.withAlpha(0.28f));
                g.fillEllipse(bowX - 15.0f, cy - 23.0f, 30.0f, 20.0f);
                g.setColour(Palette::kCopperTealHi);
                g.fillRoundedRectangle(bowX - 9.0f, cy - 21.0f, 18.0f, 6.5f, 2.0f);
            }

            // Pickup Sensor Drawing (Slot Comb vs Optical vs Alnico Coil vs Piezo)
            if (resolvedPickup == FluxHarpDSP::PickupModel::ElectroComb150V
             || resolvedPickup == FluxHarpDSP::PickupModel::TubeTriodeComb)
            {
                // Wurlitzer 150V Narrow Comb-Tooth Slot Jaws surrounding Reed Tip!
                float barkGlow = std::min(1.0f, engine_.getLastBarkDrive() * 0.85f);
                juce::Colour slotCol = (hiGap || hiSym) ? Palette::kBellBrassHi
                    : Palette::kAmberWalnutHi.interpolatedWith(Palette::kTubeEmberHi, barkGlow);
                g.setColour(slotCol.withAlpha(0.22f + 0.30f * barkGlow));
                g.fillEllipse(tineTipX - 8.0f, poleY - 14.0f, 26.0f, 28.0f);
                g.setColour(slotCol);
                g.fillRoundedRectangle(tineTipX - 4.0f, poleY - 12.0f, 18.0f, 5.0f, 1.5f);
                g.fillRoundedRectangle(tineTipX - 4.0f, poleY + 7.0f,  18.0f, 5.0f, 1.5f);
            }
            else if (resolvedPickup == FluxHarpDSP::PickupModel::OpticalShutter)
            {
                g.setColour(Palette::kCopperTeal);
                g.fillRoundedRectangle(poleFaceX, poleY - 15.0f, 13.0f, 5.0f, 1.5f);
                g.fillRoundedRectangle(poleFaceX, poleY + 10.0f, 13.0f, 5.0f, 1.5f);
                g.setColour(Palette::kCopperTealHi.withAlpha(0.65f));
                g.fillRect(poleFaceX + 4.5f, poleY - 10.0f, 3.5f, 20.0f);
            }
            else if (resolvedPickup != FluxHarpDSP::PickupModel::PiezoBridge)
            {
                // Alnico V / Dyno Copper-Wound Coil & Pole Tip
                g.setColour((hiGap || hiSym) ? Palette::kBellBrassHi : juce::Colour(0xFF8A8E91));
                g.fillRoundedRectangle(poleFaceX - 2.0f, poleY - 3.5f, 17.0f, 7.0f, 1.5f);
                g.setColour((hiGap || hiSym) ? Palette::kOxideRustHi : Palette::kOxideRust);
                g.fillRoundedRectangle(poleFaceX + 2.0f, poleY - 9.0f, 10.0f, 18.0f, 2.0f);
            }

            // Upper Resonant Tonebar (Rhodes Tines)
            if (!isFlatReed && !isKalimba && vp.model != FluxHarpDSP::TransducerModel::ClavTine)
            {
                g.setColour(vp.model == FluxHarpDSP::TransducerModel::CrystalFmFlux
                            ? Palette::kBluedSteel : juce::Colour(0xFF706559));
                g.fillRoundedRectangle(leftRootX, cy - 17.0f, (tineTipX - leftRootX) * 0.86f, 5.0f, 2.0f);
            }

            // Clamped Cast-Iron Root Block (+ Piezo Wafer)
            g.setColour(juce::Colour(0xFF42362C));
            g.fillRect(leftRootX, cy - 18.0f, 7.5f, 29.0f);
            if (resolvedPickup == FluxHarpDSP::PickupModel::PiezoBridge)
            {
                g.setColour(Palette::kOxideRustHi);
                g.fillRect(leftRootX + 6.5f, cy - 7.0f, 3.5f, 14.0f);
            }

            // Vibrating Cantilever Tine / Flat Reed
            juce::Path tinePath;
            tinePath.startNewSubPath(leftRootX + 7.5f, cy);
            tinePath.quadraticTo((leftRootX + tineTipX) * 0.55f, cy + defl * 0.28f, tineTipX, cy + defl);
            g.setColour(Palette::kBellBrassHi);
            g.strokePath(tinePath, juce::PathStrokeType(2.2f));

            // Wurlitzer Pyramid Lead-Solder Mass at Reed Tip!
            if (isFlatReed)
            {
                juce::Path pyramid;
                pyramid.addTriangle(tineTipX - 9.0f, cy + defl - 1.0f,
                                    tineTipX - 1.0f, cy + defl - 1.0f,
                                    tineTipX - 4.5f, cy + defl - 6.5f);
                g.setColour(Palette::kAmberWalnutHi);
                g.fillPath(pyramid);
            }

            // Wool Damper Felt Pad (lifts up when Sustain Pedal is down!)
            float dampX = leftRootX + (tineTipX - leftRootX) * 0.44f;
            float dampY = pedalDown ? (cy - 12.5f) : (cy - 7.5f);
            g.setColour(hiDamper ? Palette::kBellBrassHi : juce::Colour(0xFF9C4134).withAlpha(0.85f));
            g.fillRoundedRectangle(dampX - 4.5f, dampY, 9.0f, 4.0f, 1.2f);

            // Dynamic Hammer / Sticky-Pad Exciter at Strike Position
            float strikeFrac = (vp.strikePosition < 0.5f)
                ? (0.26f + (vp.strikePosition * 2.0f) * 0.46f)
                : (0.72f - ((vp.strikePosition - 0.5f) * 2.0f) * 0.24f);
            float strikeX = leftRootX + 7.5f + (tineTipX - leftRootX - 7.5f) * strikeFrac;

            if (vp.model == FluxHarpDSP::TransducerModel::StickyPad || isKalimba)
            {
                g.setColour(hiStrike ? Palette::kBellBrassHi : Palette::kOxideRustHi);
                g.fillRoundedRectangle(strikeX - 4.5f, cy - 9.5f + defl * 0.35f, 9.0f, 5.0f, 2.0f);
            }
            else if (!isBow)
            {
                float hOff = hammerHit ? 2.0f : std::max(2.0f, std::min(16.0f, 11.0f - std::max(-0.35f, hammerPos) * 22.0f));
                g.setColour((hammerHit || hiStrike) ? Palette::kBellBrassHi : Palette::kAmberWalnut);
                g.fillRoundedRectangle(strikeX - 4.5f, cy + hOff, 9.0f, 7.0f, 2.0f);
            }
        }

        // Hover Parameter Callout Pill inside Diagram
        if (anatomyCallout.isEmpty())
        {
            if (hiGap)
            {
                float mm = 0.4f + vp.pickupDistance * 2.6f;
                anatomyCallout = "GAP: " + juce::String(mm, 1) + " mm";
            }
            else if (hiSym)
                anatomyCallout = "OFFSET: " + juce::String(static_cast<int>(vp.pickupSymmetry * 100.0f)) + "%";
            else if (hiStrike)
                anatomyCallout = (vp.strikePosition < 0.32f) ? "STRIKE: BRIDGE BITE" : ((vp.strikePosition > 0.68f) ? "STRIKE: HOLLOW NODE" : "STRIKE: CLASSIC");
            else if (hiDamper)
                anatomyCallout = pedalDown ? "DAMPER BAR: LIFTED" : "DAMPER FELT READY";
        }
        if (anatomyCallout.isNotEmpty())
        {
            auto tagRect = diagramArea.reduced(4.0f, 3.0f).removeFromBottom(13.0f);
            g.setColour(juce::Colour(0xD8120E0B));
            g.fillRoundedRectangle(tagRect, 2.5f);
            g.setColour(Palette::kBellBrassHi);
            g.setFont(makeFont(8.4f, juce::Font::bold));
            g.drawText(anatomyCallout, tagRect, juce::Justification::centred);
        }

        // Dual-Trace Oscilloscope (Copper-Teal Displacement + Glowing Brass/Rust Pickup EMF)
        std::array<float, FluxHarpDSP::FluxHarpEngine::kScopeSize> dispBuf{};
        std::array<float, FluxHarpDSP::FluxHarpEngine::kScopeSize> emfBuf{};
        engine_.copyScopeData(dispBuf, emfBuf);

        g.setColour(juce::Colour(0xFF14110E));
        g.fillRoundedRectangle(scopeArea, 4.0f);
        g.setColour(juce::Colour(0xFF33271D));
        g.drawRoundedRectangle(scopeArea, 4.0f, 0.9f);
        g.setColour(juce::Colour(0xFF241C15));
        g.drawHorizontalLine(static_cast<int>(scopeArea.getCentreY()), scopeArea.getX() + 2.0f, scopeArea.getRight() - 2.0f);

        juce::Path dispPath, emfPath;
        float sw = scopeArea.getWidth() - 4.0f;
        float sh = scopeArea.getHeight();
        float scy = scopeArea.getCentreY();

        for (int i = 0; i < FluxHarpDSP::FluxHarpEngine::kScopeSize; ++i)
        {
            float px = scopeArea.getX() + 2.0f + (static_cast<float>(i) / static_cast<float>(FluxHarpDSP::FluxHarpEngine::kScopeSize - 1)) * sw;
            float pyDisp = scy - std::max(-1.0f, std::min(1.0f, dispBuf[static_cast<size_t>(i)] * 0.65f)) * (sh * 0.41f);
            float pyEmf  = scy - std::max(-1.0f, std::min(1.0f, emfBuf[static_cast<size_t>(i)] * 0.85f)) * (sh * 0.41f);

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

        g.setColour(Palette::kCopperTealHi.withAlpha(0.76f));
        g.strokePath(dispPath, juce::PathStrokeType(1.2f));
        g.setColour(Palette::kBellBrassHi);
        g.strokePath(emfPath, juce::PathStrokeType(1.65f));

        // Footer Touch Regime & Active Layer Badges
        auto footer = area.reduced(8.0f, 3.0f).removeFromBottom(14.0f);
        juce::String regimeText = (bloom < 0.42f)
            ? "TOUCH: SOFT pp"
            : ((lastVel > 0.82f && vp.pickupDistance < 0.55f) ? "TOUCH: BARK ff" : "TOUCH: BLOOM mf");

        juce::String pmBadge = (vp.pmMix > 0.01f)
            ? (" | PM " + juce::String(static_cast<int>(std::round(vp.pmMix * 100.0f))) + "%")
            : juce::String();
        g.setColour(bloom < 0.42f ? Palette::kBluedSteelHi
                                  : (lastVel > 0.82f ? Palette::kOxideRustHi : Palette::kVerdigrisHi));
        g.setFont(makeFont(9.4f, juce::Font::bold));
        g.drawText(regimeText + " | BODY " + juce::String(static_cast<int>(bloom * 100.0f)) + "%" + pmBadge,
                   footer, juce::Justification::centredLeft);
    }

    // =========================================================================
    // PANEL 2: INTERACTIVE HARMONICS, OVERTONES, INHARMONICS & PM ANALYZER
    // =========================================================================
    void drawHarmonicsAndInharmonicsPanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        drawHardwareWindowBezel(g, area, Palette::kBezelBrass);

        const auto& vp = engine_.getVoiceParameters();
        int refMidi = std::max(21, std::min(108, engine_.getLastMidiNote()));
        const auto& prof = engine_.getKeybedProfile88().getProfile(refMidi);

        auto header = area.reduced(8.0f, 4.0f).removeFromTop(15.0f);
        g.setColour(Palette::kBellBrassHi);
        g.setFont(makeFont(10.2f, juce::Font::bold));
        g.drawText("HARMONICS | OVERTONES | INHARMONICS", header.removeFromLeft(224.0f), juce::Justification::centredLeft);

        g.setFont(makeFont(8.7f, juce::Font::bold));
        auto drawLegendDot = [&](float width, juce::Colour col, const juce::String& lbl, bool diamond) {
            auto seg = header.removeFromLeft(width);
            float iy = seg.getCentreY();
            float ix = seg.getX() + 5.0f;
            g.setColour(col);
            if (diamond)
            {
                juce::Path d;
                d.startNewSubPath(ix, iy - 3.4f);
                d.lineTo(ix + 3.4f, iy);
                d.lineTo(ix, iy + 3.4f);
                d.lineTo(ix - 3.4f, iy);
                d.closeSubPath();
                g.fillPath(d);
            }
            else
            {
                g.fillEllipse(ix - 2.8f, iy - 2.8f, 5.6f, 5.6f);
            }
            g.drawText(lbl, seg.withTrimmedLeft(11.0f), juce::Justification::centredLeft);
        };

        drawLegendDot(46.0f, Palette::kBellBrassHi,  "1f",      false);
        drawLegendDot(64.0f, Palette::kCopperTealHi, "HARM",    false);
        drawLegendDot(68.0f, Palette::kOxideRustHi,  "INHARM",  true);
        if (vp.pmMix > 0.01f || hoveredParam_ == "pmMix" || hoveredParam_ == "pmRatio" || hoveredParam_ == "pmIndex")
            drawLegendDot(64.0f, Palette::kBluedSteelHi, "PM/DX", false);

        auto plot = area.reduced(10.0f, 21.0f);
        plot.removeFromBottom(12.0f);

        g.setColour(juce::Colour(0xFF14110E));
        g.fillRoundedRectangle(plot, 4.0f);
        g.setColour(juce::Colour(0xFF33271D));
        g.drawRoundedRectangle(plot, 4.0f, 0.9f);

        const float minLog = std::log2(0.88f);
        const float maxLog = std::log2(23.5f);
        auto ratioToX = [&](float r) -> float {
            float cl = std::max(0.88f, std::min(23.5f, r));
            float norm = (std::log2(cl) - minLog) / (maxLog - minLog);
            return plot.getX() + 8.0f + norm * (plot.getWidth() - 16.0f);
        };

        // 1. Integer Harmonic Reference Graticule (1f..16f)
        const int gridHarmonics[9] = { 1, 2, 3, 4, 5, 6, 8, 12, 16 };
        const bool highlightGrid = (hoveredParam_ == "inharmonicity" || hoveredParam_ == "inharmAlgo");
        g.setFont(makeFont(8.8f, juce::Font::bold));
        for (int h : gridHarmonics)
        {
            float gx = ratioToX(static_cast<float>(h));
            g.setColour(highlightGrid ? Palette::kCopperTealHi.withAlpha(0.42f)
                                      : juce::Colour(0xFF2B221A));
            const float dashLens[2] = { 2.5f, 2.5f };
            g.drawDashedLine(juce::Line<float>(gx, plot.getY() + 3.0f, gx, plot.getBottom() - 1.0f),
                             dashLens, 2, highlightGrid ? 1.25f : 0.9f);

            g.setColour((h <= 6 || highlightGrid) ? Palette::kParchment : Palette::kMutedBronze);
            g.drawText(juce::String(h) + "f", static_cast<int>(gx - 11.0f), static_cast<int>(plot.getBottom() + 1.0f),
                       22, 11, juce::Justification::centred);
        }

        // 2. Physical Partial Ratios & Filter Response
        float ratios[FluxHarpDSP::CantileverVoice::kNumModes];
        FluxHarpDSP::CantileverVoice::computePartialRatios(vp.model, vp.inharmonicity, vp.unevenness, prof, ratios, vp.inharmAlgo);

        float barkAmount = (1.0f - vp.pickupDistance) * (1.0f - vp.pickupDistance);
        float ampDrive   = engine_.getPreampDrive();
        float phaserMix  = engine_.getPhaserMix();
        float nodeHollow = std::max(0.0f, (vp.strikePosition - 0.5f) * 2.0f);
        float rootBite   = std::max(0.0f, (0.5f - vp.strikePosition) * 2.0f);
        float evenStrike = std::max(0.12f, 1.0f - 0.80f * nodeHollow + 0.68f * rootBite);
        float oddStrike  = 1.0f + 0.30f * nodeHollow + 0.52f * rootBite;

        float f0Ref = vp.a4TuningHz * std::pow(2.0f, static_cast<float>(refMidi - 69) / 12.0f);
        float cutoffRatio = std::max(2.0f, (6800.0f * std::pow(0.068f, vp.coilInductance) * (0.60f + 0.95f * vp.hammerHardness)) / std::max(80.0f, f0Ref));
        auto evalSpectralFilter = [&](float r) -> float {
            float freq = f0Ref * r;
            float lp = 1.0f / std::sqrt(1.0f + std::pow(r / cutoffRatio, 2.6f));
            float bassTilt = 1.0f + 0.22f * engine_.getBassBoost() * std::exp(-freq / 240.0f);
            float midDist  = std::log2(std::max(40.0f, freq) / 850.0f);
            float midPeak  = 1.0f + 0.24f * engine_.getMidEq() * std::exp(-(midDist * midDist) * 1.4f);
            float hiTilt   = 1.0f + 0.26f * engine_.getBellTreble() * (1.0f - std::exp(-freq / 1800.0f));
            float phaserNotch = 1.0f - 0.22f * phaserMix * (0.5f + 0.5f * std::sin(std::log2(r) * 3.6f));
            return std::max(0.10f, std::min(1.35f, lp * bassTilt * midPeak * hiTilt * phaserNotch));
        };

        const bool highlightFilter = (hoveredParam_ == "coilInductance" || hoveredParam_ == "bassBoost"
                                   || hoveredParam_ == "midEq" || hoveredParam_ == "bellTreble" || hoveredParam_ == "phaserMix");
        juce::Path filterPath;
        for (int pxIdx = 0; pxIdx <= 64; ++pxIdx)
        {
            float t = static_cast<float>(pxIdx) / 64.0f;
            float r = std::pow(2.0f, minLog + t * (maxLog - minLog));
            float x = plot.getX() + 8.0f + t * (plot.getWidth() - 16.0f);
            float gain = evalSpectralFilter(r);
            float y = plot.getBottom() - 4.0f - std::min(1.0f, gain * 0.82f) * (plot.getHeight() - 10.0f);
            if (pxIdx == 0) filterPath.startNewSubPath(x, y);
            else            filterPath.lineTo(x, y);
        }
        g.setColour(highlightFilter ? Palette::kTubeEmberHi.withAlpha(0.95f)
                                    : Palette::kAmberWalnut.withAlpha(0.42f));
        g.strokePath(filterPath, juce::PathStrokeType(highlightFilter ? 2.1f : 1.2f));

        float liveM0 = engine_.getLastModeAmp(0) + engine_.getLastModeAmp(1);
        float liveM2 = engine_.getLastModeAmp(2);
        float liveM3 = engine_.getLastModeAmp(3);
        float liveM4 = engine_.getLastModeAmp(4);
        float liveM5 = engine_.getLastModeAmp(5);
        bool hasLiveNote = (liveM0 + liveM2 + liveM3 > 0.015f);

        struct PartialSpike
        {
            float ratio;
            float height;
            float decayRibbon;
            bool  isInharmonic;
            bool  isFundamental;
            bool  isPmSideband;
            bool  highlighted;
        };

        std::vector<PartialSpike> spikes;
        spikes.reserve(24);

        float physVisScale = 1.0f - 0.55f * vp.pmMix;
        const bool isClavStr = (vp.model == FluxHarpDSP::TransducerModel::ClavinetString);
        const bool isGrand   = (vp.model == FluxHarpDSP::TransducerModel::ElectricGrand || isClavStr);

        // A) 1f Fundamental
        float h1Preview = (0.54f + 0.36f * vp.pickupSymmetry) * (1.0f + 0.10f * nodeHollow - 0.08f * rootBite);
        if (isClavStr && vp.pickupSymmetry < 0.25f)
            h1Preview *= 0.68f;
        float h1 = hasLiveNote ? std::min(1.0f, 0.35f * h1Preview + 0.95f * liveM0) : h1Preview;
        bool hi1 = (hoveredParam_ == "pickupSymmetry" || hoveredParam_ == "tonebarSustain"
                 || hoveredParam_ == "bloomThreshold" || hoveredParam_ == "velToLevel");
        spikes.push_back({ 1.0f, std::min(0.98f, h1 * evalSpectralFilter(1.0f)), 0.18f + 0.82f * vp.tonebarSustain, false, true, false, hi1 });

        // B) Integer Harmonics (2f..5f)
        bool isFmModel = (vp.model == FluxHarpDSP::TransducerModel::CrystalFmFlux);
        bool hiHarm    = (hoveredParam_ == "pickupDistance" || hoveredParam_ == "pickupSymmetry"
                       || hoveredParam_ == "preampDrive"    || hoveredParam_ == "strikePosition" || hoveredParam_ == "velToTone");

        float h2Base = ((0.22f + 0.56f * (1.0f - vp.pickupSymmetry) + 0.25f * barkAmount + 0.16f * ampDrive)
                     * evenStrike + (isGrand ? 0.22f : 0.0f)) * physVisScale;
        if (hasLiveNote) h2Base = std::min(1.0f, 0.40f * h2Base + 1.35f * liveM2);
        bool m2Stretched = (std::abs(ratios[2] - std::round(ratios[2])) > 0.025f);
        spikes.push_back({ ratios[2], std::min(0.95f, h2Base * evalSpectralFilter(ratios[2])),
                           0.14f + 0.55f * vp.tonebarSustain + 0.25f * vp.bellDecay, m2Stretched, false, false, hiHarm });

        float barkH3 = (0.10f + 0.55f * barkAmount + 0.34f * ampDrive + (isFmModel ? 0.32f * vp.chimeLevel : 0.0f)) * oddStrike * physVisScale;
        float barkH4 = (0.06f + 0.38f * barkAmount * (1.0f - vp.pickupSymmetry) + 0.22f * ampDrive + (isFmModel ? 0.28f * vp.chimeLevel : 0.0f)) * evenStrike * physVisScale;
        float barkH5 = (0.04f + 0.30f * barkAmount + 0.20f * ampDrive + (isFmModel ? 0.24f * vp.chimeLevel : 0.0f)) * oddStrike * physVisScale;

        if (std::abs(ratios[3] - 3.0f) > 0.12f && std::abs(ratios[2] - 3.0f) > 0.12f)
            spikes.push_back({ 3.0f, std::min(0.88f, barkH3 * evalSpectralFilter(3.0f)), 0.12f + 0.45f * vp.tonebarSustain, false, false, false, hiHarm });
        if (std::abs(ratios[5] - 4.0f) > 0.14f && std::abs(ratios[3] - 4.0f) > 0.14f)
            spikes.push_back({ 4.0f, std::min(0.82f, barkH4 * evalSpectralFilter(4.0f)), 0.10f + 0.38f * vp.tonebarSustain, false, false, false, hiHarm });
        if (std::abs(ratios[4] - 5.0f) > 0.16f && std::abs(ratios[5] - 5.0f) > 0.16f && std::abs(ratios[3] - 5.0f) > 0.16f)
            spikes.push_back({ 5.0f, std::min(0.76f, barkH5 * evalSpectralFilter(5.0f)), 0.08f + 0.32f * vp.tonebarSustain, false, false, false, hiHarm });

        // C) Upper Physical Resonator Modes M3, M5, M4
        bool hiBell = (hoveredParam_ == "chimeLevel" || hoveredParam_ == "bellDecay" || hoveredParam_ == "inharmAlgo"
                    || hoveredParam_ == "inharmonicity" || hoveredParam_ == "hammerHardness" || hoveredParam_ == "strikePosition"
                    || hoveredParam_ == "velToBell");
        float chimeAmp = (0.14f + 0.86f * vp.chimeLevel) * (0.42f + 0.58f * vp.hammerHardness) * physVisScale;
        const int upperIndices[3]   = { 3, 5, 4 };
        const float upperWeights[3] = { 0.92f * oddStrike, 0.72f * (0.85f + 0.45f * rootBite), 0.58f * (0.80f + 0.55f * rootBite) };
        const float liveUpper[3]    = { liveM3, liveM5, liveM4 };

        for (int idx = 0; idx < 3; ++idx)
        {
            int m = upperIndices[idx];
            float r = ratios[m];
            float nearestInt = std::round(r);
            bool inharm = (std::abs(r - nearestInt) > 0.045f);
            float h = chimeAmp * upperWeights[idx] * evalSpectralFilter(r);
            if (!inharm && idx == 0) h = std::max(h, barkH3 * evalSpectralFilter(r));
            if (hasLiveNote)
                h = std::min(0.96f, 0.35f * h + 2.4f * liveUpper[idx] * (0.3f + 0.9f * vp.chimeLevel));
            spikes.push_back({ r, std::min(0.95f, h), 0.06f + 0.94f * vp.bellDecay, inharm, false, false, hiBell });
        }

        // C2) Dispersive 16-Harmonic Dual-Pickup String Comb Partials (Clavinet D6 & CP-80)
        if (isGrand && physVisScale > 0.08f)
        {
            constexpr float kPi = 3.14159265358979323846f;
            float xs = isClavStr ? (0.045f + 0.15f * vp.strikePosition) : (0.080f + 0.13f * vp.strikePosition);
            float neckPhase = (vp.pickupSymmetry - 0.34f) * 1.50f;
            const float visHarms[7] = { 6.0f, 7.0f, 8.0f, 10.0f, 12.0f, 14.0f, 16.0f };
            float baseB = isClavStr ? 0.00018f : 0.00034f;
            float strB = baseB * (0.25f + 1.50f * vp.inharmonicity);
            for (float hn : visHarms)
            {
                float rStr = hn * std::sqrt(1.0f + strB * (hn * hn - 1.0f));
                float strikeComb = std::abs(std::sin(kPi * hn * xs)) / std::pow(hn, 0.92f - 0.38f * vp.hammerHardness);
                float pickupComb = isClavStr
                    ? std::abs(std::sin(kPi * hn * 0.064f) + neckPhase * std::sin(kPi * hn * 0.305f)) * 1.35f
                    : (0.60f + 0.55f * std::abs(std::sin(kPi * hn * 0.115f)));
                float sh = std::min(0.88f, physVisScale * chimeAmp * 2.1f * strikeComb * pickupComb * evalSpectralFilter(rStr));
                if (sh > 0.04f)
                    spikes.push_back({ rStr, sh, 0.08f + 0.55f * vp.tonebarSustain, (rStr - hn > 0.05f), false, false, (hiBell || hiHarm) });
            }
        }

        // D) Parallel Dual-Branch DX Phase-Modulation Sidebands
        bool hiPm = (hoveredParam_ == "pmMix" || hoveredParam_ == "pmRatio" || hoveredParam_ == "pmIndex");
        float visPmMix = hiPm ? std::max(0.35f, vp.pmMix) : vp.pmMix;
        if (visPmMix > 0.01f)
        {
            float rPm = FluxHarpDSP::CantileverVoice::getPmModulatorRatio(vp.pmRatio)
                      * ((vp.pmRatio >= 1) ? (1.0f + 0.014f * (vp.inharmonicity - 0.5f)) : 1.0f);
            float idxDepth = 0.22f + 0.78f * vp.pmIndex;
            const float sidebandRatios[6] = {
                2.0f, 3.0f, std::abs(1.0f - rPm), 1.0f + rPm, 1.0f + 2.0f * rPm, 1.0f + 3.0f * rPm
            };
            const float sidebandWeights[6] = {
                0.48f, 0.30f * idxDepth, 0.62f, 0.92f, 0.66f * idxDepth, 0.44f * idxDepth * idxDepth
            };
            for (int sb = 0; sb < 6; ++sb)
            {
                float sr = sidebandRatios[sb];
                if (sr < 1.15f || sr > 23.2f)
                    continue;
                float decW = (sb < 2) ? (0.16f + 0.84f * vp.tonebarSustain) : (0.08f + 0.92f * vp.bellDecay);
                float sh = std::min(0.94f, visPmMix * sidebandWeights[sb] * idxDepth * (0.65f + 0.35f * evalSpectralFilter(sr)));
                if (sh > 0.04f)
                    spikes.push_back({ sr, sh, decW, false, false, true, hiPm });
            }
        }

        // 3. Render Partial Decay-Tail Ribbons & Stems (Brass 1f | Copper-Teal Harm | Oxide-Rust Inharm | Blued-Steel PM)
        float baseLineY = plot.getBottom() - 2.0f;
        float maxBarH   = plot.getHeight() - 11.0f;

        for (const auto& sp : spikes)
        {
            float sx = ratioToX(sp.ratio);
            float barH = std::max(3.0f, sp.height * maxBarH);
            float topY = baseLineY - barH;

            juce::Colour col = sp.isFundamental
                ? Palette::kBellBrassHi
                : (sp.isPmSideband
                    ? Palette::kBluedSteelHi
                    : (sp.isInharmonic ? Palette::kOxideRustHi : Palette::kCopperTealHi));

            if (sp.highlighted)
                col = col.brighter(0.28f);

            float tailPx = 4.0f + sp.decayRibbon * 28.0f;
            juce::Path wedge;
            wedge.startNewSubPath(sx + 1.5f, topY + 1.0f);
            wedge.lineTo(std::min(plot.getRight() - 2.0f, sx + tailPx), baseLineY);
            wedge.lineTo(sx + 1.5f, baseLineY);
            wedge.closeSubPath();

            juce::ColourGradient tailGrad(col.withAlpha(sp.highlighted ? 0.50f : 0.30f), sx, topY,
                                          col.withAlpha(0.02f), sx + tailPx, baseLineY, false);
            g.setGradientFill(tailGrad);
            g.fillPath(wedge);

            g.setColour(col);
            float stemW = sp.isFundamental ? 3.4f : (sp.highlighted ? 2.8f : 2.2f);
            g.fillRoundedRectangle(sx - stemW * 0.5f, topY, stemW, barH, 1.0f);

            if (sp.isInharmonic)
            {
                juce::Path diamond;
                float r = sp.highlighted ? 4.3f : 3.4f;
                diamond.startNewSubPath(sx, topY - r);
                diamond.lineTo(sx + r, topY);
                diamond.lineTo(sx, topY + r);
                diamond.lineTo(sx - r, topY);
                diamond.closeSubPath();
                g.fillPath(diamond);
            }
            else
            {
                float r = sp.isFundamental ? 3.6f : (sp.highlighted ? 3.4f : 2.6f);
                g.fillEllipse(sx - r, topY - r, r * 2.0f, r * 2.0f);
            }
        }

        // 4. Bottom Partial Ratio & Bell Decay Readout
        auto footer = area.reduced(9.0f, 2.0f).removeFromBottom(13.0f);
        float bellSec = 0.010f * std::pow(600.0f, vp.bellDecay);
        juce::String bellStr = (bellSec < 1.0f)
            ? (juce::String(static_cast<int>(std::round(bellSec * 1000.0f))) + " ms")
            : (juce::String(bellSec, 2) + " s");

        static const char* kAlgoTags[6] = { "BEAM", "WIRE", "BAR", "GONG", "OCT", "ODD 1:3:5" };
        juce::String algoTag = kAlgoTags[std::max(0, std::min(5, vp.inharmAlgo))];
        juce::String pmTag = (vp.pmMix > 0.01f)
            ? ("  |  PM 1:" + juce::String(FluxHarpDSP::CantileverVoice::getPmModulatorRatio(vp.pmRatio), 1))
            : juce::String();
        juce::String tuneTag = (std::abs(vp.a4TuningHz - 440.0f) >= 0.05f || hoveredParam_ == "a4Tuning")
            ? ("  |  A4=" + juce::String(vp.a4TuningHz, 1) + "Hz")
            : juce::String();

        g.setColour(Palette::kParchment);
        g.setFont(makeFont(9.2f, juce::Font::bold));
        g.drawText(algoTag + " (" + juce::String(ratios[2], 1) + "x, " + juce::String(ratios[3], 2) + "x, "
                   + juce::String(ratios[5], 2) + "x, " + juce::String(ratios[4], 1)
                   + "x)  |  BELL T60: " + bellStr + pmTag + tuneTag,
                   footer, juce::Justification::centredLeft);
    }

    // =========================================================================
    // PANEL 3: 88-REED SEED FINGERPRINT, CLICKABLE SUSTAIN PEDAL & KEYBOARD
    // =========================================================================
    void drawKeybedAndUnevennessPanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        drawHardwareWindowBezel(g, area, Palette::kBezelBrass);

        auto header = area.reduced(8.0f, 4.0f).removeFromTop(16.0f);
        const int  curSeed   = engine_.getReedSeed();
        const int  curStyle  = engine_.getReedVarianceStyle();
        const bool pedalDown = engine_.isSustainPedalDown();

        juce::String styleName = "VINTAGE";
        if (curStyle == 1)      styleName = "BOUTIQUE";
        else if (curStyle == 2) styleName = "TOUR-WORN";
        else if (curStyle == 3) styleName = "PURE";

        // Clickable Hardware Sustain Pedal Latch Button [PEDAL: UP / HOLD]
        pedalBtnBounds_ = header.removeFromRight(92.0f);
        g.setColour(pedalDown ? Palette::kOxideRust : juce::Colour(0xFF261D16));
        g.fillRoundedRectangle(pedalBtnBounds_, 3.5f);
        g.setColour((pedalDown || hoveringPedalBtn_) ? Palette::kBellBrassHi : Palette::kBezelBrass);
        g.drawRoundedRectangle(pedalBtnBounds_, 3.5f, 1.1f);
        g.setColour(pedalDown ? juce::Colour(0xFFFFF4E0) : Palette::kIvory);
        g.setFont(makeFont(8.9f, juce::Font::bold));
        g.drawText(pedalDown ? "PEDAL: HOLD" : "PEDAL: UP", pedalBtnBounds_, juce::Justification::centred);

        g.setColour(Palette::kBellBrassHi);
        g.setFont(makeFont(9.8f, juce::Font::bold));
        g.drawText("SEED #" + juce::String(curSeed).paddedLeft('0', 4) + " [" + styleName + "]",
                   header, juce::Justification::centredLeft);

        auto inner = area.reduced(7.0f, 21.0f);
        auto toleranceArea = inner.removeFromTop(inner.getHeight() * 0.43f);
        keyboardBounds_ = inner.reduced(0.0f, 2.0f);

        g.setColour(juce::Colour(0xFF14110E));
        g.fillRoundedRectangle(toleranceArea, 3.5f);

        const auto& keybed = engine_.getKeybedProfile88();
        float unevenAmt = engine_.getVoiceParameters().unevenness;
        float keyW = toleranceArea.getWidth() / 88.0f;
        float midY = toleranceArea.getCentreY();

        g.setColour(juce::Colour(0xFF2B2118));
        g.drawHorizontalLine(static_cast<int>(midY), toleranceArea.getX(), toleranceArea.getRight());

        juce::Path detunePath;
        for (int k = 0; k < 88; ++k)
        {
            int midi = 21 + k;
            const auto& prof = keybed.getProfile(midi);
            float x = toleranceArea.getX() + static_cast<float>(k) * keyW;

            float reedSkew = ((prof.woodMassRatio - 1.0f) * 6.5f + prof.reedSolderTipSkew * 0.55f) * unevenAmt;
            float barH = std::max(-1.0f, std::min(1.0f, reedSkew)) * (toleranceArea.getHeight() * 0.44f);
            g.setColour(Palette::kAmberWalnutHi.withAlpha(0.78f));
            if (barH >= 0.0f)
                g.fillRect(x + 0.4f, midY - barH, std::max(1.0f, keyW - 0.8f), barH);
            else
                g.fillRect(x + 0.4f, midY, std::max(1.0f, keyW - 0.8f), -barH);

            float barkDev = (prof.pickupGapDelta * 2.6f - (prof.reedBarkVar - 1.0f) * 1.1f) * unevenAmt;
            float gapY = midY - std::max(-1.0f, std::min(1.0f, barkDev)) * (toleranceArea.getHeight() * 0.41f);
            g.setColour(Palette::kCopperTealHi);
            g.fillEllipse(x + keyW * 0.15f, gapY - 1.3f, 2.6f, 2.6f);

            float pitchNorm = std::max(-1.0f, std::min(1.0f, (prof.vintageDetuneCents * 0.14f) * unevenAmt));
            float py = midY - pitchNorm * (toleranceArea.getHeight() * 0.39f);
            if (k == 0)
                detunePath.startNewSubPath(x + keyW * 0.5f, py);
            else
                detunePath.lineTo(x + keyW * 0.5f, py);
        }
        g.setColour(Palette::kOxideRustHi.withAlpha(0.76f));
        g.strokePath(detunePath, juce::PathStrokeType(1.15f));

        // 88-Key Vintage Ivory & Ebony Audition Strip
        float kw = keyboardBounds_.getWidth() / 88.0f;
        for (int k = 0; k < 88; ++k)
        {
            int midi = 21 + k;
            int pc = midi % 12;
            bool isBlack = (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
            float x = keyboardBounds_.getX() + static_cast<float>(k) * kw;
            float act = engine_.getKeyActivity(midi);

            juce::Colour baseCol = isBlack ? juce::Colour(0xFF1F1813) : juce::Colour(0xFFDCCAB0);
            if (act > 0.02f)
                baseCol = baseCol.interpolatedWith(Palette::kOxideRustHi, std::min(1.0f, act * 1.25f));

            g.setColour(baseCol);
            float h = isBlack ? keyboardBounds_.getHeight() * 0.66f : keyboardBounds_.getHeight();
            g.fillRect(x + 0.3f, keyboardBounds_.getY(), std::max(1.0f, kw - 0.6f), h);
        }

        // Hover Velocity-Zone Guide Overlay on Keyboard ("Top = Soft pp Absorb | Bottom = Hard ff Bark")
        if (hoveringKeyboard_)
        {
            auto topHint = keyboardBounds_.removeFromTop(12.0f).reduced(4.0f, 0.0f);
            g.setColour(juce::Colour(0xBF120D0A));
            g.fillRoundedRectangle(topHint, 2.0f);
            g.setColour(Palette::kBellBrassHi);
            g.setFont(makeFont(8.2f, juce::Font::bold));
            g.drawText("TOP: SOFT pp (ABSORBS MOVING REED)   |   BOTTOM: HARD ff (BARK)", topHint, juce::Justification::centred);
        }

        auto footer = area.reduced(8.0f, 2.0f).removeFromBottom(13.0f);
        g.setColour(Palette::kParchment);
        g.setFont(makeFont(8.9f, juce::Font::bold));
        g.drawText("CLICK KEYS TO AUDITION (TOP=pp, BTM=ff)  |  SHIFT OR [PEDAL] = HOLD",
                   footer, juce::Justification::centredLeft);
    }

    FluxHarpDSP::FluxHarpEngine& engine_;
    juce::Rectangle<float> keyboardBounds_;
    juce::Rectangle<float> pedalBtnBounds_;
    juce::String hoveredParam_;
    int   heldMouseNote_    = -1;
    bool  hoveringKeyboard_ = false;
    bool  hoveringPedalBtn_ = false;
    float fanVisualPhase_   = 0.0f;
    float bowlVisualPhase_  = 0.0f;
};

} // namespace FluxHarpUI
