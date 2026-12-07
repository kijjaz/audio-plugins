#pragma once

#include "BrocaModel.h"
#include "YinPitchTracker.h"
#include <algorithm>
#include <array>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace BrocaDSP {

struct CorticalFrame {
  std::array<float, 8> latents = {0.0f, 0.0f, 0.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f};
  float inputEnvelope = 0.0f;
  float onsetTransient = 0.0f;
  float unvoicedRatio = 0.0f;
  float trackedPitchHz = 132.0f;
  float pitchConfidence =
      0.0f; // 0 = unpitched drums/noise, 1 = locked musical pitch (YIN)
  float phraseInflection = 0.0f; // Conversational pitch arc (auto-suppressed
                                 // when pitchConfidence -> 1)
  float syllableGate = 1.0f;
};

/**
 * Sample-rate invariant Zero-Delay Feedback (TPT) SVF helper.
 */
struct TptSvf {
  float ic1eq = 0.0f;
  float ic2eq = 0.0f;
  float g = 0.01f;
  float k = 1.0f;
  float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;

  void reset() {
    ic1eq = 0.0f;
    ic2eq = 0.0f;
  }

  void setCoeffs(float cutoffHz, float qVal, double fs) {
    float nyqSafe = static_cast<float>(0.46 * fs);
    float fc = std::clamp(cutoffHz, 20.0f, std::min(19500.0f, nyqSafe));
    float q = std::clamp(qVal, 0.35f, 24.0f);
    g = std::tan(static_cast<float>(M_PI) * fc / static_cast<float>(fs));
    k = 1.0f / q;
    a1 = 1.0f / (1.0f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
  }

  inline void process(float v0, float &lp, float &bp, float &hp) {
    float v3 = v0 - ic2eq;
    float v1 = a1 * ic1eq + a2 * v3;
    float v2 = ic2eq + a2 * ic1eq + a3 * v3;
    ic1eq = 2.0f * v1 - ic1eq;
    ic2eq = 2.0f * v2 - ic2eq;
    lp = v2;
    bp = v1;
    hp = v0 - k * v1 - v2;
  }
};

/**
 * CorticalEncoder models the auditory-to-Broca dorsal stream:
 *  - 6-Band ERB Cochlear Filterbank
 *  - Onset Flux, Syllabic Coarticulation Trajectory (consonant locus ->
 * diphthong vowel targets), and Prosodic Intonation Arc
 *  - Sample-rate-invariant Schmitt-Trigger Fundamental Pitch Tracker (f0)
 */
class CorticalEncoder {
public:
  CorticalEncoder() {
    setSampleRate(44100.0);
    reset();
  }

  void setSampleRate(double sampleRate) {
    fs_ = (sampleRate > 8000.0) ? sampleRate : 44100.0;

    constexpr std::array<float, 6> kCentersHz = {180.0f,  480.0f,  1150.0f,
                                                 2350.0f, 4100.0f, 6400.0f};
    constexpr std::array<float, 6> kQs = {1.6f, 2.0f, 2.2f, 2.4f, 2.4f, 2.0f};
    for (size_t b = 0; b < 6; ++b)
      erbBands_[b].setCoeffs(kCentersHz[b], kQs[b], fs_);

    inputBandlimitLpf_.setCoeffs(11500.0f, 0.707f, fs_);
    yinTracker_.setSampleRate(fs_);

    envFastCoeff_ = onePoleCoeff(0.0050);    // 5 ms fast attack
    envSlowCoeff_ = onePoleCoeff(0.0550);    // 55 ms syllable envelope
    bandSmoothCoeff_ = onePoleCoeff(0.0220); // 22 ms cochlear integration
    jawSlewCoeff_ = onePoleCoeff(
        0.0480); // 48 ms realistic jaw/tongue coarticulation inertia
    fastArticCoeff_ = onePoleCoeff(0.0150); // 15 ms consonant/lip reflex
    locusDecayCoeff_ =
        onePoleCoeff(0.0420); // 42 ms consonant-to-vowel locus transition
  }

  void reset() {
    for (auto &b : erbBands_)
      b.reset();
    inputBandlimitLpf_.reset();
    yinTracker_.reset();
    bandEnv_.fill(0.0f);
    smoothedLatents_.fill(0.0f);
    frozenLatents_.fill(0.0f);
    fastTotalEnv_ = 0.0f;
    slowTotalEnv_ = 0.0f;
    onsetArmed_ = true;
    smoothedPitchHz_ = 132.0f;
    thetaPhase_ = 0.0f;
    coarticPhase_ = 0.0f;
    syllableIdx_ = 0;
    locusEnv_ = 0.0f;
    phraseArc_ = 0.0f;
  }

  void setFreeze(bool freeze) {
    if (freeze && !freeze_)
      frozenLatents_ = smoothedLatents_;
    freeze_ = freeze;
  }

  CorticalFrame processSample(float monoIn, const BrocaModel &model,
                              float reactivity,
                              const std::array<float, 8> &userLatentBias) {
    if (!std::isfinite(monoIn))
      monoIn = 0.0f;

    float inLp, inBp, inHp;
    inputBandlimitLpf_.process(monoIn, inLp, inBp, inHp);
    monoIn = inLp;

    float absIn = std::abs(monoIn);
    fastTotalEnv_ += envFastCoeff_ * (absIn - fastTotalEnv_);
    slowTotalEnv_ += envSlowCoeff_ * (absIn - slowTotalEnv_);

    // 1. Cochlear ERB Filterbank Energies
    float totalBandEnergy = 1e-5f;
    for (size_t b = 0; b < 6; ++b) {
      float lp, bp, hp;
      erbBands_[b].process(monoIn, lp, bp, hp);
      float e = std::abs(bp);
      bandEnv_[b] += bandSmoothCoeff_ * (e - bandEnv_[b]);
      totalBandEnergy += bandEnv_[b];
    }

    std::array<float, 8> features = {0.0f};
    for (size_t b = 0; b < 6; ++b) {
      float normShare = (bandEnv_[b] / totalBandEnergy) * 6.0f;
      features[b] = std::clamp((normShare - 0.85f) * 1.5f, -2.2f, 2.5f);
    }

    // Feature 6: Onset Transient Flux & Cortical Syllable Stepping
    float flux = std::max(0.0f, fastTotalEnv_ - slowTotalEnv_) /
                 (slowTotalEnv_ + 0.018f);
    float onsetTransient = std::clamp(flux * 0.90f, 0.0f, 2.0f);
    features[6] = onsetTransient * 1.3f - 0.20f;

    // Schmitt-trigger syllable boundary detector (steps vowel/consonant
    // coarticulation on every beat/phrase hit)
    if (onsetTransient < 0.12f)
      onsetArmed_ = true;
    else if (onsetArmed_ && onsetTransient > 0.26f && fastTotalEnv_ > 0.010f) {
      onsetArmed_ = false;
      syllableIdx_ = (syllableIdx_ + 1) & 7;
      locusEnv_ = 0.90f; // Consonant locus -> vowel glide envelope
      phraseArc_ =
          1.8f; // Natural +1.8 semitone stressed syllable pitch inflection
    }
    locusEnv_ += locusDecayCoeff_ * (0.0f - locusEnv_);
    phraseArc_ += (locusDecayCoeff_ * 0.35f) * (-0.9f - phraseArc_);

    // Slow continuous diphthong drift (~1.1 Hz) so sustained chords/notes
    // gently breathe across vowels
    coarticPhase_ += 0.85f / static_cast<float>(fs_);
    if (coarticPhase_ >= 1.0f)
      coarticPhase_ -= 1.0f;
    float diphthongX =
        0.75f * std::sin(2.0f * static_cast<float>(M_PI) * coarticPhase_);
    float diphthongY =
        0.65f *
        std::cos(2.0f * static_cast<float>(M_PI) * coarticPhase_ * 0.5f + 0.6f);

    // 8 balanced IPA syllable attractors spanning bright front (/i/, /e/,
    // /ae/), open (/a/), and round (/o/, /u/)
    static constexpr float kSyllableZ0[8] = {
        1.55f, -0.95f, 0.85f, -1.25f, 1.35f, 0.35f, -0.80f, 1.10f}; // Jaw
    static constexpr float kSyllableZ1[8] = {
        0.25f,  1.65f, 1.35f, -1.30f,
        -0.65f, 1.45f, 1.70f, -1.05f}; // Tongue (more front clarity!)
    static constexpr float kSyllableZ2[8] = {-0.45f, -0.75f, -0.55f,
                                             1.15f,  0.45f,  -0.40f,
                                             -0.70f, 0.85f}; // Lip/Nasal

    // Feature 7: Real-Time YIN Pitch & Periodicity Confidence Tracker (49 Hz G1
    // .. 1102 Hz C#6)
    const auto yin = yinTracker_.processSample(monoIn, model.basePitchHz);
    smoothedPitchHz_ = yin.pitchHz;

    float pitchOctaveDev = std::log2(std::max(48.0f, smoothedPitchHz_) /
                                     std::max(48.0f, model.basePitchHz));
    features[7] = std::clamp(pitchOctaveDev * 1.15f, -2.2f, 2.2f);

    // Unvoiced / fricative ratio (also informed by YIN aperiodicity when high
    // bands dominate)
    float highEnergy =
        bandEnv_[3] * 0.45f + bandEnv_[4] * 1.15f + bandEnv_[5] * 1.55f;
    float lowEnergy = bandEnv_[0] * 1.45f + bandEnv_[1] * 1.10f + 0.0015f;
    float spectralUnvoiced = std::clamp((highEnergy - 0.65f * lowEnergy) /
                                            (highEnergy + lowEnergy + 0.002f),
                                        0.0f, 1.0f);
    // If YIN has strong periodic lock (> 0.75), protect voiced pitch from false
    // unvoiced abduction on bright leads!
    float periodicGuard =
        std::clamp((yin.confidence - 0.55f) / 0.35f, 0.0f, 0.85f);
    float unvoicedRatio = spectralUnvoiced * (1.0f - periodicGuard);

    float activityGate = std::clamp(fastTotalEnv_ * 30.0f, 0.0f, 1.0f);
    float reactGain = reactivity * activityGate;

    // 2. Cortical 8x8 Neural Projection + Syllabic Coarticulation + User Bias
    if (!freeze_) {
      for (size_t i = 0; i < 8; ++i) {
        float sum = model.encoderBias[i] + userLatentBias[i];
        float acousticDrive = 0.0f;
        for (size_t j = 0; j < 8; ++j)
          acousticDrive += model.encoderWeights[i][j] * features[j];

        // Blend cortical syllabic coarticulation & consonant locus transitions
        // into Jaw (0), Tongue (1), Lip (2)
        float coartic = 0.0f;
        if (i == 0) {
          // Jaw briefly closes at consonant locus (locusEnv_), then opens into
          // syllable vowel + diphthong
          coartic = (1.0f - locusEnv_) *
                        (0.75f * kSyllableZ0[syllableIdx_] + diphthongY) -
                    1.15f * locusEnv_;
        } else if (i == 1) {
          // Alveolar locus pulls tongue toward front-mid (+0.7) at attack, then
          // glides to target vowel
          coartic = (1.0f - locusEnv_) *
                        (0.80f * kSyllableZ1[syllableIdx_] + diphthongX) +
                    0.70f * locusEnv_;
        } else if (i == 2) {
          coartic = 0.65f * kSyllableZ2[syllableIdx_];
        }

        float targetZ =
            3.0f * std::tanh((sum + reactGain * (0.72f * acousticDrive +
                                                 0.68f * coartic)) /
                             2.4f);
        float slew = (i <= 2) ? jawSlewCoeff_ : fastArticCoeff_;
        smoothedLatents_[i] += slew * (targetZ - smoothedLatents_[i]);
      }
    } else {
      for (size_t i = 0; i < 8; ++i) {
        float targetZ = std::clamp(
            frozenLatents_[i] + userLatentBias[i] * 0.65f, -3.0f, 3.0f);
        smoothedLatents_[i] += jawSlewCoeff_ * (targetZ - smoothedLatents_[i]);
      }
    }

    // 3. Broca Cortical Theta Syllable Rhythm (z7 > 0.15 engages rhythmic
    // syllable envelope)
    float z7 = smoothedLatents_[7];
    float syllableGate = 1.0f;
    if (z7 > 0.15f) {
      float rateHz = 2.2f + 2.2f * z7;
      thetaPhase_ += rateHz / static_cast<float>(fs_);
      if (thetaPhase_ >= 1.0f)
        thetaPhase_ -= 1.0f;

      float modDepth = std::clamp((z7 - 0.15f) / 2.85f, 0.0f, 0.85f);
      float wave =
          0.5f + 0.5f * std::sin(2.0f * static_cast<float>(M_PI) * thetaPhase_);
      syllableGate = (1.0f - modDepth) + modDepth * (wave * wave);
    }

    CorticalFrame out;
    out.latents = smoothedLatents_;
    if (z7 > 0.15f)
      out.latents[0] = std::clamp(out.latents[0] + (syllableGate - 0.5f) * 1.2f,
                                  -3.0f, 3.0f);

    out.inputEnvelope = fastTotalEnv_;
    out.onsetTransient = onsetTransient;
    out.unvoicedRatio = unvoicedRatio;
    out.trackedPitchHz = smoothedPitchHz_;
    out.pitchConfidence = yin.confidence;
    // Suppress conversational speech pitch drift when locked onto a musical
    // melody!
    float freeSpeechWeight =
        std::clamp((0.72f - yin.confidence) / 0.42f, 0.0f, 1.0f);
    out.phraseInflection = phraseArc_ * activityGate * freeSpeechWeight;
    out.syllableGate = syllableGate;
    return out;
  }

private:
  float onePoleCoeff(double tauSeconds) const {
    return static_cast<float>(1.0 -
                              std::exp(-1.0 / std::max(1.0, tauSeconds * fs_)));
  }

  double fs_ = 44100.0;
  bool freeze_ = false;

  std::array<TptSvf, 6> erbBands_;
  TptSvf inputBandlimitLpf_;
  YinPitchTracker yinTracker_;

  std::array<float, 6> bandEnv_ = {0.0f};
  std::array<float, 8> smoothedLatents_ = {0.0f};
  std::array<float, 8> frozenLatents_ = {0.0f};

  float fastTotalEnv_ = 0.0f;
  float slowTotalEnv_ = 0.0f;
  float envFastCoeff_ = 0.01f;
  float envSlowCoeff_ = 0.001f;
  float bandSmoothCoeff_ = 0.005f;
  float jawSlewCoeff_ = 0.001f;
  float fastArticCoeff_ = 0.004f;
  float locusDecayCoeff_ = 0.001f;

  bool onsetArmed_ = true;
  float smoothedPitchHz_ = 132.0f;
  float thetaPhase_ = 0.0f;
  float coarticPhase_ = 0.0f;
  int syllableIdx_ = 0;
  float locusEnv_ = 0.0f;
  float phraseArc_ = 0.0f;
};

} // namespace BrocaDSP
