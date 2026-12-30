# Vacuum Tape Sim (v1.2.0)

**Stateful RK4 Jiles-Atherton Ferromagnetic Tape, Faraday Transformer Iron, Mid-Side Mastering Matrix, ITU-R BS.1770-4 LUFS & 4x True-Peak Mastering Console** *(VST3, AU, Standalone — macOS Universal 11.0+ & Windows x64)*

* 📄 **[Mathematical Whitepaper (`VacuumTapeSim_Whitepaper.pdf`)](docs/VacuumTapeSim_Whitepaper.pdf)** *(Complete LaTeX derivation & 9-gate ASan/UBSan verification report)*
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download VacuumTapeSim-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/vacuumtapesim-v1.2.0/VacuumTapeSim-macOS-Universal.zip)** *(Universal `arm64` + `x86_64`, macOS 11.0+ — VST3, AU, Standalone App)*
  - 🪟 **[Download VacuumTapeSim-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/vacuumtapesim-v1.2.0/VacuumTapeSim-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/vacuum_tape_sim.yml)**

---

## Overview

**Vacuum Tape Sim (`v1.2.0`)** models a complete end-of-chain mix-bus and mastering tape transfer console inspired by modded **Ampex ATR-102** and **Studer A820** mastering machines:

1. **Three Transformer / Servo Electronics Topologies (`Servo Direct` | `Steel Bus` | `Nickel Master`) + `IRON` (`0 - 100%`)**:
   - Models Faraday low-frequency magnetic core flux integration (`< 145 Hz` saturates the iron core while high frequencies stay free of intermodulation fizz): **`Servo Direct`** (ATR-102 transformerless mastering path), **`Steel Bus`** (vintage 50% silicon-steel mix-bus iron with `+0.78 dB @ 44 Hz` inductance punch), and **`Nickel Master`** (80% nickel/permalloy mastering iron with `+0.45 dB @ 15.5 kHz` secondary air sheen).
2. **Stereo-Linked Dual-Capacitor Tube B+ Rail Sag with `SAG HPF` (`20 - 250 Hz` Bass Thrust)**:
   - High-passes *only* the B+ rail RMS detector so 808 kicks and sub-bass punch through un-pumped while snare and midrange transients drive organic tube compression and recovery bloom, followed by an **oversampled asymmetric triode cathode stage**.
3. **Path-Independent RK4 Jiles-Atherton Magnetic Hysteresis & Dynamic HF Self-Erasure**:
   - 4th-order Runge-Kutta integration over field increment `dH` across four click-free morphing oxide formulations (`456 Grand`, `GP9 Modern`, `250 Vintage`, `Fe2O3 Cassette`), ultrasonic AC bias, dynamic short-wavelength HF self-erasure, `0% - 200%` Variable **Head Bump**, and post-tape ATR **`HF REPRO` (`-4.5 .. +4.5 dB`)** calibration shelf.
4. **Mid-Side (`M/S`) Mastering Matrix, Elliptical `MONO BASS` & `STEREO WIDTH`**:
   - Center-normalized `[L/R | M/S]` tape routing with calibrated **`SIDE DRV` (`-6 .. +6 dB`)** saturation bias, vinyl/mastering **Elliptical `MONO Hz` (`20 - 220 Hz`)** Side-only TPT high-pass (0.000 dB / 0-degree center bass transparency), **`WIDTH` (`0 - 200%`)**, and **`MON: [ST | MID | SIDE | MONO]`** auditioning with an **Offline-Bounce Safety Guard** that automatically forces full stereo during DAW renders.
5. **ITU-R BS.1770-4 K-Weighted `LUFS` Metering & `4x` Inter-Sample True-Peak (`dBTP`) Finalizer**:
   - Sample-rate-invariant (`44.1 - 192 kHz`) K-weighted **Short-Term (`3.0 s`) & Momentary (`400 ms`) LUFS** meter, **4x Polyphase Kaiser-Sinc True-Peak (`dBTP`)** meter, bipolar **Stereo Phase Correlation (`CORR`)** meter, and switchable True-Peak Ceiling (**`TP: OFF`**, **`TP: LIMIT`** `1.5 ms` lookahead brickwall with exact DAW PDC, or **`TP: SOFT`** `0`-latency inter-sample-aware oxide soft-clipper, **`CEILING: -3.0 .. 0.0 dBTP`**).
6. **Two-Deck Through-Zero Flanging (`[TZF]`) & Interactive Inertial `[TAPE STOP]`**:
   - Strictly causal 4-point Hermite transport modulation with `4.2 ms` dry-deck `[TZF]` alignment, `[MIX LOCK]`, `[DELTA]` phase-aligned difference audition, and hands-on clickable spinning reels for inertial mechanical braking.

---

## Recessed Deck-Plate Bays (`v1.2.0`)

### Left Deck Bay — `MIX BUS & IRON`
| Control | ID | Range | Default | Description |
| :--- | :--- | :--- | :--- | :--- |
| **Iron Topology** | `iron_mode` | `Servo Direct`, `Steel Bus`, `Nickel Master` | `Servo Direct` | Selects transformerless servo vs. silicon-steel or nickel-core transformer physics. |
| **Iron** | `iron_drive` | `0% - 100%` | `0%` | Low-frequency Faraday transformer core saturation & inductance contour depth. |
| **Sag HPF** | `sag_hpf` | `20 - 250 Hz` | `20 Hz` | Bass-thrust high-pass on the tube B+ rail sag detector. |
| **HF Repro** | `hf_repro` | `-4.5 - +4.5 dB` | `0.0 dB` | Post-tape `7.5 kHz` reproduction calibration shelf (reflected live in CRT Bode plot). |

### Right Deck Bay — `MASTERING & TRUE PEAK`
| Control | ID | Range | Default | Description |
| :--- | :--- | :--- | :--- | :--- |
| **Matrix** | `matrix_mode` | `L/R`, `M/S` | `L/R` | Standard Stereo L/R or Mid-Side tape processing (auto-suppresses M/S crosstalk). |
| **Monitor** | `monitor_mode` | `ST`, `MID`, `SIDE`, `MONO` | `ST` | Mastering speaker audition selector (auto-bypassed to `ST` on DAW offline bounce). |
| **True-Peak Mode** | `tp_mode` | `OFF`, `LIMIT`, `SOFT` | `OFF` | `1.5 ms` lookahead 4x `dBTP` brickwall limiter or `0`-latency 4x oxide soft-clipper. |
| **Side Drive** | `side_drive` | `-6.0 - +6.0 dB` | `0.0 dB` | Differential Side channel tape saturation bias in `M/S` mode. |
| **Width** | `stereo_width` | `0% - 200%` | `100%` | Post-tape stereo width control. |
| **Mono Bass** | `mono_bass` | `20 - 220 Hz` | `20 Hz` | Elliptical Side-only TPT high-pass folding sub-bass cleanly to mono (`20 Hz` = OFF). |
| **Ceiling** | `tp_ceiling` | `-3.00 - 0.00 dBTP` | `-1.00 dBTP` | Target inter-sample True-Peak ceiling for `TP: LIMIT` and `TP: SOFT`. |

---

## Building & Running the 9-Gate Verification Suite

```bash
cmake -S plugins/VacuumTapeSim -B build_vts -DCMAKE_BUILD_TYPE=Release
cmake --build build_vts --config Release --parallel
./build_vts/calibrate_vacuum_tape_sim
```

All **9 automated CI gates** verify:
1. **20 Factory Presets** at strict `0.00 dB` output trim within `±0.95 dB` of program reference.
2. **44.1 kHz vs. 96.0 kHz Invariance** (`<= 0.038 dB`, zero `NaN`/`Inf`) across all oxides and transformer topologies.
3. **Exact Integer PDC** across `1x/2x/4x/8x` oversampling and `TP: LIMIT` lookahead.
4. **Click-Free Live Topology, M/S Matrix, Oxide, EQ, OS & TP Switching**.
5. **Poisoned-Buffer Causal Hermite Sub-Sample Wrap Guard**.
6. **Inertial Capstan Tape-Stop Halt & Spin-Up Recovery**.
7. **M/S Center Identity (`0.0000 dB` delta) & Elliptical Mono-Bass Side Attenuation (`> 13 dB` @ 40 Hz)**.
8. **Mix-Bus `SAG HPF` Bass Thrust & Offline-Bounce Audition Safety Guard**.
9. **ITU-R BS.1770-4 `997 Hz` LUFS Calibration (`±0.05 LU` @ `44.1` & `96 kHz`) & `4x` Inter-Sample True-Peak Torture Clamp**.

---
*Created by Kijjaz Audio Systems (2026) — MIT License.*
