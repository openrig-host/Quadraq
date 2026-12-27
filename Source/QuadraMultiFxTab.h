#pragma once

#include <JuceHeader.h>

#include <array>
#include <memory>

#include "QuadraSlotConfig.h"

class QuadraPluginProcessor;

namespace quadra::ui {

// FX sub-tab of the MULTI workspace. Selector pills choose AUX 1 / AUX 2 /
// AUX 3 / MASTER:
//   Aux view    - 500-series boutique FX lunchbox with chain preset bar,
//                 return level, bypass, output bus, and 4 drag-reorderable
//                 anodized module cards featuring live OLED visualizers.
//   Master view - Multi-bus (Out A..D) 10-band Graphic EQ + live FFT RTA,
//                 Bus Compressor with GR meter, output fader, mute (B..D),
//                 stereo meters and brickwall limiter GR meter.
class QuadraMultiFxTab : public juce::Component,
                         private juce::Timer {
public:
  explicit QuadraMultiFxTab(QuadraPluginProcessor &proc);
  ~QuadraMultiFxTab() override;

  void paint(juce::Graphics &g) override;
  void resized() override;

  // 0..2 = AUX 1..3, 3 = MASTER.
  void setTargetIndex(int index);
  int getTargetIndex() const noexcept { return targetIndex; }

  // Switches to MASTER target and selects output bus 0..3 (Out A..D).
  void setMasterBusIndex(int busIndex);

  void refreshLabels(); // live i18n language change

  static constexpr int kNumTargets = quadra::kNumAuxRacks + 1;
  static constexpr int kMasterTarget = quadra::kNumAuxRacks;

private:
  class ModuleCard;
  class AuxRackPanel;
  class MasterPanel;

  void timerCallback() override;
  void rebuildContent();

  QuadraPluginProcessor &proc;
  juce::TextButton targetButtons[kNumTargets];
  std::unique_ptr<juce::Component> content;
  int targetIndex = -1;
  int pendingMasterBus = 0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuadraMultiFxTab)
};

} // namespace quadra::ui
