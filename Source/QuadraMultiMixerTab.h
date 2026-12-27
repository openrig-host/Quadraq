#pragma once

#include <JuceHeader.h>

#include <array>
#include <functional>
#include <memory>

#include "QuadraSlotConfig.h"

class QuadraPluginProcessor;

namespace quadra::ui {

// MIXER sub-tab of the MULTI workspace: vertical 4-channel studio console
// framed by warm walnut side cheeks, plus dynamic master-grade Output Bus
// strips on the right:
//   - Always shows OUT A (MAIN).
//   - Automatically adds OUT B / OUT C / OUT D strips whenever the host
//     enables those stereo output buses (Option 2: full 10-band EQ,
//     Bus Compressor, Limiter, dual analog VU, fader & Mute per bus).
class QuadraMultiMixerTab : public juce::Component,
                            private juce::Timer {
public:
  QuadraMultiMixerTab(QuadraPluginProcessor &proc,
                      std::function<void(int)> onEditSlot,
                      std::function<void(int)> onOpenBusEq = {});
  ~QuadraMultiMixerTab() override;

  void paint(juce::Graphics &g) override;
  void resized() override;

private:
  class ChannelStrip;
  class OutputBusStrip;

  void timerCallback() override;
  int computeEnabledBusMask() const noexcept;

  QuadraPluginProcessor &proc;
  std::function<void(int)> onOpenBusEq;
  std::array<std::unique_ptr<ChannelStrip>, quadra::kNumSlots> strips;
  std::array<std::unique_ptr<OutputBusStrip>, 4> busStrips;
  int lastEnabledBusMask = -1;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuadraMultiMixerTab)
};

} // namespace quadra::ui
