# Fried Tofu v1.2.0 (VST3 / AU / Standalone)

**Fried Tofu** is a reactive one-port Wave Digital Filter (WDF) diode-clipper and dynamic analog saturation plugin built with JUCE 8 and C++17. It models an anti-parallel semiconductor diode network with SPICE ohmic bulk series resistance ($R_s$) and parallel junction/snubber capacitance ($C_j + C_p$).

📄 **[Mathematical Whitepaper (`FriedTofu_Math_and_DSP.pdf`)](FriedTofu_Math_and_DSP.pdf)**

---

## Features (v1.2.0)

- **Reactive One-Port WDF Diode Core**:
  - Variable network impedance $R_{\text{net}}$ (`200 Ohms` to `22 kOhms`) and parallel snubber capacitor $C_p$ (`0` to `15000 pF`).
  - Damped Newton-Raphson Shockley solver in `double` precision with warm-start memory and extended `arg <= 64` linear tangent continuation.
- **8 SPICE Semiconductor Flavors** (mixable independently on `PATH A (+)` and `PATH B (-)`):
  - `0` **Si 1N4148 (Crisp)**: Fast silicon switching diode ($\approx 0.62\,\text{V}$).
  - `1` **Ge 1N34A (Silky)**: Soft point-contact germanium ($\approx 0.28\,\text{V}$).
  - `2` **Schottky BAT41**: Low-barrier metal-semiconductor sizzle ($\approx 0.32\,\text{V}$).
  - `3` **Red LED (Deep)**: High-headroom GaAsP valve-style punch ($\approx 1.85\,\text{V}$).
  - `4` **Blue LED (Hi-Fi)**: Wide-bandgap GaN ultra-high headroom ($\approx 2.75\,\text{V}$).
  - `5` **Zener 3.3V (Rail)**: Sharp modern clipper wall ($\approx 3.30\,\text{V}$, $R_s = 0.35\,\Omega$).
  - `6` **Triode Grid (Soft)**: Gentle exponential/logarithmic tube-grid knee ($N = 6.20$).
  - `7` **MOSFET (Velvet)**: Creamy high-capacitance MOSFET body diode ($C_{j0} = 85\,\text{pF}$).
- **Envelope-Reactive Dynamic Drive (`DYN ENV`, `-100%..+100%`)**:
  - Sample-rate-invariant `2 ms` attack / `65 ms` release envelope follower with nominal auto-gain compensation.
  - Positive values produce dynamic transient bloom; negative values protect transients while saturating sustain.
- **Studio Routing, Oversampling & Auditioning**:
  - `Stereo`, `Mid Only`, and `Side Only` M/S saturation routing.
  - `Pre-Tight HP` (`20–350 Hz`, phase-coherently restored post-clip) & Zavalishin TPT Butterworth `Tone LP` (`700–20000 Hz`).
  - `1x / 2x / 4x / 8x` integer-PDC linear-phase half-band oversampling + `HQ 8x` automatic offline bounce.
  - **`DELTA` (`Wet - Dry`)** difference auditioning, PDC-coherent `WET/DRY` mix, `A/B` compare, soft bypass, and **20 factory presets at `0.0 dB` unity trim**.

---

## Building & Verifying Locally

```bash
cmake -S plugins/FriedTofu -B build_ft -DCMAKE_BUILD_TYPE=Release
cmake --build build_ft --config Release --parallel 4
./build_ft/calibrate_fried_tofu
```
