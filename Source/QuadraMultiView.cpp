#include "QuadraMultiView.h"

#include "QuadraHardwareStyle.h"
#include "QuadraMultiFxTab.h"
#include "QuadraMultiMixerTab.h"
#include "QuadraMultiSoundsTab.h"
#include "QuadraMultiStackTab.h"
#include "QuadraPluginProcessor.h"
#include "QuadraUiStyle.h"

namespace quadra::ui {

namespace {
using namespace quadra::ui::style;

const char *kTabIds[QuadraMultiView::kNumTabs] = {
    "quadra:multi.sounds", "quadra:multitab.mixer", "quadra:multitab.fx",
    "quadra:multitab.stack"};
const char *kTabEn[QuadraMultiView::kNumTabs] = {"SOUNDS", "MIXER", "FX",
                                                 "STACK"};
} // namespace

QuadraMultiView::QuadraMultiView(QuadraPluginProcessor &p,
                                 std::function<void(int)> onEditSlotIn)
    : proc(p), onEditSlot(std::move(onEditSlotIn)) {
  for (int t = 0; t < kNumTabs; ++t) {
    auto &button = tabButtons[t];
    button.setLookAndFeel(&hw::sharedHwLaf());
    button.setButtonText(TR_ID(kTabIds[t], kTabEn[t]));
    button.setClickingTogglesState(true);
    button.setRadioGroupId(7301);
    button.setColour(juce::TextButton::buttonOnColourId,
                     juce::Colour(0xfff0aa3c));
    button.setColour(juce::TextButton::buttonColourId,
                     juce::Colour(0xff1e222a));
    button.setColour(juce::TextButton::textColourOffId,
                     juce::Colour(0xffb8c0cc));
    button.setColour(juce::TextButton::textColourOnId,
                     juce::Colour(0xff171005));
    button.onClick = [this, t] { setActiveTabIndex(t); };
    addAndMakeVisible(button);
  }
  setActiveTabIndex(kSoundsTab);
}

QuadraMultiView::~QuadraMultiView() {
  for (int t = 0; t < kNumTabs; ++t)
    tabButtons[t].setLookAndFeel(nullptr);
}

void QuadraMultiView::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(0xff0b0d11));
  // Brushed dark-metal studio sub-tab bezel.
  juce::ColourGradient rail(juce::Colour(0xff1c2028), 0.0f, 0.0f,
                            juce::Colour(0xff111419), 0.0f,
                            static_cast<float>(kHeaderHeight), false);
  g.setGradientFill(rail);
  g.fillRect(0, 0, getWidth(), kHeaderHeight);
  g.setColour(juce::Colour(0x18ffffff));
  g.drawHorizontalLine(0, 0.0f, static_cast<float>(getWidth()));
  g.setColour(juce::Colour(0xff2c323d));
  g.drawHorizontalLine(kHeaderHeight - 1, 0.0f,
                       static_cast<float>(getWidth()));
}

void QuadraMultiView::resized() {
  auto area = getLocalBounds();
  auto header = area.removeFromTop(kHeaderHeight).reduced(8, 4);
  const int tabW = juce::jmin(110, header.getWidth() / kNumTabs);
  for (int t = 0; t < kNumTabs; ++t) {
    tabButtons[t].setBounds(header.removeFromLeft(tabW).reduced(2, 0));
    header.removeFromLeft(2);
  }
  if (activeTab != nullptr)
    activeTab->setBounds(area.reduced(8, 6));
}

void QuadraMultiView::setActiveTabIndex(int index) {
  const int clamped = juce::jlimit(0, kNumTabs - 1, index);
  if (clamped == activeTabIndex)
    return;
  activeTabIndex = clamped;
  for (int t = 0; t < kNumTabs; ++t)
    tabButtons[t].setToggleState(t == clamped,
                                 juce::dontSendNotification);
  rebuildActiveTab();
}

void QuadraMultiView::rebuildActiveTab() {
  if (activeTab != nullptr) {
    removeChildComponent(activeTab.get());
    activeTab.reset();
  }

  switch (activeTabIndex) {
  case kSoundsTab:
    activeTab = std::make_unique<QuadraMultiSoundsTab>(proc, onEditSlot);
    break;
  case kMixerTab:
    activeTab = std::make_unique<QuadraMultiMixerTab>(
        proc, onEditSlot, [this](int busIdx) { openMasterBusEq(busIdx); });
    break;
  case kFxTab:
    activeTab = std::make_unique<QuadraMultiFxTab>(proc);
    break;
  case kStackTab:
    activeTab = std::make_unique<QuadraMultiStackTab>(proc);
    break;
  default:
    break;
  }

  if (activeTab != nullptr)
    addAndMakeVisible(*activeTab);
  resized();
}

void QuadraMultiView::openMasterBusEq(int busIndex) {
  setActiveTabIndex(kFxTab);
  if (auto *fx = dynamic_cast<QuadraMultiFxTab *>(activeTab.get()))
    fx->setMasterBusIndex(busIndex);
}

void QuadraMultiView::refreshLabels() {
  for (int t = 0; t < kNumTabs; ++t)
    tabButtons[t].setButtonText(TR_ID(kTabIds[t], kTabEn[t]));
  rebuildActiveTab(); // tab components re-wrap their strings in TR_ID
  repaint();
}

} // namespace quadra::ui
