#pragma once

#include "TeppanyakiParams.h"
#include <array>
#include <vector>

namespace TeppanyakiDSP
{

enum class PresetCategory : int
{
    All        = 0,
    Classic140 = 1,
    Gold240    = 2,
    SizzleNL   = 3,
    DrumTight  = 4,
    Exotic     = 5
};

struct FactoryPreset
{
    const char*          name;
    PresetCategory       category;
    TeppanyakiParameters params;
};

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> kPresets = []()
    {
        std::vector<FactoryPreset> list;
        list.reserve(18);

        auto add = [&](const char* name, PresetCategory cat, TeppanyakiParameters p)
        {
            // AGENTS.md Rule 2: Master trim MUST rest at 0.0 dB (unity) across ALL factory presets!
            p.trimDb = 0.0f;
            list.push_back({ name, cat, p });
        };

        // --- Category 1: CLASSIC 140 ---
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.00f;
            p.t60Low = 3.20f; p.t60High = 1.25f; p.sizzleDrive = 0.22f; p.airShimmer = 0.52f;
            p.preDelayMs = 16.0f; p.lowCutHz = 95.0f; p.stereoWidth = 1.00f; p.mix = 0.34f;
            add("01. Abbey Steel 140 (Classic)", PresetCategory::Classic140, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true;
            p.sizeScale = 1.00f; p.thicknessScale = 1.02f; p.tensionScale = 1.15f;
            p.t60Low = 2.65f; p.t60High = 1.45f; p.sizzleDrive = 0.18f; p.airShimmer = 0.64f;
            p.driverX = 0.34f; p.driverY = 0.46f;
            p.pickupLX = 0.71f; p.pickupLY = 0.27f; p.pickupRX = 0.22f; p.pickupRY = 0.76f;
            p.preDelayMs = 34.0f; p.lowCutHz = 165.0f; p.stereoWidth = 1.12f; p.mix = 0.30f;
            add("02. Hamburg Broadcast Vocal", PresetCategory::Classic140, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true;
            p.sizeScale = 1.18f; p.thicknessScale = 0.95f; p.tensionScale = 0.90f;
            p.t60Low = 6.20f; p.t60High = 2.75f; p.sizzleDrive = 0.35f; p.airShimmer = 0.68f;
            p.preDelayMs = 24.0f; p.lowCutHz = 110.0f; p.stereoWidth = 1.18f; p.mix = 0.42f;
            add("03. Open Damper Cathedral 140", PresetCategory::Classic140, p);
        }

        // --- Category 2: GOLD 240 ---
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.00f;
            p.t60Low = 2.40f; p.t60High = 1.05f; p.sizzleDrive = 0.20f; p.airShimmer = 0.44f;
            p.driverX = 0.41f; p.driverY = 0.44f;
            p.pickupLX = 0.74f; p.pickupLY = 0.32f; p.pickupRX = 0.25f; p.pickupRY = 0.71f;
            p.preDelayMs = 10.0f; p.lowCutHz = 85.0f; p.stereoWidth = 1.05f; p.mix = 0.35f;
            add("04. Compact 24k Gold Foil (240)", PresetCategory::Gold240, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.trueStereo = true;
            p.sizeScale = 0.94f; p.thicknessScale = 1.10f; p.tensionScale = 1.15f;
            p.t60Low = 1.75f; p.t60High = 0.82f; p.sizzleDrive = 0.28f; p.airShimmer = 0.38f;
            p.preDelayMs = 8.0f; p.lowCutHz = 115.0f; p.stereoWidth = 1.10f; p.mix = 0.32f;
            add("05. Velvet Rhodes Gold Box", PresetCategory::Gold240, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.trueStereo = true;
            p.sizeScale = 1.32f; p.thicknessScale = 0.88f; p.tensionScale = 1.35f;
            p.t60Low = 4.10f; p.t60High = 1.65f; p.sizzleDrive = 0.45f; p.airShimmer = 0.56f;
            p.preDelayMs = 22.0f; p.lowCutHz = 90.0f; p.stereoWidth = 1.20f; p.mix = 0.45f;
            add("06. Deep Gold Chamber Pad", PresetCategory::Gold240, p);
        }

        // --- Category 3: SIZZLE / VON KARMAN NONLINEAR ---
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.sizeScale = 1.00f; p.thicknessScale = 0.72f; p.tensionScale = 0.85f;
            p.t60Low = 3.10f; p.t60High = 1.70f; p.sizzleDrive = 1.65f; p.airShimmer = 0.74f;
            p.preDelayMs = 12.0f; p.lowCutHz = 100.0f; p.stereoWidth = 1.15f; p.mix = 0.38f;
            add("07. Teppanyaki Hot Iron Sizzle", PresetCategory::SizzleNL, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true;
            p.sizeScale = 1.35f; p.thicknessScale = 0.58f; p.tensionScale = 0.45f;
            p.t60Low = 4.80f; p.t60High = 2.20f; p.sizzleDrive = 2.35f; p.airShimmer = 0.82f;
            p.driverX = 0.46f; p.driverY = 0.48f;
            p.preDelayMs = 6.0f; p.lowCutHz = 70.0f; p.stereoWidth = 1.25f; p.mix = 0.46f;
            add("08. Von Karman Thunder Sheet", PresetCategory::SizzleNL, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.sizeScale = 0.92f; p.thicknessScale = 0.68f; p.tensionScale = 1.25f;
            p.t60Low = 1.85f; p.t60High = 1.30f; p.sizzleDrive = 1.85f; p.airShimmer = 0.78f;
            p.preDelayMs = 14.0f; p.lowCutHz = 180.0f; p.stereoWidth = 1.12f; p.mix = 0.36f;
            add("09. Crispy Tofu Snare Splash", PresetCategory::SizzleNL, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.trueStereo = true;
            p.sizeScale = 1.10f; p.thicknessScale = 0.75f; p.tensionScale = 0.80f;
            p.t60Low = 3.25f; p.t60High = 1.55f; p.sizzleDrive = 1.55f; p.airShimmer = 0.76f;
            p.preDelayMs = 15.0f; p.lowCutHz = 105.0f; p.stereoWidth = 1.18f; p.mix = 0.40f;
            add("10. Boiling Gold Leaf Shimmer", PresetCategory::SizzleNL, p);
        }

        // --- Category 4: DRUM / TIGHT ---
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.sizeScale = 0.95f; p.thicknessScale = 1.05f; p.tensionScale = 1.20f;
            p.t60Low = 1.15f; p.t60High = 0.58f; p.sizzleDrive = 0.55f; p.airShimmer = 0.48f;
            p.preDelayMs = 10.0f; p.lowCutHz = 150.0f; p.stereoWidth = 1.05f; p.mix = 0.33f;
            add("11. Tight Felt Snare Plate", PresetCategory::DrumTight, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 3; p.trueStereo = true;
            p.sizeScale = 0.78f; p.thicknessScale = 1.15f; p.tensionScale = 1.30f;
            p.t60Low = 0.72f; p.t60High = 0.38f; p.sizzleDrive = 0.40f; p.airShimmer = 0.36f;
            p.preDelayMs = 4.0f; p.lowCutHz = 140.0f; p.stereoWidth = 1.00f; p.mix = 0.28f;
            add("12. 1970s Dry Drum Booth", PresetCategory::DrumTight, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 2; p.sizeScale = 0.88f; p.thicknessScale = 0.90f; p.tensionScale = 2.10f;
            p.t60Low = 1.40f; p.t60High = 0.85f; p.sizzleDrive = 0.65f; p.airShimmer = 0.66f;
            p.preDelayMs = 68.0f; p.lowCutHz = 160.0f; p.stereoWidth = 1.14f; p.mix = 0.31f;
            add("13. Slapback Percussive Whip", PresetCategory::DrumTight, p);
        }

        // --- Category 5: EXOTIC ALLOYS & AUX ---
        {
            TeppanyakiParameters p;
            p.alloy = 2; p.trueStereo = true;
            p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.45f;
            p.t60Low = 3.40f; p.t60High = 2.10f; p.sizzleDrive = 0.50f; p.airShimmer = 0.82f;
            p.preDelayMs = 18.0f; p.lowCutHz = 110.0f; p.stereoWidth = 1.16f; p.mix = 0.36f;
            add("14. Aerospace Titanium Whip", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 3; p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.00f;
            p.t60Low = 2.95f; p.t60High = 1.15f; p.sizzleDrive = 0.85f; p.airShimmer = 0.48f;
            p.preDelayMs = 14.0f; p.lowCutHz = 95.0f; p.stereoWidth = 1.08f; p.mix = 0.36f;
            add("15. Smoked Phosphor Bronze", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 2; p.sizeScale = 0.54f; p.thicknessScale = 0.78f; p.tensionScale = 2.20f;
            p.t60Low = 1.30f; p.t60High = 0.90f; p.sizzleDrive = 0.75f; p.airShimmer = 0.72f;
            p.driverX = 0.29f; p.driverY = 0.38f;
            p.pickupLX = 0.77f; p.pickupLY = 0.68f; p.pickupRX = 0.64f; p.pickupRY = 0.24f;
            p.preDelayMs = 5.0f; p.lowCutHz = 130.0f; p.stereoWidth = 1.22f; p.mix = 0.34f;
            add("16. Micro Titanium Postcard", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 3; p.trueStereo = true;
            p.sizeScale = 1.45f; p.thicknessScale = 1.12f; p.tensionScale = 0.75f;
            p.t60Low = 5.60f; p.t60High = 1.95f; p.sizzleDrive = 1.25f; p.airShimmer = 0.62f;
            p.preDelayMs = 26.0f; p.lowCutHz = 75.0f; p.stereoWidth = 1.24f; p.mix = 0.44f;
            add("17. Giant Bronze Gong Hall", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true;
            p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.00f;
            p.t60Low = 3.10f; p.t60High = 1.30f; p.sizzleDrive = 0.30f; p.airShimmer = 0.54f;
            p.preDelayMs = 18.0f; p.lowCutHz = 120.0f; p.stereoWidth = 1.05f; p.mix = 1.00f;
            add("18. Aux Send 140 (100% Wet)", PresetCategory::Exotic, p);
        }

        return list;
    }();

    return kPresets;
}

} // namespace TeppanyakiDSP
