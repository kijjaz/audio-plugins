#pragma once

#include <vector>
#include <string>

namespace FluxHarpAudio
{

struct FluxHarpPreset
{
    std::string name;
    int   model;            // 0=IronFork, 1=BellDyno, 2=AmberReed, 3=VelvetReed, 4=DualFlux, 5=StickyPad, 6=ClavTine, 7=GlassCeleste
    int   pickupModel;      // 0=AutoMatched, 1=AlnicoCoil, 2=DynoFet, 3=ElectroComb150V, 4=TubeTriodeComb, 5=OpticalShutter, 6=PiezoBridge
    int   velCurve;         // 0=Light, 1=Natural, 2=Heavy
    float pickupDistance;   // 0..1 (0=Close Bark, 1=Wide Clean)
    float pickupSymmetry;   // 0..1 (0=Centered Octave, 1=Deep Fundamental)
    float coilInductance;   // 0..1 (Warmth / HF Damping)
    float chimeLevel;       // 0..1 (Upper metallic overtone chime)
    float keyWoodLevel;     // 0..1 (Pine Keystick & Harp Rail Thud)
    float hammerHardness;   // 0..1 (Soft Felt .. Hard 90-Durometer Tip)
    float unevenness;       // 0..1 (Per-key wood mass, gap, & tuning drift)
    float tonebarSustain;   // 0..1 (Decay duration)
    float bloomThreshold;   // 0..1 (Thin-at-light-touch -> Full-body emergence)
    float damperNoiseLevel; // 0..1 (Sympathetic Harp Coupling & Damper Release)
    float micLevel;         // 0..1 (External Acoustic Piano Microphone blend)
    float micMovements;     // 0..1 (Physical key/felt/hammer/pedal movement sound in mic)
    float micAir;           // 0..1 (Faint unamplified acoustic reed/tine singing in mic)
    bool  micStereo;        // false=Mono Center Cardioid, true=Stereo AB Harp Pair
    float preampDrive;      // 0..1 (Tube Preamp Saturation)
    float bassBoost;        // -1..1 (115 Hz)
    float midEq;            // -1..1 (850 Hz Mid Bark)
    float bellTreble;       // -1..1 (2.8 kHz Bell Air)
    float vibRateHz;        // 0.2..14 Hz
    float vibDepth;         // 0..1
    float vibStereo;        // 0..1 (0=Mono Tremolo, 1=Suitcase Lamp Stereo Pan)
    float chorusMix;        // 0..1 (Analog BBD Stereo Chorus)
    float roomMix;          // 0..1 (Studio Spring / Room)
    float masterTrimDb;     // ALWAYS 0.0 dB per AGENTS.md Unity Trim Rule
};

inline const std::vector<FluxHarpPreset>& getFactoryPresets()
{
    static const std::vector<FluxHarpPreset> presets = {
        {
            "01. 1973 Stage Fork (Classic Warm DI)",
            0, 0, 1,        // IronFork + Matched Alnico + Natural Touch
            0.55f, 0.38f, 0.66f, 0.50f,
            0.62f, 0.36f, 0.48f, 0.62f, 0.52f, 0.58f,
            0.00f, 0.50f, 0.50f, true,  // Pure DI
            0.12f, 0.22f, 0.00f, -0.12f,
            3.6f, 0.22f, 0.90f, 0.00f, 0.18f, 0.0f
        },
        {
            "02. Suitcase 88 Lamp Pan & Velvet Tine",
            0, 1, 1,        // IronFork + AlnicoCoil
            0.68f, 0.46f, 0.72f, 0.46f,
            0.52f, 0.28f, 0.42f, 0.74f, 0.54f, 0.52f,
            0.14f, 0.45f, 0.55f, true,  // Subtle stereo harp air
            0.10f, 0.30f, -0.06f, -0.08f,
            4.4f, 0.56f, 1.00f, 0.00f, 0.24f, 0.0f
        },
        {
            "03. Studio Mic + DI Stage 73 (Stereo Pair)",
            0, 1, 1,        // IronFork + AlnicoCoil + Stereo AB Mics
            0.56f, 0.40f, 0.62f, 0.56f,
            0.66f, 0.40f, 0.52f, 0.66f, 0.52f, 0.62f,
            0.46f, 0.68f, 0.74f, true,  // Rich Stereo Condenser Pair + DI
            0.14f, 0.20f, 0.04f, 0.05f,
            3.4f, 0.18f, 0.90f, 0.00f, 0.22f, 0.0f
        },
        {
            "04. Amber Reed 200A (Punchy Electrostatic)",
            2, 0, 1,        // AmberReed + Matched 150V Comb
            0.50f, 0.34f, 0.58f, 0.52f,
            0.64f, 0.50f, 0.46f, 0.45f, 0.48f, 0.55f,
            0.00f, 0.50f, 0.50f, false,
            0.20f, 0.12f, 0.14f, -0.04f,
            5.4f, 0.34f, 0.00f, 0.00f, 0.16f, 0.0f
        },
        {
            "05. Living Room 200A + Close Mono Mic",
            2, 3, 1,        // AmberReed + 150V Comb + Center Mono Mic
            0.52f, 0.36f, 0.62f, 0.54f,
            0.74f, 0.46f, 0.56f, 0.46f, 0.50f, 0.66f,
            0.48f, 0.78f, 0.66f, false, // Authentic Mono Center Cardioid Mic!
            0.18f, 0.14f, 0.10f, -0.06f,
            5.2f, 0.26f, 0.00f, 0.00f, 0.20f, 0.0f
        },
        {
            "06. LA Sunset Bell Dyno (80s FET + Chorus)",
            1, 2, 1,        // BellDyno + DynoFetSplit + Stereo BBD Chorus
            0.58f, 0.44f, 0.28f, 0.74f,
            0.42f, 0.68f, 0.28f, 0.78f, 0.44f, 0.44f,
            0.16f, 0.32f, 0.68f, true,
            0.10f, 0.26f, -0.18f, 0.32f,
            3.0f, 0.12f, 0.95f, 0.52f, 0.28f, 0.0f
        },
        {
            "07. Velvet Reed 140B (1964 Tube Triode Comb)",
            3, 4, 1,        // VelvetReed + TubeTriodeComb
            0.52f, 0.40f, 0.74f, 0.44f,
            0.70f, 0.34f, 0.62f, 0.48f, 0.58f, 0.68f,
            0.24f, 0.62f, 0.50f, false, // Vintage mono room mic warmth
            0.28f, 0.25f, 0.08f, -0.20f,
            4.8f, 0.38f, 0.05f, 0.00f, 0.22f, 0.0f
        },
        {
            "08. Sticky Pad Pianet (60s Plucked Reed)",
            5, 3, 0,        // StickyPad + 150V Comb + Light Touch
            0.46f, 0.32f, 0.56f, 0.54f,
            0.60f, 0.38f, 0.54f, 0.46f, 0.46f, 0.60f,
            0.34f, 0.68f, 0.58f, false, // Mono 60s studio condenser
            0.22f, 0.16f, 0.18f, 0.04f,
            4.2f, 0.14f, 0.00f, 0.00f, 0.18f, 0.0f
        },
        {
            "09. Optical Shutter Tine (Zero-Drag Silk)",
            0, 5, 1,        // IronFork + Optical Beam Shutter
            0.64f, 0.48f, 0.38f, 0.62f,
            0.44f, 0.42f, 0.30f, 0.82f, 0.48f, 0.48f,
            0.22f, 0.38f, 0.72f, true,
            0.06f, 0.20f, -0.08f, 0.16f,
            3.2f, 0.20f, 0.92f, 0.34f, 0.26f, 0.0f
        },
        {
            "10. Tangential Clav-Tine (Funky Bite)",
            6, 2, 1,        // ClavTine + DynoFetSplit
            0.34f, 0.24f, 0.36f, 0.66f,
            0.56f, 0.72f, 0.44f, 0.42f, 0.42f, 0.52f,
            0.20f, 0.58f, 0.48f, true,
            0.26f, 0.08f, 0.32f, 0.18f,
            5.0f, 0.08f, 0.75f, 0.18f, 0.14f, 0.0f
        },
        {
            "11. Glass Celeste Chamber (Dreamy Alloy)",
            7, 5, 0,        // GlassCeleste + OpticalShutter + Light Touch
            0.66f, 0.50f, 0.34f, 0.78f,
            0.48f, 0.44f, 0.36f, 0.84f, 0.46f, 0.54f,
            0.38f, 0.44f, 0.86f, true,
            0.05f, 0.18f, -0.10f, 0.22f,
            2.6f, 0.22f, 1.00f, 0.46f, 0.38f, 0.0f
        },
        {
            "12. Unplugged Midnight Harp (Stereo Mic)",
            0, 1, 1,        // IronFork + High Stereo Acoustic Mic Focus!
            0.62f, 0.46f, 0.68f, 0.68f,
            0.84f, 0.36f, 0.64f, 0.70f, 0.58f, 0.80f,
            0.86f, 0.85f, 0.94f, true,  // Intimate late-night unplugged stereo harp + subtle DI sub!
            0.05f, 0.32f, 0.00f, 0.10f,
            2.8f, 0.00f, 0.80f, 0.00f, 0.28f, 0.0f
        },
        {
            "13. Felt & Wood ASMR Mechanics (Mono Mic)",
            0, 4, 1,        // IronFork + Tube Comb + Close Mono Action Mic
            0.70f, 0.54f, 0.82f, 0.38f,
            0.95f, 0.18f, 0.72f, 0.68f, 0.66f, 0.90f,
            0.72f, 0.96f, 0.64f, false, // Center Mono Close Mic on wooden keys, felt & dampers!
            0.08f, 0.30f, -0.05f, -0.22f,
            2.4f, 0.12f, 0.50f, 0.00f, 0.26f, 0.0f
        },
        {
            "14. Neo-Soul Chewy Bark (Close Pole Growl)",
            0, 1, 1,        // IronFork + Close Alnico Gap + Mid Bark
            0.18f, 0.20f, 0.64f, 0.52f,
            0.58f, 0.56f, 0.56f, 0.58f, 0.48f, 0.54f,
            0.18f, 0.52f, 0.44f, true,
            0.38f, 0.18f, 0.24f, -0.04f,
            4.5f, 0.16f, 0.75f, 0.00f, 0.15f, 0.0f
        },
        {
            "15. Dual Flux Studio Billet (Coil + Comb)",
            4, 0, 1,        // DualFlux + Parallel Coil & Comb
            0.54f, 0.36f, 0.54f, 0.58f,
            0.58f, 0.46f, 0.48f, 0.66f, 0.48f, 0.56f,
            0.22f, 0.48f, 0.58f, true,
            0.16f, 0.18f, 0.06f, 0.08f,
            4.0f, 0.28f, 0.85f, 0.24f, 0.22f, 0.0f
        },
        {
            "16. Piezo Harp Bridge & Tine Hybrid",
            0, 6, 1,        // IronFork + Ceramic Piezo Harp Bridge
            0.50f, 0.36f, 0.46f, 0.64f,
            0.72f, 0.50f, 0.52f, 0.64f, 0.46f, 0.64f,
            0.36f, 0.66f, 0.72f, true,
            0.14f, 0.24f, 0.08f, 0.12f,
            3.6f, 0.18f, 0.85f, 0.16f, 0.24f, 0.0f
        },
        {
            "17. Road-Worn 1969 Silver Top (Vintage Drift)",
            0, 1, 1,        // High 88-key tolerance drift + worn felt + mono mic
            0.44f, 0.28f, 0.70f, 0.48f,
            0.80f, 0.40f, 0.92f, 0.54f, 0.58f, 0.78f,
            0.32f, 0.72f, 0.52f, false,
            0.26f, 0.18f, 0.12f, -0.14f,
            3.5f, 0.26f, 0.65f, 0.00f, 0.20f, 0.0f
        },
        {
            "18. Warm Jazz Ballad (Plush Felt & Chorus)",
            0, 1, 2,        // IronFork + Heavy Dynamic Weighted Touch + Soft Felt
            0.66f, 0.56f, 0.74f, 0.42f,
            0.50f, 0.24f, 0.40f, 0.78f, 0.52f, 0.50f,
            0.26f, 0.48f, 0.62f, true,
            0.10f, 0.26f, -0.06f, -0.10f,
            2.8f, 0.18f, 0.92f, 0.32f, 0.26f, 0.0f
        },
        {
            "19. Wurli Crunch Amp (Driven 200A)",
            2, 3, 0,        // AmberReed + Driven Preamp + Mid Bite + Mono Mic
            0.28f, 0.26f, 0.54f, 0.56f,
            0.62f, 0.62f, 0.52f, 0.44f, 0.40f, 0.54f,
            0.22f, 0.56f, 0.46f, false,
            0.58f, 0.12f, 0.34f, 0.06f,
            5.6f, 0.24f, 0.00f, 0.00f, 0.18f, 0.0f
        },
        {
            "20. Lo-Fi Tape Cassette Keys (Mono Room)",
            3, 4, 0,        // VelvetReed + Tube Comb + Dark Warmth + Chorus Drift + Mono Mic
            0.56f, 0.44f, 0.86f, 0.32f,
            0.78f, 0.26f, 0.84f, 0.50f, 0.54f, 0.74f,
            0.44f, 0.76f, 0.54f, false,
            0.34f, 0.16f, 0.14f, -0.32f,
            1.8f, 0.24f, 0.20f, 0.38f, 0.24f, 0.0f
        },
        {
            "21. Crystalline Music Box Celeste (Stereo Air)",
            7, 6, 0,        // GlassCeleste + Piezo Bridge + Stereo Harp Air Mic
            0.58f, 0.42f, 0.24f, 0.86f,
            0.52f, 0.58f, 0.34f, 0.80f, 0.40f, 0.56f,
            0.52f, 0.46f, 0.92f, true,
            0.06f, 0.14f, -0.12f, 0.28f,
            3.2f, 0.16f, 1.00f, 0.40f, 0.36f, 0.0f
        },
        {
            "22. Sticky Pad + Tube Comb Soul",
            5, 4, 1,        // StickyPad Plucked Reed + 140B Tube Triode Comb + Suitcase Pan
            0.42f, 0.36f, 0.62f, 0.48f,
            0.64f, 0.36f, 0.58f, 0.54f, 0.48f, 0.62f,
            0.30f, 0.66f, 0.56f, true,
            0.28f, 0.22f, 0.14f, -0.08f,
            4.0f, 0.44f, 0.95f, 0.16f, 0.22f, 0.0f
        },
        {
            "23. Cinematic Ambient Flux Pad",
            1, 5, 0,        // BellDyno + Optical Beam + Long 14s Sustain + Deep Chorus & Space
            0.70f, 0.52f, 0.48f, 0.68f,
            0.38f, 0.30f, 0.38f, 0.95f, 0.46f, 0.58f,
            0.34f, 0.36f, 0.84f, true,
            0.08f, 0.24f, -0.10f, 0.18f,
            2.2f, 0.30f, 1.00f, 0.64f, 0.54f, 0.0f
        },
        {
            "24. Blueprint Calibration Reference (Zero Drift)",
            0, 1, 1,        // Laboratory Reference Harp (unevenness = 0.04, pure DI)
            0.60f, 0.40f, 0.58f, 0.50f,
            0.40f, 0.42f, 0.04f, 0.65f, 0.42f, 0.40f,
            0.00f, 0.50f, 0.50f, true,
            0.08f, 0.12f, 0.00f, 0.00f,
            4.0f, 0.20f, 0.85f, 0.00f, 0.15f, 0.0f
        }
    };

    return presets;
}

} // namespace FluxHarpAudio
