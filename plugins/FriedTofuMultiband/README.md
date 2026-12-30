# Fried Tofu Multiband v1.2.0 (VST3 / AU / Standalone)

**Fried Tofu Multiband** is a 3-band reactive Wave Digital Filter (WDF) diode-clipping and Mid-Side saturation console with switchable **Linear-Phase FIR** and **0-Latency Minimum-Phase `LR4`** crossovers.

📄 **[Mathematical Whitepaper (`docs/FriedTofuMultiband_Whitepaper.pdf`)](docs/FriedTofuMultiband_Whitepaper.pdf)**

---

## Key Features (v1.2.0)

- **Dual Crossover Topologies (`XOVER MODE`)**:
  - **Linear Phase**: Sample-rate-scaled Type-I Blackman-Harris complementary FIR tree (`255 / 277 / 553` taps @ `44.1 / 48 / 96 kHz`) achieving a **`-150.51 dB`** reconstruction null across all sample rates.
  - **Minimum Phase (0-Lat)**: Zero-latency 4th-order Linkwitz-Riley (`LR4`, `24 dB/oct`) TPT SVF crossover with `AP2` inter-band and parallel-dry all-pass phase matching (**`-144.49 dB`** bypassed Delta null @ 4x OS, `0` samples total latency at `1x` OS).
- **Per-Band 8-Diode Reactive WDF & M/S Shaping**:
  - Independent `PATH A (+)` / `PATH B (-)` across **8 SPICE diode models** (`Si 1N4148`, `Ge 1N34A`, `Schottky BAT41`, `Red LED`, `Blue LED Hi-Fi`, `Zener 3.3V Rail`, `Triode Grid Soft`, `MOSFET Velvet`).
  - Per-band `Drive`, `Net Z`, `Snub Cap` ($C_p$), `Tone LP` (`700–20000 Hz`), `Dyn Env` (`-100%..+100%`), `Routing` (`Stereo / Mid Only / Side Only`), `Stereo Width` (`0–200%`), `Level`, `Mute`, `Solo`, and integer-delay-matched `Bypass`.
- **Relative Band Linking (`LINK BANDS`) & `DELTA` Audition**:
  - `LINK BANDS` applies relative knob deltas across all 3 bands simultaneously while preserving inter-band offsets.
  - `DELTA` auditions the exact phase-aligned `Wet - Dry * Trim` harmonic difference in both Linear-Phase and Minimum-Phase modes.
- **Interactive Visualizers & Presets**:
  - Draggable 3-band crossover analyzer, dual-trace `WET/DRY` oscilloscope, live per-band reactive WDF hysteresis loop, `A/B` compare, resizable `80%–140%` UI, and **20 factory presets calibrated at `0.0 dB` master trim**.

---

## Building & Verifying Locally

```bash
cmake -S plugins/FriedTofuMultiband -B build_ftmb -DCMAKE_BUILD_TYPE=Release
cmake --build build_ftmb --config Release --parallel 4
./build_ftmb/calibrate_fried_tofu_multiband
```
