#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>
#include "KeybedProfile88.h"
#include "KeyActionMechanics.h"

namespace FluxHarpDSP
{

enum class TransducerModel : int
{
    IronFork = 0,    // 0:  1973 Stage Round Tine + Twisted Steel Tonebar
    BellDyno,        // 1:  Hardened High-Chime LA Studio Tine + Extended Sustain
    AmberReed,       // 2:  200A Pyramid-Solder Flat Steel Reed
    VelvetReed,      // 3:  140B Vintage Heavy-Solder Flat Reed
    DualFlux,        // 4:  Studio Billet Tine-Reed Hybrid
    StickyPad,       // 5:  Pianet Adhesive Foam/Leather Plucked Stainless Reed
    ClavTine,        // 6:  Rocker-Struck Tangential Clav-Bar (with FF pitch chirp)
    GlassCeleste,    // 7:  Mallet-Struck Harmonic Alloy Celeste Bar + Box Cavity
    ElectricGrand,   // 8:  Stiff Harmonic Steel Wire-Bar (CP-80 Style Piezo/Mag Hybrid)
    CrystalFmFlux,   // 9:  Cross-Flux Phase-Modulated Crystal Tine (DX-Physical Hybrid)
    KalimbaTine,     // 10: Thumb-Plucked Spring-Steel Lamella + Wood Gourd & Buzz Collar
    MagneticBow,     // 11: E-Flux Electromagnetic Sustainer Coil (Infinite Singing Reed/Pad)
    VibraphoneBar,   // 12: Undercut Aluminum Arch Bar (1:4:10) + Motor-Vane Shimmer
    RosewoodMarimba, // 13: Warm Honduras Rosewood Bar + Deep Resonator Tube
    ClavinetString,  // 14: Rubber-Tangent Tensioned Steel String + Bridge Coil Snap
    GlassHarmonica   // 15: High-Q Singing Rubbed Crystal Bowls (Velvety Glass Swell)
};

enum class InharmAlgorithm : int
{
    ModelCantilever = 0, // 0: True Resonator Model / Euler-Bernoulli Clamped Beam
    StiffPianoWire,      // 1: Quadratic String Stiffness f_n = n * f0 * sqrt(1 + B*(n^2-1))
    FreeBarTubular,      // 2: Free-Free Mallet / Chime Bar (1 : 2.76 : 5.40 : 8.93)
    GamelanPlate,        // 3: Bronze Gong & Circular Plate (1 : 2.14 : 3.41 : 5.18 : 7.64)
    OctaveStack,         // 4: Organ / Cathedral Octave & Quint Stack (1 : 2 : 4 : 8 : 12)
    OddHollowReed        // 5: Clarinet / Square Hollow Odd Partials (1 : 3 : 5 : 7 : 9)
};

enum class PickupModel : int
{
    AutoMatched = 0, // 0: Automatically selects signature pickup for chosen Reed/Tine
    AlnicoCoil,      // 1: Classic Alnico V Single-Coil 2D Dipole Magnetic Flux
    DynoFetSplit,    // 2: Active JFET Dual-Gap Differential Magnetic Flux
    ElectroComb150V, // 3: 150V Polarized Variable-Aperture Electrostatic Comb
    TubeTriodeComb,  // 4: 140B Vacuum Triode Grid-Sagging Electrostatic Comb
    OpticalShutter,  // 5: Zero-Drag Infrared LED/Photocell Shadow Aperture
    PiezoBridge      // 6: Harp-Root Ceramic Contact Piezo + Bridge Body Resonance
};

struct VoiceParameters
{
    TransducerModel model          = TransducerModel::IronFork;
    PickupModel     pickupModel    = PickupModel::AutoMatched;
    float pickupDistance           = 0.55f; // 0.0 (Close / Warm Bark) .. 1.0 (Far / Pure Clean)
    float pickupSymmetry           = 0.35f; // 0.0 (Centered / Hollow Octave) .. 1.0 (Offset / Deep Fundamental)
    float coilInductance           = 0.62f; // 0.0 (Open Bright) .. 1.0 (Dark Dampened Warmth)
    float chimeLevel               = 0.50f; // 0.0 (Muted Bell) .. 1.0 (Sparkling Upper Overtone Tink)
    float bellDecay                = 0.38f; // 0.0 (10ms Woody Tock) .. 0.38 (Classic Tink) .. 1.0 (6.0s Crystal Bell)
    int   inharmAlgo               = 0;     // 0=Model/Beam, 1=StiffWire, 2=FreeBar, 3=GamelanPlate, 4=OctaveStack
    float inharmonicity            = 0.50f; // 0.0 (Pure Integer Harmonics 1:2:3:4:5) .. 0.5 (Natural) .. 1.0 (Stretched)
    float strikePosition           = 0.50f; // 0.0 (Root Bridge Bite) .. 0.5 (Classic Sweet Spot) .. 1.0 (Center Node Hollow)
    float pmMix                    = 0.00f; // 0.0 (Pure Physical) .. 1.0 (Parallel 2-Op Phase-Modulation Tone/Bell)
    int   pmRatio                  = 4;     // 0=1:1, 1=1:2, 2=1:3, 3=1:4, 4=1:7, 5=1:11, 6=1:14, 7=1:3.5
    float pmIndex                  = 0.48f; // 0.0 .. 1.0 (PM Bite / Modulation Depth, decays with Bell Decay)
    float velToLevel               = 1.00f; // 0.0 (Fixed Organ Volume) .. 1.0 (Natural Concert Dynamic Range)
    float velToTone                = 1.00f; // 0.0 .. 1.0 (Velocity -> Touch Bloom, Bark & PM Bite)
    float velToBell                = 1.00f; // 0.0 .. 1.0 (Velocity -> Bell Chime & Upper Overtone Excitation)
    float velToAction              = 1.00f; // 0.0 .. 1.0 (Velocity -> Key-On Wood Thud & Felt Scrape)
    float keyWoodLevel             = 0.58f; // 0.0 .. 1.0 (Wooden keystick bottoming + shared harp thud)
    float hammerHardness           = 0.42f; // 0.0 (Soft Felt) .. 1.0 (Hard 90-Duro / Bright Strike)
    float unevenness               = 0.55f; // 0.0 (Blueprint Ideal) .. 1.0 (Vintage Per-Key Seeded Variance)
    float strikeJitter             = 0.25f; // 0.0 (Identical Strikes) .. 1.0 (Organic Per-Strike Reed/Hammer Jitter)
    float tonebarSustain           = 0.60f; // 0.0 (Short 0.35s) .. 1.0 (Long Singing 14s)
    float releaseTime              = 0.20f; // 0.0 (8ms Tight Funk Mute) .. 1.0 (2.2s Loose Half-Damped Tail)
    float bloomThreshold           = 0.52f; // 0.0 (Always Full) .. 1.0 (Strong Thin-to-Full Sweet Spot)
    float damperNoiseLevel         = 0.52f; // 0.0 .. 1.0 (Sympathetic Harp Coupling & Note-Off Damper)
    float pedalNoiseLevel          = 0.38f; // 0.0 .. 1.0 (Sustain-Pedal Push-Rod Thump & 88-Felt Damper Brush)
    float a4TuningHz               = 440.0f; // 415.0 .. 466.0 Hz (12-TET Equal Temperament A4 Reference)
};

class CantileverVoice
{
public:
    static constexpr int kNumModes = 6;
    static constexpr int kNumUpperStr = 12; // Extra dispersive string harmonics n = 6..18 for Clavinet & CP-80!

    static ExciterFamily resolveExciterFamily(TransducerModel m)
    {
        switch (m)
        {
            case TransducerModel::ClavinetString:
            case TransducerModel::ClavTine:
                return ExciterFamily::ClavRubberTangent;
            case TransducerModel::VibraphoneBar:
            case TransducerModel::RosewoodMarimba:
            case TransducerModel::GlassCeleste:
                return ExciterFamily::AcousticMallet;
            case TransducerModel::KalimbaTine:
            case TransducerModel::StickyPad:
                return ExciterFamily::PluckNailPad;
            case TransducerModel::GlassHarmonica:
            case TransducerModel::MagneticBow:
                return ExciterFamily::ContinuousFrictionBow;
            default:
                return ExciterFamily::EpFeltHammer;
        }
    }

    struct TelemetrySample
    {
        float displacementY   = 0.0f;
        float airGapX         = 0.5f;
        float magneticFlux    = 0.0f;
        float inducedEmf      = 0.0f;
        float bodyBloom       = 0.5f;
        float hammerPos       = -1.0f;
        bool  hammerInContact = false;
        float modeAmps[kNumModes] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        float barkDrive       = 0.0f;
    };

    struct MicAcousticSample
    {
        float movements = 0.0f; // Felt slide, moving-reed hammer tap/scrub, pine keybed knock, damper kiss
        float faintReed = 0.0f; // Unamplified acoustic dipole singing of metal tine/reed & wooden lid air
        float keyPan    = 0.0f; // -0.45 (bass) .. +0.45 (treble) physical position on 88-key harp
    };

    static PickupModel resolvePickupModel(TransducerModel reed, PickupModel requested)
    {
        if (requested != PickupModel::AutoMatched)
            return requested;

        switch (reed)
        {
            case TransducerModel::IronFork:        return PickupModel::AlnicoCoil;
            case TransducerModel::BellDyno:        return PickupModel::DynoFetSplit;
            case TransducerModel::AmberReed:       return PickupModel::ElectroComb150V;
            case TransducerModel::VelvetReed:      return PickupModel::TubeTriodeComb;
            case TransducerModel::DualFlux:        return PickupModel::AutoMatched; // Special Dual Coil + Comb blend
            case TransducerModel::StickyPad:       return PickupModel::ElectroComb150V;
            case TransducerModel::ClavTine:        return PickupModel::DynoFetSplit;
            case TransducerModel::GlassCeleste:    return PickupModel::OpticalShutter;
            case TransducerModel::ElectricGrand:   return PickupModel::PiezoBridge;
            case TransducerModel::CrystalFmFlux:   return PickupModel::DynoFetSplit;
            case TransducerModel::KalimbaTine:     return PickupModel::PiezoBridge;
            case TransducerModel::MagneticBow:     return PickupModel::OpticalShutter;
            case TransducerModel::VibraphoneBar:   return PickupModel::OpticalShutter;
            case TransducerModel::RosewoodMarimba: return PickupModel::PiezoBridge;
            case TransducerModel::ClavinetString:  return PickupModel::AlnicoCoil;
            case TransducerModel::GlassHarmonica:  return PickupModel::OpticalShutter;
        }
        return PickupModel::AlnicoCoil;
    }

    static float getPmModulatorRatio(int ratioIdx)
    {
        static constexpr float kRatios[8] = {
            1.000f,  // 0: 1:1  Warm Organ / Synth
            2.000f,  // 1: 1:2  Electric Tine Octave
            3.000f,  // 2: 1:3  Woody Clarinet / Hollow Fifth
            4.000f,  // 3: 1:4  Glassy Double-Octave Bell
            7.003f,  // 4: 1:7  Classic DX Crystal Tine
            11.005f, // 5: 1:11 High Chime Sparkle
            14.008f, // 6: 1:14 Delicate Music-Box Tine
            3.500f   // 7: 1:3.5 Metallic Tubular Gong
        };
        return kRatios[std::max(0, std::min(7, ratioIdx))];
    }

    /**
     * Exact physical modal partial ratios [m0..m5] across 16 Resonator Models & 5 Inharmonicity Algorithms,
     * shared identically by real-time DSP and the Harmonic/Inharmonic UI Visualizer.
     */
    static void computePartialRatios(TransducerModel model,
                                     float inharmonicity,
                                     float unevenness,
                                     const KeyPhysicalProfile& prof,
                                     float outRatios[kNumModes],
                                     int inharmAlgo = 0)
    {
        float inharmSkew = 1.0f
                         + unevenness * ((prof.woodStiffnessRatio - 1.0f) * 0.16f
                                       + prof.reedSolderTipSkew * 0.048f);

        float nat2 = 2.001f, nat3 = 6.267f, nat4 = 17.548f, nat5 = 11.35f;
        switch (model)
        {
            case TransducerModel::BellDyno:
                nat2 = 2.001f; nat3 = 7.120f; nat4 = 18.35f; nat5 = 12.25f;
                break;
            case TransducerModel::AmberReed:
                nat2 = 2.005f; nat3 = 5.420f; nat4 = 14.80f; nat5 = 9.850f;
                break;
            case TransducerModel::VelvetReed:
                nat2 = 2.003f; nat3 = 5.180f; nat4 = 13.60f; nat5 = 8.900f;
                break;
            case TransducerModel::StickyPad:
                nat2 = 2.002f; nat3 = 5.280f; nat4 = 11.10f; nat5 = 7.650f;
                break;
            case TransducerModel::ClavTine:
                nat2 = 2.004f; nat3 = 3.016f; nat4 = 9.920f; nat5 = 5.860f;
                break;
            case TransducerModel::GlassCeleste:
                nat2 = 2.000f; nat3 = 3.998f; nat4 = 9.800f; nat5 = 6.010f;
                break;
            case TransducerModel::DualFlux:
                nat2 = 2.003f; nat3 = 5.880f; nat4 = 16.20f; nat5 = 10.60f;
                break;
            case TransducerModel::ElectricGrand:
                nat2 = 2.002f; nat3 = 3.006f; nat4 = 5.028f; nat5 = 4.014f;
                break;
            case TransducerModel::CrystalFmFlux:
                nat2 = 2.000f; nat3 = 4.002f; nat4 = 11.02f; nat5 = 7.008f;
                break;
            case TransducerModel::KalimbaTine:
                nat2 = 2.004f; nat3 = 2.925f; nat4 = 9.380f; nat5 = 5.840f;
                break;
            case TransducerModel::MagneticBow:
                nat2 = 2.000f; nat3 = 3.002f; nat4 = 8.018f; nat5 = 5.008f;
                break;
            case TransducerModel::VibraphoneBar:
                nat2 = 2.000f; nat3 = 3.998f; nat4 = 9.980f; nat5 = 6.020f;
                break;
            case TransducerModel::RosewoodMarimba:
                nat2 = 2.002f; nat3 = 3.995f; nat4 = 9.220f; nat5 = 6.450f;
                break;
            case TransducerModel::ClavinetString:
                nat2 = 2.001f; nat3 = 3.004f; nat4 = 5.020f; nat5 = 4.010f;
                break;
            case TransducerModel::GlassHarmonica:
                nat2 = 2.000f; nat3 = 3.000f; nat4 = 5.005f; nat5 = 4.002f;
                break;
            case TransducerModel::IronFork:
            default:
                nat2 = 2.001f; nat3 = 6.267f; nat4 = 17.548f; nat5 = 11.35f;
                break;
        }

        float inh = std::max(0.0f, std::min(1.0f, inharmonicity));
        float r2 = nat2, r3 = nat3, r4 = nat4, r5 = nat5;

        if (inharmAlgo == 1)
        {
            // 1: Stiff Piano Wire Dispersion: f_n = n * f0 * sqrt(1 + B*(n^2 - 1))
            float B = (inh <= 0.5f)
                ? (0.0018f * (inh * 2.0f))
                : (0.0018f + 0.0320f * std::pow((inh - 0.5f) * 2.0f, 1.8f));
            B *= inharmSkew;
            r2 = 2.0f * std::sqrt(1.0f + B * 3.0f);
            r3 = 3.0f * std::sqrt(1.0f + B * 8.0f);
            r5 = 4.0f * std::sqrt(1.0f + B * 15.0f);
            r4 = 5.0f * std::sqrt(1.0f + B * 24.0f);
        }
        else if (inharmAlgo == 2)
        {
            // 2: Free-Free Mallet / Tubular Chime Bar (1 : 2.756 : 5.404 : 8.933)
            nat2 = 2.000f;
            nat3 = 2.756f * inharmSkew;
            nat5 = 5.404f * inharmSkew;
            nat4 = 8.933f * inharmSkew;
            if (inh < 0.5f)
            {
                float t = inh * 2.0f;
                r2 = 2.0f;
                r3 = 3.0f + t * (nat3 - 3.0f);
                r5 = 4.0f + t * (nat5 - 4.0f);
                r4 = 5.0f + t * (nat4 - 5.0f);
            }
            else
            {
                float t = (inh - 0.5f) * 2.0f;
                r2 = 2.0f + t * 0.065f;
                r3 = nat3 + t * (3.42f * inharmSkew - nat3);
                r5 = nat5 + t * (6.88f * inharmSkew - nat5);
                r4 = nat4 + t * (11.65f * inharmSkew - nat4);
            }
        }
        else if (inharmAlgo == 3)
        {
            // 3: Bronze Gamelan / Circular Gong Plate (1 : 2.135 : 3.414 : 5.182 : 7.640)
            nat2 = 2.135f;
            nat3 = 3.414f * inharmSkew;
            nat5 = 5.182f * inharmSkew;
            nat4 = 7.640f * inharmSkew;
            if (inh < 0.5f)
            {
                float t = inh * 2.0f;
                r2 = 2.0f + t * (nat2 - 2.0f);
                r3 = 3.0f + t * (nat3 - 3.0f);
                r5 = 4.0f + t * (nat5 - 4.0f);
                r4 = 5.0f + t * (nat4 - 5.0f);
            }
            else
            {
                float t = (inh - 0.5f) * 2.0f;
                r2 = nat2 + t * (2.38f - nat2);
                r3 = nat3 + t * (3.92f * inharmSkew - nat3);
                r5 = nat5 + t * (6.15f * inharmSkew - nat5);
                r4 = nat4 + t * (9.45f * inharmSkew - nat4);
            }
        }
        else if (inharmAlgo == 4)
        {
            // 4: Octave & Quint Cathedral Stack (1 : 2 : 4 : 8 : 12)
            if (inh < 0.5f)
            {
                float t = inh * 2.0f;
                r2 = 2.000f;
                r3 = 3.000f + t * (4.000f - 3.000f);
                r5 = 4.000f + t * (8.000f - 4.000f);
                r4 = 6.000f + t * (12.000f - 6.000f);
            }
            else
            {
                float t = (inh - 0.5f) * 2.0f;
                r2 = 2.000f + t * 0.016f;
                r3 = (4.000f + t * 0.048f) * inharmSkew;
                r5 = (8.000f + t * 0.140f) * inharmSkew;
                r4 = (12.000f + t * 0.280f) * inharmSkew;
            }
        }
        else if (inharmAlgo == 5)
        {
            // 5: Odd Hollow Clarinet / Square Series (1 : 3 : 5 : 7 : 9)
            if (inh < 0.5f)
            {
                float t = inh * 2.0f;
                r2 = 3.000f + t * 0.003f;
                r3 = 5.000f + t * (5.016f * inharmSkew - 5.000f);
                r5 = 7.000f + t * (7.042f * inharmSkew - 7.000f);
                r4 = 9.000f + t * (9.085f * inharmSkew - 9.000f);
            }
            else
            {
                float t = (inh - 0.5f) * 2.0f;
                r2 = 3.003f + t * 0.055f;
                r3 = (5.016f + t * 0.360f) * inharmSkew;
                r5 = (7.042f + t * 0.820f) * inharmSkew;
                r4 = (9.085f + t * 1.480f) * inharmSkew;
            }
        }
        else
        {
            // 0: Natural Resonator Model / Cantilever Beam Physics
            nat3 *= inharmSkew;
            nat4 *= inharmSkew;
            nat5 *= inharmSkew;

            if (inh < 0.5f)
            {
                float t = inh * 2.0f;
                r2 = 2.000f + t * (nat2 - 2.000f);
                r3 = 3.000f + t * (nat3 - 3.000f);
                r5 = 4.000f + t * (nat5 - 4.000f);
                r4 = 5.000f + t * (nat4 - 5.000f);
            }
            else if (inh > 0.5f)
            {
                float t = (inh - 0.5f) * 2.0f;
                float bell2 = nat2 * 1.034f;
                float bell3 = std::max(nat3 * 1.32f, nat3 + 1.45f);
                float bell5 = std::max(nat5 * 1.36f, nat5 + 2.35f);
                float bell4 = std::max(nat4 * 1.38f, nat4 + 3.40f);
                r2 = nat2 + t * (bell2 - nat2);
                r3 = nat3 + t * (bell3 - nat3);
                r5 = nat5 + t * (bell5 - nat5);
                r4 = nat4 + t * (bell4 - nat4);
            }
        }

        outRatios[0] = 1.0f;
        outRatios[1] = 1.0f;
        outRatios[2] = r2;
        outRatios[3] = r3;
        outRatios[4] = r4;
        outRatios[5] = r5;
    }

    void prepare(double sampleRate)
    {
        sampleRate_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;
        dt_ = static_cast<float>(1.0 / sampleRate_);

        // Choose fixed physical base sub-step (~2.55 us) for sample-rate-invariant Hunt-Crossley hammer contact!
        contactSubSteps_ = std::max(4, static_cast<int>(std::round(dt_ / 0.00000255f)));
        subDt_ = dt_ / static_cast<float>(contactSubSteps_);
        activeSubSteps_ = contactSubSteps_;
        activeSubDt_    = subDt_;

        // Continuous parameter/envelope smoothers (zero click on moving-reed re-strike & live knob automation!)
        paramSlewCoeff_  = std::exp(-dt_ / 0.0032f);
        knobSlewCoeff_   = std::exp(-dt_ / 0.0055f);
        damperSlewCoeff_ = std::exp(-dt_ / 0.0022f);
        stealFadeCoeff_  = std::exp(-dt_ / 0.0014f);
        switchFadeCoeff_ = std::exp(-dt_ / 0.0045f);
        tubeSagAttack_   = std::exp(-dt_ / 0.0045f);
        tubeSagRelease_  = std::exp(-dt_ / 0.0850f);

        // Acoustic dipole radiation high-pass (~560 Hz) & hammer-tap acoustic filter (~2100 Hz)
        airDipoleHpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 560.0f * dt_);
        airCaseLpCoeff_   = std::exp(-2.0f * 3.14159265358979323846f * 5200.0f * dt_);
        tapLpCoeff_       = std::exp(-2.0f * 3.14159265358979323846f * 2800.0f * dt_);
        piezoBodyLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 780.0f * dt_);
        chimeAirLpCoeff_  = std::exp(-2.0f * 3.14159265358979323846f * 6800.0f * dt_);
        gourdBodyLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 310.0f * dt_);
        marimbaTubeLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 275.0f * dt_);
        clavBridgeLpCoeff_  = std::exp(-2.0f * 3.14159265358979323846f * 540.0f * dt_);
        bowAttackCoeff_   = std::exp(-dt_ / 0.055f);
        glassAttackCoeff_ = std::exp(-dt_ / 0.088f);
        pmAttackCoeff_    = std::exp(-dt_ / 0.0013f);

        action_.prepare(sampleRate_);
        reset();
    }

    void reset()
    {
        active_ = false;
        keyHeld_ = false;
        sustainedByPedal_ = false;
        resonatorAwake_ = false;
        isMutedByDamper_ = false;
        damperMuteBlend_ = 0.0f;
        midiNote_ = -1;
        voiceAge_ = 0;

        hammerFlightActive_ = false;
        hammerTouchedReed_  = false;
        stickyPluckActive_  = false;
        hammerPos_ = -0.25f;
        hammerVel_ = 0.0f;
        hammerFlightElapsed_ = 0.0f;
        hitTargetCoreAmp_ = 0.5f;
        strikeHardnessNorm_ = 0.5f;
        contactGrazeEnv_ = 0.0f;
        pitchChirpCents_ = 0.0f;
        targetPitchJitterCents_ = 0.0f;
        smoothPitchJitterCents_ = 0.0f;
        strikePosJitter_ = 0.0f;
        strikeHardnessJitter_ = 1.0f;
        strikeChimeJitter_ = 1.0f;
        targetBloom_ = smoothBloom_ = 0.5f;
        attackCushionEnv_ = 1.0f;

        for (int i = 0; i < kNumModes; ++i)
        {
            modeU_[i] = 0.0f;
            modeV_[i] = 0.0f;
        }
        for (int k = 0; k < kNumUpperStr; ++k)
        {
            strU_[k] = 0.0f;
            strV_[k] = 0.0f;
        }

        coilIc1eq_ = 0.0f;
        coilIc2eq_ = 0.0f;
        tubeIc1eq_ = 0.0f;
        tubeIc2eq_ = 0.0f;
        warmthLpState_ = 0.0f;
        sharedHarpBump_ = 0.0f;
        dcBlockX1_ = 0.0f;
        dcBlockY1_ = 0.0f;
        thinHpX1_  = 0.0f;
        thinHpY1_  = 0.0f;

        tubeSagEnv_ = 0.0f;
        piezoBodyState_ = 0.0f;
        gourdBodyState_ = 0.0f;
        marimbaTubeState_ = 0.0f;
        clavBridgeState_  = 0.0f;
        vibeMotorPhase_   = 0.0f;
        bowSustainEnv_  = 0.0f;
        airDipoleX1_ = airDipoleY1_ = 0.0f;
        airDipole2X1_ = airDipole2Y1_ = 0.0f;
        airCaseLp_ = 0.0f;
        tapLpState_ = 0.0f;
        chimeAirLpState_ = 0.0f;

        pmCarrierPhase_ = 0.0f;
        pmModPhase_     = 0.0f;
        pmBodyCarPhase_ = 0.0f;
        pmBodyModPhase_ = 0.0f;
        pmPrevMod_      = 0.0f;
        pmPrevBodyMod_  = 0.0f;
        pmCarrierState_ = 0.0f;
        pmCarrierLag_   = 0.0f;
        pmModState_     = 0.0f;
        pmModLag_       = 0.0f;
        pmSwitchTail_   = 0.0f;
        lastPmOut_      = 0.0f;
        lastPmRatio_    = 4;
        sPmMix_         = 0.0f;
        sPmIndex_       = 0.48f;
        bowTargetLevel_ = 0.78f;

        stealTailL_ = 0.0f;
        stealTailR_ = 0.0f;
        lastOutL_ = 0.0f;
        lastOutR_ = 0.0f;
        switchTail_ = 0.0f;
        lastPickupOut_ = 0.0f;
        smoothParamsInit_ = false;

        action_.reset();
    }

    void noteOn(int midiNote,
                float velocity01,
                const VoiceParameters& params,
                const KeyPhysicalProfile& profile)
    {
        const bool sameNoteRetrigger = (active_ && resonatorAwake_ && midiNote_ == midiNote);
        const bool stolenFromOtherNote = (active_ && resonatorAwake_ && midiNote_ != midiNote);

        if (stolenFromOtherNote)
        {
            // Smoothly decay previous note's instantaneous output over ~4 ms while resetting modes for new pitch
            stealTailL_ += lastOutL_;
            stealTailR_ += lastOutR_;
            for (int i = 0; i < kNumModes; ++i)
            {
                modeU_[i] = 0.0f;
                modeV_[i] = 0.0f;
            }
            for (int k = 0; k < kNumUpperStr; ++k)
            {
                strU_[k] = 0.0f;
                strV_[k] = 0.0f;
            }
            coilIc1eq_ = coilIc2eq_ = tubeIc1eq_ = tubeIc2eq_ = warmthLpState_ = 0.0f;
            dcBlockX1_ = dcBlockY1_ = thinHpX1_ = thinHpY1_ = 0.0f;
            marimbaTubeState_ = clavBridgeState_ = gourdBodyState_ = 0.0f;
            pmCarrierPhase_ = pmModPhase_ = pmBodyCarPhase_ = pmBodyModPhase_ = 0.0f;
            pmPrevMod_ = pmPrevBodyMod_ = 0.0f;
            pmCarrierState_ = pmCarrierLag_ = pmModState_ = pmModLag_ = 0.0f;
            pmSwitchTail_ = lastPmOut_ = 0.0f;
            resonatorAwake_ = false;
            hammerFlightActive_ = false;
            stickyPluckActive_ = false;
            action_.reset();
        }

        midiNote_ = midiNote;
        rawVelocity_ = std::max(0.01f, std::min(1.0f, velocity01));
        active_ = true;
        keyHeld_ = true;
        sustainedByPedal_ = false;
        // CRITICAL FIX: Keep resonatorAwake_ TRUE if this reed is already vibrating so it continues
        // ringing smoothly in phase during the 1-5 ms hammer escapement flight!
        if (!sameNoteRetrigger)
            resonatorAwake_ = false;

        // Lift damper smoothly off the vibrating reed as key descends
        isMutedByDamper_ = false;
        voiceAge_ = 0;
        profile_ = profile;
        cachedParams_ = params;

        // Deterministic seed-driven per-strike micro-variation (round-robin hammer tracking, felt patch & reed micro-drift)
        float jAmt = params.strikeJitter;
        strikePosJitter_        = 0.020f * jAmt * nextStrikeBi();
        strikeHardnessJitter_   = std::max(0.75f, 1.0f + 0.14f * jAmt * nextStrikeBi());
        strikeChimeJitter_      = std::max(0.72f, 1.0f + 0.18f * jAmt * nextStrikeBi());
        targetPitchJitterCents_ = 1.40f * jAmt * nextStrikeBi();
        if (!sameNoteRetrigger)
            smoothPitchJitterCents_ = targetPitchJitterCents_;

        // Stereo pan from harp position
        pan_ = profile.panPosition;
        float panAngle = (pan_ + 1.0f) * (0.25f * 3.14159265358979323846f);
        panGainL_ = std::cos(panAngle);
        panGainR_ = std::sin(panAngle);

        bool isPluckedPad = (params.model == TransducerModel::StickyPad
                          || params.model == TransducerModel::KalimbaTine);

        if (!sameNoteRetrigger)
            bowSustainEnv_ = 0.0f;

        // Trigger model-appropriate physical exciter mechanics (EP Hammer, Clav Tangent, Mallet, Pluck, or Pure Friction Swell!)
        if (!sameNoteRetrigger)
            sA4TuningHz_ = std::max(415.0f, std::min(466.0f, params.a4TuningHz));
        action_.triggerKeyDown(midiNote, rawVelocity_, params.unevenness, params.hammerHardness,
                               isPluckedPad, profile, params.velToAction, resolveExciterFamily(params.model), sA4TuningHz_);

        updateLiveParameters(params);

        if (!sameNoteRetrigger)
        {
            smoothBloom_ = targetBloom_;
            sPickupDist_  = params.pickupDistance;
            sPickupSym_   = params.pickupSymmetry;
            sCoilInd_     = params.coilInductance;
            sChimeLevel_  = params.chimeLevel;
            sStrikePos_   = params.strikePosition;
            sPmMix_       = params.pmMix;
            sPmIndex_     = params.pmIndex;
            sCoilA1_      = coilA1_;
            sCoilA2_      = coilA2_;
            sCoilA3_      = coilA3_;
            sCoilG_       = targetCoilG_;
            sCoilK_       = targetCoilK_;
            sWarmthLpCoeff_ = warmthLpCoeff_;
            lastModel_    = params.model;
            lastPickup_   = params.pickupModel;
            lastPmRatio_  = params.pmRatio;
            smoothParamsInit_ = true;
            switchTail_   = 0.0f;
            lastPickupOut_ = 0.0f;
            pmSwitchTail_ = 0.0f;
            lastPmOut_    = 0.0f;
            pmCarrierPhase_ = 0.0f;
            pmModPhase_     = 0.0f;
            pmBodyCarPhase_ = 0.0f;
            pmBodyModPhase_ = 0.0f;
            pmPrevMod_      = 0.0f;
            pmPrevBodyMod_  = 0.0f;
            pmCarrierState_ = pmCarrierLag_ = 0.0f;
            pmModState_     = pmModLag_     = 0.0f;
        }
    }

    void noteOff(bool sustainPedalDown)
    {
        keyHeld_ = false;
        if (sustainPedalDown)
        {
            sustainedByPedal_ = true;
            return;
        }

        triggerDamperMute();
    }

    void releaseFromSustainPedal()
    {
        if (sustainedByPedal_ && !keyHeld_)
        {
            sustainedByPedal_ = false;
            triggerDamperMute();
        }
    }

    void setKeyProfile(const KeyPhysicalProfile& profile)
    {
        profile_ = profile;
    }

    void seedStrikeRng(uint32_t seedSalt)
    {
        strikeRngState_ = (seedSalt == 0u) ? 0x9E3779B9u : seedSalt;
    }

    /**
     * Updates active voice filter cutoffs, sustain decays, pitch unevenness, and bloom
     * in REAL TIME on every audio block so turning any knob while notes are ringing works immediately!
     */
    void updateLiveParameters(const VoiceParameters& params)
    {
        if (!active_ || midiNote_ < 0)
            return;

        cachedParams_ = params;
        PickupModel resolvedPickup = resolvePickupModel(params.model, params.pickupModel);

        // 1. Live Tuning (12-TET A4 Reference) & Seeded Unevenness + Per-Strike Micro-Drift + Tangential Clav-Bar Pitch Chirp
        float totalCents = params.unevenness * (profile_.railsbackCents + profile_.vintageDetuneCents * 3.8f)
                         + smoothPitchJitterCents_
                         + pitchChirpCents_;
        f0_ = sA4TuningHz_ * std::pow(2.0f, (static_cast<float>(midiNote_ - 69) + totalCents * 0.01f) / 12.0f);

        bool isFlatReed = (params.model == TransducerModel::AmberReed
                        || params.model == TransducerModel::VelvetReed
                        || params.model == TransducerModel::StickyPad
                        || params.model == TransducerModel::KalimbaTine
                        || params.model == TransducerModel::RosewoodMarimba);

        // 2. Live Tonebar & Cantilever Sustain Decay (Optical pickup adds +15% zero-magnetic-drag sustain!)
        float kDecay = 26.0f;
        switch (params.model)
        {
            case TransducerModel::IronFork:        kDecay = 26.0f; break;
            case TransducerModel::BellDyno:        kDecay = 29.0f; break;
            case TransducerModel::AmberReed:       kDecay = 16.5f; break;
            case TransducerModel::VelvetReed:      kDecay = 14.5f; break;
            case TransducerModel::DualFlux:        kDecay = 24.0f; break;
            case TransducerModel::StickyPad:       kDecay = 15.5f; break;
            case TransducerModel::ClavTine:        kDecay = 14.0f; break;
            case TransducerModel::GlassCeleste:    kDecay = 27.5f; break;
            case TransducerModel::ElectricGrand:   kDecay = 31.0f; break;
            case TransducerModel::CrystalFmFlux:   kDecay = 28.5f; break;
            case TransducerModel::KalimbaTine:     kDecay = 18.0f; break;
            case TransducerModel::MagneticBow:     kDecay = 32.0f; break;
            case TransducerModel::VibraphoneBar:   kDecay = 30.5f; break;
            case TransducerModel::RosewoodMarimba: kDecay = 11.5f; break;
            case TransducerModel::ClavinetString:  kDecay = 17.5f; break;
            case TransducerModel::GlassHarmonica:  kDecay = 33.5f; break;
        }
        if (resolvedPickup == PickupModel::OpticalShutter)
            kDecay *= 1.15f; // Zero magnetic eddy-current pull

        float sustainScale = 0.12f + 1.65f * (params.tonebarSustain * params.tonebarSustain);
        // Gentle f0^0.36 treble decay curve (calibrated at C4=261.6 Hz) + treble bell ring floor so high notes sing!
        float pitchDecayDenom = 16.17f * std::pow(std::max(27.5f, f0_) / 261.63f, 0.36f);
        float tauFund = (kDecay / pitchDecayDenom) * sustainScale
                      * (1.0f + params.unevenness * (profile_.decayVarRatio - 1.0f));
        float minTrebleRing = (0.16f + 0.55f * params.tonebarSustain) * (isFlatReed ? 0.72f : 1.0f);
        tauFund = std::max(minTrebleRing, tauFund);

        float hfModeDamp = 1.0f - 0.68f * params.coilInductance;
        float beatHz = profile_.tonebarBeatHz * (0.4f + 1.1f * params.unevenness);
        if (params.model == TransducerModel::GlassCeleste
         || params.model == TransducerModel::CrystalFmFlux
         || params.model == TransducerModel::VibraphoneBar
         || params.model == TransducerModel::GlassHarmonica)
            beatHz *= 0.45f;
        else if (params.model == TransducerModel::ElectricGrand || params.model == TransducerModel::ClavinetString)
            beatHz *= 0.65f; // Natural unison piano/clav wire chorusing

        float reedUpperQSkew = 1.0f + params.unevenness * (profile_.reedDampingSkew - 1.0f);

        // Unified Partial Eigenfrequencies across 16 Resonator Models & 6 Inharmonicity Algorithms
        float partialRatios[kNumModes];
        computePartialRatios(params.model, params.inharmonicity, params.unevenness, profile_, partialRatios, params.inharmAlgo);

        float modeFreqs[kNumModes];
        modeFreqs[0] = std::max(20.0f, f0_ - 0.45f * beatHz);
        modeFreqs[1] = f0_ + 0.55f * beatHz;
        for (int m = 2; m < kNumModes; ++m)
            modeFreqs[m] = f0_ * partialRatios[m];

        float upperSustainBoost = 1.0f;
        if (params.model == TransducerModel::GlassCeleste
         || params.model == TransducerModel::CrystalFmFlux
         || params.model == TransducerModel::ElectricGrand
         || params.model == TransducerModel::GlassHarmonica)
        {
            upperSustainBoost = 1.75f;
        }
        else if (params.model == TransducerModel::VibraphoneBar || params.model == TransducerModel::ClavinetString)
        {
            upperSustainBoost = 1.55f;
        }
        else if (params.model == TransducerModel::ClavTine || params.model == TransducerModel::KalimbaTine)
        {
            upperSustainBoost = 1.45f;
        }
        else if (params.model == TransducerModel::RosewoodMarimba)
        {
            // Authentic concert marimba: 4f undercut overtone decays into a warm woody knock (~75 ms) while 1f tube sings!
            upperSustainBoost = 0.34f;
        }
        else if (params.model == TransducerModel::AmberReed || params.model == TransducerModel::VelvetReed)
        {
            // Authentic Wurlitzer 200A/140B: lead pyramid solder at the reed tip heavily damps high cantilever tink!
            // (Brightness comes from narrow electrostatic comb-slot rasp rather than Rhodes bell tink!)
            upperSustainBoost = (params.bellDecay > 0.65f) ? 0.85f : 0.28f;
        }

        // Independent Physical Bell Decay Time (params.bellDecay: 0.0 -> 10 ms dry woody tock, 0.38 -> ~115 ms classic tink, 1.0 -> 6.0 s crystal bell)
        float bellTauBase = 0.010f * std::pow(600.0f, std::max(0.0f, std::min(1.0f, params.bellDecay)));
        float bellPitchScale = std::pow(261.63f / std::max(65.0f, f0_), 0.22f);
        float tauBell = bellTauBase * bellPitchScale * upperSustainBoost * reedUpperQSkew * (0.38f + 0.62f * hfModeDamp);

        float modeTaus[kNumModes] = {
            tauFund,
            tauFund * (isFlatReed ? 0.65f : 0.85f),
            tauFund * (isFlatReed ? 0.26f : 0.34f) * (0.60f + 0.80f * params.bellDecay) * (0.5f + 0.5f * hfModeDamp) * reedUpperQSkew,
            tauBell * (isFlatReed ? 0.85f : 1.12f),
            tauBell * 0.54f,
            tauBell * 0.78f
        };

        // Adaptive sub-stepping for stiff high-register reeds (>1 kHz) so sub-step integration stays exact up to C8 (4186 Hz)
        int pitchSubMult = (f0_ > 2200.0f) ? 3 : ((f0_ > 1050.0f) ? 2 : 1);
        activeSubSteps_ = contactSubSteps_ * pitchSubMult;
        activeSubDt_    = dt_ / static_cast<float>(activeSubSteps_);

        // Physical Release Time (felt damper stiffness / bridle-strap clearance):
        // Sweeps exponentially from 8 ms (0.0 = Tight Funk Mute) -> 24 ms (0.20 = Classic Vintage) -> 2.20 s (1.0 = Loose Singing Tail)
        float baseRelSec = 0.008f * std::pow(275.0f, params.releaseTime);
        float normKeyRel = std::max(0.0f, std::min(1.0f, (static_cast<float>(midiNote_) - 21.0f) / 87.0f));
        float fundReleaseTau = baseRelSec * (1.16f - 0.28f * normKeyRel);

        float audibleCeiling = std::min(static_cast<float>(sampleRate_ * 0.45), 16500.0f);
        for (int m = 0; m < kNumModes; ++m)
        {
            if (modeFreqs[m] >= audibleCeiling)
            {
                modeEnabled_[m] = false;
                continue;
            }
            modeEnabled_[m] = true;
            float tau = std::max(0.003f, modeTaus[m]);
            // Upper overtones damp faster against soft wool felt than the fundamental, and release never exceeds held sustain!
            float damperTau = std::min(tau, std::max(0.002f, fundReleaseTau / (1.0f + 0.90f * static_cast<float>(m))));

            float w = 2.0f * 3.14159265358979323846f * modeFreqs[m] * dt_;
            modeCos_[m] = std::cos(w);
            modeSin_[m] = std::sin(w);
            modeDecay_[m] = std::exp(-dt_ / tau);
            modeDamperDecay_[m] = std::exp(-dt_ / damperTau);

            float wSub = 2.0f * 3.14159265358979323846f * modeFreqs[m] * activeSubDt_;
            subCos_[m] = std::cos(wSub);
            subSin_[m] = std::sin(wSub);
            subDecay_[m] = std::exp(-activeSubDt_ / tau);
        }

        // Dispersive Upper String Harmonics (n = 6..18) for Clavinet D6 & CP-80 Electric Grand!
        isStringModel_ = (params.model == TransducerModel::ClavinetString
                       || params.model == TransducerModel::ElectricGrand);
        if (isStringModel_)
        {
            static constexpr float kStrHarms[kNumUpperStr] = {
                6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 18.0f
            };
            float baseB = (params.model == TransducerModel::ElectricGrand) ? 0.00034f : 0.00018f;
            float strB = baseB * (0.25f + 1.50f * params.inharmonicity) * std::pow(std::max(55.0f, f0_) / 261.63f, 0.45f);
            float strCeiling = std::min(static_cast<float>(sampleRate_ * 0.44), 16200.0f);

            for (int k = 0; k < kNumUpperStr; ++k)
            {
                float n = kStrHarms[k];
                float fn = f0_ * n * std::sqrt(1.0f + strB * (n * n - 1.0f));
                if (fn >= strCeiling)
                {
                    strEnabled_[k] = false;
                    continue;
                }
                strEnabled_[k] = true;
                float strTau = std::max(0.005f, tauFund * (1.85f / (1.0f + 0.34f * n)) * (0.45f + 0.75f * hfModeDamp));
                float strRelTau = std::min(strTau, std::max(0.002f, fundReleaseTau / (1.0f + 0.55f * n)));

                float w = 2.0f * 3.14159265358979323846f * fn * dt_;
                strCos_[k] = std::cos(w);
                strSin_[k] = std::sin(w);
                strDecay_[k] = std::exp(-dt_ / strTau);
                strDamperDecay_[k] = std::exp(-dt_ / strRelTau);

                float wSub = 2.0f * 3.14159265358979323846f * fn * activeSubDt_;
                strSubCos_[k] = std::cos(wSub);
                strSubSin_[k] = std::sin(wSub);
                strSubDecay_[k] = std::exp(-activeSubDt_ / strTau);
            }
        }

        // Pitch-Tracked f0 Quarter-Wave Helmholtz Resonator Tube SVF (for Marimba, Vibraphone & Celesta Box!)
        {
            float fTube = std::max(45.0f, std::min(static_cast<float>(sampleRate_ * 0.38), f0_));
            float qTube = (params.model == TransducerModel::VibraphoneBar) ? 5.8f
                        : ((params.model == TransducerModel::RosewoodMarimba) ? 4.6f : 3.2f);
            float gT = std::tan(3.14159265358979323846f * fTube * dt_);
            tubeK_  = 1.0f / qTube;
            tubeA1_ = 1.0f / (1.0f + gT * (gT + tubeK_));
            tubeA2_ = gT * tubeA1_;
            tubeA3_ = gT * tubeA2_;
        }

        // Live PM Carrier & Modulator decay coefficients (shared with Sustain, Release & Bell Decay!)
        float pmCarrierTau = std::max(0.015f, tauFund);
        float pmCarrierRelTau = std::min(pmCarrierTau, std::max(0.004f, fundReleaseTau));
        float pmModTau = std::max(0.012f, std::min(6.5f, tauBell * 1.45f));
        float pmModRelTau = std::min(pmModTau, std::max(0.003f, fundReleaseTau * 0.55f));
        pmCarrierDecay_       = std::exp(-dt_ / pmCarrierTau);
        pmCarrierDamperDecay_ = std::exp(-dt_ / pmCarrierRelTau);
        pmModDecay_           = std::exp(-dt_ / pmModTau);
        pmModDamperDecay_     = std::exp(-dt_ / pmModRelTau);

        // Graded 88-key treble hammer hardness (above C4=60, real Rhodes/Wurli hammers grade toward hard 90-duro tips)
        float trebleGrade = std::max(0.0f, std::min(1.0f, (static_cast<float>(midiNote_) - 60.0f) / 48.0f));
        float gradedHammerParam = params.hammerHardness + trebleGrade * (1.0f - params.hammerHardness) * 0.65f;

        // 3. Live Body Emergence driven by Velocity->Tone AND instantaneous vibrating reed energy
        // (Guarantees an already-blooming loud reed NEVER suddenly thins out before/during a soft grazing re-strike!)
        float effVel = action_.getEffectiveHammerVel();
        float vTone = (1.0f - params.velToTone) * 0.78f + params.velToTone * effVel;
        float liveReedCore = resonatorAwake_
            ? std::max(std::sqrt(modeU_[0] * modeU_[0] + modeV_[0] * modeV_[0])
                     + 0.45f * std::sqrt(modeU_[1] * modeU_[1] + modeV_[1] * modeV_[1]),
                       std::max(0.0f, pmCarrierState_ - pmCarrierLag_) * params.pmMix)
            : 0.0f;
        float bloomDriveVel = resonatorAwake_
            ? std::max(vTone, std::min(1.0f, liveReedCore * 1.30f))
            : vTone;
        float keyMass = (1.0f + params.unevenness * (profile_.woodMassRatio - 1.0f) * 1.5f) * (1.0f - 0.25f * trebleGrade);
        float pivot = 0.08f + 0.56f * params.bloomThreshold * keyMass;
        float ratio = bloomDriveVel / std::max(0.06f, pivot);
        float r4 = (ratio * ratio) * (ratio * ratio);
        float hillBloom = 0.06f + 0.94f * (r4 / (1.0f + r4));
        targetBloom_ = (1.0f - params.bloomThreshold) * 0.95f + params.bloomThreshold * hillBloom;

        // 4. Key-Tracked Pickup Inductance / Warmth Filter (NEVER cuts below the note's own fundamental f0_!)
        float hammerSpecScale = 0.55f + 1.15f * (gradedHammerParam * gradedHammerParam);
        float pickupOpenBoost = (resolvedPickup == PickupModel::OpticalShutter
                              || resolvedPickup == PickupModel::DynoFetSplit
                              || resolvedPickup == PickupModel::PiezoBridge) ? 1.38f : 1.0f;
        float fCoil = (6800.0f * std::pow(0.068f, params.coilInductance) + 0.25f * f0_) * hammerSpecScale * pickupOpenBoost;
        // Key-tracked fundamental protection floor: Warmth damps harsh overtones without ever erasing C6-C8 fundamentals!
        float minPitchCutoff = f0_ * (1.90f + 1.85f * (1.0f - params.coilInductance));
        fCoil = std::max(minPitchCutoff, fCoil);
        float nyquistSafeMax = std::min(16500.0f, static_cast<float>(sampleRate_ * 0.44));
        fCoil = std::max(320.0f, std::min(nyquistSafeMax, fCoil));
        float qCoil = (resolvedPickup == PickupModel::OpticalShutter)
                    ? 0.58f
                    : (0.65f + 0.45f * gradedHammerParam);
        setupCoilSvf(fCoil, qCoil);

        float fWarmth = std::min(nyquistSafeMax, fCoil * (1.28f + 0.5f * gradedHammerParam));
        warmthLpCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * fWarmth * dt_);

        float attackTau = (0.00035f + 0.0055f * std::pow(1.0f - gradedHammerParam, 2.0f)) * (1.0f - 0.72f * trebleGrade);
        attackEnvCoeff_ = std::exp(-dt_ / std::max(0.00012f, attackTau));

        dcBlockCoeff_ = std::exp(-2.0f * 3.14159265358979323846f * 20.0f * dt_);
        thinHpCoeff_  = std::exp(-2.0f * 3.14159265358979323846f * 380.0f * dt_);
    }

    void injectSharedHarpThud(int struckMidiNote, float harpRailDispl, float sympatheticLevel)
    {
        if (!active_ || !resonatorAwake_)
            return;

        float noteDist = static_cast<float>(std::abs(midiNote_ - struckMidiNote));
        float spatialCoupling = std::exp(-noteDist / 16.0f);
        sharedHarpBump_ = harpRailDispl * spatialCoupling * (0.15f + 0.65f * sympatheticLevel);
    }

    void renderSample(const VoiceParameters& params,
                      float& outDiL,
                      float& outDiR,
                      float& outSharedHarpImpulse,
                      MicAcousticSample& outMic,
                      TelemetrySample* telemetry = nullptr)
    {
        outMic = {};
        outMic.keyPan = pan_;

        // Smooth decay of any stolen-voice residual tail (prevents clicks even at 33+ note polyphony)
        if (std::abs(stealTailL_) > 1e-6f || std::abs(stealTailR_) > 1e-6f)
        {
            stealTailL_ *= stealFadeCoeff_;
            stealTailR_ *= stealFadeCoeff_;
            outDiL += stealTailL_;
            outDiR += stealTailR_;
        }

        if (!active_)
            return;

        ++voiceAge_;

        // Smooth damper mute transition (no decay-rate jump on fast pedal/retrigger)
        float targetMute = isMutedByDamper_ ? 1.0f : 0.0f;
        damperMuteBlend_ = damperSlewCoeff_ * damperMuteBlend_ + (1.0f - damperSlewCoeff_) * targetMute;

        // Smooth bloom, per-strike pitch micro-drift & live voice knobs (zero zipper/pop; NO external velGain drop!)
        smoothBloom_            = paramSlewCoeff_ * smoothBloom_            + (1.0f - paramSlewCoeff_) * targetBloom_;
        smoothPitchJitterCents_ = paramSlewCoeff_ * smoothPitchJitterCents_ + (1.0f - paramSlewCoeff_) * targetPitchJitterCents_;

        if (!smoothParamsInit_)
        {
            sPickupDist_ = params.pickupDistance;
            sPickupSym_  = params.pickupSymmetry;
            sCoilInd_    = params.coilInductance;
            sChimeLevel_ = params.chimeLevel;
            sStrikePos_  = params.strikePosition;
            sPmMix_      = params.pmMix;
            sPmIndex_    = params.pmIndex;
            sA4TuningHz_ = std::max(415.0f, std::min(466.0f, params.a4TuningHz));
            sCoilA1_     = coilA1_;
            sCoilA2_     = coilA2_;
            sCoilA3_     = coilA3_;
            sCoilG_      = targetCoilG_;
            sCoilK_      = targetCoilK_;
            sWarmthLpCoeff_ = warmthLpCoeff_;
            lastModel_   = params.model;
            lastPickup_  = params.pickupModel;
            lastPmRatio_ = params.pmRatio;
            smoothParamsInit_ = true;
        }
        else
        {
            sPickupDist_ += (1.0f - knobSlewCoeff_) * (params.pickupDistance - sPickupDist_);
            sPickupSym_  += (1.0f - knobSlewCoeff_) * (params.pickupSymmetry - sPickupSym_);
            sCoilInd_    += (1.0f - knobSlewCoeff_) * (params.coilInductance - sCoilInd_);
            sChimeLevel_ += (1.0f - knobSlewCoeff_) * (params.chimeLevel     - sChimeLevel_);
            sStrikePos_  += (1.0f - knobSlewCoeff_) * (params.strikePosition - sStrikePos_);
            sPmMix_      += (1.0f - knobSlewCoeff_) * (params.pmMix          - sPmMix_);
            sPmIndex_    += (1.0f - knobSlewCoeff_) * (params.pmIndex        - sPmIndex_);
            sWarmthLpCoeff_ += (1.0f - knobSlewCoeff_) * (warmthLpCoeff_ - sWarmthLpCoeff_);
            if (std::abs(targetCoilG_ - sCoilG_) > 1e-5f || std::abs(targetCoilK_ - sCoilK_) > 1e-5f)
            {
                sCoilG_ += (1.0f - knobSlewCoeff_) * (targetCoilG_ - sCoilG_);
                sCoilK_ += (1.0f - knobSlewCoeff_) * (targetCoilK_ - sCoilK_);
                sCoilA1_ = 1.0f / (1.0f + sCoilG_ * (sCoilG_ + sCoilK_));
                sCoilA2_ = sCoilG_ * sCoilA1_;
                sCoilA3_ = sCoilG_ * sCoilA2_;
            }
        }

        // Smoothly glide A4 reference tuning & decay tangential clav pitch chirp if active
        const float targetA4 = std::max(415.0f, std::min(466.0f, params.a4TuningHz));
        const bool a4Moving  = (std::abs(targetA4 - sA4TuningHz_) > 0.002f);
        if (a4Moving || std::abs(pitchChirpCents_) > 0.02f)
        {
            if (a4Moving)
                sA4TuningHz_ += (1.0f - knobSlewCoeff_) * (targetA4 - sA4TuningHz_);
            if (std::abs(pitchChirpCents_) > 0.02f)
                pitchChirpCents_ *= std::exp(-dt_ / 0.014f);

            float totalCents = params.unevenness * (profile_.railsbackCents + profile_.vintageDetuneCents * 3.8f)
                             + smoothPitchJitterCents_
                             + pitchChirpCents_;
            float fNew = sA4TuningHz_ * std::pow(2.0f, (static_cast<float>(midiNote_ - 69) + totalCents * 0.01f) / 12.0f);
            float ratio = fNew / std::max(20.0f, f0_);
            f0_ = fNew;
            int modeLimit = a4Moving ? kNumModes : 3;
            for (int m = 0; m < modeLimit; ++m)
            {
                if (!modeEnabled_[m]) continue;
                float curW = std::atan2(modeSin_[m], modeCos_[m]) * ratio;
                modeCos_[m] = std::cos(curW);
                modeSin_[m] = std::sin(curW);
            }
            if (a4Moving && isStringModel_)
            {
                for (int k = 0; k < kNumUpperStr; ++k)
                {
                    if (!strEnabled_[k]) continue;
                    float curW = std::atan2(strSin_[k], strCos_[k]) * ratio;
                    strCos_[k] = std::cos(curW);
                    strSin_[k] = std::sin(curW);
                }
            }
        }

        // 1. Advance 4-stage wooden key & hammer action mechanics
        auto actOut = action_.processSample();
        outSharedHarpImpulse += actOut.harpRailImpactImpulse;

        // 2. Launch true Moving-Reed Hunt-Crossley Hammer Flight (or Sticky-Pad Pluck) when action reaches strike point!
        if (actOut.hammerStrikeNow)
        {
            beginHammerOrPluckInteraction(actOut.effectiveHammerVel, params);
            resonatorAwake_ = true;
        }

        float pickupOut = 0.0f;
        float coreDispY = 0.0f;
        float coreVelY  = 0.0f;
        float bellChimeLinear = 0.0f;
        float maxModeEnergy = 0.0f;
        float contactTapAcoustic = 0.0f;

        float liveHardness = std::max(0.02f, std::min(1.0f, params.hammerHardness * profile_.hammerDurometer * strikeHardnessJitter_));
        float seededReedChime = (1.0f + params.unevenness * (profile_.reedChimeVar - 1.0f)) * strikeChimeJitter_;
        // Energy-compensated bell chime gain: strong audible 0->100% authority without peak explosion on multi-second Bell Decay!
        float bellEnergyComp = 1.0f / (1.0f + 0.52f * sChimeLevel_ * params.bellDecay * params.bellDecay);
        float chimeKnobScale = (0.55f * sChimeLevel_ + 1.55f * (sChimeLevel_ * sChimeLevel_))
                             * seededReedChime * bellEnergyComp;
        float liveChimeGain = (0.42f + 0.95f * liveHardness)
                            * (1.0f - 0.30f * sCoilInd_)
                            * chimeKnobScale;

        if (resonatorAwake_)
        {
            attackCushionEnv_ = 1.0f - attackEnvCoeff_ * (1.0f - attackCushionEnv_);

            // 3A. Sub-stepped physical Moving-Reed Hunt-Crossley Hammer Collision (or Sticky-Pad Peel)
            if (hammerFlightActive_)
            {
                contactTapAcoustic = stepMovingReedHammerCollision();
            }
            else if (stickyPluckActive_)
            {
                contactTapAcoustic = stepStickyPadPluck();
            }
            else
            {
                // Standard free/damped 6-mode cantilever rotation when hammer is not in contact
                for (int m = 0; m < kNumModes; ++m)
                {
                    if (!modeEnabled_[m])
                        continue;

                    float u = modeU_[m];
                    float v = modeV_[m];

                    float r = modeDecay_[m] + damperMuteBlend_ * (modeDamperDecay_[m] - modeDecay_[m]);
                    float uNext = r * (modeCos_[m] * u - modeSin_[m] * v);
                    float vNext = r * (modeSin_[m] * u + modeCos_[m] * v);

                    modeU_[m] = uNext;
                    modeV_[m] = vNext;
                }

                // Advance upper dispersive string harmonics (n = 6..18) for Clavinet D6 & CP-80 Electric Grand!
                if (isStringModel_)
                {
                    for (int k = 0; k < kNumUpperStr; ++k)
                    {
                        if (!strEnabled_[k])
                            continue;
                        float u = strU_[k];
                        float v = strV_[k];
                        float r = strDecay_[k] + damperMuteBlend_ * (strDamperDecay_[k] - strDecay_[k]);
                        strU_[k] = r * (strCos_[k] * u - strSin_[k] * v);
                        strV_[k] = r * (strSin_[k] * u + strCos_[k] * v);
                    }
                }

                // E-Flux Magnetic Bow OR Singing Glass Harmonica: phase-locked continuous sustain while held!
                if (params.model == TransducerModel::MagneticBow || params.model == TransducerModel::GlassHarmonica)
                {
                    const bool isGlass = (params.model == TransducerModel::GlassHarmonica);
                    float attCoeff = isGlass ? glassAttackCoeff_ : bowAttackCoeff_;
                    float targetBow = isMutedByDamper_ ? 0.0f : 1.0f;
                    bowSustainEnv_ = attCoeff * bowSustainEnv_ + (1.0f - attCoeff) * targetBow;
                    if (bowSustainEnv_ > 0.005f)
                    {
                        float bowStrength = (0.35f + 0.65f * params.tonebarSustain) * bowSustainEnv_ * bowTargetLevel_;
                        const float bowEqAmps[4] = {
                            (isGlass ? (0.42f + 0.30f * smoothBloom_) : (0.32f + 0.34f * smoothBloom_)) * bowStrength,
                            (0.14f + 0.22f * smoothBloom_) * bowStrength,
                            (isGlass ? 0.22f : 0.14f) * (1.0f - 0.45f * params.pickupSymmetry) * bowStrength,
                            (isGlass ? 0.18f : 0.11f) * params.chimeLevel * bowStrength
                        };
                        const float bowDriveRate = (isGlass ? (12.5f + 0.0042f * f0_) : 5.2f) * dt_;
                        for (int m = 0; m < 4; ++m)
                        {
                            if (!modeEnabled_[m])
                                continue;
                            float amp = std::sqrt(modeU_[m] * modeU_[m] + modeV_[m] * modeV_[m]);
                            if (amp > 1e-6f && amp < bowEqAmps[m])
                            {
                                float g = 1.0f + bowDriveRate * ((bowEqAmps[m] - amp) / (0.06f + bowEqAmps[m]));
                                modeU_[m] *= g;
                                modeV_[m] *= g;
                            }
                            else if (isGlass && amp > bowEqAmps[m] * 1.06f)
                            {
                                // Gentle wet-finger absorption when re-touched more softly on singing crystal bowls!
                                float d = std::max(0.985f, 1.0f - 4.8f * dt_ * ((amp - bowEqAmps[m]) / amp));
                                modeU_[m] *= d;
                                modeV_[m] *= d;
                            }
                        }
                    }
                }
            }

            // Strike Position harmonic nodal shaping (0.0 = Root Bridge Bite, 0.5 = Classic, 1.0 = Center Node Hollow)
            float strikeNodeHollow = std::max(0.0f, (sStrikePos_ - 0.5f) * 2.0f);
            float strikeRootBite   = std::max(0.0f, (0.5f - sStrikePos_) * 2.0f);
            float strikeFundScale  = 1.0f + 0.08f * strikeNodeHollow - 0.28f * strikeRootBite;
            float strikeEvenScale  = std::max(0.12f, 1.0f - 0.78f * strikeNodeHollow + 0.35f * strikeRootBite);
            float strikeUpperScale = 1.0f + 0.24f * strikeRootBite + 0.12f * strikeNodeHollow;

            // 3B. Sum modal displacements & velocities for pickup & acoustic radiation
            float stringUpperEmf = 0.0f;
            if (isStringModel_)
            {
                // Dual-Pickup Spatial Comb Readout for Clavinet D6 (Bridge D @ 0.062L +/- Neck C @ 0.305L)
                // and Under-Saddle Bridge Piezo Force Readout for Yamaha CP-80 Electric Grand!
                const bool isClav = (params.model == TransducerModel::ClavinetString);
                constexpr float kPi = 3.14159265358979323846f;
                // sPickupSym_: 0.0 = Out-of-Phase Nasal Funk (C-D), 0.35 = Pure Bridge D Bite, 1.0 = Full Dual C+D!
                float neckPhase = (sPickupSym_ - 0.34f) * 1.50f;
                auto evalStringPickupComb = [&](float harmN) -> float {
                    if (isClav)
                    {
                        float pBridge = std::sin(kPi * harmN * 0.064f);
                        float pNeck   = std::sin(kPi * harmN * 0.305f);
                        return (pBridge + neckPhase * pNeck) * 1.45f;
                    }
                    // CP-80 Bridge Piezo + Hammer-Width Roll-Off: crisp piano wire harmonics 1f..18f!
                    float pPiezo = std::sin(kPi * harmN * 0.115f);
                    return (0.55f + 0.65f * std::abs(pPiezo)) * (0.75f + 0.50f * sPickupSym_);
                };

                const float modeHarms[6] = { 1.0f, 1.0f, 2.0f, 3.0f, 5.0f, 4.0f };
                for (int m = 0; m < kNumModes; ++m)
                {
                    if (!modeEnabled_[m])
                        continue;
                    float uNext = modeU_[m];
                    float vNext = modeV_[m];
                    float pGain = evalStringPickupComb(modeHarms[m]);
                    if (m <= 1)
                    {
                        float w01 = (m == 0) ? 1.0f : (0.35f + 0.65f * smoothBloom_);
                        coreDispY += uNext * pGain * w01;
                        coreVelY  += vNext * pGain * w01;
                    }
                    else
                    {
                        stringUpperEmf += vNext * pGain * (0.55f + 0.75f * sChimeLevel_);
                    }
                    float energy = std::abs(uNext) + std::abs(vNext);
                    if (energy > maxModeEnergy)
                        maxModeEnergy = energy;
                }

                static constexpr float kStrHarms[kNumUpperStr] = {
                    6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 18.0f
                };
                float upperStringScale = (0.38f + 0.92f * sChimeLevel_) * (0.45f + 0.75f * liveHardness) * (1.0f - 0.35f * sCoilInd_);
                for (int k = 0; k < kNumUpperStr; ++k)
                {
                    if (!strEnabled_[k])
                        continue;
                    float pGain = evalStringPickupComb(kStrHarms[k]);
                    stringUpperEmf += strV_[k] * pGain * upperStringScale;
                    maxModeEnergy = std::max(maxModeEnergy, std::abs(strU_[k]) + std::abs(strV_[k]));
                }
                bellChimeLinear = 0.88f * std::tanh(stringUpperEmf * (isClav ? 1.05f : 0.85f));
            }
            else
            {
                for (int m = 0; m < kNumModes; ++m)
                {
                    if (!modeEnabled_[m])
                        continue;

                    float uNext = modeU_[m];
                    float vNext = modeV_[m];

                    if (m == 0)
                    {
                        coreDispY += uNext * strikeFundScale;
                        coreVelY  += vNext * strikeFundScale;
                    }
                    else if (m == 1)
                    {
                        float tbScale = (0.15f + 0.85f * smoothBloom_) * strikeFundScale;
                        coreDispY += uNext * tbScale;
                        coreVelY  += vNext * tbScale;
                    }
                    else if (m == 2)
                    {
                        float h2Scale = (0.10f + 1.35f * liveHardness) * (0.35f + 0.65f * smoothBloom_)
                                      * (0.35f + 1.10f * (1.0f - params.pickupSymmetry)) * strikeEvenScale;
                        coreDispY += uNext * h2Scale * 0.55f;
                        coreVelY  += vNext * h2Scale * 0.85f;
                    }
                    else
                    {
                        bellChimeLinear += vNext * liveChimeGain * strikeUpperScale;
                    }

                    float energy = std::abs(uNext) + std::abs(vNext);
                    if (energy > maxModeEnergy)
                        maxModeEnergy = energy;
                }

                // Smooth physical pickup headroom saturation on upper bell overtones
                bellChimeLinear = 0.78f * std::tanh(bellChimeLinear * 1.15f);
            }

            coreDispY *= attackCushionEnv_;
            coreVelY  *= attackCushionEnv_;

            // Couple smooth low-passed wooden keybed/tonebar thud into the core excursion
            float thudIntoPickup = actOut.localTonebarThud * params.keyWoodLevel * 0.42f + sharedHarpBump_;
            coreDispY += thudIntoPickup;
            coreVelY  += thudIntoPickup * 0.65f;

            // Pitch-Tracked f0 Quarter-Wave Helmholtz Resonator Tubes & Acoustic Cavities!
            const bool isAcousticBarOrGlass = (params.model == TransducerModel::RosewoodMarimba
                                            || params.model == TransducerModel::VibraphoneBar
                                            || params.model == TransducerModel::GlassCeleste
                                            || params.model == TransducerModel::GlassHarmonica);

            auto processTubeBandpass = [&](float xIn) -> float {
                float v3 = xIn - tubeIc2eq_;
                float v1 = tubeA1_ * tubeIc1eq_ + tubeA2_ * v3;
                float v2 = tubeIc2eq_ + tubeA2_ * tubeIc1eq_ + tubeA3_ * v3;
                tubeIc1eq_ = 2.0f * v1 - tubeIc1eq_;
                tubeIc2eq_ = 2.0f * v2 - tubeIc2eq_;
                return v1 * tubeK_; // Unity-peak resonant f0 tube bandpass!
            };

            if (params.model == TransducerModel::KalimbaTine)
            {
                // Kalimba wooden gourd Helmholtz body coupling (~310 Hz warm cavity)
                gourdBodyState_ = (1.0f - gourdBodyLpCoeff_) * coreVelY + gourdBodyLpCoeff_ * gourdBodyState_;
                coreVelY  += gourdBodyState_ * 0.46f;
                coreDispY += gourdBodyState_ * 0.28f;
            }
            else if (params.model == TransducerModel::RosewoodMarimba)
            {
                // Honduras Rosewood arch bar + Pitch-Tracked f0 Quarter-Wave Brass Resonator Tube!
                float tubeFundamental = processTubeBandpass(coreVelY);
                marimbaTubeState_ = (1.0f - marimbaTubeLpCoeff_) * coreVelY + marimbaTubeLpCoeff_ * marimbaTubeState_;
                coreVelY  = coreVelY * 0.85f + tubeFundamental * 0.92f + marimbaTubeState_ * 0.28f;
                coreDispY = coreDispY * 0.85f + tubeFundamental * 0.50f;
            }
            else if (params.model == TransducerModel::VibraphoneBar)
            {
                // Aluminum arch bar + f0 Resonator Tube with 5.6 Hz Butterfly Motor Fan inside the tube!
                // (Pickup Gap controls Motor Fan Depth: Close = lush Jazz Club motor pulsation, Far 100% = Still-Fan Concert Vibe!)
                float tubeFundamental = processTubeBandpass(coreVelY);
                float motorDepth = std::max(0.0f, 1.0f - 1.05f * sPickupDist_);
                vibeMotorPhase_ += 2.0f * 3.14159265358979323846f * 5.6f * dt_;
                if (vibeMotorPhase_ > 6.283185307f)
                    vibeMotorPhase_ -= 6.283185307f;
                float butterflyOpen = 1.0f - motorDepth * (0.48f * (0.5f - 0.5f * std::sin(vibeMotorPhase_)));
                float barShimmer    = 1.0f + motorDepth * 0.11f * std::sin(vibeMotorPhase_);
                coreVelY  = coreVelY * barShimmer * 0.82f + tubeFundamental * butterflyOpen * 0.76f;
                coreDispY = coreDispY * barShimmer * 0.82f + tubeFundamental * butterflyOpen * 0.40f;
            }
            else if (params.model == TransducerModel::GlassCeleste)
            {
                // Orchestral Mustel Celesta: steel bar over individual f0-tuned wooden box resonator!
                float boxRes = processTubeBandpass(coreVelY);
                coreVelY  = coreVelY * 0.86f + boxRes * 0.58f;
                coreDispY = coreDispY * 0.86f + boxRes * 0.34f;
            }
            else if (params.model == TransducerModel::ClavinetString)
            {
                // Crisp D6 magnetic bridge transient snap
                clavBridgeState_ = (1.0f - clavBridgeLpCoeff_) * coreVelY + clavBridgeLpCoeff_ * clavBridgeState_;
                coreVelY = (coreVelY - 0.38f * clavBridgeState_) * 1.12f;
            }

            // 4. Multi-Architecture Physical Pickup Transducer Engine (incorporating seeded per-reed bark variance!)
            float barkAmount = (1.0f - sPickupDist_) * (1.0f - sPickupDist_);
            float seededReedBark = 1.0f + params.unevenness * (profile_.reedBarkVar - 1.0f);
            float perKeyGapVar = (1.0f - params.unevenness * profile_.pickupGapDelta * 0.6f) * seededReedBark;
            float drive = (0.18f + 1.15f * barkAmount) * perKeyGapVar * (0.35f + 0.65f * smoothBloom_);

            float asymBias = (1.0f - sPickupSym_) * 0.65f
                           + params.unevenness * profile_.pickupOffsetDelta;

            float yDriven = coreDispY * drive;
            float vDriven = coreVelY * drive;

            PickupModel resolvedPickup = resolvePickupModel(params.model, params.pickupModel);
            bool isDualHybrid = (params.model == TransducerModel::DualFlux
                              && params.pickupModel == PickupModel::AutoMatched);

            float currentFlux = 1.0f / (1.0f + 0.5f * (yDriven + asymBias) * (yDriven + asymBias));

            float trebleGrade = std::max(0.0f, std::min(1.0f, (static_cast<float>(midiNote_) - 60.0f) / 48.0f));

            // Cross-Flux Magnetic Phase Modulation for Crystal FM-Flux Tine (band-guarded < 4.2 kHz for 96 kHz parity!)
            float crystalFmTerm = 0.0f;
            if (params.model == TransducerModel::CrystalFmFlux)
            {
                float fmBandGuard = std::max(0.0f, std::min(1.0f, (4200.0f - f0_) / 2800.0f));
                float fmIndex = (0.45f + 1.45f * params.chimeLevel) * (0.32f + 0.68f * smoothBloom_) * fmBandGuard;
                float fmPhase = (0.60f * modeU_[2] + 1.25f * modeU_[3]) * fmIndex * 2.55f;
                crystalFmTerm = std::sin(yDriven * 2.15f + fmPhase) * (0.28f + 0.24f * params.chimeLevel) * fmBandGuard;
            }

            auto evalMagneticCoil = [&](bool dynoFet) -> float {
                // On real tine harps, treble pole pieces (above C5) are voiced closer and aligned onto the
                // fundamental lobe so short high tines sing with full, round bell authority!
                float baseFundWeight = 0.38f + 0.62f * params.pickupSymmetry;
                float fundSymmetryWeight = baseFundWeight + trebleGrade * (0.98f - baseFundWeight) * 0.88f;
                float octaveSymmetryWeight = (1.0f - params.pickupSymmetry) * (0.95f + 0.65f * barkAmount)
                                           * (1.0f - 0.55f * trebleGrade) * strikeEvenScale;

                float yShifted = yDriven + asymBias * (1.0f - 0.55f * trebleGrade);
                float fluxEnvelope = 1.0f / (1.0f + 0.42f * yShifted * yShifted);

                float rawEmf = vDriven * fluxEnvelope * (fundSymmetryWeight - 0.95f * octaveSymmetryWeight * yDriven
                                                         - 0.32f * barkAmount * (yDriven * yDriven));
                float normEmf = (rawEmf / (0.22f + 0.72f * drive)) * (1.0f + 0.38f * trebleGrade) + crystalFmTerm;

                float coreOut = std::tanh(normEmf * (dynoFet ? 0.90f : 0.85f)) * 1.16f
                              + bellChimeLinear * (dynoFet ? 0.74f : 0.52f);
                if (dynoFet)
                {
                    coreOut += 0.12f * std::tanh(vDriven * 1.5f);
                }
                float modelTrim = (params.model == TransducerModel::CrystalFmFlux) ? 0.72f : 1.0f;
                return processCoilAndWarmthFilter(coreOut) * modelTrim;
            };

            auto evalElectroComb = [&](bool tubeTriode) -> float {
                // Authentic Wurlitzer 200A/140B narrow rectangular comb-tooth slot capacitance:
                // Near slot clearance walls, dC/dy spikes as 1 / (1 - u_slot^2)^0.78, producing signature
                // vocal midrange 2f-6f reedy bark/rasp on firm hits while staying round & woody at pp!
                float reedAsym = 0.28f + 0.44f * (1.0f - params.pickupSymmetry);
                float slotExcursion = std::max(-0.90f, std::min(0.90f, (yDriven + 0.26f * asymBias) * (0.46f + 0.42f * barkAmount)));
                float invSlotPinch = 1.0f / std::pow(1.0f - 0.80f * slotExcursion * slotExcursion, 0.76f);
                float capMod = vDriven * invSlotPinch * (0.86f + reedAsym * slotExcursion);
                float normCap = capMod / (0.24f + 0.78f * drive);

                if (tubeTriode)
                {
                    // 140B Vacuum Triode grid-bias sag: smooth transient compression + creamy sustain bloom
                    float absIn = std::abs(normCap);
                    if (absIn > tubeSagEnv_)
                        tubeSagEnv_ = tubeSagAttack_ * tubeSagEnv_ + (1.0f - tubeSagAttack_) * absIn;
                    else
                        tubeSagEnv_ = tubeSagRelease_ * tubeSagEnv_ + (1.0f - tubeSagRelease_) * absIn;

                    float dynamicBias = 0.16f * tubeSagEnv_;
                    float sagGain = 1.0f / (1.0f + 0.40f * tubeSagEnv_);
                    float sat = (std::tanh((normCap + dynamicBias) * 1.14f) - std::tanh(dynamicBias * 1.14f)) * sagGain * 1.06f;
                    sat += bellChimeLinear * 0.22f;
                    return processCoilAndWarmthFilter(sat) * 0.96f;
                }
                else
                {
                    float sat = std::tanh(normCap * 0.96f) * 1.05f + bellChimeLinear * 0.26f;
                    return processCoilAndWarmthFilter(sat) * 0.95f;
                }
            };

            if (isDualHybrid)
            {
                pickupOut = 0.56f * evalMagneticCoil(false) + 0.50f * evalElectroComb(false);
            }
            else if (isAcousticBarOrGlass && params.pickupModel == PickupModel::AutoMatched)
            {
                // Pure Acoustic Radiation Path for Vibraphone, Rosewood Marimba, Mustel Celesta & Glass Harmonica!
                // Bypasses nonlinear magnetic pickup distortion so wooden/aluminum bars & crystal bowls sound genuinely acoustic!
                float acNorm = (coreVelY / 0.82f) * (0.94f + 0.28f * trebleGrade);
                float acClean = std::tanh(acNorm * 0.54f) * 0.78f + bellChimeLinear * 0.42f;
                pickupOut = processCoilAndWarmthFilter(acClean) * 0.96f;
            }
            else if (isStringModel_ && params.pickupModel == PickupModel::AutoMatched)
            {
                // Direct Dual-Coil Clavinet D6 / Under-Saddle CP-80 String Transduction (preserves full 1f..18f comb clarity!)
                float strNorm = (coreVelY / (0.28f + 0.65f * drive)) * (0.92f + 0.30f * trebleGrade);
                float strCore = std::tanh(strNorm * 0.82f) * 0.88f + bellChimeLinear * 0.68f;
                pickupOut = processCoilAndWarmthFilter(strCore) * 0.94f;
            }
            else
            {
                switch (resolvedPickup)
                {
                    case PickupModel::AlnicoCoil:
                        pickupOut = evalMagneticCoil(false);
                        break;
                    case PickupModel::DynoFetSplit:
                        pickupOut = evalMagneticCoil(true);
                        break;
                    case PickupModel::ElectroComb150V:
                        pickupOut = evalElectroComb(false);
                        break;
                    case PickupModel::TubeTriodeComb:
                        pickupOut = evalElectroComb(true);
                        break;
                    case PickupModel::OpticalShutter:
                    {
                        // Infrared LED / Photocell shadow beam: smooth Gaussian/tanh aperture occlusion,
                        // silky fundamental purity & open high-frequency chime without inductive loading
                        float beamOffset = (0.5f - params.pickupSymmetry) * 0.55f * strikeEvenScale;
                        float apertureVel = vDriven * std::exp(-0.36f * (yDriven + beamOffset) * (yDriven + beamOffset));
                        float optNorm = apertureVel / (0.22f + 0.68f * drive);
                        float optCore = std::tanh(optNorm * 0.78f) * 1.18f + bellChimeLinear * 0.56f + crystalFmTerm;
                        pickupOut = processCoilAndWarmthFilter(optCore) * 0.98f;
                        break;
                    }
                    case PickupModel::PiezoBridge:
                    {
                        // Ceramic contact piezo at harp root block: senses bending moment (disp + vel + crisp overtones)
                        float bendingStrain = (0.42f * yDriven + 0.72f * vDriven) / (0.22f + 0.70f * drive);
                        piezoBodyState_ = (1.0f - piezoBodyLpCoeff_) * bendingStrain + piezoBodyLpCoeff_ * piezoBodyState_;
                        float piezoCrisp = bendingStrain - 0.38f * piezoBodyState_; // Natural woody bridge contour
                        float buzzCollar = 0.0f;
                        if (params.model == TransducerModel::KalimbaTine)
                        {
                            // Subtle sympathetic mbira metal buzz-collar shimmer on firmer thumb plucks
                            float buzzGuard = std::max(0.0f, std::min(1.0f, (3600.0f - f0_) / 2400.0f));
                            buzzCollar = std::tanh(std::max(0.0f, bellChimeLinear * 1.6f - 0.06f)) * 0.22f * params.chimeLevel * buzzGuard;
                        }
                        float piezoOut = std::tanh(piezoCrisp * 0.92f) * 1.08f + bellChimeLinear * 0.46f + crystalFmTerm + buzzCollar;
                        pickupOut = processCoilAndWarmthFilter(piezoOut) * 0.96f;
                        break;
                    }
                    case PickupModel::AutoMatched:
                    default:
                        pickupOut = evalMagneticCoil(false);
                        break;
                }
            }

            // Inter-winding stray coil capacitance passes crystalline upper bell overtones cleanly around heavy coil inductance
            chimeAirLpState_ = (1.0f - chimeAirLpCoeff_) * bellChimeLinear + chimeAirLpCoeff_ * chimeAirLpState_;
            float airChimeScale = (params.model == TransducerModel::CrystalFmFlux) ? 0.30f : 0.48f;
            pickupOut += std::tanh(chimeAirLpState_ * 1.25f) * (airChimeScale * params.chimeLevel);

            // 5. Thin-at-Light-Touch -> Full-Body Emergence Shaping
            // (Acoustic mallet & glass models retain warm fundamental body even at pp instead of Rhodes fringe bass cut!)
            float thinHp = pickupOut - thinHpX1_ + thinHpCoeff_ * thinHpY1_;
            thinHpX1_ = pickupOut;
            thinHpY1_ = thinHp;

            float effBloom = isAcousticBarOrGlass ? (0.72f + 0.28f * smoothBloom_) : smoothBloom_;
            pickupOut = effBloom * pickupOut + (1.0f - effBloom) * (0.72f * thinHp + 0.18f * pickupOut);

            // DC Blocker (~20 Hz)
            float dcOut = pickupOut - dcBlockX1_ + dcBlockCoeff_ * dcBlockY1_;
            dcBlockX1_ = pickupOut;
            dcBlockY1_ = dcOut;
            pickupOut  = dcOut;

            // Zero-discontinuity crossfade if Resonator Model or Pickup Sensor is switched while note is ringing!
            if (params.model != lastModel_ || params.pickupModel != lastPickup_)
            {
                switchTail_ += (lastPickupOut_ - pickupOut);
                lastModel_  = params.model;
                lastPickup_ = params.pickupModel;
            }
            if (std::abs(switchTail_) > 1e-6f)
            {
                pickupOut   += switchTail_;
                switchTail_ *= switchFadeCoeff_;
            }
            lastPickupOut_ = pickupOut;

            // 5B. Parallel 2-Operator Phase-Modulation (PM) Tone & Bell Generator (mixable 0..100% with any physical model!)
            float pmCarrierD = pmCarrierDecay_ + damperMuteBlend_ * (pmCarrierDamperDecay_ - pmCarrierDecay_);
            float pmModD     = pmModDecay_     + damperMuteBlend_ * (pmModDamperDecay_     - pmModDecay_);
            pmCarrierState_ *= pmCarrierD;
            pmCarrierLag_   *= pmAttackCoeff_;
            pmModState_     *= pmModD;
            pmModLag_       *= pmAttackCoeff_;

            // Continuous sustain support for Magnetic Bow / Glass Harmonica when PM layer is mixed in
            if ((params.model == TransducerModel::MagneticBow || params.model == TransducerModel::GlassHarmonica)
                && bowSustainEnv_ > 0.005f && !isMutedByDamper_)
            {
                float pmSustainFloor = (0.38f + 0.34f * smoothBloom_) * (0.35f + 0.65f * params.tonebarSustain) * bowSustainEnv_;
                if (pmCarrierState_ < pmSustainFloor)
                    pmCarrierState_ += (pmSustainFloor - pmCarrierState_) * (4.5f * dt_);
                float pmModFloor = 0.35f * params.chimeLevel * bowSustainEnv_;
                if (pmModState_ < pmModFloor)
                    pmModState_ += (pmModFloor - pmModState_) * (4.5f * dt_);
            }

            float pmCarrierEnv = std::max(0.0f, pmCarrierState_ - pmCarrierLag_);
            float pmModEnv     = std::max(0.0f, pmModState_     - pmModLag_);

            float pmSig = 0.0f;
            if (sPmMix_ > 0.0001f || std::abs(pmSwitchTail_) > 1e-6f)
            {
                // Dual-Branch DX7 Algorithm-5 Phase Modulation:
                //   Branch A (Tine / Bell): Carrier (+1.6c) <- Modulator at R_PM (decays with Bell Decay!)
                //   Branch B (Warm EP Body): Carrier (-1.6c) <- Modulator at 1:1 with gentle feedback (decays with Sustain!)
                constexpr float kTwoPi = 6.28318530717958647692f;
                float pmRatioVal = getPmModulatorRatio(params.pmRatio);
                float inhStretch = (params.pmRatio >= 1) ? (1.0f + 0.014f * (params.inharmonicity - 0.5f)) : 1.0f;
                float fCarTine = f0_ * 1.00092f;
                float fCarBody = f0_ * 0.99908f;
                float fModTine = fCarTine * pmRatioVal * inhStretch;

                // Fixed physical 16.2 kHz Carson bandwidth guard -> identical sideband spectrum at 44.1 kHz and 96.0 kHz!
                float maxSafeBeta = (fModTine < 15800.0f && fCarTine < 15800.0f)
                    ? std::max(0.0f, (16200.0f - fCarTine) / std::max(40.0f, fModTine) - 0.75f)
                    : 0.0f;
                maxSafeBeta = std::min(7.2f, maxSafeBeta);

                float betaRaw = (0.14f + 4.60f * sPmIndex_ * sPmIndex_)
                              * (0.32f + 0.68f * smoothBloom_)
                              * (1.0f - 0.30f * sCoilInd_);
                float betaTine = std::min(maxSafeBeta, betaRaw) * pmModEnv;

                float modFb = (maxSafeBeta > 0.4f) ? (0.16f * sPmIndex_ * pmPrevMod_) : 0.0f;
                float modWave = std::sin(pmModPhase_ + modFb);
                pmPrevMod_ = 0.5f * (pmPrevMod_ + modWave);
                float tineBranch = std::sin(pmCarrierPhase_ + betaTine * modWave);

                // Branch B: Warm 1:1 Fundamental Belly (gives DX7 Full Tines & FM Hybrids rich analog-like chord weight!)
                float maxBodyBeta = (fCarBody < 7800.0f)
                    ? std::min(2.4f, std::max(0.0f, (16200.0f - fCarBody) / std::max(40.0f, fCarBody) - 0.75f))
                    : 0.0f;
                float betaBody = std::min(maxBodyBeta,
                                          (0.28f + 1.05f * sPmIndex_) * (0.25f + 0.75f * smoothBloom_) * (0.55f + 0.45f * pmCarrierEnv));
                float bodyModWave = std::sin(pmBodyModPhase_ + 0.22f * pmPrevBodyMod_);
                pmPrevBodyMod_ = 0.5f * (pmPrevBodyMod_ + bodyModWave);
                float bodyBranch = std::sin(pmBodyCarPhase_ + betaBody * bodyModWave);

                float dualMix = (params.pmRatio == 0)
                    ? (0.52f * tineBranch + 0.52f * bodyBranch)
                    : (0.52f * bodyBranch + 0.56f * tineBranch);
                pmSig = dualMix * pmCarrierEnv * 0.68f;

                if (params.pmRatio != lastPmRatio_)
                {
                    pmSwitchTail_ += (lastPmOut_ - pmSig);
                    lastPmRatio_ = params.pmRatio;
                }
                if (std::abs(pmSwitchTail_) > 1e-6f)
                {
                    pmSig        += pmSwitchTail_;
                    pmSwitchTail_ *= switchFadeCoeff_;
                }
                lastPmOut_ = pmSig;

                pmCarrierPhase_ += kTwoPi * fCarTine * dt_;
                if (pmCarrierPhase_ >= kTwoPi)
                    pmCarrierPhase_ -= kTwoPi * std::floor(pmCarrierPhase_ / kTwoPi);

                pmModPhase_ += kTwoPi * fModTine * dt_;
                if (pmModPhase_ >= kTwoPi)
                    pmModPhase_ -= kTwoPi * std::floor(pmModPhase_ / kTwoPi);

                pmBodyCarPhase_ += kTwoPi * fCarBody * dt_;
                if (pmBodyCarPhase_ >= kTwoPi)
                    pmBodyCarPhase_ -= kTwoPi * std::floor(pmBodyCarPhase_ / kTwoPi);

                pmBodyModPhase_ += kTwoPi * fCarBody * dt_;
                if (pmBodyModPhase_ >= kTwoPi)
                    pmBodyModPhase_ -= kTwoPi * std::floor(pmBodyModPhase_ / kTwoPi);
            }
            else
            {
                lastPmRatio_ = params.pmRatio;
            }

            // Constant-loudness cross-blend between Physical Pickup Transducer and 2-Op PM Tone/Bell Layer
            float physWeight = (1.0f - sPmMix_) * (1.0f + 0.28f * sPmMix_);
            float pmWeight   = sPmMix_ * (1.0f + 0.28f * (1.0f - sPmMix_));
            float blendedOut = pickupOut * physWeight + pmSig * pmWeight;

            // 6. Faint Unamplified Acoustic Sound Radiated Directly into Room Air (for Acoustic Microphone!)
            // Small metal tines/reeds act as acoustic dipoles in air (2nd-order HPF > 560 Hz + upper chime + warm lid air)
            float rawAirSource = coreVelY * 0.42f + modeV_[2] * 0.45f + bellChimeLinear * 1.15f;
            float hp1 = rawAirSource - airDipoleX1_ + airDipoleHpCoeff_ * airDipoleY1_;
            airDipoleX1_ = rawAirSource;
            airDipoleY1_ = hp1;
            float hp2 = hp1 - airDipole2X1_ + airDipoleHpCoeff_ * airDipole2Y1_;
            airDipole2X1_ = hp1;
            airDipole2Y1_ = hp2;

            airCaseLp_ = (1.0f - airCaseLpCoeff_) * (hp2 + coreVelY * 0.08f) + airCaseLpCoeff_ * airCaseLp_;
            outMic.faintReed = airCaseLp_ * kPickupCalibGain * registerGainComp_ * 0.92f;

            if (telemetry != nullptr)
            {
                telemetry->displacementY   = coreDispY;
                telemetry->airGapX         = 0.25f + 0.55f * params.pickupDistance;
                telemetry->magneticFlux    = currentFlux;
                telemetry->inducedEmf      = blendedOut;
                telemetry->bodyBloom       = smoothBloom_;
                telemetry->hammerPos       = hammerFlightActive_ ? hammerPos_ : -0.35f;
                telemetry->hammerInContact = (hammerFlightActive_ && hammerTouchedReed_);
                telemetry->barkDrive       = drive;
                for (int m = 0; m < kNumModes; ++m)
                {
                    telemetry->modeAmps[m] = modeEnabled_[m]
                        ? std::sqrt(modeU_[m] * modeU_[m] + modeV_[m] * modeV_[m])
                        : 0.0f;
                }
            }
            pickupOut = blendedOut;
        }

        // 7. Physical Action Movements for Acoustic Microphone (felt slide + moving-reed hammer tap/scrub + wood + damper)
        tapLpState_ = (1.0f - tapLpCoeff_) * contactTapAcoustic + tapLpCoeff_ * tapLpState_;
        outMic.movements = actOut.acousticWoodAndFelt * 1.15f + tapLpState_ * 0.85f;

        // 8. DI Output Mixing (clean pickup + subtle mechanically coupled wood vibration; NO post-resonator velGain drop!)
        float woodGain = params.keyWoodLevel * 0.45f + params.damperNoiseLevel * 0.25f;
        float mechIntoDi = actOut.acousticWoodAndFelt * (action_.isActive() ? woodGain : 0.0f);

        float totalDiMono = (pickupOut * registerGainComp_ * kPickupCalibGain) + mechIntoDi;
        lastOutL_ = totalDiMono * panGainL_;
        lastOutR_ = totalDiMono * panGainR_;

        outDiL += lastOutL_;
        outDiR += lastOutR_;

        float liveTotalEnergy = std::max(maxModeEnergy, std::max(0.0f, pmCarrierState_ - pmCarrierLag_) * sPmMix_);
        if (resonatorAwake_ && !hammerFlightActive_ && !stickyPluckActive_
            && !action_.isActive() && liveTotalEnergy < 0.00003f)
        {
            active_ = false;
        }
    }

    bool isActive() const { return active_; }
    bool isKeyHeld() const { return keyHeld_; }
    int getMidiNote() const { return midiNote_; }
    uint64_t getVoiceAge() const { return voiceAge_; }
    float getCurrentAmplitude() const
    {
        if (!resonatorAwake_)
            return 0.0f;
        // Phase-invariant instantaneous modal energy norm (never drops to 0 at a sine zero-crossing!)
        float e0 = std::sqrt(modeU_[0] * modeU_[0] + modeV_[0] * modeV_[0]);
        float e1 = std::sqrt(modeU_[1] * modeU_[1] + modeV_[1] * modeV_[1]) * (0.15f + 0.85f * smoothBloom_);
        float e2 = std::sqrt(modeU_[2] * modeU_[2] + modeV_[2] * modeV_[2]) * 0.30f;
        float pmAmp = std::max(0.0f, pmCarrierState_ - pmCarrierLag_) * sPmMix_;
        return std::max(e0 + e1 + e2, pmAmp) * kPickupCalibGain;
    }

    float getPolyphonicBusLoad() const
    {
        if (!active_)
            return 0.0f;
        float liveAmp = getCurrentAmplitude();
        if (!isMutedByDamper_ && (!resonatorAwake_ || hammerFlightActive_ || stickyPluckActive_))
            return std::max(liveAmp, 0.35f + 0.65f * rawVelocity_);
        return liveAmp;
    }

private:
    static constexpr float kPickupCalibGain = 0.83f;

    float nextStrikeBi()
    {
        strikeRngState_ += 0x9E3779B9u;
        uint32_t z = strikeRngState_;
        z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
        z = (z ^ (z >> 13)) * 0xC2B2AE35u;
        z = z ^ (z >> 16);
        return (static_cast<float>(z & 0x00FFFFFFu) / static_cast<float>(0x00800000u)) - 1.0f;
    }

    void triggerDamperMute()
    {
        isMutedByDamper_ = true;
        action_.triggerKeyUp(getCurrentAmplitude(), f0_, cachedParams_.damperNoiseLevel, cachedParams_.releaseTime);
    }

    /**
     * Initializes either:
     *   - True Moving-Reed Hunt-Crossley Hammer-Cantilever Flight & Contact, OR
     *   - Pianet Sticky-Pad Adhesive Pull & Peel-Off Pluck.
     * Never resets modeU_ or phase when the reed is already moving!
     */
    void beginHammerOrPluckInteraction(float effVel, const VoiceParameters& params)
    {
        const bool alreadyMoving = resonatorAwake_;
        isMutedByDamper_ = false;

        float normKey = static_cast<float>(std::max(21, std::min(108, midiNote_)) - 21) / 87.0f;
        float trebleGrade = std::max(0.0f, std::min(1.0f, (static_cast<float>(midiNote_) - 60.0f) / 48.0f));
        // Close-voiced treble pickup proximity compensation so C6-C8 sing with bell clarity on every preset
        float trebleLift = std::pow(std::max(0.0f, (normKey - 0.50f) / 0.50f), 1.22f);
        registerGainComp_ = 1.00f - 0.06f * normKey + 0.10f * std::sin(normKey * 3.14159265f) + 0.54f * trebleLift;

        // Per-parameter Velocity Matrix mapping (0.0 = fixed mf=0.78 reference, 1.0 = full physical velocity span)
        float vLevel = (1.0f - params.velToLevel) * 0.78f + params.velToLevel * effVel;
        float vTone  = (1.0f - params.velToTone)  * 0.78f + params.velToTone  * effVel;
        float vBell  = (1.0f - params.velToBell)  * 0.78f + params.velToBell  * effVel;

        // Only apply zero-start cushion when starting from stillness; moving reeds stay 100% continuous!
        float gradedHammer = params.hammerHardness + trebleGrade * (1.0f - params.hammerHardness) * 0.65f;
        if (!alreadyMoving)
        {
            if (params.model == TransducerModel::GlassHarmonica)
                attackCushionEnv_ = 0.08f + 0.12f * trebleGrade; // Velvety rubbed-crystal onset
            else
                attackCushionEnv_ = gradedHammer * 0.65f + 0.25f * trebleGrade;
        }

        // Optional tangential clavichord bar / D6 string pitch bend chirp on firm strikes
        if (params.model == TransducerModel::ClavTine)
            pitchChirpCents_ = 15.0f * std::pow(vTone, 1.4f);
        else if (params.model == TransducerModel::ClavinetString)
            pitchChirpCents_ = 11.0f * std::pow(vTone, 1.35f);

        updateLiveParameters(params);

        if (!alreadyMoving)
            smoothBloom_ = targetBloom_;

        bool isFlatReed = (params.model == TransducerModel::AmberReed
                        || params.model == TransducerModel::VelvetReed
                        || params.model == TransducerModel::StickyPad
                        || params.model == TransducerModel::KalimbaTine
                        || params.model == TransducerModel::RosewoodMarimba);

        // User Strike Position (0.0 = Root Bridge Bite ~0.32, 0.5 = Classic ~0.84, 1.0 = Center Node Hollow ~0.50)
        float userPos = params.strikePosition;
        float nodeHollow = std::max(0.0f, (userPos - 0.5f) * 2.0f);
        float rootBite   = std::max(0.0f, (0.5f - userPos) * 2.0f);

        float baseStrikePos = isFlatReed ? 0.88f : 0.82f;
        float strikePos = baseStrikePos - 0.44f * rootBite - 0.30f * nodeHollow
                        + params.unevenness * profile_.strikePosOffset
                        + strikePosJitter_;
        strikePos = std::max(0.28f, std::min(0.97f, strikePos));

        // Physical velocity excitation (calibrated so mf=0.78 matches 0.872 without external smoothVelGain_!)
        float velExcite = 0.10f + 1.01f * std::pow(std::max(0.02f, vLevel), 1.18f);
        float bellVelRatio = std::pow(std::max(0.04f, vBell) / 0.78f, 0.68f);
        float bellExcite = velExcite * bellVelRatio * 0.87f;

        // Target modal compliance weights (kinetic-energy-conserving strike position balance!)
        float modeAmps[kNumModes];
        float fundNodeGain = 1.0f + 0.12f * nodeHollow - 0.24f * rootBite;
        float evenNodeGain = std::max(0.12f, 1.0f - 0.76f * nodeHollow + 0.38f * rootBite);
        float oddNodeGain  = 1.0f + 0.28f * nodeHollow + 0.34f * rootBite;
        float hiRootGain   = 1.0f - 0.18f * nodeHollow + 0.48f * rootBite;

        modeAmps[0] = (0.35f + 0.45f * targetBloom_) * velExcite * fundNodeGain;
        modeAmps[1] = (0.08f + 0.34f * targetBloom_) * velExcite * fundNodeGain;
        modeAmps[2] = (isFlatReed ? 0.28f : 0.16f) * bellExcite * evenNodeGain;

        float m3Base = 0.12f;
        if (params.model == TransducerModel::BellDyno)             m3Base = 0.21f;
        else if (params.model == TransducerModel::GlassCeleste)    m3Base = 0.22f;
        else if (params.model == TransducerModel::ClavTine)        m3Base = 0.24f;
        else if (params.model == TransducerModel::ElectricGrand)   m3Base = 0.25f;
        else if (params.model == TransducerModel::CrystalFmFlux)   m3Base = 0.24f;
        else if (params.model == TransducerModel::KalimbaTine)     m3Base = 0.20f;
        else if (params.model == TransducerModel::MagneticBow)     m3Base = 0.16f;
        else if (params.model == TransducerModel::VibraphoneBar)   m3Base = 0.22f;
        else if (params.model == TransducerModel::RosewoodMarimba) m3Base = 0.19f;
        else if (params.model == TransducerModel::ClavinetString)  m3Base = 0.26f;
        else if (params.model == TransducerModel::GlassHarmonica)  m3Base = 0.18f;
        else if (isFlatReed)                                       m3Base = 0.11f;

        modeAmps[3] = m3Base * bellExcite * oddNodeGain;
        modeAmps[4] = ((params.model == TransducerModel::BellDyno || params.model == TransducerModel::CrystalFmFlux
                     || params.model == TransducerModel::VibraphoneBar) ? 0.095f : 0.052f)
                    * bellExcite * hiRootGain;
        modeAmps[5] = ((params.model == TransducerModel::ClavTine || params.model == TransducerModel::ElectricGrand
                     || params.model == TransducerModel::ClavinetString) ? 0.092f : 0.042f)
                    * bellExcite * (0.35f + 0.65f * params.unevenness) * hiRootGain;

        // Record true desired strike core amplitude for moving-reed energy addition vs soft-hammer absorption!
        hitTargetCoreAmp_ = modeAmps[0];
        float curCoreAmpAtLaunch = alreadyMoving
            ? (std::sqrt(modeU_[0] * modeU_[0] + modeV_[0] * modeV_[0])
             + 0.45f * std::sqrt(modeU_[1] * modeU_[1] + modeV_[1] * modeV_[1]))
            : 0.0f;

        float baseRef = std::max(0.06f, modeAmps[0]);
        for (int m = 0; m < kNumModes; ++m)
        {
            float spatialArg = static_cast<float>(2 * m + 1) * (0.5f * 3.14159265358979323846f) * strikePos;
            modeStrikeSign_[m] = (std::sin(spatialArg) >= 0.0f) ? 1.0f : -1.0f;
            modeCompliance_[m] = modeAmps[m] / baseRef;
        }

        // Update parallel 2-Op PM envelopes with C^0-exact state-lag transition & soft-touch energy absorption!
        {
            float curPmCar = std::max(0.0f, pmCarrierState_ - pmCarrierLag_);
            float curPmMod = std::max(0.0f, pmModState_     - pmModLag_);
            float pmCarTarget = std::min(1.18f, velExcite * 0.90f);
            if (params.model == TransducerModel::GlassHarmonica)
                pmCarTarget *= 0.68f;
            float pmModTarget = std::min(1.22f, (0.28f + 0.84f * std::pow(std::max(0.03f, vTone), 0.85f))
                                              * (0.42f + 0.68f * std::pow(std::max(0.03f, vBell), 0.72f)));

            float newPmCar = pmCarTarget;
            float newPmMod = pmModTarget;
            if (alreadyMoving && curPmCar > 0.01f)
            {
                if (pmCarTarget < curPmCar)
                {
                    // Soft strike on loud vibrating PM voice absorbs ~25% excess energy smoothly
                    float sRatio = pmCarTarget / curPmCar;
                    newPmCar = std::max(pmCarTarget, curPmCar * (0.70f + 0.20f * sRatio));
                }
                else
                {
                    // Harder strike adds energy smoothly onto existing vibration
                    newPmCar = std::min(1.25f, std::sqrt(0.38f * curPmCar * curPmCar + pmCarTarget * pmCarTarget));
                }

                if (pmModTarget < curPmMod)
                {
                    float mRatio = pmModTarget / std::max(0.01f, curPmMod);
                    newPmMod = std::max(pmModTarget, curPmMod * (0.58f + 0.26f * mRatio));
                }
                else
                {
                    newPmMod = std::min(1.28f, std::sqrt(0.32f * curPmMod * curPmMod + pmModTarget * pmModTarget));
                }
            }
            pmCarrierState_ = newPmCar;
            pmCarrierLag_   = newPmCar - curPmCar;
            pmModState_     = newPmMod;
            pmModLag_       = newPmMod - curPmMod;
        }

        // Stiff, short treble reeds/tines (f0 > 340 Hz) rebound hammers & sticky pads proportionally faster
        // so contact duration stays < 0.45 periods (preventing multi-cycle phase cancellation on C6-C8!)
        pitchContactScale_ = std::max(1.0f, f0_ / 340.0f);

        float hardness = std::max(0.03f, std::min(1.0f, gradedHammer * profile_.hammerDurometer * strikeHardnessJitter_));
        strikeHardnessNorm_ = hardness;

        // Compute dispersive upper-string compliance weights (n = 6..18) for Clavinet D6 & CP-80 Electric Grand!
        if (isStringModel_)
        {
            static constexpr float kStrHarms[kNumUpperStr] = {
                6.0f, 7.0f, 8.0f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 18.0f
            };
            const bool isClav = (params.model == TransducerModel::ClavinetString);
            float xs = isClav ? (0.045f + 0.15f * params.strikePosition)
                              : (0.080f + 0.13f * params.strikePosition);
            float rollExp = isClav ? (1.42f - 0.62f * hardness) : (1.58f - 0.58f * hardness);
            float strScale = (isClav ? 0.52f : 0.36f) * (bellExcite / baseRef);
            for (int k = 0; k < kNumUpperStr; ++k)
            {
                float n = kStrHarms[k];
                float spatialSin = std::sin(3.14159265358979323846f * n * xs);
                strCompliance_[k] = (spatialSin / std::pow(n, rollExp)) * strScale;
            }
        }

        // Pure Rubbed Crystal Bowls (Franklin Glass Harmonica): ZERO hammer strike transient!
        // Wet fingers silently nucleate the crystal modes and swell continuously from true silence!
        if (params.model == TransducerModel::GlassHarmonica)
        {
            hammerFlightActive_ = false;
            stickyPluckActive_  = false;
            float targetBowLvl = std::min(1.25f, 0.35f + 0.85f * vLevel);
            if (!alreadyMoving)
            {
                bowTargetLevel_ = targetBowLvl;
                bowSustainEnv_  = 0.0f;
                const float seedAmps[4] = { 0.0045f, 0.0020f, 0.0015f, 0.0010f };
                for (int m = 0; m < 4; ++m)
                {
                    if (modeEnabled_[m] && (std::abs(modeU_[m]) + std::abs(modeV_[m])) < 0.002f)
                        modeU_[m] = seedAmps[m];
                }
            }
            else
            {
                // Re-touching an already-singing crystal bowl softly absorbs excess vibration; firmer touch swells louder!
                if (targetBowLvl < bowTargetLevel_)
                    bowTargetLevel_ = std::max(targetBowLvl, bowTargetLevel_ * 0.74f);
                else
                    bowTargetLevel_ = std::min(1.28f, std::sqrt(0.35f * bowTargetLevel_ * bowTargetLevel_ + targetBowLvl * targetBowLvl));
            }
            return;
        }
        bowTargetLevel_ = std::min(1.25f, 0.38f + 0.80f * vLevel);

        if (params.model == TransducerModel::StickyPad || params.model == TransducerModel::KalimbaTine)
        {
            // Pianet Sticky Pad or Kalimba Thumb Flesh: smooth upward pull then clean peel/snap release!
            hammerFlightActive_ = false;
            stickyPluckActive_  = true;
            stickyElapsed_      = 0.0f;
            float baseDur       = (params.model == TransducerModel::KalimbaTine) ? 0.0013f : 0.0017f;
            stickyDuration_     = (baseDur + 0.0015f * (1.0f - vLevel)) / pitchContactScale_;
            stickyTargetPull_   = hitTargetCoreAmp_ * ((params.model == TransducerModel::KalimbaTine) ? 1.54f : 1.48f);
            return;
        }

        // True Hunt-Crossley Moving-Reed Hammer Flight initialization
        stickyPluckActive_   = false;
        hammerFlightActive_  = true;
        hammerTouchedReed_   = false;
        hammerFlightElapsed_ = 0.0f;

        hammerExponent_   = 2.15f - 0.55f * hardness;           // Soft felt = 2.15, Hard 90-duro = 1.60
        hammerStiffness_  = 18.0f + 86.0f * hardness * hardness; // Controls physical contact duration (0.45..2.1 ms)
        hammerHysteresis_ = 0.88f - 0.42f * hardness;           // Viscoelastic Hunt-Crossley felt damping

        // Escapement dynamic inertia: a soft escaped hammer grazing a loud heavy tonebar-tine has light free-tip inertia
        // (so it rebounds briskly after absorbing ~25-32% excess energy instead of stopping the tonebar dead!),
        // whereas a hard jack-driven strike carries full shank momentum into the reed!
        if (alreadyMoving && hitTargetCoreAmp_ < curCoreAmpAtLaunch)
        {
            float softRatio = hitTargetCoreAmp_ / std::max(0.05f, curCoreAmpAtLaunch);
            hammerMass_ = 0.17f + 0.88f * (softRatio * softRatio);
        }
        else
        {
            hammerMass_ = 1.05f + 0.28f * std::min(1.0f, hitTargetCoreAmp_);
        }

        // Current instantaneous strike-point displacement of the moving reed
        float yReedNow = currentStrikePointDisp();

        // Hammer approaches from just below the reed (or flies up from y = -0.003 if reed is swung high above 0!)
        hammerPos_ = std::min(-0.003f, yReedNow - 0.003f);
        float bowLaunchScale = 1.0f;
        if (params.model == TransducerModel::MagneticBow)
            bowLaunchScale = 0.82f;
        else if (params.model == TransducerModel::GlassHarmonica)
            bowLaunchScale = 0.48f; // Gentle rubbed-glass excitation before continuous friction swell
        hammerVel_ = std::max(0.07f, hitTargetCoreAmp_) * (1.14f + 0.08f * (1.0f - hardness)) * bowLaunchScale;
    }

    float currentStrikePointDisp() const
    {
        const float w[3] = { 0.68f, 0.22f, 0.10f };
        float y = 0.0f;
        for (int m = 0; m < 3; ++m)
        {
            if (modeEnabled_[m])
                y += w[m] * modeStrikeSign_[m] * modeU_[m];
        }
        return y;
    }

    float currentStrikePointVel() const
    {
        // Note: du_m/dt has opposite sign to v_m because uNext = cos*u - sin*v
        const float w[3] = { 0.68f, 0.22f, 0.10f };
        float v = 0.0f;
        for (int m = 0; m < 3; ++m)
        {
            if (modeEnabled_[m])
                v -= w[m] * modeStrikeSign_[m] * modeV_[m];
        }
        return v;
    }

    /**
     * Sub-stepped (~2.55 us) Hunt-Crossley viscoelastic hammer-on-moving-reed solver.
     * Guarantees C^1-continuous displacement y(t), realistic head-on scrub vs in-phase catch-up,
     * hammer rebound, and <0.08 dB 44.1 kHz / 96 kHz parity.
     */
    float stepMovingReedHammerCollision()
    {
        const float contactOmega = 2050.0f * pitchContactScale_; // Pitch-scaled cantilever rebound stiffness
        const float step = contactOmega * activeSubDt_;
        float acousticImpactSum = 0.0f;

        for (int s = 0; s < activeSubSteps_; ++s)
        {
            // 1. Advance active cantilever & upper string modes by subDt_
            for (int m = 0; m < kNumModes; ++m)
            {
                if (!modeEnabled_[m])
                    continue;
                float u = modeU_[m];
                float v = modeV_[m];
                modeU_[m] = subDecay_[m] * (subCos_[m] * u - subSin_[m] * v);
                modeV_[m] = subDecay_[m] * (subSin_[m] * u + subCos_[m] * v);
            }
            if (isStringModel_)
            {
                for (int k = 0; k < kNumUpperStr; ++k)
                {
                    if (!strEnabled_[k])
                        continue;
                    float u = strU_[k];
                    float v = strV_[k];
                    strU_[k] = strSubDecay_[k] * (strSubCos_[k] * u - strSubSin_[k] * v);
                    strV_[k] = strSubDecay_[k] * (strSubSin_[k] * u + strSubCos_[k] * v);
                }
            }

            // 2. Evaluate instantaneous reed position & velocity at the strike point
            float yReed = currentStrikePointDisp();
            float vReed = currentStrikePointVel();

            // If reed swung high above rest on a slow bass note, gently pull effective clearance closer after 1.5ms
            if (!hammerTouchedReed_ && hammerFlightElapsed_ > 0.0012f && hammerPos_ < yReed)
                hammerPos_ += (yReed - hammerPos_) * 0.12f;

            float delta = hammerPos_ - yReed;
            float fc = 0.0f;

            if (delta > 0.0f)
            {
                hammerTouchedReed_ = true;
                float vRel = hammerVel_ - vReed; // Closing speed (>0 when compressing, larger on head-on collision!)
                float hyst = std::max(0.0f, 1.0f + hammerHysteresis_ * vRel);
                fc = hammerStiffness_ * std::pow(delta, hammerExponent_) * hyst;
                fc = std::min(fc, 14.0f); // Safety force clamp

                // Evaluate instantaneous core vibration amplitude vs strike target energy
                float curCoreAmp = std::sqrt(modeU_[0] * modeU_[0] + modeV_[0] * modeV_[0])
                                 + 0.45f * std::sqrt(modeU_[1] * modeU_[1] + modeV_[1] * modeV_[1]);
                float excess = (curCoreAmp > hitTargetCoreAmp_)
                    ? ((curCoreAmp - hitTargetCoreAmp_) / std::max(0.05f, curCoreAmp))
                    : 0.0f;

                // Acoustic hammer-on-metal tap + moving-reed grazing scrub (audible felt brush even on soft absorption!)
                float movingReedScrub = 1.0f + 1.8f * std::abs(vReed);
                acousticImpactSum += fc * movingReedScrub * 0.045f;

                // Phase-preserving viscoelastic felt energy absorption when slow hammer grazes a louder vibrating reed,
                // paired with full forward impulse addition when hammer carries more energy than current vibration!
                float contactShape = std::min(1.0f, delta * 20.0f + 0.25f * fc);
                float softFeltFactor = 1.15f - 0.35f * strikeHardnessNorm_;
                float fundAbsorb  = std::min(0.12f, 0.15f * excess * softFeltFactor * contactShape * step);
                float upperAbsorb = std::min(0.22f, (delta * 1.6f + 0.38f * excess * softFeltFactor * contactShape) * step);
                float impulseScale = 1.0f - 0.62f * excess;
                float impulse = fc * step * impulseScale;

                for (int m = 0; m < kNumModes; ++m)
                {
                    if (!modeEnabled_[m])
                        continue;

                    if (m >= 3)
                    {
                        // Felt tip touching vibrating metal naturally absorbs high overtone ring first
                        float uDamp = 1.0f - upperAbsorb;
                        modeU_[m] *= uDamp;
                        modeV_[m] *= uDamp;
                        float coreSharpness = (fc > 0.35f) ? 1.85f : 0.45f;
                        modeV_[m] -= modeCompliance_[m] * modeStrikeSign_[m] * impulse * coreSharpness;
                    }
                    else
                    {
                        if (fundAbsorb > 0.0f)
                        {
                            float fDamp = 1.0f - fundAbsorb;
                            modeU_[m] *= fDamp;
                            modeV_[m] *= fDamp;
                        }
                        modeV_[m] -= modeCompliance_[m] * modeStrikeSign_[m] * impulse;
                    }

                    // Soft modal energy safety ceiling for 50 Hz sustain-pedal note spam
                    modeV_[m] = std::max(-1.65f, std::min(1.65f, modeV_[m]));
                }

                if (isStringModel_)
                {
                    float coreSharpness = (fc > 0.30f) ? 1.75f : 0.50f;
                    float strDamp = 1.0f - upperAbsorb;
                    for (int k = 0; k < kNumUpperStr; ++k)
                    {
                        if (!strEnabled_[k])
                            continue;
                        strU_[k] *= strDamp;
                        strV_[k] = std::max(-1.45f, std::min(1.45f, strV_[k] * strDamp - strCompliance_[k] * impulse * coreSharpness));
                    }
                }
            }

            // 3. Symplectic Euler update of hammer velocity & position
            hammerVel_ -= (fc / hammerMass_) * step;
            hammerPos_ += hammerVel_ * step;

            hammerFlightElapsed_ += activeSubDt_;

            // 4. Hammer rebounds clear of the reed -> contact complete!
            if (hammerTouchedReed_ && delta <= 0.0f && hammerVel_ <= 0.0f)
            {
                hammerFlightActive_ = false;
                break;
            }

            if (hammerFlightElapsed_ >= std::max(0.0062f, 0.0068f / pitchContactScale_))
            {
                hammerFlightActive_ = false;
                break;
            }
        }

        return acousticImpactSum / static_cast<float>(activeSubSteps_);
    }

    /**
     * Sub-stepped Pianet Sticky-Pad adhesive suction pull & peel-off pluck solver.
     * Smoothly draws the reed upward with viscoelastic foam pad damping, then snaps free!
     */
    float stepStickyPadPluck()
    {
        float peelAcoustic = 0.0f;
        const float safeDur = std::max(0.00008f, stickyDuration_);

        for (int s = 0; s < activeSubSteps_; ++s)
        {
            for (int m = 0; m < kNumModes; ++m)
            {
                if (!modeEnabled_[m])
                    continue;
                float u = modeU_[m];
                float v = modeV_[m];
                modeU_[m] = subDecay_[m] * (subCos_[m] * u - subSin_[m] * v);
                modeV_[m] = subDecay_[m] * (subSin_[m] * u + subCos_[m] * v);
            }

            float phase = stickyElapsed_ / safeDur;
            if (phase >= 1.0f)
            {
                stickyPluckActive_ = false;
                break;
            }

            // Adhesive pad tension builds as sin(pi * phase) and peels smoothly at phase -> 1
            float adhesionEnv = std::sin(3.14159265358979323846f * phase);
            float pullRate = (2.35f / safeDur) * activeSubDt_;

            float curCoreAmp = std::sqrt(modeU_[0] * modeU_[0] + modeV_[0] * modeV_[0])
                             + 0.45f * std::sqrt(modeU_[1] * modeU_[1] + modeV_[1] * modeV_[1]);
            float excess = (curCoreAmp > hitTargetCoreAmp_)
                ? ((curCoreAmp - hitTargetCoreAmp_) / std::max(0.05f, curCoreAmp))
                : 0.0f;

            for (int m = 0; m < kNumModes; ++m)
            {
                if (!modeEnabled_[m])
                    continue;
                if (excess > 0.0f)
                {
                    // Soft pad grazing a loudly vibrating reed absorbs ~25-35% of excess vibration without muting it!
                    float absorb = ((m >= 2) ? 0.30f : 0.14f) * excess * pullRate;
                    modeU_[m] *= (1.0f - absorb);
                    modeV_[m] *= (1.0f - absorb);
                    modeV_[m] -= modeCompliance_[m] * modeStrikeSign_[m] * stickyTargetPull_ * adhesionEnv * pullRate * 0.30f;
                }
                else
                {
                    float padDamp = (m >= 2) ? (1.0f - 0.85f * pullRate) : (1.0f - 0.35f * pullRate);
                    modeV_[m] = modeV_[m] * padDamp
                              - modeCompliance_[m] * modeStrikeSign_[m] * stickyTargetPull_ * adhesionEnv * pullRate * 0.68f;
                }
            }

            // Faint sticky silicone/leather peel sound right near release (phase 0.7..1.0)
            if (phase > 0.68f)
                peelAcoustic += std::sin((phase - 0.68f) * 28.0f) * stickyTargetPull_ * 0.14f;

            stickyElapsed_ += activeSubDt_;
        }

        return peelAcoustic / static_cast<float>(activeSubSteps_);
    }

    void setupCoilSvf(float cutoffHz, float Q)
    {
        float fClamped = std::max(180.0f, std::min(static_cast<float>(sampleRate_ * 0.44), cutoffHz));
        float g = std::tan(3.14159265358979323846f * fClamped * dt_);
        float k = 1.0f / std::max(0.5f, Q);
        targetCoilG_ = g;
        targetCoilK_ = k;
        coilA1_ = 1.0f / (1.0f + g * (g + k));
        coilA2_ = g * coilA1_;
        coilA3_ = g * coilA2_;
    }

    float processCoilAndWarmthFilter(float v0)
    {
        float v3 = v0 - coilIc2eq_;
        float v1 = sCoilA1_ * coilIc1eq_ + sCoilA2_ * v3;
        float v2 = coilIc2eq_ + sCoilA2_ * coilIc1eq_ + sCoilA3_ * v3;
        coilIc1eq_ = 2.0f * v1 - coilIc1eq_;
        coilIc2eq_ = 2.0f * v2 - coilIc2eq_;

        warmthLpState_ = (1.0f - sWarmthLpCoeff_) * v2 + sWarmthLpCoeff_ * warmthLpState_;
        return warmthLpState_;
    }

    double sampleRate_ = 44100.0;
    float  dt_    = 1.0f / 44100.0f;
    int    contactSubSteps_ = 9;
    float  subDt_ = 1.0f / (44100.0f * 9.0f);
    int    activeSubSteps_  = 9;
    float  activeSubDt_     = 1.0f / (44100.0f * 9.0f);
    float  pitchContactScale_ = 1.0f;

    bool active_ = false;
    bool keyHeld_ = false;
    bool sustainedByPedal_ = false;
    bool resonatorAwake_ = false;
    bool isMutedByDamper_ = false;
    float damperMuteBlend_ = 0.0f;

    // Moving-reed Hunt-Crossley hammer collision state
    bool  hammerFlightActive_  = false;
    bool  hammerTouchedReed_   = false;
    float hammerPos_           = -0.25f;
    float hammerVel_           = 0.0f;
    float hammerMass_          = 0.72f;
    float hammerStiffness_     = 45.0f;
    float hammerExponent_      = 1.85f;
    float hammerHysteresis_    = 0.65f;
    float hammerFlightElapsed_ = 0.0f;
    float hitTargetCoreAmp_    = 0.5f;
    float strikeHardnessNorm_  = 0.5f;
    float contactGrazeEnv_     = 0.0f;

    // Pianet Sticky-Pad pluck state
    bool  stickyPluckActive_ = false;
    float stickyElapsed_     = 0.0f;
    float stickyDuration_    = 0.0022f;
    float stickyTargetPull_  = 0.5f;

    int midiNote_ = -1;
    uint64_t voiceAge_ = 0;
    uint32_t strikeRngState_ = 0x9E3779B9u;
    float rawVelocity_ = 0.0f;
    float f0_ = 440.0f;
    float pitchChirpCents_ = 0.0f;
    float targetPitchJitterCents_ = 0.0f;
    float smoothPitchJitterCents_ = 0.0f;
    float strikePosJitter_ = 0.0f;
    float strikeHardnessJitter_ = 1.0f;
    float strikeChimeJitter_ = 1.0f;

    float targetBloom_ = 0.5f;
    float smoothBloom_ = 0.5f;
    float registerGainComp_ = 1.0f;

    float paramSlewCoeff_  = 0.99f;
    float knobSlewCoeff_   = 0.995f;
    float damperSlewCoeff_ = 0.99f;
    float stealFadeCoeff_  = 0.98f;
    float switchFadeCoeff_ = 0.995f;
    float stealTailL_ = 0.0f, stealTailR_ = 0.0f;
    float lastOutL_ = 0.0f, lastOutR_ = 0.0f;
    float switchTail_ = 0.0f;
    float lastPickupOut_ = 0.0f;
    bool  smoothParamsInit_ = false;
    float sPickupDist_ = 0.55f, sPickupSym_ = 0.35f, sCoilInd_ = 0.62f, sChimeLevel_ = 0.50f, sStrikePos_ = 0.50f;
    float sPmMix_ = 0.0f, sPmIndex_ = 0.48f, sA4TuningHz_ = 440.0f;
    float targetCoilG_ = 0.2f, targetCoilK_ = 1.2f, sCoilG_ = 0.2f, sCoilK_ = 1.2f, sWarmthLpCoeff_ = 0.5f;
    float sCoilA1_ = 0.0f, sCoilA2_ = 0.0f, sCoilA3_ = 0.0f;
    TransducerModel lastModel_ = TransducerModel::IronFork;
    PickupModel     lastPickup_ = PickupModel::AutoMatched;
    int             lastPmRatio_ = 4;

    // Parallel Dual-Branch DX Phase-Modulation (PM) Tone & Bell state
    float pmCarrierPhase_       = 0.0f;
    float pmModPhase_           = 0.0f;
    float pmBodyCarPhase_       = 0.0f;
    float pmBodyModPhase_       = 0.0f;
    float pmPrevMod_            = 0.0f;
    float pmPrevBodyMod_        = 0.0f;
    float pmCarrierState_       = 0.0f;
    float pmCarrierLag_         = 0.0f;
    float pmModState_           = 0.0f;
    float pmModLag_             = 0.0f;
    float pmCarrierDecay_       = 0.9995f;
    float pmCarrierDamperDecay_ = 0.995f;
    float pmModDecay_           = 0.999f;
    float pmModDamperDecay_     = 0.992f;
    float pmAttackCoeff_        = 0.97f;
    float pmSwitchTail_         = 0.0f;
    float lastPmOut_            = 0.0f;
    float bowTargetLevel_       = 0.78f;

    float pan_ = 0.0f;
    float panGainL_ = 0.7071f;
    float panGainR_ = 0.7071f;

    KeyPhysicalProfile profile_;
    VoiceParameters cachedParams_;
    KeyActionMechanics action_;

    bool  modeEnabled_[kNumModes]     = { false };
    float modeCos_[kNumModes]         = { 1.0f };
    float modeSin_[kNumModes]         = { 0.0f };
    float modeDecay_[kNumModes]       = { 0.999f };
    float modeDamperDecay_[kNumModes] = { 0.99f };
    float subCos_[kNumModes]          = { 1.0f };
    float subSin_[kNumModes]          = { 0.0f };
    float subDecay_[kNumModes]        = { 0.9999f };
    float modeStrikeSign_[kNumModes]  = { 1.0f };
    float modeCompliance_[kNumModes]  = { 1.0f };
    float modeU_[kNumModes]           = { 0.0f };
    float modeV_[kNumModes]           = { 0.0f };

    // Dispersive 16-Harmonic String Bank (n = 6..18) for Clavinet D6 & CP-80 Electric Grand
    bool  isStringModel_                = false;
    bool  strEnabled_[kNumUpperStr]     = { false };
    float strCos_[kNumUpperStr]         = { 1.0f };
    float strSin_[kNumUpperStr]         = { 0.0f };
    float strDecay_[kNumUpperStr]       = { 0.999f };
    float strDamperDecay_[kNumUpperStr] = { 0.99f };
    float strSubCos_[kNumUpperStr]      = { 1.0f };
    float strSubSin_[kNumUpperStr]      = { 0.0f };
    float strSubDecay_[kNumUpperStr]    = { 0.9999f };
    float strCompliance_[kNumUpperStr]  = { 0.1f };
    float strU_[kNumUpperStr]           = { 0.0f };
    float strV_[kNumUpperStr]           = { 0.0f };

    // TPT SVF + 1-pole state for pickup coil inductance, HF damping & Pitch-Tracked f0 Resonator Tube
    float coilA1_ = 0.0f, coilA2_ = 0.0f, coilA3_ = 0.0f;
    float coilIc1eq_ = 0.0f, coilIc2eq_ = 0.0f;
    float tubeA1_ = 0.0f, tubeA2_ = 0.0f, tubeA3_ = 0.0f, tubeK_ = 0.25f;
    float tubeIc1eq_ = 0.0f, tubeIc2eq_ = 0.0f;
    float warmthLpCoeff_ = 0.5f;
    float warmthLpState_ = 0.0f;
    float attackEnvCoeff_ = 0.95f;
    float attackCushionEnv_ = 1.0f;
    float sharedHarpBump_ = 0.0f;

    // 140B Tube Triode sag, Piezo bridge, Kalimba gourd, Marimba tube, Vibe motor, Clav bridge & Bow/Glass sustainer
    float tubeSagAttack_ = 0.99f, tubeSagRelease_ = 0.999f;
    float tubeSagEnv_ = 0.0f;
    float piezoBodyLpCoeff_ = 0.9f;
    float piezoBodyState_ = 0.0f;
    float gourdBodyLpCoeff_ = 0.95f;
    float gourdBodyState_ = 0.0f;
    float marimbaTubeLpCoeff_ = 0.95f;
    float marimbaTubeState_ = 0.0f;
    float clavBridgeLpCoeff_ = 0.92f;
    float clavBridgeState_ = 0.0f;
    float vibeMotorPhase_ = 0.0f;
    float bowAttackCoeff_ = 0.999f;
    float glassAttackCoeff_ = 0.9995f;
    float bowSustainEnv_ = 0.0f;

    // Acoustic dipole radiation & hammer-tap filters for External Microphone
    float airDipoleHpCoeff_ = 0.92f;
    float airDipoleX1_ = 0.0f, airDipoleY1_ = 0.0f;
    float airDipole2X1_ = 0.0f, airDipole2Y1_ = 0.0f;
    float airCaseLpCoeff_ = 0.5f;
    float airCaseLp_ = 0.0f;
    float tapLpCoeff_ = 0.6f;
    float tapLpState_ = 0.0f;
    float chimeAirLpCoeff_ = 0.4f;
    float chimeAirLpState_ = 0.0f;

    // 1-pole filters for DC block & thin-touch fringe shaping
    float dcBlockCoeff_ = 0.995f;
    float dcBlockX1_ = 0.0f, dcBlockY1_ = 0.0f;
    float thinHpCoeff_ = 0.95f;
    float thinHpX1_ = 0.0f, thinHpY1_ = 0.0f;
};

} // namespace FluxHarpDSP
