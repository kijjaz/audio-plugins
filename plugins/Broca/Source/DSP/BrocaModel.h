#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace BrocaDSP {

/**
 * BrocaModel represents a portable ".broca" neural-articulatory voice profile.
 * It stores the learned cortical encoder projection matrix (8 acoustic features
 * -> 8 latent dims), resting speaker posture biases, vocal-tract anatomical
 * geometry, glottal LF quotient, and component-level loudness calibration
 * scalar.
 */
struct BrocaModel {
  std::string name = "Libri Neutral Speaker";
  std::string category = "Natural Speech";
  std::string author = "Kijjaz Neuro-Acoustics";
  std::string description = "Balanced adult vocal tract (17.5 cm) distilled "
                            "from conversational English.";
  int archetypeIndex = 0;

  // Anatomical & Phonation Parameters
  float baseTractLengthCm = 17.5f; // 12.0 .. 23.0 cm
  float basePitchHz = 132.0f;      // Speaker neutral f0 anchor
  float glottalRd =
      1.15f; // Liljencrants-Fant waveshape (0.4 pressed .. 2.5 breathy)
  float aspirationLevel = 0.14f;    // Glottal turbulent breathiness
  float sibilanceCrispness = 0.55f; // Supraglottal fricative/plosive gain
  float nasalCoupling = 0.18f;      // Resting velopharyngeal opening (0..1)
  float subharmonicDepth =
      0.05f; // Period-doubling / vocal fry / kargyraa depth
  float formantSharpness =
      1.0f; // Resonator Q multiplier (0.5 soft .. 2.2 metallic/diphonic)

  // Neutral schwa formant anchors (F1..F5 in Hz for a 17.5 cm reference tract;
  // scaled by 17.5 / tractLen)
  std::array<float, 5> formantAnchorsHz = {500.0f, 1500.0f, 2500.0f, 3500.0f,
                                           4500.0f};
  std::array<float, 5> formantBandwidthsHz = {75.0f, 105.0f, 145.0f, 210.0f,
                                              290.0f};

  // 8x8 Cortical Encoder Projection Matrix: maps 8 normalized cochlear features
  // -> z0..z7 Features: [0:Low, 1:LowMid, 2:MidF1, 3:UpperF2, 4:HighF3,
  // 5:Sibilant, 6:OnsetFlux, 7:PitchContour] Latents:  [z0:Jaw/F1,
  // z1:Tongue/F2, z2:Lip/Nasal, z3:Consonant, z4:ProsodyF0, z5:Tension,
  // z6:TractScale, z7:SyllableRate]
  std::array<std::array<float, 8>, 8> encoderWeights = {{
      {{-0.35f, 0.55f, 0.95f, 0.20f, -0.15f, -0.25f, 0.40f,
        0.10f}}, // z0: Jaw openness (F1)
      {{-0.50f, -0.45f, 0.10f, 0.95f, 0.65f, 0.15f, 0.10f,
        0.15f}}, // z1: Tongue front-back (F2)
      {{0.60f, 0.35f, -0.20f, -0.45f, 0.30f, -0.20f, -0.15f,
        -0.10f}}, // z2: Lip rounding & velum
      {{-0.40f, -0.30f, -0.10f, 0.20f, 0.55f, 1.10f, 0.85f,
        0.00f}}, // z3: Sibilance / plosive burst
      {{0.25f, 0.15f, 0.10f, 0.15f, 0.05f, -0.10f, 0.20f,
        1.05f}}, // z4: Prosody pitch contour
      {{0.30f, 0.25f, 0.35f, 0.30f, 0.20f, -0.35f, 0.45f,
        0.15f}}, // z5: Vocal fold tension
      {{0.35f, 0.15f, 0.00f, -0.25f, -0.30f, -0.10f, 0.00f,
        -0.20f}}, // z6: Dynamic tract length shift
      {{0.10f, 0.20f, 0.25f, 0.15f, 0.10f, 0.25f, 0.75f,
        0.05f}} // z7: Cortical motor rhythm
  }};

  std::array<float, 8> encoderBias = {0.0f, 0.0f, 0.0f, 0.0f,
                                      0.0f, 0.0f, 0.0f, 0.0f};

  // Component-level energy scalar so Master Trim always rests at 0.0 dB unity
  float internalCalibrationScalar = 1.0f;

  std::string toJsonString() const {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(4);
    ss << "{\n";
    ss << "  \"format\": \"BROCA-0.1\",\n";
    ss << "  \"name\": \"" << name << "\",\n";
    ss << "  \"category\": \"" << category << "\",\n";
    ss << "  \"author\": \"" << author << "\",\n";
    ss << "  \"description\": \"" << description << "\",\n";
    ss << "  \"archetype_index\": " << archetypeIndex << ",\n";
    ss << "  \"base_tract_length_cm\": " << baseTractLengthCm << ",\n";
    ss << "  \"base_pitch_hz\": " << basePitchHz << ",\n";
    ss << "  \"glottal_rd\": " << glottalRd << ",\n";
    ss << "  \"aspiration_level\": " << aspirationLevel << ",\n";
    ss << "  \"sibilance_crispness\": " << sibilanceCrispness << ",\n";
    ss << "  \"nasal_coupling\": " << nasalCoupling << ",\n";
    ss << "  \"subharmonic_depth\": " << subharmonicDepth << ",\n";
    ss << "  \"formant_sharpness\": " << formantSharpness << ",\n";
    ss << "  \"internal_calibration_scalar\": " << internalCalibrationScalar
       << ",\n";

    ss << "  \"formant_anchors_hz\": [";
    for (size_t i = 0; i < 5; ++i)
      ss << formantAnchorsHz[i] << (i < 4 ? ", " : "");
    ss << "],\n";

    ss << "  \"formant_bandwidths_hz\": [";
    for (size_t i = 0; i < 5; ++i)
      ss << formantBandwidthsHz[i] << (i < 4 ? ", " : "");
    ss << "],\n";

    ss << "  \"encoder_bias\": [";
    for (size_t i = 0; i < 8; ++i)
      ss << encoderBias[i] << (i < 7 ? ", " : "");
    ss << "],\n";

    ss << "  \"encoder_weights_flat\": [";
    for (size_t r = 0; r < 8; ++r) {
      for (size_t c = 0; c < 8; ++c) {
        ss << encoderWeights[r][c] << ((r == 7 && c == 7) ? "" : ", ");
      }
    }
    ss << "]\n";
    ss << "}\n";
    return ss.str();
  }

  static bool extractFloat(const std::string &json, const std::string &key,
                           float &outVal) {
    auto pos = json.find("\"" + key + "\"");
    if (pos == std::string::npos)
      return false;
    auto colon = json.find(':', pos);
    if (colon == std::string::npos)
      return false;
    try {
      outVal = std::stof(json.substr(colon + 1));
      return true;
    } catch (...) {
      return false;
    }
  }

  static bool extractString(const std::string &json, const std::string &key,
                            std::string &outVal) {
    auto pos = json.find("\"" + key + "\"");
    if (pos == std::string::npos)
      return false;
    auto colon = json.find(':', pos);
    if (colon == std::string::npos)
      return false;
    auto q1 = json.find('"', colon + 1);
    if (q1 == std::string::npos)
      return false;
    auto q2 = json.find('"', q1 + 1);
    if (q2 == std::string::npos)
      return false;
    outVal = json.substr(q1 + 1, q2 - q1 - 1);
    return true;
  }

  static bool extractFloatArray(const std::string &json, const std::string &key,
                                std::vector<float> &outVec) {
    auto pos = json.find("\"" + key + "\"");
    if (pos == std::string::npos)
      return false;
    auto b1 = json.find('[', pos);
    if (b1 == std::string::npos)
      return false;
    auto b2 = json.find(']', b1);
    if (b2 == std::string::npos)
      return false;

    outVec.clear();
    std::stringstream ss(json.substr(b1 + 1, b2 - b1 - 1));
    std::string token;
    while (std::getline(ss, token, ',')) {
      try {
        outVec.push_back(std::stof(token));
      } catch (...) {
      }
    }
    return !outVec.empty();
  }

  bool loadFromJsonString(const std::string &json) {
    if (json.find("BROCA") == std::string::npos &&
        json.find("base_tract_length_cm") == std::string::npos)
      return false;

    extractString(json, "name", name);
    extractString(json, "category", category);
    extractString(json, "author", author);
    extractString(json, "description", description);

    float tmp = 0.0f;
    if (extractFloat(json, "archetype_index", tmp))
      archetypeIndex = std::clamp(static_cast<int>(tmp), 0, 7);
    extractFloat(json, "base_tract_length_cm", baseTractLengthCm);
    extractFloat(json, "base_pitch_hz", basePitchHz);
    extractFloat(json, "glottal_rd", glottalRd);
    extractFloat(json, "aspiration_level", aspirationLevel);
    extractFloat(json, "sibilance_crispness", sibilanceCrispness);
    extractFloat(json, "nasal_coupling", nasalCoupling);
    extractFloat(json, "subharmonic_depth", subharmonicDepth);
    extractFloat(json, "formant_sharpness", formantSharpness);
    extractFloat(json, "internal_calibration_scalar",
                 internalCalibrationScalar);

    baseTractLengthCm = std::clamp(baseTractLengthCm, 11.0f, 25.0f);
    basePitchHz = std::clamp(basePitchHz, 55.0f, 400.0f);
    glottalRd = std::clamp(glottalRd, 0.3f, 3.0f);
    formantSharpness = std::clamp(formantSharpness, 0.4f, 3.0f);

    std::vector<float> arr;
    if (extractFloatArray(json, "formant_anchors_hz", arr) && arr.size() >= 5)
      for (size_t i = 0; i < 5; ++i)
        formantAnchorsHz[i] = std::clamp(arr[i], 180.0f, 7500.0f);

    if (extractFloatArray(json, "formant_bandwidths_hz", arr) &&
        arr.size() >= 5)
      for (size_t i = 0; i < 5; ++i)
        formantBandwidthsHz[i] = std::clamp(arr[i], 25.0f, 800.0f);

    if (extractFloatArray(json, "encoder_bias", arr) && arr.size() >= 8)
      for (size_t i = 0; i < 8; ++i)
        encoderBias[i] = std::clamp(arr[i], -3.0f, 3.0f);

    if (extractFloatArray(json, "encoder_weights_flat", arr) &&
        arr.size() >= 64)
      for (size_t r = 0; r < 8; ++r)
        for (size_t c = 0; c < 8; ++c)
          encoderWeights[r][c] = std::clamp(arr[r * 8 + c], -3.0f, 3.0f);

    return true;
  }
};

inline const std::vector<BrocaModel> &getFactoryVoiceModels() {
  static const std::vector<BrocaModel> models = []() {
    std::vector<BrocaModel> v;

    // 0: Libri Neutral Speaker
    {
      BrocaModel m;
      m.name = "Libri Neutral Speaker";
      m.category = "Natural Speech";
      m.description = "Balanced 17.5 cm vocal tract distilled from LibriSpeech "
                      "conversational cadence.";
      m.archetypeIndex = 0;
      m.baseTractLengthCm = 17.5f;
      m.basePitchHz = 132.0f;
      m.glottalRd = 1.10f;
      m.aspirationLevel = 0.12f;
      m.sibilanceCrispness = 0.55f;
      m.nasalCoupling = 0.16f;
      m.formantSharpness = 1.05f;
      m.internalCalibrationScalar = 1.26f;
      v.push_back(m);
    }

    // 1: Baritone Orator
    {
      BrocaModel m;
      m.name = "Baritone Orator";
      m.category = "Natural Speech";
      m.description = "Deep 20.2 cm pharyngeal chest resonance with "
                      "authoritative glottal closure.";
      m.archetypeIndex = 1;
      m.baseTractLengthCm = 20.2f;
      m.basePitchHz = 96.0f;
      m.glottalRd = 0.78f;
      m.aspirationLevel = 0.08f;
      m.sibilanceCrispness = 0.48f;
      m.nasalCoupling = 0.22f;
      m.subharmonicDepth = 0.12f;
      m.formantSharpness = 1.12f;
      m.encoderBias = {0.25f, -0.30f, 0.20f, 0.0f, -0.25f, 0.35f, 0.30f, 0.0f};
      m.internalCalibrationScalar = 1.12f;
      v.push_back(m);
    }

    // 2: Soprano Lyricist
    {
      BrocaModel m;
      m.name = "Soprano Lyricist";
      m.category = "Vocal & Choir";
      m.description = "Warm 15.2 cm lyric choral vocal tract tuned for lush "
                      "vowel morphing on pads and chords.";
      m.archetypeIndex = 2;
      m.baseTractLengthCm = 15.2f;
      m.basePitchHz = 220.0f;
      m.glottalRd = 1.45f;
      m.aspirationLevel = 0.18f;
      m.sibilanceCrispness = 0.35f;
      m.nasalCoupling = 0.14f;
      m.formantSharpness = 0.86f;
      m.encoderBias = {0.30f, -0.15f, 0.25f,  -0.20f,
                       0.25f, -0.25f, -0.20f, 0.0f};
      m.internalCalibrationScalar = 2.84f;
      v.push_back(m);
    }

    // 3: Whispering Cortex
    {
      BrocaModel m;
      m.name = "Whispering Cortex";
      m.category = "Experimental";
      m.description = "Abducted glottis with turbulent pharyngeal airflow for "
                      "ghostly whispered speech.";
      m.archetypeIndex = 3;
      m.baseTractLengthCm = 16.8f;
      m.basePitchHz = 155.0f;
      m.glottalRd = 2.45f;
      m.aspirationLevel = 0.78f;
      m.sibilanceCrispness = 0.82f;
      m.nasalCoupling = 0.14f;
      m.formantSharpness = 1.30f;
      m.encoderBias = {0.15f, 0.30f, -0.10f, 0.45f, 0.0f, -1.35f, 0.0f, 0.15f};
      m.internalCalibrationScalar = 1.10f;
      v.push_back(m);
    }

    // 4: 1939 Bell Voder
    {
      BrocaModel m;
      m.name = "1939 Bell Voder";
      m.category = "Vintage Machine";
      m.description = "World's Fair Dudley Voder: narrow-bandwidth resonant "
                      "filterbank & buzz-hiss switching.";
      m.archetypeIndex = 4;
      m.baseTractLengthCm = 17.2f;
      m.basePitchHz = 110.0f;
      m.glottalRd = 0.55f;
      m.aspirationLevel = 0.05f;
      m.sibilanceCrispness = 0.75f;
      m.nasalCoupling = 0.08f;
      m.formantSharpness = 1.72f;
      m.formantBandwidthsHz = {52.0f, 68.0f, 95.0f, 140.0f, 200.0f};
      m.encoderBias = {0.0f, 0.15f, 0.0f, 0.25f, -0.20f, 0.75f, 0.0f, 0.20f};
      m.internalCalibrationScalar = 1.05f;
      v.push_back(m);
    }

    // 5: Tuvan Throat Singer
    {
      BrocaModel m;
      m.name = "Tuvan Throat Singer";
      m.category = "Overtone & Drone";
      m.description = "Constricted aryepiglottic folds with period-doubled "
                      "kargyraa subharmonics & whistling F2/F3.";
      m.archetypeIndex = 5;
      m.baseTractLengthCm = 21.4f;
      m.basePitchHz = 73.4f; // D2 drone
      m.glottalRd = 0.48f;
      m.aspirationLevel = 0.04f;
      m.sibilanceCrispness = 0.20f;
      m.nasalCoupling = 0.28f;
      m.subharmonicDepth = 0.62f;
      m.formantSharpness = 2.05f;
      m.formantBandwidthsHz = {48.0f, 44.0f, 65.0f, 150.0f, 240.0f};
      m.encoderBias = {-0.35f, 0.45f, 0.55f, -0.50f,
                       -0.35f, 0.90f, 0.45f, 0.0f};
      m.internalCalibrationScalar = 1.29f;
      v.push_back(m);
    }

    // 6: Percussive Beatboxer
    {
      BrocaModel m;
      m.name = "Percussive Beatboxer";
      m.category = "Rhythmic & Drums";
      m.description = "Hyper-reactive labial/alveolar plosive articulators "
                      "tailored for drum loops and breaks.";
      m.archetypeIndex = 6;
      m.baseTractLengthCm = 17.8f;
      m.basePitchHz = 108.0f;
      m.glottalRd = 0.72f;
      m.aspirationLevel = 0.18f;
      m.sibilanceCrispness = 0.95f;
      m.nasalCoupling = 0.12f;
      m.subharmonicDepth = 0.18f;
      m.formantSharpness = 1.28f;
      m.encoderWeights[0][6] = 0.90f; // Strong onset -> jaw snap
      m.encoderWeights[3][6] = 1.35f; // Strong onset -> plosive burst
      m.internalCalibrationScalar = 1.64f;
      v.push_back(m);
    }

    // 7: Xenolinguist Cortex
    {
      BrocaModel m;
      m.name = "Xenolinguist Cortex";
      m.category = "Experimental";
      m.description = "Short 13.2 cm bifurcated vocal tract with rapid "
                      "cortical syllable oscillations.";
      m.archetypeIndex = 7;
      m.baseTractLengthCm = 13.2f;
      m.basePitchHz = 196.0f;
      m.glottalRd = 0.85f;
      m.aspirationLevel = 0.22f;
      m.sibilanceCrispness = 0.72f;
      m.nasalCoupling = 0.36f;
      m.subharmonicDepth = 0.25f;
      m.formantSharpness = 1.55f;
      m.encoderBias = {-0.20f, 0.65f, 0.35f,  0.30f,
                       0.40f,  0.25f, -0.55f, 0.65f};
      m.internalCalibrationScalar = 2.13f;
      v.push_back(m);
    }

    return v;
  }();
  return models;
}

} // namespace BrocaDSP
