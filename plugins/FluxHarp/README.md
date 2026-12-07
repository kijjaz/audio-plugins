# FluxHarp (v0.3.1)

**Moving-Reed Electro-Mechanical Cantilever, Multi-Pickup Flux & Acoustic Microphone Piano Synthesizer (VST3, AU, Standalone)**

---

## 📦 Direct 1-Click Downloads (GitHub Releases — No Login Required)

* 🍎 **[Download FluxHarp-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.3.1/FluxHarp-macOS-Universal.zip)** *(Universal Binary: Apple Silicon `arm64` & Intel `x86_64` — VST3, AU, Standalone App)*
* 🪟 **[Download FluxHarp-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.3.1/FluxHarp-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/fluxharp.yml)**

---

## 🌟 What's New in v0.3.1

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
