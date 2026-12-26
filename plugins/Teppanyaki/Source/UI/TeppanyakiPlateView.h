#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include "BinaryData.h"
#include "../DSP/TeppanyakiParams.h"
#include "TeppanyakiLookAndFeel.h"

namespace TeppanyakiUI
{

/**
 * Teppanyaki v0.0.2 Interactive 2D Suspended Metal Plate Arena:
 * - Renders a recessed cast-iron acoustic baffle shadowbox with 4 3D-shaded helical corner springs.
 * - Maps photorealistic Nano Banana macro sheet-metal textures (Cold-Rolled Steel 140, Crinkled 24k
 *   Gold Foil 240, Bead-Blasted Titanium, Lathed Phosphor Bronze) dynamically onto (Lx : Ly).
 * - Shades 60 FPS 2D Kirchhoff-Love bending waves with 3D directional wave-slope specular highlights
 *   and Von Karman teppan ember glow.
 * - Connects curved braided pickup cables from brass bulkhead terminals to draggable machined
 *   Voice-Coil Driver(s) and L/R Piezo Contact Microphones.
 */
class TeppanyakiPlateView : public juce::Component
{
public:
    std::function<void(const juce::String& title, const juce::String& value, const juce::String& detail)> onHoverInfo;

    explicit TeppanyakiPlateView(juce::AudioProcessorValueTreeState& apvts)
        : apvts_(apvts),
          waveImage_(juce::Image::ARGB, 224, 116, true)
    {
        sheetImgs_[0] = juce::ImageCache::getFromMemory(BinaryData::sheet_steel_140_jpg, BinaryData::sheet_steel_140_jpgSize);
        sheetImgs_[1] = juce::ImageCache::getFromMemory(BinaryData::sheet_gold_240_jpg,  BinaryData::sheet_gold_240_jpgSize);
        sheetImgs_[2] = juce::ImageCache::getFromMemory(BinaryData::sheet_titanium_jpg,  BinaryData::sheet_titanium_jpgSize);
        sheetImgs_[3] = juce::ImageCache::getFromMemory(BinaryData::sheet_bronze_jpg,    BinaryData::sheet_bronze_jpgSize);
    }

    void updateSnapshot(const TeppanyakiDSP::WavefieldSnapshot& snap,
                        int alloyIdx,
                        float sizeScale,
                        bool trueStereo,
                        bool damperBrake)
    {
        snap_        = snap;
        alloyIdx_    = std::max(0, std::min(3, alloyIdx));
        sizeScale_   = sizeScale;
        trueStereo_  = trueStereo;
        damperBrake_ = damperBrake;
        renderWavefieldTexture();
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto full = getLocalBounds().toFloat();

        // 1. Deep Recessed Cast-Iron Acoustic Suspension Chamber
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillRoundedRectangle(full.translated(1.5f, 2.5f), 7.0f);

        juce::ColourGradient wellGrad(juce::Colour(0xff131715), full.getX(), full.getY(),
                                      juce::Colour(0xff0a0d0c), full.getX(), full.getBottom(), false);
        g.setGradientFill(wellGrad);
        g.fillRoundedRectangle(full, 7.0f);

        g.setColour(Palette::kBezelBrass);
        g.drawRoundedRectangle(full.reduced(0.6f), 7.0f, 1.35f);

        const auto cradle = full.reduced(9.0f, 8.0f);

        // Subtle perforated acoustic absorption backing baffle inside the crate
        g.setColour(juce::Colours::white.withAlpha(0.024f));
        for (float by = cradle.getY() + 20.0f; by < cradle.getBottom() - 18.0f; by += 12.0f)
            for (float bx = cradle.getX() + 18.0f; bx < cradle.getRight() - 16.0f; bx += 12.0f)
                g.fillEllipse(bx - 1.0f, by - 1.0f, 2.0f, 2.0f);

        g.setColour(juce::Colour(0xff070908));
        g.drawRoundedRectangle(cradle, 4.5f, 1.8f);

        const auto arenaArea = cradle.reduced(24.0f, 23.0f);
        const auto plateRect = computePlateBounds(arenaArea);

        // 2. 4 3D-Shaded Helical Steel Corner Tension Springs & Clevis Brackets
        drawCornerSpring3D(g, cradle.getTopLeft().translated(4.0f, 14.0f),     plateRect.getTopLeft());
        drawCornerSpring3D(g, cradle.getTopRight().translated(-4.0f, 14.0f),    plateRect.getTopRight());
        drawCornerSpring3D(g, cradle.getBottomLeft().translated(4.0f, -14.0f),  plateRect.getBottomLeft());
        drawCornerSpring3D(g, cradle.getBottomRight().translated(-4.0f, -14.0f), plateRect.getBottomRight());

        // 3. Heavy Cast Shadow Beneath Suspended Metal Sheet
        g.setColour(juce::Colours::black.withAlpha(0.72f));
        g.fillRect(plateRect.translated(3.0f, 5.5f));
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRect(plateRect.expanded(2.0f).translated(1.5f, 2.5f));

        // 4. Photorealistic Nano Banana Macro Sheet-Metal Texture (Strictly Clipped to Plate Sheet!)
        {
            juce::Graphics::ScopedSaveState clipPlate(g);
            g.reduceClipRegion(plateRect.toNearestInt());

            const auto& sheetImg = sheetImgs_[static_cast<size_t>(alloyIdx_)];
            if (sheetImg.isValid())
            {
                g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                g.drawImage(sheetImg, plateRect, juce::RectanglePlacement::fillDestination);

                // Subtle studio edge vignette & heat-temper patina so wave ripples pop with high contrast
                juce::ColourGradient vig(juce::Colours::black.withAlpha(0.04f), plateRect.getCentreX(), plateRect.getCentreY(),
                                         juce::Colours::black.withAlpha(0.38f), plateRect.getX(), plateRect.getY(), true);
                g.setGradientFill(vig);
                g.fillRect(plateRect);
            }
            else
            {
                g.setColour(juce::Colour(0xff333d3c));
                g.fillRect(plateRect);
            }

            // 5. Live 60 FPS Bicubic 3D Specular Wave-Slope & Von Karman Ember Ripple Overlay
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(waveImage_, plateRect, juce::RectanglePlacement::stretchToFit);
        }

        // Subtle nodal reference hairlines
        g.setColour(juce::Colours::white.withAlpha(0.065f));
        for (int gx = 1; gx < 4; ++gx)
        {
            const float px = plateRect.getX() + plateRect.getWidth() * (static_cast<float>(gx) / 4.0f);
            g.drawVerticalLine(static_cast<int>(px), plateRect.getY(), plateRect.getBottom());
        }
        for (int gy = 1; gy < 3; ++gy)
        {
            const float py = plateRect.getY() + plateRect.getHeight() * (static_cast<float>(gy) / 3.0f);
            g.drawHorizontalLine(static_cast<int>(py), plateRect.getX(), plateRect.getRight());
        }

        // Felt Damper Pad Clamp Overlay when [DAMPER BRAKE] is active
        if (damperBrake_)
        {
            const auto padRect = plateRect.reduced(plateRect.getWidth() * 0.12f, plateRect.getHeight() * 0.15f);
            g.setColour(juce::Colour(0xaa1a0907));
            g.fillRoundedRectangle(padRect, 5.0f);
            g.setColour(Palette::kTeppanHot.withAlpha(0.88f));
            g.drawRoundedRectangle(padRect, 5.0f, 1.8f);
            g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
            g.drawText("POROUS FELT DAMPER CLAMPED (0.0 mm)", padRect.toNearestInt(), juce::Justification::centred, false);
        }

        // Hinged sheet bevel & 4 tarnished-brass corner suspension grommets
        g.setColour(Palette::kBezelBrassHi.withAlpha(0.65f));
        g.drawRect(plateRect, 1.3f);
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawRect(plateRect.reduced(1.3f), 0.8f);

        for (auto pt : { plateRect.getTopLeft().translated(4.5f, 4.5f),
                         plateRect.getTopRight().translated(-4.5f, 4.5f),
                         plateRect.getBottomLeft().translated(4.5f, -4.5f),
                         plateRect.getBottomRight().translated(-4.5f, -4.5f) })
        {
            g.setColour(Palette::kBezelBrassHi);
            g.fillEllipse(pt.x - 3.6f, pt.y - 3.6f, 7.2f, 7.2f);
            g.setColour(juce::Colour(0xff111513));
            g.fillEllipse(pt.x - 1.6f, pt.y - 1.6f, 3.2f, 3.2f);
        }

        // 6. Curved Braided Lead Cables + Draggable Machined Driver(s) & Stereo Piezo Pickups (L, R)
        const float drvX = readNormParam("driverX", 0.37f);
        const float drvY = readNormParam("driverY", 0.43f);
        const float pkLX = readNormParam("pickupLX", 0.68f);
        const float pkLY = readNormParam("pickupLY", 0.29f);
        const float pkRX = readNormParam("pickupRX", 0.24f);
        const float pkRY = readNormParam("pickupRY", 0.74f);

        const auto ptDrv1 = plateToScreen(plateRect, drvX, drvY);
        const auto ptPkL  = plateToScreen(plateRect, pkLX, pkLY);
        const auto ptPkR  = plateToScreen(plateRect, pkRX, pkRY);

        // Brass bulkhead cable terminals along cradle walls
        const juce::Point<float> termDrv1(cradle.getX() + 6.0f, cradle.getCentreY() + 18.0f);
        const juce::Point<float> termPkL (cradle.getRight() - 6.0f, cradle.getBottom() - 48.0f);
        const juce::Point<float> termPkR (cradle.getX() + 6.0f, cradle.getY() + 52.0f);

        drawShieldedCable(g, termPkR,  ptPkR,  Palette::kPickupRight.darker(0.45f));
        drawShieldedCable(g, termPkL,  ptPkL,  Palette::kPickupLeft.darker(0.45f));
        drawShieldedCable(g, termDrv1, ptDrv1, Palette::kTeppanEmber.darker(0.35f));

        if (trueStereo_)
        {
            const float dxR = std::max(0.12f, std::min(0.88f, 1.0f - drvX));
            const float dyR = std::max(0.15f, std::min(0.85f, 1.0f - 0.85f * drvY + 0.08f));
            const auto ptDrv2 = plateToScreen(plateRect, dxR, dyR);
            const juce::Point<float> termDrv2(cradle.getRight() - 6.0f, cradle.getY() + 56.0f);
            drawShieldedCable(g, termDrv2, ptDrv2, Palette::kTeppanEmber.darker(0.50f));
            drawDriverHardware(g, ptDrv2, "DRV R", true);
            drawDriverHardware(g, ptDrv1, "DRV L", false);
        }
        else
        {
            drawDriverHardware(g, ptDrv1, "DRIVER", false);
        }

        drawPiezoHardware(g, ptPkL, "L", Palette::kPickupLeft,  dragTarget_ == DragTarget::PickupL);
        drawPiezoHardware(g, ptPkR, "R", Palette::kPickupRight, dragTarget_ == DragTarget::PickupR);

        // 7. Top & Bottom Recessed Smoked-Glass Telemetry Bars Inside Chamber
        const auto& mat = TeppanyakiDSP::getAlloySpecs()[static_cast<size_t>(alloyIdx_)];
        juce::String topSpec = juce::String(mat.shortCode) + "  |  "
                             + juce::String(snap_.physLx, 2) + "m x "
                             + juce::String(snap_.physLy, 2) + "m x "
                             + juce::String(snap_.physThickMm, 2) + "mm  |  L1 FDTD "
                             + juce::String(snap_.gridNx) + "x" + juce::String(snap_.gridNy)
                             + "  (~" + juce::String(snap_.estModes20k) + " Modes)";

        const auto topPill = juce::Rectangle<float>(cradle.getX() + 44.0f, cradle.getY() + 3.0f,
                                                    cradle.getWidth() - 88.0f, 17.0f);
        g.setColour(Palette::kSmokedGlass);
        g.fillRoundedRectangle(topPill, 3.5f);
        g.setColour(Palette::kBezelBrass.withAlpha(0.45f));
        g.drawRoundedRectangle(topPill, 3.5f, 0.9f);

        g.setFont(juce::FontOptions(10.2f, juce::Font::bold));
        g.setColour(Palette::kTextPrimary);
        g.drawText(topSpec, topPill.toNearestInt(), juce::Justification::centred, false);

        g.setFont(juce::FontOptions(9.6f, juce::Font::bold));
        g.setColour(Palette::kTextMuted);
        g.drawText("DRAG [DRIVER] OR [L] / [R] PIEZO PICKUPS ON METAL SHEET   |   DOUBLE-CLICK TO RESET",
                   juce::Rectangle<float>(cradle.getX() + 18.0f, cradle.getBottom() - 16.0f,
                                          cradle.getWidth() - 36.0f, 14.0f).toNearestInt(),
                   juce::Justification::centred, false);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto plateRect = computePlateBounds(getLocalBounds().toFloat().reduced(9.0f, 8.0f).reduced(24.0f, 23.0f));
        const auto pos = e.position;

        const auto ptDrv = plateToScreen(plateRect, readNormParam("driverX", 0.37f), readNormParam("driverY", 0.43f));
        const auto ptPkL = plateToScreen(plateRect, readNormParam("pickupLX", 0.68f), readNormParam("pickupLY", 0.29f));
        const auto ptPkR = plateToScreen(plateRect, readNormParam("pickupRX", 0.24f), readNormParam("pickupRY", 0.74f));

        const float dDrv = pos.getDistanceFrom(ptDrv);
        const float dPkL = pos.getDistanceFrom(ptPkL);
        const float dPkR = pos.getDistanceFrom(ptPkR);

        dragTarget_ = DragTarget::None;
        float best = 22.0f;
        if (dDrv < best) { best = dDrv; dragTarget_ = DragTarget::Driver; }
        if (dPkL < best) { best = dPkL; dragTarget_ = DragTarget::PickupL; }
        if (dPkR < best) { best = dPkR; dragTarget_ = DragTarget::PickupR; }

        if (dragTarget_ != DragTarget::None)
        {
            beginEndGesture(dragTarget_, true);
            mouseDrag(e);
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (dragTarget_ == DragTarget::None)
            return;

        const auto plateRect = computePlateBounds(getLocalBounds().toFloat().reduced(9.0f, 8.0f).reduced(24.0f, 23.0f));
        if (plateRect.getWidth() < 10.0f || plateRect.getHeight() < 10.0f)
            return;

        const float fx = juce::jlimit(0.12f, 0.88f, (e.position.x - plateRect.getX()) / plateRect.getWidth());
        const float fy = juce::jlimit(0.15f, 0.85f, 1.0f - (e.position.y - plateRect.getY()) / plateRect.getHeight());

        if (dragTarget_ == DragTarget::Driver)
        {
            setPlainParam("driverX", fx);
            setPlainParam("driverY", fy);
            emitCoordInfo("MOVING-COIL DRIVER XY", fx, fy,
                          "Electromagnetic voice-coil excitation point on the metal plate. Center emphasizes fundamental chest; off-center excites dense asymmetric modes.");
        }
        else if (dragTarget_ == DragTarget::PickupL)
        {
            setPlainParam("pickupLX", fx);
            setPlainParam("pickupLY", fy);
            emitCoordInfo("LEFT PIEZO VELOCITY PICKUP", fx, fy,
                          "Left contact piezo accelerometer readout (v = du/dt). Steers both 2D FDTD modes and exact 2D mirror-path early-whip triangulation.");
        }
        else if (dragTarget_ == DragTarget::PickupR)
        {
            setPlainParam("pickupRX", fx);
            setPlainParam("pickupRY", fy);
            emitCoordInfo("RIGHT PIEZO VELOCITY PICKUP", fx, fy,
                          "Right contact piezo accelerometer readout (v = du/dt). Closer to hinged edge emphasizes crisp high-frequency bending-wave whip.");
        }
        repaint();
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (dragTarget_ != DragTarget::None)
        {
            beginEndGesture(dragTarget_, false);
            dragTarget_ = DragTarget::None;
            repaint();
        }
    }

    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        setPlainParamWithGesture("driverX",  0.37f);
        setPlainParamWithGesture("driverY",  0.43f);
        setPlainParamWithGesture("pickupLX", 0.68f);
        setPlainParamWithGesture("pickupLY", 0.29f);
        setPlainParamWithGesture("pickupRX", 0.24f);
        setPlainParamWithGesture("pickupRY", 0.74f);
        repaint();
    }

private:
    enum class DragTarget { None, Driver, PickupL, PickupR };

    juce::Rectangle<float> computePlateBounds(juce::Rectangle<float> maxArea) const noexcept
    {
        const float aspect = std::max(1.08f, std::min(2.35f, snap_.physLx / std::max(0.1f, snap_.physLy)));
        const float visualScale = 0.78f + 0.22f * juce::jlimit(0.5f, 1.5f, sizeScale_) / 1.5f;

        float w = maxArea.getWidth() * visualScale;
        float h = w / aspect;
        if (h > maxArea.getHeight() * visualScale)
        {
            h = maxArea.getHeight() * visualScale;
            w = h * aspect;
        }
        return juce::Rectangle<float>(maxArea.getCentreX() - w * 0.5f,
                                      maxArea.getCentreY() - h * 0.5f,
                                      w, h);
    }

    static juce::Point<float> plateToScreen(juce::Rectangle<float> plateRect, float fx, float fy) noexcept
    {
        return { plateRect.getX() + fx * plateRect.getWidth(),
                 plateRect.getY() + (1.0f - fy) * plateRect.getHeight() };
    }

    static void drawCornerSpring3D(juce::Graphics& g, juce::Point<float> frameAnchor, juce::Point<float> plateCorner)
    {
        // Brass anchor post on crate frame
        g.setColour(Palette::kBezelBrass);
        g.fillEllipse(frameAnchor.x - 3.0f, frameAnchor.y - 3.0f, 6.0f, 6.0f);

        const auto delta = plateCorner - frameAnchor;
        const float len  = delta.getDistanceFromOrigin();
        if (len < 5.0f)
            return;

        const auto dir  = delta / len;
        const auto perp = juce::Point<float>(-dir.y, dir.x);

        juce::Path spring;
        spring.startNewSubPath(frameAnchor);
        constexpr int kCoils = 8;
        for (int i = 1; i <= kCoils; ++i)
        {
            const float t = (static_cast<float>(i) - 0.5f) / static_cast<float>(kCoils);
            const float side = (i % 2 == 0) ? 3.8f : -3.8f;
            spring.lineTo(frameAnchor + dir * (t * len) + perp * side);
        }
        spring.lineTo(plateCorner);

        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.strokePath(spring, juce::PathStrokeType(3.2f), juce::AffineTransform::translation(1.0f, 1.8f));
        g.setColour(juce::Colour(0xff6b756f));
        g.strokePath(spring, juce::PathStrokeType(2.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xffcfd8d2));
        g.strokePath(spring, juce::PathStrokeType(0.85f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    static void drawShieldedCable(juce::Graphics& g, juce::Point<float> termPt, juce::Point<float> puckPt, juce::Colour jacketCol)
    {
        // Brass terminal grommet on chamber edge
        g.setColour(Palette::kBezelBrass);
        g.fillEllipse(termPt.x - 3.2f, termPt.y - 3.2f, 6.4f, 6.4f);
        g.setColour(juce::Colours::black);
        g.fillEllipse(termPt.x - 1.4f, termPt.y - 1.4f, 2.8f, 2.8f);

        // Natural gravity-draped cubic Bezier lead wire
        const float midX = 0.5f * (termPt.x + puckPt.x);
        const float sagY = std::max(termPt.y, puckPt.y) + 22.0f;
        juce::Path cable;
        cable.startNewSubPath(termPt);
        cable.cubicTo(midX, termPt.y + 12.0f, midX, sagY, puckPt.x, puckPt.y);

        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.strokePath(cable, juce::PathStrokeType(3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                     juce::AffineTransform::translation(1.2f, 2.4f));
        g.setColour(juce::Colour(0xff1b201e));
        g.strokePath(cable, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(jacketCol.withAlpha(0.72f));
        g.strokePath(cable, juce::PathStrokeType(1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawDriverHardware(juce::Graphics& g, juce::Point<float> pt, const juce::String& label, bool isMirrored) const
    {
        const float r = isMirrored ? 10.5f : 12.0f;
        const juce::Colour col = isMirrored ? Palette::kTeppanEmber.withAlpha(0.82f) : Palette::kTeppanEmber;
        const float glowBoost = juce::jlimit(0.0f, 1.0f, snap_.strainPct / 60.0f);

        // Dynamic electromagnetic sizzle halo
        juce::ColourGradient halo(col.withAlpha(0.30f + 0.32f * glowBoost), pt.x, pt.y,
                                  col.withAlpha(0.0f), pt.x + r * 1.9f, pt.y + r * 1.9f, true);
        g.setGradientFill(halo);
        g.fillEllipse(pt.x - r * 1.9f, pt.y - r * 1.9f, r * 3.8f, r * 3.8f);

        // Cast drop shadow
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(pt.x - r + 1.2f, pt.y - r + 2.2f, r * 2.0f, r * 2.0f);

        // Machined gunmetal magnet pot + copper voice-coil ring
        juce::ColourGradient potGrad(juce::Colour(0xff3c423f), pt.x - r * 0.5f, pt.y - r * 0.5f,
                                     juce::Colour(0xff141715), pt.x + r * 0.6f, pt.y + r * 0.6f, false);
        g.setGradientFill(potGrad);
        g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);

        g.setColour(col);
        g.drawEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, isMirrored ? 1.5f : 2.1f);
        g.drawEllipse(pt.x - r * 0.58f, pt.y - r * 0.58f, r * 1.16f, r * 1.16f, 1.1f);

        // Brass center pole piece
        g.setColour(Palette::kBezelBrassHi);
        g.fillEllipse(pt.x - 2.8f, pt.y - 2.8f, 5.6f, 5.6f);

        // Crisp dark label pill below driver
        const juce::Rectangle<float> tagPill(pt.x - 24.0f, pt.y + r + 2.5f, 48.0f, 13.0f);
        g.setColour(Palette::kSmokedGlass);
        g.fillRoundedRectangle(tagPill, 3.0f);
        g.setColour(col.withAlpha(0.65f));
        g.drawRoundedRectangle(tagPill, 3.0f, 0.8f);
        g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
        g.setColour(Palette::kTextPrimary);
        g.drawText(label, tagPill.toNearestInt(), juce::Justification::centred, false);
    }

    static void drawPiezoHardware(juce::Graphics& g, juce::Point<float> pt, const juce::String& tag,
                                  juce::Colour col, bool active)
    {
        const float r = active ? 10.8f : 9.6f;

        g.setColour(col.withAlpha(active ? 0.38f : 0.22f));
        g.fillEllipse(pt.x - r * 1.5f, pt.y - r * 1.5f, r * 3.0f, r * 3.0f);

        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(pt.x - r + 1.0f, pt.y - r + 2.0f, r * 2.0f, r * 2.0f);

        // Machined brass piezo disc + dark ceramic center
        juce::ColourGradient brassDisc(Palette::kBezelBrassHi, pt.x - r * 0.5f, pt.y - r * 0.5f,
                                       juce::Colour(0xff4a3d24), pt.x + r * 0.6f, pt.y + r * 0.6f, false);
        g.setGradientFill(brassDisc);
        g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);

        g.setColour(juce::Colour(0xff131816));
        g.fillEllipse(pt.x - r * 0.72f, pt.y - r * 0.72f, r * 1.44f, r * 1.44f);

        g.setColour(col);
        g.drawEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, 1.8f);

        g.setFont(juce::FontOptions(9.8f, juce::Font::bold));
        g.drawText(tag, juce::Rectangle<float>(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f).toNearestInt(),
                   juce::Justification::centred, false);
    }

    void renderWavefieldTexture()
    {
        const int imgW = waveImage_.getWidth();
        const int imgH = waveImage_.getHeight();
        const float strainGlow = juce::jlimit(0.0f, 1.0f, snap_.strainPct / 55.0f);

        juce::Image::BitmapData bmp(waveImage_, juce::Image::BitmapData::writeOnly);
        const int stride  = TeppanyakiDSP::WavefieldSnapshot::kVisW;
        const int maxIdxX = stride - 1;
        const int maxIdxY = TeppanyakiDSP::WavefieldSnapshot::kVisH - 1;

        auto cubicHermite = [](float p0, float p1, float p2, float p3, float t) noexcept -> float
        {
            const float a = -0.5f * p0 + 1.5f * p1 - 1.5f * p2 + 0.5f * p3;
            const float b = p0 - 2.5f * p1 + 2.0f * p2 - 0.5f * p3;
            const float c = -0.5f * p0 + 0.5f * p2;
            return ((a * t + b) * t + c) * t + p1;
        };

        auto rdGrid = [&](int ix, int iy) noexcept -> float
        {
            const int cx = juce::jlimit(0, maxIdxX, ix);
            const int cy = juce::jlimit(0, maxIdxY, iy);
            return snap_.field[static_cast<size_t>(cy * stride + cx)];
        };

        // Smooth bicubic Catmull-Rom reconstruction eliminates FDTD grid pixelation on the metal sheet
        auto sampleVis = [&](float gx, float gy) noexcept -> float
        {
            const int x1 = static_cast<int>(std::floor(gx));
            const int y1 = static_cast<int>(std::floor(gy));
            const float tx = gx - static_cast<float>(x1);
            const float ty = gy - static_cast<float>(y1);

            float row[4];
            for (int dy = -1; dy <= 2; ++dy)
            {
                row[dy + 1] = cubicHermite(rdGrid(x1 - 1, y1 + dy),
                                           rdGrid(x1,     y1 + dy),
                                           rdGrid(x1 + 1, y1 + dy),
                                           rdGrid(x1 + 2, y1 + dy), tx);
            }
            return cubicHermite(row[0], row[1], row[2], row[3], ty);
        };

        for (int py = 0; py < imgH; ++py)
        {
            const float gy = (1.0f - static_cast<float>(py) / static_cast<float>(imgH - 1)) * static_cast<float>(maxIdxY);
            for (int px = 0; px < imgW; ++px)
            {
                const float gx = (static_cast<float>(px) / static_cast<float>(imgW - 1)) * static_cast<float>(maxIdxX);
                const float v  = sampleVis(gx, gy);

                // 3D directional wave-slope specular lighting (du/dx + du/dy from top-left studio light)
                const float slope = (sampleVis(gx + 0.55f, gy) - v) + (v - sampleVis(gx, gy + 0.55f));
                const float spec  = std::tanh((0.36f * v + 1.15f * slope) * 0.95f);
                const float mag   = juce::jlimit(0.0f, 1.0f, std::abs(spec));
                // Smooth perceptual sheen curve so macro steel/gold/titanium/bronze grain shines through!
                const float sheen = mag * (0.55f + 0.45f * mag);
                const uint8_t alpha = static_cast<uint8_t>(sheen * (126.0f + 26.0f * strainGlow));

                juce::Colour c;
                if (spec >= 0.0f)
                {
                    const juce::Colour hiBase = (alloyIdx_ == 1) ? juce::Colour(0xffffefc2)
                                              : (alloyIdx_ == 3) ? juce::Colour(0xffffd8a6)
                                                                 : juce::Colour(0xfff5e4c3);
                    c = hiBase.interpolatedWith(Palette::kTeppanHot, 0.18f + 0.78f * strainGlow);
                }
                else
                {
                    const juce::Colour loBase = (alloyIdx_ == 1) ? juce::Colour(0xff241a08)
                                                                 : juce::Colour(0xff0b1c20);
                    c = loBase.interpolatedWith(Palette::kSteelCyan, 0.52f);
                }
                bmp.setPixelColour(px, py, c.withAlpha(alpha));
            }
        }
    }

    float readNormParam(const char* id, float fallback) const noexcept
    {
        if (auto* v = apvts_.getRawParameterValue(id))
            return v->load(std::memory_order_relaxed);
        return fallback;
    }

    void setPlainParam(const char* id, float plainVal)
    {
        if (auto* p = apvts_.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(plainVal));
    }

    void setPlainParamWithGesture(const char* id, float plainVal)
    {
        if (auto* p = apvts_.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(plainVal));
            p->endChangeGesture();
        }
    }

    void beginEndGesture(DragTarget target, bool begin)
    {
        const char* idX = (target == DragTarget::Driver)  ? "driverX"
                        : (target == DragTarget::PickupL) ? "pickupLX" : "pickupRX";
        const char* idY = (target == DragTarget::Driver)  ? "driverY"
                        : (target == DragTarget::PickupL) ? "pickupLY" : "pickupRY";
        if (auto* px = apvts_.getParameter(idX))
            begin ? px->beginChangeGesture() : px->endChangeGesture();
        if (auto* py = apvts_.getParameter(idY))
            begin ? py->beginChangeGesture() : py->endChangeGesture();
    }

    void emitCoordInfo(const juce::String& title, float fx, float fy, const juce::String& detail)
    {
        if (onHoverInfo)
        {
            const juce::String badge = "X: " + juce::String(fx * snap_.physLx, 2) + " m, Y: "
                                     + juce::String(fy * snap_.physLy, 2) + " m";
            onHoverInfo(title, badge, detail);
        }
    }

    juce::AudioProcessorValueTreeState& apvts_;
    TeppanyakiDSP::WavefieldSnapshot    snap_{};
    std::array<juce::Image, 4>          sheetImgs_{};
    juce::Image                         waveImage_;
    int        alloyIdx_    = 0;
    float      sizeScale_   = 1.0f;
    bool       trueStereo_  = false;
    bool       damperBrake_ = false;
    DragTarget dragTarget_  = DragTarget::None;
};

} // namespace TeppanyakiUI
