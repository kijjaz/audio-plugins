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
    { "Si 1N4148 (Crisp)",  2.52e-9,  1.752,  0.568,  4.0e-12 },
    // 1: Ge 1N34A (Silky, soft point-contact germanium, Cj0 ~ 1.2 pF)
    { "Ge 1N34A (Silky)",   200.0e-12,2.190,  0.084,  1.2e-12 },
    // 2: Schottky BAT41 (Flash Fried, low barrier ~0.3V, Cj0 ~ 2.0 pF)
    { "Schottky BAT41",     2.00e-8,  1.050,  1.200,  2.0e-12 },
    // 3: Red LED (Deep Fried, GaAsP ~1.75V high headroom, Cj0 ~ 18 pF)
    { "Red LED (Deep)",     9.30e-19, 1.840,  3.500, 18.0e-12 },
    // 4: Blue/White GaN LED (~2.75V ultra-high headroom, tight transient snap)
    { "Blue LED (Hi-Fi)",   1.50e-21, 2.550,  4.200, 22.0e-12 },
    // 5: Zener 3.3V Rail (~3.3V sharp modern knee, low bulk resistance)
    { "Zener 3.3V (Rail)",  1.00e-26, 2.350,  0.350, 35.0e-12 },
    // 6: Tube Triode Grid (Warm logarithmic/soft-knee compression)
    { "Triode Grid (Soft)", 8.00e-6,  6.200, 12.000,  4.5e-12 },
    // 7: MOSFET Body Diode (Thick, high-capacitance creamy velvet slew)
    { "MOSFET (Velvet)",    1.20e-7,  2.850,  1.800, 85.0e-12 }
};

static constexpr int NumDiodeTypes = sizeof(AvailableDiodes) / sizeof(AvailableDiodes[0]);

} // namespace FriedTofuDSP
