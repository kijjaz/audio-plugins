#pragma once

#include <vector>
#include <string>

namespace FluxHarpAudio
{

struct FluxHarpPreset
{
    std::string name;
    int   model;            // 0=IronFork, 1=BellDyno, 2=AmberReed, 3=VelvetReed, 4=DualFlux
    float pickupDistance;   // 0..1 (0=Close Bark, 1=Far Pure Clean)
    float pickupSymmetry;   // 0..1 (0=Centered Octave, 1=Deep Fundamental)
    float coilInductance;   // 0..1 (HF Damping / Warmth: 0=Open 6.8kHz, 1=Dark Felt 460Hz)
    float keyWoodLevel;     // 0..1 (Pine Keystick & Harp Rail Thud)
    float hammerHardness;   // 0..1 (Soft Felt .. Hard 90-Durometer Bell)
    float unevenness;       // 0..1 (Per-key wood mass, gap, & tuning drift)
    float tonebarSustain;   // 0..1 (Decay duration)
    float bloomThreshold;   // 0..1 (Thin-at-light-touch -> Full-body emergence)
    float damperNoiseLevel; // 0..1 (Sympathetic 88-Key Tonebar Coupling & Damper Choke)
    float preampDrive;      // 0..1 (0..0.25 = Clean, >0.3 = Warm Tube Saturation)
    float bassBoost;        // -1..1
    float bellTreble;       // -1..1
    float vibRateHz;        // 0.2..14 Hz
    float vibDepth;         // 0..1
    float vibStereo;        // 0..1 (0=Mono Tremolo, 1=Stereo Lamp Pan)
    float roomMix;          // 0..1
    float masterTrimDb;     // ALWAYS 0.0 dB per AGENTS.md Unity Trim Rule
};

inline const std::vector<FluxHarpPreset>& getFactoryPresets()
{
    static const std::vector<FluxHarpPreset> presets = {
        {
            "01. 1973 Iron Fork Stage (Warm & Dampened)",
            0,      // IronFork
            0.55f,  // pickupDistance (sweet-spot clean with subtle ff bark)
            0.38f,  // pickupSymmetry (warm fundamental balance)
            0.66f,  // coilInductance (warm ~1.1kHz vintage HF damping)
            0.62f,  // keyWoodLevel (tactile wooden key & harp thud)
            0.36f,  // hammerHardness (warm graded neoprene)
            0.48f,  // unevenness
            0.62f,  // tonebarSustain
            0.52f,  // bloomThreshold (thin ghost notes -> chesty full bloom)
            0.58f,  // damperNoiseLevel (sympathetic tonebar halo)
            0.12f,  // preampDrive (clean headroom)
            0.22f,  // bassBoost
            -0.12f, // bellTreble (smooth top end)
            3.6f,   // vibRateHz
            0.22f,  // vibDepth
            0.90f,  // vibStereo
            0.18f,  // roomMix
            0.0f    // masterTrimDb (UNITY)
        },
        {
            "02. Suitcase Lamp Pan & Velvet Tine",
            0,      // IronFork
            0.68f,  // pickupDistance (very clean & round)
            0.46f,  // pickupSymmetry
            0.72f,  // coilInductance (deep velvety HF damping)
            0.52f,  // keyWoodLevel
            0.28f,  // hammerHardness
            0.42f,  // unevenness
            0.74f,  // tonebarSustain
            0.54f,  // bloomThreshold
            0.52f,  // damperNoiseLevel
            0.10f,  // preampDrive
            0.30f,  // bassBoost
            -0.08f, // bellTreble
            4.4f,   // vibRateHz
            0.56f,  // vibDepth
            1.00f,  // vibStereo (full dual-baffle lamp pan)
            0.24f,  // roomMix
            0.0f    // masterTrimDb
        },
        {
            "03. Amber Reed 200A (Warm Electrostatic)",
            2,      // AmberReed
            0.52f,  // pickupDistance
            0.34f,  // pickupSymmetry
            0.60f,  // coilInductance
            0.64f,  // keyWoodLevel
            0.48f,  // hammerHardness (compressed felt)
            0.46f,  // unevenness
            0.45f,  // tonebarSustain (tighter reed decay)
            0.48f,  // bloomThreshold
            0.55f,  // damperNoiseLevel
            0.18f,  // preampDrive
            0.12f,  // bassBoost
            -0.05f, // bellTreble
            5.4f,   // vibRateHz (classic 5.4Hz vari-vibrato)
            0.34f,  // vibDepth
            0.00f,  // vibStereo (authentic mono reed-bar tremolo)
            0.16f,  // roomMix
            0.0f    // masterTrimDb
        },
        {
            "04. Crystalline Bell Dyno (LA Studio FET)",
            1,      // BellDyno
            0.58f,  // pickupDistance
            0.44f,  // pickupSymmetry
            0.32f,  // coilInductance (open HF response for bell chime)
            0.46f,  // keyWoodLevel
            0.68f,  // hammerHardness (bright tips)
            0.32f,  // unevenness
            0.76f,  // tonebarSustain
            0.44f,  // bloomThreshold
            0.46f,  // damperNoiseLevel
            0.12f,  // preampDrive
            0.24f,  // bassBoost
            0.28f,  // bellTreble
            3.2f,   // vibRateHz
            0.32f,  // vibDepth
            0.95f,  // vibStereo
            0.26f,  // roomMix
            0.0f    // masterTrimDb
        },
        {
            "05. Velvet Reed 140B (Mellow Tube Comb)",
            3,      // VelvetReed
            0.54f,  // pickupDistance
            0.40f,  // pickupSymmetry
            0.76f,  // coilInductance (warm dampened highs)
            0.70f,  // keyWoodLevel
            0.34f,  // hammerHardness
            0.62f,  // unevenness
            0.48f,  // tonebarSustain
            0.58f,  // bloomThreshold
            0.68f,  // damperNoiseLevel
            0.28f,  // preampDrive
            0.25f,  // bassBoost
            -0.22f, // bellTreble
            4.8f,   // vibRateHz
            0.38f,  // vibDepth
            0.15f,  // vibStereo
            0.22f,  // roomMix
            0.0f    // masterTrimDb
        },
        {
            "06. Intimate Pine Keybed & Sympathetic Harp",
            0,      // IronFork
            0.72f,  // pickupDistance (recessed pole piece)
            0.54f,  // pickupSymmetry
            0.84f,  // coilInductance (deeply dampened high frequencies)
            0.92f,  // keyWoodLevel (prominent wooden key strike into tonebars)
            0.18f,  // hammerHardness (plush felt/neoprene)
            0.68f,  // unevenness
            0.68f,  // tonebarSustain
            0.68f,  // bloomThreshold (delicate thin ghosting at pp, warm bloom at mp)
            0.88f,  // damperNoiseLevel (rich sympathetic 88-key tonebar halo)
            0.06f,  // preampDrive
            0.28f,  // bassBoost
            -0.30f, // bellTreble
            2.4f,   // vibRateHz
            0.16f,  // vibDepth
            0.80f,  // vibStereo
            0.30f,  // roomMix
            0.0f    // masterTrimDb
        },
        {
            "07. Close-Voiced Pole Growl (Warm Bark)",
            0,      // IronFork
            0.18f,  // pickupDistance (close gap -> throaty vintage bark on firm hits)
            0.18f,  // pickupSymmetry (near pole center -> asymmetric 2nd harmonic)
            0.64f,  // coilInductance (keeps bark chewy and warm, not harsh)
            0.58f,  // keyWoodLevel
            0.56f,  // hammerHardness
            0.56f,  // unevenness
            0.58f,  // tonebarSustain
            0.48f,  // bloomThreshold
            0.54f,  // damperNoiseLevel
            0.38f,  // preampDrive
            0.16f,  // bassBoost
            -0.05f, // bellTreble
            4.5f,   // vibRateHz
            0.15f,  // vibDepth
            0.75f,  // vibStereo
            0.14f,  // roomMix
            0.0f    // masterTrimDb
        },
        {
            "08. Dual Flux Billet (Inductive + Electrostatic)",
            4,      // DualFlux
            0.54f,  // pickupDistance
            0.36f,  // pickupSymmetry
            0.58f,  // coilInductance
            0.58f,  // keyWoodLevel
            0.46f,  // hammerHardness
            0.48f,  // unevenness
            0.64f,  // tonebarSustain
            0.48f,  // bloomThreshold
            0.56f,  // damperNoiseLevel
            0.16f,  // preampDrive
            0.18f,  // bassBoost
            0.06f,  // bellTreble
            4.0f,   // vibRateHz
            0.30f,  // vibDepth
            0.85f,  // vibStereo
            0.22f,  // roomMix
            0.0f    // masterTrimDb
        },
        {
            "09. Road-Worn 1969 Silver Harp (High Tolerance Drift)",
            0,      // IronFork
            0.46f,  // pickupDistance
            0.28f,  // pickupSymmetry
            0.70f,  // coilInductance
            0.78f,  // keyWoodLevel
            0.40f,  // hammerHardness
            0.90f,  // unevenness (authentic vintage per-key variation)
            0.54f,  // tonebarSustain
            0.58f,  // bloomThreshold
            0.76f,  // damperNoiseLevel
            0.22f,  // preampDrive
            0.18f,  // bassBoost
            -0.14f, // bellTreble
            3.5f,   // vibRateHz
            0.26f,  // vibDepth
            0.65f,  // vibStereo
            0.20f,  // roomMix
            0.0f    // masterTrimDb
        },
        {
            "10. Blueprint Calibration Reference (Zero Drift)",
            0,      // IronFork
            0.60f,  // pickupDistance
            0.40f,  // pickupSymmetry
            0.58f,  // coilInductance
            0.40f,  // keyWoodLevel
            0.42f,  // hammerHardness
            0.04f,  // unevenness (near-ideal laboratory harp)
            0.65f,  // tonebarSustain
            0.42f,  // bloomThreshold
            0.40f,  // damperNoiseLevel
            0.08f,  // preampDrive
            0.12f,  // bassBoost
            0.00f,  // bellTreble
            4.0f,   // vibRateHz
            0.20f,  // vibDepth
            0.85f,  // vibStereo
            0.15f,  // roomMix
            0.0f    // masterTrimDb
        }
    };

    return presets;
}

} // namespace FluxHarpAudio
