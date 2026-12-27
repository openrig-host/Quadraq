#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cmath>

#include "ChannelStripProcessor.h"
#include "MasterOutputLimiter.h"
#include "QuadraFxRack.h"
#include "Synth/dsp/SynthEq3Band.h"

namespace quadra {

// ---------------------------------------------------------------------------
// QuadraMasterBus - full master-grade output processing for all 4 stereo
// output buses (Out A..D):
//   Out A: legacy 3-band EQ -> HPF/LPF -> 10-band Graphic EQ + RTA
//          -> optional analog warmth -> Bus Compressor (VCA/Tube, SC HPF, mix)
//          -> smoothed gain (mute-aware) -> limiter drive -> brickwall limiter
//   Out B..D: identical full chain (zero extra CPU when host disables them).
// ---------------------------------------------------------------------------
class QuadraMasterBus {
public:
  static constexpr int kNumOutputBuses = 4;

  struct OutputBusChain {
    FanfareDSP::ChannelStripProcessor strip;
    QuadraBusComp comp;
    Fanfare::MasterOutputLimiter limiter;
    FxToneHelper tone;

    std::atomic<bool> compEnabled{false};
    std::atomic<float> compAmount{0.35f};
    std::atomic<float> compRatio{0.35f};
    std::atomic<float> compMakeupDb{0.0f};
    std::atomic<float> compAttackMs{12.0f};
    std::atomic<float> compReleaseMs{180.0f};
    std::atomic<float> compMix{1.0f};
    std::atomic<bool> compScHpf{false};
    std::atomic<bool> compTubeMode{false};

    std::atomic<bool> eqHpfEnabled{false};
    std::atomic<float> eqHpfHz{30.0f};
    std::atomic<bool> eqLpfEnabled{false};
    std::atomic<float> eqLpfHz{18000.0f};
    std::atomic<bool> eqAnalogSat{false};
    std::atomic<bool> eqAutoGain{false};

    std::atomic<float> limiterCeilingDb{-0.3f};
    std::atomic<float> limiterDriveDb{0.0f};

    std::atomic<float> gain{0.80f};
    std::atomic<bool> mute{false};
    std::atomic<float> peakL{0.0f};
    std::atomic<float> peakR{0.0f};
    std::atomic<float> rmsDb{-60.0f};

    float smoothedGain = 0.80f;
    double lastSampleRateHz = 44100.0;

    void prepare(double sampleRateHz) {
      lastSampleRateHz = sampleRateHz;
      strip.prepare(sampleRateHz, 512);
      strip.eqEnabled.store(true, std::memory_order_relaxed);
      strip.gateEnabled.store(false, std::memory_order_relaxed);
      strip.compEnabled.store(false, std::memory_order_relaxed);
      strip.chorusEnabled.store(false, std::memory_order_relaxed);
      strip.delayEnabled.store(false, std::memory_order_relaxed);
      strip.reverbEnabled.store(false, std::memory_order_relaxed);
      comp.prepare(sampleRateHz);
      tone.prepare(sampleRateHz);
      Fanfare::MasterOutputLimiter::Config cfg;
      limiter.prepare(sampleRateHz, cfg);
      smoothedGain = gain.load(std::memory_order_relaxed);
      peakL.store(0.0f, std::memory_order_relaxed);
      peakR.store(0.0f, std::memory_order_relaxed);
      rmsDb.store(-60.0f, std::memory_order_relaxed);
    }

    void reset() {
      strip.prepare(lastSampleRateHz, 512);
      comp.reset();
      tone.reset();
      limiter.reset();
      smoothedGain = mute.load(std::memory_order_relaxed)
                         ? 0.0f
                         : gain.load(std::memory_order_relaxed);
      peakL.store(0.0f, std::memory_order_relaxed);
      peakR.store(0.0f, std::memory_order_relaxed);
      rmsDb.store(-60.0f, std::memory_order_relaxed);
    }

    void resetToFlatDefaults() noexcept {
      for (int b = 0; b < 10; ++b) {
        strip.eqBands[b].store(0.0f, std::memory_order_release);
        strip.eqBandQs[b].store(1.414f, std::memory_order_release);
      }
      strip.eqEnabled.store(true, std::memory_order_release);
      compEnabled.store(false, std::memory_order_release);
      compAmount.store(0.35f, std::memory_order_release);
      compRatio.store(0.35f, std::memory_order_release);
      compMakeupDb.store(0.0f, std::memory_order_release);
      compAttackMs.store(12.0f, std::memory_order_release);
      compReleaseMs.store(180.0f, std::memory_order_release);
      compMix.store(1.0f, std::memory_order_release);
      compScHpf.store(false, std::memory_order_release);
      compTubeMode.store(false, std::memory_order_release);
      eqHpfEnabled.store(false, std::memory_order_release);
      eqHpfHz.store(30.0f, std::memory_order_release);
      eqLpfEnabled.store(false, std::memory_order_release);
      eqLpfHz.store(18000.0f, std::memory_order_release);
      eqAnalogSat.store(false, std::memory_order_release);
      eqAutoGain.store(false, std::memory_order_release);
      limiterCeilingDb.store(-0.3f, std::memory_order_release);
      limiterDriveDb.store(0.0f, std::memory_order_release);
      comp.resetMeters();
      gain.store(0.80f, std::memory_order_release);
      mute.store(false, std::memory_order_release);
    }

    Fanfare::MasterOutputLimiter::BlockPeaks process(float *left, float *right,
                                                     int numSamples,
                                                     float targetGain) {
      if (numSamples <= 0)
        return {};

      if (eqHpfEnabled.load(std::memory_order_relaxed))
        tone.applyHpf(left, right, numSamples, eqHpfHz.load(std::memory_order_relaxed));
      if (eqLpfEnabled.load(std::memory_order_relaxed))
        tone.applyLpf(left, right, numSamples, eqLpfHz.load(std::memory_order_relaxed));

      {
        float *ptrs[2] = {left, right};
        juce::AudioBuffer<float> view(ptrs, 2, numSamples);
        strip.processBlock(view);
      }

      if (eqAnalogSat.load(std::memory_order_relaxed))
        FxToneHelper::applyWarmth(left, right, numSamples, 0.25f);

      if (eqAutoGain.load(std::memory_order_relaxed) &&
          strip.eqEnabled.load(std::memory_order_relaxed)) {
        float sumDb = 0.0f;
        for (int b = 0; b < 10; ++b)
          sumDb += strip.eqBands[b].load(std::memory_order_relaxed);
        const float compLin = juce::Decibels::decibelsToGain(
            juce::jlimit(-6.0f, 6.0f, -sumDb * 0.08f));
        for (int s = 0; s < numSamples; ++s) {
          left[s] *= compLin;
          right[s] *= compLin;
        }
      }

      if (compEnabled.load(std::memory_order_relaxed)) {
        comp.processExtended(
            left, right, numSamples,
            compAmount.load(std::memory_order_relaxed),
            compRatio.load(std::memory_order_relaxed),
            compMakeupDb.load(std::memory_order_relaxed),
            compAttackMs.load(std::memory_order_relaxed),
            compReleaseMs.load(std::memory_order_relaxed),
            compMix.load(std::memory_order_relaxed),
            compScHpf.load(std::memory_order_relaxed),
            compTubeMode.load(std::memory_order_relaxed));
      } else {
        comp.resetMeters();
      }

      const float driveLin = juce::Decibels::decibelsToGain(
          juce::jlimit(0.0f, 12.0f, limiterDriveDb.load(std::memory_order_relaxed)));
      const float effectiveTarget =
          (mute.load(std::memory_order_relaxed) ? 0.0f : targetGain) * driveLin;
      const float g0 = smoothedGain;
      const float dg = (effectiveTarget - g0) / static_cast<float>(numSamples);
      for (int s = 0; s < numSamples; ++s) {
        const float g = g0 + dg * static_cast<float>(s);
        left[s] *= g;
        right[s] *= g;
      }
      smoothedGain = effectiveTarget;

      const float ceilDb = juce::jlimit(-12.0f, -0.1f,
                                        limiterCeilingDb.load(std::memory_order_relaxed));
      const float ceilLin = juce::Decibels::decibelsToGain(ceilDb);
      const float invCeil = 1.0f / juce::jmax(0.1f, ceilLin);
      for (int s = 0; s < numSamples; ++s) {
        left[s] *= invCeil;
        right[s] *= invCeil;
      }
      auto peaks = limiter.processStereo(left, right, numSamples);
      double sumSq = 0.0;
      for (int s = 0; s < numSamples; ++s) {
        left[s] *= ceilLin;
        right[s] *= ceilLin;
        sumSq += static_cast<double>(left[s] * left[s] + right[s] * right[s]);
      }
      peaks.peakL *= ceilLin;
      peaks.peakR *= ceilLin;
      peakL.store(peaks.peakL, std::memory_order_relaxed);
      peakR.store(peaks.peakR, std::memory_order_relaxed);
      const float rms = static_cast<float>(std::sqrt(sumSq / (2.0 * numSamples)));
      const float db = (rms > 1.0e-5f)
                           ? juce::jlimit(-60.0f, 6.0f, juce::Decibels::gainToDecibels(rms, -60.0f))
                           : -60.0f;
      rmsDb.store(db, std::memory_order_relaxed);
      return peaks;
    }

    float getCompGainReductionDb() const noexcept {
      return comp.getGainReductionDb();
    }

    float getLimiterGainReductionDb() const noexcept {
      return limiter.getGainReductionDb();
    }
  };

  void prepare(double sampleRateHz) {
    eq.prepare(sampleRateHz);
    for (auto &bus : buses)
      bus.prepare(sampleRateHz);
  }

  void reset() {
    eq.reset();
    for (auto &bus : buses)
      bus.reset();
  }

  OutputBusChain &getBus(int index) noexcept {
    return buses[static_cast<size_t>(juce::jlimit(0, kNumOutputBuses - 1, index))];
  }

  const OutputBusChain &getBus(int index) const noexcept {
    return buses[static_cast<size_t>(juce::jlimit(0, kNumOutputBuses - 1, index))];
  }

  FanfareDSP::ChannelStripProcessor &getMasterStrip() noexcept {
    return buses[0].strip;
  }

  Fanfare::MasterOutputLimiter::BlockPeaks processMain(float *left, float *right,
                                                       int numSamples,
                                                       float targetGain) {
    eq.process(left, right, numSamples, true,
               eqLowDb.load(std::memory_order_relaxed),
               eqMidDb.load(std::memory_order_relaxed),
               1000.0f,
               eqHighDb.load(std::memory_order_relaxed));
    buses[0].gain.store(targetGain, std::memory_order_relaxed);
    return buses[0].process(left, right, numSamples, targetGain);
  }

  Fanfare::MasterOutputLimiter::BlockPeaks processAuxBus(int busIndex,
                                                         float *left, float *right,
                                                         int numSamples) {
    if (busIndex < 1 || busIndex >= kNumOutputBuses)
      return {};
    auto &bus = buses[static_cast<size_t>(busIndex)];
    return bus.process(left, right, numSamples,
                       bus.gain.load(std::memory_order_relaxed));
  }

  float getGainReductionDb() const noexcept {
    return buses[0].getLimiterGainReductionDb();
  }

  float getCompGainReductionDb() const noexcept {
    return buses[0].getCompGainReductionDb();
  }

  std::atomic<float> eqLowDb{0.0f};
  std::atomic<float> eqMidDb{0.0f};
  std::atomic<float> eqHighDb{0.0f};

private:
  FanfareSynth::Dsp::SynthEq3Band eq;
  std::array<OutputBusChain, kNumOutputBuses> buses;
};

} // namespace quadra
