#pragma once

#include <vector>
#include <string>

namespace FluxHarpAudio
{

struct FluxHarpPreset
{
    std::string name;
    int   model;            // 0..11 (0=IronFork..7=GlassCeleste, 8=ElectricGrand, 9=CrystalFmFlux, 10=KalimbaTine, 11=MagneticBow)
    int   pickupModel;      // 0=AutoMatched, 1=AlnicoCoil, 2=DynoFet, 3=ElectroComb150V, 4=TubeTriodeComb, 5=OpticalShutter, 6=PiezoBridge
    int   velCurve;         // 0=Light, 1=Natural, 2=Heavy, 3=DelicatePP, 4=FirmPunchy
    int   reedSeed;         // 1..9999 Deterministic 88-Reed Randomness Seed
    int   reedStyle;        // 0=BalancedVintage, 1=QuirkyBoutique, 2=RoadWornSuitcase, 3=HarmonicPure
    float pickupDistance;   // 0..1 (0=0.4mm Close Bark, 1=3.0mm Wide Clean)
    float pickupSymmetry;   // 0..1 (0=Hollow Octave 2f, 1=Deep Fundamental 1f)
    float coilInductance;   // 0..1 (Warmth / HF Roll-off)
    float chimeLevel;       // 0..1 (Upper metallic overtone chime level)
    float bellDecay;        // 0..1 (Independent upper overtone/bell decay: 10ms .. 6.0s)
    float inharmonicity;    // 0..1 (0=Pure Integer Harmonics, 0.5=Natural Model, 1.0=Stretched Bell)
    float strikePosition;   // 0..1 (0=Root Bridge Bite, 0.5=Classic, 1.0=Center Node Hollow)
    float keyWoodLevel;     // 0..1 (Key-on wooden keystick & harp thud)
    float hammerHardness;   // 0..1 (Soft Felt .. Hard 90-Durometer Tip)
    float unevenness;       // 0..1 (Per-reed seeded variance amount)
    float strikeJitter;     // 0..1 (Per-strike organic round-robin micro-variation)
    float tonebarSustain;   // 0..1 (Held decay duration)
    float releaseTime;      // 0..1 (Key-off damper release time: 8ms .. 2.2s)
    float bloomThreshold;   // 0..1 (Thin-at-light-touch -> Full-body emergence)
    float damperNoiseLevel; // 0..1 (Key-off damper brush & sympathetic harp halo)
    float micLevel;         // 0..1 (External Acoustic Piano Microphone blend)
    float micMovements;     // 0..1 (Physical key/felt/hammer/pedal movement sound in mic)
    float micAir;           // 0..1 (Faint unamplified acoustic reed/tine singing in mic)
    float micTone;          // -1..1 (-1=Under-Lid Warm Wood, +1=Open-Lid Condenser Air)
    bool  micStereo;        // false=Mono Center Cardioid, true=Stereo AB Harp Pair
    int   preampModel;      // 0=12AX7 Tube, 1=Studio JFET Clean, 2=Suitcase 2x12 Cab, 3=Vintage Tape & Wow
    float preampDrive;      // 0..1 (Preamp Saturation)
    float phaserMix;        // 0..1 (70s 4-Stage Optical Phaser)
    float bassBoost;        // -1..1 (115 Hz)
    float midEq;            // -1..1 (850 Hz Mid Bite)
    float bellTreble;       // -1..1 (2.8 kHz Bell Treble)
    float vibRateHz;        // 0.2..14 Hz
    float vibDepth;         // 0..1
    float vibStereo;        // 0..1 (0=Mono Tremolo, 1=Suitcase Lamp Stereo Pan)
    float chorusMix;        // 0..1 (Analog BBD Stereo Chorus)
    float roomMix;          // 0..1 (Studio Spring / Room)
    float stereoWidth;      // 0..1.5 (1.0=Natural Stereo, 0.0=Mono, 1.5=Wide)
    float masterTrimDb;     // ALWAYS 0.0 dB per AGENTS.md Unity Trim Rule
};

inline const std::vector<FluxHarpPreset>& getFactoryPresets()
{
    static const std::vector<FluxHarpPreset> presets = {
        {
            "01. 1973 Stage Fork (Classic Warm DI)",
            0, 0, 1, 1973, 0,
            0.55f, 0.38f, 0.66f, 0.50f, 0.38f, 0.50f, 0.50f,
            0.62f, 0.36f, 0.48f, 0.24f, 0.62f, 0.22f, 0.52f, 0.58f,
            0.00f, 0.50f, 0.50f, 0.0f, true,
            0, 0.12f, 0.00f, 0.22f, 0.00f, -0.12f,
            3.6f, 0.22f, 0.90f, 0.00f, 0.18f, 1.00f, 0.0f
        },
        {
            "02. Suitcase 88 Speaker Cab & Lamp Pan",
            0, 1, 1, 1976, 0,
            0.64f, 0.46f, 0.68f, 0.48f, 0.36f, 0.50f, 0.50f,
            0.52f, 0.30f, 0.42f, 0.20f, 0.74f, 0.26f, 0.54f, 0.52f,
            0.14f, 0.45f, 0.55f, -0.15f, true,
            2, 0.24f, 0.00f, 0.28f, 0.04f, -0.04f,
            4.4f, 0.56f, 1.00f, 0.00f, 0.24f, 1.15f, 0.0f
        },
        {
            "03. Studio Mic + DI Stage 73 (Stereo Pair)",
            0, 1, 1, 2480, 1,
            0.56f, 0.40f, 0.62f, 0.56f, 0.42f, 0.50f, 0.50f,
            0.66f, 0.40f, 0.52f, 0.28f, 0.66f, 0.24f, 0.52f, 0.62f,
            0.46f, 0.68f, 0.74f, 0.25f, true,
            0, 0.14f, 0.00f, 0.20f, 0.04f, 0.05f,
            3.4f, 0.18f, 0.90f, 0.00f, 0.22f, 1.10f, 0.0f
        },
        {
            "04. Amber Reed 200A (Tight Funk Damper)",
            2, 0, 1, 2001, 0,
            0.50f, 0.34f, 0.58f, 0.52f, 0.28f, 0.50f, 0.42f,
            0.64f, 0.50f, 0.46f, 0.26f, 0.45f, 0.08f, 0.48f, 0.55f,
            0.00f, 0.50f, 0.50f, 0.0f, false,
            0, 0.20f, 0.00f, 0.12f, 0.14f, -0.04f,
            5.4f, 0.34f, 0.00f, 0.00f, 0.16f, 0.85f, 0.0f
        },
        {
            "05. Living Room 200A + Close Mono Mic",
            2, 3, 1, 3142, 1,
            0.52f, 0.36f, 0.62f, 0.54f, 0.30f, 0.50f, 0.50f,
            0.74f, 0.46f, 0.56f, 0.34f, 0.46f, 0.16f, 0.50f, 0.66f,
            0.48f, 0.78f, 0.66f, -0.20f, false,
            0, 0.18f, 0.00f, 0.14f, 0.10f, -0.06f,
            5.2f, 0.26f, 0.00f, 0.00f, 0.20f, 0.65f, 0.0f
        },
        {
            "06. LA Sunset Bell Dyno (JFET + Chorus)",
            1, 2, 1, 1982, 3,
            0.58f, 0.44f, 0.28f, 0.74f, 0.62f, 0.54f, 0.44f,
            0.42f, 0.68f, 0.28f, 0.16f, 0.78f, 0.30f, 0.44f, 0.44f,
            0.16f, 0.32f, 0.68f, 0.45f, true,
            1, 0.14f, 0.00f, 0.26f, -0.18f, 0.32f,
            3.0f, 0.12f, 0.95f, 0.52f, 0.28f, 1.25f, 0.0f
        },
        {
            "07. Velvet Reed 140B (1964 Tube Triode Comb)",
            3, 4, 1, 1964, 0,
            0.52f, 0.40f, 0.74f, 0.44f, 0.24f, 0.48f, 0.52f,
            0.70f, 0.34f, 0.62f, 0.32f, 0.48f, 0.20f, 0.58f, 0.68f,
            0.24f, 0.62f, 0.50f, -0.30f, false,
            0, 0.28f, 0.00f, 0.25f, 0.08f, -0.20f,
            4.8f, 0.38f, 0.05f, 0.00f, 0.22f, 0.75f, 0.0f
        },
        {
            "08. Sticky Pad Pianet (60s Plucked Reed)",
            5, 3, 0, 1966, 1,
            0.46f, 0.32f, 0.56f, 0.54f, 0.32f, 0.50f, 0.46f,
            0.60f, 0.38f, 0.58f, 0.38f, 0.46f, 0.28f, 0.46f, 0.60f,
            0.34f, 0.68f, 0.58f, -0.10f, false,
            0, 0.22f, 0.00f, 0.16f, 0.18f, 0.04f,
            4.2f, 0.14f, 0.00f, 0.00f, 0.18f, 0.80f, 0.0f
        },
        {
            "09. Optical Shutter Tine (Zero-Drag Silk)",
            0, 5, 1, 5120, 3,
            0.64f, 0.48f, 0.38f, 0.62f, 0.56f, 0.50f, 0.50f,
            0.44f, 0.42f, 0.30f, 0.14f, 0.82f, 0.38f, 0.48f, 0.48f,
            0.22f, 0.38f, 0.72f, 0.35f, true,
            1, 0.08f, 0.00f, 0.20f, -0.08f, 0.16f,
            3.2f, 0.20f, 0.92f, 0.34f, 0.26f, 1.15f, 0.0f
        },
        {
            "10. Tangential Clav-Tine (8ms Staccato Funk)",
            6, 2, 1, 4410, 1,
            0.38f, 0.28f, 0.38f, 0.62f, 0.32f, 0.44f, 0.34f,
            0.56f, 0.68f, 0.44f, 0.30f, 0.42f, 0.02f, 0.42f, 0.52f,
            0.20f, 0.58f, 0.48f, 0.15f, true,
            1, 0.26f, 0.00f, 0.08f, 0.32f, 0.18f,
            5.0f, 0.08f, 0.75f, 0.18f, 0.14f, 1.00f, 0.0f
        },
        {
            "11. Glass Celeste Chamber (Dreamy Alloy)",
            7, 5, 0, 8088, 3,
            0.66f, 0.50f, 0.34f, 0.78f, 0.72f, 0.50f, 0.52f,
            0.48f, 0.44f, 0.36f, 0.18f, 0.84f, 0.64f, 0.46f, 0.54f,
            0.38f, 0.44f, 0.86f, 0.50f, true,
            1, 0.05f, 0.00f, 0.18f, -0.10f, 0.22f,
            2.6f, 0.22f, 1.00f, 0.46f, 0.38f, 1.25f, 0.0f
        },
        {
            "12. Unplugged Midnight Harp (Open-Lid Stereo Mic)",
            0, 1, 1, 6325, 1,
            0.62f, 0.46f, 0.68f, 0.68f, 0.46f, 0.50f, 0.50f,
            0.84f, 0.36f, 0.64f, 0.36f, 0.70f, 0.36f, 0.58f, 0.80f,
            0.86f, 0.85f, 0.94f, 0.40f, true,
            0, 0.05f, 0.00f, 0.32f, 0.00f, 0.10f,
            2.8f, 0.00f, 0.80f, 0.00f, 0.28f, 1.20f, 0.0f
        },
        {
            "13. Felt & Wood ASMR Mechanics (Under-Lid Mono)",
            0, 4, 3, 7190, 0,
            0.70f, 0.54f, 0.82f, 0.38f, 0.14f, 0.45f, 0.62f,
            0.95f, 0.18f, 0.72f, 0.42f, 0.68f, 0.34f, 0.66f, 0.90f,
            0.72f, 0.96f, 0.64f, -0.45f, false,
            0, 0.08f, 0.00f, 0.30f, -0.05f, -0.22f,
            2.4f, 0.12f, 0.50f, 0.00f, 0.26f, 0.40f, 0.0f
        },
        {
            "14. Neo-Soul Chewy Bark (Dry 18ms Bell Tock)",
            0, 1, 1, 2997, 1,
            0.18f, 0.20f, 0.64f, 0.54f, 0.10f, 0.50f, 0.42f,
            0.58f, 0.56f, 0.56f, 0.28f, 0.58f, 0.18f, 0.48f, 0.54f,
            0.18f, 0.52f, 0.44f, 0.0f, true,
            0, 0.38f, 0.00f, 0.18f, 0.24f, -0.04f,
            4.5f, 0.16f, 0.75f, 0.00f, 0.15f, 1.00f, 0.0f
        },
        {
            "15. Dual Flux Studio Billet (Coil + Comb)",
            4, 0, 1, 3650, 0,
            0.54f, 0.36f, 0.54f, 0.58f, 0.42f, 0.50f, 0.50f,
            0.58f, 0.46f, 0.48f, 0.22f, 0.66f, 0.28f, 0.48f, 0.56f,
            0.22f, 0.48f, 0.58f, 0.20f, true,
            1, 0.16f, 0.00f, 0.18f, 0.06f, 0.08f,
            4.0f, 0.28f, 0.85f, 0.24f, 0.22f, 1.15f, 0.0f
        },
        {
            "16. Piezo Harp Bridge & Tine Hybrid",
            0, 6, 1, 5814, 1,
            0.50f, 0.36f, 0.46f, 0.64f, 0.44f, 0.52f, 0.36f,
            0.72f, 0.50f, 0.52f, 0.30f, 0.64f, 0.26f, 0.46f, 0.64f,
            0.36f, 0.66f, 0.72f, 0.15f, true,
            0, 0.14f, 0.00f, 0.24f, 0.08f, 0.12f,
            3.6f, 0.18f, 0.85f, 0.16f, 0.24f, 1.05f, 0.0f
        },
        {
            "17. Road-Worn 1969 Silver Top (Touring Seed)",
            0, 1, 1, 1969, 2,
            0.44f, 0.28f, 0.70f, 0.48f, 0.32f, 0.52f, 0.48f,
            0.80f, 0.40f, 0.90f, 0.55f, 0.54f, 0.32f, 0.58f, 0.78f,
            0.32f, 0.72f, 0.52f, -0.25f, false,
            2, 0.28f, 0.00f, 0.18f, 0.12f, -0.10f,
            3.5f, 0.26f, 0.65f, 0.00f, 0.20f, 0.85f, 0.0f
        },
        {
            "18. Warm Jazz Ballad (Half-Damped Soft Release)",
            0, 1, 2, 1959, 0,
            0.66f, 0.56f, 0.74f, 0.42f, 0.36f, 0.48f, 0.58f,
            0.50f, 0.24f, 0.40f, 0.20f, 0.78f, 0.62f, 0.52f, 0.50f,
            0.26f, 0.48f, 0.62f, 0.10f, true,
            0, 0.10f, 0.00f, 0.26f, -0.06f, -0.10f,
            2.8f, 0.18f, 0.92f, 0.32f, 0.26f, 1.10f, 0.0f
        },
        {
            "19. Wurli Crunch Amp (Driven 2x12 Cab)",
            2, 3, 0, 1974, 2,
            0.28f, 0.26f, 0.54f, 0.56f, 0.26f, 0.50f, 0.36f,
            0.62f, 0.62f, 0.54f, 0.36f, 0.44f, 0.12f, 0.40f, 0.54f,
            0.22f, 0.56f, 0.46f, -0.15f, false,
            2, 0.56f, 0.00f, 0.14f, 0.30f, 0.12f,
            5.6f, 0.24f, 0.00f, 0.00f, 0.18f, 0.75f, 0.0f
        },
        {
            "20. Lo-Fi Tape Cassette Keys (Mono Vintage)",
            3, 4, 0, 8842, 2,
            0.56f, 0.44f, 0.86f, 0.32f, 0.16f, 0.46f, 0.56f,
            0.78f, 0.26f, 0.86f, 0.62f, 0.50f, 0.42f, 0.54f, 0.74f,
            0.44f, 0.76f, 0.54f, -0.55f, false,
            3, 0.36f, 0.00f, 0.16f, 0.14f, -0.32f,
            1.8f, 0.24f, 0.20f, 0.38f, 0.24f, 0.20f, 0.0f
        },
        {
            "21. Crystalline Music Box Celeste (2.5s Bell Tail)",
            7, 6, 0, 9012, 3,
            0.58f, 0.42f, 0.24f, 0.84f, 0.86f, 0.54f, 0.44f,
            0.52f, 0.58f, 0.34f, 0.16f, 0.80f, 0.74f, 0.40f, 0.56f,
            0.52f, 0.46f, 0.92f, 0.60f, true,
            1, 0.06f, 0.00f, 0.14f, -0.12f, 0.28f,
            3.2f, 0.16f, 1.00f, 0.40f, 0.36f, 1.30f, 0.0f
        },
        {
            "22. Sticky Pad + Tube Comb Boutique Seed",
            5, 4, 1, 7742, 1,
            0.42f, 0.36f, 0.62f, 0.48f, 0.34f, 0.50f, 0.48f,
            0.64f, 0.36f, 0.74f, 0.40f, 0.54f, 0.30f, 0.48f, 0.62f,
            0.30f, 0.66f, 0.56f, -0.05f, true,
            0, 0.28f, 0.00f, 0.22f, 0.14f, -0.08f,
            4.0f, 0.44f, 0.95f, 0.16f, 0.22f, 1.05f, 0.0f
        },
        {
            "23. Cinematic Floating Release Pad (1.9s Tail)",
            1, 5, 0, 6174, 3,
            0.70f, 0.52f, 0.48f, 0.68f, 0.78f, 0.50f, 0.52f,
            0.38f, 0.30f, 0.38f, 0.22f, 0.95f, 0.96f, 0.46f, 0.42f,
            0.34f, 0.36f, 0.84f, 0.45f, true,
            1, 0.08f, 0.24f, 0.24f, -0.10f, 0.18f,
            2.2f, 0.30f, 1.00f, 0.64f, 0.54f, 1.40f, 0.0f
        },
        {
            "24. Tight Pocket Clav-Rhodes (10ms Snap Release)",
            0, 2, 1, 3310, 1,
            0.26f, 0.28f, 0.42f, 0.62f, 0.24f, 0.48f, 0.24f,
            0.54f, 0.64f, 0.44f, 0.25f, 0.55f, 0.04f, 0.42f, 0.48f,
            0.16f, 0.55f, 0.42f, 0.10f, true,
            1, 0.22f, 0.00f, 0.10f, 0.26f, 0.14f,
            4.8f, 0.10f, 0.80f, 0.12f, 0.12f, 1.00f, 0.0f
        },
        {
            "25. Suitcase 73 Twin-12 Overdrive Growl",
            0, 1, 0, 1975, 2,
            0.22f, 0.32f, 0.56f, 0.54f, 0.30f, 0.50f, 0.42f,
            0.66f, 0.54f, 0.66f, 0.36f, 0.64f, 0.22f, 0.46f, 0.58f,
            0.24f, 0.60f, 0.50f, -0.20f, true,
            2, 0.62f, 0.00f, 0.24f, 0.22f, 0.06f,
            4.6f, 0.48f, 1.00f, 0.00f, 0.20f, 1.15f, 0.0f
        },
        {
            "26. Half-Pedal Nocturne (Singing 750ms Release)",
            0, 5, 3, 5505, 0,
            0.66f, 0.52f, 0.64f, 0.56f, 0.52f, 0.50f, 0.54f,
            0.60f, 0.28f, 0.48f, 0.26f, 0.84f, 0.80f, 0.56f, 0.46f,
            0.54f, 0.52f, 0.88f, 0.30f, true,
            0, 0.08f, 0.00f, 0.24f, -0.06f, 0.04f,
            2.4f, 0.16f, 0.90f, 0.28f, 0.34f, 1.20f, 0.0f
        },
        {
            "27. Vintage Mono Broadcast Reed (0% Width)",
            2, 4, 1, 1968, 0,
            0.44f, 0.38f, 0.66f, 0.46f, 0.28f, 0.50f, 0.50f,
            0.70f, 0.44f, 0.62f, 0.34f, 0.48f, 0.18f, 0.50f, 0.62f,
            0.36f, 0.70f, 0.58f, -0.25f, false,
            2, 0.32f, 0.00f, 0.18f, 0.16f, -0.08f,
            5.0f, 0.30f, 0.00f, 0.00f, 0.16f, 0.00f, 0.0f
        },
        {
            "28. Blueprint Calibration Reference (Zero Drift)",
            0, 1, 1, 4096, 3,
            0.60f, 0.40f, 0.58f, 0.50f, 0.38f, 0.50f, 0.50f,
            0.40f, 0.42f, 0.04f, 0.00f, 0.65f, 0.20f, 0.42f, 0.40f,
            0.00f, 0.50f, 0.50f, 0.0f, true,
            0, 0.08f, 0.00f, 0.12f, 0.00f, 0.00f,
            4.0f, 0.20f, 0.85f, 0.00f, 0.15f, 1.00f, 0.0f
        },
        {
            "29. 1981 Electric Grand CP-80 (Harmonic Wire)",
            8, 6, 1, 1981, 3,
            0.52f, 0.46f, 0.32f, 0.66f, 0.68f, 0.50f, 0.34f,
            0.48f, 0.62f, 0.26f, 0.16f, 0.82f, 0.26f, 0.44f, 0.50f,
            0.20f, 0.44f, 0.62f, 0.30f, true,
            1, 0.18f, 0.00f, 0.16f, 0.14f, 0.24f,
            3.2f, 0.00f, 0.90f, 0.58f, 0.28f, 1.28f, 0.0f
        },
        {
            "30. DX Crystal FM-Flux Tine (3.2s Bell Shimmer)",
            9, 2, 1, 1984, 3,
            0.62f, 0.48f, 0.22f, 0.78f, 0.90f, 0.48f, 0.42f,
            0.34f, 0.72f, 0.20f, 0.12f, 0.80f, 0.48f, 0.46f, 0.40f,
            0.14f, 0.28f, 0.72f, 0.55f, true,
            1, 0.12f, 0.00f, 0.22f, -0.16f, 0.34f,
            2.8f, 0.14f, 1.00f, 0.62f, 0.38f, 1.35f, 0.0f
        },
        {
            "31. Kalimba Wood Gourd & Mbira Buzz Ring",
            10, 6, 1, 2026, 1,
            0.48f, 0.54f, 0.42f, 0.70f, 0.52f, 0.54f, 0.38f,
            0.56f, 0.58f, 0.56f, 0.34f, 0.52f, 0.44f, 0.44f, 0.48f,
            0.48f, 0.64f, 0.82f, -0.10f, true,
            0, 0.14f, 0.00f, 0.24f, 0.10f, 0.14f,
            3.0f, 0.00f, 0.80f, 0.08f, 0.32f, 1.15f, 0.0f
        },
        {
            "32. E-Flux Infinite Magnetic Bow Pad",
            11, 5, 1, 7777, 3,
            0.66f, 0.56f, 0.44f, 0.64f, 0.84f, 0.24f, 0.54f,
            0.30f, 0.28f, 0.34f, 0.20f, 0.92f, 0.88f, 0.50f, 0.40f,
            0.28f, 0.32f, 0.78f, 0.35f, true,
            1, 0.10f, 0.38f, 0.22f, -0.06f, 0.18f,
            2.1f, 0.24f, 1.00f, 0.56f, 0.52f, 1.40f, 0.0f
        },
        {
            "33. 1974 Small-Stone Optical Phaser Suitcase",
            0, 1, 1, 1974, 0,
            0.46f, 0.40f, 0.56f, 0.56f, 0.42f, 0.50f, 0.48f,
            0.56f, 0.44f, 0.50f, 0.26f, 0.72f, 0.30f, 0.50f, 0.54f,
            0.18f, 0.48f, 0.56f, 0.05f, true,
            2, 0.28f, 0.78f, 0.24f, 0.08f, 0.08f,
            3.8f, 0.34f, 1.00f, 0.00f, 0.26f, 1.20f, 0.0f
        },
        {
            "34. Hollow Clarinet Reed (Center-Node Pure Harm)",
            2, 5, 1, 4320, 1,
            0.54f, 0.78f, 0.52f, 0.60f, 0.48f, 0.00f, 0.96f,
            0.58f, 0.38f, 0.44f, 0.26f, 0.64f, 0.24f, 0.50f, 0.54f,
            0.26f, 0.54f, 0.64f, -0.15f, true,
            0, 0.16f, 0.22f, 0.18f, 0.14f, -0.04f,
            4.2f, 0.20f, 0.85f, 0.20f, 0.22f, 1.05f, 0.0f
        },
        {
            "35. Tubular Gamelan Bell Harp (4.5s Stretched Bell)",
            7, 2, 1, 9600, 1,
            0.60f, 0.40f, 0.28f, 0.82f, 0.95f, 0.96f, 0.26f,
            0.46f, 0.70f, 0.48f, 0.24f, 0.34f, 0.76f, 0.44f, 0.52f,
            0.42f, 0.44f, 0.90f, 0.50f, true,
            1, 0.10f, 0.00f, 0.14f, -0.10f, 0.28f,
            2.5f, 0.14f, 1.00f, 0.34f, 0.44f, 1.32f, 0.0f
        },
        {
            "36. Warped Tape Wow & Woody Tock (14ms Bell)",
            3, 4, 1, 6809, 2,
            0.48f, 0.52f, 0.78f, 0.48f, 0.06f, 0.36f, 0.64f,
            0.82f, 0.28f, 0.78f, 0.54f, 0.56f, 0.38f, 0.54f, 0.72f,
            0.46f, 0.78f, 0.52f, -0.45f, true,
            3, 0.58f, 0.28f, 0.22f, 0.12f, -0.24f,
            1.6f, 0.18f, 0.60f, 0.26f, 0.28f, 0.85f, 0.0f
        }
    };

    return presets;
}

} // namespace FluxHarpAudio
