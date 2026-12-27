#include "QuadraMultiSoundsTab.h"

#include "BoutiqueLookAndFeel.h"
#include "QuadraPluginProcessor.h"
#include "QuadraUiStyle.h"
#include "Synth/SoundFont/ui/NowPlayingThumbResolver.h"

namespace quadra::ui {

namespace {
using namespace quadra::ui::style;

struct BadgeInfo {
  const char *key;
  const char *en;
  juce::uint32 tint;
};

const BadgeInfo &badgeFor(const QuadraSoundEntry &e) {
  static const BadgeInfo kMulti{"quadra:sounds.badge.multi", "MULTI",
                                0xffd99b38};
  static const BadgeInfo kTape{"quadra:sounds.badge.tape", "TAPE",
                               0xff6fb3e0};
  static const BadgeInfo kB3{"quadra:sounds.badge.b3", "B3", 0xffe0913b};
  static const BadgeInfo kEp{"quadra:sounds.badge.ep", "EP", 0xff7bc47f};
  static const BadgeInfo kFm{"quadra:sounds.badge.fm", "FM", 0xffc9b27b};
  static const BadgeInfo kVa{"quadra:sounds.badge.va", "VA", 0xffe08a8a};
  static const BadgeInfo kGrand73{"quadra:sounds.badge.grand73", "G73",
                                  0xffe5b858};
  if (e.isMulti)
    return kMulti;
  switch (e.engine) {
  case EngineType::SoundFont:
    return kTape;
  case EngineType::B3Organ:
    return kB3;
  case EngineType::EpPiano:
    return kEp;
  case EngineType::FmSynth:
    return kFm;
  case EngineType::VaSynth:
    return kVa;
  case EngineType::Grand73:
    return kGrand73;
  default:
    return kMulti;
  }
}

constexpr int kNumCats = 11;
constexpr int kNumCatPills = kNumCats + 1;
const char *kCatKeys[kNumCats] = {
    "quadra:sounds.multis",     "quadra:sounds.cat.piano",
    "quadra:sounds.cat.organs", "quadra:sounds.cat.epiano",
    "quadra:sounds.cat.guitars", "quadra:sounds.cat.synths",
    "quadra:sounds.cat.strings", "quadra:sounds.cat.brass",
    "quadra:sounds.cat.bass",    "quadra:sounds.cat.drums",
    "quadra:sounds.cat.leadsfx",
};
const char *kCatEn[kNumCats] = {"Multis",          "Piano & Keys",      "Organs",
                                "Electric Piano",  "Guitars & Plucked", "Synths & Pads",
                                "Strings & Orch",  "Brass & Winds",     "Bass",
                                "Drums & Perc",    "Leads & FX"};

struct EnginePill {
  const char *key;
  const char *en;
  int filter;
};
constexpr int kNumEnginePills = 8;
const EnginePill kEnginePills[kNumEnginePills] = {
    {"quadra:sounds.all", "All", -1},
    {"quadra:sounds.multis", "Multis", 0},
    {"quadra:engine.grand73", "Grand 73", 6},
    {"quadra:engine.sampler", "Tapedeck", 1},
    {"quadra:engine.b3", "B3 Organ", 2},
    {"quadra:engine.ep", "E-Piano", 3},
    {"quadra:engine.fm", "Poloshirt FM", 4},
    {"quadra:engine.va", "Hairspray VA", 5},
};

// Dedicated LookAndFeel for filter chips and the preview Load CTA so
// BoutiqueLookAndFeel doesn't paint filter chips as loud solid orange bricks.
class SoundsChipLookAndFeel : public juce::LookAndFeel_V4 {
public:
  void drawButtonBackground(juce::Graphics &g, juce::Button &b,
                            const juce::Colour & /*bg*/, bool highlighted,
                            bool down) override {
    const auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool isPrimary = (b.getComponentID() == "sounds_primary");
    const bool on = b.getToggleState();

    if (isPrimary) {
      auto fill = juce::Colour(kAccent);
      if (down)
        fill = fill.darker(0.12f);
      else if (highlighted)
        fill = fill.brighter(0.10f);
      g.setColour(b.isEnabled() ? fill : juce::Colour(kCard));
      g.fillRoundedRectangle(r, 5.0f);
      g.setColour(juce::Colour(0x44ffffff));
      g.drawRoundedRectangle(r, 5.0f, 0.8f);
      return;
    }

    const juce::Colour fill =
        on ? juce::Colour(0xff282115)
        : (highlighted ? juce::Colour(kCard).brighter(0.08f)
                       : juce::Colour(kCard));
    g.setColour(fill);
    g.fillRoundedRectangle(r, 5.0f);

    if (on) {
      g.setColour(juce::Colour(kAccent));
      g.fillRoundedRectangle(r.getX() + 1.0f, r.getY() + 4.0f, 2.5f,
                             r.getHeight() - 8.0f, 1.2f);
    }

    g.setColour(on ? juce::Colour(kAccent).withAlpha(0.85f)
                   : juce::Colour(kBorder).withAlpha(highlighted ? 0.95f : 0.7f));
    g.drawRoundedRectangle(r, 5.0f, 1.0f);
  }

  juce::Font getTextButtonFont(juce::TextButton &, int buttonHeight) override {
    return BoutiqueLookAndFeel::uiFont(
        juce::jlimit(10.5f, 12.5f, buttonHeight * 0.48f), true);
  }
};

SoundsChipLookAndFeel &sharedChipLaf() {
  static SoundsChipLookAndFeel laf;
  return laf;
}

void styleFilterChip(juce::TextButton &b) {
  b.setLookAndFeel(&sharedChipLaf());
  b.setClickingTogglesState(true);
  b.setColour(juce::TextButton::textColourOffId, juce::Colour(kMutedText));
  b.setColour(juce::TextButton::textColourOnId, juce::Colour(0xfff4c36d));
}

void styleActionButton(juce::TextButton &b, bool primary = false) {
  b.setClickingTogglesState(false);
  if (primary) {
    b.setComponentID("sounds_primary");
    b.setLookAndFeel(&sharedChipLaf());
    b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff14171c));
    b.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff14171c));
  } else {
    b.setColour(juce::TextButton::buttonColourId, juce::Colour(kCard));
    b.setColour(juce::TextButton::buttonOnColourId, juce::Colour(kCardSelected));
    b.setColour(juce::TextButton::textColourOffId, juce::Colour(kText));
    b.setColour(juce::TextButton::textColourOnId, juce::Colour(kText));
  }
}

juce::String resolveThumbIdForEntry(const QuadraSoundEntry &e) {
  // 1. Exact bundled patch / keyword match via Fanfare's resolver.
  const auto direct = Fanfare::NowPlayingThumbs::resolveUserPatchId(
      {}, e.name, {});
  if (direct.isNotEmpty())
    return direct;

  // 2. Category / engine studio photo fallback so every entry has artwork.
  const auto cat = e.category.toLowerCase();
  if (cat.contains("guitar") || cat.contains("pluck") || cat.contains("harp"))
    return "glorious_el_guitar";
  if (cat.contains("drum") || cat.contains("perc"))
    return "stage_synths";
  if (cat.contains("organ"))
    return "rock_b3";
  if (cat.contains("electric piano"))
    return "phased_rhodes";
  if (cat.contains("piano"))
    return "chateau_grand";
  if (cat.contains("string") || cat.contains("orch"))
    return "bombastic_orchestra";
  if (cat.contains("brass") || cat.contains("wind"))
    return "woodwind_section";
  if (cat.contains("synth") || cat.contains("pad"))
    return "fanfare_pad";
  if (cat.contains("lead") || cat.contains("fx"))
    return "stage_synths";
  if (cat.contains("bass"))
    return "glorious_el_guitar";

  if (e.isMulti)
    return "revelation";

  switch (e.engine) {
  case EngineType::B3Organ:
    return "rock_b3";
  case EngineType::EpPiano:
    return "phased_rhodes";
  case EngineType::FmSynth:
    return "stage_synths";
  case EngineType::VaSynth:
    return "fanfare_pad";
  case EngineType::SoundFont:
  case EngineType::Grand73:
  default:
    return "arena_grand";
  }
}

} // namespace

// ---------------------------------------------------------------------------
// 2-column virtualized grid model backed by juce::ListBox.
// Each ListBox row paints up to 2 sound cards side-by-side (left + right).
// ---------------------------------------------------------------------------
class QuadraMultiSoundsTab::SoundGridModel : public juce::ListBoxModel {
public:
  explicit SoundGridModel(QuadraMultiSoundsTab &owner) : tab(owner) {}

  int getNumRows() override {
    return (tab.filtered.size() + kGridCols - 1) / kGridCols;
  }

  static juce::Rectangle<int> cellBounds(int col, int width, int height) {
    constexpr int kColGap = 8;
    const int colW = (width - kColGap) / kGridCols;
    const int x = (col == 0) ? 0 : (colW + kColGap);
    const int w = (col == 0) ? colW : (width - x);
    return {x, 2, w, height - 4};
  }

  void paintListBoxItem(int row, juce::Graphics &g, int width, int height,
                        bool /*rowIsSelected*/) override {
    for (int col = 0; col < kGridCols; ++col) {
      const int idx = row * kGridCols + col;
      if (idx < 0 || idx >= tab.filtered.size())
        continue;

      const auto &e = tab.entries[(size_t)tab.filtered.getUnchecked(idx)];
      const auto card = cellBounds(col, width, height);
      const bool isSelected = (idx == tab.selectedFilteredIdx);
      const bool isHovered = (idx == tab.hoveredFilteredIdx);

      // Card background + hairline border.
      const juce::Colour bg =
          isSelected ? juce::Colour(kCardSelected)
          : isHovered ? juce::Colour(kCard).brighter(0.08f)
                      : juce::Colour(kCard).withAlpha(0.72f);
      g.setColour(bg);
      g.fillRoundedRectangle(card.toFloat(), 6.0f);

      g.setColour(isSelected
                      ? juce::Colour(kAccent).withAlpha(0.75f)
                      : juce::Colour(isHovered ? kBorder : kBorder)
                            .withAlpha(isHovered ? 0.95f : 0.45f));
      g.drawRoundedRectangle(card.toFloat().reduced(0.5f), 6.0f, 1.0f);

      if (isSelected) {
        g.setColour(juce::Colour(kAccent));
        g.fillRoundedRectangle((float)card.getX() + 1.0f,
                               (float)card.getY() + 6.0f, 3.0f,
                               (float)card.getHeight() - 12.0f, 1.5f);
      }

      const auto &badge = badgeFor(e);
      const juce::String badgeText = TR_ID(badge.key, badge.en);

      // Mini studio photo thumbnail on the left of each sound card.
      juce::Rectangle<int> thumbRect(card.getX() + 8,
                                     card.getY() + (card.getHeight() - 30) / 2,
                                     40, 30);
      const auto thumb = tab.resolveThumbnailImage(e);
      if (thumb.isValid()) {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clip;
        clip.addRoundedRectangle(thumbRect.toFloat(), 4.0f);
        g.reduceClipRegion(clip);
        g.drawImage(thumb, thumbRect.toFloat(),
                    juce::RectanglePlacement::fillDestination);
      } else {
        g.setColour(juce::Colour(kBarBg));
        g.fillRoundedRectangle(thumbRect.toFloat(), 4.0f);
      }
      g.setColour(juce::Colour(badge.tint).withAlpha(0.55f));
      g.drawRoundedRectangle(thumbRect.toFloat().reduced(0.5f), 4.0f, 1.0f);

      // Hover/selected-only Load pill on the right.
      int textRight = card.getRight() - 10;
      if (isHovered || isSelected) {
        juce::Rectangle<int> loadRect(
            card.getRight() - 56, card.getY() + (card.getHeight() - 22) / 2, 48,
            22);
        g.setColour(juce::Colour(kAccent).withAlpha(isSelected ? 0.95f : 0.85f));
        g.fillRoundedRectangle(loadRect.toFloat(), 4.0f);
        g.setColour(juce::Colour(0xff14171c));
        g.setFont(BoutiqueLookAndFeel::uiFont(10.5f, true));
        g.drawText(TR_ID("quadra:sounds.load", "Load"), loadRect,
                   juce::Justification::centred);
        textRight = loadRect.getX() - 8;
      }

      // Name + compact tinted engine tag + category / provenance.
      auto textArea = juce::Rectangle<int>(
          thumbRect.getRight() + 10, card.getY() + 4,
          juce::jmax(10, textRight - (thumbRect.getRight() + 10)),
          card.getHeight() - 8);
      g.setColour(juce::Colour(kText));
      g.setFont(BoutiqueLookAndFeel::uiFont(12.5f, true));
      g.drawText(e.name, textArea.removeFromTop(18),
                 juce::Justification::centredLeft, true);

      auto metaRow = textArea;
      auto tagRect = metaRow.removeFromLeft(36).reduced(0, 1);
      g.setColour(juce::Colour(badge.tint).withAlpha(0.18f));
      g.fillRoundedRectangle(tagRect.toFloat(), 3.0f);
      g.setColour(juce::Colour(badge.tint));
      g.setFont(BoutiqueLookAndFeel::monoFont(8.5f, true));
      g.drawText(badgeText, tagRect, juce::Justification::centred);
      metaRow.removeFromLeft(6);

      g.setColour(juce::Colour(kMutedText));
      g.setFont(BoutiqueLookAndFeel::uiFont(10.5f));
      g.drawText(e.category + "  ·  " + e.provenance, metaRow,
                 juce::Justification::centredLeft, true);
    }
  }

  void listBoxItemClicked(int row, const juce::MouseEvent &e) override {
    const int w =
        e.eventComponent != nullptr ? e.eventComponent->getWidth() : 0;
    const int col = (w > 0 && e.x >= w / 2) ? 1 : 0;
    const int idx = row * kGridCols + col;
    if (idx >= 0 && idx < tab.filtered.size())
      tab.loadRow(idx);
  }

  void listBoxItemDoubleClicked(int row, const juce::MouseEvent &e) override {
    const int w =
        e.eventComponent != nullptr ? e.eventComponent->getWidth() : 0;
    const int col = (w > 0 && e.x >= w / 2) ? 1 : 0;
    const int idx = row * kGridCols + col;
    if (idx >= 0 && idx < tab.filtered.size()) {
      // Single-click already loaded the sound; double-clicking opens the
      // slot's faceplate instead of reloading the same sound twice.
      if (tab.onEditSlot)
        tab.onEditSlot(tab.targetSlot);
    }
  }

private:
  QuadraMultiSoundsTab &tab;
};

// ListBox subclass with hover tracking + keyboard navigation across the 2-col grid.
class QuadraMultiSoundsTab::SoundsListBox : public juce::ListBox {
public:
  SoundsListBox(QuadraMultiSoundsTab &owner, juce::ListBoxModel *model)
      : juce::ListBox("SoundsList", model), tab(owner) {
    setRowHeight(kGridRowHeight);
    setColour(juce::ListBox::backgroundColourId, juce::Colour(kBackdrop));
    setColour(juce::ListBox::outlineColourId,
              juce::Colour(kBorder).withAlpha(0.0f));
    setMultipleSelectionEnabled(false);
  }

  void mouseMove(const juce::MouseEvent &e) override {
    updateHover(e.getPosition());
    juce::ListBox::mouseMove(e);
  }

  void mouseExit(const juce::MouseEvent &e) override {
    if (tab.hoveredFilteredIdx != -1) {
      tab.hoveredFilteredIdx = -1;
      repaint();
      tab.repaint(tab.previewCardBounds);
    }
    juce::ListBox::mouseExit(e);
  }

  bool keyPressed(const juce::KeyPress &key) override {
    if (key == juce::KeyPress::returnKey) {
      tab.loadSelectedRow();
      return true;
    }
    if (key == juce::KeyPress::leftKey && tab.selectedFilteredIdx > 0) {
      tab.selectFilteredIndex(tab.selectedFilteredIdx - 1);
      return true;
    }
    if (key == juce::KeyPress::rightKey &&
        tab.selectedFilteredIdx + 1 < tab.filtered.size()) {
      tab.selectFilteredIndex(tab.selectedFilteredIdx + 1);
      return true;
    }
    if (key == juce::KeyPress::upKey &&
        tab.selectedFilteredIdx >= kGridCols) {
      tab.selectFilteredIndex(tab.selectedFilteredIdx - kGridCols);
      return true;
    }
    if (key == juce::KeyPress::downKey &&
        tab.selectedFilteredIdx + kGridCols < tab.filtered.size()) {
      tab.selectFilteredIndex(tab.selectedFilteredIdx + kGridCols);
      return true;
    }
    return juce::ListBox::keyPressed(key);
  }

private:
  void updateHover(juce::Point<int> pos) {
    const int row = getRowContainingPosition(pos.x, pos.y);
    int idx = -1;
    if (row >= 0) {
      const int w = getVisibleContentWidth();
      const int col = (w > 0 && pos.x >= w / 2) ? 1 : 0;
      const int candidate = row * kGridCols + col;
      if (candidate >= 0 && candidate < tab.filtered.size())
        idx = candidate;
    }
    if (idx != tab.hoveredFilteredIdx) {
      tab.hoveredFilteredIdx = idx;
      repaint();
      tab.repaint(tab.previewCardBounds);
    }
  }

  QuadraMultiSoundsTab &tab;
};

// ---------------------------------------------------------------------------
// Tab
// ---------------------------------------------------------------------------
QuadraMultiSoundsTab::QuadraMultiSoundsTab(QuadraPluginProcessor &p,
                                           std::function<void(int)> onEditSlotIn)
    : proc(p), onEditSlot(std::move(onEditSlotIn)) {
  entries = QuadraSoundCatalog::buildCatalog(proc);
  targetSlot = proc.getSelectedSlot();

  // Target strip: Edit Slot button.
  editSlotButton.setButtonText(TR_ID("quadra:sounds.editSlot", "Edit Slot"));
  styleActionButton(editSlotButton, false);
  editSlotButton.onClick = [this] {
    if (onEditSlot)
      onEditSlot(targetSlot);
  };
  addAndMakeVisible(editSlotButton);

  // Preview card Load CTA.
  previewLoadButton.setButtonText(TR_ID("quadra:sounds.load", "Load"));
  styleActionButton(previewLoadButton, true);
  previewLoadButton.onClick = [this] { loadSelectedRow(); };
  addAndMakeVisible(previewLoadButton);

  // Engine filter chips.
  for (int i = 0; i < kNumEnginePills; ++i) {
    auto &b = enginePills[i];
    b.setButtonText(TR_ID(kEnginePills[i].key, kEnginePills[i].en));
    styleFilterChip(b);
    b.setRadioGroupId(7401);
    b.onClick = [this, i] {
      engineFilter = kEnginePills[i].filter;
      reapplyFilters();
    };
    addAndMakeVisible(b);
  }

  // Category filter chips (All + 11 categories; index 1 "Multis" is hidden in
  // the UI so it isn't duplicated under both ENGINE and CATEGORY, while
  // setCategoryFilter(0..10) keeps working for tests).
  for (int i = 0; i < kNumCatPills; ++i) {
    auto &b = categoryPills[i];
    if (i == 0)
      b.setButtonText(TR_ID("quadra:sounds.all", "All"));
    else
      b.setButtonText(TR_ID(kCatKeys[i - 1], kCatEn[i - 1]));
    styleFilterChip(b);
    b.setRadioGroupId(7402);
    b.onClick = [this, i] {
      categoryFilter = i - 1;
      reapplyFilters();
    };
    if (i == 1)
      addChildComponent(b); // hidden duplicate "Multis"
    else
      addAndMakeVisible(b);
  }

  // Search row.
  searchBox.setColour(juce::TextEditor::backgroundColourId,
                      juce::Colour(kCard));
  searchBox.setColour(juce::TextEditor::outlineColourId,
                      juce::Colour(kBorder));
  searchBox.setColour(juce::TextEditor::focusedOutlineColourId,
                      juce::Colour(kAccent));
  searchBox.setColour(juce::TextEditor::textColourId, juce::Colour(kText));
  searchBox.setColour(juce::TextEditor::highlightColourId,
                      juce::Colour(kAccent).withAlpha(0.35f));
  searchBox.setFont(BoutiqueLookAndFeel::uiFont(13.0f));
  searchBox.setTextToShowWhenEmpty(
      TR_ID("quadra:sounds.search", "Search sounds across all 5 engines..."),
      juce::Colour(kMutedText));
  searchBox.onTextChange = [this] { reapplyFilters(); };
  addAndMakeVisible(searchBox);

  countLabel.setFont(BoutiqueLookAndFeel::monoFont(11.0f));
  countLabel.setColour(juce::Label::textColourId, juce::Colour(kMutedText));
  countLabel.setJustificationType(juce::Justification::centredRight);
  addAndMakeVisible(countLabel);

  userOnlyToggle.setButtonText(TR_ID("quadra:sounds.userOnly", "User Only"));
  userOnlyToggle.setColour(juce::ToggleButton::textColourId,
                           juce::Colour(kMutedText));
  userOnlyToggle.setColour(juce::ToggleButton::tickColourId,
                           juce::Colour(kAccent));
  userOnlyToggle.onClick = [this] {
    userOnly = userOnlyToggle.getToggleState();
    reapplyFilters();
  };
  addAndMakeVisible(userOnlyToggle);

  clearButton.setButtonText(TR_ID("quadra:sounds.clear", "Clear"));
  styleActionButton(clearButton, false);
  clearButton.onClick = [this] {
    searchBox.clear();
    engineFilter = -1;
    categoryFilter = -1;
    userOnly = false;
    reapplyFilters();
  };
  addAndMakeVisible(clearButton);

  emptyLabel.setText(TR_ID("quadra:sounds.empty", "No matching sounds"),
                     juce::dontSendNotification);
  emptyLabel.setFont(BoutiqueLookAndFeel::uiFont(14.0f));
  emptyLabel.setColour(juce::Label::textColourId, juce::Colour(kMutedText));
  emptyLabel.setJustificationType(juce::Justification::centred);
  addChildComponent(emptyLabel);

  listModel = std::make_unique<SoundGridModel>(*this);
  listBox = std::make_unique<SoundsListBox>(*this, listModel.get());
  addAndMakeVisible(*listBox);

  reapplyFilters();

  // If Slot 1 starts on Grand 73 (or Tapedeck with Chateau Grand), surface it
  // in the slot pad and select it in the browser so the hero card matches.
  if (proc.getSlotEngine(0) == EngineType::Grand73) {
    for (int i = 0; i < filtered.size(); ++i) {
      const auto &e = entries[(size_t)filtered.getUnchecked(i)];
      if (e.engine == EngineType::Grand73) {
        slotLoadedNames[0] = e.name;
        selectFilteredIndex(i);
        break;
      }
    }
  } else if (proc.getSlotEngine(0) == EngineType::SoundFont) {
    for (int i = 0; i < filtered.size(); ++i) {
      const auto &e = entries[(size_t)filtered.getUnchecked(i)];
      if (e.engine == EngineType::SoundFont &&
          e.name.containsIgnoreCase("chateau")) {
        slotLoadedNames[0] = e.name;
        selectFilteredIndex(i);
        break;
      }
    }
  }

  startTimer(500);
}

QuadraMultiSoundsTab::~QuadraMultiSoundsTab() {
  stopTimer();
  previewLoadButton.setLookAndFeel(nullptr);
  for (auto &b : enginePills)
    b.setLookAndFeel(nullptr);
  for (auto &b : categoryPills)
    b.setLookAndFeel(nullptr);
  if (listBox != nullptr)
    listBox->setModel(nullptr);
}

juce::Image
QuadraMultiSoundsTab::resolveThumbnailImage(const QuadraSoundEntry &e) {
  const auto id = resolveThumbIdForEntry(e);
  if (id.isEmpty())
    return {};
  if (const auto it = thumbCache.find(id); it != thumbCache.end())
    return it->second;

  juce::Image img;
  const auto blob = Fanfare::NowPlayingThumbs::forThumbnailId(id);
  if (blob.isValid())
    img = juce::ImageFileFormat::loadFrom(blob.data, blob.size);
  thumbCache[id] = img;
  return img;
}

void QuadraMultiSoundsTab::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(kBackdrop));

  // --- Top target slot strip ------------------------------------------------
  auto strip = getLocalBounds().removeFromTop(kStripHeight);
  g.setColour(juce::Colour(kBarBg));
  g.fillRect(strip);
  g.setColour(juce::Colour(kBorder));
  g.drawHorizontalLine(kStripHeight - 1, 0.0f, (float)getWidth());

  g.setColour(juce::Colour(kMutedText));
  g.setFont(BoutiqueLookAndFeel::condensedFont(10.5f));
  g.drawText(TR_ID("quadra:sounds.target", "LOAD INTO"), strip.getX() + 10, 0,
             66, kStripHeight, juce::Justification::centredLeft);

  for (int s = 0; s < kNumSlots; ++s) {
    const auto b = slotCardBounds(s);
    const bool active = (s == targetSlot);
    const auto engine = proc.getSlotEngine(s);
    const bool isEmpty = (engine == EngineType::Empty);

    g.setColour(juce::Colour(active ? kCardSelected : kCard));
    g.fillRoundedRectangle(b.toFloat(), 6.0f);

    // 4 px colored accent rail on the left edge.
    g.setColour(
        juce::Colour(kSlotColours[s]).withAlpha(isEmpty && !active ? 0.45f : 1.0f));
    g.fillRoundedRectangle((float)b.getX() + 1.0f, (float)b.getY() + 6.0f, 4.0f,
                           (float)b.getHeight() - 12.0f, 2.0f);

    g.setColour(juce::Colour(active ? kAccent : kBorder));
    g.drawRoundedRectangle(b.toFloat().reduced(0.5f), 6.0f,
                           active ? 1.5f : 1.0f);

    const auto &entry = kEngineComboEntries[static_cast<int>(
        quadra::clampEngineType(static_cast<int>(engine)))];
    const juce::String engineName = TR_ID(entry.id, entry.en);
    const juce::String loadedName = slotLoadedNames[(size_t)s];

    auto textRect = b.reduced(12, 3);
    if (loadedName.isNotEmpty() && !isEmpty) {
      g.setColour(juce::Colour(active ? kText : kMutedText));
      g.setFont(BoutiqueLookAndFeel::uiFont(11.5f, true));
      g.drawText(juce::String(s + 1) + " · " + engineName,
                 textRect.removeFromTop(15), juce::Justification::centredLeft,
                 true);
      g.setColour(juce::Colour(active ? kAccent : kMutedText));
      g.setFont(BoutiqueLookAndFeel::uiFont(10.5f));
      g.drawText(loadedName, textRect, juce::Justification::centredLeft, true);
    } else {
      g.setColour(juce::Colour(active ? kText : kMutedText));
      g.setFont(BoutiqueLookAndFeel::uiFont(12.0f, active));
      g.drawText(juce::String(s + 1) + " · " + engineName, textRect,
                 juce::Justification::centredLeft, true);
    }
  }

  // --- Left column backdrop & divider ---------------------------------------
  g.setColour(juce::Colour(kBarBg).withAlpha(0.55f));
  g.fillRect(0, kStripHeight, kLeftColWidth, getHeight() - kStripHeight);
  g.setColour(juce::Colour(kBorder));
  g.drawVerticalLine(kLeftColWidth - 1, (float)kStripHeight, (float)getHeight());

  // --- Selected / Hovered Sound Hero Photo Card -----------------------------
  if (!previewCardBounds.isEmpty()) {
    const auto card = previewCardBounds;
    g.setColour(juce::Colour(kCard));
    g.fillRoundedRectangle(card.toFloat(), 8.0f);

    const int previewIdx =
        (hoveredFilteredIdx >= 0 && hoveredFilteredIdx < filtered.size())
            ? hoveredFilteredIdx
            : ((selectedFilteredIdx >= 0 && selectedFilteredIdx < filtered.size())
                   ? selectedFilteredIdx
                   : -1);

    auto photoArea = card.withHeight(124);
    if (previewIdx >= 0) {
      const auto &e = entries[(size_t)filtered.getUnchecked(previewIdx)];
      const auto img = resolveThumbnailImage(e);

      {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clip;
        clip.addRoundedRectangle((float)photoArea.getX(),
                                 (float)photoArea.getY(),
                                 (float)photoArea.getWidth(),
                                 (float)photoArea.getHeight(), 8.0f, 8.0f,
                                 true, true, false, false);
        g.reduceClipRegion(clip);
        if (img.isValid()) {
          g.drawImage(img, photoArea.toFloat(),
                      juce::RectanglePlacement::fillDestination);
        } else {
          g.setColour(juce::Colour(kBarBg));
          g.fillRect(photoArea);
        }

        // Bottom gradient scrim so photo blends cleanly into card info area.
        juce::ColourGradient scrim(juce::Colours::transparentBlack,
                                   (float)photoArea.getX(),
                                   (float)photoArea.getY() + 62.0f,
                                   juce::Colour(kCard), (float)photoArea.getX(),
                                   (float)photoArea.getBottom(), false);
        g.setGradientFill(scrim);
        g.fillRect(photoArea);
      }

      // Overlaid engine badge in top-left of photo.
      const auto &badge = badgeFor(e);
      juce::Rectangle<int> bRect(photoArea.getX() + 8, photoArea.getY() + 8, 48,
                                 18);
      g.setColour(juce::Colour(0xd811151c));
      g.fillRoundedRectangle(bRect.toFloat(), 4.0f);
      g.setColour(juce::Colour(badge.tint).withAlpha(0.75f));
      g.drawRoundedRectangle(bRect.toFloat().reduced(0.5f), 4.0f, 1.0f);
      g.setColour(juce::Colour(badge.tint));
      g.setFont(BoutiqueLookAndFeel::monoFont(9.5f, true));
      g.drawText(TR_ID(badge.key, badge.en), bRect,
                 juce::Justification::centred);

      // Sound name + category/source below photo.
      auto infoArea =
          card.withTop(photoArea.getBottom() + 4).reduced(10, 0);
      infoArea.removeFromBottom(36); // space for Load CTA button
      g.setColour(juce::Colour(kText));
      g.setFont(BoutiqueLookAndFeel::uiFont(13.5f, true));
      g.drawText(e.name, infoArea.removeFromTop(20),
                 juce::Justification::centredLeft, true);
      g.setColour(juce::Colour(kMutedText));
      g.setFont(BoutiqueLookAndFeel::uiFont(11.0f));
      g.drawText(e.category + "  ·  " + e.provenance, infoArea.removeFromTop(16),
                 juce::Justification::centredLeft, true);
    }

    g.setColour(juce::Colour(kBorder));
    g.drawRoundedRectangle(card.toFloat().reduced(0.5f), 8.0f, 1.0f);
  }

  // --- Filter section headers + hairline divider ----------------------------
  g.setColour(juce::Colour(kMutedText).withAlpha(0.85f));
  g.setFont(BoutiqueLookAndFeel::condensedFont(10.0f));
  if (!engineHeaderBounds.isEmpty())
    g.drawText(TR_ID("quadra:sounds.hdrEngine", "ENGINE"), engineHeaderBounds,
               juce::Justification::centredLeft);

  if (!categoryHeaderBounds.isEmpty()) {
    g.setColour(juce::Colour(kBorder));
    g.drawHorizontalLine(categoryHeaderBounds.getY() - 5, 10.0f,
                         (float)(kLeftColWidth - 11));
    g.setColour(juce::Colour(kMutedText).withAlpha(0.85f));
    g.drawText(TR_ID("quadra:sounds.hdrCategory", "CATEGORY"),
               categoryHeaderBounds, juce::Justification::centredLeft);
  }

  // --- 2-column list header bar ---------------------------------------------
  if (!colHeaderBounds.isEmpty()) {
    g.setColour(juce::Colour(kMutedText).withAlpha(0.75f));
    g.setFont(BoutiqueLookAndFeel::condensedFont(10.0f));
    const int half = (colHeaderBounds.getWidth() - 8) / 2;
    g.drawText(TR_ID("quadra:sounds.colSound", "SOUND"),
               colHeaderBounds.getX() + 10, colHeaderBounds.getY(), half - 10,
               colHeaderBounds.getHeight(), juce::Justification::centredLeft);
    g.drawText(TR_ID("quadra:sounds.colSound", "SOUND"),
               colHeaderBounds.getX() + half + 18, colHeaderBounds.getY(),
               half - 18, colHeaderBounds.getHeight(),
               juce::Justification::centredLeft);
    g.setColour(juce::Colour(kBorder).withAlpha(0.6f));
    g.drawHorizontalLine(colHeaderBounds.getBottom() - 1,
                         (float)colHeaderBounds.getX(),
                         (float)colHeaderBounds.getRight());
  }
}

void QuadraMultiSoundsTab::resized() {
  auto area = getLocalBounds();
  auto strip = area.removeFromTop(kStripHeight).reduced(8, 7);

  editSlotButton.setBounds(strip.removeFromRight(88).withSizeKeepingCentre(88, 30));

  // --- Left column: Hero photo card + compact 2-col filter chips ------------
  auto left = area.removeFromLeft(kLeftColWidth).reduced(10, 10);

  previewCardBounds = left.removeFromTop(kPreviewCardHeight);
  previewLoadButton.setBounds(
      previewCardBounds.withTop(previewCardBounds.getBottom() - 34)
          .reduced(10, 4));
  left.removeFromTop(12);

  // ENGINE section (7 chips in 2 columns).
  engineHeaderBounds = left.removeFromTop(16);
  left.removeFromTop(4);
  constexpr int kChipH = 23;
  constexpr int kChipGap = 4;
  const int halfW = (left.getWidth() - kChipGap) / 2;

  for (int i = 0; i < kNumEnginePills; i += 2) {
    auto row = left.removeFromTop(kChipH);
    if (i + 1 < kNumEnginePills) {
      enginePills[i].setBounds(row.removeFromLeft(halfW));
      row.removeFromLeft(kChipGap);
      enginePills[i + 1].setBounds(row);
    } else {
      enginePills[i].setBounds(row);
    }
    left.removeFromTop(kChipGap);
  }

  left.removeFromTop(10);

  // CATEGORY section (All + 10 real categories = 11 visible chips in 2 columns).
  categoryHeaderBounds = left.removeFromTop(16);
  left.removeFromTop(4);
  const int visibleCats[11] = {0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
  for (int v = 0; v < 11; v += 2) {
    auto row = left.removeFromTop(kChipH);
    if (v + 1 < 11) {
      categoryPills[visibleCats[v]].setBounds(row.removeFromLeft(halfW));
      row.removeFromLeft(kChipGap);
      categoryPills[visibleCats[v + 1]].setBounds(row);
    } else {
      categoryPills[visibleCats[v]].setBounds(row);
    }
    left.removeFromTop(kChipGap);
  }
  categoryPills[1].setBounds(0, 0, 0, 0);

  // --- Right panel: search row + column headers + 2-column sound grid -------
  auto panel = area.reduced(10, 10);
  auto searchRow = panel.removeFromTop(30);
  clearButton.setBounds(searchRow.removeFromRight(56));
  searchRow.removeFromRight(6);
  userOnlyToggle.setBounds(searchRow.removeFromRight(92));
  searchRow.removeFromRight(6);
  countLabel.setBounds(searchRow.removeFromRight(88));
  searchRow.removeFromRight(8);
  searchBox.setBounds(searchRow);
  panel.removeFromTop(8);

  colHeaderBounds = panel.removeFromTop(20);
  panel.removeFromTop(4);

  listBox->setBounds(panel);
  emptyLabel.setBounds(panel);
}

juce::Rectangle<int> QuadraMultiSoundsTab::slotCardBounds(int slot) const {
  auto strip = getLocalBounds().removeFromTop(kStripHeight).reduced(8, 7);
  strip.removeFromRight(88 + 8);
  strip.removeFromLeft(66);
  const int gap = 6;
  const int cardW = (strip.getWidth() - gap * (kNumSlots - 1)) / kNumSlots;
  return {strip.getX() + slot * (cardW + gap), strip.getY(), cardW,
          strip.getHeight()};
}

int QuadraMultiSoundsTab::slotCardAt(juce::Point<int> pos) const {
  for (int s = 0; s < kNumSlots; ++s)
    if (slotCardBounds(s).contains(pos))
      return s;
  return -1;
}

void QuadraMultiSoundsTab::mouseDown(const juce::MouseEvent &e) {
  if (const int s = slotCardAt(e.position.roundToInt()); s >= 0)
    setTargetSlot(s);
}

void QuadraMultiSoundsTab::mouseDoubleClick(const juce::MouseEvent &e) {
  if (const int s = slotCardAt(e.position.roundToInt()); s >= 0) {
    setTargetSlot(s);
    if (onEditSlot)
      onEditSlot(s);
  }
}

void QuadraMultiSoundsTab::timerCallback() { repaint(); }

void QuadraMultiSoundsTab::setTargetSlot(int slot) {
  targetSlot = juce::jlimit(0, kNumSlots - 1, slot);
  updatePreviewTarget();
  repaint();
}

void QuadraMultiSoundsTab::setSearchText(const juce::String &text) {
  searchBox.setText(text, false);
  reapplyFilters();
}

void QuadraMultiSoundsTab::setEngineFilter(int filter) {
  engineFilter = filter;
  for (int i = 0; i < kNumEnginePills; ++i)
    enginePills[i].setToggleState(kEnginePills[i].filter == filter,
                                  juce::dontSendNotification);
  reapplyFilters();
}

void QuadraMultiSoundsTab::setCategoryFilter(int filter) {
  categoryFilter = filter;
  for (int i = 0; i < kNumCatPills; ++i)
    categoryPills[i].setToggleState(i - 1 == filter,
                                    juce::dontSendNotification);
  reapplyFilters();
}

void QuadraMultiSoundsTab::setUserOnly(bool shouldBeUserOnly) {
  userOnly = shouldBeUserOnly;
  userOnlyToggle.setToggleState(userOnly, juce::dontSendNotification);
  reapplyFilters();
}

void QuadraMultiSoundsTab::selectFilteredIndex(int idx) {
  if (filtered.isEmpty()) {
    selectedFilteredIdx = -1;
    updatePreviewTarget();
    return;
  }
  selectedFilteredIdx = juce::jlimit(0, filtered.size() - 1, idx);
  if (listBox != nullptr) {
    const int row = selectedFilteredIdx / kGridCols;
    listBox->scrollToEnsureRowIsOnscreen(row);
    listBox->repaint();
  }
  updatePreviewTarget();
  repaint(previewCardBounds);
}

void QuadraMultiSoundsTab::updatePreviewTarget() {
  const bool hasSelection =
      (selectedFilteredIdx >= 0 && selectedFilteredIdx < filtered.size());
  previewLoadButton.setEnabled(hasSelection);
  if (hasSelection) {
    const auto &e = entries[(size_t)filtered.getUnchecked(selectedFilteredIdx)];
    if (e.isMulti)
      previewLoadButton.setButtonText(TR_ID("quadra:sounds.load", "Load") +
                                      " Multi");
    else
      previewLoadButton.setButtonText(TR_ID("quadra:sounds.load", "Load") +
                                      " -> Slot " +
                                      juce::String(targetSlot + 1));
  } else {
    previewLoadButton.setButtonText(TR_ID("quadra:sounds.load", "Load"));
  }
}

void QuadraMultiSoundsTab::reapplyFilters() {
  filtered.clear();
  const juce::String query = searchBox.getText().toLowerCase().trim();
  const auto &cats = QuadraSoundCatalog::categories();

  for (int i = 0; i < (int)entries.size(); ++i) {
    const auto &e = entries[(size_t)i];
    if (userOnly && !e.isUser)
      continue;
    if (engineFilter == 0 && !e.isMulti)
      continue;
    if (engineFilter >= 1 &&
        (e.isMulti || e.engine != static_cast<EngineType>(engineFilter)))
      continue;
    if (categoryFilter >= 0 && categoryFilter < cats.size() &&
        e.category != cats[categoryFilter])
      continue;
    if (query.isNotEmpty() && !e.name.toLowerCase().contains(query) &&
        !e.category.toLowerCase().contains(query) &&
        !e.provenance.toLowerCase().contains(query))
      continue;
    filtered.add(i);
  }

  for (int i = 0; i < kNumEnginePills; ++i)
    enginePills[i].setToggleState(kEnginePills[i].filter == engineFilter,
                                  juce::dontSendNotification);
  for (int i = 0; i < kNumCatPills; ++i)
    categoryPills[i].setToggleState(i - 1 == categoryFilter,
                                    juce::dontSendNotification);
  userOnlyToggle.setToggleState(userOnly, juce::dontSendNotification);

  hoveredFilteredIdx = -1;
  selectedFilteredIdx = filtered.isEmpty() ? -1 : 0;

  countLabel.setText(juce::String(filtered.size()) + " " +
                         TR_ID("quadra:sounds.count", "sounds"),
                     juce::dontSendNotification);
  emptyLabel.setVisible(filtered.isEmpty());
  listBox->updateContent();
  updatePreviewTarget();
  repaint();
}

bool QuadraMultiSoundsTab::loadRow(int filteredIndex) {
  if (filteredIndex < 0 || filteredIndex >= filtered.size())
    return false;
  selectFilteredIndex(filteredIndex);
  const auto &e = entries[(size_t)filtered.getUnchecked(filteredIndex)];
  const bool ok = QuadraSoundCatalog::loadEntry(proc, targetSlot, e);
  if (ok) {
    if (e.isMulti) {
      for (auto &n : slotLoadedNames)
        n.clear();
    } else if (targetSlot >= 0 && targetSlot < kNumSlots) {
      slotLoadedNames[(size_t)targetSlot] = e.name;
    }
    repaint();
  }
  return ok;
}

bool QuadraMultiSoundsTab::loadSelectedRow() {
  return loadRow(selectedFilteredIdx);
}

void QuadraMultiSoundsTab::refreshLabels() {
  editSlotButton.setButtonText(TR_ID("quadra:sounds.editSlot", "Edit Slot"));
  for (int i = 0; i < kNumEnginePills; ++i)
    enginePills[i].setButtonText(TR_ID(kEnginePills[i].key, kEnginePills[i].en));
  for (int i = 0; i < kNumCatPills; ++i) {
    if (i == 0)
      categoryPills[i].setButtonText(TR_ID("quadra:sounds.all", "All"));
    else
      categoryPills[i].setButtonText(TR_ID(kCatKeys[i - 1], kCatEn[i - 1]));
  }
  searchBox.setTextToShowWhenEmpty(
      TR_ID("quadra:sounds.search", "Search sounds across all 5 engines..."),
      juce::Colour(kMutedText));
  userOnlyToggle.setButtonText(TR_ID("quadra:sounds.userOnly", "User Only"));
  clearButton.setButtonText(TR_ID("quadra:sounds.clear", "Clear"));
  emptyLabel.setText(TR_ID("quadra:sounds.empty", "No matching sounds"),
                     juce::dontSendNotification);
  reapplyFilters();
}

} // namespace quadra::ui
