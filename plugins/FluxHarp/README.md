# FluxHarp (v0.6.2)

**16-Model Physical Moving-Reed, Dual-Pickup String, Resonator-Tube Mallet, Glass & Dual-Branch Phase-Modulation Synthesizer with Interactive Anatomy, Harmonic Analyzer & Signal Guide (VST3, AU, Standalone)**

---

## 📦 Direct 1-Click Downloads (GitHub Releases — No Login Required)

* 🍎 **[Download FluxHarp-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.6.2/FluxHarp-macOS-Universal.zip)** *(Universal Binary: Apple Silicon `arm64` & Intel `x86_64` — VST3, AU, Standalone App)*
* 🪟 **[Download FluxHarp-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.6.2/FluxHarp-Windows-x64.zip)** *(Windows 64-bit VST3)*
* 📄 **[Mathematical Reference (`FluxHarp_Mathematics.pdf`)](docs/FluxHarp_Mathematics.pdf)** *(LaTeX/PDF derivation of every DSP component)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/fluxharp.yml)**

---

## 🌟 What's New in v0.6.2

* **"Workshop Walnut, Patina Iron & Oxidized Copper" Vintage Hardware UI:** Oiled dark-walnut side cheeks, tarnished-brass seams, weathered rusted-iron faceplate, fluted Bakelite + spun-copper rotary knobs, material-grounded section accents (Bell-Brass, Iron-Oxide Rust, Oiled Walnut, Verdigris Condenser Patina, `12AX7` Tube Ember, Weathered Copper, Blued-Steel VFD), and true 12-o'clock bipolar EQ/Tilt arcs.
* **Two-Line "Signal Manual" Inspector Strip (Zero Truncation):** Full-width 2-line hardware readout displaying a colored stage badge, live formatted parameter value pill, and explicit Left/Center/Right musical direction cues.
* **Model-Accurate Interactive Anatomy Cross-Sections & Dynamic Labels:** Left visualizer panel draws the real physical mechanism for each instrument family (Cantilever Tine + Tonebar, Pyramid-Soldered Reed in `150V` Comb Slot, Dual-Pickup `C/D` Clavinet String + Yarn Damper, Undercut Arch Bar + `f0` Resonator Tube + Spinning `5.6 Hz` Butterfly Fan Disk, and Rotating Rubbed Crystal Bowls) with hover callouts and context-aware dynamic knob labels (`MOTOR FANS`, `D6 PHASE C/D`, `TANGENT`, `MALLET PUFF`, `YARN CHK`, `BOW DRIVE`).
* **12-TET `A4` Reference Tuning (`415.0 – 466.0 Hz`) & Switchable Transparent Floating-Point Output (`CLIP: OFF / SOFT`):** Tune `A4` continuously from `415.0 Hz` (Baroque) and `432.0 Hz` through `440.0 Hz` (`[440]` 1-click reset) to `442–466 Hz` (preserved while browsing presets!). Master output defaults to **`CLIP: OFF` (100% transparent linear 32-bit floating-point DAW output, zero `tanh` limiting)**—backed by linear passive harp-rail impedance headroom calibration so even strong two-handed 10-note `ff` cluster chords stay `< 0.0 dBFS` across all 52 presets—with an optional **`CLIP: SOFT`** analog `0.95 tanh` safety ceiling.
* **Category Filter Pills, On-Screen `[PEDAL: UP / HOLD]`, Smart Dimming & `[? GUIDE]` Overlay:** Jump across all 52 presets via 8 category filter tabs (`ALL`, `TINE`, `REED`, `CLAV`, `MALLET`, `FM/DX`, `GLASS`, `MIC`), toggle sustain on-screen to audition moving-reed soft-hammer absorption with a mouse, see inactive sub-layers dim automatically, monitor live stereo output headroom, and open `[? GUIDE]` for a visual Path A / Path B routing diagram & 6 instant sound recipes.

## 🌟 Highlights from v0.6.1

* **Dedicated Sustain Pedal Noise Knob (`PEDAL`, `0..100%`):** Independently adjust sustain-pedal push-rod oak-rail thump and 88-damper felt bar whoosh right in `3. ACTION, PEDAL & SEED` (`0%` = completely silent on both DI and Acoustic Mic).
* **16-Harmonic Dispersive String & Hohner D6 Dual-Pickup Comb Core:** `Clavinet String` and `Electric Grand (CP-80)` now synthesize dispersive stiff-string harmonics `1f..18f` with continuous Hohner D6 `C-D` Out-of-Phase Nasal Funk, Pure Bridge `D` Bite, and Full `C+D` Dual-Coil pickup phasing, plus rubber-tangent snap and note-off yarn *"chk"* string damping.
* **Pitch-Tracked `f0` Quarter-Wave Resonator Tubes & Model-Aware Exciters:** `Rosewood Marimba`, `Vibraphone Bar` (with `5.6 Hz` butterfly motor fan depth controlled by `PICKUP GAP` from Jazz Club shimmer to Still-Fan Concert Vibe), and `Orchestral Mustel Celesta` now use pitched yarn/cord/felt mallet-head puffs (`0%` piano keybed wood thud), key-tracked `f0` Helmholtz tubes/boxes, and clean acoustic radiation.
* **Wurlitzer Inverse-Slot Comb, Zero-Impact Glass Harmonica & Dual-Branch DX7 PM:** Added narrow comb-slot capacitance pinch + solder-damped upper modes for authentic Wurlitzer 200A/140B midrange bark, pure zero-strike wet-finger friction swells for `Franklin Singing Glass Harmonica`, and a parallel `1:1 Body + C:M Tine` Dual-Branch DX7 Phase-Modulation core.
* **52 Re-Voiced Category-Sorted Factory Presets (`0.0 dB` Unity Trim):** Completely re-voiced all 52 presets across `[TINE]`, `[REED]`, `[CLAV & WIRE]`, `[MALLET & PLUCK]`, `[FM / DX EP]`, `[GLASS & BOW]`, and `[FANTASY / MIC / REF]` so real-world instruments sound genuinely distinct alongside creative hybrids.

## 🌟 Highlights from v0.6.0

* **Energy-Conserving Moving-Reed Soft-Hammer Absorption vs. Hard-Hit Addition:** Pressing a low-velocity `noteOn` on an already-vibrating loud reed no longer makes it go quiet suddenly. Escapement dynamic hammer inertia + phase-preserving viscoelastic Rayleigh felt contact smoothly absorb ~20-35% of excess vibration energy (`~1.6-2.6 dB`) while preserving reed momentum, whereas harder strikes add `+13-16 dB` of energy cleanly.
* **Mixable 2-Op Phase-Modulation (`FM-Style`) Tone & Bell Layer:** Blend a parallel 2-operator Phase-Modulation synthesizer (`PM Mix 0..100%`, 8 modulator ratios `1:1`, `1:2`, `1:3`, `1:4`, `1:7`, `1:11`, `1:14`, `1:3.5`, and `PM Bite`) continuously with ANY physical reed, tine, wire, mallet, or glass resonator, with live blue Bessel sideband visualization and `16.2 kHz` Carson bandwidth guarding (`<= 0.14 dB` 44.1/96 kHz parity).
* **6 Inharmonicity Dispersion Algorithms + 5 Quick Ratio Pill Buttons:** Choose between `Model Beam`, `Stiff Piano Wire`, `Free Bar / Tubular`, `Bronze Gamelan Plate`, `Octave Stack (1:2:4:8)`, and `Odd Hollow (1:3:5:7:9)`, or click 1-touch ratio shortcuts (`1:2:3`, `1:3:5`, `1:2:4`, `NAT`, `BELL`).
* **4-Way Per-Parameter Velocity Mapping Matrix:** Independently shape `VEL > LEVEL`, `VEL > TONE`, `VEL > BELL`, and `VEL > ACTION` alongside 5 master velocity curves.
* **16 Resonator Models & 52 Sound-Type-Sorted Presets (`0.0 dB` Unity Trim):** Added `Vibraphone Bar (5.6 Hz Motor Vane)`, `Honduras Rosewood Marimba (Deep Tube)`, `D6 Clavinet String (Bridge Snap)`, and `Franklin Singing Glass Harmonica`, organized 52 presets by sound generation architecture (`[TINE]`, `[REED]`, `[WIRE/CLAV]`, `[FM/PM]`, `[MALLET/PLUCK]`, `[BOW/GLASS]`, `[MIC/LO-FI]`), eliminated all non-ASCII Unicode UI mojibake (100% pure ASCII + vector icons), and audited `45/45` parameters for zero live-automation pops.
* **Interactive `Harmonics • Overtones • Inharmonics` Visualizer:** Real-time & predictive center spectrum analyzer plotting `1f` Fundamental (Gold), `2f–5f` Nonlinear Pickup/Amp Integer Harmonics (Cyan), and Physical Resonator Upper Modes (Violet diamonds) against an integer harmonic grid (`1f..16f`) with `Bell Decay` $T_{60}$ ribbons, Warmth/EQ spectral filter overlay, and hover-linked partial highlighting whenever you hover over any control.
* **Dedicated `Bell Decay` (`10 ms – 6.0 s`), `Inharmonicity`, and `Strike Position`:** Control upper overtone/bell ring time independently from `10 ms` dry woody knocks to `6.0 s` shimmering crystal/vibraphone tails; continuously morph partial ratios from pure integer harmonics (`1:2:3:4:5`) through cantilever physics to stretched gamelan bells; and slide hammer strike position from sharp Root bite to hollow Center-Node odd harmonics.
* **12 Physical Resonator Models + 70s Optical Phaser + Vintage Tape & Wow (36 Presets):** Added `Electric Grand (CP Wire-Bar)`, `Crystal FM-Flux (DX Tine)`, `Kalimba Lamella (Gourd & Buzz)`, and `Magnetic Bow (E-Flux Infinite Sustainer)` alongside the 8 vintage tine/reed/celeste models, plus a 4-stage TPT `70s Optical Phaser`, `Vintage Tape & Capstan Wow` preamp circuit, and **36 factory presets** calibrated strictly at `0.0 dB` unity trim.

* **Singing High-Register (`C5–C8`) Voicing & Pitch-Scaled Hammer Rebound:** Key-tracked pickup coil cutoffs protect upper-register fundamentals on dark/warm presets, graded treble hammer hardness and close-voiced treble magnetic poles bring out crystalline bell tone, and pitch-scaled stiff cantilever rebound prevents multi-cycle hammer/sticky-pad phase cancellation up to `C8`.
* **Reed-Energy-Proportional Key-Off & Velocity-Curved Key-On Action:** Key-off damper graze & key settle scale strictly with instantaneous reed vibration energy (silent when a note has already decayed), while key-on felt/wood action noises scale super-linearly (`v^1.4–1.5`, zero floor at `pp`) across 5 selectable **Velocity Curves** (`Light`, `Natural`, `Heavy`, `Delicate pp`, `Firm Punchy`).

0. **Seeded 88-Reed Randomness & Live Strike Variation (`Seed #0001–#9999` + `RND`):**
   - Every seed deterministically constructs a unique, 100% repeatable 88-reed physical instrument varying per-reed solder-tip overtone skew, upper-mode damping Q, root-bolt chime, Alnico/comb bark magnetization, keywood mass, and tuning drift.
   - Choose from 4 **Reed Randomness Styles** (`Balanced Vintage`, `Quirky Boutique` with wide timbre & tight pitch, `Road-Worn Tour` with outlier replacement character reeds, and `Harmonic Pure`), dial **`Reed Spread`** and **`Strike Var`** (hit-to-hit micro-variation), or click **`RND`** to roll a brand-new harp live!

1. **Zero-Click Moving-Reed Hunt–Crossley Hammer Collision Physics:**
   - Re-pressing an already-playing key no longer resets oscillator phase or interrupts the reed during hammer escapement.
   - A sub-stepped (`~2.55 µs`) physical **Hammer + Felt + Moving-Reed** collision solver tracks the instantaneous strike-point displacement $y_{\text{reed}}(t)$ and velocity $\dot{y}_{\text{reed}}(t)$, modeling head-on felt damping/scrub when the reed swings into the rising hammer, smooth in-phase momentum catch-up when swinging away, and hammer rebound—with `<= 0.02 dB` parity between `44.1 kHz` and `96 kHz`.
2. **8 Reed / Resonator Models × 7 Pickup Sensor Options:**
   - **8 Vibrating Elements:** `Iron Fork (73 Stage Tine)`, `Bell Dyno (LA Hardened Tine)`, `Amber Reed (200A Solder Reed)`, `Velvet Reed (140B Vintage Reed)`, `Dual Flux (Studio Billet)`, `Sticky Pad (Plucked Pianet)`, `Clav-Tine (Tangential Bar with FF Pitch Chirp)`, and `Glass Celeste (Tuned Alloy Bar)`.
   - **7 Pickup Sensors:** `Matched (Auto)`, `Alnico V Single Coil`, `Dyno FET Split-Flux`, `150V Electrostatic Comb`, `140B Tube Triode Comb` (with dynamic grid-bias sag), `Optical Beam Shutter` (zero magnetic eddy-current drag), and `Piezo Harp Bridge`.
3. **External Acoustic Piano Microphone (`MONO` or `STEREO`):**
   - Captures the physical **Movements** inside the electric piano (pedestal felt whispers, moving-reed hammer tap/scrub, sugar-pine keybed thuds, damper release, and sustain-pedal push-rod action) alongside the **Faint Reed** unamplified acoustic dipole singing radiated directly into the room air.
   - Switchable between **Mono** (single center cardioid condenser) and **Stereo** (spaced L/R condenser pair over the Bass and Treble harp with true `0.56 ms` acoustic time-of-flight Haas ITD).
4. **Intuitive 5-Bay Studio Interface & 24 Calibrated Factory Presets:**
   - Added **Touch Feel** velocity curves (`Light`, `Natural`, `Heavy`), **Overtone Bell Chime**, **Mid Bite (850 Hz) EQ**, **Analog BBD Stereo Chorus**, a live plain-English hover guide strip, 32-voice sample-accurate MIDI polyphony, and **24 factory presets** strictly calibrated to `0.0 dB` unity master trim.
