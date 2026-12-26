# Teppanyaki (v0.0.2)

**Physical Kirchhoff-Love & Von Kármán Nonlinear Multi-Alloy Plate Reverb** *(VST3, AU, Standalone — macOS Universal & Windows x64)*

> *"Teppan (`鉄板`) literally means **iron/steel plate**. Soft hits glide across a pristine linear Kirchhoff-Love sheet; hard hits stretch the metal in-plane and sizzle."*

![Teppanyaki v0.0.2 Hardware UI](docs/figures/teppanyaki_v002_ui.png)

---

## 📦 Direct 1-Click Downloads (No GitHub Login Required)

* 🍎 **[Download Teppanyaki-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/teppanyaki-v0.0.2/Teppanyaki-macOS-Universal.zip)** *(macOS Universal `arm64` + `x86_64` — VST3, AU, Standalone App)*
* 🪟 **[Download Teppanyaki-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/teppanyaki-v0.0.2/Teppanyaki-Windows-x64.zip)** *(Windows 64-bit VST3)*
* 📄 **[Mathematical Whitepaper (`Teppanyaki_Whitepaper.pdf`)](docs/Teppanyaki_Whitepaper.pdf)** *(Kirchhoff-Love PDE, Von Neumann CFL stability derivation, Berger/Von Kármán conservative divergence & dispersion analysis)*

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
   - Continuous **Size (`50–150%`)**, **Thickness (`0.50–2.00x`)**, and **Spring Tension (`25–250%`)** morphing with click-free dual-slot geometry crossfading.
4. **1960s Broadcast & Multi-Alloy Hardware UI (`v0.0.2`) + Interactive 2D Wavefield & True Stereo Dual-Driver Mode:**
   - Charred Japanese cedar wood cheeks, tarnished brass inlays, hammered EMT steel chassis, fluted Bakelite + spun-brass knobs, illuminated ballistic **Von Kármán Strain & Sizzle Meter** (`0–100%` + `+ct` pitch shimmer), and **EMT Worm-Gear Damper Carriage & Faceted Red-Amber Jewel Pilot Window**.
   - Live 60 FPS bicubic 3D-shaded 2D bending-wavefield visualization over photorealistic macro alloy textures (`Cold-Rolled Steel 140`, `Crinkled 24k Gold Foil 240`, `Titanium`, `Phosphor Bronze`) suspended on 4 corner tension springs.
   - Drag the **Moving-Coil Driver (`DRIVER`)** and **Left / Right Piezo Velocity Pickups (`L`, `R`)** with braided lead cables smoothly across the vibrating metal sheet in real time.
   - Switch between classic **Mono Driver** (single voice coil, stereo piezo decorrelation) and **Dual-Driver True Stereo** (two mirrored voice coils cross-modulating nonlinearly on the same sheet of metal!).
5. **Mechanical Porous Damper Pad & `[DAMPER BRAKE]` Choke:**
   - Independent **Low Decay (`T60`)** (`0.30–8.00 s`) and **High 8 kHz Decay** (`0.20–5.00 s`).
   - Tactile red **`[DAMPER BRAKE (CHOKE)]`** lever presses the porous felt pad flush onto the sheet (`0.0 mm`), choking a 6-second cathedral tail by `> 100 dB` in `~250 ms` for rhythmic gated/choked plate effects.
6. **Ultra-Light L1-Resident Multi-Tier FDTD + Auto `HQ 48K` Offline Bounce:**
   - Selectable **Eco (`12k L1`, `~1.35%` CPU — ~74 plugins/core)**, **Studio (`16k L1` Default, `~3.29%` CPU — ~30 plugins/core)**, **Ultra (`24k`, `~14.3%` CPU)**, and **Supreme (`48k Full` ~31,000-cell 21 kHz 2D PDE)** grid tiers, automatic `Supreme 48k` upgrade during DAW offline bounce, and **Smart Tail Auto-Sleep (`0.008%` idle CPU)**.
   - Coupled to an **8×8 Householder Dispersive Bending-Wave FDN** with **cross-band `v_plate^3` Von Kármán sizzle up-conversion**, **exact 2D geometric direct + 4-edge mirror early-whip taps**, and **continuous PDE $\gamma(\omega)$ seam matching**.
   - Verified `<= 0.021 dB` sample-rate invariance between `44.1 kHz` and `96.0 kHz` across all four tiers, and **18 factory presets calibrated at `0.0 dB` unity master trim**.

---

## 🛠️ Building from Source

```bash
cmake -S plugins/Teppanyaki -B build/Teppanyaki -DCMAKE_BUILD_TYPE=Release
cmake --build build/Teppanyaki --config Release --parallel

# Run automated loudness calibration & 96 kHz sample-rate invariance suite
./build/Teppanyaki/calibrate_teppanyaki
```
