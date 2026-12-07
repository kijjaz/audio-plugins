# FluxHarp (v0.1.0)

**Electro-Mechanical Cantilever, Pine Keybed & 2D Magnetic/Electrostatic Flux Piano Synthesizer (VST3, AU, Standalone)**

---

## 📦 Direct 1-Click Downloads (GitHub Releases — No Login Required)

* 🍎 **[Download FluxHarp-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.1.0/FluxHarp-macOS-Universal.zip)** *(Universal Binary: Apple Silicon `arm64` & Intel `x86_64` — VST3, AU, Standalone App)*
* 🪟 **[Download FluxHarp-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/fluxharp-v0.1.0/FluxHarp-Windows-x64.zip)** *(Windows 64-bit VST3)*
* ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/fluxharp.yml)**

---

## 🔬 Physical Modeling Architecture

**FluxHarp** replaces static sample layers with a continuous-time, sample-rate-invariant (`44.1 kHz` to `96 kHz+`) physical model of electro-mechanical cantilever keyboards:

### 1. Five Transducer & Cantilever Architectures
* **Iron Fork (Inductive Tine):** Asymmetrical tuning-fork steel tine bolted to a twisted steel tonebar on rubber grommets, coupled into an Alnico V magnetic pole piece and $180\text{ mH}$ copper coil.
* **Bell Dyno (FET Tine):** High-compliance cantilever voicing with enhanced $7.12\times$ and $17.55\times$ Euler–Bernoulli metallic chime and FET preamp brilliance.
* **Amber Reed (200A Electrostatic Comb):** Flat steel cantilever reed weighted with a pyramidal solder tip mass ($5.42\times$ and $14.80\times$ overtones) swinging through a scalloped electrostatic comb biased at $150\text{ V DC}$.
* **Velvet Reed (140B Vintage Tube):** Early-era electrostatic reed bar feeding a warm single-ended triode stage.
* **Dual Flux (Fork + Comb Hybrid):** Simultaneous parallel blend of 2D Inductive Coil and Electrostatic Comb transducers driven by the same cantilever.

### 2. Three-Regime Velocity Response ("Thin Fringe to Full Body Emergence")
On a real electro-mechanical tine piano, pressing a key too lightly does not merely sound quieter—it sounds **thin, delicate, and slightly hollow** until your finger velocity crosses the action and magnetic sweet-spot threshold:
1. **Regime I — Feather / Fringe Touch ($pp$):** The hammer barely clears escapement and grazes the tine with its soft outer neoprene/felt skin. The heavy tonebar resists excitation and the tine tip stays in the weak outer fringe of the magnetic field, yielding an intimate, thin, wood-and-air tone.
2. **Regime II — Core Body Emergence ($mp \to mf$):** Crossing the per-key Hill activation threshold ($B(v, m_k)$) compresses the dense inner hammer core, locks in the coupled **Tonebar + Tine** fundamental pair ($f_1^-, f_1^+$), and sweeps the tine tip across the high-gradient center of the pole face—causing the warm, chesty fundamental body to blossom naturally.
3. **Regime III — Pole-Overrun Flux Folding Bark ($ff$):** At high velocities, the cantilever tip swings completely past both edges of the pole piece on each half-cycle, folding the magnetic flux crest $\Phi(x,y)$ and generating authentic odd + even harmonic growl.

### 3. Four-Stage Wooden Keystick & Action Mechanics
* **Stage 1 (Pre-Strike Pedestal / Whippen Friction):** Felt-on-wood sliding scrape during the $1.2\text{–}6.8\text{ ms}$ escapement travel *before* the hammer reaches the tine.
* **Stage 2 (Hunt–Crossley Hammer Impact):** Velocity-dependent contact stiffness $\tau_c \propto k_h^{-0.4} v^{-0.22}$ that excites the cantilever modes and couples a structural shock directly into the harp frame prior to the pickup transducer.
* **Stage 3 (Pine Keybed & Front-Rail Felt Bottoming):** A few milliseconds *after* hammer strike, the sugar-pine keystick bottoms out against the front-rail punching felt, exciting a 3-mode wooden cavity resonator (`76 Hz`, `158 Hz`, `312 Hz`).
* **Stage 4 (Note-Off Bridle-Strap & Felt Damper Choke):** Releasing a key (or lifting the sustain pedal) drops the felt damper pad onto the vibrating cantilever, producing a brief grazing contact buzz and back-rail wooden key return thud.

### 4. 88-Key Physical Unevenness (`KeybedProfile88`)
Every key from `A0` to `C8` has its own deterministic physical tolerances (scalable from `0%` Blueprint Ideal to `100%` Road-Worn Vintage):
* **Per-Key Sugar-Pine / Basswood Mass & Stiffness ($m_k, \sigma_k$):** Alters key inertia, escapement timing, wood cavity formants, and the exact velocity where full body emergence occurs on each key.
* **Middle-Register Hammer Groove Wear:** Keys around `C3–C5` model subtle neoprene/felt compression and strike-point shifts from decades of playing.
* **Hand-Voiced Pickup Air-Gap ($\Delta d_k$) & Pole Offset ($\Delta y_k$) Tolerances:** Gives every note a subtly distinct fundamental-to-overtone signature.
* **Railsback Stretched Tuning + Spring/Solder Drift:** Authentic octave stretching plus per-key micro-detuning and tonebar beat rates ($\Delta f_{\text{beat}} \in [0.45, 2.3]\text{ Hz}$).

