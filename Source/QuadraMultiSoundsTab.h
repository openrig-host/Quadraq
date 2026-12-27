#pragma once

#include <JuceHeader.h>

#include <array>
#include <functional>
#include <vector>

#include "QuadraSlotConfig.h"
#include "QuadraSoundCatalog.h"

class QuadraPluginProcessor;

namespace quadra::ui {

// SOUNDS sub-tab (tab 0) of the MULTI workspace: the unified cross-engine
// sound browser. Layout:
//   - Top target-slot strip (50 px): 4 clickable hardware-pad slot cards with
//     colored accent rails + loaded sound name + right-aligned Edit Slot button.
//   - Left column (268 px): Selected Sound hero photo card (resolved via
//     Fanfare::NowPlayingThumbs) with Load CTA, followed by compact 2-column
//     ENGINE and CATEGORY filter chip grids with clear section headers.
//   - Right panel: search field, live match count, User Only toggle, Clear
//     button, column header bar, and a virtualized 2-column sound card grid
//     with hover-only Load affordances.
//
// All catalog scanning and preset loading happens on the message thread.
class QuadraMultiSoundsTab : public juce::Component, private juce::Timer {
public:
  QuadraMultiSoundsTab(QuadraPluginProcessor &proc,
                       std::function<void(int)> onEditSlot);
  ~QuadraMultiSoundsTab() override;

  void paint(juce::Graphics &g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent &e) override;
  void mouseDoubleClick(const juce::MouseEvent &e) override;

  void refreshLabels(); // live i18n language change

  // --- Test hooks ---------------------------------------------------------
  int getTargetSlot() const noexcept { return targetSlot; }
  void setTargetSlot(int slot);
  int getTotalCount() const noexcept { return (int)entries.size(); }
  int getFilteredCount() const noexcept { return (int)filtered.size(); }
  void setSearchText(const juce::String &text);
  // -1 = All, 0 = Multis, 1..6 = quadra::EngineType value.
  void setEngineFilter(int filter);
  // -1 = All, 0..10 = index into QuadraSoundCatalog::categories().
  void setCategoryFilter(int filter);
  void setUserOnly(bool shouldBeUserOnly);
  // Loads the currently selected sound into the target slot (Enter key path).
  bool loadSelectedRow();
  // Direct filtered-index load (single click / Load pill / tests).
  bool loadRow(int filteredIndex);

  static constexpr int kStripHeight = 50;
  static constexpr int kLeftColWidth = 268;
  static constexpr int kPreviewCardHeight = 216;
  static constexpr int kGridRowHeight = 46;
  static constexpr int kGridCols = 2;

private:
  class SoundGridModel;
  class SoundsListBox;

  void timerCallback() override;
  void reapplyFilters();
  void selectFilteredIndex(int idx);
  void updatePreviewTarget();
  juce::Rectangle<int> slotCardBounds(int slot) const;
  int slotCardAt(juce::Point<int> pos) const;
  juce::Image resolveThumbnailImage(const QuadraSoundEntry &e);

  QuadraPluginProcessor &proc;
  std::function<void(int)> onEditSlot;

  std::vector<QuadraSoundEntry> entries;
  juce::Array<int> filtered; // indices into entries

  int targetSlot = 0;
  int engineFilter = -1;   // -1 All, 0 Multis, 1..6 EngineType
  int categoryFilter = -1; // -1 All, 0..10 categories()
  bool userOnly = false;
  int selectedFilteredIdx = 0;
  int hoveredFilteredIdx = -1;
  std::array<juce::String, kNumSlots> slotLoadedNames;

  // Layout bounds cached in resized() for custom painting.
  juce::Rectangle<int> previewCardBounds;
  juce::Rectangle<int> engineHeaderBounds;
  juce::Rectangle<int> categoryHeaderBounds;
  juce::Rectangle<int> colHeaderBounds;

  juce::TextButton editSlotButton;
  juce::TextButton previewLoadButton;
  juce::TextButton enginePills[8];    // All, Multis, 6 engines
  juce::TextButton categoryPills[12]; // All + 11 categories (index 1 hidden)
  juce::TextEditor searchBox;
  juce::Label countLabel;
  juce::ToggleButton userOnlyToggle;
  juce::TextButton clearButton;
  juce::Label emptyLabel;
  std::unique_ptr<SoundsListBox> listBox;
  std::unique_ptr<SoundGridModel> listModel;

  std::map<juce::String, juce::Image> thumbCache;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuadraMultiSoundsTab)
};

} // namespace quadra::ui
