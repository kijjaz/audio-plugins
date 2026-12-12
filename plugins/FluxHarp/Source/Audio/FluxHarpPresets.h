#pragma once

#include <vector>
#include <string>

namespace FluxHarpAudio
{

struct FluxHarpPreset
{
    std::string name;
    int   model;            // 0..15 (16 Resonator Models)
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
    int   inharmAlgo       = 0;     // 0=ModelBeam, 1=StiffWire, 2=FreeBar, 3=Gamelan, 4=OctaveStack, 5=OddHollow135
    float pmMix            = 0.00f; // 0..1 (Parallel 2-Op Phase-Modulation Tone/Bell Mix)
    int   pmRatio          = 4;     // 0=1:1, 1=1:2, 2=1:3, 3=1:4, 4=1:7, 5=1:11, 6=1:14, 7=1:3.5
    float pmIndex          = 0.48f; // 0..1 (PM Bite / Modulation Depth)
    float velToLevel       = 1.00f; // 0..1 (Velocity -> Note Level)
    float velToTone        = 1.00f; // 0..1 (Velocity -> Bloom, Bark & PM Bite)
    float velToBell        = 1.00f; // 0..1 (Velocity -> Bell Chime & Upper Overtones)
    float velToAction      = 1.00f; // 0..1 (Velocity -> Key-On Action Mechanics)
};

inline const std::vector<FluxHarpPreset>& getFactoryPresets()
{
    static const std::vector<FluxHarpPreset> presets = {
        // =====================================================================
        // CATEGORY 1: [TINE] -- Cantilever Tine & Tonebar Electric Pianos (01-12)
        // =====================================================================
        {
            "01. [TINE] 1973 Stage Fork (Classic Warm DI)",
            0, 0, 1, 1973, 0,
            0.55f, 0.38f, 0.66f, 0.50f, 0.38f, 0.50f, 0.50f,
            0.62f, 0.36f, 0.48f, 0.24f, 0.62f, 0.22f, 0.52f, 0.58f,
            0.00f, 0.50f, 0.50f, 0.0f, true,
            0, 0.12f, 0.00f, 0.22f, 0.00f, -0.12f,
            3.6f, 0.22f, 0.90f, 0.00f, 0.18f, 1.00f, 0.0f
        },
        {
            "02. [TINE] Suitcase 88 Speaker Cab & Lamp Pan",
            0, 1, 1, 1976, 0,
            0.64f, 0.46f, 0.68f, 0.48f, 0.36f, 0.50f, 0.50f,
            0.52f, 0.30f, 0.42f, 0.20f, 0.74f, 0.26f, 0.54f, 0.52f,
            0.14f, 0.45f, 0.55f, -0.15f, true,
            2, 0.24f, 0.00f, 0.28f, 0.04f, -0.04f,
            4.4f, 0.56f, 1.00f, 0.00f, 0.24f, 1.15f, 0.0f
        },
        {
            "03. [TINE] Studio Mic + DI Stage 73 (Stereo)",
            0, 1, 1, 2480, 1,
            0.56f, 0.40f, 0.62f, 0.56f, 0.42f, 0.50f, 0.50f,
            0.66f, 0.40f, 0.52f, 0.28f, 0.66f, 0.24f, 0.52f, 0.62f,
            0.46f, 0.68f, 0.74f, 0.25f, true,
            0, 0.14f, 0.00f, 0.20f, 0.04f, 0.05f,
            3.4f, 0.18f, 0.90f, 0.00f, 0.22f, 1.10f, 0.0f
        },
        {
            "04. [TINE] LA Sunset Bell Dyno (JFET + Chorus)",
            1, 2, 1, 1982, 3,
            0.58f, 0.44f, 0.28f, 0.74f, 0.62f, 0.54f, 0.44f,
            0.42f, 0.68f, 0.28f, 0.16f, 0.78f, 0.30f, 0.44f, 0.44f,
            0.16f, 0.32f, 0.68f, 0.45f, true,
            1, 0.14f, 0.00f, 0.26f, -0.18f, 0.32f,
            3.0f, 0.12f, 0.95f, 0.52f, 0.28f, 1.25f, 0.0f
        },
        {
            "05. [TINE] Neo-Soul Chewy Bark (18ms Dry Tock)",
            0, 1, 1, 2997, 1,
            0.18f, 0.20f, 0.64f, 0.54f, 0.10f, 0.50f, 0.42f,
            0.58f, 0.56f, 0.56f, 0.28f, 0.58f, 0.18f, 0.48f, 0.54f,
            0.18f, 0.52f, 0.44f, 0.0f, true,
            0, 0.38f, 0.00f, 0.18f, 0.24f, -0.04f,
            4.5f, 0.16f, 0.75f, 0.00f, 0.15f, 1.00f, 0.0f
        },
        {
            "06. [TINE] 1974 Small-Stone Optical Phaser",
            0, 1, 1, 1974, 0,
            0.46f, 0.40f, 0.56f, 0.56f, 0.42f, 0.50f, 0.48f,
            0.56f, 0.44f, 0.50f, 0.26f, 0.72f, 0.30f, 0.50f, 0.54f,
            0.18f, 0.48f, 0.56f, 0.05f, true,
            2, 0.28f, 0.78f, 0.24f, 0.08f, 0.08f,
            3.8f, 0.34f, 1.00f, 0.00f, 0.26f, 1.20f, 0.0f
        },
        {
            "07. [TINE] Optical Shutter Tine (Zero-Drag Silk)",
            0, 5, 1, 5120, 3,
            0.64f, 0.48f, 0.38f, 0.62f, 0.56f, 0.50f, 0.50f,
            0.44f, 0.42f, 0.30f, 0.14f, 0.82f, 0.38f, 0.48f, 0.48f,
            0.22f, 0.38f, 0.72f, 0.35f, true,
            1, 0.08f, 0.00f, 0.20f, -0.08f, 0.16f,
            3.2f, 0.20f, 0.92f, 0.34f, 0.26f, 1.15f, 0.0f
        },
        {
            "08. [TINE] Dual Flux Studio Billet (Coil + Comb)",
            4, 0, 1, 3650, 0,
            0.54f, 0.36f, 0.54f, 0.58f, 0.42f, 0.50f, 0.50f,
            0.58f, 0.46f, 0.48f, 0.22f, 0.66f, 0.28f, 0.48f, 0.56f,
            0.22f, 0.48f, 0.58f, 0.20f, true,
            1, 0.16f, 0.00f, 0.18f, 0.06f, 0.08f,
            4.0f, 0.28f, 0.85f, 0.24f, 0.22f, 1.15f, 0.0f
        },
        {
            "09. [TINE] Piezo Harp Bridge & Tine Hybrid",
            0, 6, 1, 5814, 1,
            0.50f, 0.36f, 0.46f, 0.64f, 0.44f, 0.52f, 0.36f,
            0.72f, 0.50f, 0.52f, 0.30f, 0.64f, 0.26f, 0.46f, 0.64f,
            0.36f, 0.66f, 0.72f, 0.15f, true,
            0, 0.14f, 0.00f, 0.24f, 0.08f, 0.12f,
            3.6f, 0.18f, 0.85f, 0.16f, 0.24f, 1.05f, 0.0f
        },
        {
            "10. [TINE] Warm Jazz Ballad (Half-Damped Release)",
            0, 1, 2, 1959, 0,
            0.66f, 0.56f, 0.74f, 0.42f, 0.36f, 0.48f, 0.58f,
            0.50f, 0.24f, 0.40f, 0.20f, 0.78f, 0.62f, 0.52f, 0.50f,
            0.26f, 0.48f, 0.62f, 0.10f, true,
            0, 0.10f, 0.00f, 0.26f, -0.06f, -0.10f,
            2.8f, 0.18f, 0.92f, 0.32f, 0.26f, 1.10f, 0.0f
        },
        {
            "11. [TINE] Road-Worn 1969 Silver Top (Tour Seed)",
            0, 1, 1, 1969, 2,
            0.44f, 0.28f, 0.70f, 0.48f, 0.32f, 0.52f, 0.48f,
            0.80f, 0.40f, 0.90f, 0.55f, 0.54f, 0.32f, 0.58f, 0.78f,
            0.32f, 0.72f, 0.52f, -0.25f, false,
            2, 0.28f, 0.00f, 0.18f, 0.12f, -0.10f,
            3.5f, 0.26f, 0.65f, 0.00f, 0.20f, 0.85f, 0.0f
        },
        {
            "12. [TINE] Suitcase 73 Twin-12 Overdrive Growl",
            0, 1, 0, 1975, 2,
            0.22f, 0.32f, 0.56f, 0.54f, 0.30f, 0.50f, 0.42f,
            0.66f, 0.54f, 0.66f, 0.36f, 0.64f, 0.22f, 0.46f, 0.58f,
            0.24f, 0.60f, 0.50f, -0.20f, true,
            2, 0.62f, 0.00f, 0.24f, 0.22f, 0.06f,
            4.6f, 0.48f, 1.00f, 0.00f, 0.20f, 1.15f, 0.0f
        },

        // =====================================================================
        // CATEGORY 2: [REED] -- Flat Soldered Steel Reeds (13-20)
        // =====================================================================
        {
            "13. [REED] Amber Reed 200A (Tight Funk Damper)",
            2, 0, 1, 2001, 0,
            0.50f, 0.34f, 0.58f, 0.52f, 0.28f, 0.50f, 0.42f,
            0.64f, 0.50f, 0.46f, 0.26f, 0.45f, 0.08f, 0.48f, 0.55f,
            0.00f, 0.50f, 0.50f, 0.0f, false,
            0, 0.20f, 0.00f, 0.12f, 0.14f, -0.04f,
            5.4f, 0.34f, 0.00f, 0.00f, 0.16f, 0.85f, 0.0f
        },
        {
            "14. [REED] Living Room 200A + Close Mono Mic",
            2, 3, 1, 3142, 1,
            0.52f, 0.36f, 0.62f, 0.54f, 0.30f, 0.50f, 0.50f,
            0.74f, 0.46f, 0.56f, 0.34f, 0.46f, 0.16f, 0.50f, 0.66f,
            0.48f, 0.78f, 0.66f, -0.20f, false,
            0, 0.18f, 0.00f, 0.14f, 0.10f, -0.06f,
            5.2f, 0.26f, 0.00f, 0.00f, 0.20f, 0.65f, 0.0f
        },
        {
            "15. [REED] Velvet Reed 140B (1964 Tube Triode)",
            3, 4, 1, 1964, 0,
            0.52f, 0.40f, 0.74f, 0.44f, 0.24f, 0.48f, 0.52f,
            0.70f, 0.34f, 0.62f, 0.32f, 0.48f, 0.20f, 0.58f, 0.68f,
            0.24f, 0.62f, 0.50f, -0.30f, false,
            0, 0.28f, 0.00f, 0.25f, 0.08f, -0.20f,
            4.8f, 0.38f, 0.05f, 0.00f, 0.22f, 0.75f, 0.0f
        },
        {
            "16. [REED] Wurli Crunch Amp (Driven 2x12 Cab)",
            2, 3, 0, 1974, 2,
            0.28f, 0.26f, 0.54f, 0.56f, 0.26f, 0.50f, 0.36f,
            0.62f, 0.62f, 0.54f, 0.36f, 0.44f, 0.12f, 0.40f, 0.54f,
            0.22f, 0.56f, 0.46f, -0.15f, false,
            2, 0.56f, 0.00f, 0.14f, 0.30f, 0.12f,
            5.6f, 0.24f, 0.00f, 0.00f, 0.18f, 0.75f, 0.0f
        },
        {
            "17. [REED] Hollow Clarinet Reed (Odd 1:3:5 Node)",
            2, 5, 1, 4320, 1,
            0.54f, 0.78f, 0.52f, 0.60f, 0.48f, 0.00f, 0.96f,
            0.58f, 0.38f, 0.44f, 0.26f, 0.64f, 0.24f, 0.50f, 0.54f,
            0.26f, 0.54f, 0.64f, -0.15f, true,
            0, 0.16f, 0.22f, 0.18f, 0.14f, -0.04f,
            4.2f, 0.20f, 0.85f, 0.20f, 0.22f, 1.05f, 0.0f,
            5, 0.00f, 2, 0.40f, 1.00f, 1.00f, 0.90f, 1.00f
        },
        {
            "18. [REED] Vintage Mono Broadcast Reed (0% Width)",
            2, 4, 1, 1968, 0,
            0.44f, 0.38f, 0.66f, 0.46f, 0.28f, 0.50f, 0.50f,
            0.70f, 0.44f, 0.62f, 0.34f, 0.48f, 0.18f, 0.50f, 0.62f,
            0.36f, 0.70f, 0.58f, -0.25f, false,
            2, 0.32f, 0.00f, 0.18f, 0.16f, -0.08f,
            5.0f, 0.30f, 0.00f, 0.00f, 0.16f, 0.00f, 0.0f
        },
        {
            "19. [REED] Soul Ballad 200A + Octave PM Halo",
            2, 3, 1, 2244, 0,
            0.52f, 0.44f, 0.58f, 0.54f, 0.46f, 0.48f, 0.48f,
            0.58f, 0.42f, 0.42f, 0.22f, 0.58f, 0.28f, 0.48f, 0.54f,
            0.24f, 0.54f, 0.64f, 0.10f, true,
            0, 0.18f, 0.00f, 0.18f, 0.08f, 0.06f,
            4.4f, 0.24f, 0.85f, 0.26f, 0.24f, 1.10f, 0.0f,
            0, 0.28f, 1, 0.44f, 1.00f, 0.92f, 0.90f, 1.00f
        },
        {
            "20. [REED] Fixed-Level Organ Reed (Low Vel->Lvl)",
            3, 5, 1, 1685, 3,
            0.58f, 0.52f, 0.50f, 0.62f, 0.58f, 0.50f, 0.52f,
            0.46f, 0.38f, 0.26f, 0.12f, 0.86f, 0.22f, 0.42f, 0.48f,
            0.18f, 0.42f, 0.56f, 0.05f, true,
            0, 0.16f, 0.32f, 0.20f, 0.06f, 0.04f,
            5.8f, 0.32f, 0.90f, 0.28f, 0.26f, 1.15f, 0.0f,
            4, 0.34f, 0, 0.42f, 0.18f, 0.40f, 0.50f, 0.55f
        },

        // =====================================================================
        // CATEGORY 3: [WIRE / CLAV] -- Struck Strings, CP-80 & Clavinet (21-27)
        // =====================================================================
        {
            "21. [WIRE] 1981 Electric Grand CP-80 (Piezo Wire)",
            8, 6, 1, 1981, 3,
            0.52f, 0.46f, 0.32f, 0.66f, 0.68f, 0.50f, 0.34f,
            0.48f, 0.62f, 0.26f, 0.16f, 0.82f, 0.26f, 0.44f, 0.50f,
            0.20f, 0.44f, 0.62f, 0.30f, true,
            1, 0.18f, 0.00f, 0.16f, 0.14f, 0.24f,
            3.2f, 0.00f, 0.90f, 0.58f, 0.28f, 1.28f, 0.0f,
            1, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f
        },
        {
            "22. [WIRE] 80s Stadium CP-80 + DX Bell Stack",
            8, 6, 1, 1986, 3,
            0.56f, 0.48f, 0.28f, 0.70f, 0.74f, 0.45f, 0.38f,
            0.40f, 0.64f, 0.22f, 0.14f, 0.84f, 0.34f, 0.44f, 0.46f,
            0.16f, 0.36f, 0.66f, 0.40f, true,
            1, 0.14f, 0.00f, 0.20f, -0.06f, 0.28f,
            2.8f, 0.08f, 0.95f, 0.62f, 0.34f, 1.32f, 0.0f,
            1, 0.36f, 4, 0.54f, 1.00f, 0.95f, 1.00f, 0.90f
        },
        {
            "23. [WIRE] Intimate Felt Wire Piano (Stereo Mic)",
            8, 6, 3, 2718, 0,
            0.66f, 0.62f, 0.74f, 0.42f, 0.46f, 0.35f, 0.56f,
            0.76f, 0.22f, 0.48f, 0.28f, 0.80f, 0.42f, 0.54f, 0.68f,
            0.54f, 0.74f, 0.82f, -0.15f, true,
            0, 0.08f, 0.00f, 0.26f, -0.04f, -0.10f,
            2.4f, 0.00f, 0.80f, 0.14f, 0.30f, 1.18f, 0.0f,
            1, 0.00f, 1, 0.30f, 1.00f, 1.00f, 0.85f, 1.00f
        },
        {
            "24. [CLAV] Funky D6 Clavinet String (Bridge Snap)",
            14, 1, 1, 1972, 1,
            0.42f, 0.30f, 0.40f, 0.64f, 0.36f, 0.38f, 0.28f,
            0.56f, 0.70f, 0.40f, 0.28f, 0.48f, 0.02f, 0.48f, 0.54f,
            0.18f, 0.60f, 0.48f, 0.15f, true,
            1, 0.22f, 0.00f, 0.06f, 0.26f, 0.14f,
            4.8f, 0.00f, 0.70f, 0.00f, 0.12f, 0.95f, 0.0f,
            1, 0.00f, 2, 0.45f, 0.85f, 1.00f, 0.92f, 0.88f
        },
        {
            "25. [CLAV] Mutron Phaser D6 Clavinet",
            14, 2, 1, 1977, 1,
            0.40f, 0.30f, 0.40f, 0.64f, 0.38f, 0.40f, 0.26f,
            0.54f, 0.68f, 0.44f, 0.26f, 0.50f, 0.04f, 0.48f, 0.50f,
            0.14f, 0.56f, 0.44f, 0.12f, true,
            2, 0.32f, 0.84f, 0.10f, 0.24f, 0.14f,
            5.2f, 0.00f, 0.90f, 0.00f, 0.16f, 1.15f, 0.0f,
            1, 0.00f, 2, 0.45f, 0.85f, 1.00f, 0.92f, 0.88f
        },
        {
            "26. [CLAV] Tangential Clav-Tine (8ms Staccato)",
            6, 2, 1, 4410, 1,
            0.38f, 0.28f, 0.38f, 0.62f, 0.32f, 0.44f, 0.34f,
            0.56f, 0.68f, 0.44f, 0.30f, 0.42f, 0.02f, 0.42f, 0.52f,
            0.20f, 0.58f, 0.48f, 0.15f, true,
            1, 0.26f, 0.00f, 0.08f, 0.32f, 0.18f,
            5.0f, 0.08f, 0.75f, 0.18f, 0.14f, 1.00f, 0.0f
        },
        {
            "27. [CLAV] Tight Pocket Clav-Rhodes Hybrid",
            0, 2, 1, 3310, 1,
            0.26f, 0.28f, 0.42f, 0.62f, 0.24f, 0.48f, 0.24f,
            0.54f, 0.64f, 0.44f, 0.25f, 0.55f, 0.04f, 0.42f, 0.48f,
            0.16f, 0.55f, 0.42f, 0.10f, true,
            1, 0.22f, 0.00f, 0.10f, 0.26f, 0.14f,
            4.8f, 0.10f, 0.80f, 0.12f, 0.12f, 1.00f, 0.0f
        },

        // =====================================================================
        // CATEGORY 4: [FM / PM BELL] -- Phase-Modulation Hybrids & Pure PM (28-36)
        // =====================================================================
        {
            "28. [FM/PM] Classic 1983 Full Tines (1:14 PM)",
            9, 2, 1, 1983, 3,
            0.62f, 0.48f, 0.24f, 0.74f, 0.76f, 0.50f, 0.44f,
            0.30f, 0.66f, 0.18f, 0.10f, 0.80f, 0.42f, 0.46f, 0.38f,
            0.08f, 0.24f, 0.64f, 0.50f, true,
            1, 0.10f, 0.00f, 0.22f, -0.14f, 0.30f,
            2.9f, 0.12f, 1.00f, 0.58f, 0.34f, 1.32f, 0.0f,
            0, 0.76f, 6, 0.58f, 1.00f, 1.00f, 1.00f, 0.85f
        },
        {
            "29. [FM/PM] Pure Phase-Mod Crystal EP (100% PM 1:7)",
            0, 5, 1, 1985, 3,
            0.64f, 0.52f, 0.26f, 0.70f, 0.72f, 0.50f, 0.50f,
            0.22f, 0.60f, 0.16f, 0.08f, 0.82f, 0.38f, 0.48f, 0.34f,
            0.00f, 0.20f, 0.40f, 0.35f, true,
            1, 0.08f, 0.00f, 0.20f, -0.10f, 0.24f,
            3.1f, 0.14f, 0.95f, 0.52f, 0.32f, 1.30f, 0.0f,
            0, 1.00f, 4, 0.60f, 1.00f, 1.00f, 1.00f, 0.70f
        },
        {
            "30. [FM/PM] LA Studio Stage 73 + DX Bell Stack",
            0, 2, 1, 1987, 0,
            0.54f, 0.42f, 0.44f, 0.64f, 0.64f, 0.50f, 0.48f,
            0.50f, 0.48f, 0.38f, 0.20f, 0.74f, 0.32f, 0.48f, 0.48f,
            0.20f, 0.44f, 0.68f, 0.35f, true,
            1, 0.14f, 0.00f, 0.24f, -0.06f, 0.22f,
            3.3f, 0.18f, 0.95f, 0.48f, 0.28f, 1.25f, 0.0f,
            0, 0.46f, 4, 0.54f, 1.00f, 1.00f, 1.00f, 1.00f
        },
        {
            "31. [FM/PM] DX Crystal FM-Flux Tine (3.2s Shimmer)",
            9, 2, 1, 1984, 3,
            0.62f, 0.48f, 0.22f, 0.78f, 0.90f, 0.48f, 0.42f,
            0.34f, 0.72f, 0.20f, 0.12f, 0.80f, 0.48f, 0.46f, 0.40f,
            0.14f, 0.28f, 0.72f, 0.55f, true,
            1, 0.12f, 0.00f, 0.22f, -0.16f, 0.34f,
            2.8f, 0.14f, 1.00f, 0.62f, 0.38f, 1.35f, 0.0f,
            0, 0.32f, 5, 0.52f, 1.00f, 1.00f, 1.00f, 0.90f
        },
        {
            "32. [FM/PM] Glassy 1:4 Double-Octave PM Celeste",
            7, 5, 0, 4040, 3,
            0.66f, 0.52f, 0.30f, 0.76f, 0.78f, 0.50f, 0.50f,
            0.36f, 0.50f, 0.28f, 0.14f, 0.84f, 0.60f, 0.44f, 0.46f,
            0.24f, 0.36f, 0.80f, 0.45f, true,
            1, 0.06f, 0.00f, 0.18f, -0.08f, 0.24f,
            2.6f, 0.18f, 1.00f, 0.44f, 0.38f, 1.28f, 0.0f,
            4, 0.64f, 3, 0.56f, 1.00f, 0.95f, 1.00f, 0.85f
        },
        {
            "33. [FM/PM] Woody 1:3 Hollow Square-PM Keys",
            2, 5, 1, 3133, 1,
            0.52f, 0.66f, 0.48f, 0.58f, 0.44f, 0.05f, 0.86f,
            0.52f, 0.44f, 0.40f, 0.22f, 0.60f, 0.22f, 0.48f, 0.50f,
            0.18f, 0.48f, 0.56f, 0.0f, true,
            0, 0.18f, 0.18f, 0.16f, 0.12f, 0.02f,
            4.2f, 0.22f, 0.85f, 0.24f, 0.22f, 1.08f, 0.0f,
            5, 0.68f, 2, 0.52f, 1.00f, 1.00f, 0.90f, 0.95f
        },
        {
            "34. [FM/PM] Warm 1:1 Phase-Mod Jazz Organ",
            4, 5, 1, 1979, 3,
            0.60f, 0.56f, 0.52f, 0.52f, 0.64f, 0.00f, 0.54f,
            0.36f, 0.36f, 0.24f, 0.10f, 0.88f, 0.18f, 0.42f, 0.42f,
            0.12f, 0.34f, 0.50f, 0.0f, true,
            0, 0.22f, 0.46f, 0.24f, 0.08f, 0.04f,
            6.2f, 0.36f, 0.95f, 0.32f, 0.26f, 1.18f, 0.0f,
            0, 0.82f, 0, 0.46f, 0.22f, 0.44f, 0.50f, 0.50f
        },
        {
            "35. [FM/PM] Tubular 1:3.5 Metallic Gong Harp",
            7, 2, 1, 9600, 1,
            0.60f, 0.40f, 0.28f, 0.82f, 0.95f, 0.92f, 0.26f,
            0.46f, 0.70f, 0.48f, 0.24f, 0.44f, 0.76f, 0.44f, 0.52f,
            0.42f, 0.44f, 0.90f, 0.50f, true,
            1, 0.10f, 0.00f, 0.14f, -0.10f, 0.28f,
            2.5f, 0.14f, 1.00f, 0.34f, 0.44f, 1.32f, 0.0f,
            3, 0.58f, 7, 0.62f, 1.00f, 1.00f, 1.00f, 0.95f
        },
        {
            "36. [FM/PM] Sparkling 1:11 Ice-Bell Tine",
            1, 2, 1, 8811, 3,
            0.60f, 0.44f, 0.24f, 0.80f, 0.84f, 0.56f, 0.40f,
            0.38f, 0.68f, 0.26f, 0.14f, 0.78f, 0.54f, 0.46f, 0.44f,
            0.22f, 0.32f, 0.78f, 0.50f, true,
            1, 0.08f, 0.00f, 0.18f, -0.12f, 0.32f,
            3.0f, 0.16f, 1.00f, 0.48f, 0.36f, 1.30f, 0.0f,
            2, 0.56f, 5, 0.54f, 1.00f, 1.00f, 1.00f, 0.90f
        },

        // =====================================================================
        // CATEGORY 5: [MALLET / PLUCK] -- Vibe, Marimba, Celeste & Pluck (37-44)
        // =====================================================================
        {
            "37. [MALLET] Jazz Club Vibraphone (Motor Vane)",
            12, 5, 1, 1961, 3,
            0.64f, 0.54f, 0.40f, 0.72f, 0.74f, 0.50f, 0.50f,
            0.44f, 0.46f, 0.30f, 0.16f, 0.86f, 0.34f, 0.48f, 0.48f,
            0.34f, 0.42f, 0.84f, 0.30f, true,
            0, 0.08f, 0.00f, 0.22f, -0.06f, 0.14f,
            3.4f, 0.14f, 0.95f, 0.20f, 0.32f, 1.22f, 0.0f,
            4, 0.00f, 3, 0.42f, 1.00f, 1.00f, 1.00f, 0.90f
        },
        {
            "38. [MALLET] Dreamy Vibraphone + PM Glass Halo",
            12, 5, 0, 6280, 3,
            0.66f, 0.56f, 0.36f, 0.76f, 0.84f, 0.50f, 0.52f,
            0.38f, 0.42f, 0.28f, 0.14f, 0.90f, 0.68f, 0.46f, 0.44f,
            0.30f, 0.38f, 0.86f, 0.40f, true,
            1, 0.06f, 0.18f, 0.20f, -0.08f, 0.20f,
            2.6f, 0.18f, 1.00f, 0.42f, 0.42f, 1.32f, 0.0f,
            4, 0.34f, 3, 0.48f, 1.00f, 0.95f, 1.00f, 0.85f
        },
        {
            "39. [MALLET] Honduras Rosewood Marimba (Deep Tube)",
            13, 6, 1, 2048, 1,
            0.52f, 0.62f, 0.54f, 0.64f, 0.22f, 0.50f, 0.52f,
            0.64f, 0.48f, 0.44f, 0.26f, 0.38f, 0.32f, 0.46f, 0.52f,
            0.46f, 0.62f, 0.78f, -0.20f, true,
            0, 0.12f, 0.00f, 0.28f, 0.08f, 0.06f,
            3.0f, 0.00f, 0.80f, 0.06f, 0.30f, 1.18f, 0.0f,
            0, 0.00f, 2, 0.35f, 1.00f, 1.00f, 1.00f, 1.00f
        },
        {
            "40. [MALLET] Balinese Gamelan Bronze Plate",
            7, 6, 1, 5150, 1,
            0.54f, 0.42f, 0.32f, 0.84f, 0.92f, 0.64f, 0.34f,
            0.52f, 0.64f, 0.58f, 0.28f, 0.72f, 0.72f, 0.44f, 0.54f,
            0.44f, 0.50f, 0.88f, 0.35f, true,
            0, 0.12f, 0.00f, 0.18f, 0.04f, 0.22f,
            2.4f, 0.10f, 0.95f, 0.22f, 0.42f, 1.26f, 0.0f,
            3, 0.22f, 7, 0.50f, 1.00f, 1.00f, 1.00f, 1.00f
        },
        {
            "41. [MALLET] Glass Celeste Chamber (Dreamy Alloy)",
            7, 5, 0, 8088, 3,
            0.66f, 0.50f, 0.34f, 0.78f, 0.72f, 0.50f, 0.52f,
            0.48f, 0.44f, 0.36f, 0.18f, 0.84f, 0.64f, 0.46f, 0.54f,
            0.38f, 0.44f, 0.86f, 0.50f, true,
            1, 0.05f, 0.00f, 0.18f, -0.10f, 0.22f,
            2.6f, 0.22f, 1.00f, 0.46f, 0.38f, 1.25f, 0.0f
        },
        {
            "42. [MALLET] Crystalline Music Box (2.5s Chime)",
            7, 6, 0, 9012, 3,
            0.58f, 0.42f, 0.24f, 0.84f, 0.86f, 0.62f, 0.44f,
            0.52f, 0.58f, 0.34f, 0.16f, 0.80f, 0.74f, 0.40f, 0.56f,
            0.52f, 0.46f, 0.92f, 0.60f, true,
            1, 0.06f, 0.00f, 0.14f, -0.12f, 0.28f,
            3.2f, 0.16f, 1.00f, 0.40f, 0.36f, 1.30f, 0.0f,
            2, 0.00f, 6, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f
        },
        {
            "43. [PLUCK] Kalimba Wood Gourd & Mbira Buzz",
            10, 6, 1, 2026, 1,
            0.48f, 0.54f, 0.42f, 0.70f, 0.52f, 0.54f, 0.38f,
            0.56f, 0.58f, 0.56f, 0.34f, 0.52f, 0.44f, 0.44f, 0.48f,
            0.48f, 0.64f, 0.82f, -0.10f, true,
            0, 0.14f, 0.00f, 0.24f, 0.10f, 0.14f,
            3.0f, 0.00f, 0.80f, 0.08f, 0.32f, 1.15f, 0.0f
        },
        {
            "44. [PLUCK] Sticky Pad Pianet (60s Plucked Reed)",
            5, 3, 0, 1966, 1,
            0.46f, 0.32f, 0.56f, 0.54f, 0.32f, 0.50f, 0.46f,
            0.60f, 0.38f, 0.58f, 0.38f, 0.46f, 0.28f, 0.46f, 0.60f,
            0.34f, 0.68f, 0.58f, -0.10f, false,
            0, 0.22f, 0.00f, 0.16f, 0.18f, 0.04f,
            4.2f, 0.14f, 0.00f, 0.00f, 0.18f, 0.80f, 0.0f
        },

        // =====================================================================
        // CATEGORY 6: [BOW / GLASS] -- Singing Glass Harmonica & Bow Pads (45-48)
        // =====================================================================
        {
            "45. [GLASS] Franklin Singing Glass Harmonica",
            15, 5, 1, 1761, 3,
            0.68f, 0.58f, 0.38f, 0.70f, 0.88f, 0.00f, 0.52f,
            0.22f, 0.30f, 0.24f, 0.14f, 0.94f, 0.86f, 0.48f, 0.36f,
            0.28f, 0.22f, 0.86f, 0.50f, true,
            1, 0.06f, 0.16f, 0.18f, -0.06f, 0.22f,
            2.3f, 0.20f, 1.00f, 0.52f, 0.48f, 1.38f, 0.0f,
            0, 0.00f, 3, 0.40f, 1.00f, 1.00f, 1.00f, 0.70f
        },
        {
            "46. [GLASS] Celestial Glass Bowls + 1:4 PM Halo",
            15, 5, 0, 7470, 3,
            0.68f, 0.56f, 0.34f, 0.74f, 0.90f, 0.04f, 0.50f,
            0.20f, 0.34f, 0.26f, 0.14f, 0.95f, 0.92f, 0.46f, 0.34f,
            0.26f, 0.20f, 0.88f, 0.55f, true,
            1, 0.06f, 0.24f, 0.18f, -0.08f, 0.26f,
            2.1f, 0.24f, 1.00f, 0.58f, 0.52f, 1.42f, 0.0f,
            0, 0.38f, 3, 0.46f, 1.00f, 0.95f, 1.00f, 0.65f
        },
        {
            "47. [BOW] E-Flux Infinite Magnetic Bow Pad",
            11, 5, 1, 7777, 3,
            0.66f, 0.56f, 0.44f, 0.64f, 0.84f, 0.24f, 0.54f,
            0.30f, 0.28f, 0.34f, 0.20f, 0.92f, 0.88f, 0.50f, 0.40f,
            0.28f, 0.32f, 0.78f, 0.35f, true,
            1, 0.10f, 0.38f, 0.22f, -0.06f, 0.18f,
            2.1f, 0.24f, 1.00f, 0.56f, 0.52f, 1.40f, 0.0f
        },
        {
            "48. [BOW] Cinematic Floating Release Pad (1.9s)",
            1, 5, 0, 6174, 3,
            0.70f, 0.52f, 0.48f, 0.68f, 0.78f, 0.50f, 0.52f,
            0.38f, 0.30f, 0.38f, 0.22f, 0.95f, 0.96f, 0.46f, 0.42f,
            0.34f, 0.36f, 0.84f, 0.45f, true,
            1, 0.08f, 0.24f, 0.24f, -0.10f, 0.18f,
            2.2f, 0.30f, 1.00f, 0.64f, 0.54f, 1.40f, 0.0f
        },

        // =====================================================================
        // CATEGORY 7: [MIC / LO-FI] -- Room Mic, ASMR, Tape Wow & Reference (49-52)
        // =====================================================================
        {
            "49. [MIC] Unplugged Midnight Harp (Stereo Mic)",
            0, 1, 1, 6325, 1,
            0.62f, 0.46f, 0.68f, 0.68f, 0.46f, 0.50f, 0.50f,
            0.84f, 0.36f, 0.64f, 0.36f, 0.70f, 0.36f, 0.58f, 0.80f,
            0.86f, 0.85f, 0.94f, 0.40f, true,
            0, 0.05f, 0.00f, 0.32f, 0.00f, 0.10f,
            2.8f, 0.00f, 0.80f, 0.00f, 0.28f, 1.20f, 0.0f
        },
        {
            "50. [MIC] Felt & Wood ASMR Mechanics (Mono Mic)",
            0, 4, 3, 7190, 0,
            0.70f, 0.54f, 0.82f, 0.38f, 0.14f, 0.45f, 0.62f,
            0.95f, 0.18f, 0.72f, 0.42f, 0.68f, 0.34f, 0.66f, 0.90f,
            0.72f, 0.96f, 0.64f, -0.45f, false,
            0, 0.08f, 0.00f, 0.30f, -0.05f, -0.22f,
            2.4f, 0.12f, 0.50f, 0.00f, 0.26f, 0.40f, 0.0f
        },
        {
            "51. [LO-FI] Warped Tape Cassette Keys & Wow",
            3, 4, 1, 6809, 2,
            0.48f, 0.52f, 0.78f, 0.48f, 0.06f, 0.36f, 0.64f,
            0.82f, 0.28f, 0.78f, 0.54f, 0.56f, 0.38f, 0.54f, 0.72f,
            0.46f, 0.78f, 0.52f, -0.45f, true,
            3, 0.58f, 0.28f, 0.22f, 0.12f, -0.24f,
            1.6f, 0.18f, 0.60f, 0.26f, 0.28f, 0.85f, 0.0f
        },
        {
            "52. [REF] Blueprint Calibration Reference (0% Drift)",
            0, 1, 1, 4096, 3,
            0.60f, 0.40f, 0.58f, 0.50f, 0.38f, 0.50f, 0.50f,
            0.40f, 0.42f, 0.04f, 0.00f, 0.65f, 0.20f, 0.42f, 0.40f,
            0.00f, 0.50f, 0.50f, 0.0f, true,
            0, 0.08f, 0.00f, 0.12f, 0.00f, 0.00f,
            4.0f, 0.20f, 0.85f, 0.00f, 0.15f, 1.00f, 0.0f
        }
    };

    return presets;
}

} // namespace FluxHarpAudio
