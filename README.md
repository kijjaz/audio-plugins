# Kijjaz Audio Plugins Collection

A collection of professional, open-source audio DSP plugins and experimental synthesis environments built with modern **JUCE 8** and **Web Audio Modules (WAM)**.

---

## ⚡ Quick Download Hub (Pre-built Binaries)

All plugins are continuously built for **macOS (Universal arm64 + x86_64)**, **Windows (x64)**, and **Linux**. You can download the latest binaries directly from the latest successful CI runs below:

| Plugin | Type / Format | Status & Download Link | Supported OS |
| :--- | :--- | :--- | :--- |
| **Teppanyaki (v0.0.4)** | Physical Kirchhoff-Love & Von Kármán Nonlinear Multi-Alloy Plate Reverb (VST3, AU, Standalone) | [![Teppanyaki](https://github.com/kijjaz/audio-plugins/actions/workflows/teppanyaki.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/teppanyaki.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/teppanyaki-v0.0.4/Teppanyaki-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/teppanyaki-v0.0.4/Teppanyaki-Windows-x64.zip) • [Whitepaper PDF](plugins/Teppanyaki/docs/Teppanyaki_Whitepaper.pdf) | macOS, Windows |
| **Broca (v0.1.1)** | Cortical Latent & Physical Vocal Tract Speech Resynthesizer (VST3, AU, Standalone) | [![Broca](https://github.com/kijjaz/audio-plugins/actions/workflows/broca.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/broca.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/broca-v0.1.1/Broca-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/broca-v0.1.1/Broca-Windows-x64.zip) | macOS, Windows |
| **FluxHarp (v0.6.2)** | 16-Model Physical Reed, Dual-Pickup String, Resonator-Tube Mallet, Glass & Dual-Branch DX PM Synth + Interactive Anatomy, Analyzer & Acoustic Mic (VST3, AU, Standalone) | [![FluxHarp](https://github.com/kijjaz/audio-plugins/actions/workflows/fluxharp.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/fluxharp.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.6.2/FluxHarp-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.6.2/FluxHarp-Windows-x64.zip) • [Math PDF](plugins/FluxHarp/docs/FluxHarp_Mathematics.pdf) | macOS, Windows |
| **Silken Tofu (v0.0.5)** | Teletronix LA-2A & T4B Electro-Optical Leveling Amplifier + Mid-Side & Oversampled Tube/Iron Suite (VST3, AU, Standalone) | [![SilkenTofu](https://github.com/kijjaz/audio-plugins/actions/workflows/silkentofu.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/silkentofu.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/silkentofu-v0.0.5/SilkenTofu-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/silkentofu-v0.0.5/SilkenTofu-Windows-x64.zip) • [Whitepaper PDF](plugins/SilkenTofu/docs/SilkenTofu_Whitepaper.pdf) | macOS, Windows |
| **Fried Tofu (v1.2.0)** | 8-Diode Reactive WDF Clipper ($R_s + C_j + C_p$), Dynamic Env, Delta, M/S & 1x-8x PDC Oversampling (VST3, AU, Standalone) | [![FriedTofu](https://github.com/kijjaz/audio-plugins/actions/workflows/friedtofu.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/friedtofu.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-v1.2.0/FriedTofu-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-v1.2.0/FriedTofu-Windows-x64.zip) • [Linux](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-v1.2.0/FriedTofu-Linux-x64.zip) • [Whitepaper PDF](plugins/FriedTofu/FriedTofu_Math_and_DSP.pdf) | macOS, Windows, Linux |
| **Fried Tofu Multiband (v1.2.0)** | Linear & 0-Lat Min-Phase 3-Band Reactive WDF Clipper, Per-Band Tone/M-S/DynEnv, Band Link & Delta (VST3, AU, Standalone) | [![FriedTofuMultiband](https://github.com/kijjaz/audio-plugins/actions/workflows/friedtofu_multiband.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/friedtofu_multiband.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-multiband-v1.2.0/FriedTofuMultiband-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-multiband-v1.2.0/FriedTofuMultiband-Windows-x64.zip) • [Linux](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-multiband-v1.2.0/FriedTofuMultiband-Linux-x64.zip) • [Whitepaper PDF](plugins/FriedTofuMultiband/docs/FriedTofuMultiband_Whitepaper.pdf) | macOS, Windows, Linux |
| **AetherBeam Reverb** | 3D Ray-Tracing Acoustic Reverb (VST3, AU) | [![AetherBeam](https://github.com/kijjaz/audio-plugins/actions/workflows/aetherbeam.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/aetherbeam.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/aetherbeam-v1.0.0/AetherBeam-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/aetherbeam-v1.0.0/AetherBeam-Windows-x64.zip) • [Linux](https://github.com/kijjaz/audio-plugins/releases/download/aetherbeam-v1.0.0/AetherBeam-Linux-x64.zip) | macOS, Windows, Linux |
| **Vacuum Tape Sim (v1.2.0)** | RK4 Jiles-Atherton Tape, Faraday Iron, M/S Mastering Matrix, BS.1770-4 LUFS & 4x True-Peak Limiter Console (VST3, AU, Standalone) | [![VacuumTapeSim](https://github.com/kijjaz/audio-plugins/actions/workflows/vacuum_tape_sim.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/vacuum_tape_sim.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/vacuumtapesim-v1.2.0/VacuumTapeSim-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/vacuumtapesim-v1.2.0/VacuumTapeSim-Windows-x64.zip) • [Whitepaper PDF](plugins/VacuumTapeSim/docs/VacuumTapeSim_Whitepaper.pdf) | macOS, Windows |
| **IronStack** | 8-Amp Preamp & Cabinet Simulator (VST3, AU) | [![IronStack](https://github.com/kijjaz/audio-plugins/actions/workflows/ironstack.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/ironstack.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/ironstack-v1.0.0/IronStack-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/ironstack-v1.0.0/IronStack-Windows-x64.zip) | macOS, Windows |
| **Sympathetic Strings** | Dual-Polarization Waveguide & Resonator (VST3, AU) | [![SympatheticStrings](https://github.com/kijjaz/audio-plugins/actions/workflows/sympatheticstrings.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/sympatheticstrings.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/sympatheticstrings-v0.0.2/SympatheticStrings-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/sympatheticstrings-v0.0.2/SympatheticStrings-Windows-x64.zip) | macOS, Windows |
| **FlyBy** | 3D Binaural Spatial Panner (VST3, AU) | [![FlyBy](https://github.com/kijjaz/audio-plugins/actions/workflows/flyby.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/flyby.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/flyby-v1.0.0/FlyBy-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/flyby-v1.0.0/FlyBy-Windows-x64.zip) | macOS, Windows |
| **Speka** | 1980s PC Speaker & PIT 8253 1-Bit Transducer Emulator (VST3, AU, Standalone) | [![Speka](https://github.com/kijjaz/audio-plugins/actions/workflows/speka.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/speka.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/speka-v0.1.0/Speka-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/speka-v0.1.0/Speka-Windows-x64.zip) | macOS, Windows |
| **Kindnes (v0.0.4)** | 8-Bit 2A03 APU, FDS 2C33, VRC6 Synth & Advanced Drum Designer (VST3, AU, Standalone) | [![Kindnes](https://github.com/kijjaz/audio-plugins/actions/workflows/kindnes.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/kindnes.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/kindnes-v0.0.4/Kindnes-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/kindnes-v0.0.4/Kindnes-Windows-x64.zip) • [SFZ Pack](https://github.com/kijjaz/audio-plugins/releases/download/kindnes-v0.0.4/Kindnes-SFZ-Pack-96k-24bit.zip) | macOS, Windows |
| **NLIR** | Non-Linear Impulse Response: WaveNet + S4 + Multi-Basis Convolver (VST3, AU, Standalone) | [![NLIR](https://github.com/kijjaz/audio-plugins/actions/workflows/nlir.yml/badge.svg)](https://github.com/kijjaz/audio-plugins/actions/workflows/nlir.yml) <br>📦 **[Direct Releases](https://github.com/kijjaz/audio-plugins/releases)**: [macOS](https://github.com/kijjaz/audio-plugins/releases/download/nlir-v1.0.0/NLIR-macOS-Universal.zip) • [Windows](https://github.com/kijjaz/audio-plugins/releases/download/nlir-v1.0.0/NLIR-Windows-x64.zip) | macOS, Windows |
| **FlyByWeb** | Web Audio / AudioWorklet 3D Panner (JavaScript Library) | [Web Demo & Source](plugins/FlyByWeb/README.md) | Browser / Web Audio |

> **💡 How to download pre-built plugins:**
> * **Direct 1-Click Downloads (Fastest, No Login Required):** Click the direct **[macOS]**, **[Windows]**, or **[Linux]** links in the table above or under each plugin's details below to download `.zip` release archives directly without needing a GitHub account.
> * **Release Archive & Changelogs:** Visit **[GitHub Releases](https://github.com/kijjaz/audio-plugins/releases)** for all version packages and notes.

---

## 🚀 Available Plugins & Details

### 00. [Teppanyaki (v0.0.4)](plugins/Teppanyaki/README.md)
* **Type**: Physical Kirchhoff-Love & Von Kármán Nonlinear Multi-Alloy Plate Reverb (VST3, AU, Standalone).
* **Key Features**: **Resizable 1960s Broadcast 4-Card Hardware UI (`v0.0.4`, `80%–140%` aspect-locked zoom)** with **3D Blinn-Phong Liquid-Metal Specular Wavefield Shading**, draggable **`DRV L` / `DRV R` + `L` / `R` Piezo Pickups** with live dispersive bending-wave ray paths (`ms`), **click-to-type smoked-glass readouts**, brass default detents, live **`SIZZLE` / `DUCK` modulation halo arcs**, **calibrated Peak-Hold `IN / OUT / DUCK` Meter Bridge**, and **100% click-free per-sample knob/switch transitions**; **3-DoF Physical Reverb Time Engine** with Master **`DECAY` (`0.15–20 s`)**, bidirectional **`BASS x` (`0.35–2.0x`)** via a Lyapunov-passive `250 Hz` Maxwell–Debye anelastic PDE field, **`HI DAMP` (`0–100%`)**, FPUT-safe **`[CRYO FREEZE]`**, and **`[DAMPER BRAKE]`** (`>102 dB` choke in `250 ms`); **Abbey / EMT Tone Strip & Crossfading Vintage Preamp Electronics (`CLEAN` | `1957 V54 Tube + Haufe Iron` | `1967 162 FET`)** with `12 dB/oct` Zavalishin TPT Low/High Cuts and hybrid **Piezo Velocity/Curvature ($-\nabla^2 u_t$) + `950 Hz` Baxandall `TILT`**; **Dual-Tap Zero-Doppler BPM Pre-Delay (`1/64..1/4`, up to `500 ms`)**, **`BLOOM`** swell, dry-sidechain **`DUCK`**, **`[MIX LOCK]`**, **`[MECH | CURVE]` Calibrated Dual-Trace `RT60(f) + Tone EQ` Broadcast Analyzer**, L1-resident `Eco 12k` (`~1.6%` CPU) / `Studio 16k` (`~4.0%` CPU) / `0.008%` Smart Auto-Sleep, `<= 0.017 dB` 44.1/96 kHz invariance, and **24 factory presets at `0.0 dB` unity trim**.
* 📄 **[Mathematical Whitepaper (`Teppanyaki_Whitepaper.pdf`)](plugins/Teppanyaki/docs/Teppanyaki_Whitepaper.pdf)** *(LaTeX derivation & benchmark report by Kijjaz and Gemini)*
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download Teppanyaki-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/teppanyaki-v0.0.4/Teppanyaki-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download Teppanyaki-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/teppanyaki-v0.0.4/Teppanyaki-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/teppanyaki.yml)**

---

### 0. [Silken Tofu (v0.0.5)](plugins/SilkenTofu/README.md)
* **Type**: Teletronix LA-2A & T4B Electro-Optical Leveling Amplifier + Mid-Side & Oversampled Tube/Iron Suite (VST3, AU, Standalone).
* **Key Features**: White-box Destriau AC electroluminescent panel + Two-Trap CdS/CdSe/Silicon semiconductor carrier physics (40–60 ms fast release + multi-second history-dependent deep-trap tail), T4B Pre-Warmth (`Bias Glow`), Negative Trap Memory (`Optical Bloom`), Feedback/Feed-Forward topology morph, Pin-6 parallel photoconductance `0–100%` Stereo/M-S Optical Link, **Mid-Side (`M/S`) processing with independent `MID` and `SIDE` parameter banks**, `Solo Mid / Side` auditioning, `Copy M>S`, **Dual-Needle (`Mid/L` + `Side/R`) Illuminated VU Meter (`[GR | OUT | IN]`)**, **Real-Time Scrolling `GR` + Deep-Trap ($N_2$) CRT History Scope**, **`A / B` State Comparison (`[A | B | A>B]`) & Zero-Latency-Jump Soft Bypass (`BYP`)**, selectable `1x / 2x / 4x / 8x` **Minimum-Phase Polyphase IIR & Linear-Phase Equiripple FIR** oversampling + **`HQ 8x` Auto Offline Bounce**, `UTC HA-100X` + `12AX7A` (`Fat Ck` & `C2` grid-conduction shift) + `12BH7A` White Cathode Follower (`600Ω` load & `275V B+` rail sag with closed-loop sidechain coupling) + `UTC A-24` output stage, `R37` HF emphasis, `SC Listen`, True External Key Optical Ducking, and 9 factory presets calibrated at `0.0 dB` unity trim.
* 📄 **[Mathematical Whitepaper (`SilkenTofu_Whitepaper.pdf`)](plugins/SilkenTofu/docs/SilkenTofu_Whitepaper.pdf)** *(12-page LaTeX derivation & benchmark report by Kijjaz and Gemini)*
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download SilkenTofu-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/silkentofu-v0.0.5/SilkenTofu-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download SilkenTofu-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/silkentofu-v0.0.5/SilkenTofu-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/silkentofu.yml)**

---

### 1. [Fried Tofu (v1.2.0)](plugins/FriedTofu/README.md)
* **Type**: 8-Diode Reactive One-Port Wave Digital Filter (WDF) Clipper & Dynamic Saturation (VST3, AU, Standalone).
* **Key Features**: Full SPICE ohmic series resistance ($R_s$) & reactive junction/snubber capacitance ($C_j + C_p$) WDF parallel adaptor across **8 semiconductor models** (`Si 1N4148`, `Ge 1N34A`, `Schottky BAT41`, `Red LED`, `Blue LED Hi-Fi`, `Zener 3.3V Rail`, `Triode Grid Soft`, `MOSFET Velvet`), **Envelope-Reactive Dynamic Drive (`DYN ENV`, `-100%..+100%`)**, **`DELTA` (`Wet - Dry`) Audition**, PDC-aligned `WET/DRY` parallel mix (`0.0002 dB` phase coherence @ 10 kHz), `Pre-Tight HP`, `Stereo / Mid Only / Side Only` routing, `1x / 2x / 4x / 8x` oversampling + `HQ 8x` offline bounce, resizable `80%–140%` UI with dual-trace scope + live reactive trajectory, `A/B` compare, **20 factory presets at `0.0 dB` unity trim**, and **`<= 0.0015 dB` 44.1/96 kHz invariance**.
* 📄 **[Mathematical Whitepaper (`FriedTofu_Math_and_DSP.pdf`)](plugins/FriedTofu/FriedTofu_Math_and_DSP.pdf)**
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download FriedTofu-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-v1.2.0/FriedTofu-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download FriedTofu-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-v1.2.0/FriedTofu-Windows-x64.zip)** *(Windows 64-bit VST3)*
  - 🐧 **[Download FriedTofu-Linux-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-v1.2.0/FriedTofu-Linux-x64.zip)** *(Linux 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/friedtofu.yml)**

---

### 2. [Fried Tofu Multiband (v1.2.0)](plugins/FriedTofuMultiband/README.md)
* **Type**: Dual-Mode (Linear-Phase FIR & 0-Latency Minimum-Phase `LR4`) 3-Band Reactive WDF Diode Clipper (VST3, AU, Standalone).
* **Key Features**: Switchable SR-scaled complementary **Linear-Phase FIR** (`255/277/553` taps @ `44.1/48/96 kHz`, **`-150.51 dB`** null) and **0-Latency Minimum-Phase `LR4`** crossover with all-pass-matched dry reference (**`-144.49 dB`** bypassed Delta null @ 4x OS); per-band **8-Diode Reactive WDF** ($R_s + C_j + C_p$, `1x/2x/4x/8x` + `HQ 8x` offline bounce), per-band **`TONE LP` (`700–20000 Hz`)**, per-band **`M/S Routing` (`Stereo / Mid Only / Side Only`)**, per-band **`DYN ENV` (`-100%..+100%`)**, per-band **Stereo Width (`0–200%`)**, **`LINK BANDS`** relative macro control, **`DELTA` (`Wet - Dry`) Audition**, dual-trace `WET/DRY` oscilloscope + live per-band reactive WDF hysteresis loop, **20 factory presets at `0.0 dB` master trim**, and **`<= 0.028 dB` 44.1/96 kHz invariance**.
* 📄 **[Mathematical Whitepaper (`FriedTofuMultiband_Whitepaper.pdf`)](plugins/FriedTofuMultiband/docs/FriedTofuMultiband_Whitepaper.pdf)**
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download FriedTofuMultiband-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-multiband-v1.2.0/FriedTofuMultiband-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download FriedTofuMultiband-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-multiband-v1.2.0/FriedTofuMultiband-Windows-x64.zip)** *(Windows 64-bit VST3)*
  - 🐧 **[Download FriedTofuMultiband-Linux-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/friedtofu-multiband-v1.2.0/FriedTofuMultiband-Linux-x64.zip)** *(Linux 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/friedtofu_multiband.yml)**

---

### 3. [AetherBeam Reverb](plugins/AetherBeam/README.md)
* **Type**: Real-Time 3D Ray-Tracing Acoustic Reverb & Nonlinear Waveguide.
* **Key Features**: Orders 0–4 physical specular ray tracing (up to 96 paths) with 3D wireframe perspective mesh, spatial microphone polar patterns (Binaural, ORTF, Blumlein, Omni), dynamic audience occupancy absorption simulator, finite-amplitude wave steepening (Fubini-Bessel series at $fff \approx 122\text{ dB SPL}$), and 3-Band Material Damping EQ.
* **Spaces**: Musikverein Vienna, Sydney Opera House, Hagia Sophia, Šibenik Cathedral, Sponza Palace, Capitol Studios Chamber 4, Rome Pantheon, and more.
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download AetherBeam-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/aetherbeam-v1.0.0/AetherBeam-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU)*
  - 🪟 **[Download AetherBeam-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/aetherbeam-v1.0.0/AetherBeam-Windows-x64.zip)** *(Windows 64-bit VST3)*
  - 🐧 **[Download AetherBeam-Linux-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/aetherbeam-v1.0.0/AetherBeam-Linux-x64.zip)** *(Linux 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/aetherbeam.yml)**

---

### 4. [Vacuum Tape Sim (v1.2.0)](plugins/VacuumTapeSim/README.md)
* **Type**: Stateful RK4 Jiles-Atherton Magnetic Tape, Faraday Transformer Iron, Mid-Side Mastering Matrix, ITU-R BS.1770-4 LUFS & 4x True-Peak Mastering Console (VST3, AU, Standalone).
* **Key Features**: Path-independent **RK4 Jiles-Atherton** ferromagnetic hysteresis + **oversampled triode cathode stage** across 4 morphing oxide formulations (`456 Grand`, `GP9 Modern`, `250 Vintage`, `Fe2O3 Cassette`); **3 Transformer/Servo Topologies (`Servo Direct` | `Steel Bus` | `Nickel Master`)** with Faraday low-frequency core saturation (`IRON`), **`SAG HPF` (`20–250 Hz` Bass Thrust)**, dynamic HF self-erasure, **`0%–200%` Variable Head Bump**, and post-tape **`HF REPRO` (`-4.5..+4.5 dB`)** shelf; **Mid-Side (`M/S`) Mastering Matrix** with **`SIDE DRV`**, **Elliptical `MONO BASS` (`20–220 Hz`)**, **`WIDTH` (`0–200%`)**, and **`[ST | MID | SIDE | MONO]`** monitor with **Offline-Bounce Safety Guard**; **ITU-R BS.1770-4 Short-Term & Momentary `LUFS` Meter**, **`4x` Polyphase True-Peak (`dBTP`) Meter & Finalizer (`OFF | TP LIMIT | TP SOFT`, `-3.0..0.0 dBTP` Ceiling)**, bipolar **Phase Correlation (`CORR`)** meter, **Two-Deck `[TZF]`**, interactive **`[TAPE STOP]`** on clickable reels, **`[MIX LOCK]`**, **`[DELTA]`**, **20 factory presets at `0.0 dB` unity trim**, and **`<= 0.038 dB` 44.1/96 kHz invariance** (`macOS 11.0+` Universal & Windows x64).
* 📄 **[Mathematical Whitepaper (`VacuumTapeSim_Whitepaper.pdf`)](plugins/VacuumTapeSim/docs/VacuumTapeSim_Whitepaper.pdf)**
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download VacuumTapeSim-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/vacuumtapesim-v1.2.0/VacuumTapeSim-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel, macOS 11.0+ — VST3, AU, Standalone App)*
  - 🪟 **[Download VacuumTapeSim-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/vacuumtapesim-v1.2.0/VacuumTapeSim-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/vacuum_tape_sim.yml)**

---

### 5. [IronStack](plugins/IronStack/)
* **Type**: Component-Level Analog Amplifier & Multi-Cabinet Suite.
* **Key Features**: Exact continuous nodal matrix solvers & Bilinear Transform (DAFx-06 Yeh & Smith 3rd-order FMV and 4th-order James/Baxandall networks), kinetic 12AX7 vacuum tube preamp with dynamic DC cathode bias sag, 8 iconic amplifier circuits (Bassman 5F6-A, AA864, Ampeg B-15N, Twin Reverb AB763, JCM800, AC30 Top Boost, Mesa Dual Rectifier, Soldano SLO-100), and 8 Tone3000 acoustically-calibrated cabinet impulse responses.
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download IronStack-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/ironstack-v1.0.0/IronStack-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU)*
  - 🪟 **[Download IronStack-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/ironstack-v1.0.0/IronStack-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/ironstack.yml)**

---

### 6. [Sympathetic Strings (v0.0.2)](plugins/SympatheticStrings/)
* **Type**: Dual-Polarization Waveguide & Parabolic Jawari Resonator (VST3 / AU / Standalone).
* **Key Features**: Dynamic energy-normalized boundary wrapping (Equal-Energy Twang Calibration across all velocities), Jiva (cotton thread) boundary scattering, amplitude-dependent elliptical cross-polarization precession, 6-mode physical wooden body resonator, per-string `[M]` Mute / `[S]` Solo buttons, resonant string loop filter, and flexible drone voicing with custom semitone/cent micro-tuning.
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download SympatheticStrings-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/sympatheticstrings-v0.0.2/SympatheticStrings-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU)*
  - 🪟 **[Download SympatheticStrings-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/sympatheticstrings-v0.0.2/SympatheticStrings-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/sympatheticstrings.yml)**

---

### 7. [FlyBy (VST3 / AU)](plugins/FlyBy/README.md)
* **Type**: 3D Binaural Spatial Panner & Dynamic Elevation Engine.
* **Key Features**: Spherical Rayleigh-Woodworth ITD, dual pinna notches ($N_1, N_2$) with overhead zenith presence and torso reflection, transient preservation attack detection to eliminate pinna comb-filtering smear, floor grounding reflections, dynamic speed-adaptive Doppler frequency shifts, and autonomous 3D flight trajectories (Swoop, Helical, Zenith, Flutter).
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download FlyBy-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/flyby-v1.0.0/FlyBy-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU)*
  - 🪟 **[Download FlyBy-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/flyby-v1.0.0/FlyBy-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/flyby.yml)**

---

### 8. [Speka](plugins/Speka/README.md)
* **Type**: Physical Transducer & 1-Bit Digital Audio Modulation Simulator (IBM PC 5150).
* **Key Features**: Authentic RealSound PWM, Sigma-Delta PDM, Delta Modulation, and Direct 1-Bit modes; full physical voice-coil current integration, 2.25″ Alnico paper cone & 12mm ceramic piezo models, cabinet acoustics with panel rattle, vintage beige desktop chassis with amber CRT oscilloscope, and 8 factory calibrated presets at 0.0 dB trim.
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download Speka-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/speka-v0.1.0/Speka-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download Speka-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/speka-v0.1.0/Speka-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/speka.yml)**

---

### 9. [FlyByWeb (Open-Source Web Audio Library)](plugins/FlyByWeb/README.md)
* **Type**: Zero-Dependency Web Audio 3D Spatial Audio Library & AudioWorklet Engine.
* **Key Features**: Drop-in high-performance AudioWorklet DSP with zero build dependencies, Three.js / WebXR camera tracking integration, full feature parity with FlyBy VST3, opt-in ceiling and floor boundary reflections, and interactive browser-based 3D radar demo.

---

### 10. [Kindnes (v0.0.4)](plugins/Kindnes/README.md)
* **Type**: High-Fidelity 8-Bit 2A03 APU, FDS 2C33 & VRC6 Synthesizer Suite & Advanced Drum Designer (VST3, AU, Standalone).
* **Key Features**: Cycle-accurate 2A03 APU emulation with PolyBLEP anti-aliased square waves (4 duty cycles with true 180° inverted Duty 3 phase + continuous PWM), 32-step 4-bit PolyBLEP staircase triangle with authentic DC-offset pop attack, `nsfplay`-style sub-cycle time-averaged 15-bit Galois LFSR noise (Mode 0 white & Mode 1 metallic 93-step), **Dn-FamiTracker / Mesen FDS 2C33** 64-step wavetable oscillator with 64-step 3-bit hardware FM unit (`{0, +1, +2, +4, Reset, -4, -2, -1}`), 7-bit signed `_counter` fixed-point pitch multiplier, Auto-FM harmonic tracking & 2.4 kHz post-DAC RC filter, **VRC6** 14-step 8-bit wrapping sawtooth with high-volume double-saw wrap overdrive & `1/16` thin pulse, tracker-style chiptune embellishments (pitch scoop, delayed vibrato bloom, duty cycle attack morph, pseudo-echo), **32-Voice 4-Bank Hybrid Drum Machine** (32 built-in drum/percussion/SFX voices across 4 banks with Open Hi-Hat choking, 1-click `AUTO BEAT` audition, and split-keyboard mode), **Advanced Drum Sound Designer** with "Easy (Macro)" vs "Flexible (Deep)" dual-mode workflow and 17 instant algorithmic presets, multi-curve pitch modulation (Exponential, Dual-Stage Dive, Linear Sweep, Scoop Rise, FM Chirp), dedicated transient clicks, extended noise decay up to 4.0s (boss defeat explosion engine), Tuned Chromatic Synth mode across full keyboard, live real-time audition pad, velocity-to-slew grit modulation, real-time through-audio crusher, authentic non-linear MOS resistor-ladder DAC mixing with TND ducking, analog motherboard filter stage (90 Hz / 440 Hz HPF + 14 kHz LPF), 8-voice polyphonic APU mode, stereo unison detune, and 60Hz/50Hz frame-sequencer macro arpeggiator with fixed-note (`@note`) transient support. All 32 factory presets calibrated strictly to 0.0 dB master trim.
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download Kindnes-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/kindnes-v0.0.4/Kindnes-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download Kindnes-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/kindnes-v0.0.4/Kindnes-Windows-x64.zip)** *(Windows 64-bit VST3)*
  - 🎛️ **[Download Kindnes-SFZ-Pack-96k-24bit.zip](https://github.com/kijjaz/audio-plugins/releases/download/kindnes-v0.0.4/Kindnes-SFZ-Pack-96k-24bit.zip)** *(Complete 96kHz 24-bit SFZ Sample Pack: 11 basic waveforms, 61 chromatic drum/SFX voices, and 36 vintage arcade speech voices)*
  - 📦 **[All GitHub Releases](https://github.com/kijjaz/audio-plugins/releases)**

---

### 11. [NLIR — Non-Linear Impulse Response](plugins/NLIR/README.md)
* **Type**: Hybrid Neural WaveNet + S4 State-Space + Multi-Basis Volterra Convolver (VST3, AU, Standalone).
* **Key Features**: Bridges the gap between NAM (short-memory non-linearity) and static IRs (linear long tails). Features a 4-layer Gated Dilated WaveNet + Diagonal S4D State-Space continuous-time core (`NeuralCore.h`), 4-Basis Volterra/Hammerstein harmonic decomposition (`H1 LIN`, `H3 ODD`, `H2 EVEN`, `S4 SAG`), 4-stage dispersive allpass chirp cascade for spring/plate dispersion, 8-line non-linear Hadamard FDN with tape wow/flutter, portable `.nlir` JSON profile loader/exporter, Python hardware capture & training scripts, and 8 factory `.nlir` profiles calibrated at `0.0 dB` unity master trim.
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download NLIR-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/nlir-v1.0.0/NLIR-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download NLIR-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/nlir-v1.0.0/NLIR-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/nlir.yml)**

---

### 12. [FluxHarp (v0.6.2)](plugins/FluxHarp/README.md)
* **Type**: 16-Model Physical Moving-Reed, Dual-Pickup String, Resonator-Tube Mallet, Rubbed Glass & Dual-Branch DX Phase-Modulation Synthesizer with Interactive Anatomy Diagrams, Live Harmonic Analyzer & Acoustic Microphone (VST3, AU, Standalone).
* **Key Features**: **Vintage Walnut, Tarnished-Brass & Rusted-Iron Workshop UI** with fluted Bakelite + spun-copper knobs, 12-o'clock bipolar EQ/Tilt arcs, **2-Line Signal Manual Inspector**, **Model-Accurate Interactive Physical Anatomy Diagrams**, **Context-Aware Dynamic Knob Labels (`MOTOR FANS`, `D6 PHASE C/D`, `TANGENT`, `MALLET PUFF`, `YARN CHK`)**, **`A4` 12-TET Reference Tuning (`415.0–466.0 Hz`)**, **Transparent Floating-Point DAW Output (`CLIP: OFF / SOFT`, `< 0 dBFS` verified across 10-note `ff` cluster chords on all 52 presets)**, **8 Preset Category Filter Tabs**, **On-Screen `[PEDAL: UP / HOLD]`**, **Smart Inactive-Layer Dimming**, and **`[? GUIDE]` Signal-Flow & Recipe Overlay**; **Dedicated Sustain Pedal Noise Knob (`PEDAL`, `0..100%`)**, **16-Harmonic Dispersive String & Hohner D6 Dual-Pickup Comb Core**, **Pitch-Tracked `f0` Quarter-Wave Resonator Tubes + `5.6 Hz` Butterfly Motor Fans**, **Wurlitzer Inverse-Slot Comb Bark**, **Zero-Impact Singing Glass Harmonica**, **Dual-Branch DX7 (`1:1 Body + C:M Tine`) Phase-Modulation Layer**, **Moving-Reed Soft-Hammer Energy Absorption**, **Seeded 88-Reed Randomness (`#0001–#9999` + `RND`)**, **External `MONO / STEREO` Acoustic Piano Mic**, and **52 re-voiced category-sorted factory presets** calibrated strictly at `0.0 dB` unity trim.
* 📄 **[Mathematical Reference (`FluxHarp_Mathematics.pdf`)](plugins/FluxHarp/docs/FluxHarp_Mathematics.pdf)** *(11-page LaTeX/PDF derivation of every DSP component)*
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download FluxHarp-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.6.2/FluxHarp-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download FluxHarp-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.6.2/FluxHarp-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/fluxharp.yml)**

---

### 13. [Broca (v0.1.1)](plugins/Broca/README.md)
* **Type**: Cortical Latent & Physical Vocal Tract Speech Resynthesizer & Cross-Synthesis Processor (VST3, AU, Standalone).
* **Key Features**: Zero-latency pure C++ **Auditory-to-Broca Cortical Encoder** (6-band ERB cochlear TPT filterbank, transient onset flux & clock-synced `22.05 kHz` YIN sub-cent pitch tracker projecting into an **8D Articulatory Latent Space** `Z0..Z7` with `2.5–9.4 Hz` cortical theta syllable rhythm), **`Pitch & MIDI` Engine** (`Auto YIN / MIDI`, `MIDI Gate (Poly)`, `Fixed`, **8-voice polyphonic MIDI chords** + Pitch Bend, `±24` **Semitones**, and `±100` **Cents**), continuous **Source Morph** blending between **Adaptive 3-Band Spectral-Flattened Input Carrier** and **Liljencrants–Fant / Rosenberg Glottal Flow**, clock-synced **10-Section Kelly–Lochbaum Vocal Tract Waveguide** with 3-port velopharyngeal nasal cavity + Klatt 5-formant resonator bank, **`ECO` (`miniBroca`) lightweight mode**, **Live Mid-Sagittal Vocal Tract X-Ray** + **Interactive 2D Cortical IPA Latent Pad**, portable **`.broca`** custom voice profile loader/exporter + Python fitting kit, and 10 factory presets calibrated at `0.0 dB` unity trim.
* 📦 **[Direct 1-Click Downloads (GitHub Releases — No Login Required)](https://github.com/kijjaz/audio-plugins/releases)**:
  - 🍎 **[Download Broca-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/broca-v0.1.1/Broca-macOS-Universal.zip)** *(Universal: Apple Silicon arm64 & Intel — VST3, AU, Standalone App)*
  - 🪟 **[Download Broca-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/broca-v0.1.1/Broca-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/broca.yml)**

---

## 💻 Supported Formats & Platforms

| Platform | Formats | Architectures | Installation & Security Notes |
| :--- | :--- | :--- | :--- |
| **Windows** | VST3, Standalone (.exe) | 64-bit (`x64`) | Copy to `C:\Program Files\Common Files\VST3\`. Works out-of-the-box. |
| **macOS** | VST3, AU (Component), Standalone | Universal 2 (`arm64` + `x86_64`) | Native Apple Silicon + Intel. See [macOS Gatekeeper Guide](#-macos-installation--gatekeeper-quarantine-bypass) below. |
| **Linux** | VST3, Standalone | 64-bit (`x86_64`) | Copy to `~/.vst3/`. Works out-of-the-box. |

---

## 🍏 macOS Installation & Gatekeeper / Quarantine Bypass

Because these open-source plugins are compiled and signed automatically via GitHub Actions CI without a commercial Apple Developer ID ($99/yr), macOS Gatekeeper will place newly downloaded binaries into quarantine upon download.

### How to load on any Mac (Intel or Apple Silicon):

#### Method 1: Terminal (Fastest for Audio Producers)
After copying `AetherBeam Reverb.vst3` to `~/Library/Audio/Plug-Ins/VST3/` (or AU to `~/Library/Audio/Plug-Ins/Components/`), open **Terminal** and remove the quarantine attribute:
```bash
xattr -cr ~/Library/Audio/Plug-Ins/VST3/"AetherBeam Reverb.vst3"
xattr -cr ~/Library/Audio/Plug-Ins/Components/"AetherBeam Reverb.component"
```
*(Or for all downloaded plugins in your folder: `xattr -cr ~/Library/Audio/Plug-Ins/VST3/*.vst3`)*

#### Method 2: System Settings GUI
1. Open your DAW (Ableton Live, Logic Pro, Reaper, FL Studio, Bitwig).
2. When macOS displays: *"AetherBeam Reverb cannot be opened because Apple cannot check it for malicious software"*, click **Cancel**.
3. Open **System Settings  → Privacy & Security**, scroll down to the **Security** section.
4. You will see: *"AetherBeam Reverb was blocked from use because it is not from an identified developer"*. Click **Open Anyway**.
5. Restart your DAW or rescan plugins. Click **Open** on the final confirmation.

---

## 🛠️ Automated CI/CD Builds

All plugins in this repository are compiled continuously using **GitHub Actions**:
* Every commit triggers automated release builds on official macOS, Windows, and Linux virtual machines.
* To download the latest compiled binaries for any plugin, click on the respective workflow under the **[Actions Tab](https://github.com/kijjaz/audio-plugins/actions)** and download the artifact zip file.

---

## 📜 License

Created and maintained by **Kijjaz**. Distributed under the MIT License.
