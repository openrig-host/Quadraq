#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cmath>

#include "QuadraSlotConfig.h"
#include "Synth/dsp/SynthEq3Band.h"
#include "Synth/dsp/JunoChorus.h"
#include "Synth/dsp/PingPongDelay.h"
#include "LushReverb.h"

namespace quadra {

// Lightweight per-slot one-pole HPF/LPF + analog warmth/width helper (zero alloc).
struct FxToneHelper {
  float hpfL = 0.0f, hpfR = 0.0f;
  float hpfPrevInL = 0.0f, hpfPrevInR = 0.0f;
  float lpfL = 0.0f, lpfR = 0.0f;
  double sr = 44100.0;

  void prepare(double sampleRate) noexcept {
    sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
    reset();
  }

  void reset() noexcept {
    hpfL = hpfR = hpfPrevInL = hpfPrevInR = lpfL = lpfR = 0.0f;
  }

  void applyHpf(float *left, float *right, int n, float cutoffHz) noexcept {
    if (cutoffHz <= 22.0f || n <= 0)
      return;
    const float fc = juce::jlimit(20.0f, static_cast<float>(sr) * 0.4f, cutoffHz);
    const float rc = 1.0f / (juce::MathConstants<float>::twoPi * fc);
    const float dt = 1.0f / static_cast<float>(sr);
    const float a = rc / (rc + dt);
    for (int s = 0; s < n; ++s) {
      const float inL = left[s];
      const float inR = right[s];
      hpfL = a * (hpfL + inL - hpfPrevInL);
      hpfR = a * (hpfR + inR - hpfPrevInR);
      hpfPrevInL = inL;
      hpfPrevInR = inR;
      left[s] = hpfL;
      right[s] = hpfR;
    }
  }

  void applyLpf(float *left, float *right, int n, float cutoffHz) noexcept {
    if (cutoffHz >= 17500.0f || n <= 0)
      return;
    const float fc = juce::jlimit(200.0f, static_cast<float>(sr) * 0.42f, cutoffHz);
    const float c = std::exp(-juce::MathConstants<float>::twoPi * fc /
                             static_cast<float>(sr));
    for (int s = 0; s < n; ++s) {
      lpfL = c * lpfL + (1.0f - c) * left[s];
      lpfR = c * lpfR + (1.0f - c) * right[s];
      left[s] = lpfL;
      right[s] = lpfR;
    }
  }

  static void applyWidth(float *left, float *right, int n, float width) noexcept {
    if (std::fabs(width - 1.0f) < 0.01f || n <= 0)
      return;
    const float w = juce::jlimit(0.0f, 1.5f, width);
    for (int s = 0; s < n; ++s) {
      const float mid = 0.5f * (left[s] + right[s]);
      const float side = 0.5f * (left[s] - right[s]) * w;
      left[s] = mid + side;
      right[s] = mid - side;
    }
  }

  static void applyWarmth(float *left, float *right, int n, float amt) noexcept {
    if (amt <= 0.005f || n <= 0)
      return;
    const float k = 1.0f + 4.5f * juce::jlimit(0.0f, 1.0f, amt);
    const float norm = 1.0f / std::tanh(k);
    for (int s = 0; s < n; ++s) {
      left[s] = std::tanh(k * left[s]) * norm;
      right[s] = std::tanh(k * right[s]) * norm;
    }
  }
};

// ---------------------------------------------------------------------------
// QuadraBusComp - stereo-linked glue/tube compressor with GR history trace.
// ---------------------------------------------------------------------------
class QuadraBusComp {
public:
  static constexpr int kHistoryLen = 48;

  void prepare(double newSampleRate) noexcept {
    sampleRate = newSampleRate > 1000.0 ? newSampleRate : 44100.0;
    reset();
  }

  void reset() noexcept {
    envelope = 0.0f;
    smoothedGain = 1.0f;
    scPrevInL = scPrevInR = scHpfL = scHpfR = 0.0f;
    resetMeters();
  }

  void resetMeters() noexcept {
    lastGrDb.store(0.0f, std::memory_order_relaxed);
    lastOutPeak.store(0.0f, std::memory_order_relaxed);
    for (auto &v : grHistory)
      v.store(0.0f, std::memory_order_relaxed);
  }

  float getGainReductionDb() const noexcept {
    return lastGrDb.load(std::memory_order_relaxed);
  }

  float getOutPeak() const noexcept {
    return lastOutPeak.load(std::memory_order_relaxed);
  }

  float getGrHistoryAt(int ageFromOldest) const noexcept {
    const int wp = grWriteIdx.load(std::memory_order_relaxed);
    const int idx = (wp + ageFromOldest) % kHistoryLen;
    return grHistory[static_cast<size_t>(idx)].load(std::memory_order_relaxed);
  }

  void process(float *left, float *right, int numSamples,
               float amount, float ratioNorm, float makeupDb) noexcept {
    processExtended(left, right, numSamples, amount, ratioNorm, makeupDb,
                    10.0f, 150.0f, 1.0f, false, false);
  }

  void processExtended(float *left, float *right, int numSamples,
                       float amount, float ratioNorm, float makeupDb,
                       float attackMs, float releaseMs, float mix,
                       bool scHpfOn, bool tubeOn) noexcept {
    if (amount <= 0.001f || numSamples <= 0) {
      lastGrDb.store(0.0f, std::memory_order_relaxed);
      float pk = 0.0f;
      for (int s = 0; s < numSamples; ++s)
        pk = juce::jmax(pk, std::fabs(left[s]), std::fabs(right[s]));
      lastOutPeak.store(pk, std::memory_order_relaxed);
      return;
    }

    const float thresholdDb = -6.0f - 36.0f * juce::jlimit(0.0f, 1.0f, amount);
    const float thresholdLin = juce::Decibels::decibelsToGain(thresholdDb, -100.0f);
    const float ratio = 1.5f + 6.5f * juce::jlimit(0.0f, 1.0f, ratioNorm);
    const float makeupLin = juce::Decibels::decibelsToGain(juce::jlimit(0.0f, 12.0f, makeupDb));
    const float atkSec = juce::jlimit(0.001f, 0.120f, attackMs * 0.001f);
    const float relSec = juce::jlimit(0.025f, 0.800f, releaseMs * 0.001f);
    const float attackCoeff = std::exp(-1.0f / (atkSec * static_cast<float>(sampleRate)));
    const float releaseCoeff = std::exp(-1.0f / (relSec * static_cast<float>(sampleRate)));
    const float wetMix = juce::jlimit(0.0f, 1.0f, mix);
    const float dryMix = 1.0f - wetMix;

    const float scRc = 1.0f / (juce::MathConstants<float>::twoPi * 120.0f);
    const float scDt = 1.0f / static_cast<float>(sampleRate);
    const float scA = scRc / (scRc + scDt);

    float minGain = 1.0f;
    float outPk = 0.0f;
    for (int s = 0; s < numSamples; ++s) {
      float detL = left[s];
      float detR = right[s];
      if (scHpfOn) {
        scHpfL = scA * (scHpfL + detL - scPrevInL);
        scHpfR = scA * (scHpfR + detR - scPrevInR);
        scPrevInL = detL;
        scPrevInR = detR;
        detL = scHpfL;
        detR = scHpfR;
      }
      const float peak = juce::jmax(std::fabs(detL), std::fabs(detR));
      const float coeff = (peak > envelope) ? attackCoeff : releaseCoeff;
      envelope = coeff * envelope + (1.0f - coeff) * peak;

      float targetGain = 1.0f;
      if (envelope > thresholdLin && envelope > 1.0e-9f) {
        const float overDb = juce::Decibels::gainToDecibels(envelope, -100.0f) - thresholdDb;
        if (overDb > 0.0f)
          targetGain = juce::Decibels::decibelsToGain(-overDb * (1.0f - 1.0f / ratio), -100.0f);
      }

      const float gCoeff = (targetGain < smoothedGain) ? 0.35f : 0.002f;
      smoothedGain += (targetGain - smoothedGain) * gCoeff;
      minGain = juce::jmin(minGain, smoothedGain);

      float wetL = left[s] * smoothedGain * makeupLin;
      float wetR = right[s] * smoothedGain * makeupLin;
      if (tubeOn) {
        constexpr float k = 2.0f;
        const float norm = 1.0f / std::tanh(k);
        wetL = std::tanh(k * wetL) * norm;
        wetR = std::tanh(k * wetR) * norm;
      }
      left[s] = dryMix * left[s] + wetMix * wetL;
      right[s] = dryMix * right[s] + wetMix * wetR;
      outPk = juce::jmax(outPk, std::fabs(left[s]), std::fabs(right[s]));
    }

    const float grDb = (minGain < 0.9999f)
                           ? juce::jlimit(-24.0f, 0.0f,
                                          juce::Decibels::gainToDecibels(minGain, -24.0f))
                           : 0.0f;
    lastGrDb.store(grDb, std::memory_order_relaxed);
    lastOutPeak.store(outPk, std::memory_order_relaxed);
    const int wp = grWriteIdx.load(std::memory_order_relaxed);
    grHistory[static_cast<size_t>(wp)].store(grDb, std::memory_order_relaxed);
    grWriteIdx.store((wp + 1) % kHistoryLen, std::memory_order_relaxed);
  }

private:
  double sampleRate = 44100.0;
  float envelope = 0.0f;
  float smoothedGain = 1.0f;
  float scPrevInL = 0.0f, scPrevInR = 0.0f, scHpfL = 0.0f, scHpfR = 0.0f;
  std::atomic<float> lastGrDb{0.0f};
  std::atomic<float> lastOutPeak{0.0f};
  std::array<std::atomic<float>, kHistoryLen> grHistory{};
  std::atomic<int> grWriteIdx{0};
};

// ---------------------------------------------------------------------------
// QuadraTubeDrive - warm 2x-oversampled triode/pentode saturation.
// ---------------------------------------------------------------------------
class QuadraTubeDrive {
public:
  void prepare(double newSampleRate) noexcept {
    sampleRate = newSampleRate > 1000.0 ? newSampleRate : 44100.0;
    reset();
  }

  void reset() noexcept {
    lpL = lpR = prevL = prevR = 0.0f;
    lastDriveLevel.store(0.0f, std::memory_order_relaxed);
  }

  float getDriveLevel() const noexcept {
    return lastDriveLevel.load(std::memory_order_relaxed);
  }

  void process(float *left, float *right, int numSamples,
               float drive, float tone, float mix,
               bool pentode = false, float trimDb = 0.0f) noexcept {
    mix = juce::jlimit(0.0f, 1.0f, mix);
    drive = juce::jlimit(0.0f, 1.0f, drive);
    if (numSamples <= 0 || (mix <= 0.001f && drive <= 0.001f)) {
      lastDriveLevel.store(0.0f, std::memory_order_relaxed);
      return;
    }

    const float k = 1.0f + (pentode ? 22.0f : 15.0f) * drive * drive;
    const float norm = 1.0f / std::tanh(k);
    const float cutoffHz = 2000.0f + 16000.0f * juce::jlimit(0.0f, 1.0f, tone);
    const float lpCoeff = std::exp(-2.0f * juce::MathConstants<float>::pi * cutoffHz /
                                   static_cast<float>(sampleRate));
    const float dryGain = 1.0f - mix;
    const float trimLin = juce::Decibels::decibelsToGain(juce::jlimit(-12.0f, 12.0f, trimDb));

    float blockPeak = 0.0f;
    for (int s = 0; s < numSamples; ++s) {
      const float inL = left[s];
      const float inR = right[s];
      blockPeak = juce::jmax(blockPeak, std::fabs(inL), std::fabs(inR));
      const float midL = 0.5f * (inL + prevL);
      const float midR = 0.5f * (inR + prevR);
      prevL = inL;
      prevR = inR;
      const float bias = pentode ? 0.0f : 0.06f * drive;
      float wetL = 0.5f * (sat(inL + bias, k, norm) + sat(midL + bias, k, norm));
      float wetR = 0.5f * (sat(inR + bias, k, norm) + sat(midR + bias, k, norm));
      lpL = lpCoeff * lpL + (1.0f - lpCoeff) * wetL;
      lpR = lpCoeff * lpR + (1.0f - lpCoeff) * wetR;
      left[s] = (dryGain * inL + mix * lpL) * trimLin;
      right[s] = (dryGain * inR + mix * lpR) * trimLin;
    }
    const float driveAmt = juce::jlimit(0.0f, 1.0f, blockPeak * (0.6f + 1.8f * drive));
    lastDriveLevel.store(driveAmt, std::memory_order_relaxed);
  }

private:
  static float sat(float x, float k, float norm) noexcept {
    return std::tanh(k * x) * norm;
  }

  double sampleRate = 44100.0;
  float lpL = 0.0f, lpR = 0.0f;
  float prevL = 0.0f, prevR = 0.0f;
  std::atomic<float> lastDriveLevel{0.0f};
};

// ---------------------------------------------------------------------------
// QuadraPhaser - 6-stage stereo all-pass phaser with quadrature LFO.
// ---------------------------------------------------------------------------
class QuadraPhaser {
public:
  static constexpr int kStages = 6;

  void prepare(double newSampleRate) noexcept {
    sampleRate = newSampleRate > 1000.0 ? newSampleRate : 44100.0;
    reset();
  }

  void reset() noexcept {
    zL.fill(0.0f);
    zR.fill(0.0f);
    fbL = fbR = lfoPhase = 0.0f;
    lfoPhaseOut.store(0.0f, std::memory_order_relaxed);
  }

  float getLfoPhase() const noexcept {
    return lfoPhaseOut.load(std::memory_order_relaxed);
  }

  void process(float *left, float *right, int numSamples,
               float mix, float rateNorm, float depth, float feedback) noexcept {
    mix = juce::jlimit(0.0f, 1.0f, mix);
    depth = juce::jlimit(0.0f, 1.0f, depth);
    feedback = juce::jlimit(-0.85f, 0.85f, feedback);
    if (numSamples <= 0)
      return;

    const float rn = juce::jlimit(0.0f, 1.0f, rateNorm);
    const float rateHz = 0.08f + 3.92f * rn * rn;
    const float phaseInc = rateHz / static_cast<float>(sampleRate);
    constexpr float kMinHz = 220.0f;
    constexpr float kMaxHz = 3200.0f;
    const float logRatio = std::log(kMaxHz / kMinHz);
    const float invSr = 1.0f / static_cast<float>(sampleRate);

    for (int s = 0; s < numSamples; ++s) {
      const float lfoL = 0.5f + 0.5f * std::sin(juce::MathConstants<float>::twoPi * lfoPhase);
      const float lfoR = 0.5f + 0.5f * std::cos(juce::MathConstants<float>::twoPi * lfoPhase);
      lfoPhase += phaseInc;
      if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

      const float fL = kMinHz * std::exp(logRatio * (0.5f + (lfoL - 0.5f) * depth));
      const float fR = kMinHz * std::exp(logRatio * (0.5f + (lfoR - 0.5f) * depth));
      const float tL = std::tan(juce::MathConstants<float>::pi * juce::jlimit(40.0f, static_cast<float>(sampleRate) * 0.42f, fL) * invSr);
      const float tR = std::tan(juce::MathConstants<float>::pi * juce::jlimit(40.0f, static_cast<float>(sampleRate) * 0.42f, fR) * invSr);
      const float aL = (tL - 1.0f) / (tL + 1.0f);
      const float aR = (tR - 1.0f) / (tR + 1.0f);

      const float inL = left[s];
      const float inR = right[s];
      float xL = inL + fbL * feedback;
      float xR = inR + fbR * feedback;
      for (int st = 0; st < kStages; ++st) {
        const float yL = aL * xL + zL[static_cast<size_t>(st)];
        zL[static_cast<size_t>(st)] = xL - aL * yL;
        xL = yL;
        const float yR = aR * xR + zR[static_cast<size_t>(st)];
        zR[static_cast<size_t>(st)] = xR - aR * yR;
        xR = yR;
      }
      fbL = juce::jlimit(-2.0f, 2.0f, xL);
      fbR = juce::jlimit(-2.0f, 2.0f, xR);
      left[s] = inL * (1.0f - mix) + xL * mix;
      right[s] = inR * (1.0f - mix) + xR * mix;
    }
    lfoPhaseOut.store(lfoPhase, std::memory_order_relaxed);
  }

private:
  double sampleRate = 44100.0;
  std::array<float, kStages> zL{}, zR{};
  float fbL = 0.0f, fbR = 0.0f, lfoPhase = 0.0f;
  std::atomic<float> lfoPhaseOut{0.0f};
};

// ---------------------------------------------------------------------------
// QuadraFlanger - stereo modulated comb flanger (zero-alloc ring buffer).
// ---------------------------------------------------------------------------
class QuadraFlanger {
public:
  static constexpr int kBufSize = 2048;
  static constexpr int kBufMask = kBufSize - 1;

  void prepare(double newSampleRate) noexcept {
    sampleRate = newSampleRate > 1000.0 ? newSampleRate : 44100.0;
    reset();
  }

  void reset() noexcept {
    bufL.fill(0.0f);
    bufR.fill(0.0f);
    writePos = 0;
    lfoPhase = 0.0f;
    lfoPhaseOut.store(0.0f, std::memory_order_relaxed);
  }

  float getLfoPhase() const noexcept {
    return lfoPhaseOut.load(std::memory_order_relaxed);
  }

  void process(float *left, float *right, int numSamples,
               float mix, float rateNorm, float depth, float feedback) noexcept {
    mix = juce::jlimit(0.0f, 1.0f, mix);
    depth = juce::jlimit(0.0f, 1.0f, depth);
    feedback = juce::jlimit(-0.85f, 0.85f, feedback);
    if (numSamples <= 0)
      return;

    const float rn = juce::jlimit(0.0f, 1.0f, rateNorm);
    const float rateHz = 0.05f + 2.95f * rn * rn;
    const float phaseInc = rateHz / static_cast<float>(sampleRate);
    const float minSamples = static_cast<float>(sampleRate) * 0.0005f;
    const float maxSamples = juce::jmin(static_cast<float>(kBufSize - 4),
                                        static_cast<float>(sampleRate) * 0.0090f);
    const float span = maxSamples - minSamples;

    for (int s = 0; s < numSamples; ++s) {
      const float lfoL = 0.5f + 0.5f * std::sin(juce::MathConstants<float>::twoPi * lfoPhase);
      const float lfoR = 0.5f + 0.5f * std::cos(juce::MathConstants<float>::twoPi * lfoPhase);
      lfoPhase += phaseInc;
      if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

      const float wetL = readLinear(bufL, writePos, minSamples + span * (0.5f + (lfoL - 0.5f) * depth));
      const float wetR = readLinear(bufR, writePos, minSamples + span * (0.5f + (lfoR - 0.5f) * depth));
      const float inL = left[s];
      const float inR = right[s];
      bufL[static_cast<size_t>(writePos)] = juce::jlimit(-2.0f, 2.0f, inL + wetL * feedback);
      bufR[static_cast<size_t>(writePos)] = juce::jlimit(-2.0f, 2.0f, inR + wetR * feedback);
      writePos = (writePos + 1) & kBufMask;
      left[s] = inL * (1.0f - mix) + wetL * mix;
      right[s] = inR * (1.0f - mix) + wetR * mix;
    }
    lfoPhaseOut.store(lfoPhase, std::memory_order_relaxed);
  }

private:
  static float readLinear(const std::array<float, kBufSize> &buf,
                          int wp, float delaySamples) noexcept {
    float rp = static_cast<float>(wp) - delaySamples;
    while (rp < 0.0f) rp += static_cast<float>(kBufSize);
    const int i0 = static_cast<int>(rp) & kBufMask;
    const int i1 = (i0 + 1) & kBufMask;
    const float frac = rp - std::floor(rp);
    return buf[static_cast<size_t>(i0)] * (1.0f - frac) +
           buf[static_cast<size_t>(i1)] * frac;
  }

  double sampleRate = 44100.0;
  std::array<float, kBufSize> bufL{}, bufR{};
  int writePos = 0;
  float lfoPhase = 0.0f;
  std::atomic<float> lfoPhaseOut{0.0f};
};

// ---------------------------------------------------------------------------
// FxModuleSlot - 10-param serial module slot (p0..p3 legacy-compatible).
// ---------------------------------------------------------------------------
struct FxModuleSlot {
  static constexpr int kNumParams = 10;

  std::atomic<int> type{static_cast<int>(FxModuleType::Empty)};
  std::atomic<bool> bypass{false};
  std::atomic<bool> solo{false};
  std::atomic<float> p0{0.0f};
  std::atomic<float> p1{0.0f};
  std::atomic<float> p2{0.0f};
  std::atomic<float> p3{0.0f};
  std::atomic<float> p4{0.0f};
  std::atomic<float> p5{0.0f};
  std::atomic<float> p6{0.0f};
  std::atomic<float> p7{0.0f};
  std::atomic<float> p8{0.0f};
  std::atomic<float> p9{0.0f};

  std::atomic<float> inPeak{0.0f};
  std::atomic<float> outPeak{0.0f};

  float getParam(int i) const noexcept {
    switch (i) {
      case 0: return p0.load(std::memory_order_relaxed);
      case 1: return p1.load(std::memory_order_relaxed);
      case 2: return p2.load(std::memory_order_relaxed);
      case 3: return p3.load(std::memory_order_relaxed);
      case 4: return p4.load(std::memory_order_relaxed);
      case 5: return p5.load(std::memory_order_relaxed);
      case 6: return p6.load(std::memory_order_relaxed);
      case 7: return p7.load(std::memory_order_relaxed);
      case 8: return p8.load(std::memory_order_relaxed);
      case 9: return p9.load(std::memory_order_relaxed);
      default: return 0.0f;
    }
  }

  void setParam(int i, float v) noexcept {
    switch (i) {
      case 0: p0.store(v, std::memory_order_release); break;
      case 1: p1.store(v, std::memory_order_release); break;
      case 2: p2.store(v, std::memory_order_release); break;
      case 3: p3.store(v, std::memory_order_release); break;
      case 4: p4.store(v, std::memory_order_release); break;
      case 5: p5.store(v, std::memory_order_release); break;
      case 6: p6.store(v, std::memory_order_release); break;
      case 7: p7.store(v, std::memory_order_release); break;
      case 8: p8.store(v, std::memory_order_release); break;
      case 9: p9.store(v, std::memory_order_release); break;
      default: break;
    }
  }

  FanfareSynth::Dsp::SynthEq3Band eq;
  FanfareSynth::Dsp::SynthEq3Band eqAir; // high-mid & air shelf pair
  FanfareSynth::Dsp::JunoChorus chorus;
  FanfareSynth::Dsp::PingPongDelay delay;
  FanfareDSP::LushReverb reverb;
  QuadraBusComp comp;
  QuadraTubeDrive drive;
  QuadraPhaser phaser;
  QuadraFlanger flanger;
  FxToneHelper tone;
  FanfareSynth::Dsp::OnePoleSmoother chorusMixSmoother;
  FanfareSynth::Dsp::OnePoleSmoother delayMixSmoother;
  float wowPhase = 0.0f;
};

inline std::array<float, 4> fxModuleDefaultParams(FxModuleType type) {
  switch (type) {
    case FxModuleType::Eq3Band:       return {0.0f, 0.0f, 0.0f, 20.0f};
    case FxModuleType::JunoChorus:    return {0.35f, 0.30f, 0.50f, 0.0f};
    case FxModuleType::PingPongDelay: return {0.30f, 375.0f, 0.32f, 1.0f};
    case FxModuleType::LushReverb:    return {0.35f, 0.62f, 0.40f, 0.0f};
    case FxModuleType::BusComp:       return {0.40f, 0.30f, 2.0f, 12.0f};
    case FxModuleType::TubeDrive:     return {0.35f, 0.60f, 0.55f, 0.0f};
    case FxModuleType::Phaser:        return {0.50f, 0.28f, 0.70f, 0.45f};
    case FxModuleType::Flanger:       return {0.45f, 0.22f, 0.65f, 0.50f};
    default:                          return {0.0f, 0.0f, 0.0f, 0.0f};
  }
}

inline std::array<float, 6> fxModuleDefaultExtraParams(FxModuleType type) {
  // Returns defaults for p4..p9.
  switch (type) {
    case FxModuleType::Eq3Band:       return {1000.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    case FxModuleType::JunoChorus:    return {1.0f, 0.18f, 40.0f, 0.0f, 0.0f, 0.0f};
    case FxModuleType::PingPongDelay: return {0.22f, 0.18f, 80.0f, 8500.0f, 1.0f, 0.0f};
    case FxModuleType::LushReverb:    return {60.0f, 12000.0f, 1.0f, 0.0f, 0.0f, 0.0f};
    case FxModuleType::BusComp:       return {180.0f, 1.0f, 0.20f, 0.0f, 0.0f, 0.0f};
    case FxModuleType::TubeDrive:     return {40.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    case FxModuleType::Phaser:        return {1.0f, 0.15f, 40.0f, 0.0f, 0.0f, 0.0f};
    case FxModuleType::Flanger:       return {1.0f, 0.15f, 40.0f, 0.0f, 0.0f, 0.0f};
    default:                          return {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
  }
}

// ---------------------------------------------------------------------------
// QuadraFxRack - ONE modular aux FX rack: 4 serial module slots.
// ---------------------------------------------------------------------------
class QuadraFxRack {
public:
  QuadraFxRack() = default;

  void prepare(double sampleRateHz, int maxBlockSize) {
    sampleRate = sampleRateHz;
    tailBlocksMax = juce::jmax(1, static_cast<int>(3.0 * sampleRateHz /
                                                   juce::jmax(1, maxBlockSize)));
    for (auto &m : modules) {
      m.eq.prepare(sampleRateHz);
      m.eqAir.prepare(sampleRateHz);
      m.chorus.prepare(sampleRateHz);
      m.delay.prepare(sampleRateHz, 0.375f);
      m.reverb.prepare(sampleRateHz);
      m.comp.prepare(sampleRateHz);
      m.drive.prepare(sampleRateHz);
      m.phaser.prepare(sampleRateHz);
      m.flanger.prepare(sampleRateHz);
      m.tone.prepare(sampleRateHz);
      m.chorusMixSmoother.prepare(sampleRateHz, 0.05, 0.0f);
      m.delayMixSmoother.prepare(sampleRateHz, 0.05, 0.0f);
    }
    reset();
  }

  void reset() {
    for (auto &m : modules) {
      m.eq.reset();
      m.eqAir.reset();
      m.chorus.reset();
      m.delay.reset();
      m.reverb.reset();
      m.comp.reset();
      m.drive.reset();
      m.phaser.reset();
      m.flanger.reset();
      m.tone.reset();
      m.chorusMixSmoother.reset(0.0f);
      m.delayMixSmoother.reset(0.0f);
      m.inPeak.store(0.0f, std::memory_order_relaxed);
      m.outPeak.store(0.0f, std::memory_order_relaxed);
    }
    tailBlocks = 0;
    wasActive = false;
  }

  void setModuleType(int moduleIndex, FxModuleType newType) {
    if (moduleIndex < 0 || moduleIndex >= kFxModulesPerRack)
      return;
    auto &m = modules[static_cast<size_t>(moduleIndex)];
    m.type.store(static_cast<int>(newType), std::memory_order_release);
    m.solo.store(false, std::memory_order_release);
    const auto d0 = fxModuleDefaultParams(newType);
    const auto d1 = fxModuleDefaultExtraParams(newType);
    for (int i = 0; i < 4; ++i)
      m.setParam(i, d0[static_cast<size_t>(i)]);
    for (int i = 0; i < 6; ++i)
      m.setParam(4 + i, d1[static_cast<size_t>(i)]);
  }

  void swapModules(int a, int b) noexcept {
    if (a < 0 || a >= kFxModulesPerRack || b < 0 || b >= kFxModulesPerRack || a == b)
      return;
    auto &ma = modules[static_cast<size_t>(a)];
    auto &mb = modules[static_cast<size_t>(b)];
    const int typeA = ma.type.load(std::memory_order_acquire);
    const int typeB = mb.type.load(std::memory_order_acquire);
    const bool bypA = ma.bypass.load(std::memory_order_relaxed);
    const bool bypB = mb.bypass.load(std::memory_order_relaxed);
    const bool soloA = ma.solo.load(std::memory_order_relaxed);
    const bool soloB = mb.solo.load(std::memory_order_relaxed);
    std::array<float, FxModuleSlot::kNumParams> pa{}, pb{};
    for (int i = 0; i < FxModuleSlot::kNumParams; ++i) {
      pa[static_cast<size_t>(i)] = ma.getParam(i);
      pb[static_cast<size_t>(i)] = mb.getParam(i);
    }
    for (int i = 0; i < FxModuleSlot::kNumParams; ++i) {
      ma.setParam(i, pb[static_cast<size_t>(i)]);
      mb.setParam(i, pa[static_cast<size_t>(i)]);
    }
    ma.bypass.store(bypB, std::memory_order_release);
    mb.bypass.store(bypA, std::memory_order_release);
    ma.solo.store(soloB, std::memory_order_release);
    mb.solo.store(soloA, std::memory_order_release);
    ma.type.store(typeB, std::memory_order_release);
    mb.type.store(typeA, std::memory_order_release);
  }

  bool updateActiveState(bool anySlotSendsToThisRack) {
    if (anySlotSendsToThisRack) {
      tailBlocks = tailBlocksMax;
      wasActive = true;
      return true;
    }
    if (tailBlocks > 0) {
      --tailBlocks;
      wasActive = true;
      return true;
    }
    if (wasActive) {
      reset();
      wasActive = false;
    }
    return false;
  }

  void notifyInputPeak(float peak) {
    if (peak > 1.0e-5f)
      tailBlocks = tailBlocksMax;
  }

  bool isActive() const noexcept { return tailBlocks > 0 || wasActive; }

  void process(float *left, float *right, int numSamples, float syncedDelaySec) {
    if (bypass.load(std::memory_order_relaxed) || numSamples <= 0)
      return;

    bool anySolo = false;
    for (const auto &m : modules) {
      if (clampFxModuleType(m.type.load(std::memory_order_acquire)) != FxModuleType::Empty &&
          m.solo.load(std::memory_order_relaxed)) {
        anySolo = true;
        break;
      }
    }

    for (auto &m : modules) {
      const FxModuleType type = clampFxModuleType(m.type.load(std::memory_order_acquire));
      if (type == FxModuleType::Empty || m.bypass.load(std::memory_order_relaxed) ||
          (anySolo && !m.solo.load(std::memory_order_relaxed))) {
        m.inPeak.store(0.0f, std::memory_order_relaxed);
        m.outPeak.store(0.0f, std::memory_order_relaxed);
        continue;
      }

      float inPk = 0.0f;
      for (int s = 0; s < numSamples; ++s)
        inPk = juce::jmax(inPk, std::fabs(left[s]), std::fabs(right[s]));
      m.inPeak.store(inPk, std::memory_order_relaxed);

      switch (type) {
        case FxModuleType::Eq3Band: {
          m.tone.applyHpf(left, right, numSamples, m.p3.load(std::memory_order_relaxed));
          m.eq.process(left, right, numSamples, true,
                       m.p0.load(std::memory_order_relaxed),
                       m.p1.load(std::memory_order_relaxed),
                       juce::jlimit(250.0f, 4000.0f, m.p4.load(std::memory_order_relaxed)),
                       m.p2.load(std::memory_order_relaxed));
          const float hm = m.p5.load(std::memory_order_relaxed);
          const float air = m.p6.load(std::memory_order_relaxed);
          if (std::fabs(hm) > 0.05f || std::fabs(air) > 0.05f)
            m.eqAir.process(left, right, numSamples, true, 0.0f, hm, 3200.0f, air);
          FxToneHelper::applyWarmth(left, right, numSamples,
                                    m.p7.load(std::memory_order_relaxed));
          break;
        }

        case FxModuleType::JunoChorus: {
          m.tone.applyHpf(left, right, numSamples, m.p6.load(std::memory_order_relaxed));
          const float mix = juce::jlimit(0.0f, 1.0f, m.p0.load(std::memory_order_relaxed));
          m.chorusMixSmoother.setTarget(mix);
          const int rawMode = static_cast<int>(std::round(m.p3.load(std::memory_order_relaxed)));
          int mode = FanfareSynth::Dsp::JunoChorus::Mode::Custom;
          if (rawMode == 1) mode = FanfareSynth::Dsp::JunoChorus::Mode::ChorusI;
          else if (rawMode == 2) mode = FanfareSynth::Dsp::JunoChorus::Mode::ChorusII;
          else if (rawMode == 3) mode = FanfareSynth::Dsp::JunoChorus::Mode::ChorusBoth;
          const float rateHz = 0.2f + 5.8f * juce::jlimit(0.0f, 1.0f, m.p1.load(std::memory_order_relaxed));
          m.chorus.process(left, right, numSamples, mode, rateHz,
                           juce::jlimit(0.0f, 1.0f, m.p2.load(std::memory_order_relaxed)),
                           m.chorusMixSmoother);
          FxToneHelper::applyWarmth(left, right, numSamples,
                                    m.p5.load(std::memory_order_relaxed));
          FxToneHelper::applyWidth(left, right, numSamples,
                                   m.p4.load(std::memory_order_relaxed));
          break;
        }

        case FxModuleType::PingPongDelay: {
          const float mix = juce::jlimit(0.0f, 1.0f, m.p0.load(std::memory_order_relaxed));
          m.delayMixSmoother.setTarget(mix);
          const bool sync = m.p3.load(std::memory_order_relaxed) > 0.5f;
          float timeSec = juce::jlimit(40.0f, 1000.0f, m.p1.load(std::memory_order_relaxed)) * 0.001f;
          if (sync && syncedDelaySec > 0.0f)
            timeSec = juce::jlimit(0.04f, 1.0f, syncedDelaySec);
          const float wow = juce::jlimit(0.0f, 1.0f, m.p4.load(std::memory_order_relaxed));
          if (wow > 0.01f) {
            m.wowPhase += 0.06f;
            if (m.wowPhase > 6.28318f) m.wowPhase -= 6.28318f;
            timeSec = juce::jlimit(0.04f, 1.0f, timeSec * (1.0f + 0.012f * wow * std::sin(m.wowPhase)));
          }
          m.tone.applyHpf(left, right, numSamples, m.p6.load(std::memory_order_relaxed));
          m.tone.applyLpf(left, right, numSamples, m.p7.load(std::memory_order_relaxed));
          m.delay.process(left, right, numSamples, timeSec,
                          juce::jlimit(0.0f, 0.85f, m.p2.load(std::memory_order_relaxed)),
                          0.5f, m.delayMixSmoother);
          FxToneHelper::applyWarmth(left, right, numSamples,
                                    m.p5.load(std::memory_order_relaxed));
          if (m.p8.load(std::memory_order_relaxed) < 0.5f)
            FxToneHelper::applyWidth(left, right, numSamples, 0.25f);
          break;
        }

        case FxModuleType::LushReverb: {
          m.tone.applyHpf(left, right, numSamples, m.p4.load(std::memory_order_relaxed));
          const float mix = juce::jlimit(0.0f, 1.0f, m.p0.load(std::memory_order_relaxed));
          const float modeVal = m.p3.load(std::memory_order_relaxed);
          auto character = FanfareDSP::LushReverb::Character::Hall;
          if (modeVal >= 1.5f)
            character = FanfareDSP::LushReverb::Character::Plate;
          else if (modeVal >= 0.5f)
            character = FanfareDSP::LushReverb::Character::Room;
          m.reverb.processStereo(left, right, numSamples, character,
                                 juce::jlimit(0.0f, 1.0f, m.p1.load(std::memory_order_relaxed)),
                                 juce::jlimit(0.0f, 1.0f, m.p2.load(std::memory_order_relaxed)),
                                 mix, 1.0f - mix);
          m.tone.applyLpf(left, right, numSamples, m.p5.load(std::memory_order_relaxed));
          FxToneHelper::applyWidth(left, right, numSamples,
                                   m.p6.load(std::memory_order_relaxed));
          break;
        }

        case FxModuleType::BusComp: {
          const float atk = juce::jlimit(1.0f, 80.0f, m.p3.load(std::memory_order_relaxed));
          const float rel = juce::jlimit(30.0f, 600.0f, m.p4.load(std::memory_order_relaxed));
          const float pmix = juce::jlimit(0.0f, 1.0f, m.p5.load(std::memory_order_relaxed));
          const float tdrv = juce::jlimit(0.0f, 1.0f, m.p6.load(std::memory_order_relaxed));
          const bool scHpf = m.p7.load(std::memory_order_relaxed) > 0.5f;
          m.comp.processExtended(left, right, numSamples,
                                 m.p0.load(std::memory_order_relaxed),
                                 m.p1.load(std::memory_order_relaxed),
                                 m.p2.load(std::memory_order_relaxed),
                                 atk, rel, pmix, scHpf, tdrv > 0.05f);
          FxToneHelper::applyWarmth(left, right, numSamples, tdrv * 0.6f);
          break;
        }

        case FxModuleType::TubeDrive: {
          m.tone.applyHpf(left, right, numSamples, m.p4.load(std::memory_order_relaxed));
          m.drive.process(left, right, numSamples,
                          m.p0.load(std::memory_order_relaxed),
                          m.p1.load(std::memory_order_relaxed),
                          m.p2.load(std::memory_order_relaxed),
                          m.p3.load(std::memory_order_relaxed) > 0.5f,
                          m.p5.load(std::memory_order_relaxed));
          break;
        }

        case FxModuleType::Phaser: {
          m.tone.applyHpf(left, right, numSamples, m.p6.load(std::memory_order_relaxed));
          m.phaser.process(left, right, numSamples,
                           m.p0.load(std::memory_order_relaxed),
                           m.p1.load(std::memory_order_relaxed),
                           m.p2.load(std::memory_order_relaxed),
                           m.p3.load(std::memory_order_relaxed));
          FxToneHelper::applyWarmth(left, right, numSamples,
                                    m.p5.load(std::memory_order_relaxed));
          FxToneHelper::applyWidth(left, right, numSamples,
                                   m.p4.load(std::memory_order_relaxed));
          break;
        }

        case FxModuleType::Flanger: {
          m.tone.applyHpf(left, right, numSamples, m.p6.load(std::memory_order_relaxed));
          m.flanger.process(left, right, numSamples,
                            m.p0.load(std::memory_order_relaxed),
                            m.p1.load(std::memory_order_relaxed),
                            m.p2.load(std::memory_order_relaxed),
                            m.p3.load(std::memory_order_relaxed));
          FxToneHelper::applyWarmth(left, right, numSamples,
                                    m.p5.load(std::memory_order_relaxed));
          FxToneHelper::applyWidth(left, right, numSamples,
                                   m.p4.load(std::memory_order_relaxed));
          break;
        }

        default:
          break;
      }

      float outPk = 0.0f;
      for (int s = 0; s < numSamples; ++s)
        outPk = juce::jmax(outPk, std::fabs(left[s]), std::fabs(right[s]));
      m.outPeak.store(outPk, std::memory_order_relaxed);
    }
  }

  std::atomic<bool> bypass{false};
  std::atomic<float> returnLevel{0.85f};
  std::atomic<int> outputBus{0};
  juce::String chainName;

  FxModuleSlot &module(int index) { return modules[static_cast<size_t>(index)]; }
  const FxModuleSlot &module(int index) const { return modules[static_cast<size_t>(index)]; }

private:
  std::array<FxModuleSlot, kFxModulesPerRack> modules;
  double sampleRate = 44100.0;
  int tailBlocks = 0;
  int tailBlocksMax = 1;
  bool wasActive = false;
};

} // namespace quadra
