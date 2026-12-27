#include "QuadraMultiMixerTab.h"

#include "BoutiqueLookAndFeel.h"
#include "QuadraHardwareStyle.h"
#include "QuadraPluginProcessor.h"
#include "QuadraUiStyle.h"
#include "Synth/SoundFont/ui/NowPlayingThumbResolver.h"

#include <cmath>

namespace quadra::ui {

namespace {
using namespace quadra::ui::style;

constexpr int kWalnutCheekW = 14;
constexpr int kStripGap = 6;
constexpr int kNumOutputBuses = 4;

const char *kOutIds[4] = {"quadra:mixer.outA", "quadra:mixer.outB",
                          "quadra:mixer.outC", "quadra:mixer.outD"};
const char *kOutEn[4] = {"Out A", "Out B", "Out C", "Out D"};
const char *kAuxIds[quadra::kNumAuxRacks] = {
    "quadra:mixer.aux1", "quadra:mixer.aux2", "quadra:mixer.aux3"};
const char *kAuxEn[quadra::kNumAuxRacks] = {"AUX 1", "AUX 2", "AUX 3"};

juce::String formatPanShort(float pan) {
  const int pct = static_cast<int>(std::round(pan * 100.0f));
  if (std::abs(pct) <= 1)
    return "C";
  return (pct < 0 ? "L" : "R") + juce::String(std::abs(pct));
}

juce::Image loadEngineThumb(quadra::EngineType engine) {
  const char *id = nullptr;
  switch (engine) {
  case quadra::EngineType::SoundFont:
  case quadra::EngineType::Grand73:   id = "grand_piano"; break;
  case quadra::EngineType::B3Organ:   id = "rock_b3"; break;
  case quadra::EngineType::EpPiano:   id = "rhodes"; break;
  case quadra::EngineType::FmSynth:   id = "fm_synth"; break;
  case quadra::EngineType::VaSynth:   id = "analog_synth"; break;
  default: return {};
  }
  const auto blob = Fanfare::NowPlayingThumbs::forThumbnailId(id);
  if (!blob.isValid())
    return {};
  return juce::ImageFileFormat::loadFrom(blob.data, blob.size);
}

void drawVerticalDbScale(juce::Graphics &g, juce::Rectangle<int> faderRect,
                         bool active) {
  const float top = static_cast<float>(faderRect.getY() + 8);
  const float bot = static_cast<float>(faderRect.getBottom() - 8);
  const float h = juce::jmax(1.0f, bot - top);
  struct Tick {
    float norm;
    const char *lbl;
  };
  static constexpr Tick kTicks[6] = {{1.00f, "+2"}, {0.80f, "0"},
                                     {0.50f, "-6"}, {0.25f, "-12"},
                                     {0.10f, "-24"}, {0.00f, "-inf"}};
  g.setFont(hw::silkscreenFont(8.4f, false, 0.02f));
  for (const auto &tk : kTicks) {
    const float y = bot - tk.norm * h;
    const bool zeroDb = (tk.norm > 0.78f && tk.norm < 0.82f);
    g.setColour(zeroDb
                    ? juce::Colour(0xffe5a83b).withAlpha(active ? 0.9f : 0.35f)
                    : juce::Colour(0xff525a66).withAlpha(active ? 0.85f : 0.35f));
    g.drawHorizontalLine(static_cast<int>(std::round(y)),
                         static_cast<float>(faderRect.getX() - 5),
                         static_cast<float>(faderRect.getX() - 1));
    g.setColour(zeroDb
                    ? juce::Colour(0xffe5a83b).withAlpha(active ? 0.95f : 0.45f)
                    : juce::Colour(0xffb4bcc8).withAlpha(active ? 0.75f : 0.32f));
    g.drawText(tk.lbl, faderRect.getX() - 30, static_cast<int>(y - 5.5f), 24,
               11, juce::Justification::centredRight);
  }
}

void drawBrushedMetalLines(juce::Graphics &g, juce::Rectangle<float> r) {
  g.setColour(juce::Colour(0x09ffffff));
  for (float y = r.getY() + 4.0f; y < r.getBottom() - 4.0f; y += 3.0f)
    g.drawHorizontalLine(static_cast<int>(y), r.getX() + 4.0f,
                         r.getRight() - 4.0f);
}

} // namespace

// ---------------------------------------------------------------------------
// Vertical Channel Strip (Slots 1..4)
// ---------------------------------------------------------------------------
class QuadraMultiMixerTab::ChannelStrip : public juce::Component {
public:
  ChannelStrip(QuadraPluginProcessor &procIn, int slotIn,
               std::function<void(int)> onEditSlotIn)
      : proc(procIn), slot(slotIn), onEditSlot(std::move(onEditSlotIn)) {
    style::fillEngineCombo(engineBox);
    engineBox.onChange = [this] {
      proc.setSlotEngine(
          slot, quadra::clampEngineType(engineBox.getSelectedId() - 1));
      refreshThumb();
      repaint();
    };
    addAndMakeVisible(engineBox);

    editButton.setLookAndFeel(&hw::sharedHwLaf());
    editButton.setButtonText(TR_ID("quadra:mixer.edit", "EDIT"));
    editButton.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff252a33));
    editButton.setColour(juce::TextButton::textColourOffId,
                         juce::Colour(0xffecdcc0));
    editButton.onClick = [this] {
      if (onEditSlot)
        onEditSlot(slot);
    };
    addAndMakeVisible(editButton);

    channelBox.addItem(TR_ID("quadra:routing.all", "Omni"), 1);
    for (int ch = 1; ch <= 16; ++ch)
      channelBox.addItem("Ch " + juce::String(ch), ch + 1);
    channelBox.onChange = [this] {
      proc.setSlotParamValue(
          slot, "midiCh", static_cast<float>(channelBox.getSelectedId() - 1));
    };
    addAndMakeVisible(channelBox);

    for (int b = 0; b < kNumOutputBuses; ++b)
      outBox.addItem(TR_ID(kOutIds[b], kOutEn[b]), b + 1);
    outBox.onChange = [this] {
      proc.setSlotParamValue(
          slot, "outBus", static_cast<float>(outBox.getSelectedId() - 1));
      repaint();
    };
    addAndMakeVisible(outBox);

    const juce::uint32 auxAccents[quadra::kNumAuxRacks] = {
        0xff52c4e8, 0xff59d69c, 0xffe5a83b};
    for (int a = 0; a < quadra::kNumAuxRacks; ++a) {
      auto &knob = auxKnobs[static_cast<size_t>(a)];
      hw::configureHwKnob(knob, 0.0, 1.0, 0.005, auxAccents[a]);
      knob.setDoubleClickReturnValue(true, 0.0);
      knob.onValueChange = [this, a] {
        proc.setSlotParamValue(
            slot, "aux" + juce::String(a + 1),
            static_cast<float>(auxKnobs[static_cast<size_t>(a)].getValue()));
        repaint();
      };
      addAndMakeVisible(knob);
    }

    hw::configureHwKnob(panKnob, -1.0, 1.0, 0.01, 0xfff0a942);
    panKnob.setDoubleClickReturnValue(true, 0.0);
    panKnob.onValueChange = [this] {
      proc.setSlotParamValue(slot, "pan",
                             static_cast<float>(panKnob.getValue()));
      repaint();
    };
    addAndMakeVisible(panKnob);

    muteButton.setLookAndFeel(&hw::sharedHwLaf());
    muteButton.setButtonText(TR_ID("quadra:mixer.mute", "M"));
    muteButton.setClickingTogglesState(true);
    muteButton.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff232730));
    muteButton.setColour(juce::TextButton::buttonOnColourId,
                         juce::Colour(0xffd94136));
    muteButton.setColour(juce::TextButton::textColourOffId,
                         juce::Colour(0xffc8cfd8));
    muteButton.setColour(juce::TextButton::textColourOnId,
                         juce::Colour(0xfffff6f2));
    muteButton.onClick = [this] {
      proc.setSlotParamValue(slot, "mute",
                             muteButton.getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible(muteButton);

    soloButton.setLookAndFeel(&hw::sharedHwLaf());
    soloButton.setButtonText(TR_ID("quadra:mixer.solo", "S"));
    soloButton.setClickingTogglesState(true);
    soloButton.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff232730));
    soloButton.setColour(juce::TextButton::buttonOnColourId,
                         juce::Colour(0xfff0aa3c));
    soloButton.setColour(juce::TextButton::textColourOffId,
                         juce::Colour(0xffc8cfd8));
    soloButton.setColour(juce::TextButton::textColourOnId,
                         juce::Colour(0xff171005));
    soloButton.onClick = [this] {
      proc.setSlotParamValue(slot, "solo",
                             soloButton.getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible(soloButton);

    hw::configureHwVerticalFader(levelSlider, 0.0, 1.0, 0.001, false);
    levelSlider.setDoubleClickReturnValue(true, 0.8);
    levelSlider.onValueChange = [this] {
      proc.setSlotParamValue(slot, "level",
                             static_cast<float>(levelSlider.getValue()));
      repaint();
    };
    addAndMakeVisible(levelSlider);

    refreshFromProcessor();
    refreshThumb();
  }

  ~ChannelStrip() override {
    editButton.setLookAndFeel(nullptr);
    muteButton.setLookAndFeel(nullptr);
    soloButton.setLookAndFeel(nullptr);
    panKnob.setLookAndFeel(nullptr);
    levelSlider.setLookAndFeel(nullptr);
    for (auto &k : auxKnobs)
      k.setLookAndFeel(nullptr);
  }

  void paint(juce::Graphics &g) override {
    const auto bounds = getLocalBounds().toFloat();
    const auto engine = proc.getSlotEngine(slot);
    const bool filled = (engine != quadra::EngineType::Empty);
    const auto slotCol = juce::Colour(kSlotColours[static_cast<size_t>(slot)]);

    // Machined brushed-charcoal studio console channel faceplate.
    if (filled) {
      juce::ColourGradient face(juce::Colour(0xff252a33), bounds.getX(),
                                bounds.getY(), juce::Colour(0xff151920),
                                bounds.getRight(), bounds.getBottom(), false);
      g.setGradientFill(face);
    } else {
      juce::ColourGradient face(juce::Colour(0xff191c22), bounds.getX(),
                                bounds.getY(), juce::Colour(0xff111419),
                                bounds.getRight(), bounds.getBottom(), false);
      g.setGradientFill(face);
    }
    g.fillRoundedRectangle(bounds, 5.0f);
    drawBrushedMetalLines(g, bounds);

    g.setColour(filled ? juce::Colour(0xff38404e)
                       : juce::Colour(0xff252a33));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 5.0f, 1.1f);
    g.setColour(juce::Colour(0x1affffff));
    g.drawLine(bounds.getX() + 6.0f, bounds.getY() + 1.2f,
               bounds.getRight() - 6.0f, bounds.getY() + 1.2f, 0.9f);

    // 4 slotted brass corner chassis screws.
    hw::drawBrassScrew(g, bounds.getX() + 7.5f, bounds.getY() + 7.5f, 2.8f);
    hw::drawBrassScrew(g, bounds.getRight() - 7.5f, bounds.getY() + 7.5f, 2.8f);
    hw::drawBrassScrew(g, bounds.getX() + 7.5f, bounds.getBottom() - 7.5f, 2.8f);
    hw::drawBrassScrew(g, bounds.getRight() - 7.5f, bounds.getBottom() - 7.5f, 2.8f);

    // Top slot-color accent rail.
    g.setColour(filled ? slotCol : juce::Colour(kRailDim));
    g.fillRoundedRectangle(bounds.getX() + 16.0f, bounds.getY() + 2.0f,
                           bounds.getWidth() - 32.0f, 3.0f, 1.5f);

    // Backlit scribble strip with instrument thumbnail & recessed glass frame.
    if (!scribbleBounds.isEmpty()) {
      const auto sf = scribbleBounds.toFloat();
      hw::drawRecessedGlassFrame(g, sf);
      if (thumbImage.isValid() && filled) {
        g.saveState();
        juce::Path clip;
        clip.addRoundedRectangle(sf.reduced(1.2f), 3.2f);
        g.reduceClipRegion(clip);
        g.setOpacity(0.54f);
        g.drawImage(thumbImage, sf.reduced(1.2f),
                    juce::RectanglePlacement::fillDestination);
        g.restoreState();
        juce::ColourGradient veil(juce::Colour(0x88090c10), sf.getX(), sf.getY(),
                                  juce::Colour(0xc8090c10), sf.getX(),
                                  sf.getBottom(), false);
        g.setGradientFill(veil);
        g.fillRoundedRectangle(sf.reduced(1.2f), 3.2f);
      }
      g.setColour(filled ? slotCol.withAlpha(0.65f) : juce::Colour(0xff2c323c));
      g.drawRoundedRectangle(sf, 4.5f, 1.0f);

      const juce::String title =
          juce::String(slot + 1) + juce::String::fromUTF8(" \xc2\xb7 ") +
          juce::String(quadra::engineTypeDisplayName(engine)).toUpperCase();
      g.setColour(juce::Colour(filled ? 0xfff2e8d4 : kMutedText));
      g.setFont(hw::silkscreenFont(11.4f, true, 0.05f));
      g.drawText(title, scribbleBounds.reduced(7, 2).withTrimmedRight(12),
                 juce::Justification::centredLeft, true);

      // Glowing activity LED.
      const float lx = sf.getRight() - 9.0f;
      const float ly = sf.getCentreY();
      const juce::Colour ledCol =
          filled ? (peak > 0.002f ? juce::Colour(0xfff0aa3c)
                                  : juce::Colour(kDotActive))
                 : juce::Colour(kDotIdle);
      if (filled && peak > 0.002f) {
        g.setColour(ledCol.withAlpha(0.38f));
        g.fillEllipse(lx - 5.0f, ly - 5.0f, 10.0f, 10.0f);
      }
      g.setColour(ledCol);
      g.fillEllipse(lx - 2.6f, ly - 2.6f, 5.2f, 5.2f);
    }

    // CH / OUT DIN silkscreen micro-labels + fallback indicator.
    g.setColour(juce::Colour(0xffb8b0a0));
    g.setFont(hw::silkscreenFont(9.0f, true, 0.08f));
    g.drawText(TR_ID("quadra:mixer.ch", "CH"), chLabelBounds,
               juce::Justification::centredLeft);
    g.drawText(TR_ID("quadra:mixer.out", "OUT"), outLabelBounds,
               juce::Justification::centredLeft);

    const int chosenBus = proc.getSlotRouting(slot).outputBus.load();
    if (chosenBus > 0 && !proc.isOutputBusEnabled(chosenBus)) {
      g.setColour(juce::Colour(kAccent));
      g.setFont(hw::silkscreenFont(8.5f, true, 0.04f));
      g.drawText("-> A", outLabelBounds, juce::Justification::centredRight);
    }

    // Aux bank DIN labels & recessed % readout pills.
    for (int a = 0; a < quadra::kNumAuxRacks; ++a) {
      const int pct = static_cast<int>(
          std::round(auxKnobs[static_cast<size_t>(a)].getValue() * 100.0));
      auto lblBox = auxLabelBounds[static_cast<size_t>(a)];
      auto pillBox = lblBox.removeFromRight(38).withSizeKeepingCentre(38, 16);
      g.setColour(juce::Colour(pct > 0 ? 0xffecdcc0 : 0xff9aa2ae));
      g.setFont(hw::silkscreenFont(9.5f, true, 0.07f));
      g.drawText(TR_ID(kAuxIds[a], kAuxEn[a]), lblBox,
                 juce::Justification::centredLeft);
      hw::drawReadoutPill(g, pillBox.toFloat(), juce::String(pct) + "%",
                          pct > 0 ? juce::Colour(0xfff0c474)
                                  : juce::Colour(0xff8a929e),
                          9.2f);
    }

    // PAN label + recessed readout pill.
    if (!panLabelBounds.isEmpty()) {
      auto pr = panLabelBounds;
      auto pill = pr.removeFromRight(42).withSizeKeepingCentre(42, 15);
      g.setColour(juce::Colour(0xffb8b0a0));
      g.setFont(hw::silkscreenFont(9.2f, true, 0.08f));
      g.drawText(TR_ID("quadra:mixer.pan", "PAN"), pr,
                 juce::Justification::centredRight);
      hw::drawReadoutPill(
          g, pill.toFloat(),
          formatPanShort(static_cast<float>(panKnob.getValue())),
          juce::Colour(0xffecdcc0), 9.2f);
    }

    // Recessed fader bay + DIN dB scale + LED meter.
    if (!faderBayBounds.isEmpty()) {
      const auto fb = faderBayBounds.toFloat();
      g.setColour(juce::Colour(0x7007090d));
      g.fillRoundedRectangle(fb, 5.0f);
      g.setColour(juce::Colour(0x28ffffff));
      g.drawRoundedRectangle(fb.reduced(0.5f), 5.0f, 0.8f);
      drawVerticalDbScale(g, levelSlider.getBounds(), filled);
      if (!meterBounds.isEmpty()) {
        const float norm = peakToMeterNorm(peak);
        BoutiqueLookAndFeel::drawStereoSegmentedMeter(
            g, meterBounds.toFloat(), norm, norm, 14,
            juce::Colour(kMeterGreen), juce::Colour(kMeterAmber),
            juce::Colour(kMeterRed));
      }
    }

    // Bottom recessed digital dB readout pill.
    hw::drawReadoutPill(
        g, dbReadoutBounds.toFloat(),
        gainToDbString(static_cast<float>(levelSlider.getValue())),
        filled ? juce::Colour(0xfff0e4cc) : juce::Colour(0xff7f8792), 10.2f);
  }

  void resized() override {
    auto area = getLocalBounds().reduced(8, 12);
    scribbleBounds = area.removeFromTop(28);
    area.removeFromTop(5);

    auto engRow = area.removeFromTop(23);
    editButton.setBounds(engRow.removeFromRight(42));
    engRow.removeFromRight(4);
    engineBox.setBounds(engRow);
    area.removeFromTop(6);

    auto routeRow = area.removeFromTop(34);
    const int half = (routeRow.getWidth() - 4) / 2;
    auto chCol = routeRow.removeFromLeft(half);
    routeRow.removeFromLeft(4);
    auto outCol = routeRow;
    chLabelBounds = chCol.removeFromTop(12);
    channelBox.setBounds(chCol.withHeight(21));
    outLabelBounds = outCol.removeFromTop(12);
    outBox.setBounds(outCol.withHeight(21));
    area.removeFromTop(6);

    // AUX 1..3 vertical send bank.
    const int auxRowH = juce::jlimit(34, 44, area.getHeight() / 11);
    for (int a = 0; a < quadra::kNumAuxRacks; ++a) {
      auto row = area.removeFromTop(auxRowH);
      const int ks = juce::jmin(36, row.getHeight());
      auxKnobs[static_cast<size_t>(a)].setBounds(row.removeFromLeft(ks));
      row.removeFromLeft(5);
      auxLabelBounds[static_cast<size_t>(a)] = row;
      area.removeFromTop(2);
    }
    area.removeFromTop(4);

    // Centered PAN knob + readout pill.
    auto panRow = area.removeFromTop(58);
    panLabelBounds = panRow.removeFromBottom(16).reduced(6, 0);
    const int pSize = juce::jmin(42, panRow.getHeight());
    panKnob.setBounds(panRow.withSizeKeepingCentre(pSize, pSize));
    area.removeFromTop(5);

    // M / S backlit hardware keycaps.
    auto msRow = area.removeFromTop(24);
    const int bw = (msRow.getWidth() - 6) / 2;
    muteButton.setBounds(msRow.removeFromLeft(bw));
    msRow.removeFromLeft(6);
    soloButton.setBounds(msRow);
    area.removeFromTop(6);

    // Bottom dB readout pill.
    dbReadoutBounds = area.removeFromBottom(19).reduced(10, 0);
    area.removeFromBottom(4);

    // Vertical fader bay + stereo LED meter.
    faderBayBounds = area;
    auto inner = area.reduced(6, 6);
    meterBounds = inner.removeFromRight(14).reduced(0, 2);
    inner.removeFromRight(6);
    inner.removeFromLeft(juce::jmin(28, inner.getWidth() / 3));
    levelSlider.setBounds(inner.withSizeKeepingCentre(
        juce::jmin(30, inner.getWidth()), inner.getHeight()));
  }

  void refreshFromProcessor() {
    const auto &r = proc.getSlotRouting(slot);
    const auto eng = static_cast<quadra::EngineType>(r.engine.load());
    if (eng != lastEngine) {
      lastEngine = eng;
      refreshThumb();
    }
    if (!engineBox.isPopupActive())
      engineBox.setSelectedId(r.engine.load() + 1, juce::dontSendNotification);
    if (!channelBox.isPopupActive())
      channelBox.setSelectedId(r.midiChannel.load() + 1,
                               juce::dontSendNotification);
    if (!outBox.isPopupActive())
      outBox.setSelectedId(r.outputBus.load() + 1, juce::dontSendNotification);
    muteButton.setToggleState(r.mute.load(), juce::dontSendNotification);
    soloButton.setToggleState(r.solo.load(), juce::dontSendNotification);
    if (!levelSlider.isMouseButtonDown())
      levelSlider.setValue(r.level.load(), juce::dontSendNotification);
    if (!panKnob.isMouseButtonDown())
      panKnob.setValue(r.pan.load(), juce::dontSendNotification);
    for (int a = 0; a < quadra::kNumAuxRacks; ++a) {
      auto &knob = auxKnobs[static_cast<size_t>(a)];
      if (!knob.isMouseButtonDown())
        knob.setValue(r.auxSend[a].load(), juce::dontSendNotification);
      knob.setTooltip(TR_ID(kAuxIds[a], kAuxEn[a]) + ": " +
                      proc.getRack().getFxRack(a).chainName);
    }
  }

  void setPeak(float newPeak) {
    peak = juce::jmax(newPeak, peak * 0.88f);
    if (peak < 0.0005f)
      peak = 0.0f;
    repaint();
  }

private:
  void refreshThumb() { thumbImage = loadEngineThumb(proc.getSlotEngine(slot)); }

  QuadraPluginProcessor &proc;
  const int slot;
  std::function<void(int)> onEditSlot;
  quadra::EngineType lastEngine = quadra::EngineType::Count;
  juce::Image thumbImage;
  float peak = 0.0f;

  juce::ComboBox engineBox;
  juce::TextButton editButton;
  juce::ComboBox channelBox;
  juce::ComboBox outBox;
  std::array<juce::Slider, quadra::kNumAuxRacks> auxKnobs;
  juce::Slider panKnob;
  juce::TextButton muteButton;
  juce::TextButton soloButton;
  juce::Slider levelSlider;

  juce::Rectangle<int> scribbleBounds;
  juce::Rectangle<int> chLabelBounds;
  juce::Rectangle<int> outLabelBounds;
  std::array<juce::Rectangle<int>, quadra::kNumAuxRacks> auxLabelBounds;
  juce::Rectangle<int> panLabelBounds;
  juce::Rectangle<int> faderBayBounds;
  juce::Rectangle<int> meterBounds;
  juce::Rectangle<int> dbReadoutBounds;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStrip)
};

// ---------------------------------------------------------------------------
// Dynamic Output Bus Strip (OUT A MAIN always; OUT B..D when host-enabled)
// ---------------------------------------------------------------------------
class QuadraMultiMixerTab::OutputBusStrip : public juce::Component {
public:
  OutputBusStrip(QuadraPluginProcessor &procIn, int busIndexIn,
                 std::function<void(int)> onOpenBusEqIn)
      : proc(procIn), busIndex(busIndexIn),
        onOpenBusEq(std::move(onOpenBusEqIn)) {
    openEqButton.setLookAndFeel(&hw::sharedHwLaf());
    openEqButton.setButtonText(TR_ID("quadra:mixer.openEq", "OPEN EQ"));
    openEqButton.setColour(juce::TextButton::buttonColourId,
                           juce::Colour(0xff2c2419));
    openEqButton.setColour(juce::TextButton::textColourOffId,
                           juce::Colour(0xfff0c474));
    openEqButton.onClick = [this] {
      if (onOpenBusEq)
        onOpenBusEq(busIndex);
    };
    addAndMakeVisible(openEqButton);

    compButton.setLookAndFeel(&hw::sharedHwLaf());
    compButton.setButtonText(TR_ID("quadra:master.comp", "BUS COMP"));
    compButton.setClickingTogglesState(true);
    compButton.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff27211a));
    compButton.setColour(juce::TextButton::buttonOnColourId,
                         juce::Colour(0xfff0aa3c));
    compButton.setColour(juce::TextButton::textColourOffId,
                         juce::Colour(0xffd0c4ae));
    compButton.setColour(juce::TextButton::textColourOnId,
                         juce::Colour(0xff171005));
    compButton.onClick = [this] {
      proc.getRack().getMasterBus().getBus(busIndex).compEnabled.store(
          compButton.getToggleState(), std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(compButton);

    muteButton.setLookAndFeel(&hw::sharedHwLaf());
    muteButton.setButtonText(TR_ID("quadra:mixer.mute", "M"));
    muteButton.setClickingTogglesState(true);
    muteButton.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff27211a));
    muteButton.setColour(juce::TextButton::buttonOnColourId,
                         juce::Colour(0xffd94136));
    muteButton.setColour(juce::TextButton::textColourOffId,
                         juce::Colour(0xffd0c4ae));
    muteButton.setColour(juce::TextButton::textColourOnId,
                         juce::Colour(0xfffff6f2));
    muteButton.onClick = [this] {
      if (busIndex > 0)
        proc.getRack().getMasterBus().getBus(busIndex).mute.store(
            muteButton.getToggleState(), std::memory_order_release);
    };
    if (busIndex > 0)
      addAndMakeVisible(muteButton);

    hw::configureHwVerticalFader(fader, 0.0, 1.0, 0.001, false);
    fader.setDoubleClickReturnValue(true, 0.8);
    fader.onValueChange = [this] {
      const float g = static_cast<float>(fader.getValue());
      if (busIndex == 0)
        proc.setParamValue("masterGain", g);
      else
        proc.getRack().getMasterBus().getBus(busIndex).gain.store(
            g, std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(fader);

    refreshFromProcessor();
  }

  ~OutputBusStrip() override {
    openEqButton.setLookAndFeel(nullptr);
    compButton.setLookAndFeel(nullptr);
    muteButton.setLookAndFeel(nullptr);
    fader.setLookAndFeel(nullptr);
  }

  void paint(juce::Graphics &g) override {
    const auto bounds = getLocalBounds().toFloat();
    // Dark brushed-bronze mastering console faceplate.
    juce::ColourGradient face(juce::Colour(0xff33291e), bounds.getX(),
                              bounds.getY(), juce::Colour(0xff18130e),
                              bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill(face);
    g.fillRoundedRectangle(bounds, 5.0f);
    drawBrushedMetalLines(g, bounds);

    g.setColour(juce::Colour(busIndex == 0 ? 0xffcca056 : 0xff7a6448)
                    .withAlpha(0.68f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 5.0f, 1.2f);
    g.setColour(juce::Colour(0x20ffe6b8));
    g.drawLine(bounds.getX() + 6.0f, bounds.getY() + 1.2f,
               bounds.getRight() - 6.0f, bounds.getY() + 1.2f, 0.9f);

    // 4 slotted brass corner screws.
    hw::drawBrassScrew(g, bounds.getX() + 7.5f, bounds.getY() + 7.5f, 2.8f);
    hw::drawBrassScrew(g, bounds.getRight() - 7.5f, bounds.getY() + 7.5f, 2.8f);
    hw::drawBrassScrew(g, bounds.getX() + 7.5f, bounds.getBottom() - 7.5f, 2.8f);
    hw::drawBrassScrew(g, bounds.getRight() - 7.5f, bounds.getBottom() - 7.5f, 2.8f);

    // Riveted brass bus nameplate.
    hw::drawBrassNameplate(
        g, headerBounds.toFloat(),
        busIndex == 0
            ? juce::String::fromUTF8("OUT A \xc2\xb7 MAIN")
            : TR_ID(kOutIds[busIndex], kOutEn[busIndex]).toUpperCase(),
        10.6f);

    // Twin circular 4-screw vintage backlit analog VU meters (L/R).
    if (!vuLBounds.isEmpty() && !vuRBounds.isEmpty()) {
      hw::drawVintageRoundVu(g, vuLBounds.toFloat(),
                             peakToMeterNorm(peakLSmooth), "L");
      hw::drawVintageRoundVu(g, vuRBounds.toFloat(),
                             peakToMeterNorm(peakRSmooth), "R");
    }

    // Recessed glass 10-band EQ curve preview with cyan fill & diagonal sheen.
    if (!eqPreviewBounds.isEmpty()) {
      const auto er = eqPreviewBounds.toFloat();
      hw::drawRecessedGlassFrame(g, er);
      const auto inner = er.reduced(3.0f);

      g.setColour(juce::Colour(0x18ffffff));
      g.drawHorizontalLine(static_cast<int>(inner.getCentreY()),
                           inner.getX() + 2.0f, inner.getRight() - 2.0f);
      for (int i = 1; i < 4; ++i) {
        const float gx = inner.getX() + inner.getWidth() * (i / 4.0f);
        g.drawVerticalLine(static_cast<int>(gx), inner.getY() + 2.0f,
                           inner.getBottom() - 2.0f);
      }

      auto &strip = proc.getRack().getMasterBus().getBus(busIndex).strip;
      const bool eqOn = strip.eqEnabled.load(std::memory_order_relaxed);
      juce::Path curve;
      juce::Path fill;
      const float innerW = inner.getWidth() - 6.0f;
      const float innerH = inner.getHeight() - 6.0f;
      for (int b = 0; b < 10; ++b) {
        const float db = juce::jlimit(
            -12.0f, 12.0f, strip.eqBands[b].load(std::memory_order_relaxed));
        const float x =
            inner.getX() + 3.0f + (static_cast<float>(b) / 9.0f) * innerW;
        const float y = inner.getCentreY() - (db / 12.0f) * (innerH * 0.42f);
        if (b == 0) {
          curve.startNewSubPath(x, y);
          fill.startNewSubPath(x, inner.getBottom());
          fill.lineTo(x, y);
        } else {
          curve.lineTo(x, y);
          fill.lineTo(x, y);
        }
      }
      fill.lineTo(inner.getRight() - 3.0f, inner.getBottom());
      fill.closeSubPath();

      if (eqOn) {
        juce::ColourGradient rtaGrad(juce::Colour(0x3058b8e8), inner.getX(),
                                     inner.getY(), juce::Colour(0x0458b8e8),
                                     inner.getX(), inner.getBottom(), false);
        g.setGradientFill(rtaGrad);
        g.fillPath(fill);
        g.setColour(juce::Colour(0x55f0a942));
        g.strokePath(curve, juce::PathStrokeType(3.2f));
        g.setColour(juce::Colour(0xfff5c058));
        g.strokePath(curve, juce::PathStrokeType(1.4f));
      } else {
        g.setColour(juce::Colour(kMutedText).withAlpha(0.42f));
        g.strokePath(curve, juce::PathStrokeType(1.3f));
      }

      hw::drawDiagonalGlassSheen(g, inner);
      g.setColour(juce::Colour(eqOn ? 0xffd2c4a8 : 0xff7f8792));
      g.setFont(hw::silkscreenFont(8.2f, true, 0.08f));
      g.drawText(eqOn ? "10-BAND EQ" : "EQ BYP",
                 eqPreviewBounds.reduced(5, 3), juce::Justification::topLeft);
    }

    // Dual Comp GR / Limiter GR bar.
    if (!grBounds.isEmpty()) {
      const auto gr = grBounds.toFloat();
      const float halfW = (gr.getWidth() - 4.0f) * 0.5f;
      auto cBar = gr.withWidth(halfW);
      auto lBar = gr.withX(gr.getX() + halfW + 4.0f).withWidth(halfW);

      auto drawGr = [&](juce::Rectangle<float> br, float dbVal,
                        const char *lbl) {
        g.setColour(juce::Colour(0xff0b0c0e));
        g.fillRoundedRectangle(br, 3.0f);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawRoundedRectangle(br.reduced(0.5f), 3.0f, 0.7f);
        const float frac = juce::jlimit(0.0f, 1.0f, -dbVal / 16.0f);
        if (frac > 0.005f) {
          g.setColour(juce::Colour(0xfff0aa3c));
          g.fillRoundedRectangle(
              br.reduced(1.5f).withWidth((br.getWidth() - 3.0f) * frac), 2.0f);
        }
        g.setColour(juce::Colour(0xffc6baa4));
        g.setFont(hw::silkscreenFont(8.0f, true, 0.06f));
        g.drawText(lbl, br.toNearestInt(), juce::Justification::centred);
      };
      drawGr(cBar, compGrSmooth, "COMP");
      drawGr(lBar, limitGrSmooth, "LIM");
    }

    // Recessed fader bay + DIN dB scale + stereo meter.
    if (!faderBayBounds.isEmpty()) {
      const auto fb = faderBayBounds.toFloat();
      g.setColour(juce::Colour(0x70080604));
      g.fillRoundedRectangle(fb, 5.0f);
      g.setColour(juce::Colour(0x28ffe6b8));
      g.drawRoundedRectangle(fb.reduced(0.5f), 5.0f, 0.8f);
      drawVerticalDbScale(g, fader.getBounds(), true);
      if (!meterBounds.isEmpty()) {
        BoutiqueLookAndFeel::drawStereoSegmentedMeter(
            g, meterBounds.toFloat(), peakToMeterNorm(peakLSmooth),
            peakToMeterNorm(peakRSmooth), 14, juce::Colour(kMeterGreen),
            juce::Colour(kMeterAmber), juce::Colour(kMeterRed));
      }
    }

    // Bottom recessed digital dB readout pill.
    hw::drawReadoutPill(g, dbReadoutBounds.toFloat(),
                        gainToDbString(static_cast<float>(fader.getValue())),
                        juce::Colour(0xfff5c058), 10.4f);
  }

  void resized() override {
    auto area = getLocalBounds().reduced(8, 12);
    headerBounds = area.removeFromTop(24).reduced(6, 0);
    area.removeFromTop(6);

    auto vuRow = area.removeFromTop(juce::jlimit(48, 62, area.getHeight() / 7));
    const int vuGap = 5;
    const int vuW = (vuRow.getWidth() - vuGap) / 2;
    vuLBounds = vuRow.removeFromLeft(vuW);
    vuRow.removeFromLeft(vuGap);
    vuRBounds = vuRow;
    area.removeFromTop(6);

    eqPreviewBounds =
        area.removeFromTop(juce::jlimit(44, 58, area.getHeight() / 7));
    area.removeFromTop(5);
    openEqButton.setBounds(area.removeFromTop(24));
    area.removeFromTop(6);

    compButton.setBounds(area.removeFromTop(24));
    area.removeFromTop(4);
    grBounds = area.removeFromTop(16);
    area.removeFromTop(6);

    if (busIndex > 0) {
      muteButton.setBounds(area.removeFromTop(22));
      area.removeFromTop(5);
    }

    dbReadoutBounds = area.removeFromBottom(19).reduced(10, 0);
    area.removeFromBottom(4);

    faderBayBounds = area;
    auto inner = area.reduced(6, 6);
    meterBounds = inner.removeFromRight(14).reduced(0, 2);
    inner.removeFromRight(6);
    inner.removeFromLeft(juce::jmin(28, inner.getWidth() / 3));
    fader.setBounds(inner.withSizeKeepingCentre(
        juce::jmin(30, inner.getWidth()), inner.getHeight()));
  }

  void refreshFromProcessor() {
    auto &bus = proc.getRack().getMasterBus().getBus(busIndex);
    compButton.setToggleState(bus.compEnabled.load(std::memory_order_relaxed),
                              juce::dontSendNotification);
    if (busIndex > 0)
      muteButton.setToggleState(bus.mute.load(std::memory_order_relaxed),
                                juce::dontSendNotification);
    if (!fader.isMouseButtonDown()) {
      const float g =
          (busIndex == 0)
              ? proc.getApvts().getRawParameterValue("masterGain")->load()
              : bus.gain.load(std::memory_order_relaxed);
      fader.setValue(g, juce::dontSendNotification);
    }

    peakLSmooth = juce::jmax(bus.peakL.load(std::memory_order_relaxed),
                             peakLSmooth * 0.88f);
    peakRSmooth = juce::jmax(bus.peakR.load(std::memory_order_relaxed),
                             peakRSmooth * 0.88f);
    if (peakLSmooth < 0.0005f)
      peakLSmooth = 0.0f;
    if (peakRSmooth < 0.0005f)
      peakRSmooth = 0.0f;

    compGrSmooth = juce::jmin(compGrSmooth * 0.88f, bus.getCompGainReductionDb());
    if (compGrSmooth > -0.05f)
      compGrSmooth = 0.0f;
    limitGrSmooth =
        juce::jmin(limitGrSmooth * 0.90f, bus.getLimiterGainReductionDb());
    if (limitGrSmooth > -0.05f)
      limitGrSmooth = 0.0f;
    repaint();
  }

private:
  QuadraPluginProcessor &proc;
  const int busIndex;
  std::function<void(int)> onOpenBusEq;

  juce::TextButton openEqButton;
  juce::TextButton compButton;
  juce::TextButton muteButton;
  juce::Slider fader;

  float peakLSmooth = 0.0f;
  float peakRSmooth = 0.0f;
  float compGrSmooth = 0.0f;
  float limitGrSmooth = 0.0f;

  juce::Rectangle<int> headerBounds;
  juce::Rectangle<int> vuLBounds;
  juce::Rectangle<int> vuRBounds;
  juce::Rectangle<int> eqPreviewBounds;
  juce::Rectangle<int> grBounds;
  juce::Rectangle<int> faderBayBounds;
  juce::Rectangle<int> meterBounds;
  juce::Rectangle<int> dbReadoutBounds;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OutputBusStrip)
};

// ---------------------------------------------------------------------------
// Mixer tab
// ---------------------------------------------------------------------------
QuadraMultiMixerTab::QuadraMultiMixerTab(
    QuadraPluginProcessor &p, std::function<void(int)> onEditSlot,
    std::function<void(int)> onOpenBusEqIn)
    : proc(p), onOpenBusEq(std::move(onOpenBusEqIn)) {
  for (int i = 0; i < quadra::kNumSlots; ++i) {
    strips[static_cast<size_t>(i)] =
        std::make_unique<ChannelStrip>(proc, i, onEditSlot);
    addAndMakeVisible(*strips[static_cast<size_t>(i)]);
  }
  for (int b = 0; b < kNumOutputBuses; ++b) {
    busStrips[static_cast<size_t>(b)] =
        std::make_unique<OutputBusStrip>(proc, b, onOpenBusEq);
    addChildComponent(*busStrips[static_cast<size_t>(b)]);
  }
  lastEnabledBusMask = computeEnabledBusMask();
  startTimerHz(30);
}

QuadraMultiMixerTab::~QuadraMultiMixerTab() { stopTimer(); }

int QuadraMultiMixerTab::computeEnabledBusMask() const noexcept {
  int mask = 1; // Out A always enabled
  for (int b = 1; b < kNumOutputBuses; ++b) {
    if (proc.isOutputBusEnabled(b))
      mask |= (1 << b);
  }
  return mask;
}

void QuadraMultiMixerTab::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(0xff0b0d11));
  auto bounds = getLocalBounds();
  hw::drawWalnutRail(g, bounds.removeFromLeft(kWalnutCheekW).toFloat());
  hw::drawWalnutRail(g, bounds.removeFromRight(kWalnutCheekW).toFloat());
}

void QuadraMultiMixerTab::resized() {
  auto area = getLocalBounds();
  area.removeFromLeft(kWalnutCheekW + 6);
  area.removeFromRight(kWalnutCheekW + 6);
  area.reduce(0, 4);

  const int mask = computeEnabledBusMask();
  int activeBuses = 0;
  for (int b = 0; b < kNumOutputBuses; ++b) {
    const bool on = (mask & (1 << b)) != 0;
    busStrips[static_cast<size_t>(b)]->setVisible(on);
    if (on)
      ++activeBuses;
  }

  const int totalCols = quadra::kNumSlots + activeBuses;
  const int separatorGap = 10; // extra space separating channels from output buses
  const int availW =
      area.getWidth() - kStripGap * (totalCols - 1) - separatorGap;
  const int colW = juce::jmax(96, availW / juce::jmax(1, totalCols));
  const int busW =
      colW + (availW - colW * totalCols) / juce::jmax(1, activeBuses);

  for (int i = 0; i < quadra::kNumSlots; ++i) {
    strips[static_cast<size_t>(i)]->setBounds(area.removeFromLeft(colW));
    area.removeFromLeft(kStripGap);
  }
  area.removeFromLeft(separatorGap);

  for (int b = 0; b < kNumOutputBuses; ++b) {
    if ((mask & (1 << b)) == 0)
      continue;
    const int w =
        (b == kNumOutputBuses - 1 || area.getWidth() < busW + kStripGap)
            ? area.getWidth()
            : busW;
    busStrips[static_cast<size_t>(b)]->setBounds(
        area.removeFromLeft(juce::jmin(w, area.getWidth())));
    area.removeFromLeft(kStripGap);
  }
}

void QuadraMultiMixerTab::timerCallback() {
  const int mask = computeEnabledBusMask();
  if (mask != lastEnabledBusMask) {
    lastEnabledBusMask = mask;
    resized();
  }
  for (int i = 0; i < quadra::kNumSlots; ++i) {
    auto &strip = strips[static_cast<size_t>(i)];
    strip->setPeak(proc.getSlotPeak(i));
    strip->refreshFromProcessor();
  }
  for (int b = 0; b < kNumOutputBuses; ++b) {
    if ((mask & (1 << b)) != 0)
      busStrips[static_cast<size_t>(b)]->refreshFromProcessor();
  }
}

} // namespace quadra::ui
