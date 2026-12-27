#include "QuadraMultiStackTab.h"

#include "BoutiqueLookAndFeel.h"
#include "QuadraHardwareStyle.h"
#include "QuadraPluginProcessor.h"
#include "QuadraSlotRoutingPopover.h"
#include "QuadraUiStyle.h"

namespace quadra::ui {

namespace {
using namespace quadra::ui::style;

constexpr int kAccentRailW = 4;

bool isBlackKey(int note) {
  switch (note % 12) {
  case 1:
  case 3:
  case 6:
  case 8:
  case 10:
    return true;
  default:
    return false;
  }
}

juce::String engineLabel(quadra::EngineType type) {
  const int idx = juce::jlimit(
      0, static_cast<int>(quadra::EngineType::Count) - 1,
      static_cast<int>(type));
  return TR_ID(kEngineComboEntries[idx].id, kEngineComboEntries[idx].en);
}

void drawBrushedLines(juce::Graphics &g, juce::Rectangle<float> r) {
  g.setColour(juce::Colour(0x09ffffff));
  for (float y = r.getY() + 4.0f; y < r.getBottom() - 4.0f; y += 3.0f)
    g.drawHorizontalLine(static_cast<int>(y), r.getX() + 4.0f,
                         r.getRight() - 4.0f);
}

} // namespace

QuadraMultiStackTab::QuadraMultiStackTab(QuadraPluginProcessor &p) : proc(p) {
  for (int s = 0; s < quadra::kNumSlots; ++s) {
    auto &lane = lanes[static_cast<size_t>(s)];

    lane.learnLow.setLookAndFeel(&hw::sharedHwLaf());
    lane.learnLow.setButtonText(TR_ID("quadra:stack.learnLow", "Learn Low"));
    lane.learnLow.setClickingTogglesState(true);
    lane.learnLow.setColour(juce::TextButton::buttonColourId,
                            juce::Colour(0xff232730));
    lane.learnLow.setColour(juce::TextButton::buttonOnColourId,
                            juce::Colour(0xfff0aa3c));
    lane.learnLow.setColour(juce::TextButton::textColourOffId,
                            juce::Colour(0xffcfd6e0));
    lane.learnLow.setColour(juce::TextButton::textColourOnId,
                            juce::Colour(0xff171005));
    lane.learnLow.onClick = [this, s] {
      auto &l = lanes[static_cast<size_t>(s)];
      l.learnLowArmed = l.learnLow.getToggleState();
      if (l.learnLowArmed) {
        l.learnHighArmed = false;
        l.learnHigh.setToggleState(false, juce::dontSendNotification);
      }
    };
    addAndMakeVisible(lane.learnLow);

    lane.learnHigh.setLookAndFeel(&hw::sharedHwLaf());
    lane.learnHigh.setButtonText(
        TR_ID("quadra:stack.learnHigh", "Learn High"));
    lane.learnHigh.setClickingTogglesState(true);
    lane.learnHigh.setColour(juce::TextButton::buttonColourId,
                             juce::Colour(0xff232730));
    lane.learnHigh.setColour(juce::TextButton::buttonOnColourId,
                             juce::Colour(0xfff0aa3c));
    lane.learnHigh.setColour(juce::TextButton::textColourOffId,
                             juce::Colour(0xffcfd6e0));
    lane.learnHigh.setColour(juce::TextButton::textColourOnId,
                             juce::Colour(0xff171005));
    lane.learnHigh.onClick = [this, s] {
      auto &l = lanes[static_cast<size_t>(s)];
      l.learnHighArmed = l.learnHigh.getToggleState();
      if (l.learnHighArmed) {
        l.learnLowArmed = false;
        l.learnLow.setToggleState(false, juce::dontSendNotification);
      }
    };
    addAndMakeVisible(lane.learnHigh);

    style::configureLinear(lane.transpose, -24.0, 24.0, 1.0);
    lane.transpose.setDoubleClickReturnValue(true, 0.0);
    lane.transpose.onValueChange = [this, s] {
      proc.setSlotParamValue(
          s, "transpose",
          static_cast<float>(lanes[static_cast<size_t>(s)].transpose.getValue()));
      repaint();
    };
    addAndMakeVisible(lane.transpose);

    lane.sustain.setLookAndFeel(&hw::sharedHwLaf());
    lane.sustain.setButtonText(TR_ID("quadra:stack.sustain", "Sust"));
    lane.sustain.setTooltip(
        TR_ID("quadra:stack.sustainTip", "Allow Sustain Pedal (CC 64)"));
    lane.sustain.onClick = [this, s] {
      proc.setSlotSustainEnabled(
          s, lanes[static_cast<size_t>(s)].sustain.getToggleState());
    };
    addAndMakeVisible(lane.sustain);

    lane.modWheel.setLookAndFeel(&hw::sharedHwLaf());
    lane.modWheel.setButtonText(TR_ID("quadra:stack.modWheel", "Mod"));
    lane.modWheel.setTooltip(
        TR_ID("quadra:stack.modWheelTip", "Allow Mod Wheel (CC 1)"));
    lane.modWheel.onClick = [this, s] {
      proc.setSlotModWheelEnabled(
          s, lanes[static_cast<size_t>(s)].modWheel.getToggleState());
    };
    addAndMakeVisible(lane.modWheel);

    lane.ccFilter.setLookAndFeel(&hw::sharedHwLaf());
    lane.ccFilter.setButtonText(TR_ID("quadra:stack.ccFilter", "CC"));
    lane.ccFilter.setTooltip(TR_ID("quadra:stack.ccFilterTip",
                                   "Allow other MIDI CCs (drawbars, knobs)"));
    lane.ccFilter.onClick = [this, s] {
      proc.setSlotCcEnabled(
          s, lanes[static_cast<size_t>(s)].ccFilter.getToggleState());
    };
    addAndMakeVisible(lane.ccFilter);
  }
  startTimerHz(30);
}

QuadraMultiStackTab::~QuadraMultiStackTab() {
  stopTimer();
  for (auto &l : lanes) {
    l.learnLow.setLookAndFeel(nullptr);
    l.learnHigh.setLookAndFeel(nullptr);
    l.sustain.setLookAndFeel(nullptr);
    l.modWheel.setLookAndFeel(nullptr);
    l.ccFilter.setLookAndFeel(nullptr);
  }
}

juce::Rectangle<int> QuadraMultiStackTab::rulerBounds() const {
  auto content = getLocalBounds().reduced(kWalnutW + 6, 4);
  return content.removeFromTop(kRulerHeight)
      .withTrimmedLeft(kControlStripW + kTrackGap);
}

juce::Rectangle<int> QuadraMultiStackTab::laneBounds(int slot) const {
  auto area = getLocalBounds()
                  .reduced(kWalnutW + 6, 4)
                  .withTrimmedTop(kRulerHeight + 8);
  const int laneH =
      juce::jmax(76, (area.getHeight() - kLaneGap * (quadra::kNumSlots - 1)) /
                         quadra::kNumSlots);
  for (int s = 0; s < slot; ++s)
    area.removeFromTop(laneH + kLaneGap);
  return area.removeFromTop(laneH);
}

juce::Rectangle<int> QuadraMultiStackTab::zoneTrackBounds(int slot) const {
  return laneBounds(slot).withTrimmedLeft(kControlStripW + kTrackGap);
}

int QuadraMultiStackTab::noteAtX(int x) const {
  const auto ruler = rulerBounds();
  if (ruler.getWidth() <= 0)
    return 0;
  const float frac =
      juce::jlimit(0.0f, 1.0f, static_cast<float>(x - ruler.getX()) /
                                   static_cast<float>(ruler.getWidth()));
  return juce::jlimit(0, 127, static_cast<int>(frac * 127.0f + 0.5f));
}

int QuadraMultiStackTab::xAtNote(int note) const {
  const auto ruler = rulerBounds();
  return ruler.getX() +
         static_cast<int>(juce::jlimit(0, 128, note) /
                          128.0 * ruler.getWidth());
}

void QuadraMultiStackTab::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(0xff0b0d11));

  // Rich walnut side cheeks matching Mixer & Grand 73.
  auto outer = getLocalBounds();
  hw::drawWalnutRail(g, outer.removeFromLeft(kWalnutW).toFloat());
  hw::drawWalnutRail(g, outer.removeFromRight(kWalnutW).toFloat());

  auto content = getLocalBounds().reduced(kWalnutW + 6, 4);

  // Riveted brass header plaque above the left control column.
  auto hdrArea = content.removeFromTop(kRulerHeight)
                     .removeFromLeft(kControlStripW)
                     .reduced(2, 8);
  hw::drawBrassNameplate(
      g, hdrArea.toFloat(),
      TR_ID("quadra:stack.header", "KEY ZONES & TRANSPOSE").toUpperCase(),
      11.2f);

  // --- 3D-shaded 10-octave Piano Keyboard Ruler (1:1 with zone tracks) ------
  const auto ruler = rulerBounds();
  const auto rf = ruler.toFloat();
  g.setColour(juce::Colour(0xff090b0f));
  g.fillRoundedRectangle(rf.expanded(1.5f), 4.0f);

  // Crimson felt rail along the top of the keybed (matching Grand 73).
  const int feltH = 4;
  g.setColour(juce::Colour(0xff781a18));
  g.fillRect(ruler.getX(), ruler.getY(), ruler.getWidth(), feltH);
  g.setColour(juce::Colour(0x55000000));
  g.drawHorizontalLine(ruler.getY() + feltH, static_cast<float>(ruler.getX()),
                       static_cast<float>(ruler.getRight()));

  const int keyTop = ruler.getY() + feltH;
  const int keyH = ruler.getHeight() - feltH;
  const int blackH = (keyH * 60) / 100;

  // Pass 1: 3D-shaded ivory white keys.
  for (int note = 0; note < 128; ++note) {
    const int x0 = xAtNote(note);
    const int x1 = xAtNote(note + 1);
    const int w = juce::jmax(1, x1 - x0);
    juce::ColourGradient ivory(juce::Colour(0xfff4efe3),
                               static_cast<float>(x0),
                               static_cast<float>(keyTop),
                               juce::Colour(0xffcfc6b4),
                               static_cast<float>(x0),
                               static_cast<float>(ruler.getBottom()), false);
    g.setGradientFill(ivory);
    g.fillRect(x0, keyTop, w, keyH);
    if (!isBlackKey(note)) {
      g.setColour(juce::Colour(0x3014171c));
      g.drawVerticalLine(x0, static_cast<float>(keyTop),
                         static_cast<float>(ruler.getBottom()));
    }
  }

  // Pass 2: Raised 3D ebony black keys with drop shadow & top bevel.
  for (int note = 0; note < 128; ++note) {
    if (!isBlackKey(note))
      continue;
    const int x0 = xAtNote(note);
    const int x1 = xAtNote(note + 1);
    const int w = juce::jmax(2, x1 - x0);
    g.setColour(juce::Colour(0x55000000));
    g.fillRect(x0 + 1, keyTop + 1, w, blackH + 1);
    juce::ColourGradient ebony(juce::Colour(0xff343840),
                               static_cast<float>(x0),
                               static_cast<float>(keyTop),
                               juce::Colour(0xff111318),
                               static_cast<float>(x0),
                               static_cast<float>(keyTop + blackH), false);
    g.setGradientFill(ebony);
    g.fillRect(x0, keyTop, w, blackH);
    g.setColour(juce::Colour(0x28ffffff));
    g.drawLine(static_cast<float>(x0 + 1), static_cast<float>(keyTop + 1),
               static_cast<float>(x0 + 1),
               static_cast<float>(keyTop + blackH - 2), 0.7f);
  }

  // Octave markers (C-2..C8) in crisp DIN 1451.
  g.setFont(hw::silkscreenFont(9.2f, true, 0.02f));
  for (int note = 0; note < 128; note += 12) {
    const int x = xAtNote(note);
    g.setColour(juce::Colour(0x70222630));
    g.drawVerticalLine(x, static_cast<float>(keyTop),
                       static_cast<float>(ruler.getBottom()));
    g.setColour(juce::Colour(0xff1c1812));
    g.drawText(QuadraSlotRoutingPopover::noteName(note), x + 2,
               ruler.getBottom() - 14, 30, 12, juce::Justification::left);
  }
  g.setColour(juce::Colour(0xff3b404a));
  g.drawRoundedRectangle(rf, 3.0f, 1.0f);

  // --- 4 Slot Lanes: Brushed Hardware Card + Recessed Glass Key-Zone Well ---
  for (int s = 0; s < quadra::kNumSlots; ++s) {
    const auto lane = laneBounds(s);
    const auto ctrlCard = lane.withWidth(kControlStripW);
    const auto track = zoneTrackBounds(s);

    const auto &r = proc.getSlotRouting(s);
    const int lo = r.keyLow.load();
    const int hi = r.keyHigh.load();
    const int tr = r.transpose.load();
    const auto engine = proc.getSlotEngine(s);
    const bool filled = engine != quadra::EngineType::Empty;
    const juce::Colour slotCol(kSlotColours[static_cast<size_t>(s)]);

    // 1. Left brushed dark-metal hardware control card.
    const auto cf = ctrlCard.toFloat();
    if (filled) {
      juce::ColourGradient face(juce::Colour(0xff252a33), cf.getX(), cf.getY(),
                                juce::Colour(0xff151920), cf.getRight(),
                                cf.getBottom(), false);
      g.setGradientFill(face);
    } else {
      juce::ColourGradient face(juce::Colour(0xff191c22), cf.getX(), cf.getY(),
                                juce::Colour(0xff111419), cf.getRight(),
                                cf.getBottom(), false);
      g.setGradientFill(face);
    }
    g.fillRoundedRectangle(cf, 5.0f);
    drawBrushedLines(g, cf);
    g.setColour(filled ? juce::Colour(0xff38404e)
                       : juce::Colour(0xff252a33));
    g.drawRoundedRectangle(cf.reduced(0.5f), 5.0f, 1.1f);
    g.setColour(juce::Colour(0x18ffffff));
    g.drawLine(cf.getX() + 8.0f, cf.getY() + 1.2f, cf.getRight() - 8.0f,
               cf.getY() + 1.2f, 0.9f);

    // 4 slotted brass corner screws.
    hw::drawBrassScrew(g, cf.getX() + 7.0f, cf.getY() + 7.0f, 2.6f);
    hw::drawBrassScrew(g, cf.getRight() - 7.0f, cf.getY() + 7.0f, 2.6f);
    hw::drawBrassScrew(g, cf.getX() + 7.0f, cf.getBottom() - 7.0f, 2.6f);
    hw::drawBrassScrew(g, cf.getRight() - 7.0f, cf.getBottom() - 7.0f, 2.6f);

    // Left slot-colored accent rail.
    g.setColour(filled ? slotCol : juce::Colour(kRailDim));
    g.fillRoundedRectangle(cf.getX() + 2.0f, cf.getY() + 14.0f,
                           static_cast<float>(kAccentRailW),
                           cf.getHeight() - 28.0f, 2.0f);

    // Top metadata row: [1] ENGINE NAME    [C-2..G8 pill]
    auto headerRow =
        ctrlCard.reduced(14, 9).withTrimmedLeft(kAccentRailW).removeFromTop(21);
    auto badge = headerRow.removeFromLeft(21);
    g.setColour(filled ? slotCol.withAlpha(0.22f) : juce::Colour(0xff101318));
    g.fillRoundedRectangle(badge.toFloat(), 4.0f);
    g.setColour(filled ? slotCol : juce::Colour(0xff4a5260));
    g.drawRoundedRectangle(badge.toFloat().reduced(0.5f), 4.0f, 0.9f);
    g.setColour(filled ? slotCol.brighter(0.2f) : juce::Colour(kMutedText));
    g.setFont(hw::silkscreenFont(11.5f, true, 0.02f));
    g.drawText(juce::String(s + 1), badge, juce::Justification::centred);
    headerRow.removeFromLeft(7);

    auto rangePill = headerRow.removeFromRight(88);
    g.setColour(juce::Colour(filled ? 0xfff0e6d2 : kMutedText));
    g.setFont(hw::silkscreenFont(12.2f, true, 0.05f));
    g.drawText(engineLabel(engine).toUpperCase(), headerRow,
               juce::Justification::centredLeft, true);

    hw::drawReadoutPill(
        g, rangePill.toFloat(),
        QuadraSlotRoutingPopover::noteName(lo) + ".." +
            QuadraSlotRoutingPopover::noteName(hi),
        filled ? slotCol.brighter(0.25f) : juce::Colour(0xff7f8792), 10.0f);

    // Bottom row: TRANSPOSE DIN label + recessed readout pill.
    auto trRow = ctrlCard.reduced(14, 9)
                     .withTrimmedLeft(kAccentRailW)
                     .removeFromBottom(20);
    g.setColour(juce::Colour(0xffb8b0a0));
    g.setFont(hw::silkscreenFont(9.4f, true, 0.08f));
    g.drawText(TR_ID("quadra:stack.transpose", "TRANSPOSE").toUpperCase(),
               trRow.removeFromLeft(70), juce::Justification::centredLeft);
    const juce::String trStr =
        (tr > 0 ? "+" : "") + juce::String(tr) + " st";
    hw::drawReadoutPill(
        g, trRow.removeFromRight(48).toFloat(), trStr,
        tr != 0 ? juce::Colour(0xfff5c058) : juce::Colour(0xffd2d8e0), 9.8f);

    // 2. Right recessed glass key-zone well (zero overlapping controls).
    const auto tf = track.toFloat();
    hw::drawRecessedGlassFrame(g, tf);
    const auto innerTrack = tf.reduced(2.0f);

    // Vertical octave grid lines matching the 3D keyboard ruler above.
    g.setColour(juce::Colour(0x18ffffff));
    for (int note = 12; note < 128; note += 12) {
      const int x = xAtNote(note);
      g.drawVerticalLine(x, innerTrack.getY() + 2.0f,
                         innerTrack.getBottom() - 2.0f);
    }

    // Glowing key-zone bar.
    const int x0 = xAtNote(lo);
    const int x1 = xAtNote(hi + 1);
    auto zone = juce::Rectangle<int>(x0, track.getY() + 8,
                                     juce::jmax(10, x1 - x0),
                                     track.getHeight() - 16);
    const auto zf = zone.toFloat();
    if (filled) {
      g.setColour(slotCol.withAlpha(0.18f));
      g.fillRoundedRectangle(zf.expanded(2.0f), 6.0f);
      juce::ColourGradient barGrad(slotCol.withAlpha(0.46f), zf.getX(),
                                   zf.getY(), slotCol.withAlpha(0.18f),
                                   zf.getX(), zf.getBottom(), false);
      g.setGradientFill(barGrad);
      g.fillRoundedRectangle(zf, 4.5f);
      g.setColour(slotCol.brighter(0.25f));
      g.drawRoundedRectangle(zf, 4.5f, 1.4f);
    } else {
      g.setColour(slotCol.withAlpha(0.10f));
      g.fillRoundedRectangle(zf, 4.5f);
      g.setColour(slotCol.withAlpha(0.32f));
      g.drawRoundedRectangle(zf, 4.5f, 1.0f);
    }

    // Machined metallic edge drag handles with grip dots.
    g.setColour(slotCol.withAlpha(filled ? 0.96f : 0.35f));
    g.fillRoundedRectangle(zf.getX(), zf.getY() + 4.0f, 6.0f,
                           zf.getHeight() - 8.0f, 2.0f);
    g.fillRoundedRectangle(zf.getRight() - 6.0f, zf.getY() + 4.0f, 6.0f,
                           zf.getHeight() - 8.0f, 2.0f);
    if (filled) {
      const float cy = zf.getCentreY();
      g.setColour(juce::Colour(0xff14171c).withAlpha(0.8f));
      for (float dy : {-7.0f, 0.0f, 7.0f}) {
        g.fillEllipse(zf.getX() + 2.0f, cy + dy - 1.0f, 2.0f, 2.0f);
        g.fillEllipse(zf.getRight() - 4.0f, cy + dy - 1.0f, 2.0f, 2.0f);
      }
    }

    // Clean DIN zone label inside the bar when wide enough.
    if (zone.getWidth() >= 110) {
      g.setColour(juce::Colour(filled ? 0xfff5ebd8 : 0xff8a929e));
      g.setFont(hw::silkscreenFont(11.4f, true, 0.06f));
      g.drawText(QuadraSlotRoutingPopover::noteName(lo) + "  -  " +
                     QuadraSlotRoutingPopover::noteName(hi),
                 zone.reduced(14, 0), juce::Justification::centredLeft, false);
    }

    hw::drawDiagonalGlassSheen(g, innerTrack);
  }
}

void QuadraMultiStackTab::resized() {
  for (int s = 0; s < quadra::kNumSlots; ++s) {
    auto ctrlCard = laneBounds(s).withWidth(kControlStripW);
    auto inner = ctrlCard.reduced(14, 9).withTrimmedLeft(kAccentRailW);
    inner.removeFromTop(25); // slot badge + engine + range pill

    auto &l = lanes[static_cast<size_t>(s)];

    // Bottom row: [TRANSPOSE label] [slider] [+0 st pill]
    auto trRow = inner.removeFromBottom(20);
    trRow.removeFromLeft(72);
    trRow.removeFromRight(52);
    l.transpose.setBounds(trRow);

    // Middle rows: [Learn Low] [Learn High] + [SUST] [MOD] [CC] keycaps
    auto midArea = inner;
    auto btnRow = midArea.removeFromTop(24);
    const int halfBtn = (btnRow.getWidth() - 6) / 2;
    l.learnLow.setBounds(btnRow.removeFromLeft(halfBtn));
    btnRow.removeFromLeft(6);
    l.learnHigh.setBounds(btnRow);
    midArea.removeFromTop(5);

    auto filterRow = midArea.removeFromTop(22);
    const int thirdBtn = (filterRow.getWidth() - 10) / 3;
    l.sustain.setBounds(filterRow.removeFromLeft(thirdBtn));
    filterRow.removeFromLeft(5);
    l.modWheel.setBounds(filterRow.removeFromLeft(thirdBtn));
    filterRow.removeFromLeft(5);
    l.ccFilter.setBounds(filterRow);
  }
}

void QuadraMultiStackTab::mouseDown(const juce::MouseEvent &e) {
  dragSlot = -1;
  dragEdge = -1;
  for (int s = 0; s < quadra::kNumSlots; ++s) {
    const auto track = zoneTrackBounds(s);
    if (!track.contains(e.getPosition()))
      continue;
    const auto &r = proc.getSlotRouting(s);
    const int xLo = xAtNote(r.keyLow.load());
    const int xHi = xAtNote(r.keyHigh.load() + 1);
    const int x = e.getPosition().x;
    if (std::abs(x - xLo) <= 8) {
      dragSlot = s;
      dragEdge = 0;
    } else if (std::abs(x - xHi) <= 8) {
      dragSlot = s;
      dragEdge = 1;
    } else if (x > xLo && x < xHi) {
      dragSlot = s;
      dragEdge = (x - xLo < xHi - x) ? 0 : 1;
    }
    if (dragSlot >= 0)
      break;
  }
}

void QuadraMultiStackTab::mouseDrag(const juce::MouseEvent &e) {
  if (dragSlot < 0)
    return;
  const int note = noteAtX(e.getPosition().x);
  auto &r = proc.getSlotRouting(dragSlot);
  const int lo = r.keyLow.load();
  const int hi = r.keyHigh.load();
  if (dragEdge == 0)
    proc.setSlotKeyRange(dragSlot, juce::jmin(note, hi), hi);
  else
    proc.setSlotKeyRange(dragSlot, lo, juce::jmax(note, lo));
  repaint();
}

void QuadraMultiStackTab::mouseUp(const juce::MouseEvent &) {
  dragSlot = -1;
  dragEdge = -1;
}

void QuadraMultiStackTab::refreshControls() {
  for (int s = 0; s < quadra::kNumSlots; ++s) {
    auto &l = lanes[static_cast<size_t>(s)];
    const auto &r = proc.getSlotRouting(s);
    if (!l.transpose.isMouseButtonDown())
      l.transpose.setValue(r.transpose.load(), juce::dontSendNotification);
    l.sustain.setToggleState(r.sustainEnabled.load(),
                             juce::dontSendNotification);
    l.modWheel.setToggleState(r.modWheelEnabled.load(),
                              juce::dontSendNotification);
    l.ccFilter.setToggleState(r.ccEnabled.load(), juce::dontSendNotification);
  }
}

void QuadraMultiStackTab::refreshLabels() {
  for (auto &l : lanes) {
    l.learnLow.setButtonText(TR_ID("quadra:stack.learnLow", "Learn Low"));
    l.learnHigh.setButtonText(TR_ID("quadra:stack.learnHigh", "Learn High"));
    l.sustain.setButtonText(TR_ID("quadra:stack.sustain", "Sust"));
    l.modWheel.setButtonText(TR_ID("quadra:stack.modWheel", "Mod"));
    l.ccFilter.setButtonText(TR_ID("quadra:stack.ccFilter", "CC"));
  }
  repaint();
}

void QuadraMultiStackTab::timerCallback() {
  // MIDI learn: capture the next played note for armed lanes.
  for (int s = 0; s < quadra::kNumSlots; ++s) {
    auto &l = lanes[static_cast<size_t>(s)];
    if (!l.learnLowArmed && !l.learnHighArmed)
      continue;
    const int note = proc.getAndClearLastInputNote();
    if (note < 0)
      continue;
    const auto &r = proc.getSlotRouting(s);
    if (l.learnLowArmed) {
      proc.setSlotKeyRange(s, juce::jmin(note, r.keyHigh.load()),
                           r.keyHigh.load());
      l.learnLowArmed = false;
      l.learnLow.setToggleState(false, juce::dontSendNotification);
    } else {
      proc.setSlotKeyRange(s, r.keyLow.load(),
                           juce::jmax(note, r.keyLow.load()));
      l.learnHighArmed = false;
      l.learnHigh.setToggleState(false, juce::dontSendNotification);
    }
  }
  refreshControls();
  repaint();
}

} // namespace quadra::ui
