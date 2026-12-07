# Broca (v0.1.1) — Cortical Latent & Physical Vocal Tract Resynthesizer

**Broca** is a zero-latency, cross-platform neural-articulatory speech resynthesis and cross-synthesis audio effect (**VST3, AU Music Effect, Standalone**). Named after *Broca's area* in the human frontal cortex, it encodes incoming audio tracks—drum loops, polyphonic synths, guitars, basslines, or foley—into an **8-dimensional articulatory latent space ($\mathbf{z} \in \mathbb{R}^8$)** and decodes them through a physical **10-section Kelly–Lochbaum vocal-tract waveguide**, **velopharyngeal nasal cavity**, and **Klatt 5-formant resonator cascade**—with **real-time YIN pitch locking** and **8-voice polyphonic MIDI chord playability**.

---

## 📦 Direct 1-Click Downloads (GitHub Releases — No Login Required)

- 🍎 **[Download Broca-macOS-Universal.zip](https://github.com/kijjaz/audio-plugins/releases/download/broca-v0.1.1/Broca-macOS-Universal.zip)** *(Universal: Apple Silicon `arm64` & Intel `x86_64` — VST3, AU, Standalone App)*
- 🪟 **[Download Broca-Windows-x64.zip](https://github.com/kijjaz/audio-plugins/releases/download/broca-v0.1.1/Broca-Windows-x64.zip)** *(Windows 64-bit VST3)*
- ⚙️ **[View GitHub Actions CI Build Runs](https://github.com/kijjaz/audio-plugins/actions/workflows/broca.yml)**

---

## 🧠 Architecture & Signal Flow

1. **Auditory-to-Broca Cortical Encoder & Real-Time YIN Pitch Lock (`CorticalEncoder.h`, `YinPitchTracker.h`)**
   - 6-band ERB cochlear TPT filterbank + continuous-time onset flux detector + **clock-synced `22.05 kHz` YIN (CMNDF + unbiased parabolic interpolation) pitch & periodicity-confidence tracker** (`49 Hz G1` to `1,225 Hz D#6`, **`< 0.5 cents` accuracy**, immune to missing fundamentals and strong overtones).
   - **Automatic Confidence-Gated Pitch Lock**: When periodic musical input is detected (`confidence > 0.65`), Broca locks its glottal folds directly onto the incoming note (displaying `[C4]` on the X-Ray monitor) and maps **`Z4 PROSODY`** to a clean `±12 st` semitone/octave transpose; on unpitched drums or noise, it seamlessly engages natural conversational speech prosody.
   - **Pitch & MIDI Performance Engine**: Switch between **`Auto (YIN / MIDI)`**, **`MIDI Poly`** (8-voice chords), **`MIDI Mono`** (`Last`/`Low`/`High` note priority, `0–500 ms` glide, `LEGATO`, `RETRIG`, `CC 64` sustain), and **`Fixed`**, with **`±24` Semitones**, **`±100` Cents**, **`PB ±1..24 st`**, **`VIB RATE` / `VIB DEPTH`**, **`CC 1` Mod Wheel → Vibrato**, and **`CC 11` Expression** (dynamics + breathiness + jaw bloom).
   - Projects acoustic features via an $8 \times 8$ speaker-specific cortical weight matrix into 8 semantic articulatory dimensions:
     - **`Z0` Jaw / Vowel Height ($F_1$)**: Closed high vowels (`/i/ /u/`) $\leftrightarrow$ Open low vowels (`/ɑ/ /æ/`).
     - **`Z1` Tongue Front–Back ($F_2$)**: Back rounded (`/u/ /o/`) $\leftrightarrow$ Front bright (`/i/ /e/`).
     - **`Z2` Lip Rounding & Nasal Velum ($F_3$)**: Coupled 2-section nasal murmur (`/m/ /n/`) & lip protrusion.
     - **`Z3` Sibilance & Plosives**: Supraglottal `/s/ /ʃ/ /t/ /k/` bursts driven by input transients.
     - **`Z4` Prosody Pitch Contour**: Continuous $f_0$ inflection shift.
     - **`Z5` Vocal Fold Tension ($R_d$)**: Abducted whisper $\leftrightarrow$ modal chest $\leftrightarrow$ pressed kargyraa fry.
     - **`Z6` Vocal Tract Scale**: Dynamic physical length modulation (`9.5 cm` to `28 cm`).
     - **`Z7` Cortical Theta Rhythm**: `2.5–9.4 Hz` syllabic motor oscillation gating jaw opening.

2. **Hybrid Carrier & Liljencrants–Fant Glottal Exciter (`GlottalExciter.h`)**
   - **`Source Morph = 0%` (Input Carrier Cross-Synthesis)**: Adaptive 3-band spectral flattener lets polyphonic synth chords, guitars, and basslines *speak* while retaining their exact musical notes and harmonies.
   - **`Source Morph = 100%` (Glottal LF Resynthesis)**: Continuous-time Liljencrants–Fant glottal flow derivative + open-phase aspiration + clock-synced `22.05 kHz` supraglottal consonant turbulence turns drum breaks or melodies into synthetic speech.

3. **Sample-Rate-Invariant Vocal Tract Waveguide (`VocalTractWaveguide.h`)**
   - **Full Mode**: Clock-synced 10-section Kelly–Lochbaum cylindrical scattering tube with 3-port velopharyngeal nasal coupling + parallel/cascade Klatt 5-formant TPT SVF bank + lip radiation impedance.
   - **`ECO` (`miniBroca`) Mode**: Ultra-lightweight 5-formant + nasal zero-pole mode for high-track-count sessions.
   - **96 kHz Sample-Rate Parity**: Continuous-time junction and turbulence clocks maintain $\le 0.11\text{ dB}$ output RMS parity between `44.1 kHz` and `96 kHz` with **0 samples latency**.

4. **Neuro-Acoustic Speech Lab UI (`BrocaVisualizer.h`)**
   - **Live Mid-Sagittal Vocal Tract X-Ray**: Animates the 10 waveguide cross-sections, tongue dorsum, jaw opening, velum nasal valve, and radiating lip wavefronts at 30 FPS.
   - **Interactive 2D Cortical IPA Pad**: Drag `Z1 × Z0` across `/i/ /e/ /æ/ /ɑ/ /ɔ/ /u/ /ə/` landmarks while watching the live neural phosphor trail, plus **`HOLD`** (Latent Freeze), **`A / B`** state compare, and **`.broca`** profile import/export.

---

## 🎛️ Factory Presets (All Calibrated to `0.0 dB` Unity Master Trim)

| # | Preset | Voice Profile | Character |
| :--- | :--- | :--- | :--- |
| `01` | **Cortical Speechifier** | *Libri Neutral Speaker* | Conversational English-like articulation from drums, loops, or synths |
| `02` | **Talking Drum Break** | *Percussive Beatboxer* | Turns kick/snare/hat grooves into labial & alveolar beatbox syllables |
| `03` | **Poly Synth Choir** | *Soprano Lyricist* | Cross-synthesizes lush vowel morphs onto polyphonic synth pads |
| `04` | **1939 Bell Labs Voder** | *1939 Bell Voder* | Vintage World's Fair Dudley Voder buzz-hiss filterbank |
| `05` | **Whispering Cortex** | *Whispering Cortex* | Ghostly abducted-glottis whispered phonetics & crisp sibilants |
| `06` | **Tuvan Sub-Cortex** | *Tuvan Throat Singer* | Period-doubled *kargyraa* chest subharmonics + whistling $F_2/F_3$ overtones |
| `07` | **Baritone Monologue** | *Baritone Orator* | Deep `20.2 cm` pharyngeal chest resonance |
| `08` | **Theta Syllable Matrix** | *Libri Neutral Speaker* | Rhythmic cortical theta jaw gating (`Z7`) for hypnotic talking grooves |
| `09` | **Xenolinguist Artifact** | *Xenolinguist Cortex* | Short `13.2 cm` alien tract with rapid phonetic chatter |
| `10` | **Subtle Formant Halo** | *Libri Neutral (`ECO`)* | Parallel `45%` vocal-tract presence & organic midrange body |

---

## 🛠️ Building & Verification

```bash
cmake -S plugins/Broca -B plugins/Broca/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build plugins/Broca/build --config Release --parallel

# Run Unity-Trim Loudness & 96 kHz Sample-Rate Parity Audits
./plugins/Broca/build/calibrate_broca
./plugins/Broca/build/test_broca_96k

# Validate macOS Audio Unit (Music Effect with MIDI Input)
auval -v aumf Broc Kijj
```
