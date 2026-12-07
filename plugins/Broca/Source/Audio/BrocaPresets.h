#pragma once

#include "../DSP/BrocaModel.h"
#include <array>
#include <string>
#include <vector>

namespace BrocaAudio {

struct BrocaPreset {
  std::string name;
  std::string category;
  BrocaDSP::BrocaModel model;

  float driveDb = 0.0f;
  float reactivity = 1.0f;
  float sourceMorph =
      0.65f; // 0 = Input Carrier Cross-Synth, 1 = Glottal LF Speech Resynth
  float consonantCrisp = 0.85f;
  float formantShift = 0.0f; // Semitones (-12 .. +12)
  float stereoWidth = 0.45f;
  std::array<float, 8> latents = {0.0f, 0.0f, 0.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f};
  bool ecoMode = false;
  float dryWetMix = 1.0f;
  float masterTrimDb =
      0.0f; // STRICTLY 0.0 dB unity across all factory presets!
};

inline const std::vector<BrocaPreset> &getFactoryPresets() {
  static const std::vector<BrocaPreset> presets = []() {
    const auto &voices = BrocaDSP::getFactoryVoiceModels();
    std::vector<BrocaPreset> p;

    // 1. Cortical Speechifier (Default)
    {
      BrocaPreset pr;
      pr.name = "01 Cortical Speechifier";
      pr.category = "Speech Resynthesis";
      pr.model = voices[0]; // Libri Neutral
      pr.model.internalCalibrationScalar = 1.26f;
      pr.driveDb = 2.0f;
      pr.reactivity = 1.15f;
      pr.sourceMorph = 0.72f;
      pr.consonantCrisp = 0.90f;
      pr.formantShift = 0.0f;
      pr.stereoWidth = 0.40f;
      pr.latents = {0.15f, 0.10f, 0.0f, 0.15f, 0.0f, 0.10f, 0.0f, 0.0f};
      pr.dryWetMix = 1.0f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 2. Talking Drum Break
    {
      BrocaPreset pr;
      pr.name = "02 Talking Drum Break";
      pr.category = "Rhythmic & Drums";
      pr.model = voices[6]; // Percussive Beatboxer
      pr.model.internalCalibrationScalar = 1.64f;
      pr.driveDb = 4.5f;
      pr.reactivity = 1.55f;
      pr.sourceMorph = 0.50f;
      pr.consonantCrisp = 1.35f;
      pr.formantShift = -1.0f;
      pr.stereoWidth = 0.55f;
      pr.latents = {0.25f, -0.15f, 0.10f, 0.55f, -0.15f, 0.35f, 0.10f, 0.0f};
      pr.dryWetMix = 0.92f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 3. Poly Synth Choir
    {
      BrocaPreset pr;
      pr.name = "03 Poly Synth Choir";
      pr.category = "Cross-Synthesis";
      pr.model = voices[2]; // Soprano Lyricist
      pr.model.internalCalibrationScalar = 2.84f;
      pr.driveDb = 1.5f;
      pr.reactivity = 0.90f;
      pr.sourceMorph = 0.10f; // Preserves chord polyphony via input carrier!
      pr.consonantCrisp = 0.25f;
      pr.formantShift = 0.0f;
      pr.stereoWidth = 0.85f;
      pr.latents = {0.35f, -0.20f, 0.30f, -0.30f, 0.0f, -0.25f, -0.10f, 0.0f};
      pr.dryWetMix =
          1.0f; // 100% pure choral vocal tract (no dry sawtooth bleed!)
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 4. 1939 Bell Labs Voder
    {
      BrocaPreset pr;
      pr.name = "04 1939 Bell Labs Voder";
      pr.category = "Vintage Machine";
      pr.model = voices[4]; // 1939 Bell Voder
      pr.model.internalCalibrationScalar = 1.05f;
      pr.driveDb = 3.0f;
      pr.reactivity = 1.25f;
      pr.sourceMorph = 0.88f;
      pr.consonantCrisp = 1.15f;
      pr.formantShift = 0.0f;
      pr.stereoWidth = 0.20f;
      pr.latents = {0.05f, 0.25f, -0.10f, 0.30f, -0.20f, 0.65f, 0.0f, 0.25f};
      pr.dryWetMix = 1.0f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 5. Whispering Cortex
    {
      BrocaPreset pr;
      pr.name = "05 Whispering Cortex";
      pr.category = "Experimental";
      pr.model = voices[3]; // Whispering Cortex
      pr.model.internalCalibrationScalar = 1.10f;
      pr.driveDb = 3.5f;
      pr.reactivity = 1.30f;
      pr.sourceMorph = 0.95f;
      pr.consonantCrisp = 1.20f;
      pr.formantShift = 1.0f;
      pr.stereoWidth = 0.85f;
      pr.latents = {0.20f, 0.40f, -0.15f, 0.50f, 0.0f, -1.60f, -0.10f, 0.20f};
      pr.dryWetMix = 1.0f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 6. Tuvan Sub-Cortex
    {
      BrocaPreset pr;
      pr.name = "06 Tuvan Sub-Cortex";
      pr.category = "Overtone & Drone";
      pr.model = voices[5]; // Tuvan Throat Singer
      pr.model.internalCalibrationScalar = 1.29f;
      pr.driveDb = 4.0f;
      pr.reactivity = 0.95f;
      pr.sourceMorph = 0.78f;
      pr.consonantCrisp = 0.25f;
      pr.formantShift = -2.0f;
      pr.stereoWidth = 0.50f;
      pr.latents = {-0.35f, 0.55f, 0.65f, -0.45f, -0.30f, 0.95f, 0.40f, 0.0f};
      pr.dryWetMix = 0.95f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 7. Baritone Monologue
    {
      BrocaPreset pr;
      pr.name = "07 Baritone Monologue";
      pr.category = "Speech Resynthesis";
      pr.model = voices[1]; // Baritone Orator
      pr.model.internalCalibrationScalar = 1.12f;
      pr.driveDb = 2.5f;
      pr.reactivity = 1.10f;
      pr.sourceMorph = 0.82f;
      pr.consonantCrisp = 0.80f;
      pr.formantShift = -2.5f;
      pr.stereoWidth = 0.35f;
      pr.latents = {0.30f, -0.25f, 0.25f, 0.05f, -0.25f, 0.40f, 0.35f, 0.0f};
      pr.dryWetMix = 1.0f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 8. Theta Syllable Matrix
    {
      BrocaPreset pr;
      pr.name = "08 Theta Syllable Matrix";
      pr.category = "Rhythmic & Drums";
      pr.model = voices[0]; // Libri Neutral
      pr.model.internalCalibrationScalar = 2.53f;
      pr.driveDb = 3.0f;
      pr.reactivity = 1.35f;
      pr.sourceMorph = 0.40f;
      pr.consonantCrisp = 0.95f;
      pr.formantShift = 0.5f;
      pr.stereoWidth = 0.70f;
      pr.latents = {0.10f, 0.35f, 0.15f, 0.30f,
                    0.10f, 0.25f, 0.0f,  1.45f}; // Active z7 syllable cadence
      pr.dryWetMix = 0.90f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 9. Xenolinguist Artifact
    {
      BrocaPreset pr;
      pr.name = "09 Xenolinguist Artifact";
      pr.category = "Experimental";
      pr.model = voices[7]; // Xenolinguist Cortex
      pr.model.internalCalibrationScalar = 2.13f;
      pr.driveDb = 3.5f;
      pr.reactivity = 1.65f;
      pr.sourceMorph = 0.68f;
      pr.consonantCrisp = 1.10f;
      pr.formantShift = 3.5f;
      pr.stereoWidth = 0.90f;
      pr.latents = {-0.20f, 0.70f, 0.40f, 0.35f, 0.45f, 0.30f, -0.55f, 0.85f};
      pr.dryWetMix = 1.0f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    // 10. Subtle Formant Halo (Eco)
    {
      BrocaPreset pr;
      pr.name = "10 Subtle Formant Halo";
      pr.category = "Mix Enhancer";
      pr.model = voices[0]; // Libri Neutral
      pr.model.internalCalibrationScalar = 1.90f;
      pr.driveDb = 1.0f;
      pr.reactivity = 0.90f;
      pr.sourceMorph = 0.15f;
      pr.consonantCrisp = 0.45f;
      pr.formantShift = 0.0f;
      pr.stereoWidth = 0.65f;
      pr.latents = {0.25f, 0.20f, -0.10f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
      pr.ecoMode = true; // Showcases lightweight miniBroca Eco Mode
      pr.dryWetMix = 0.45f;
      pr.masterTrimDb = 0.0f;
      p.push_back(pr);
    }

    return p;
  }();
  return presets;
}

} // namespace BrocaAudio
