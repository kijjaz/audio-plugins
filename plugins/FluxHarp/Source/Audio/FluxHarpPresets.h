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
    float pickupDistance;   // 0..1 (0=0.4mm Close Bark / Active Vibe Fans, 1=3.0mm Wide Clean / Vibe Fans Off)
    float pickupSymmetry;   // 0..1 (0=Hollow 2f / Clav C-D Out-of-Phase, 0.35=Clav Bridge D, 1=Deep 1f / Clav C+D)
    float coilInductance;   // 0..1 (Warmth / HF Roll-off)
    float chimeLevel;       // 0..1 (Upper metallic overtone chime level)
    float bellDecay;        // 0..1 (Independent upper overtone/bell decay: 10ms .. 6.0s)
    float inharmonicity;    // 0..1 (0=Pure Integer Harmonics, 0.5=Natural Model, 1.0=Stretched Bell)
    float strikePosition;   // 0..1 (0=Root Bridge Bite, 0.5=Classic, 1.0=Center Node Hollow)
    float keyWoodLevel;     // 0..1 (Key-on exciter transient: wooden keybed / mallet puff / tangent snap)
    float hammerHardness;   // 0..1 (Soft Felt/Yarn .. Hard 90-Duro/Rattan/Brass Tip)
    float unevenness;       // 0..1 (Per-reed seeded variance amount)
    float strikeJitter;     // 0..1 (Per-strike organic round-robin micro-variation)
    float tonebarSustain;   // 0..1 (Held decay duration)
    float releaseTime;      // 0..1 (Key-off damper release time: 8ms .. 2.2s)
    float bloomThreshold;   // 0..1 (Thin-at-light-touch -> Full-body emergence)
    float damperNoiseLevel; // 0..1 (Key-off damper brush / Clav yarn chk & sympathetic harp halo)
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
    float pmMix            = 0.00f; // 0..1 (Parallel Dual-Branch DX Phase-Modulation Tone/Bell Mix)
    int   pmRatio          = 4;     // 0=1:1, 1=1:2, 2=1:3, 3=1:4, 4=1:7, 5=1:11, 6=1:14, 7=1:3.5
    float pmIndex          = 0.48f; // 0..1 (PM Bite / Modulation Depth)
    float velToLevel       = 1.00f; // 0..1 (Velocity -> Note Level)
    float velToTone        = 1.00f; // 0..1 (Velocity -> Bloom, Bark & PM Bite)
    float velToBell        = 1.00f; // 0..1 (Velocity -> Bell Chime & Upper Overtones)
    float velToAction      = 1.00f; // 0..1 (Velocity -> Key-On Action Mechanics)
    float pedalNoiseLevel  = 0.35f; // 0..1 (Sustain-Pedal Push-Rod Thump & 88-Damper Felt Whoosh)
};

inline const std::vector<FluxHarpPreset>& getFactoryPresets()
{
    static const std::vector<FluxHarpPreset> presets = {
        // =====================================================================
        // CATEGORY 1: [TINE] -- Cantilever Tine & Tonebar Electric Pianos (01-10)
        // =====================================================================
        {
            "01. [TINE] 1973 Stage Fork (Classic Warm DI)",
            0, 0, 1, 1973, 0,
            0.55f, 0.38f, 0.66f, 0.50f, 0.38f, 0.50f, 0.50f,
            0.56f, 0.36f, 0.48f, 0.24f, 0.62f, 0.22f, 0.52f, 0.52f,
            0.00f, 0.50f, 0.50f, 0.0f, true,
            0, 0.12f, 0.00f, 0.22f, 0.00f, -0.10f,
            3.6f, 0.22f, 0.90f, 0.00f, 0.18f, 1.00f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.35f
        },
        {
            "02. [TINE] Suitcase 88 Speaker Cab & Lamp Pan",
            0, 1, 1, 1976, 0,
            0.62f, 0.46f, 0.68f, 0.48f, 0.36f, 0.50f, 0.50f,
            0.48f, 0.30f, 0.42f, 0.20f, 0.74f, 0.26f, 0.54f, 0.48f,
            0.14f, 0.45f, 0.55f, -0.15f, true,
            2, 0.24f, 0.00f, 0.28f, 0.04f, -0.04f,
            4.4f, 0.56f, 1.00f, 0.00f, 0.24f, 1.15f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.38f
        },
        {
            "03. [TINE] Studio Mic + DI Stage 73 (Stereo)",
            0, 1, 1, 2480, 1,
            0.56f, 0.40f, 0.62f, 0.56f, 0.42f, 0.50f, 0.50f,
            0.60f, 0.40f, 0.52f, 0.28f, 0.66f, 0.24f, 0.52f, 0.56f,
            0.46f, 0.64f, 0.74f, 0.25f, true,
            0, 0.14f, 0.00f, 0.20f, 0.04f, 0.05f,
            3.4f, 0.18f, 0.90f, 0.00f, 0.22f, 1.10f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.44f
        },
        {
            "04. [TINE] LA Sunset Bell Dyno (JFET + Chorus)",
            1, 2, 1, 1982, 3,
            0.58f, 0.44f, 0.28f, 0.74f, 0.62f, 0.54f, 0.44f,
            0.38f, 0.68f, 0.28f, 0.16f, 0.78f, 0.30f, 0.44f, 0.40f,
            0.14f, 0.30f, 0.68f, 0.45f, true,
            1, 0.14f, 0.00f, 0.26f, -0.18f, 0.32f,
            3.0f, 0.12f, 0.95f, 0.52f, 0.28f, 1.25f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 0.90f, 0.22f
        },
        {
            "05. [TINE] Neo-Soul Chewy Bark (15ms Dry Tock)",
            0, 1, 1, 2997, 1,
            0.18f, 0.20f, 0.64f, 0.48f, 0.08f, 0.50f, 0.42f,
            0.54f, 0.56f, 0.56f, 0.28f, 0.58f, 0.16f, 0.48f, 0.50f,
            0.16f, 0.48f, 0.44f, 0.0f, true,
            0, 0.38f, 0.00f, 0.18f, 0.24f, -0.04f,
            4.5f, 0.16f, 0.75f, 0.00f, 0.14f, 1.00f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.30f
        },
        {
            "06. [TINE] 1974 Small-Stone Optical Phaser",
            0, 1, 1, 1974, 0,
            0.46f, 0.40f, 0.56f, 0.56f, 0.42f, 0.50f, 0.48f,
            0.50f, 0.44f, 0.50f, 0.26f, 0.72f, 0.30f, 0.50f, 0.50f,
            0.16f, 0.44f, 0.56f, 0.05f, true,
            2, 0.28f, 0.78f, 0.24f, 0.08f, 0.08f,
            3.8f, 0.34f, 1.00f, 0.00f, 0.26f, 1.20f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.32f
        },
        {
            "07. [TINE] Warm Jazz Ballad (Half-Damped Felt)",
            0, 1, 2, 1959, 0,
            0.66f, 0.56f, 0.74f, 0.42f, 0.36f, 0.48f, 0.58f,
            0.46f, 0.24f, 0.40f, 0.20f, 0.78f, 0.62f, 0.52f, 0.48f,
            0.26f, 0.46f, 0.62f, 0.10f, true,
            0, 0.10f, 0.00f, 0.26f, -0.06f, -0.10f,
            2.8f, 0.18f, 0.92f, 0.30f, 0.26f, 1.10f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 0.90f, 0.90f, 0.35f
        },
        {
            "08. [TINE] Chick Bright Fusion Tine (Studio DI)",
            1, 1, 1, 1972, 0,
            0.34f, 0.34f, 0.42f, 0.66f, 0.46f, 0.52f, 0.38f,
            0.48f, 0.62f, 0.36f, 0.22f, 0.68f, 0.20f, 0.46f, 0.46f,
            0.12f, 0.38f, 0.52f, 0.20f, true,
            1, 0.22f, 0.00f, 0.16f, 0.14f, 0.18f,
            4.2f, 0.00f, 0.90f, 0.14f, 0.22f, 1.08f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.28f
        },
        {
            "09. [TINE] Road-Worn 1969 Silver Top (Tour Seed)",
            0, 1, 1, 1969, 2,
            0.44f, 0.28f, 0.70f, 0.48f, 0.32f, 0.52f, 0.48f,
            0.76f, 0.40f, 0.90f, 0.55f, 0.54f, 0.32f, 0.58f, 0.74f,
            0.32f, 0.70f, 0.52f, -0.25f, false,
            2, 0.28f, 0.00f, 0.18f, 0.12f, -0.10f,
            3.5f, 0.26f, 0.65f, 0.00f, 0.20f, 0.85f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.52f
        },
        {
            "10. [TINE] Suitcase 73 Twin-12 Overdrive Growl",
            0, 1, 0, 1975, 2,
            0.22f, 0.32f, 0.56f, 0.54f, 0.30f, 0.50f, 0.42f,
            0.62f, 0.54f, 0.66f, 0.36f, 0.64f, 0.22f, 0.46f, 0.54f,
            0.22f, 0.56f, 0.50f, -0.20f, true,
            2, 0.62f, 0.00f, 0.24f, 0.22f, 0.06f,
            4.6f, 0.48f, 1.00f, 0.00f, 0.20f, 1.15f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.40f
        },

        // =====================================================================
        // CATEGORY 2: [REED] -- Wurlitzer Soldered Reeds & Hohner Pianet (11-17)
        // =====================================================================
        {
            "11. [REED] Supertramp 200A Crisp Reed Bark",
            2, 0, 1, 2001, 0,
            0.38f, 0.36f, 0.56f, 0.22f, 0.14f, 0.50f, 0.38f,
            0.52f, 0.54f, 0.42f, 0.24f, 0.42f, 0.06f, 0.46f, 0.48f,
            0.00f, 0.50f, 0.50f, 0.0f, false,
            0, 0.24f, 0.00f, 0.08f, 0.24f, -0.06f,
            5.5f, 0.36f, 0.00f, 0.00f, 0.16f, 0.85f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 0.85f, 1.00f, 0.28f
        },
        {
            "12. [REED] Living Room 200A + Close Mono Mic",
            2, 3, 1, 3142, 1,
            0.44f, 0.38f, 0.60f, 0.24f, 0.16f, 0.50f, 0.44f,
            0.66f, 0.48f, 0.54f, 0.32f, 0.44f, 0.12f, 0.48f, 0.58f,
            0.46f, 0.74f, 0.64f, -0.20f, false,
            0, 0.20f, 0.00f, 0.12f, 0.18f, -0.08f,
            5.3f, 0.28f, 0.00f, 0.00f, 0.20f, 0.65f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 0.85f, 1.00f, 0.42f
        },
        {
            "13. [REED] 1964 Velvet 140B Tube Triode Reed",
            3, 4, 1, 1964, 0,
            0.46f, 0.42f, 0.72f, 0.18f, 0.14f, 0.48f, 0.48f,
            0.62f, 0.36f, 0.60f, 0.30f, 0.44f, 0.14f, 0.56f, 0.58f,
            0.22f, 0.58f, 0.50f, -0.30f, false,
            0, 0.30f, 0.00f, 0.22f, 0.16f, -0.18f,
            4.9f, 0.38f, 0.00f, 0.00f, 0.20f, 0.75f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 0.80f, 1.00f, 0.36f
        },
        {
            "14. [REED] Ray Soul Wurli Crunch (2x12 Cab)",
            2, 3, 0, 1974, 2,
            0.26f, 0.28f, 0.52f, 0.26f, 0.16f, 0.50f, 0.34f,
            0.56f, 0.62f, 0.52f, 0.34f, 0.42f, 0.08f, 0.40f, 0.50f,
            0.20f, 0.52f, 0.46f, -0.15f, false,
            2, 0.56f, 0.00f, 0.12f, 0.32f, 0.08f,
            5.6f, 0.26f, 0.00f, 0.00f, 0.18f, 0.75f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 0.90f, 1.00f, 0.32f
        },
        {
            "15. [REED] Vintage Mono Broadcast 200A (0% W)",
            2, 4, 1, 1968, 0,
            0.40f, 0.38f, 0.66f, 0.20f, 0.15f, 0.50f, 0.46f,
            0.62f, 0.46f, 0.60f, 0.32f, 0.46f, 0.12f, 0.50f, 0.56f,
            0.34f, 0.66f, 0.56f, -0.25f, false,
            2, 0.34f, 0.00f, 0.16f, 0.22f, -0.10f,
            5.1f, 0.32f, 0.00f, 0.00f, 0.16f, 0.00f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 0.85f, 1.00f, 0.34f
        },
        {
            "16. [REED] 1966 Hohner Pianet N Plucked Pad",
            5, 0, 1, 1966, 1,
            0.44f, 0.36f, 0.58f, 0.32f, 0.20f, 0.50f, 0.44f,
            0.54f, 0.38f, 0.54f, 0.34f, 0.44f, 0.24f, 0.46f, 0.42f,
            0.28f, 0.62f, 0.56f, -0.10f, false,
            0, 0.22f, 0.00f, 0.14f, 0.22f, 0.02f,
            5.2f, 0.18f, 0.00f, 0.00f, 0.18f, 0.80f, 0.0f,
            0, 0.00f, 4, 0.48f, 0.90f, 1.00f, 0.85f, 1.00f, 0.00f
        },
        {
            "17. [REED] Boutique Tube-Comb Pianet T Phaser",
            5, 4, 1, 1978, 1,
            0.48f, 0.42f, 0.62f, 0.34f, 0.24f, 0.48f, 0.48f,
            0.48f, 0.36f, 0.46f, 0.28f, 0.48f, 0.26f, 0.48f, 0.40f,
            0.22f, 0.56f, 0.54f, -0.05f, true,
            0, 0.24f, 0.38f, 0.16f, 0.18f, 0.04f,
            4.4f, 0.14f, 0.80f, 0.16f, 0.22f, 1.05f, 0.0f,
            0, 0.00f, 4, 0.48f, 0.92f, 1.00f, 0.85f, 1.00f, 0.00f
        },

        // =====================================================================
        // CATEGORY 3: [CLAV & WIRE] -- Hohner Clavinet D6, Harpsichord & CP-80 (18-25)
        // =====================================================================
        {
            "18. [CLAV] Hohner D6 Out-of-Phase Funk (C-D)",
            14, 0, 1, 1972, 1,
            0.38f, 0.02f, 0.34f, 0.66f, 0.36f, 0.42f, 0.24f,
            0.52f, 0.72f, 0.38f, 0.26f, 0.48f, 0.01f, 0.48f, 0.64f,
            0.14f, 0.54f, 0.42f, 0.15f, true,
            1, 0.24f, 0.00f, -0.04f, 0.28f, 0.18f,
            4.8f, 0.00f, 0.00f, 0.00f, 0.12f, 0.92f, 0.0f,
            1, 0.00f, 2, 0.45f, 0.88f, 1.00f, 0.92f, 0.90f, 0.00f
        },
        {
            "19. [CLAV] Hohner D6 Bridge Bite (DA Rock/Funk)",
            14, 0, 1, 1973, 1,
            0.36f, 0.35f, 0.38f, 0.64f, 0.38f, 0.40f, 0.18f,
            0.54f, 0.70f, 0.40f, 0.24f, 0.50f, 0.02f, 0.48f, 0.60f,
            0.16f, 0.56f, 0.44f, 0.12f, true,
            2, 0.28f, 0.00f, 0.08f, 0.26f, 0.14f,
            4.8f, 0.00f, 0.00f, 0.00f, 0.14f, 0.95f, 0.0f,
            1, 0.00f, 2, 0.45f, 0.88f, 1.00f, 0.92f, 0.90f, 0.00f
        },
        {
            "20. [CLAV] Hohner D6 Dual-Coil + Mutron Phaser",
            14, 0, 1, 1977, 1,
            0.40f, 0.92f, 0.40f, 0.64f, 0.40f, 0.40f, 0.26f,
            0.50f, 0.68f, 0.42f, 0.24f, 0.52f, 0.03f, 0.48f, 0.58f,
            0.14f, 0.52f, 0.44f, 0.10f, true,
            2, 0.32f, 0.84f, 0.14f, 0.22f, 0.14f,
            5.2f, 0.00f, 0.90f, 0.00f, 0.18f, 1.15f, 0.0f,
            1, 0.00f, 2, 0.45f, 0.88f, 1.00f, 0.92f, 0.90f, 0.00f
        },
        {
            "21. [CLAV] Baroque Harpsichord Plectrum String",
            14, 0, 1, 1685, 3,
            0.48f, 0.28f, 0.30f, 0.56f, 0.50f, 0.36f, 0.08f,
            0.38f, 0.72f, 0.24f, 0.16f, 0.62f, 0.14f, 0.36f, 0.42f,
            0.24f, 0.42f, 0.68f, 0.30f, true,
            1, 0.10f, 0.00f, -0.06f, 0.08f, 0.10f,
            4.0f, 0.00f, 0.00f, 0.00f, 0.28f, 1.12f, 0.0f,
            1, 0.00f, 2, 0.40f, 0.28f, 0.36f, 0.48f, 0.50f, 0.00f
        },
        {
            "22. [WIRE] 1981 Yamaha CP-80 Electric Grand",
            8, 0, 1, 1981, 3,
            0.52f, 0.48f, 0.34f, 0.66f, 0.68f, 0.50f, 0.34f,
            0.46f, 0.60f, 0.26f, 0.16f, 0.82f, 0.26f, 0.44f, 0.48f,
            0.20f, 0.42f, 0.64f, 0.30f, true,
            1, 0.16f, 0.00f, 0.18f, 0.12f, 0.22f,
            3.2f, 0.00f, 0.90f, 0.52f, 0.28f, 1.26f, 0.0f,
            1, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.32f
        },
        {
            "23. [WIRE] Clean Concert CP-80 Studio DI",
            8, 0, 1, 1980, 3,
            0.56f, 0.54f, 0.38f, 0.62f, 0.66f, 0.48f, 0.38f,
            0.48f, 0.56f, 0.24f, 0.14f, 0.84f, 0.24f, 0.46f, 0.50f,
            0.24f, 0.46f, 0.68f, 0.25f, true,
            1, 0.12f, 0.00f, 0.20f, 0.08f, 0.16f,
            3.0f, 0.00f, 0.00f, 0.00f, 0.24f, 1.15f, 0.0f,
            1, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.35f
        },
        {
            "24. [WIRE] Intimate Felt Wire Upright (Mic)",
            8, 0, 3, 2718, 0,
            0.66f, 0.64f, 0.74f, 0.40f, 0.46f, 0.35f, 0.56f,
            0.70f, 0.20f, 0.48f, 0.28f, 0.80f, 0.40f, 0.54f, 0.64f,
            0.54f, 0.72f, 0.82f, -0.15f, true,
            0, 0.08f, 0.00f, 0.26f, -0.04f, -0.10f,
            2.4f, 0.00f, 0.80f, 0.10f, 0.30f, 1.18f, 0.0f,
            1, 0.00f, 1, 0.30f, 1.00f, 1.00f, 0.85f, 1.00f, 0.48f
        },
        {
            "25. [CLAV] Tangential Clav-Tine Rocker Hybrid",
            6, 2, 1, 4410, 1,
            0.38f, 0.28f, 0.38f, 0.62f, 0.32f, 0.44f, 0.34f,
            0.52f, 0.68f, 0.44f, 0.30f, 0.42f, 0.02f, 0.42f, 0.52f,
            0.18f, 0.54f, 0.48f, 0.15f, true,
            1, 0.26f, 0.00f, 0.08f, 0.30f, 0.18f,
            5.0f, 0.00f, 0.75f, 0.14f, 0.14f, 1.00f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f
        },

        // =====================================================================
        // CATEGORY 4: [MALLET & PLUCK] -- Vibe, Marimba, Celesta, Gamelan & Kalimba (26-33)
        // =====================================================================
        {
            "26. [MALLET] Jazz Club Vibraphone (5.6Hz Fans)",
            12, 0, 1, 1961, 3,
            0.22f, 0.58f, 0.42f, 0.70f, 0.76f, 0.50f, 0.50f,
            0.34f, 0.42f, 0.26f, 0.14f, 0.88f, 0.32f, 0.48f, 0.36f,
            0.26f, 0.32f, 0.84f, 0.28f, true,
            1, 0.06f, 0.00f, 0.20f, -0.04f, 0.12f,
            3.4f, 0.00f, 0.00f, 0.00f, 0.32f, 1.20f, 0.0f,
            4, 0.00f, 3, 0.42f, 1.00f, 1.00f, 1.00f, 0.90f, 0.12f
        },
        {
            "27. [MALLET] Concert Vibraphone (Fans Off)",
            12, 0, 1, 1965, 3,
            0.98f, 0.60f, 0.40f, 0.72f, 0.82f, 0.50f, 0.50f,
            0.32f, 0.46f, 0.24f, 0.12f, 0.90f, 0.36f, 0.46f, 0.34f,
            0.28f, 0.30f, 0.86f, 0.32f, true,
            1, 0.05f, 0.00f, 0.18f, -0.04f, 0.14f,
            3.0f, 0.00f, 0.00f, 0.00f, 0.36f, 1.22f, 0.0f,
            4, 0.00f, 3, 0.42f, 1.00f, 1.00f, 1.00f, 0.90f, 0.12f
        },
        {
            "28. [MALLET] Honduras Rosewood Concert Marimba",
            13, 0, 1, 2048, 1,
            0.54f, 0.66f, 0.56f, 0.56f, 0.20f, 0.50f, 0.52f,
            0.40f, 0.36f, 0.38f, 0.22f, 0.36f, 0.28f, 0.46f, 0.32f,
            0.34f, 0.40f, 0.78f, -0.15f, true,
            1, 0.08f, 0.00f, 0.26f, 0.06f, 0.04f,
            3.0f, 0.00f, 0.00f, 0.00f, 0.30f, 1.18f, 0.0f,
            0, 0.00f, 2, 0.35f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f
        },
        {
            "29. [MALLET] Bright Rattan Solo Marimba",
            13, 0, 1, 2096, 1,
            0.46f, 0.58f, 0.42f, 0.66f, 0.26f, 0.50f, 0.44f,
            0.46f, 0.72f, 0.36f, 0.22f, 0.40f, 0.30f, 0.44f, 0.34f,
            0.32f, 0.44f, 0.80f, 0.05f, true,
            1, 0.10f, 0.00f, 0.22f, 0.12f, 0.12f,
            3.0f, 0.00f, 0.00f, 0.00f, 0.28f, 1.18f, 0.0f,
            0, 0.00f, 2, 0.35f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f
        },
        {
            "30. [MALLET] Orchestral Mustel Celesta (Felt)",
            7, 0, 0, 1886, 3,
            0.62f, 0.54f, 0.38f, 0.74f, 0.68f, 0.50f, 0.52f,
            0.34f, 0.36f, 0.28f, 0.16f, 0.82f, 0.52f, 0.46f, 0.38f,
            0.32f, 0.36f, 0.84f, 0.35f, true,
            1, 0.05f, 0.00f, 0.18f, -0.06f, 0.18f,
            2.6f, 0.00f, 0.00f, 0.00f, 0.36f, 1.22f, 0.0f,
            0, 0.00f, 3, 0.44f, 1.00f, 1.00f, 1.00f, 0.90f, 0.15f
        },
        {
            "31. [MALLET] Balinese Bronze Gamelan Plate",
            7, 0, 1, 5150, 1,
            0.52f, 0.44f, 0.32f, 0.84f, 0.90f, 0.62f, 0.34f,
            0.42f, 0.72f, 0.56f, 0.26f, 0.74f, 0.72f, 0.44f, 0.42f,
            0.36f, 0.40f, 0.88f, 0.35f, true,
            1, 0.10f, 0.00f, 0.16f, 0.06f, 0.22f,
            2.4f, 0.00f, 0.00f, 0.12f, 0.42f, 1.26f, 0.0f,
            3, 0.18f, 7, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f
        },
        {
            "32. [MALLET] Cathedral Tubular Chimes (Bar)",
            7, 0, 1, 9012, 3,
            0.56f, 0.42f, 0.26f, 0.86f, 0.94f, 0.64f, 0.40f,
            0.40f, 0.68f, 0.32f, 0.16f, 0.84f, 0.78f, 0.42f, 0.40f,
            0.38f, 0.36f, 0.90f, 0.48f, true,
            1, 0.06f, 0.00f, 0.14f, -0.08f, 0.26f,
            3.0f, 0.00f, 0.00f, 0.16f, 0.44f, 1.28f, 0.0f,
            2, 0.00f, 6, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f
        },
        {
            "33. [PLUCK] African Kalimba Wood Gourd & Buzz",
            10, 6, 1, 2026, 1,
            0.48f, 0.54f, 0.42f, 0.70f, 0.52f, 0.54f, 0.38f,
            0.48f, 0.58f, 0.56f, 0.34f, 0.52f, 0.44f, 0.44f, 0.36f,
            0.46f, 0.58f, 0.82f, -0.10f, true,
            0, 0.12f, 0.00f, 0.24f, 0.10f, 0.14f,
            3.0f, 0.00f, 0.00f, 0.04f, 0.32f, 1.15f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f
        },

        // =====================================================================
        // CATEGORY 5: [FM / DX EP] -- Dual-Branch DX7 FM EPs & Stacks (34-40)
        // =====================================================================
        {
            "34. [FM/DX] 1983 DX-7 E.PIANO 1 (1:1 + 1:14)",
            9, 5, 1, 1983, 3,
            0.64f, 0.52f, 0.24f, 0.74f, 0.72f, 0.50f, 0.46f,
            0.00f, 0.62f, 0.12f, 0.06f, 0.82f, 0.40f, 0.46f, 0.00f,
            0.00f, 0.00f, 0.40f, 0.40f, true,
            1, 0.08f, 0.00f, 0.22f, -0.12f, 0.28f,
            2.9f, 0.08f, 1.00f, 0.54f, 0.34f, 1.32f, 0.0f,
            0, 1.00f, 6, 0.56f, 1.00f, 1.00f, 1.00f, 0.00f, 0.00f
        },
        {
            "35. [FM/DX] Crystal 1:7 Digital Tine (100% PM)",
            0, 5, 1, 1985, 3,
            0.66f, 0.54f, 0.26f, 0.72f, 0.70f, 0.50f, 0.50f,
            0.00f, 0.58f, 0.10f, 0.05f, 0.84f, 0.38f, 0.48f, 0.00f,
            0.00f, 0.00f, 0.40f, 0.35f, true,
            1, 0.08f, 0.00f, 0.20f, -0.10f, 0.24f,
            3.1f, 0.10f, 0.95f, 0.50f, 0.32f, 1.30f, 0.0f,
            0, 1.00f, 4, 0.58f, 1.00f, 1.00f, 1.00f, 0.00f, 0.00f
        },
        {
            "36. [FM/DX] LA Studio Stage 73 + DX7 50/50",
            0, 2, 1, 1987, 0,
            0.54f, 0.42f, 0.44f, 0.64f, 0.64f, 0.50f, 0.48f,
            0.42f, 0.48f, 0.36f, 0.18f, 0.76f, 0.32f, 0.48f, 0.42f,
            0.16f, 0.38f, 0.66f, 0.35f, true,
            1, 0.14f, 0.00f, 0.24f, -0.06f, 0.22f,
            3.3f, 0.16f, 0.95f, 0.48f, 0.28f, 1.25f, 0.0f,
            0, 0.48f, 6, 0.54f, 1.00f, 1.00f, 1.00f, 0.85f, 0.18f
        },
        {
            "37. [FM/DX] 80s Power Ballad CP-80 + DX Stack",
            8, 0, 1, 1986, 3,
            0.56f, 0.50f, 0.30f, 0.70f, 0.74f, 0.45f, 0.38f,
            0.36f, 0.62f, 0.22f, 0.14f, 0.84f, 0.36f, 0.44f, 0.42f,
            0.14f, 0.32f, 0.66f, 0.40f, true,
            1, 0.14f, 0.00f, 0.20f, -0.06f, 0.26f,
            2.8f, 0.00f, 0.95f, 0.58f, 0.34f, 1.32f, 0.0f,
            1, 0.40f, 4, 0.54f, 1.00f, 0.95f, 1.00f, 0.85f, 0.22f
        },
        {
            "38. [FM/DX] Warm 1:1 FM Jazz Organ (Fixed Lvl)",
            4, 5, 1, 1979, 3,
            0.60f, 0.58f, 0.52f, 0.52f, 0.64f, 0.00f, 0.54f,
            0.08f, 0.36f, 0.20f, 0.08f, 0.88f, 0.16f, 0.42f, 0.16f,
            0.00f, 0.00f, 0.40f, 0.0f, true,
            0, 0.22f, 0.44f, 0.24f, 0.08f, 0.04f,
            6.2f, 0.36f, 0.95f, 0.30f, 0.26f, 1.18f, 0.0f,
            0, 0.88f, 0, 0.46f, 0.20f, 0.38f, 0.48f, 0.35f, 0.00f
        },
        {
            "39. [FM/DX] Woody 1:3 Hollow Square-FM Keys",
            2, 5, 1, 3133, 1,
            0.54f, 0.68f, 0.48f, 0.56f, 0.44f, 0.05f, 0.86f,
            0.22f, 0.42f, 0.36f, 0.18f, 0.62f, 0.22f, 0.48f, 0.24f,
            0.08f, 0.24f, 0.52f, 0.0f, true,
            0, 0.18f, 0.20f, 0.18f, 0.12f, 0.02f,
            4.2f, 0.20f, 0.85f, 0.24f, 0.22f, 1.08f, 0.0f,
            5, 0.78f, 2, 0.50f, 1.00f, 1.00f, 0.90f, 0.70f, 0.00f
        },
        {
            "40. [FM/DX] Cross-Flux Crystal FM Tine (3.2s)",
            9, 2, 1, 1984, 3,
            0.62f, 0.48f, 0.22f, 0.78f, 0.88f, 0.48f, 0.42f,
            0.28f, 0.70f, 0.20f, 0.12f, 0.80f, 0.48f, 0.46f, 0.32f,
            0.12f, 0.24f, 0.72f, 0.55f, true,
            1, 0.12f, 0.00f, 0.22f, -0.14f, 0.32f,
            2.8f, 0.12f, 1.00f, 0.60f, 0.38f, 1.34f, 0.0f,
            0, 0.34f, 5, 0.52f, 1.00f, 1.00f, 1.00f, 0.80f, 0.10f
        },

        // =====================================================================
        // CATEGORY 6: [GLASS & BOW] -- Zero-Impact Glass Harmonica & Bow Pads (41-45)
        // =====================================================================
        {
            "41. [GLASS] Franklin Singing Glass Harmonica",
            15, 0, 1, 1761, 3,
            0.68f, 0.60f, 0.38f, 0.70f, 0.88f, 0.00f, 0.52f,
            0.12f, 0.28f, 0.22f, 0.12f, 0.94f, 0.88f, 0.48f, 0.00f,
            0.26f, 0.14f, 0.88f, 0.50f, true,
            1, 0.05f, 0.14f, 0.18f, -0.06f, 0.22f,
            2.3f, 0.08f, 1.00f, 0.48f, 0.48f, 1.38f, 0.0f,
            0, 0.00f, 3, 0.40f, 1.00f, 1.00f, 1.00f, 0.50f, 0.00f
        },
        {
            "42. [GLASS] Celestial Glass Choir + 1:4 PM",
            15, 0, 0, 7470, 3,
            0.68f, 0.58f, 0.34f, 0.74f, 0.90f, 0.04f, 0.50f,
            0.10f, 0.32f, 0.24f, 0.12f, 0.95f, 0.92f, 0.46f, 0.00f,
            0.24f, 0.12f, 0.90f, 0.55f, true,
            1, 0.05f, 0.22f, 0.18f, -0.08f, 0.26f,
            2.1f, 0.12f, 1.00f, 0.56f, 0.52f, 1.42f, 0.0f,
            0, 0.36f, 3, 0.46f, 1.00f, 0.95f, 1.00f, 0.45f, 0.00f
        },
        {
            "43. [BOW] E-Flux Infinite Magnetic Bow Tine",
            11, 5, 1, 7777, 3,
            0.66f, 0.56f, 0.44f, 0.64f, 0.84f, 0.24f, 0.54f,
            0.16f, 0.28f, 0.32f, 0.18f, 0.92f, 0.88f, 0.50f, 0.20f,
            0.26f, 0.20f, 0.80f, 0.35f, true,
            1, 0.10f, 0.36f, 0.22f, -0.06f, 0.18f,
            2.1f, 0.22f, 1.00f, 0.54f, 0.52f, 1.40f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 0.60f, 0.00f
        },
        {
            "44. [BOW] Bowed Vibraphone Shimmer Pad",
            11, 5, 0, 6280, 3,
            0.66f, 0.58f, 0.38f, 0.74f, 0.86f, 0.50f, 0.52f,
            0.14f, 0.30f, 0.28f, 0.14f, 0.94f, 0.86f, 0.46f, 0.18f,
            0.26f, 0.18f, 0.86f, 0.42f, true,
            1, 0.06f, 0.20f, 0.20f, -0.08f, 0.22f,
            2.4f, 0.18f, 1.00f, 0.48f, 0.48f, 1.36f, 0.0f,
            4, 0.28f, 3, 0.46f, 1.00f, 0.95f, 1.00f, 0.55f, 0.00f
        },
        {
            "45. [BOW] Floating Half-Damper Pad (1.9s)",
            1, 5, 0, 6174, 3,
            0.70f, 0.52f, 0.48f, 0.68f, 0.78f, 0.50f, 0.52f,
            0.34f, 0.30f, 0.38f, 0.22f, 0.95f, 0.96f, 0.46f, 0.38f,
            0.34f, 0.32f, 0.84f, 0.45f, true,
            1, 0.08f, 0.24f, 0.24f, -0.10f, 0.18f,
            2.2f, 0.28f, 1.00f, 0.62f, 0.54f, 1.40f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 0.85f, 0.15f
        },

        // =====================================================================
        // CATEGORY 7: [FANTASY / MIC / REF] -- Hybrids, Close Mic, Tape & Ref (46-52)
        // =====================================================================
        {
            "46. [FANTASY] Koto-Harpsichord Wire-Gourd",
            10, 6, 1, 4090, 1,
            0.46f, 0.44f, 0.34f, 0.74f, 0.58f, 0.46f, 0.10f,
            0.44f, 0.74f, 0.42f, 0.24f, 0.60f, 0.38f, 0.42f, 0.36f,
            0.38f, 0.48f, 0.82f, 0.20f, true,
            1, 0.12f, 0.00f, 0.16f, 0.14f, 0.22f,
            3.0f, 0.00f, 0.00f, 0.18f, 0.34f, 1.22f, 0.0f,
            1, 0.22f, 1, 0.44f, 0.85f, 0.95f, 1.00f, 0.90f, 0.00f
        },
        {
            "47. [FANTASY] Cyber-Gamelan 1:3.5 PM Gong",
            7, 0, 1, 9600, 1,
            0.58f, 0.42f, 0.28f, 0.82f, 0.94f, 0.88f, 0.28f,
            0.38f, 0.68f, 0.48f, 0.24f, 0.54f, 0.76f, 0.44f, 0.42f,
            0.36f, 0.36f, 0.90f, 0.48f, true,
            1, 0.10f, 0.00f, 0.14f, -0.08f, 0.28f,
            2.5f, 0.12f, 1.00f, 0.34f, 0.44f, 1.32f, 0.0f,
            3, 0.56f, 7, 0.60f, 1.00f, 1.00f, 1.00f, 0.95f, 0.00f
        },
        {
            "48. [FANTASY] Sub-Octave Crystal Bell Harp",
            4, 0, 1, 3650, 0,
            0.54f, 0.14f, 0.44f, 0.72f, 0.80f, 0.52f, 0.46f,
            0.40f, 0.54f, 0.42f, 0.20f, 0.76f, 0.48f, 0.48f, 0.44f,
            0.24f, 0.38f, 0.72f, 0.35f, true,
            1, 0.14f, 0.00f, 0.20f, -0.06f, 0.24f,
            3.4f, 0.20f, 0.92f, 0.42f, 0.34f, 1.26f, 0.0f,
            4, 0.48f, 5, 0.52f, 1.00f, 1.00f, 1.00f, 0.90f, 0.15f
        },
        {
            "49. [MIC] Unplugged Midnight Harp (Stereo Mic)",
            0, 1, 1, 6325, 1,
            0.62f, 0.46f, 0.68f, 0.68f, 0.46f, 0.50f, 0.50f,
            0.80f, 0.36f, 0.64f, 0.36f, 0.70f, 0.36f, 0.58f, 0.76f,
            0.86f, 0.82f, 0.94f, 0.40f, true,
            0, 0.05f, 0.00f, 0.32f, 0.00f, 0.10f,
            2.8f, 0.00f, 0.80f, 0.00f, 0.28f, 1.20f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.55f
        },
        {
            "50. [MIC] Felt, Wood & Pedal ASMR (Mono Mic)",
            0, 4, 3, 7190, 0,
            0.70f, 0.54f, 0.82f, 0.38f, 0.14f, 0.45f, 0.62f,
            0.95f, 0.18f, 0.72f, 0.42f, 0.68f, 0.34f, 0.66f, 0.90f,
            0.72f, 0.96f, 0.64f, -0.45f, false,
            0, 0.08f, 0.00f, 0.30f, -0.05f, -0.22f,
            2.4f, 0.12f, 0.50f, 0.00f, 0.26f, 0.40f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.85f
        },
        {
            "51. [LO-FI] Warped Tape Cassette Keys & Wow",
            3, 4, 1, 6809, 2,
            0.48f, 0.52f, 0.78f, 0.32f, 0.08f, 0.36f, 0.64f,
            0.76f, 0.28f, 0.78f, 0.54f, 0.56f, 0.38f, 0.54f, 0.68f,
            0.46f, 0.74f, 0.52f, -0.45f, true,
            3, 0.58f, 0.28f, 0.22f, 0.12f, -0.24f,
            1.6f, 0.18f, 0.60f, 0.26f, 0.28f, 0.85f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 0.90f, 1.00f, 0.50f
        },
        {
            "52. [REF] Blueprint Calibration Ref (0% Drift)",
            0, 1, 1, 4096, 3,
            0.60f, 0.40f, 0.58f, 0.50f, 0.38f, 0.50f, 0.50f,
            0.40f, 0.42f, 0.04f, 0.00f, 0.65f, 0.20f, 0.42f, 0.40f,
            0.00f, 0.50f, 0.50f, 0.0f, true,
            0, 0.08f, 0.00f, 0.12f, 0.00f, 0.00f,
            4.0f, 0.20f, 0.85f, 0.00f, 0.15f, 1.00f, 0.0f,
            0, 0.00f, 4, 0.48f, 1.00f, 1.00f, 1.00f, 1.00f, 0.25f
        }
    };

    return presets;
}

} // namespace FluxHarpAudio
