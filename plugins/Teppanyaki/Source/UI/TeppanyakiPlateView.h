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
 * Teppanyaki v0.0.4 Interactive 2D Suspended Metal Plate Arena:
 * - Renders a recessed cast-iron acoustic baffle shadowbox with 4 3D-shaded helical corner springs.
 * - Maps photorealistic Nano Banana macro sheet-metal textures strictly clipped onto (Lx : Ly).
 * - Shades 60 FPS 2D Kirchhoff-Love bending waves using continuous 3D Blinn-Phong liquid-metal
 *   specular crests, translucent trough occlusion (preserving metal grain!), Von Karman ember crests,
 *   and Cryo-Cyan crystalline caustics during FREEZE.
 * - Supports dragging DRIVER / DRV L / DRV R (in Dual-Stereo) + L/R Piezo Pickups, hover cursors,
 *   quadrature thermal pickup orbit satellites, and live dispersive bending-wave ray paths (ms).
 */
class TeppanyakiPlateView : public juce::Component
{
public:
    std::function<void(const juce::String& title, const juce::String& value, const juce::String& detail)> onHoverInfo;

    explicit TeppanyakiPlateView(juce::AudioProcessorValueTreeState& apvts)
        : apvts_(apvts),
          waveImage_(juce::Image::ARGB, 256, 132, true)
    {
        sheetImgs_[0] = juce::ImageCache::getFromMemory(BinaryData::sheet_steel_140_jpg, BinaryData::sheet_steel_140_jpgSize);
        sheetImgs_[1] = juce::ImageCache::getFromMemory(BinaryData::sheet_gold_240_jpg,  BinaryData::sheet_gold_240_jpgSize);
        sheetImgs_[2] = juce::ImageCache::getFromMemory(BinaryData::sheet_titanium_jpg,  BinaryData::sheet_titanium_jpgSize);
        sheetImgs_[3] = juce::ImageCache::getFromMemory(BinaryData::sheet_bronze_jpg,    BinaryData::sheet_bronze_jpgSize);
    }

    void setForceRayOverlay(bool forceShow) noexcept
    {
        forceShowRays_ = forceShow;
        repaint();
    }

    void updateSnapshot(const TeppanyakiDSP::WavefieldSnapshot& snap,
                        int alloyIdx,
                        float sizeScale,
                        bool trueStereo,
                        bool damperBrake,
                        bool isFrozen)
    {
        snap_        = snap;
        alloyIdx_    = std::max(0, std::min(3, alloyIdx));
        sizeScale_   = sizeScale;
        trueStereo_  = trueStereo;
        damperBrake_ = damperBrake;
        isFrozen_    = isFrozen && !damperBrake;
        renderWavefieldTexture();
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto full = getLocalBounds().toFloat();

        // 1. Deep Recessed Cast-Iron Acoustic Suspension Chamber
        g.setColour(juce::Colours::black.withAlpha(0.58f));
        g.fillRoundedRectangle(full.translated(1.5f, 2.5f), 7.0f);

        juce::ColourGradient wellGrad(juce::Colour(0xff131715), full.getX(), full.getY(),
                                      juce::Colour(0xff090c0b), full.getX(), full.getBottom(), false);
        g.setGradientFill(wellGrad);
        g.fillRoundedRectangle(full, 7.0f);

        g.setColour(isFrozen_ ? Palette::kCryoIce.withAlpha(0.82f) : Palette::kBezelBrass);
        g.drawRoundedRectangle(full.reduced(0.6f), 7.0f, 1.35f);

        const auto cradle = full.reduced(9.0f, 8.0f);

        g.setColour(juce::Colours::white.withAlpha(0.024f));
        for (float by = cradle.getY() + 20.0f; by < cradle.getBottom() - 18.0f; by += 12.0f)
            for (float bx = cradle.getX() + 18.0f; bx < cradle.getRight() - 16.0f; bx += 12.0f)
                g.fillEllipse(bx - 1.0f, by - 1.0f, 2.0f, 2.0f);

        g.setColour(juce::Colour(0xff070908));
        g.drawRoundedRectangle(cradle, 4.5f, 1.8f);

        const auto arenaArea = cradle.reduced(24.0f, 23.0f);
        const auto plateRect = computePlateBounds(arenaArea);

        // 2. 4 3D-Shaded Helical Steel Corner Tension Springs & Clevis Brackets
        drawCornerSpring3D(g, cradle.getTopLeft().translated(4.0f, 14.0f),      plateRect.getTopLeft());
        drawCornerSpring3D(g, cradle.getTopRight().translated(-4.0f, 14.0f),     plateRect.getTopRight());
        drawCornerSpring3D(g, cradle.getBottomLeft().translated(4.0f, -14.0f),   plateRect.getBottomLeft());
        drawCornerSpring3D(g, cradle.getBottomRight().translated(-4.0f, -14.0f), plateRect.getBottomRight());

        // 3. Heavy Cast Shadow (or Cryo Frost Halo) Beneath Suspended Metal Sheet
        if (isFrozen_)
        {
            g.setColour(Palette::kCryoIce.withAlpha(0.24f));
            g.fillRoundedRectangle(plateRect.expanded(5.5f), 4.0f);
        }
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillRect(plateRect.translated(3.0f, 5.5f));
        g.setColour(juce::Colours::black.withAlpha(0.36f));
        g.fillRect(plateRect.expanded(2.0f).translated(1.5f, 2.5f));

        // 4. Photorealistic Nano Banana Macro Sheet-Metal Texture + 3D Liquid-Metal Specular Wavefield
        {
            juce::Graphics::ScopedSaveState clipPlate(g);
            g.reduceClipRegion(plateRect.toNearestInt());

            const auto& sheetImg = sheetImgs_[static_cast<size_t>(alloyIdx_)];
            if (sheetImg.isValid())
            {
                g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                g.drawImage(sheetImg, plateRect, juce::RectanglePlacement::fillDestination);

                // Subtle studio overhead vignette keeping metal grain rich and contrasty
                juce::ColourGradient vig(juce::Colours::black.withAlpha(0.02f), plateRect.getCentreX(), plateRect.getCentreY(),
                                         juce::Colours::black.withAlpha(0.34f), plateRect.getX(), plateRect.getY(), true);
                g.setGradientFill(vig);
                g.fillRect(plateRect);
            }
            else
            {
                g.setColour(juce::Colour(0xff333d3c));
                g.fillRect(plateRect);
            }

            // 5. Live 60 FPS 3D Blinn-Phong Liquid-Metal Specular & Von Karman Ember Overlay
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(waveImage_, plateRect, juce::RectanglePlacement::stretchToFit);
        }

        // Subtle nodal reference hairlines
        g.setColour(juce::Colours::white.withAlpha(0.055f));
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

        // Hinged sheet bevel & 4 tarnished-brass corner suspension grommets
        g.setColour(isFrozen_ ? Palette::kCryoIce.withAlpha(0.90f) : Palette::kBezelBrassHi.withAlpha(0.70f));
        g.drawRect(plateRect, isFrozen_ ? 1.8f : 1.35f);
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

        // 6. Transducer Coordinates, Acoustic Ray Triangulation & Hardware Pucks
        const float drvX = readNormParam("driverX", 0.37f);
        const float drvY = readNormParam("driverY", 0.43f);
        const float pkLX = readNormParam("pickupLX", 0.68f);
        const float pkLY = readNormParam("pickupLY", 0.29f);
        const float pkRX = readNormParam("pickupRX", 0.24f);
        const float pkRY = readNormParam("pickupRY", 0.74f);

        const auto ptDrv1 = plateToScreen(plateRect, drvX, drvY);
        const auto ptPkL  = plateToScreen(plateRect, pkLX, pkLY);
        const auto ptPkR  = plateToScreen(plateRect, pkRX, pkRY);

        const float dxR = std::max(0.12f, std::min(0.88f, 1.0f - drvX));
        const float dyR = std::max(0.15f, std::min(0.85f, 1.0f - 0.85f * drvY + 0.08f));
        const auto ptDrv2 = plateToScreen(plateRect, dxR, dyR);

        const bool showRays = forceShowRays_ || (dragTarget_ != DragTarget::None) || (hoverTarget_ != DragTarget::None);
        if (showRays)
        {
            drawAcousticRayOverlay(g, plateRect, drvX, drvY, dxR, dyR, pkLX, pkLY, pkRX, pkRY);
        }
        else if (trueStereo_)
        {
            // Subtle symmetry link between mirrored DRV L and DRV R coils
            const float dashLengths[2] = { 3.5f, 4.0f };
            g.setColour(Palette::kBezelBrassHi.withAlpha(0.24f));
            g.drawDashedLine(juce::Line<float>(ptDrv1, ptDrv2), dashLengths, 2, 1.0f);
        }

        // Felt Damper Pad Clamp Overlay when [DAMPER BRAKE] is active
        if (damperBrake_)
        {
            const auto padRect = plateRect.reduced(plateRect.getWidth() * 0.12f, plateRect.getHeight() * 0.15f);
            g.setColour(juce::Colour(0xb01a0907));
            g.fillRoundedRectangle(padRect, 5.0f);
            g.setColour(Palette::kTeppanHot.withAlpha(0.90f));
            g.drawRoundedRectangle(padRect, 5.0f, 1.8f);
            g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
            g.drawText("POROUS FELT DAMPER CLAMPED (0.0 mm)", padRect.toNearestInt(), juce::Justification::centred, false);
        }

        // Curved Braided Lead Cables
        const juce::Point<float> termDrv1(cradle.getX() + 6.0f, cradle.getCentreY() + 18.0f);
        const juce::Point<float> termPkL (cradle.getRight() - 6.0f, cradle.getBottom() - 48.0f);
        const juce::Point<float> termPkR (cradle.getX() + 6.0f, cradle.getY() + 52.0f);

        drawShieldedCable(g, termPkR,  ptPkR,  Palette::kPickupRight.darker(0.45f));
        drawShieldedCable(g, termPkL,  ptPkL,  Palette::kPickupLeft.darker(0.45f));
        drawShieldedCable(g, termDrv1, ptDrv1, Palette::kTeppanEmber.darker(0.35f));

        if (trueStereo_)
        {
            const juce::Point<float> termDrv2(cradle.getRight() - 6.0f, cradle.getY() + 56.0f);
            drawShieldedCable(g, termDrv2, ptDrv2, Palette::kTeppanEmber.darker(0.50f));
            const bool drvRActive = (dragTarget_ == DragTarget::DriverR || hoverTarget_ == DragTarget::DriverR);
            const bool drvLActive = (dragTarget_ == DragTarget::DriverL || hoverTarget_ == DragTarget::DriverL);
            drawDriverHardware(g, ptDrv2, "DRV R", true,  drvRActive);
            drawDriverHardware(g, ptDrv1, "DRV L", false, drvLActive);
        }
        else
        {
            const bool drvActive = (dragTarget_ == DragTarget::DriverL || hoverTarget_ == DragTarget::DriverL);
            drawDriverHardware(g, ptDrv1, "DRIVER", false, drvActive);
        }

        // Live Quadrature Thermal Orbit Offsets (magnified subtly around puck rim so Lissajous drift is visible)
        const juce::Point<float> orbL((snap_.livePickupLX - pkLX) * plateRect.getWidth() * 3.2f,
                                      -(snap_.livePickupLY - pkLY) * plateRect.getHeight() * 3.2f);
        const juce::Point<float> orbR((snap_.livePickupRX - pkRX) * plateRect.getWidth() * 3.2f,
                                      -(snap_.livePickupRY - pkRY) * plateRect.getHeight() * 3.2f);

        drawPiezoHardware(g, ptPkL, "L", Palette::kPickupLeft,
                          dragTarget_ == DragTarget::PickupL || hoverTarget_ == DragTarget::PickupL, orbL);
        drawPiezoHardware(g, ptPkR, "R", Palette::kPickupRight,
                          dragTarget_ == DragTarget::PickupR || hoverTarget_ == DragTarget::PickupR, orbR);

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
        g.setColour((isFrozen_ ? Palette::kCryoIce : Palette::kBezelBrass).withAlpha(0.58f));
        g.drawRoundedRectangle(topPill, 3.5f, 0.9f);

        g.setFont(juce::FontOptions(10.2f, juce::Font::bold));
        g.setColour(isFrozen_ ? Palette::kCryoIce : Palette::kTextPrimary);
        g.drawText(topSpec, topPill.toNearestInt(), juce::Justification::centred, false);

        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        if (showRays)
        {
            const double vgWhip = std::max(45.0, 2.0 * std::sqrt(static_cast<double>(snap_.kappa) * 2.0 * M_PI * 7000.0));
            const double srcX = (dragTarget_ == DragTarget::DriverR || hoverTarget_ == DragTarget::DriverR) ? dxR : drvX;
            const double srcY = (dragTarget_ == DragTarget::DriverR || hoverTarget_ == DragTarget::DriverR) ? dyR : drvY;
            const double distL = std::hypot((pkLX - srcX) * snap_.physLx, (pkLY - srcY) * snap_.physLy);
            const double distR = std::hypot((pkRX - srcX) * snap_.physLx, (pkRY - srcY) * snap_.physLy);
            const double msL   = 1000.0 * distL / vgWhip;
            const double msR   = 1000.0 * distR / vgWhip;

            const juce::String rayTxt = "BENDING-WAVE PATH (v_g @ 7kHz = " + juce::String(juce::roundToInt(vgWhip))
                                      + " m/s)   |   L: " + juce::String(distL, 2) + "m (" + juce::String(msL, 1)
                                      + " ms)   |   R: " + juce::String(distR, 2) + "m (" + juce::String(msR, 1) + " ms)";
            const auto botPill = juce::Rectangle<float>(cradle.getX() + 34.0f, cradle.getBottom() - 17.5f,
                                                        cradle.getWidth() - 68.0f, 15.5f);
            g.setColour(Palette::kSmokedGlass);
            g.fillRoundedRectangle(botPill, 3.2f);
            g.setColour(Palette::kSteelCyan.withAlpha(0.60f));
            g.drawRoundedRectangle(botPill, 3.2f, 0.85f);
            g.setColour(Palette::kTextPrimary);
            g.drawText(rayTxt, botPill.toNearestInt(), juce::Justification::centred, false);
        }
        else
        {
            g.setColour(isFrozen_ ? Palette::kCryoIce : Palette::kTextMuted);
            const juce::String botText = isFrozen_
                ? "CRYO FREEZE ACTIVE (0.0 LOSS)   |   DRAG [L] / [R] PIEZO PICKUPS TO SCAN STANDING WAVES"
                : (trueStereo_
                    ? "DRAG [DRV L], [DRV R], OR [L] / [R] PIEZO PICKUPS ON METAL SHEET   |   DOUBLE-CLICK TO RESET"
                    : "DRAG [DRIVER] OR [L] / [R] PIEZO PICKUPS ON METAL SHEET   |   DOUBLE-CLICK TO RESET");
            g.drawText(botText,
                       juce::Rectangle<float>(cradle.getX() + 18.0f, cradle.getBottom() - 16.0f,
                                              cradle.getWidth() - 36.0f, 14.0f).toNearestInt(),
                       juce::Justification::centred, false);
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        const auto hit = hitTestTransducer(e.position);
        if (hit != hoverTarget_)
        {
            hoverTarget_ = hit;
            setMouseCursor(hoverTarget_ != DragTarget::None
                               ? juce::MouseCursor::PointingHandCursor
                               : juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        if (hoverTarget_ != DragTarget::None)
        {
            hoverTarget_ = DragTarget::None;
            setMouseCursor(juce::MouseCursor::NormalCursor);
            repaint();
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        dragTarget_  = hitTestTransducer(e.position);
        hoverTarget_ = dragTarget_;

        if (dragTarget_ != DragTarget::None)
        {
            setMouseCursor(juce::MouseCursor::DraggingHandCursor);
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

        if (dragTarget_ == DragTarget::DriverL)
        {
            setPlainParam("driverX", fx);
            setPlainParam("driverY", fy);
            emitCoordInfo(trueStereo_ ? "LEFT MOVING-COIL DRIVER (DRV L)" : "MOVING-COIL DRIVER XY", fx, fy,
                          "Electromagnetic voice-coil excitation point on the metal sheet. Center emphasizes warm chest; off-center excites dense asymmetric modes.");
        }
        else if (dragTarget_ == DragTarget::DriverR)
        {
            const float invX = juce::jlimit(0.12f, 0.88f, 1.0f - fx);
            const float invY = juce::jlimit(0.15f, 0.85f, (1.08f - fy) / 0.85f);
            setPlainParam("driverX", invX);
            setPlainParam("driverY", invY);
            emitCoordInfo("RIGHT MIRRORED VOICE-COIL DRIVER (DRV R)", fx, fy,
                          "Mirrored right-channel voice coil in Dual-Stereo topology. Cross-modulates Left and Right bending wavefields on the same metal sheet.");
        }
        else if (dragTarget_ == DragTarget::PickupL)
        {
            setPlainParam("pickupLX", fx);
            setPlainParam("pickupLY", fy);
            emitCoordInfo("LEFT PIEZO VELOCITY / CURVATURE PICKUP", fx, fy,
                          "Left contact piezo accelerometer & bending-strain gauge. Smoothly scans 2D standing waves and steers 2D mirror-path early-whip triangulation.");
        }
        else if (dragTarget_ == DragTarget::PickupR)
        {
            setPlainParam("pickupRX", fx);
            setPlainParam("pickupRY", fy);
            emitCoordInfo("RIGHT PIEZO VELOCITY / CURVATURE PICKUP", fx, fy,
                          "Right contact piezo accelerometer & bending-strain gauge. Closer to hinged perimeter emphasizes crisp high-frequency bending-wave whip.");
        }
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (dragTarget_ != DragTarget::None)
        {
            beginEndGesture(dragTarget_, false);
            dragTarget_  = DragTarget::None;
            hoverTarget_ = hitTestTransducer(e.position);
            setMouseCursor(hoverTarget_ != DragTarget::None
                               ? juce::MouseCursor::PointingHandCursor
                               : juce::MouseCursor::NormalCursor);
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
    enum class DragTarget { None, DriverL, DriverR, PickupL, PickupR };

    DragTarget hitTestTransducer(juce::Point<float> pos) const noexcept
    {
        const auto plateRect = computePlateBounds(getLocalBounds().toFloat().reduced(9.0f, 8.0f).reduced(24.0f, 23.0f));
        const float drvX = readNormParam("driverX", 0.37f);
        const float drvY = readNormParam("driverY", 0.43f);

        const auto ptDrv1 = plateToScreen(plateRect, drvX, drvY);
        const auto ptPkL  = plateToScreen(plateRect, readNormParam("pickupLX", 0.68f), readNormParam("pickupLY", 0.29f));
        const auto ptPkR  = plateToScreen(plateRect, readNormParam("pickupRX", 0.24f), readNormParam("pickupRY", 0.74f));

        DragTarget hit = DragTarget::None;
        float best = 22.0f;

        const float dDrv1 = pos.getDistanceFrom(ptDrv1);
        if (dDrv1 < best) { best = dDrv1; hit = DragTarget::DriverL; }

        if (trueStereo_)
        {
            const float dxR = std::max(0.12f, std::min(0.88f, 1.0f - drvX));
            const float dyR = std::max(0.15f, std::min(0.85f, 1.0f - 0.85f * drvY + 0.08f));
            const float dDrv2 = pos.getDistanceFrom(plateToScreen(plateRect, dxR, dyR));
            if (dDrv2 < best) { best = dDrv2; hit = DragTarget::DriverR; }
        }

        const float dPkL = pos.getDistanceFrom(ptPkL);
        if (dPkL < best) { best = dPkL; hit = DragTarget::PickupL; }

        const float dPkR = pos.getDistanceFrom(ptPkR);
        if (dPkR < best) { best = dPkR; hit = DragTarget::PickupR; }

        return hit;
    }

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

    void drawAcousticRayOverlay(juce::Graphics& g,
                                juce::Rectangle<float> plateRect,
                                float drvLX, float drvLY,
                                float drvRX, float drvRY,
                                float pkLX,  float pkLY,
                                float pkRX,  float pkRY) const
    {
        const bool focusDrvR = trueStereo_ && (dragTarget_ == DragTarget::DriverR || hoverTarget_ == DragTarget::DriverR);
        const float sx = focusDrvR ? drvRX : drvLX;
        const float sy = focusDrvR ? drvRY : drvLY;

        const auto ptSrc = plateToScreen(plateRect, sx, sy);
        const auto ptL   = plateToScreen(plateRect, pkLX, pkLY);
        const auto ptR   = plateToScreen(plateRect, pkRX, pkRY);

        // 1st-order hinged-edge mirror reflection point along nearest top/bottom sheet edge
        auto drawBouncePath = [&](float tx, float ty, juce::Point<float> ptDst, juce::Colour col)
        {
            const bool bounceTop = (sy + ty) >= 1.0f;
            const float edgeY = bounceTop ? 1.0f : 0.0f;
            const float dSrc  = std::max(0.02f, bounceTop ? (1.0f - sy) : sy);
            const float dDst  = std::max(0.02f, bounceTop ? (1.0f - ty) : ty);
            const float bx    = sx + (tx - sx) * (dSrc / (dSrc + dDst));
            const auto ptBounce = plateToScreen(plateRect, juce::jlimit(0.02f, 0.98f, bx), edgeY);

            const float dash[2] = { 3.5f, 3.5f };
            g.setColour(col.withAlpha(0.34f));
            g.drawDashedLine(juce::Line<float>(ptSrc, ptBounce), dash, 2, 1.05f);
            g.drawDashedLine(juce::Line<float>(ptBounce, ptDst), dash, 2, 1.05f);
            g.fillEllipse(ptBounce.x - 2.2f, ptBounce.y - 2.2f, 4.4f, 4.4f);

            // Direct flexural group-wave ray with mid-path directional chevron
            g.setColour(col.withAlpha(0.75f));
            g.drawLine(ptSrc.x, ptSrc.y, ptDst.x, ptDst.y, 1.55f);

            const auto mid = (ptSrc + ptDst) * 0.5f;
            const auto dir = (ptDst - ptSrc);
            const float len = dir.getDistanceFromOrigin();
            if (len > 24.0f)
            {
                const auto u = dir / len;
                const auto n = juce::Point<float>(-u.y, u.x);
                juce::Path arr;
                arr.addTriangle(mid + u * 4.5f, mid - u * 3.5f + n * 3.2f, mid - u * 3.5f - n * 3.2f);
                g.fillPath(arr);
            }
        };

        drawBouncePath(pkLX, pkLY, ptL, Palette::kPickupLeft);
        drawBouncePath(pkRX, pkRY, ptR, Palette::kPickupRight);

        if (trueStereo_)
        {
            const auto ptD1 = plateToScreen(plateRect, drvLX, drvLY);
            const auto ptD2 = plateToScreen(plateRect, drvRX, drvRY);
            const float dash[2] = { 3.5f, 4.0f };
            g.setColour(Palette::kTeppanEmber.withAlpha(0.45f));
            g.drawDashedLine(juce::Line<float>(ptD1, ptD2), dash, 2, 1.15f);
        }
    }

    static void drawCornerSpring3D(juce::Graphics& g, juce::Point<float> frameAnchor, juce::Point<float> plateCorner)
    {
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
        g.setColour(Palette::kBezelBrass);
        g.fillEllipse(termPt.x - 3.2f, termPt.y - 3.2f, 6.4f, 6.4f);
        g.setColour(juce::Colours::black);
        g.fillEllipse(termPt.x - 1.4f, termPt.y - 1.4f, 2.8f, 2.8f);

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

    void drawDriverHardware(juce::Graphics& g, juce::Point<float> pt, const juce::String& label,
                            bool isMirrored, bool active) const
    {
        const float r = (isMirrored ? 10.8f : 12.0f) + (active ? 1.4f : 0.0f);
        const juce::Colour baseCol = isFrozen_ ? Palette::kCryoIce : Palette::kTeppanEmber;
        const juce::Colour col = active ? baseCol.brighter(0.28f) : (isMirrored ? baseCol.withAlpha(0.86f) : baseCol);
        const float glowBoost = juce::jlimit(0.0f, 1.0f, snap_.strainPct / 60.0f);

        juce::ColourGradient halo(col.withAlpha((active ? 0.42f : 0.28f) + 0.32f * glowBoost), pt.x, pt.y,
                                  col.withAlpha(0.0f), pt.x + r * 2.0f, pt.y + r * 2.0f, true);
        g.setGradientFill(halo);
        g.fillEllipse(pt.x - r * 2.0f, pt.y - r * 2.0f, r * 4.0f, r * 4.0f);

        if (active)
        {
            g.setColour(col.withAlpha(0.80f));
            g.drawEllipse(pt.x - r - 3.0f, pt.y - r - 3.0f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f, 1.15f);
        }

        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(pt.x - r + 1.2f, pt.y - r + 2.2f, r * 2.0f, r * 2.0f);

        juce::ColourGradient potGrad(juce::Colour(0xff3e4541), pt.x - r * 0.5f, pt.y - r * 0.5f,
                                     juce::Colour(0xff141715), pt.x + r * 0.6f, pt.y + r * 0.6f, false);
        g.setGradientFill(potGrad);
        g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);

        g.setColour(col);
        g.drawEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, isMirrored ? 1.6f : 2.1f);
        g.drawEllipse(pt.x - r * 0.58f, pt.y - r * 0.58f, r * 1.16f, r * 1.16f, 1.1f);

        g.setColour(Palette::kBezelBrassHi);
        g.fillEllipse(pt.x - 2.8f, pt.y - 2.8f, 5.6f, 5.6f);

        const juce::Rectangle<float> tagPill(pt.x - 25.0f, pt.y + r + 2.5f, 50.0f, 13.5f);
        g.setColour(Palette::kSmokedGlass);
        g.fillRoundedRectangle(tagPill, 3.0f);
        g.setColour(col.withAlpha(active ? 0.92f : 0.65f));
        g.drawRoundedRectangle(tagPill, 3.0f, active ? 1.1f : 0.8f);
        g.setFont(juce::FontOptions(8.8f, juce::Font::bold));
        g.setColour(Palette::kTextPrimary);
        g.drawText(label, tagPill.toNearestInt(), juce::Justification::centred, false);
    }

    static void drawPiezoHardware(juce::Graphics& g, juce::Point<float> pt, const juce::String& tag,
                                  juce::Colour col, bool active, juce::Point<float> orbitVec)
    {
        const float r = active ? 11.0f : 9.8f;

        g.setColour(col.withAlpha(active ? 0.42f : 0.22f));
        g.fillEllipse(pt.x - r * 1.55f, pt.y - r * 1.55f, r * 3.1f, r * 3.1f);

        if (active)
        {
            g.setColour(col.withAlpha(0.85f));
            g.drawEllipse(pt.x - r - 2.8f, pt.y - r - 2.8f, (r + 2.8f) * 2.0f, (r + 2.8f) * 2.0f, 1.1f);
        }

        // Quadrature thermal micro-orbit indicator satellite on outer piezo skirt
        if (orbitVec.getDistanceFromOrigin() > 0.4f)
        {
            const float oLen = orbitVec.getDistanceFromOrigin();
            const auto oNorm = orbitVec / oLen;
            const auto satPt = pt + oNorm * (r + 2.0f);
            g.setColour(col.brighter(0.35f).withAlpha(0.85f));
            g.fillEllipse(satPt.x - 1.7f, satPt.y - 1.7f, 3.4f, 3.4f);
        }

        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillEllipse(pt.x - r + 1.0f, pt.y - r + 2.0f, r * 2.0f, r * 2.0f);

        juce::ColourGradient brassDisc(Palette::kBezelBrassHi, pt.x - r * 0.5f, pt.y - r * 0.5f,
                                       juce::Colour(0xff4a3d24), pt.x + r * 0.6f, pt.y + r * 0.6f, false);
        g.setGradientFill(brassDisc);
        g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);

        g.setColour(juce::Colour(0xff131816));
        g.fillEllipse(pt.x - r * 0.72f, pt.y - r * 0.72f, r * 1.44f, r * 1.44f);

        g.setColour(active ? col.brighter(0.25f) : col);
        g.drawEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, 1.85f);

        g.setFont(juce::FontOptions(9.8f, juce::Font::bold));
        g.drawText(tag, juce::Rectangle<float>(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f).toNearestInt(),
                   juce::Justification::centred, false);
    }

    void renderWavefieldTexture()
    {
        const int imgW = waveImage_.getWidth();
        const int imgH = waveImage_.getHeight();
        const float strainGlow = juce::jlimit(0.0f, 1.0f, snap_.strainPct / 58.0f);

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

        // Auto-range wavefield displacement so Blinn-Phong specular highlights stay silky & never hard-clip into flat blobs!
        float maxAbsField = 0.0f;
        float sumSqField  = 0.0f;
        for (float fv : snap_.field)
        {
            const float af = std::abs(fv);
            if (af > maxAbsField) maxAbsField = af;
            sumSqField += fv * fv;
        }
        const float rmsField = std::sqrt(sumSqField / static_cast<float>(snap_.field.size()));
        const float energyVis = juce::jlimit(0.0f, 1.0f, std::tanh(rmsField * 1.35f));
        const float normInv   = (maxAbsField > 1.0e-4f) ? (energyVis / std::max(0.32f, maxAbsField * 0.88f)) : 0.0f;

        if (normInv <= 1.0e-4f)
        {
            waveImage_.clear(waveImage_.getBounds());
            return;
        }

        // Alloy-matched metallic specular highlights (Steel / 24k Gold / Titanium / Phosphor Bronze)
        const juce::Colour metalSpecCol = (alloyIdx_ == 1) ? juce::Colour(0xfffff4cc) // 24k Gold glint
                                        : (alloyIdx_ == 2) ? juce::Colour(0xffe8f6fa) // Cool Titanium sheen
                                        : (alloyIdx_ == 3) ? juce::Colour(0xffffe2c4) // Warm Bronze sheen
                                                           : juce::Colour(0xfff7f2e7); // Brushed Steel studio key

        // Directional overhead studio key light L = normalize(-0.46, +0.58, +0.67) and view V = (0, 0, 1)
        // Halfway vector H = normalize(L + V) = (-0.265, +0.334, +0.904)
        constexpr float kHx = -0.265f;
        constexpr float kHy =  0.334f;
        constexpr float kHz =  0.904f;
        constexpr float kLx = -0.460f;
        constexpr float kLy =  0.580f;
        constexpr float kLz =  0.672f;

        for (int py = 0; py < imgH; ++py)
        {
            const float gy = (1.0f - static_cast<float>(py) / static_cast<float>(imgH - 1)) * static_cast<float>(maxIdxY);
            for (int px = 0; px < imgW; ++px)
            {
                const float gx = (static_cast<float>(px) / static_cast<float>(imgW - 1)) * static_cast<float>(maxIdxX);
                const float v  = sampleVis(gx, gy) * normInv;

                // Smooth 2D wave surface gradient & normal N = normalize(-sx, -sy, 1)
                const float sx = (sampleVis(gx + 0.55f, gy) - sampleVis(gx - 0.55f, gy)) * normInv * 1.65f;
                const float sy = (sampleVis(gx, gy + 0.55f) - sampleVis(gx, gy - 0.55f)) * normInv * 1.65f;
                const float invN = 1.0f / std::sqrt(sx * sx + sy * sy + 1.0f);
                const float nx = -sx * invN;
                const float ny = -sy * invN;
                const float nz =  1.0f * invN;

                const float nDotL = nx * kLx + ny * kLy + nz * kLz; // baseline flat sheet = kLz = 0.672
                const float nDotH = std::max(0.0f, nx * kHx + ny * kHy + nz * kHz); // baseline flat = 0.904

                // Differential shading relative to calm flat metal (so flat metal stays 100% untouched!)
                const float diffDelta = nDotL - kLz;
                const float specGlint = std::max(0.0f, std::pow(nDotH, 14.0f) - 0.243f) / 0.757f; // 0.904^14 = 0.243
                const float slopeMag  = std::sqrt(sx * sx + sy * sy);

                if (std::abs(diffDelta) < 0.008f && specGlint < 0.01f)
                {
                    bmp.setPixelColour(px, py, juce::Colours::transparentBlack);
                    continue;
                }

                if (isFrozen_)
                {
                    if (diffDelta >= 0.0f || specGlint > 0.04f)
                    {
                        const float sheen = juce::jlimit(0.0f, 1.0f, diffDelta * 1.9f + specGlint * 1.25f);
                        const uint8_t alpha = static_cast<uint8_t>(juce::jlimit(0.0f, 162.0f, sheen * 158.0f));
                        const juce::Colour c = Palette::kCryoIce.interpolatedWith(juce::Colours::white,
                                                                                  juce::jlimit(0.0f, 0.88f, specGlint * 1.2f));
                        bmp.setPixelColour(px, py, c.withAlpha(alpha));
                    }
                    else
                    {
                        const float sh = juce::jlimit(0.0f, 1.0f, (-diffDelta) * 2.1f);
                        const uint8_t alpha = static_cast<uint8_t>(juce::jlimit(0.0f, 108.0f, sh * 105.0f));
                        bmp.setPixelColour(px, py, juce::Colour(0xff061b26).withAlpha(alpha));
                    }
                }
                else if (diffDelta >= 0.0f || specGlint > 0.05f)
                {
                    // Liquid-metal Blinn-Phong sheen + incandescent Von Karman ember glow on steep sizzle crests
                    const float diffuseLift = std::max(0.0f, diffDelta * 1.85f);
                    const float totalBri    = juce::jlimit(0.0f, 1.0f, 0.55f * diffuseLift + 0.95f * specGlint);
                    const float crestHeat   = juce::jlimit(0.0f, 1.0f,
                                                           strainGlow * (0.28f + 0.72f * juce::jlimit(0.0f, 1.0f, slopeMag * 0.9f + 0.4f * v)));

                    juce::Colour crestCol = metalSpecCol.interpolatedWith(Palette::kTeppanEmber, crestHeat * 0.85f);
                    if (strainGlow > 0.25f && specGlint > 0.22f)
                        crestCol = crestCol.interpolatedWith(Palette::kTeppanHot.brighter(0.28f),
                                                             juce::jlimit(0.0f, 0.85f, strainGlow * specGlint * 1.25f));
                    if (specGlint > 0.55f)
                        crestCol = crestCol.interpolatedWith(juce::Colours::white, (specGlint - 0.55f) * 0.65f);

                    const uint8_t alpha = static_cast<uint8_t>(juce::jlimit(0.0f, 158.0f,
                                                                            totalBri * (116.0f + 40.0f * strainGlow)));
                    bmp.setPixelColour(px, py, crestCol.withAlpha(alpha));
                }
                else
                {
                    // Soft translucent shadow trough preserving underlying metal texture + cool rim reflection
                    const float sh  = juce::jlimit(0.0f, 1.0f, (-diffDelta) * 2.05f);
                    const float rim = juce::jlimit(0.0f, 0.34f, slopeMag * 0.24f);
                    const juce::Colour troughCol = juce::Colour(0xff050809).interpolatedWith(
                        Palette::kSteelCyan.darker(0.55f), rim);
                    const uint8_t alpha = static_cast<uint8_t>(juce::jlimit(0.0f, 106.0f, sh * 102.0f));
                    bmp.setPixelColour(px, py, troughCol.withAlpha(alpha));
                }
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
        const bool isDriver = (target == DragTarget::DriverL || target == DragTarget::DriverR);
        const char* idX = isDriver                        ? "driverX"
                        : (target == DragTarget::PickupL) ? "pickupLX" : "pickupRX";
        const char* idY = isDriver                        ? "driverY"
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
    int        alloyIdx_      = 0;
    float      sizeScale_     = 1.0f;
    bool       trueStereo_    = false;
    bool       damperBrake_   = false;
    bool       isFrozen_      = false;
    bool       forceShowRays_ = false;
    DragTarget dragTarget_    = DragTarget::None;
    DragTarget hoverTarget_   = DragTarget::None;
};

} // namespace TeppanyakiUI
