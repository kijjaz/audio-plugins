#pragma once

#include "FriedTofuEngine.h"
#include <array>

namespace FriedTofuDSP
{

struct FactoryPreset
{
    const char* name;
    const char* category;
    FriedTofuParams params;
};

inline FriedTofuParams makePreset(
    float driveDb, float networkZ, int diodeA, int diodeB,
    float toneHz, float mixPercent, float capPf, float tightHz,
    int routing = kRoutingStereo, float dynEnv = 0.0f) noexcept
{
    FriedTofuParams p;
    p.driveDb    = driveDb;
    p.networkZ   = networkZ;
    p.diodeA     = diodeA;
    p.diodeB     = diodeB;
    p.toneHz     = toneHz;
    p.mixPercent = mixPercent;
    p.trimDb     = 0.0f; // Mandatory AGENTS.md Rule 2: 0.0 dB unity trim
    p.oversample = kOversample4x;
    p.capPf      = capPf;
    p.tightHz    = tightHz;
    p.routing    = routing;
    p.autoGain   = true;
    p.hqOffline  = true;
    p.softBypass = false;
    p.dynEnv     = dynEnv;
    p.deltaMode  = false;
    return p;
}

inline const std::array<FactoryPreset, 20>& getFactoryPresets() noexcept
{
    static const std::array<FactoryPreset, 20> kPresets = {{
        // --- CLASSIC & MASTERING GLUE (4) ---
        { "01. Glue - Silky Ge SYM",     "Mastering", makePreset(  6.0f,  1000.0f, 1, 1, 16500.0f, 100.0f,  120.0f,  20.0f, kRoutingStereo) },
        { "02. Mastering LED Soft Ceiling","Mastering",makePreset( 11.0f,  1800.0f, 3, 3, 18500.0f, 100.0f,   80.0f,  35.0f, kRoutingStereo) },
        { "03. Mid-Side Air Sheen",      "Mastering", makePreset( 14.0f,  2400.0f, 0, 1, 17000.0f,  65.0f,  150.0f, 180.0f, kRoutingSideOnly) },
        { "04. Center Vocal Triode Push","Mastering", makePreset( 13.0f,  1600.0f, 3, 1, 13500.0f,  75.0f,  320.0f,  95.0f, kRoutingMidOnly) },

        // --- BUS CRUNCH & ASYMMETRIC MOJO (4) ---
        { "05. Mojo - Crisp Si SYM",     "Bus Drive", makePreset( 20.0f,  2000.0f, 0, 0, 12500.0f, 100.0f,  240.0f,  60.0f, kRoutingStereo) },
        { "06. Glue/Mojo - Si+Ge ASYM",  "Bus Drive", makePreset( 16.0f,  1600.0f, 0, 1, 14000.0f, 100.0f,  180.0f,  45.0f, kRoutingStereo) },
        { "07. Drum Bus Parallel Snap",  "Bus Drive", makePreset( 22.0f,  1200.0f, 3, 0, 11000.0f,  55.0f,  420.0f,  90.0f, kRoutingStereo) },
        { "08. 808 Sub Tight Harmonics", "Bus Drive", makePreset( 18.0f,  1500.0f, 0, 2,  6500.0f,  85.0f,  600.0f, 130.0f, kRoutingStereo) },

        // --- PEDAL & BOUTIQUE CLIPPERS (4) ---
        { "09. Germanium Velvet Fuzz",   "Boutique",  makePreset( 28.0f,   630.0f, 1, 1,  7800.0f, 100.0f, 1800.0f,  85.0f, kRoutingStereo) },
        { "10. Green Screamer Snubber",  "Boutique",  makePreset( 24.0f,  4700.0f, 0, 0,  5200.0f, 100.0f, 4700.0f, 220.0f, kRoutingStereo) },
        { "11. Flash-Fried BAT41 Sizzle","Boutique",  makePreset( 19.0f,  2200.0f, 2, 2, 13000.0f, 100.0f,  140.0f,  75.0f, kRoutingStereo) },
        { "12. Deep-Fried Red LED Stack","Boutique",  makePreset( 26.0f,   820.0f, 3, 3,  9800.0f, 100.0f,  680.0f,  90.0f, kRoutingStereo) },

        // --- CREATIVE & EXTREME WDF (4) ---
        { "13. LED+BAT41 Extreme Asym",  "Creative",  makePreset( 25.0f,  1400.0f, 3, 2, 10500.0f, 100.0f,  500.0f,  80.0f, kRoutingStereo) },
        { "14. Capacitive Slew Melt",    "Creative",  makePreset( 30.0f,  6800.0f, 0, 1,  6800.0f, 100.0f,12000.0f,  70.0f, kRoutingStereo) },
        { "15. Synth Lead Brass Bite",   "Creative",  makePreset( 21.0f,  1100.0f, 0, 3, 12000.0f,  90.0f,  350.0f, 110.0f, kRoutingStereo) },
        { "16. Crispy Iron Wall +34dB",  "Creative",  makePreset( 34.0f,   470.0f, 0, 0,  8500.0f, 100.0f, 1200.0f, 100.0f, kRoutingStereo) },

        // --- v1.2 DYNAMIC & EXPANDED DIODES (4) ---
        { "17. Hi-Fi Blue LED Bloom",    "Dynamic",   makePreset( 16.0f,  1800.0f, 4, 4, 19000.0f, 100.0f,   90.0f,  30.0f, kRoutingStereo,  28.0f) },
        { "18. Zener 3.3V Drum Protect", "Dynamic",   makePreset( 22.0f,   900.0f, 5, 5, 14500.0f,  85.0f,  160.0f,  85.0f, kRoutingStereo, -35.0f) },
        { "19. Triode Grid Vocal Velvet","Dynamic",   makePreset( 14.0f,  2200.0f, 6, 1, 15000.0f,  80.0f,  240.0f,  90.0f, kRoutingMidOnly, 22.0f) },
        { "20. MOSFET Creamy Sustain",   "Dynamic",   makePreset( 20.0f,  1500.0f, 7, 7, 11500.0f, 100.0f,  450.0f,  65.0f, kRoutingStereo,  25.0f) }
    }};
    return kPresets;
}

} // namespace FriedTofuDSP
