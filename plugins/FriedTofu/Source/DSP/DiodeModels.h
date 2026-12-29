#pragma once

namespace FriedTofuDSP
{

struct DiodeParams
{
    const char* name;
    double Is;   // Reverse saturation current (A)
    double N;    // Ideality / emission coefficient
    double Rs;   // Ohmic bulk series resistance (Ohms)
    double Cj0;  // Zero-bias junction capacitance (Farads)
};

// SPICE semiconductor models (indices 0..3 strictly preserved for DAW backward compatibility)
static constexpr DiodeParams AvailableDiodes[] = {
    // 0: Si 1N4148 (Crisp, fast silicon switching diode, Cj0 ~ 4 pF)
    { "Si 1N4148 (Crisp)", 2.52e-9,  1.752, 0.568, 4.0e-12 },
    // 1: Ge 1N34A (Silky, soft point-contact germanium, Cj0 ~ 1.2 pF)
    { "Ge 1N34A (Silky)",  200.0e-12,2.190, 0.084, 1.2e-12 },
    // 2: Schottky BAT41 (Flash Fried, low barrier ~0.3V, Cj0 ~ 2.0 pF)
    { "Schottky BAT41",    2.00e-8,  1.050, 1.200, 2.0e-12 },
    // 3: Red LED (Deep Fried, GaAsP ~1.75V high headroom, Cj0 ~ 18 pF)
    { "Red LED (Deep)",    9.30e-19, 1.840, 3.500, 18.0e-12 }
};

static constexpr int NumDiodeTypes = sizeof(AvailableDiodes) / sizeof(AvailableDiodes[0]);

} // namespace FriedTofuDSP
