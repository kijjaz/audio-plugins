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
        list.reserve(24);

        auto add = [&](const char* name, PresetCategory cat, TeppanyakiParameters p)
        {
            // AGENTS.md Rule 2: Master trim MUST rest at 0.0 dB (unity) across ALL factory presets!
            p.trimDb = 0.0f;
            list.push_back({ name, cat, p });
        };

        // --- Category 1: CLASSIC 140 ---
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.preampModel = 1; // V54 Tube
            p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.00f;
            p.decayTime = 3.00f; p.bassMult = 1.05f; p.highDamp = 0.48f;
            p.sizzleDrive = 0.22f; p.airShimmer = 0.52f;
            p.lowCutHz = 110.0f; p.toneTiltDb = 0.0f; p.highCutHz = 14800.0f; p.bloom = 0.12f;
            p.preDelayMs = 16.0f; p.duck = 0.0f; p.stereoWidth = 1.00f; p.mix = 0.34f;
            add("01. Abbey Steel 140 (V54 Classic)", PresetCategory::Classic140, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true; p.preampModel = 1; // V54 Tube + Vocal Ducking
            p.sizeScale = 1.00f; p.thicknessScale = 1.02f; p.tensionScale = 1.15f;
            p.decayTime = 2.65f; p.bassMult = 0.62f; p.highDamp = 0.36f;
            p.sizzleDrive = 0.20f; p.airShimmer = 0.62f;
            p.lowCutHz = 185.0f; p.toneTiltDb = 1.1f; p.highCutHz = 13500.0f; p.bloom = 0.22f;
            p.driverX = 0.34f; p.driverY = 0.46f;
            p.pickupLX = 0.71f; p.pickupLY = 0.27f; p.pickupRX = 0.22f; p.pickupRY = 0.76f;
            p.preDelayMs = 34.0f; p.duck = 0.38f; p.stereoWidth = 1.12f; p.mix = 0.34f;
            add("02. 1957 V54 Abbey Vocal (Ducked)", PresetCategory::Classic140, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.preampModel = 1; // Smoky Dark Motown V54 Tube Plate
            p.sizeScale = 1.05f; p.thicknessScale = 1.08f; p.tensionScale = 0.95f;
            p.decayTime = 2.40f; p.bassMult = 0.75f; p.highDamp = 0.78f;
            p.sizzleDrive = 0.30f; p.airShimmer = 0.32f;
            p.lowCutHz = 165.0f; p.toneTiltDb = -2.4f; p.highCutHz = 7600.0f; p.bloom = 0.18f;
            p.preDelayMs = 22.0f; p.duck = 0.18f; p.stereoWidth = 0.95f; p.mix = 0.35f;
            add("03. Motown Dark Velvet 140", PresetCategory::Classic140, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true; p.preampModel = 0;
            p.sizeScale = 1.18f; p.thicknessScale = 0.95f; p.tensionScale = 0.90f;
            p.decayTime = 6.40f; p.bassMult = 1.35f; p.highDamp = 0.38f;
            p.sizzleDrive = 0.35f; p.airShimmer = 0.68f;
            p.lowCutHz = 105.0f; p.toneTiltDb = 0.6f; p.highCutHz = 17500.0f; p.bloom = 0.28f;
            p.preDelayMs = 24.0f; p.stereoWidth = 1.18f; p.mix = 0.42f;
            add("04. Open Damper Cathedral 140", PresetCategory::Classic140, p);
        }

        // --- Category 2: GOLD 240 ---
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.preampModel = 2; // 162 Solid-State FET
            p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.00f;
            p.decayTime = 2.35f; p.bassMult = 0.95f; p.highDamp = 0.46f;
            p.sizzleDrive = 0.20f; p.airShimmer = 0.46f;
            p.lowCutHz = 95.0f; p.toneTiltDb = 0.0f; p.highCutHz = 16000.0f; p.bloom = 0.14f;
            p.driverX = 0.41f; p.driverY = 0.44f;
            p.pickupLX = 0.74f; p.pickupLY = 0.32f; p.pickupRX = 0.25f; p.pickupRY = 0.71f;
            p.preDelayMs = 12.0f; p.stereoWidth = 1.05f; p.mix = 0.35f;
            add("05. Compact 24k Gold Foil (240)", PresetCategory::Gold240, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.trueStereo = true; p.preampModel = 2; // Tight Bass Gold Vocal
            p.sizeScale = 0.98f; p.thicknessScale = 0.96f; p.tensionScale = 1.15f;
            p.decayTime = 2.80f; p.bassMult = 0.45f; p.highDamp = 0.34f;
            p.sizzleDrive = 0.26f; p.airShimmer = 0.58f;
            p.lowCutHz = 175.0f; p.toneTiltDb = 1.5f; p.highCutHz = 16800.0f; p.bloom = 0.24f;
            p.preDelaySync = true; p.preDelayDiv = 3; // 1/16T
            p.duck = 0.42f; p.stereoWidth = 1.16f; p.mix = 0.36f;
            add("06. Tight Bass Gold Vocal", PresetCategory::Gold240, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.trueStereo = true; p.preampModel = 1;
            p.sizeScale = 0.94f; p.thicknessScale = 1.10f; p.tensionScale = 1.15f;
            p.decayTime = 1.75f; p.bassMult = 0.85f; p.highDamp = 0.52f;
            p.sizzleDrive = 0.28f; p.airShimmer = 0.38f;
            p.lowCutHz = 115.0f; p.toneTiltDb = -1.2f; p.highCutHz = 12200.0f; p.bloom = 0.20f;
            p.preDelayMs = 8.0f; p.stereoWidth = 1.10f; p.mix = 0.33f;
            add("07. Velvet Rhodes Gold Box", PresetCategory::Gold240, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.trueStereo = true; p.preampModel = 1;
            p.sizeScale = 1.24f; p.thicknessScale = 0.86f; p.tensionScale = 0.95f;
            p.decayTime = 5.40f; p.bassMult = 1.02f; p.highDamp = 0.38f;
            p.sizzleDrive = 0.45f; p.airShimmer = 0.64f;
            p.lowCutHz = 85.0f; p.toneTiltDb = 0.0f; p.highCutHz = 15800.0f; p.bloom = 0.78f;
            p.preDelayMs = 24.0f; p.duck = 0.22f; p.stereoWidth = 1.22f; p.mix = 0.44f;
            add("08. Velvet Bloom Gold Synth Pad", PresetCategory::Gold240, p);
        }

        // --- Category 3: SIZZLE / VON KARMAN NONLINEAR ---
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.preampModel = 1;
            p.sizeScale = 1.00f; p.thicknessScale = 0.72f; p.tensionScale = 0.85f;
            p.decayTime = 3.10f; p.bassMult = 0.90f; p.highDamp = 0.32f;
            p.sizzleDrive = 1.65f; p.airShimmer = 0.74f;
            p.lowCutHz = 110.0f; p.toneTiltDb = 1.4f; p.highCutHz = 17800.0f; p.bloom = 0.06f;
            p.preDelayMs = 12.0f; p.stereoWidth = 1.15f; p.mix = 0.38f;
            add("09. Teppanyaki Hot Iron Sizzle", PresetCategory::SizzleNL, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true; p.preampModel = 1;
            p.sizeScale = 1.35f; p.thicknessScale = 0.58f; p.tensionScale = 0.48f;
            p.decayTime = 5.20f; p.bassMult = 1.30f; p.highDamp = 0.35f;
            p.sizzleDrive = 2.35f; p.airShimmer = 0.82f;
            p.lowCutHz = 65.0f; p.toneTiltDb = 1.0f; p.highCutHz = 18200.0f; p.bloom = 0.15f;
            p.driverX = 0.46f; p.driverY = 0.48f;
            p.preDelayMs = 6.0f; p.stereoWidth = 1.25f; p.mix = 0.45f;
            add("10. Von Karman Thunder Sheet", PresetCategory::SizzleNL, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.preampModel = 2; // 162 FET
            p.sizeScale = 0.92f; p.thicknessScale = 0.68f; p.tensionScale = 1.25f;
            p.decayTime = 1.80f; p.bassMult = 0.55f; p.highDamp = 0.24f;
            p.sizzleDrive = 1.85f; p.airShimmer = 0.78f;
            p.lowCutHz = 190.0f; p.toneTiltDb = 2.2f; p.highCutHz = 18500.0f; p.bloom = 0.0f;
            p.preDelayMs = 14.0f; p.stereoWidth = 1.12f; p.mix = 0.36f;
            add("11. Crispy Tofu Snare Splash", PresetCategory::SizzleNL, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.trueStereo = true; p.preampModel = 0;
            p.sizeScale = 1.10f; p.thicknessScale = 0.75f; p.tensionScale = 0.80f;
            p.decayTime = 3.40f; p.bassMult = 1.00f; p.highDamp = 0.38f;
            p.sizzleDrive = 1.55f; p.airShimmer = 0.76f;
            p.lowCutHz = 105.0f; p.toneTiltDb = 1.0f; p.highCutHz = 18000.0f; p.bloom = 0.18f;
            p.preDelayMs = 15.0f; p.stereoWidth = 1.18f; p.mix = 0.40f;
            add("12. Boiling Gold Leaf Shimmer", PresetCategory::SizzleNL, p);
        }

        // --- Category 4: DRUM / TIGHT ---
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.preampModel = 2; // 1967 162 FET Snare Snap
            p.sizeScale = 0.94f; p.thicknessScale = 0.96f; p.tensionScale = 1.35f;
            p.decayTime = 1.35f; p.bassMult = 0.42f; p.highDamp = 0.36f;
            p.sizzleDrive = 0.72f; p.airShimmer = 0.60f;
            p.lowCutHz = 180.0f; p.toneTiltDb = 1.6f; p.highCutHz = 15800.0f; p.bloom = 0.0f;
            p.preDelayMs = 11.0f; p.duck = 0.20f; p.stereoWidth = 1.08f; p.mix = 0.34f;
            add("13. 1967 162 FET Snare Snap", PresetCategory::DrumTight, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.preampModel = 1;
            p.sizeScale = 0.95f; p.thicknessScale = 1.05f; p.tensionScale = 1.20f;
            p.decayTime = 1.05f; p.bassMult = 0.65f; p.highDamp = 0.50f;
            p.sizzleDrive = 0.55f; p.airShimmer = 0.48f;
            p.lowCutHz = 155.0f; p.toneTiltDb = 0.0f; p.highCutHz = 13200.0f; p.bloom = 0.04f;
            p.preDelayMs = 10.0f; p.stereoWidth = 1.05f; p.mix = 0.33f;
            add("14. Tight Felt Snare Plate", PresetCategory::DrumTight, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 3; p.trueStereo = true; p.preampModel = 1;
            p.sizeScale = 0.78f; p.thicknessScale = 1.15f; p.tensionScale = 1.30f;
            p.decayTime = 0.62f; p.bassMult = 0.58f; p.highDamp = 0.56f;
            p.sizzleDrive = 0.40f; p.airShimmer = 0.36f;
            p.lowCutHz = 145.0f; p.toneTiltDb = -1.0f; p.highCutHz = 10800.0f; p.bloom = 0.0f;
            p.preDelayMs = 4.0f; p.stereoWidth = 1.00f; p.mix = 0.29f;
            add("15. 1970s Dry Drum Booth", PresetCategory::DrumTight, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 2; p.preampModel = 2;
            p.sizeScale = 0.88f; p.thicknessScale = 0.90f; p.tensionScale = 2.10f;
            p.decayTime = 1.30f; p.bassMult = 0.50f; p.highDamp = 0.30f;
            p.sizzleDrive = 0.65f; p.airShimmer = 0.66f;
            p.lowCutHz = 165.0f; p.toneTiltDb = 1.3f; p.highCutHz = 17200.0f; p.bloom = 0.0f;
            p.preDelaySync = true; p.preDelayDiv = 4; // 1/16 slapback
            p.stereoWidth = 1.14f; p.mix = 0.31f;
            add("16. Tempo Slapback Whip (1/16)", PresetCategory::DrumTight, p);
        }

        // --- Category 5: EXOTIC ALLOYS, AMBIENT 20s & AUX ---
        {
            TeppanyakiParameters p;
            p.alloy = 2; p.trueStereo = true; p.preampModel = 0;
            p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.45f;
            p.decayTime = 3.40f; p.bassMult = 0.88f; p.highDamp = 0.26f;
            p.sizzleDrive = 0.50f; p.airShimmer = 0.82f;
            p.lowCutHz = 115.0f; p.toneTiltDb = 1.8f; p.highCutHz = 19200.0f; p.bloom = 0.10f;
            p.preDelayMs = 18.0f; p.stereoWidth = 1.16f; p.mix = 0.36f;
            add("17. Aerospace Titanium Whip", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 2; p.trueStereo = true; p.preampModel = 0;
            p.sizeScale = 1.38f; p.thicknessScale = 0.85f; p.tensionScale = 1.10f;
            p.decayTime = 16.50f; p.bassMult = 1.15f; p.highDamp = 0.22f;
            p.sizzleDrive = 0.38f; p.airShimmer = 0.86f;
            p.lowCutHz = 120.0f; p.toneTiltDb = 1.2f; p.highCutHz = 18500.0f; p.bloom = 0.88f;
            p.preDelayMs = 38.0f; p.duck = 0.32f; p.stereoWidth = 1.28f; p.mix = 0.44f;
            add("18. 16s Cryo Shimmer Horizon", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 3; p.preampModel = 1;
            p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.00f;
            p.decayTime = 2.95f; p.bassMult = 1.12f; p.highDamp = 0.56f;
            p.sizzleDrive = 0.85f; p.airShimmer = 0.46f;
            p.lowCutHz = 95.0f; p.toneTiltDb = -1.6f; p.highCutHz = 11500.0f; p.bloom = 0.16f;
            p.preDelayMs = 14.0f; p.stereoWidth = 1.08f; p.mix = 0.36f;
            add("19. Smoked Phosphor Bronze", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 2; p.preampModel = 2;
            p.sizeScale = 0.54f; p.thicknessScale = 0.78f; p.tensionScale = 2.20f;
            p.decayTime = 1.25f; p.bassMult = 0.52f; p.highDamp = 0.28f;
            p.sizzleDrive = 0.75f; p.airShimmer = 0.72f;
            p.lowCutHz = 150.0f; p.toneTiltDb = 1.5f; p.highCutHz = 18000.0f; p.bloom = 0.0f;
            p.driverX = 0.29f; p.driverY = 0.38f;
            p.pickupLX = 0.77f; p.pickupLY = 0.68f; p.pickupRX = 0.64f; p.pickupRY = 0.24f;
            p.preDelayMs = 5.0f; p.stereoWidth = 1.22f; p.mix = 0.34f;
            add("20. Micro Titanium Postcard", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 3; p.trueStereo = true; p.preampModel = 1;
            p.sizeScale = 1.45f; p.thicknessScale = 1.12f; p.tensionScale = 0.75f;
            p.decayTime = 8.50f; p.bassMult = 1.55f; p.highDamp = 0.48f;
            p.sizzleDrive = 1.25f; p.airShimmer = 0.60f;
            p.lowCutHz = 65.0f; p.toneTiltDb = -0.8f; p.highCutHz = 14200.0f; p.bloom = 0.45f;
            p.preDelayMs = 28.0f; p.stereoWidth = 1.24f; p.mix = 0.43f;
            add("21. Giant Bronze Gong Hall", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true; p.preampModel = 0;
            p.sizeScale = 1.42f; p.thicknessScale = 0.82f; p.tensionScale = 0.95f;
            p.decayTime = 20.00f; p.bassMult = 0.80f; p.highDamp = 0.30f;
            p.sizzleDrive = 0.30f; p.airShimmer = 0.78f;
            p.lowCutHz = 140.0f; p.toneTiltDb = 0.6f; p.highCutHz = 16500.0f; p.bloom = 0.92f;
            p.preDelayMs = 45.0f; p.duck = 0.45f; p.stereoWidth = 1.30f; p.mix = 0.45f;
            add("22. 20s Infinite Nebula Plate", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 0; p.trueStereo = true; p.preampModel = 1;
            p.sizeScale = 1.00f; p.thicknessScale = 1.00f; p.tensionScale = 1.00f;
            p.decayTime = 3.05f; p.bassMult = 0.88f; p.highDamp = 0.45f;
            p.sizzleDrive = 0.28f; p.airShimmer = 0.54f;
            p.lowCutHz = 135.0f; p.toneTiltDb = 0.3f; p.highCutHz = 15000.0f; p.bloom = 0.14f;
            p.preDelayMs = 18.0f; p.stereoWidth = 1.06f; p.mix = 1.00f;
            add("23. Aux Send 140 V54 (100% Wet)", PresetCategory::Exotic, p);
        }
        {
            TeppanyakiParameters p;
            p.alloy = 1; p.trueStereo = true; p.preampModel = 2;
            p.sizeScale = 1.04f; p.thicknessScale = 0.95f; p.tensionScale = 1.10f;
            p.decayTime = 2.45f; p.bassMult = 0.65f; p.highDamp = 0.38f;
            p.sizzleDrive = 0.24f; p.airShimmer = 0.60f;
            p.lowCutHz = 150.0f; p.toneTiltDb = 0.8f; p.highCutHz = 16500.0f; p.bloom = 0.18f;
            p.preDelayMs = 14.0f; p.stereoWidth = 1.12f; p.mix = 1.00f;
            add("24. Aux Send 240 Gold (100% Wet)", PresetCategory::Exotic, p);
        }

        return list;
    }();

    return kPresets;
}

} // namespace TeppanyakiDSP
