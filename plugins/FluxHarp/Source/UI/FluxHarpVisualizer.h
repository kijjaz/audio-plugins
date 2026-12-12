#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cmath>
#include <algorithm>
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

    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();

        auto leftArea   = b.removeFromLeft(b.getWidth() * 0.285f).reduced(3.0f, 2.0f);
        auto centerArea = b.removeFromLeft(b.getWidth() * 0.565f).reduced(3.0f, 2.0f); // ~40.4% of total
        auto rightArea  = b.reduced(3.0f, 2.0f);                                        // ~31.1% of total

        drawFluxAndCantileverPanel(g, leftArea);
        drawHarmonicsAndInharmonicsPanel(g, centerArea);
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
        // Hold Shift while clicking to leave note ringing so you can re-strike a moving reed or audition E-Bow sustain!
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

    static juce::String getModelShortName(FluxHarpDSP::TransducerModel m)
    {
        switch (m)
        {
            case FluxHarpDSP::TransducerModel::IronFork:        return "IRON FORK";
            case FluxHarpDSP::TransducerModel::BellDyno:        return "BELL DYNO";
            case FluxHarpDSP::TransducerModel::AmberReed:       return "AMBER 200A";
            case FluxHarpDSP::TransducerModel::VelvetReed:      return "VELVET 140B";
            case FluxHarpDSP::TransducerModel::DualFlux:        return "DUAL BILLET";
            case FluxHarpDSP::TransducerModel::StickyPad:       return "STICKY PAD";
            case FluxHarpDSP::TransducerModel::ClavTine:        return "CLAV-TINE";
            case FluxHarpDSP::TransducerModel::GlassCeleste:    return "GLASS CELESTE";
            case FluxHarpDSP::TransducerModel::ElectricGrand:   return "CP WIRE-BAR";
            case FluxHarpDSP::TransducerModel::CrystalFmFlux:   return "CRYSTAL FM";
            case FluxHarpDSP::TransducerModel::KalimbaTine:     return "KALIMBA GOURD";
            case FluxHarpDSP::TransducerModel::MagneticBow:     return "E-FLUX BOW";
            case FluxHarpDSP::TransducerModel::VibraphoneBar:   return "VIBRAPHONE";
            case FluxHarpDSP::TransducerModel::RosewoodMarimba: return "MARIMBA TUBE";
            case FluxHarpDSP::TransducerModel::ClavinetString:  return "CLAV STRING";
            case FluxHarpDSP::TransducerModel::GlassHarmonica:  return "GLASS BOWLS";
        }
        return "IRON FORK";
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

        g.setColour(juce::Colour(0xFFE5A93C));
        g.setFont(juce::Font(10.5f, juce::Font::bold));

        juce::String pickStr = "ALNICO";
        if (isDualHybrid) pickStr = "COIL+COMB";
        else
        {
            switch (resolvedPickup)
            {
                case FluxHarpDSP::PickupModel::AlnicoCoil:      pickStr = "ALNICO"; break;
                case FluxHarpDSP::PickupModel::DynoFetSplit:    pickStr = "DYNO FET"; break;
                case FluxHarpDSP::PickupModel::ElectroComb150V: pickStr = "150V COMB"; break;
                case FluxHarpDSP::PickupModel::TubeTriodeComb:  pickStr = "TUBE COMB"; break;
                case FluxHarpDSP::PickupModel::OpticalShutter:  pickStr = "OPTICAL"; break;
                case FluxHarpDSP::PickupModel::PiezoBridge:     pickStr = "PIEZO"; break;
                default: break;
            }
        }

        g.drawText(getModelShortName(vp.model) + " + " + pickStr + " | K" + juce::String(lastNote)
                   + " V" + juce::String(static_cast<int>(lastVel * 127.0f)),
                   area.reduced(7.0f, 4.0f).removeFromTop(15.0f), juce::Justification::centredLeft);

        auto inner = area.reduced(7.0f, 20.0f);
        auto diagramArea = inner.removeFromLeft(inner.getWidth() * 0.54f);
        auto scopeArea = inner.reduced(4.0f, 0.0f);

        float cy = diagramArea.getCentreY() + 6.0f;
        float leftRootX = diagramArea.getX() + 6.0f;
        float tineTipX = diagramArea.getRight() - 34.0f - vp.pickupDistance * 12.0f;
        float poleFaceX = diagramArea.getRight() - 24.0f;
        float poleY = cy - (vp.pickupSymmetry - 0.25f) * 20.0f;

        // Acoustic Mic indicator above reed
        if (micLvl > 0.01f)
        {
            float micY = diagramArea.getY() + 8.0f;
            float alpha = 0.35f + 0.65f * micLvl;
            g.setColour(juce::Colour(0xFF7AE582).withAlpha(alpha));
            g.setFont(juce::Font(8.8f, juce::Font::bold));
            g.drawText(micStereo ? "MIC: STEREO" : "MIC: MONO",
                       diagramArea.getX(), micY - 2.0f, diagramArea.getWidth(), 11.0f,
                       juce::Justification::centredLeft);
        }

        // E-Flux Magnetic Bow / Glass Harmonica / Kalimba / Marimba / Vibraphone visual cues
        if (vp.model == FluxHarpDSP::TransducerModel::MagneticBow
         || vp.model == FluxHarpDSP::TransducerModel::GlassHarmonica)
        {
            float bowX = (leftRootX + tineTipX) * 0.54f;
            g.setColour(juce::Colour(0xFF64DFDF).withAlpha(0.28f));
            g.fillEllipse(bowX - 16.0f, cy - 24.0f, 32.0f, 24.0f);
            g.setColour(juce::Colour(0xFF48CAE4));
            g.fillRoundedRectangle(bowX - 10.0f, cy - 23.0f, 20.0f, 7.0f, 2.0f);
        }
        else if (vp.model == FluxHarpDSP::TransducerModel::KalimbaTine
              || vp.model == FluxHarpDSP::TransducerModel::RosewoodMarimba
              || vp.model == FluxHarpDSP::TransducerModel::VibraphoneBar)
        {
            // Gourd / Marimba / Vibraphone Resonator Cavity under bar
            juce::Colour cavCol = (vp.model == FluxHarpDSP::TransducerModel::VibraphoneBar)
                ? juce::Colour(0xFF5C7A89)
                : juce::Colour(0xFF6F4518);
            g.setColour(cavCol.withAlpha(0.55f));
            g.fillEllipse(leftRootX - 2.0f, cy + 8.0f, 44.0f, 18.0f);
            g.setColour(cavCol.brighter(0.35f));
            g.drawEllipse(leftRootX - 2.0f, cy + 8.0f, 44.0f, 18.0f, 1.2f);
        }

        // Pickup Sensor Glow
        juce::Colour glowCol = (resolvedPickup == FluxHarpDSP::PickupModel::OpticalShutter)
            ? juce::Colour(0xFF5BC0BE)
            : ((resolvedPickup == FluxHarpDSP::PickupModel::PiezoBridge)
                ? juce::Colour(0xFFE76F51)
                : juce::Colour(0xFFE5A93C));

        for (int r = 3; r >= 1; --r)
        {
            float rad = static_cast<float>(r) * 8.5f;
            g.setColour(glowCol.withAlpha(0.07f * static_cast<float>(4 - r)));
            float gx = (resolvedPickup == FluxHarpDSP::PickupModel::PiezoBridge) ? (leftRootX + 10.0f) : poleFaceX;
            g.fillEllipse(gx - rad * 0.8f, poleY - rad * 0.65f, rad * 1.6f, rad * 1.3f);
        }

        if (resolvedPickup == FluxHarpDSP::PickupModel::OpticalShutter)
        {
            g.setColour(juce::Colour(0xFF354F52));
            g.fillRoundedRectangle(poleFaceX + 1.0f, poleY - 18.0f, 15.0f, 6.0f, 2.0f);
            g.fillRoundedRectangle(poleFaceX + 1.0f, poleY + 12.0f, 15.0f, 6.0f, 2.0f);
            g.setColour(juce::Colour(0xFF64DFDF).withAlpha(0.65f));
            g.fillRect(poleFaceX + 6.0f, poleY - 12.0f, 4.0f, 24.0f);
        }
        else if (resolvedPickup == FluxHarpDSP::PickupModel::ElectroComb150V
              || resolvedPickup == FluxHarpDSP::PickupModel::TubeTriodeComb)
        {
            g.setColour(juce::Colour(0xFFD4A373));
            g.fillRoundedRectangle(poleFaceX, poleY - 11.0f, 18.0f, 6.0f, 2.0f);
            g.fillRoundedRectangle(poleFaceX, poleY + 5.0f,  18.0f, 6.0f, 2.0f);
        }
        else
        {
            g.setColour(juce::Colour(0xFF7B848C));
            g.fillRoundedRectangle(poleFaceX, poleY - 4.0f, 20.0f, 8.0f, 2.0f);
            g.setColour(juce::Colour(0xFFC87533));
            g.fillRoundedRectangle(poleFaceX + 4.0f, poleY - 9.5f, 12.0f, 19.0f, 2.5f);
        }

        // Tonebar / Resonator above tine
        bool hasTonebar = (vp.model == FluxHarpDSP::TransducerModel::IronFork
                        || vp.model == FluxHarpDSP::TransducerModel::BellDyno
                        || vp.model == FluxHarpDSP::TransducerModel::DualFlux
                        || vp.model == FluxHarpDSP::TransducerModel::GlassCeleste
                        || vp.model == FluxHarpDSP::TransducerModel::CrystalFmFlux);
        if (hasTonebar)
        {
            g.setColour(vp.model == FluxHarpDSP::TransducerModel::CrystalFmFlux
                        ? juce::Colour(0xFF7209B7).withAlpha(0.75f)
                        : (vp.model == FluxHarpDSP::TransducerModel::GlassCeleste
                            ? juce::Colour(0xFF4D6A6D) : juce::Colour(0xFF6B655E)));
            g.fillRoundedRectangle(leftRootX, cy - 18.0f, (tineTipX - leftRootX) * 0.85f, 5.0f, 2.0f);
        }

        // Root Block (+ Ceramic Piezo Wafer)
        g.setColour(juce::Colour(0xFF3E3730));
        g.fillRect(leftRootX, cy - 19.0f, 8.0f, 30.0f);
        if (resolvedPickup == FluxHarpDSP::PickupModel::PiezoBridge)
        {
            g.setColour(juce::Colour(0xFFF4A261));
            g.fillRect(leftRootX + 7.0f, cy - 7.0f, 3.5f, 14.0f);
        }

        // Vibrating Cantilever Tine / Reed / CP Wire
        float tipDeflectionPx = std::max(-20.0f, std::min(20.0f, dispY * 16.0f));
        juce::Path tinePath;
        tinePath.startNewSubPath(leftRootX + 8.0f, cy);
        tinePath.quadraticTo((leftRootX + tineTipX) * 0.55f, cy + tipDeflectionPx * 0.28f,
                             tineTipX, cy + tipDeflectionPx);
        g.setColour(vp.model == FluxHarpDSP::TransducerModel::CrystalFmFlux
                    ? juce::Colour(0xFFE0AAFF) : juce::Colour(0xFFFFDF9E));
        g.strokePath(tinePath, juce::PathStrokeType(2.3f));

        // Dynamic Hammer / Pluck Strike Position along the resonator!
        // strikePosition: 0.0 = Near Root (0.28), 0.5 = Classic (0.72), 1.0 = Center Node (0.50)
        float strikeFrac = 0.72f;
        if (vp.strikePosition < 0.5f)
            strikeFrac = 0.26f + (vp.strikePosition * 2.0f) * (0.72f - 0.26f);
        else
            strikeFrac = 0.72f - ((vp.strikePosition - 0.5f) * 2.0f) * (0.72f - 0.48f);

        float strikeX = leftRootX + 8.0f + (tineTipX - leftRootX - 8.0f) * strikeFrac;
        bool highlightStrike = (hoveredParam_ == "strikePosition" || hoveredParam_ == "hammerHardness");

        if (vp.model == FluxHarpDSP::TransducerModel::StickyPad || vp.model == FluxHarpDSP::TransducerModel::KalimbaTine)
        {
            g.setColour(highlightStrike ? juce::Colour(0xFFFFD166) : juce::Colour(0xFFE07A5F));
            g.fillRoundedRectangle(strikeX - 4.5f, cy - 10.0f + tipDeflectionPx * 0.4f, 9.0f, 5.5f, 2.0f);
        }
        else
        {
            float hOffsetPx = (hammerHit ? 2.0f : (12.0f - std::max(-0.35f, hammerPos) * 24.0f));
            hOffsetPx = std::max(2.0f, std::min(18.0f, hOffsetPx));
            g.setColour((hammerHit || highlightStrike) ? juce::Colour(0xFFFFB703) : juce::Colour(0xFF8D7B68));
            g.fillRoundedRectangle(strikeX - 4.5f, cy + hOffsetPx, 9.0f, 7.5f, 2.0f);
        }

        if (highlightStrike)
        {
            g.setColour(juce::Colour(0xFFFFD166).withAlpha(0.75f));
            g.drawVerticalLine(static_cast<int>(strikeX), cy - 16.0f, cy + 20.0f);
        }

        // Dual-Trace Scope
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
        g.strokePath(dispPath, juce::PathStrokeType(1.2f));
        g.setColour(juce::Colour(0xFFF4A261));
        g.strokePath(emfPath, juce::PathStrokeType(1.6f));

        auto footer = area.reduced(7.0f, 3.0f).removeFromBottom(14.0f);
        juce::String regimeText = (bloom < 0.42f)
            ? "I. SOFT FRINGE"
            : ((lastVel > 0.82f && vp.pickupDistance < 0.55f) ? "III. POLE BARK" : "II. FULL BLOOM");

        juce::String pmBadge = (vp.pmMix > 0.01f)
            ? (" | PM " + juce::String(static_cast<int>(std::round(vp.pmMix * 100.0f))) + "%")
            : juce::String();
        g.setColour(bloom < 0.42f ? juce::Colour(0xFF8ECAE6)
                                  : (lastVel > 0.82f ? juce::Colour(0xFFF48C06) : juce::Colour(0xFF90BE6D)));
        g.setFont(juce::Font(9.6f, juce::Font::bold));
        g.drawText(regimeText + " | BLOOM " + juce::String(static_cast<int>(bloom * 100.0f)) + "%" + pmBadge,
                   footer, juce::Justification::centredLeft);
    }

    /**
     * Center Interactive Analyzer: Live + Predictive Harmonics, Overtones, Inharmonics & PM Sidebands!
     * Pure 7-bit ASCII text + native vector badges (zero UTF-8 mojibake!).
     */
    void drawHarmonicsAndInharmonicsPanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xFF100E0C));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(juce::Colour(0xFF54432E));
        g.drawRoundedRectangle(area, 6.0f, 1.25f);

        const auto& vp = engine_.getVoiceParameters();
        int refMidi = std::max(21, std::min(108, engine_.getLastMidiNote()));
        const auto& prof = engine_.getKeybedProfile88().getProfile(refMidi);

        // Header + Vector Color Legend (pure ASCII + vector shapes!)
        auto header = area.reduced(8.0f, 4.0f).removeFromTop(15.0f);
        g.setColour(juce::Colour(0xFFFFD166));
        g.setFont(juce::Font(10.2f, juce::Font::bold));
        g.drawText("HARMONICS | OVERTONES | INHARMONICS", header.removeFromLeft(224.0f), juce::Justification::centredLeft);

        g.setFont(juce::Font(8.8f, juce::Font::bold));
        auto drawLegendDot = [&](float width, juce::Colour col, const juce::String& lbl, bool diamond) {
            auto seg = header.removeFromLeft(width);
            float iy = seg.getCentreY();
            float ix = seg.getX() + 5.0f;
            g.setColour(col);
            if (diamond)
            {
                juce::Path d;
                d.startNewSubPath(ix, iy - 3.3f);
                d.lineTo(ix + 3.3f, iy);
                d.lineTo(ix, iy + 3.3f);
                d.lineTo(ix - 3.3f, iy);
                d.closeSubPath();
                g.fillPath(d);
            }
            else
            {
                g.fillEllipse(ix - 2.8f, iy - 2.8f, 5.6f, 5.6f);
            }
            g.drawText(lbl, seg.withTrimmedLeft(11.0f), juce::Justification::centredLeft);
        };

        drawLegendDot(50.0f, juce::Colour(0xFFFFD166), "1f", false);
        drawLegendDot(66.0f, juce::Colour(0xFF4ECDC4), "HARM", false);
        drawLegendDot(66.0f, juce::Colour(0xFFC77DFF), "INHARM", true);
        if (vp.pmMix > 0.01f || hoveredParam_ == "pmMix" || hoveredParam_ == "pmRatio" || hoveredParam_ == "pmIndex")
            drawLegendDot(64.0f, juce::Colour(0xFF38BDF8), "PM BELL", false);

        auto plot = area.reduced(10.0f, 21.0f);
        plot.removeFromBottom(12.0f); // Leave room for 1f..16f grid labels + footer

        g.setColour(juce::Colour(0xFF171411));
        g.fillRoundedRectangle(plot, 4.0f);

        // Log-frequency ratio mapping: r in [0.88 .. 23.0]
        const float minLog = std::log2(0.88f);
        const float maxLog = std::log2(23.5f);
        auto ratioToX = [&](float r) -> float {
            float cl = std::max(0.88f, std::min(23.5f, r));
            float norm = (std::log2(cl) - minLog) / (maxLog - minLog);
            return plot.getX() + 8.0f + norm * (plot.getWidth() - 16.0f);
        };

        // 1. Draw Integer Harmonic Reference Grid Lines (1f, 2f, 3f, 4f, 5f, 6f, 8f, 12f, 16f)
        const int gridHarmonics[9] = { 1, 2, 3, 4, 5, 6, 8, 12, 16 };
        const bool highlightGrid = (hoveredParam_ == "inharmonicity" || hoveredParam_ == "inharmAlgo");
        g.setFont(juce::Font(8.8f, juce::Font::bold));
        for (int h : gridHarmonics)
        {
            float gx = ratioToX(static_cast<float>(h));
            g.setColour(highlightGrid ? juce::Colour(0xFF4ECDC4).withAlpha(0.36f)
                                      : juce::Colour(0xFF2E2720));
            const float dashLens[2] = { 2.5f, 2.5f };
            g.drawDashedLine(juce::Line<float>(gx, plot.getY() + 3.0f, gx, plot.getBottom() - 1.0f),
                             dashLens, 2, highlightGrid ? 1.2f : 0.9f);

            g.setColour((h <= 6 || highlightGrid) ? juce::Colour(0xFFA99780) : juce::Colour(0xFF756756));
            g.drawText(juce::String(h) + "f", static_cast<int>(gx - 11.0f), static_cast<int>(plot.getBottom() + 1.0f),
                       22, 11, juce::Justification::centred);
        }

        // 2. Compute Exact Physical Partial Ratios & Filter Envelope (including Inharmonic Algorithm 0..5!)
        float ratios[FluxHarpDSP::CantileverVoice::kNumModes];
        FluxHarpDSP::CantileverVoice::computePartialRatios(vp.model, vp.inharmonicity, vp.unevenness, prof, ratios, vp.inharmAlgo);

        float barkAmount = (1.0f - vp.pickupDistance) * (1.0f - vp.pickupDistance);
        float ampDrive   = engine_.getPreampDrive();
        float phaserMix  = engine_.getPhaserMix();
        float nodeHollow = std::max(0.0f, (vp.strikePosition - 0.5f) * 2.0f);
        float rootBite   = std::max(0.0f, (0.5f - vp.strikePosition) * 2.0f);
        float evenStrike = std::max(0.12f, 1.0f - 0.80f * nodeHollow + 0.68f * rootBite);
        float oddStrike  = 1.0f + 0.30f * nodeHollow + 0.52f * rootBite;

        // Combined Warmth (Coil Inductance) + 3-Band EQ spectral gain response across partial ratios
        float f0Ref = 440.0f * std::pow(2.0f, static_cast<float>(refMidi - 69) / 12.0f);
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

        // Draw Spectral Filter Ceiling Curve (Warmth + EQ + Phaser)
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
        g.setColour(highlightFilter ? juce::Colour(0xFFFFB703).withAlpha(0.90f)
                                    : juce::Colour(0xFFC88A36).withAlpha(0.38f));
        g.strokePath(filterPath, juce::PathStrokeType(highlightFilter ? 2.0f : 1.15f));

        // Live modal activity blend (smoothly boosts bars when notes are actively ringing!)
        float liveM0 = engine_.getLastModeAmp(0) + engine_.getLastModeAmp(1);
        float liveM2 = engine_.getLastModeAmp(2);
        float liveM3 = engine_.getLastModeAmp(3);
        float liveM4 = engine_.getLastModeAmp(4);
        float liveM5 = engine_.getLastModeAmp(5);
        bool hasLiveNote = (liveM0 + liveM2 + liveM3 > 0.015f);

        struct PartialSpike
        {
            float ratio;
            float height;      // 0..1
            float decayRibbon; // 0..1 visual T60 tail width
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
            h1Preview *= 0.68f; // Out-of-phase D6 C-D rocker cancels low fundamental!
        float h1 = hasLiveNote ? std::min(1.0f, 0.35f * h1Preview + 0.95f * liveM0) : h1Preview;
        bool hi1 = (hoveredParam_ == "pickupSymmetry" || hoveredParam_ == "tonebarSustain"
                 || hoveredParam_ == "bloomThreshold" || hoveredParam_ == "velToLevel");
        spikes.push_back({ 1.0f, std::min(0.98f, h1 * evalSpectralFilter(1.0f)), 0.18f + 0.82f * vp.tonebarSustain, false, true, false, hi1 });

        // B) Integer Harmonics from Nonlinear Pickup Flux, Symmetry, FM-Flux & Preamp Drive (2f, 3f, 4f, 5f)
        bool isFmModel = (vp.model == FluxHarpDSP::TransducerModel::CrystalFmFlux);
        bool hiHarm    = (hoveredParam_ == "pickupDistance" || hoveredParam_ == "pickupSymmetry"
                       || hoveredParam_ == "preampDrive"    || hoveredParam_ == "strikePosition" || hoveredParam_ == "velToTone");

        float h2Base = ((0.22f + 0.56f * (1.0f - vp.pickupSymmetry) + 0.25f * barkAmount + 0.16f * ampDrive)
                     * evenStrike + (isGrand ? 0.22f : 0.0f)) * physVisScale;
        if (hasLiveNote) h2Base = std::min(1.0f, 0.40f * h2Base + 1.35f * liveM2);
        bool m2Stretched = (std::abs(ratios[2] - std::round(ratios[2])) > 0.025f);
        spikes.push_back({ ratios[2], std::min(0.95f, h2Base * evalSpectralFilter(ratios[2])),
                           0.14f + 0.55f * vp.tonebarSustain + 0.25f * vp.bellDecay, m2Stretched, false, false, hiHarm });

        // Nonlinear flux bark harmonics at exact 3f, 4f, 5f
        float barkH3 = (0.10f + 0.55f * barkAmount + 0.34f * ampDrive + (isFmModel ? 0.32f * vp.chimeLevel : 0.0f)) * oddStrike * physVisScale;
        float barkH4 = (0.06f + 0.38f * barkAmount * (1.0f - vp.pickupSymmetry) + 0.22f * ampDrive + (isFmModel ? 0.28f * vp.chimeLevel : 0.0f)) * evenStrike * physVisScale;
        float barkH5 = (0.04f + 0.30f * barkAmount + 0.20f * ampDrive + (isFmModel ? 0.24f * vp.chimeLevel : 0.0f)) * oddStrike * physVisScale;

        if (std::abs(ratios[3] - 3.0f) > 0.12f && std::abs(ratios[2] - 3.0f) > 0.12f)
            spikes.push_back({ 3.0f, std::min(0.88f, barkH3 * evalSpectralFilter(3.0f)), 0.12f + 0.45f * vp.tonebarSustain, false, false, false, hiHarm });
        if (std::abs(ratios[5] - 4.0f) > 0.14f && std::abs(ratios[3] - 4.0f) > 0.14f)
            spikes.push_back({ 4.0f, std::min(0.82f, barkH4 * evalSpectralFilter(4.0f)), 0.10f + 0.38f * vp.tonebarSustain, false, false, false, hiHarm });
        if (std::abs(ratios[4] - 5.0f) > 0.16f && std::abs(ratios[5] - 5.0f) > 0.16f && std::abs(ratios[3] - 5.0f) > 0.16f)
            spikes.push_back({ 5.0f, std::min(0.76f, barkH5 * evalSpectralFilter(5.0f)), 0.08f + 0.32f * vp.tonebarSustain, false, false, false, hiHarm });

        // C) Upper Physical Resonator Modes M3, M5, M4 (Morph across 6 Inharmonic Algorithms!)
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

        // C2) Dispersive 16-Harmonic Dual-Pickup String Comb Partials (6f..18f on Clavinet D6 & CP-80 Electric Grand!)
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

        // D) Parallel Dual-Branch DX Phase-Modulation (Warm 1:1 Body + C:M Bell Sidebands)
        bool hiPm = (hoveredParam_ == "pmMix" || hoveredParam_ == "pmRatio" || hoveredParam_ == "pmIndex");
        float visPmMix = hiPm ? std::max(0.35f, vp.pmMix) : vp.pmMix;
        if (visPmMix > 0.01f)
        {
            float rPm = FluxHarpDSP::CantileverVoice::getPmModulatorRatio(vp.pmRatio)
                      * ((vp.pmRatio >= 1) ? (1.0f + 0.014f * (vp.inharmonicity - 0.5f)) : 1.0f);
            float idxDepth = 0.22f + 0.78f * vp.pmIndex;
            // Warm 1:1 DX Body Branch 2f & 3f harmonics + Tine Branch C +/- k*M Bessel sidebands!
            const float sidebandRatios[6] = {
                2.0f,
                3.0f,
                std::abs(1.0f - rPm),
                1.0f + rPm,
                1.0f + 2.0f * rPm,
                1.0f + 3.0f * rPm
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

        // 3. Render Partial Decay-Tail Ribbons & Crisp Stems
        float baseLineY = plot.getBottom() - 2.0f;
        float maxBarH   = plot.getHeight() - 11.0f;

        for (const auto& sp : spikes)
        {
            float sx = ratioToX(sp.ratio);
            float barH = std::max(3.0f, sp.height * maxBarH);
            float topY = baseLineY - barH;

            juce::Colour col = sp.isFundamental
                ? juce::Colour(0xFFFFD166)
                : (sp.isPmSideband
                    ? juce::Colour(0xFF38BDF8)
                    : (sp.isInharmonic ? juce::Colour(0xFFC77DFF) : juce::Colour(0xFF4ECDC4)));

            if (sp.highlighted)
                col = col.brighter(0.35f);

            // Translucent Decay-Time (T60) Wedge trailing to the right of each partial!
            float tailPx = 4.0f + sp.decayRibbon * 28.0f;
            juce::Path wedge;
            wedge.startNewSubPath(sx + 1.5f, topY + 1.0f);
            wedge.lineTo(std::min(plot.getRight() - 2.0f, sx + tailPx), baseLineY);
            wedge.lineTo(sx + 1.5f, baseLineY);
            wedge.closeSubPath();

            juce::ColourGradient tailGrad(col.withAlpha(sp.highlighted ? 0.48f : 0.30f), sx, topY,
                                          col.withAlpha(0.02f), sx + tailPx, baseLineY, false);
            g.setGradientFill(tailGrad);
            g.fillPath(wedge);

            // Crisp Partial Stem
            g.setColour(col);
            float stemW = sp.isFundamental ? 3.4f : (sp.highlighted ? 2.8f : 2.2f);
            g.fillRoundedRectangle(sx - stemW * 0.5f, topY, stemW, barH, 1.0f);

            // Peak Cap (Circle for Harmonic, Diamond for Inharmonic Bell!)
            if (sp.isInharmonic)
            {
                juce::Path diamond;
                float r = sp.highlighted ? 4.2f : 3.3f;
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

        // 4. Live Bottom Readout: Partial Ratios & Bell Decay Time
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

        g.setColour(juce::Colour(0xFFD9C5A7));
        g.setFont(juce::Font(9.3f, juce::Font::bold));
        g.drawText(algoTag + " (" + juce::String(ratios[2], 1) + "x, " + juce::String(ratios[3], 2) + "x, "
                   + juce::String(ratios[5], 2) + "x, " + juce::String(ratios[4], 1)
                   + "x)  |  BELL DECAY: " + bellStr + pmTag,
                   footer, juce::Justification::centredLeft);
    }

    void drawKeybedAndUnevennessPanel(juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setColour(juce::Colour(0xFF100E0C));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(juce::Colour(0xFF473B2B));
        g.drawRoundedRectangle(area, 6.0f, 1.2f);

        auto header = area.reduced(8.0f, 4.0f).removeFromTop(15.0f);
        const int curSeed = engine_.getReedSeed();
        const int curStyle = engine_.getReedVarianceStyle();
        juce::String styleName = "BALANCED";
        if (curStyle == 1)      styleName = "BOUTIQUE";
        else if (curStyle == 2) styleName = "ROAD-WORN";
        else if (curStyle == 3) styleName = "PURE";

        g.setColour(juce::Colour(0xFFE5A93C));
        g.setFont(juce::Font(10.2f, juce::Font::bold));
        g.drawText("SEED #" + juce::String(curSeed).paddedLeft('0', 4) + " [" + styleName
                   + "] | CLICK KEYS (SHIFT=HOLD)",
                   header, juce::Justification::centredLeft);

        auto inner = area.reduced(7.0f, 20.0f);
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

            float reedSkew = ((prof.woodMassRatio - 1.0f) * 6.5f + prof.reedSolderTipSkew * 0.55f) * unevenAmt;
            float barH = std::max(-1.0f, std::min(1.0f, reedSkew)) * (toleranceArea.getHeight() * 0.45f);
            g.setColour(juce::Colour(0xFFE5A93C).withAlpha(0.75f));
            if (barH >= 0.0f)
                g.fillRect(x + 0.4f, midY - barH, std::max(1.0f, keyW - 0.8f), barH);
            else
                g.fillRect(x + 0.4f, midY, std::max(1.0f, keyW - 0.8f), -barH);

            float barkDev = (prof.pickupGapDelta * 2.6f - (prof.reedBarkVar - 1.0f) * 1.1f) * unevenAmt;
            float gapY = midY - std::max(-1.0f, std::min(1.0f, barkDev)) * (toleranceArea.getHeight() * 0.42f);
            g.setColour(juce::Colour(0xFF5BC0BE));
            g.fillEllipse(x + keyW * 0.15f, gapY - 1.3f, 2.6f, 2.6f);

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
            g.fillRect(x + 0.3f, keyboardBounds_.getY(), std::max(1.0f, kw - 0.6f), h);
        }
    }

    FluxHarpDSP::FluxHarpEngine& engine_;
    juce::Rectangle<float> keyboardBounds_;
    juce::String hoveredParam_;
    int heldMouseNote_ = -1;
};

} // namespace FluxHarpUI
