# Teppanyaki (v0.0.4)

**Physical Kirchhoff-Love & Von Kármán Nonlinear Multi-Alloy Plate Reverb** *(VST3, AU, Standalone — macOS Universal & Windows x64)*

> *"Teppan (`鉄板`) literally means **iron/steel plate**. Soft hits glide across a pristine linear Kirchhoff-Love sheet; hard hits stretch the metal in-plane and sizzle."*

![Teppanyaki v0.0.4 Hardware UI](docs/figures/teppanyaki_v004_ui.png)

---

## 📦 Direct 1-Click Downloads (No GitHub Login Required)

* 🍎 **[Download Teppanyaki-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/teppanyaki-v0.0.4/Teppanyaki-macOS-Universal.zip)** *(macOS Universal `arm64` + `x86_64` — VST3, AU, Standalone App)*
* 🪟 **[Download Teppanyaki-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/teppanyaki-v0.0.4/Teppanyaki-Windows-x64.zip)** *(Windows 64-bit VST3)*
* 📄 **[Mathematical Whitepaper (`Teppanyaki_Whitepaper.pdf`)](docs/Teppanyaki_Whitepaper.pdf)** *(Kirchhoff-Love PDE, Maxwell–Debye anelastic bass field, Von Neumann CFL stability, Berger/Von Kármán divergence & dispersion analysis)*

---

## 🔬 Core Physics & Architecture

Unlike static convolution IRs or generic room delay networks, **Teppanyaki** solves the 4th-order damped **Kirchhoff-Love + Berger/Von Kármán thin-plate partial differential equation (PDE)** in real time on a 2D spatial Finite-Difference Time-Domain (FDTD) mesh vectorized with **ARM NEON** and **x86 SSE2** SIMD instructions, coupled to a sample-rate-invariant **Dispersive Bending-Wave HF Air Hybrid** network:

$$u_{tt} = -\kappa^2 \nabla^4 u + \bigl(c^2 + c_{\text{Berger}}(\|\nabla u\|_2^2)\bigr)\nabla^2 u + \nabla \cdot \Bigl(c_{\text{VK}}(|\nabla u|^2)\,\nabla u\Bigr) - 2\sigma_0 u_t + 2\sigma_1 \nabla^2 u_t + F(x,y,t)$$

### Key Highlights
1. **True Bending-Wave Dispersion ($\omega \approx \kappa |\mathbf{k}|^2$):** High frequencies travel across thin sheet metal significantly faster than low frequencies, producing the unmistakable liquid "laser-whip" transient onset of a vintage 1957 German studio plate without artificial pre-echoes.
2. **Von Kármán / Berger "Teppan Sizzle" Nonlinearity:** Pushing **VK SIZZLE** engages energy-conserving in-plane geometric stretching (75% global Berger mean-field tension + 25% conservative local divergence). Quiet vocals remain pure and linear, while hard snare hits stretch the metal sheet dynamically—bending modal pitch upward (`+cents` shimmer) and cascading high-frequency (`> 4 kHz`) harmonic splash.
3. **4 Physical Sheet-Metal Alloys + Continuous Geometry:**
   - **Cold-Rolled Steel (140):** Classic `2.00 m × 1.00 m × 0.50 mm` broadcast plate (`E = 200 GPa`, `ρ = 7850 kg/m³`, ~13,100 modes).
   - **24k Gold Foil (240):** Compact `0.45 m × 0.38 m × 0.08 mm` rolled gold leaf (`E = 79 GPa`, `ρ = 19300 kg/m³`, ~16,400 modes) — dense, dark, creamy buildup without metallic ring.
   - **Aerospace Titanium (`Ti-6Al-4V`):** High stiffness-to-density sheet (`1.60 m × 0.90 m × 0.45 mm`) for ultra-fast modern glassy transient snap.
   - **Phosphor Bronze (`C510`):** Bell/cymbal copper-tin alloy (`1.35 m × 0.80 m × 0.42 mm`) with warm, smoky midrange harmonic bloom.
   - Continuous **Size (`50–150%`)**, **Thickness (`0.50–2.00x`)**, and live in-place **Spring Tension (`25–250%`)** morphing with warm-seeded dual-slot geometry crossfading.
4. **Resizable 1960s Broadcast 4-Card Hardware UI (`v0.0.4`, `80%–140%` Zoom), 3D Liquid-Metal Specular Wavefield & Calibrated `[MECH | CURVE]` Screen:**
   - Aspect-locked corner resizing and zoom presets (`80%–140%`), de-cluttered 4-zone top console bar with wide categorized preset browser, vector **`[LOCK]`** Mix Lock, and a **calibrated Peak-Hold stereo `IN / OUT` + `DUCK` Meter Bridge** with click-to-clear `CLIP` lamp.
   - Larger fluted Bakelite + spun-brass rotary dials with engraved brass default detents, `Shift`-drag `10x` fine precision, **click-to-type smoked-glass readouts**, live **`SIZZLE` strain** & **`DUCK` GR** modulation halo arcs, illuminated ballistic **Von Kármán Strain & Sizzle Meter** (`0–100%` + `+ct` pitch shimmer), and a **`[MECH | CURVE]`** dual-mode **EMT Worm-Gear Damper Carriage & Calibrated `20 Hz – 20 kHz` `RT60(f) + Tone EQ` Broadcast Analyzer**.
   - Live 60 FPS **3D Blinn-Phong liquid-metal specular & Von Kármán ember wavefield shading** over photorealistic macro alloy textures (`Cold-Rolled Steel 140`, `Crinkled 24k Gold Foil 240`, `Titanium`, `Phosphor Bronze`), full **`DRV L` + `DRV R`** draggability in Dual-Stereo mode, quadrature Lissajous thermal pickup satellites, and live dispersive bending-wave ray paths (`ms`).
5. **3-DoF Maxwell–Debye Reverb Time Engine, `[CRYO FREEZE]` & `[DAMPER BRAKE]`:**
   - Master **`DECAY` (`0.15 – 20.0 s`)**, bidirectional **`BASS x` (`0.35x – 2.00x`)** via a Lyapunov-passive $C^\infty$ `250 Hz` Maxwell–Debye anelastic PDE relaxation field (allowing bass to clear out *faster* than mids on vocals/snares or bloom *longer* on cathedrals), and **`HI DAMP` (`0 – 100%`)** dynamic porous shelf.
   - FPUT-safe **`[CRYO FREEZE]`** holds the live 2D standing wavefield in lossless symplectic sustain (drag L/R piezo pickups across the frozen sheet!), while **`[DAMPER BRAKE (CHOKE)]`** clamps porous felt onto the metal (`0.0 mm`, `> 102 dB` choke in `250 ms`).
6. **Abbey / EMT Tone Strip, `V54 Tube` / `162 FET` Preamps, BPM Pre-Delay, `BLOOM` & `DUCK`:**
   - `12 dB/oct` Zavalishin TPT Butterworth **`LOW CUT` (`20–800 Hz`)** & **`HI CUT` (`1.5–20 kHz`)**, hybrid **Physical Piezo Velocity/Curvature ($-\nabla^2 u_t$) + `950 Hz` Baxandall `TILT` (`-6..+6 dB`)**, and **Clean / 1957 EMT V54 Vacuum Tube + Haufe Iron / 1967 EMT 162 Class-A JFET** preamps (`0.02 dB` unity parity).
   - Continuous (`0–500 ms`) or **DAW BPM-Synced (`1/64 .. 1/4`) Pre-Delay**, **`BLOOM`** transient-softening attack swell, and dry-sidechain **`DUCK`** auto-ducker.
7. **Ultra-Light L1-Resident Multi-Tier FDTD + Auto `HQ 48K` Offline Bounce:**
   - Selectable **Eco (`12k L1`, `~1.6%` CPU)**, **Studio (`16k L1` Default, `~3.9%` CPU)**, **Ultra (`24k`)**, and **Supreme (`48k Full`)** tiers with **Smart Tail Auto-Sleep (`0.008%` idle CPU)**, verified `<= 0.017 dB` `44.1 / 96 kHz` sample-rate invariance, and **24 factory presets calibrated at `0.0 dB` unity master trim**.

---

## 🛠️ Building from Source

```bash
cmake -S plugins/Teppanyaki -B build/Teppanyaki -DCMAKE_BUILD_TYPE=Release
cmake --build build/Teppanyaki --config Release --parallel

# Run automated loudness calibration & 96 kHz sample-rate invariance suite
./build/Teppanyaki/calibrate_teppanyaki
```
