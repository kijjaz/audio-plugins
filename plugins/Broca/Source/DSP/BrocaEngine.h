#pragma once

#include "BrocaModel.h"
#include "CorticalEncoder.h"
#include "GlottalExciter.h"
#include "VocalTractWaveguide.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

namespace BrocaDSP {

struct BrocaTelemetry {
  std::array<float, 8> latents = {0.0f};
  std::array<float, 10> tractAreas = {1.5f, 1.5f, 1.5f, 1.5f, 1.5f,
                                      1.5f, 1.5f, 1.5f, 1.5f, 1.5f};
  float jawOpen = 0.5f;
  float tongueFront = 0.5f;
  float lipRounding = 0.35f;
  float velumOpen = 0.16f;
  float effectiveTractCm = 17.5f;
  float inputRms = 0.0f;
  float outputRms = 0.0f;
  float voicedRatio = 1.0f;
  float trackedPitchHz = 132.0f;
  float pitchConfidence = 0.0f;
  int activeMidiVoices = 0;
};

/**
 * BrocaEngine orchestrates the stereo Cortical Latent + Physical Vocal Tract
 * Audio Effect:
 *  - Zero block latency (0 samples PDC)
 *  - Component-level drive makeup & voice radiation calibration so Master Trim
 * rests at 0.0 dB
 *  - Binaural Stereo Tract Width (micro-asymmetric left/right vocal tract
 * scaling + Haas lip spread)
 *  - Click-free Soft Bypass & Eco (miniBroca) mode
 */
class BrocaEngine {
public:
  BrocaEngine() {
    model_ = getFactoryVoiceModels()[0];
    setSampleRate(44100.0);
    reset();
  }

  void setSampleRate(double sampleRate) {
    fs_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;
    encoder_.setSampleRate(fs_);
    exciterL_.setSampleRate(fs_);
    exciterR_.setSampleRate(fs_);
    tractL_.setSampleRate(fs_);
    tractR_.setSampleRate(fs_);

    // Max 1.2 ms Haas lip radiation micro-delay for stereo width
    int maxDelaySamples = std::max(8, static_cast<int>(std::ceil(fs_ * 0.004)));
    haasBufferR_.assign(static_cast<size_t>(maxDelaySamples), 0.0f);
    haasWriteIdx_ = 0;

    bypassSlewCoeff_ = static_cast<float>(1.0 - std::exp(-1.0 / (0.012 * fs_)));
    meterSmoothCoeff_ =
        static_cast<float>(1.0 - std::exp(-1.0 / (0.050 * fs_)));
  }

  void reset() {
    encoder_.reset();
    exciterL_.reset();
    exciterR_.reset();
    tractL_.reset();
    tractR_.reset();
    std::fill(haasBufferR_.begin(), haasBufferR_.end(), 0.0f);
    haasWriteIdx_ = 0;
    inMeterEnv_ = 0.0f;
    outMeterEnv_ = 0.0f;
  }

  void setModel(const BrocaModel &m) { model_ = m; }

  const BrocaModel &getModel() const { return model_; }

  void handleMidiNoteOn(int note, float velocity) {
    exciterL_.noteOn(note, velocity);
    exciterR_.noteOn(note, velocity);
  }

  void handleMidiNoteOff(int note) {
    exciterL_.noteOff(note);
    exciterR_.noteOff(note);
  }

  void handleMidiAllNotesOff() {
    exciterL_.allNotesOff();
    exciterR_.allNotesOff();
  }

  void handleMidiPitchBend(int wheelValue14Bit) {
    float norm = (static_cast<float>(wheelValue14Bit) - 8192.0f) / 8192.0f;
    exciterL_.setPitchBendNormalized(norm);
    exciterR_.setPitchBendNormalized(norm);
  }

  void handleMidiModWheel(int cc1Value7Bit) {
    float norm = static_cast<float>(std::clamp(cc1Value7Bit, 0, 127)) / 127.0f;
    exciterL_.setModWheelNormalized(norm);
    exciterR_.setModWheelNormalized(norm);
  }

  void handleMidiExpression(int cc11Value7Bit) {
    float norm = static_cast<float>(std::clamp(cc11Value7Bit, 0, 127)) / 127.0f;
    exciterL_.setExpressionNormalized(norm);
    exciterR_.setExpressionNormalized(norm);
  }

  void handleMidiPortamentoTime(int cc5Value7Bit) {
    exciterL_.setPortamentoTimeCC(cc5Value7Bit);
    exciterR_.setPortamentoTimeCC(cc5Value7Bit);
  }

  void handleMidiPortamentoOn(bool on) {
    exciterL_.setPortamentoOnCC(on);
    exciterR_.setPortamentoOnCC(on);
  }

  void handleMidiSustainPedal(bool down) {
    exciterL_.setSustainPedal(down);
    exciterR_.setSustainPedal(down);
  }

  void setParameters(float driveDb, float reactivity, float sourceMorph,
                     float consonantCrisp, float formantShiftSemitones,
                     float stereoWidth, const std::array<float, 8> &userLatents,
                     bool freezeHold, bool ecoMode, bool softBypass,
                     float dryWetMix, float masterTrimDb,
                     PitchMode pitchMode = PitchMode::AutoYinOrMidi,
                     float pitchSemitones = 0.0f, float pitchCents = 0.0f,
                     MonoPriority monoPriority = MonoPriority::Last,
                     float monoGlideMs = 25.0f, bool monoLegato = true,
                     bool monoRetrigger = false, float pbRangeSemis = 2.0f,
                     float vibRateHz = 5.0f, float vibDepthCents = 12.0f,
                     float modWheelVibCents = 60.0f) {
    driveDb_ = std::clamp(driveDb, -12.0f, 24.0f);
    driveLinear_ = std::pow(10.0f, driveDb_ / 20.0f);
    // Component-level non-linear drive makeup so cranking input drive enriches
    // speech articulation without creating a volume explosion
    driveMakeup_ = 1.0f / std::pow(std::max(1.0f, driveLinear_), 0.72f);

    reactivity_ = std::clamp(reactivity, 0.0f, 2.0f);
    sourceMorph_ = std::clamp(sourceMorph, 0.0f, 1.0f);
    consonantCrisp_ = std::clamp(consonantCrisp, 0.0f, 2.0f);
    formantShift_ = std::clamp(formantShiftSemitones, -12.0f, 12.0f);
    stereoWidth_ = std::clamp(stereoWidth, 0.0f, 1.0f);
    userLatents_ = userLatents;
    ecoMode_ = ecoMode;
    targetActive_ = softBypass ? 0.0f : 1.0f;
    dryWetMix_ = std::clamp(dryWetMix, 0.0f, 1.0f);
    masterTrimLin_ =
        std::pow(10.0f, std::clamp(masterTrimDb, -18.0f, 18.0f) / 20.0f);
    pitchMode_ = pitchMode;
    pitchSemitones_ = std::clamp(pitchSemitones, -24.0f, 24.0f);
    pitchCents_ = std::clamp(pitchCents, -100.0f, 100.0f);

    exciterL_.setMonoParameters(monoPriority, monoGlideMs, monoLegato, monoRetrigger);
    exciterR_.setMonoParameters(monoPriority, monoGlideMs, monoLegato, monoRetrigger);
    exciterL_.setVibratoAndBendParameters(pbRangeSemis, vibRateHz, vibDepthCents, modWheelVibCents);
    exciterR_.setVibratoAndBendParameters(pbRangeSemis, vibRateHz, vibDepthCents, modWheelVibCents);

    encoder_.setFreeze(freezeHold);
  }

  void processBlock(float *left, float *right, int numSamples) {
    if (left == nullptr || numSamples <= 0)
      return;

    const bool hasRight = (right != nullptr && right != left);
    const float haasSamples =
        stereoWidth_ *
        static_cast<float>(0.00055 * fs_); // 0.55 ms subtle binaural lip cue
    const int haasBufSize = static_cast<int>(haasBufferR_.size());

    // Binaural vocal tract length micro-asymmetry (+/- 2.2% at 100% width)
    const float detuneL = 1.0f - 0.022f * stereoWidth_;
    const float detuneR = 1.0f + 0.022f * stereoWidth_;

    CorticalFrame lastCortex;
    float lastVoiced = 1.0f;

    for (int i = 0; i < numSamples; ++i) {
      float dryL = std::isfinite(left[i]) ? left[i] : 0.0f;
      float dryR =
          hasRight ? (std::isfinite(right[i]) ? right[i] : 0.0f) : dryL;

      activeGain_ += bypassSlewCoeff_ * (targetActive_ - activeGain_);

      float monoDry = 0.5f * (dryL + dryR);
      inMeterEnv_ += meterSmoothCoeff_ * (std::abs(monoDry) - inMeterEnv_);

      float drivenMono = monoDry * driveLinear_;
      float drivenL = dryL * driveLinear_;
      float drivenR = dryR * driveLinear_;

      // 1. Cortical Latent Encoding from driven input
      CorticalFrame cortex =
          encoder_.processSample(drivenMono, model_, reactivity_, userLatents_);
      lastCortex = cortex;

      // 2. Left / Right Glottal & Carrier Excitation (Auto YIN / 8-Voice MIDI Poly / Fixed + Semis/Cents)
      ExcitationSignals excL = exciterL_.processSample(
          drivenL, cortex, model_, sourceMorph_, consonantCrisp_, userLatents_[4],
          pitchMode_, pitchSemitones_, pitchCents_);
      ExcitationSignals excR =
          hasRight
              ? exciterR_.processSample(
                    drivenR, cortex, model_, sourceMorph_, consonantCrisp_,
                    userLatents_[4], pitchMode_, pitchSemitones_, pitchCents_)
              : excL;
      lastVoiced = excL.voicedAmount;

      // 3. Vocal Tract Waveguide + Klatt Formant Decoding (CC11 Expression subtly opens/closes jaw F1)
      CorticalFrame exprCortex = cortex;
      float exprNorm = exciterL_.getExpressionSmoothed();
      exprCortex.latents[0] = std::clamp(exprCortex.latents[0] - 0.85f * (1.0f - exprNorm), -3.0f, 3.0f);

      float wetL = tractL_.processSample(excL, exprCortex, model_, formantShift_,
                                         ecoMode_, detuneL);
      float wetR = hasRight
                       ? tractR_.processSample(excR, exprCortex, model_,
                                               formantShift_, ecoMode_, detuneR)
                       : wetL;

      // Apply fractional Haas binaural lip-radiation micro-delay on Right
      // channel when stereoWidth_ > 0
      if (hasRight && haasBufSize > 4 && stereoWidth_ > 0.01f) {
        haasBufferR_[static_cast<size_t>(haasWriteIdx_)] = wetR;
        float readPos = static_cast<float>(haasWriteIdx_) - haasSamples;
        if (readPos < 0.0f)
          readPos += static_cast<float>(haasBufSize);
        int idx0 = static_cast<int>(readPos) % haasBufSize;
        int idx1 = (idx0 + 1) % haasBufSize;
        float frac = readPos - std::floor(readPos);
        wetR = haasBufferR_[static_cast<size_t>(idx0)] * (1.0f - frac) +
               haasBufferR_[static_cast<size_t>(idx1)] * frac;
        haasWriteIdx_ = (haasWriteIdx_ + 1) % haasBufSize;
      }

      // 4. Component-level internal calibration + drive makeup + transparent
      // peak safety above -2 dBFS
      float compGain = model_.internalCalibrationScalar * driveMakeup_;
      auto softCeiling = [](float x) -> float {
        float ax = std::abs(x);
        if (ax <= 0.62f)
          return x;
        float sign = (x >= 0.0f) ? 1.0f : -1.0f;
        return sign * (0.62f + 0.28f * std::tanh((ax - 0.62f) / 0.28f));
      };
      wetL = softCeiling(wetL * compGain);
      wetR = softCeiling(wetR * compGain);

      // Equal-power Dry-Wet blend + post-sum transparent peak ceiling (-0.8
      // dBFS)
      const float dryGain =
          std::cos(dryWetMix_ * static_cast<float>(M_PI) * 0.5f);
      const float wetGain =
          std::sin(dryWetMix_ * static_cast<float>(M_PI) * 0.5f);
      float processedL =
          softCeiling(dryGain * dryL + wetGain * wetL) * masterTrimLin_;
      float processedR =
          softCeiling(dryGain * dryR + wetGain * wetR) * masterTrimLin_;

      float finalL = (1.0f - activeGain_) * dryL + activeGain_ * processedL;
      float finalR = (1.0f - activeGain_) * dryR + activeGain_ * processedR;

      outMeterEnv_ +=
          meterSmoothCoeff_ *
          (0.5f * (std::abs(finalL) + std::abs(finalR)) - outMeterEnv_);

      left[i] = finalL;
      if (hasRight)
        right[i] = finalR;
    }

    // Publish telemetry snapshot for 60 Hz UI visualizer
    telemetry_.latents = lastCortex.latents;
    telemetry_.tractAreas = tractL_.getAreas();
    telemetry_.jawOpen = tractL_.getJawOpen();
    telemetry_.tongueFront = tractL_.getTongueFront();
    telemetry_.lipRounding = tractL_.getLipRounding();
    telemetry_.velumOpen = tractL_.getVelumOpen();
    telemetry_.effectiveTractCm = tractL_.getEffectiveTractCm();
    telemetry_.inputRms = inMeterEnv_;
    telemetry_.outputRms = outMeterEnv_;
    telemetry_.voicedRatio = lastVoiced;
    telemetry_.trackedPitchHz = lastCortex.trackedPitchHz;
    telemetry_.pitchConfidence = lastCortex.pitchConfidence;
    telemetry_.activeMidiVoices = exciterL_.getActiveMidiVoiceCount();
  }

  const BrocaTelemetry &getTelemetry() const { return telemetry_; }

private:
  double fs_ = 44100.0;
  BrocaModel model_;

  CorticalEncoder encoder_;
  GlottalExciter exciterL_;
  GlottalExciter exciterR_;
  VocalTractWaveguide tractL_;
  VocalTractWaveguide tractR_;

  std::vector<float> haasBufferR_;
  int haasWriteIdx_ = 0;

  float driveDb_ = 0.0f;
  float driveLinear_ = 1.0f;
  float driveMakeup_ = 1.0f;
  float reactivity_ = 1.0f;
  float sourceMorph_ = 0.55f;
  float consonantCrisp_ = 0.8f;
  float formantShift_ = 0.0f;
  float stereoWidth_ = 0.45f;
  std::array<float, 8> userLatents_ = {0.0f};
  bool ecoMode_ = false;
  float targetActive_ = 1.0f;
  float activeGain_ = 1.0f;
  float bypassSlewCoeff_ = 0.01f;
  float dryWetMix_ = 1.0f;
  float masterTrimLin_ = 1.0f;
  PitchMode pitchMode_ = PitchMode::AutoYinOrMidi;
  float pitchSemitones_ = 0.0f;
  float pitchCents_ = 0.0f;

  float inMeterEnv_ = 0.0f;
  float outMeterEnv_ = 0.0f;
  float meterSmoothCoeff_ = 0.001f;

  BrocaTelemetry telemetry_;
};

} // namespace BrocaDSP
