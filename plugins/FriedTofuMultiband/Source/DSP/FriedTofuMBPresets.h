#pragma once

#include "MultibandEngine.h"
#include <array>

namespace FriedTofuDSP
{

struct MBFactoryPreset
{
    const char* name;
    const char* category;
    MultibandParams params;
};

inline BandSettings makeBand(float driveDb, float netZ, float capPf, int dA, int dB,
                             float gainDb = 0.0f, float widthPct = 100.0f, bool bypass = false,
                             float toneHz = 20000.0f, int routing = kBandRoutingStereo, float dynEnv = 0.0f) noexcept
{
    BandSettings b;
    b.driveDb = driveDb; b.networkZ = netZ; b.capPf = capPf;
    b.diodeA = dA; b.diodeB = dB;
    b.gainDb = gainDb; b.widthPct = widthPct;
    b.toneHz = toneHz; b.routing = routing; b.dynEnv = dynEnv;
    b.mute = false; b.solo = false; b.bypass = bypass;
    return b;
}

inline MultibandParams makeMBPreset(float xLow, float xHigh, float mixPct,
                                    BandSettings low, BandSettings mid, BandSettings high,
                                    float masterDriveDb = 0.0f,
                                    int xoverMode = kCrossoverLinearPhase,
                                    int osMode = kOversample4x) noexcept
{
    MultibandParams p;
    p.masterDriveDb = masterDriveDb;
    p.masterTrimDb  = 0.0f; // Mandatory AGENTS.md Rule 2: 0.0 dB unity trim
    p.masterMixPct  = mixPct;
    p.xoverLowHz    = xLow;
    p.xoverHighHz   = xHigh;
    p.oversample    = osMode;
    p.crossoverMode = xoverMode;
    p.hqOffline     = true;
    p.autoGain      = true;
    p.softBypass    = false;
    p.deltaMode     = false;
    p.bandLink      = false;
    p.bands = { low, mid, high };
    return p;
}

inline const std::array<MBFactoryPreset, 20>& getMBFactoryPresets() noexcept
{
    static const std::array<MBFactoryPreset, 20> kPresets = {{
        // --- MASTERING & GLUE (4) ---
        { "01. Studio Tri-Band Default",   "Mastering", makeMBPreset(250.0f, 3000.0f, 100.0f,
            makeBand( 6.0f, 1000.0f, 120.0f, 1, 1, 0.0f,  85.0f),
            makeBand(12.0f, 2200.0f, 180.0f, 0, 1, 0.0f, 100.0f),
            makeBand( 8.0f, 4700.0f,  80.0f, 3, 3, 0.0f, 115.0f)) },
        { "02. Master Bus Silky Ge Glue",  "Mastering", makeMBPreset(180.0f, 3600.0f,  80.0f,
            makeBand( 4.0f, 1200.0f,  80.0f, 1, 1, 0.0f,  60.0f),
            makeBand( 8.0f, 1600.0f, 140.0f, 1, 1, 0.0f, 100.0f),
            makeBand( 7.0f, 2400.0f,  60.0f, 3, 3, 0.0f, 120.0f)) },
        { "03. Tight Mono Sub + Wide Air", "Mastering", makeMBPreset(140.0f, 4200.0f, 100.0f,
            makeBand( 9.0f,  900.0f, 100.0f, 1, 1, 0.0f,   0.0f),
            makeBand(10.0f, 2000.0f, 160.0f, 0, 1, 0.0f, 100.0f),
            makeBand(14.0f, 3300.0f,  40.0f, 2, 3, 0.0f, 145.0f)) },
        { "04. Clean LED Soft Clipper",    "Mastering", makeMBPreset(220.0f, 2800.0f, 100.0f,
            makeBand( 8.0f, 1800.0f,  60.0f, 3, 3, 0.0f,  90.0f),
            makeBand(10.0f, 2200.0f,  60.0f, 3, 3, 0.0f, 100.0f),
            makeBand( 9.0f, 2800.0f,  60.0f, 3, 3, 0.0f, 110.0f)) },

        // --- DRUMS & BASS (4) ---
        { "05. Parallel Drum Smash",       "Drums",     makeMBPreset(180.0f, 3200.0f,  55.0f,
            makeBand(18.0f,  820.0f, 200.0f, 0, 0, 0.0f,  30.0f),
            makeBand(22.0f, 1500.0f, 300.0f, 0, 1, 0.0f, 105.0f),
            makeBand(16.0f, 2200.0f,  90.0f, 2, 2, 0.0f, 125.0f)) },
        { "06. 808 Sub Growl & Clean Top", "Drums",     makeMBPreset(280.0f, 3500.0f, 100.0f,
            makeBand(20.0f, 1000.0f, 250.0f, 0, 1, 0.0f,   0.0f),
            makeBand(14.0f, 2200.0f, 120.0f, 3, 0, 0.0f, 100.0f),
            makeBand( 0.0f, 2200.0f,   0.0f, 0, 0, 0.0f, 100.0f, true)) },
        { "07. Punchy Kick + Crisp Hat",   "Drums",     makeMBPreset(160.0f, 4800.0f,  90.0f,
            makeBand(12.0f, 1100.0f, 150.0f, 3, 1, 0.0f,   0.0f),
            makeBand( 5.0f, 2000.0f, 100.0f, 1, 1, 0.0f, 100.0f),
            makeBand(18.0f, 1800.0f,  50.0f, 0, 2, 0.0f, 130.0f)) },
        { "08. Rock Bass Split Grit",      "Drums",     makeMBPreset(320.0f, 2600.0f, 100.0f,
            makeBand( 3.0f, 1500.0f,  60.0f, 1, 1, 0.0f,   0.0f),
            makeBand(24.0f, 2200.0f, 420.0f, 0, 0, 0.0f, 100.0f),
            makeBand(12.0f, 3300.0f, 150.0f, 3, 3, 0.0f, 100.0f)) },

        // --- VOCALS & INSTRUMENTS (4) ---
        { "09. Asym Vocal Presence",       "Vocal",     makeMBPreset(240.0f, 3800.0f,  85.0f,
            makeBand( 2.0f, 1200.0f,  80.0f, 1, 1, 0.0f,  50.0f),
            makeBand(15.0f, 1800.0f, 200.0f, 3, 1, 0.0f, 100.0f),
            makeBand(10.0f, 2600.0f,  60.0f, 0, 1, 0.0f, 115.0f)) },
        { "10. Warm Rhodes & Keys",        "Vocal",     makeMBPreset(220.0f, 2400.0f,  90.0f,
            makeBand( 8.0f, 1000.0f, 220.0f, 1, 1, 0.0f,  80.0f),
            makeBand(13.0f, 1500.0f, 360.0f, 0, 1, 0.0f, 110.0f),
            makeBand( 9.0f, 3900.0f, 120.0f, 3, 3, 0.0f, 125.0f)) },
        { "11. Guitar Bus Tri-Diode",      "Vocal",     makeMBPreset(200.0f, 2800.0f, 100.0f,
            makeBand(10.0f,  900.0f, 140.0f, 3, 3, 0.0f,  60.0f),
            makeBand(21.0f, 3300.0f, 680.0f, 0, 0, 0.0f, 115.0f),
            makeBand(14.0f, 2400.0f, 220.0f, 1, 0, 0.0f, 120.0f)) },
        { "12. Mid-Only Crunch Focus",     "Vocal",     makeMBPreset(300.0f, 2500.0f, 100.0f,
            makeBand( 0.0f, 1000.0f,   0.0f, 0, 0, 0.0f,  90.0f, true),
            makeBand(20.0f, 1800.0f, 300.0f, 0, 1, 0.0f, 110.0f),
            makeBand( 0.0f, 2200.0f,   0.0f, 0, 0, 0.0f, 110.0f, true)) },

        // --- CREATIVE & EXTREME (4) ---
        { "13. Ge Low / Si Mid / LED Hi",  "Creative",  makeMBPreset(260.0f, 3000.0f, 100.0f,
            makeBand(14.0f,  820.0f, 400.0f, 1, 1, 0.0f,  40.0f),
            makeBand(18.0f, 2200.0f, 280.0f, 0, 0, 0.0f, 100.0f),
            makeBand(16.0f, 1600.0f, 120.0f, 3, 3, 0.0f, 130.0f)) },
        { "14. Schottky High Sparkler",    "Creative",  makeMBPreset(220.0f, 4000.0f,  75.0f,
            makeBand( 0.0f, 1000.0f,   0.0f, 1, 1, 0.0f,  85.0f, true),
            makeBand( 6.0f, 1600.0f, 100.0f, 1, 1, 0.0f, 100.0f),
            makeBand(22.0f, 1800.0f,  40.0f, 2, 2, 0.0f, 145.0f)) },
        { "15. Capacitive Slew Melt 3B",   "Creative",  makeMBPreset(240.0f, 2600.0f, 100.0f,
            makeBand(16.0f, 4700.0f, 6000.0f, 1, 0, 0.0f,  60.0f),
            makeBand(22.0f, 6800.0f, 8200.0f, 0, 1, 0.0f, 105.0f),
            makeBand(18.0f, 4700.0f, 4700.0f, 3, 2, 0.0f, 135.0f)) },
        { "16. Deep Fried Master Wall",    "Creative",  makeMBPreset(200.0f, 3000.0f, 100.0f,
            makeBand(22.0f,  680.0f, 500.0f, 1, 1, 0.0f,  35.0f),
            makeBand(26.0f,  820.0f, 400.0f, 0, 0, 0.0f, 100.0f),
            makeBand(24.0f, 1000.0f, 180.0f, 2, 3, 0.0f, 130.0f)) },

        // --- v1.2 MIN-PHASE, M/S & DYNAMIC (4) ---
        { "17. Zero-Lat Live Track LR4",   "Dynamic",   makeMBPreset(240.0f, 3200.0f, 100.0f,
            makeBand( 9.0f, 1200.0f, 100.0f, 7, 7, 0.0f,  40.0f, false, 20000.0f, kBandRoutingStereo,  20.0f),
            makeBand(14.0f, 1800.0f, 180.0f, 6, 1, 0.0f, 100.0f, false, 15000.0f, kBandRoutingStereo,  25.0f),
            makeBand(11.0f, 3300.0f,  60.0f, 4, 4, 0.0f, 120.0f, false, 20000.0f, kBandRoutingStereo,  15.0f),
            0.0f, kCrossoverMinimumPhase, kOversample1x) },
        { "18. Blue LED + Zener Master",   "Mastering", makeMBPreset(170.0f, 3800.0f, 100.0f,
            makeBand(12.0f, 1000.0f,  80.0f, 5, 5, 0.0f,   0.0f, false, 20000.0f, kBandRoutingStereo, -20.0f),
            makeBand(11.0f, 2000.0f, 140.0f, 6, 6, 0.0f, 100.0f, false, 18000.0f, kBandRoutingStereo,  20.0f),
            makeBand(14.0f, 2800.0f,  50.0f, 4, 4, 0.0f, 130.0f, false, 20000.0f, kBandRoutingSideOnly, 15.0f)) },
        { "19. Dynamic Drum Transients",   "Dynamic",   makeMBPreset(190.0f, 3400.0f,  85.0f,
            makeBand(16.0f,  900.0f, 220.0f, 7, 7, 0.0f,  25.0f, false, 20000.0f, kBandRoutingStereo,  35.0f),
            makeBand(18.0f, 1600.0f, 260.0f, 0, 1, 0.0f, 105.0f, false, 11500.0f, kBandRoutingStereo, -35.0f),
            makeBand(15.0f, 2400.0f,  70.0f, 4, 3, 0.0f, 125.0f, false, 19000.0f, kBandRoutingStereo,  20.0f),
            0.0f, kCrossoverMinimumPhase, kOversample4x) },
        { "20. M/S Tri-Band Vocal Sculpt", "Vocal",     makeMBPreset(230.0f, 3600.0f,  90.0f,
            makeBand( 6.0f, 1200.0f, 100.0f, 1, 1, 0.0f,  60.0f, false, 20000.0f, kBandRoutingMidOnly,   0.0f),
            makeBand(15.0f, 1800.0f, 220.0f, 6, 3, 0.0f, 100.0f, false, 14000.0f, kBandRoutingMidOnly,  28.0f),
            makeBand(14.0f, 2600.0f,  60.0f, 4, 1, 0.0f, 135.0f, false, 20000.0f, kBandRoutingSideOnly, 15.0f)) }
    }};
    return kPresets;
}

} // namespace FriedTofuDSP
