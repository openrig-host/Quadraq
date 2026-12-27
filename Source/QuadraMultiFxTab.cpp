#include "QuadraMultiFxTab.h"

#include "BoutiqueLookAndFeel.h"
#include "GraphicEQComponent.h"
#include "QuadraFxChainPreset.h"
#include "QuadraHardwareStyle.h"
#include "QuadraPluginProcessor.h"
#include "QuadraUiStyle.h"

#include <array>
#include <cmath>
#include <functional>

namespace quadra::ui {

namespace {
using namespace quadra::ui::style;

constexpr int kNavButtonW = 28;
constexpr int kSaveChainButtonW = 92;
constexpr int kInitButtonW = 48;
constexpr int kOutComboW = 88;
constexpr int kSmallBtnW = 42;
constexpr int kWalnutW = 7;

const char *kTargetIds[QuadraMultiFxTab::kNumTargets] = {
    "quadra:fx.aux1", "quadra:fx.aux2", "quadra:fx.aux3", "quadra:fx.master"};
const char *kTargetEn[QuadraMultiFxTab::kNumTargets] = {"AUX 1", "AUX 2",
                                                        "AUX 3", "MASTER"};

const char *kOutIds[4] = {"quadra:mixer.outA", "quadra:mixer.outB",
                          "quadra:mixer.outC", "quadra:mixer.outD"};
const char *kOutEn[4] = {"Out A", "Out B", "Out C", "Out D"};

const char *kTypeIds[quadra::kNumFxModuleTypes] = {
    "quadra:fx.type.empty", "quadra:fx.type.eq",     "quadra:fx.type.chorus",
    "quadra:fx.type.delay", "quadra:fx.type.reverb", "quadra:fx.type.comp",
    "quadra:fx.type.drive", "quadra:fx.type.phaser", "quadra:fx.type.flanger"};

const char *kEqBandLabels[10] = {"31", "63", "125", "250", "500",
                                 "1k", "2k", "4k",  "8k",  "16k"};

juce::Colour accentForFxType(quadra::FxModuleType type) {
  switch (type) {
  case quadra::FxModuleType::Eq3Band:
    return juce::Colour(0xffe0b24c);
  case quadra::FxModuleType::JunoChorus:
    return juce::Colour(0xff52c4e8);
  case quadra::FxModuleType::PingPongDelay:
    return juce::Colour(0xff59d69c);
  case quadra::FxModuleType::LushReverb:
    return juce::Colour(0xff59c484);
  case quadra::FxModuleType::BusComp:
    return juce::Colour(0xffe59b46);
  case quadra::FxModuleType::TubeDrive:
    return juce::Colour(0xffe07b3a);
  case quadra::FxModuleType::Phaser:
    return juce::Colour(0xff7da6f0);
  case quadra::FxModuleType::Flanger:
    return juce::Colour(0xff67c9d6);
  default:
    return juce::Colour(kRailDim);
  }
}

juce::Colour faceplateTop(quadra::FxModuleType type) {
  switch (type) {
  case quadra::FxModuleType::JunoChorus:
  case quadra::FxModuleType::Phaser:
  case quadra::FxModuleType::Flanger:
    return juce::Colour(0xff233a50);
  case quadra::FxModuleType::Eq3Band:
    return juce::Colour(0xffbfa67a);
  case quadra::FxModuleType::PingPongDelay:
    return juce::Colour(0xff384d45);
  case quadra::FxModuleType::LushReverb:
    return juce::Colour(0xff2d443c);
  case quadra::FxModuleType::BusComp:
    return juce::Colour(0xff4c3627);
  case quadra::FxModuleType::TubeDrive:
    return juce::Colour(0xff523121);
  default:
    return juce::Colour(0xff14181e);
  }
}

juce::Colour faceplateBottom(quadra::FxModuleType type) {
  return faceplateTop(type).darker(0.45f);
}

bool isLightFaceplate(quadra::FxModuleType type) {
  return type == quadra::FxModuleType::Eq3Band;
}

enum class Unit { Pct, SignedPct, Db, Ms, Hz, Khz, Ratio };

struct KnobDef {
  int paramIdx;
  const char *label;
  double minV;
  double maxV;
  double interval;
  Unit unit;
};

struct ModuleLayoutSpec {
  int numRow1;
  KnobDef row1[3];
  int numRow2;
  KnobDef row2[4];
};

const ModuleLayoutSpec kChorusLayout = {
    3,
    {{0, "MIX", 0.0, 1.0, 0.01, Unit::Pct},
     {1, "RATE", 0.0, 1.0, 0.01, Unit::Pct},
     {2, "DEPTH", 0.0, 1.0, 0.01, Unit::Pct}},
    3,
    {{4, "WIDTH", 0.0, 1.5, 0.01, Unit::Pct},
     {5, "WARMTH", 0.0, 1.0, 0.01, Unit::Pct},
     {6, "LOW CUT", 20.0, 400.0, 1.0, Unit::Hz},
     {-1, "", 0.0, 1.0, 0.01, Unit::Pct}}};

const ModuleLayoutSpec kEqLayout = {
    3,
    {{0, "LOW", -12.0, 12.0, 0.1, Unit::Db},
     {1, "MID", -12.0, 12.0, 0.1, Unit::Db},
     {2, "HIGH", -12.0, 12.0, 0.1, Unit::Db}},
    4,
    {{3, "LOW CUT", 20.0, 250.0, 1.0, Unit::Hz},
     {4, "MID FREQ", 250.0, 4000.0, 10.0, Unit::Hz},
     {5, "HI-MID", -12.0, 12.0, 0.1, Unit::Db},
     {6, "AIR", -12.0, 12.0, 0.1, Unit::Db}}};

const ModuleLayoutSpec kDelayLayout = {
    3,
    {{1, "TIME", 40.0, 1000.0, 1.0, Unit::Ms},
     {2, "FEEDBACK", 0.0, 0.85, 0.01, Unit::Pct},
     {0, "MIX", 0.0, 1.0, 0.01, Unit::Pct}},
    4,
    {{4, "WOW/FLT", 0.0, 1.0, 0.01, Unit::Pct},
     {5, "DRIVE", 0.0, 1.0, 0.01, Unit::Pct},
     {6, "HPF", 20.0, 600.0, 1.0, Unit::Hz},
     {7, "LPF", 1200.0, 18000.0, 50.0, Unit::Khz}}};

const ModuleLayoutSpec kReverbLayout = {
    3,
    {{0, "MIX", 0.0, 1.0, 0.01, Unit::Pct},
     {1, "SIZE", 0.0, 1.0, 0.01, Unit::Pct},
     {2, "DAMP", 0.0, 1.0, 0.01, Unit::Pct}},
    3,
    {{4, "LOW CUT", 20.0, 500.0, 1.0, Unit::Hz},
     {5, "HI CUT", 2000.0, 18000.0, 50.0, Unit::Khz},
     {6, "WIDTH", 0.0, 1.5, 0.01, Unit::Pct},
     {-1, "", 0.0, 1.0, 0.01, Unit::Pct}}};

const ModuleLayoutSpec kCompLayout = {
    3,
    {{0, "THRESH", 0.0, 1.0, 0.01, Unit::Pct},
     {1, "RATIO", 0.0, 1.0, 0.01, Unit::Ratio},
     {2, "MAKEUP", 0.0, 12.0, 0.1, Unit::Db}},
    4,
    {{3, "ATTACK", 1.0, 80.0, 0.5, Unit::Ms},
     {4, "RELEASE", 30.0, 600.0, 1.0, Unit::Ms},
     {5, "MIX", 0.0, 1.0, 0.01, Unit::Pct},
     {6, "DRIVE", 0.0, 1.0, 0.01, Unit::Pct}}};

const ModuleLayoutSpec kDriveLayout = {
    3,
    {{0, "DRIVE", 0.0, 1.0, 0.01, Unit::Pct},
     {1, "TONE", 0.0, 1.0, 0.01, Unit::Pct},
     {2, "MIX", 0.0, 1.0, 0.01, Unit::Pct}},
    3,
    {{4, "LOW CUT", 20.0, 300.0, 1.0, Unit::Hz},
     {5, "TRIM", -12.0, 12.0, 0.1, Unit::Db},
     {-1, "", 0.0, 1.0, 0.01, Unit::Pct},
     {-1, "", 0.0, 1.0, 0.01, Unit::Pct}}};

const ModuleLayoutSpec kMod4Layout = {
    3,
    {{0, "MIX", 0.0, 1.0, 0.01, Unit::Pct},
     {1, "RATE", 0.0, 1.0, 0.01, Unit::Pct},
     {2, "DEPTH", 0.0, 1.0, 0.01, Unit::Pct}},
    4,
    {{3, "FDBK", -0.85, 0.85, 0.01, Unit::SignedPct},
     {4, "WIDTH", 0.0, 1.5, 0.01, Unit::Pct},
     {5, "WARMTH", 0.0, 1.0, 0.01, Unit::Pct},
     {6, "LOW CUT", 20.0, 400.0, 1.0, Unit::Hz}}};

const ModuleLayoutSpec *layoutForType(quadra::FxModuleType t) {
  switch (t) {
  case quadra::FxModuleType::JunoChorus:
    return &kChorusLayout;
  case quadra::FxModuleType::Eq3Band:
    return &kEqLayout;
  case quadra::FxModuleType::PingPongDelay:
    return &kDelayLayout;
  case quadra::FxModuleType::LushReverb:
    return &kReverbLayout;
  case quadra::FxModuleType::BusComp:
    return &kCompLayout;
  case quadra::FxModuleType::TubeDrive:
    return &kDriveLayout;
  case quadra::FxModuleType::Phaser:
  case quadra::FxModuleType::Flanger:
    return &kMod4Layout;
  default:
    return nullptr;
  }
}

juce::String formatValue(Unit u, double v) {
  switch (u) {
  case Unit::Db:
    return (v >= 0.0 ? "+" : "") + juce::String(v, 1) + " dB";
  case Unit::Ms:
    return juce::String(static_cast<int>(std::round(v))) + " ms";
  case Unit::Hz:
    return juce::String(static_cast<int>(std::round(v))) + " Hz";
  case Unit::Khz:
    return juce::String(v / 1000.0, 1) + " kHz";
  case Unit::Ratio: {
    const float r = 1.5f + 6.5f * static_cast<float>(juce::jlimit(0.0, 1.0, v));
    return juce::String(r, 1) + ":1";
  }
  case Unit::SignedPct: {
    const int p = static_cast<int>(std::round(v * 100.0));
    return (p > 0 ? "+" : "") + juce::String(p) + "%";
  }
  case Unit::Pct:
  default:
    return juce::String(static_cast<int>(std::round(v * 100.0))) + "%";
  }
}

void drawOledScreen(juce::Graphics &g, juce::Rectangle<float> r) {
  g.setColour(juce::Colour(0xff080c10));
  g.fillRoundedRectangle(r, 4.0f);
  g.setColour(juce::Colour(0xff1e242c));
  g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.2f);
  juce::ColourGradient sheen(juce::Colour(0x18ffffff), r.getX(), r.getY(),
                             juce::Colour(0x00ffffff), r.getX(),
                             r.getY() + r.getHeight() * 0.35f, false);
  g.setGradientFill(sheen);
  g.fillRoundedRectangle(r.reduced(1.5f), 3.0f);
}

void drawTapeReel(juce::Graphics &g, float cx, float cy, float rad,
                  float angle) {
  g.setColour(juce::Colour(0xff1d2326));
  g.fillEllipse(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
  g.setColour(juce::Colour(0xff9aa8a0));
  g.drawEllipse(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, 1.3f);
  g.setColour(juce::Colour(0xff3c4844));
  g.fillEllipse(cx - rad * 0.72f, cy - rad * 0.72f, rad * 1.44f, rad * 1.44f);
  for (int k = 0; k < 3; ++k) {
    const float a = angle + k * (juce::MathConstants<float>::twoPi / 3.0f);
    g.setColour(juce::Colour(0xff0a0e10));
    g.fillEllipse(cx + std::cos(a) * rad * 0.44f - 2.6f,
                  cy + std::sin(a) * rad * 0.44f - 2.6f, 5.2f, 5.2f);
  }
  g.setColour(juce::Colour(0xffb5c4bc));
  g.fillEllipse(cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
}

float evalEq5Db(float x, float low, float mid, float high, float hm,
                float air) {
  const float w0 = std::exp(-std::pow((x - 0.12f) / 0.16f, 2.0f));
  const float w1 = std::exp(-std::pow((x - 0.36f) / 0.16f, 2.0f));
  const float w2 = std::exp(-std::pow((x - 0.58f) / 0.15f, 2.0f));
  const float w3 = std::exp(-std::pow((x - 0.78f) / 0.14f, 2.0f));
  const float w4 = std::exp(-std::pow((x - 0.94f) / 0.12f, 2.0f));
  return juce::jlimit(-14.0f, 14.0f,
                      low * w0 + mid * w1 + hm * w2 + high * w3 + air * w4);
}

void styleHwToggle(juce::TextButton &b, juce::uint32 onHex,
                   juce::uint32 offHex) {
  b.setLookAndFeel(&hw::sharedHwLaf());
  b.setClickingTogglesState(true);
  b.setColour(juce::TextButton::buttonOnColourId, juce::Colour(onHex));
  b.setColour(juce::TextButton::buttonColourId, juce::Colour(offHex));
  b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffbcc2c9));
  b.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff19120a));
}

} // namespace

// ---------------------------------------------------------------------------
// Boutique 500-Series ModuleCard (walnut rails, brass plaque, 2-tier knobs)
// ---------------------------------------------------------------------------
class QuadraMultiFxTab::ModuleCard : public juce::Component {
public:
  ModuleCard(QuadraPluginProcessor &procIn, quadra::QuadraFxRack &rackIn,
             int moduleIndexIn, std::function<void(int, int)> onDragHoverIn,
             std::function<void(int, int)> onSwapIn)
      : proc(procIn), rack(rackIn), moduleIndex(moduleIndexIn),
        onDragHover(std::move(onDragHoverIn)), onSwap(std::move(onSwapIn)) {
    for (int t = 0; t < quadra::kNumFxModuleTypes; ++t)
      typeBox.addItem(
          TR_ID(kTypeIds[t], quadra::fxModuleTypeDisplayName(
                                 static_cast<quadra::FxModuleType>(t))),
          t + 1);
    typeBox.onChange = [this] {
      rack.setModuleType(
          moduleIndex, quadra::clampFxModuleType(typeBox.getSelectedId() - 1));
      reconfigureParams();
      refreshFromRack();
    };
    addAndMakeVisible(typeBox);

    styleHwToggle(bypassButton, 0xffd16747, 0xff22262d);
    bypassButton.setButtonText(TR_ID("quadra:fx.bypass", "BYP"));
    bypassButton.onClick = [this] {
      rack.module(moduleIndex)
          .bypass.store(bypassButton.getToggleState(),
                        std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(bypassButton);

    styleHwToggle(soloButton, 0xffe5a83b, 0xff22262d);
    soloButton.setButtonText("SOLO");
    soloButton.onClick = [this] {
      rack.module(moduleIndex)
          .solo.store(soloButton.getToggleState(), std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(soloButton);

    for (int i = 0; i < 4; ++i) {
      auto &mb = modeButtons[static_cast<size_t>(i)];
      styleHwToggle(mb, 0xffe5a83b, 0xff191e26);
      mb.onClick = [this, i] { handleModeButton(i); };
      addChildComponent(mb);
    }

    for (int i = 0; i < 7; ++i) {
      auto &k = knobs[static_cast<size_t>(i)];
      hw::configureHwKnob(k, 0.0, 1.0);
      knobParamIdx[static_cast<size_t>(i)] = -1;
      k.onValueChange = [this, i] {
        const int pIdx = knobParamIdx[static_cast<size_t>(i)];
        if (pIdx >= 0)
          rack.module(moduleIndex)
              .setParam(pIdx, static_cast<float>(
                                  knobs[static_cast<size_t>(i)].getValue()));
        repaint();
      };
      addChildComponent(k);
    }

    reconfigureParams();
    refreshFromRack();
  }

  ~ModuleCard() override {
    bypassButton.setLookAndFeel(nullptr);
    soloButton.setLookAndFeel(nullptr);
    for (auto &mb : modeButtons)
      mb.setLookAndFeel(nullptr);
    for (auto &k : knobs)
      k.setLookAndFeel(nullptr);
  }

  void setDropHighlighted(bool hl) {
    if (dropHighlighted != hl) {
      dropHighlighted = hl;
      repaint();
    }
  }

  void paint(juce::Graphics &g) override {
    const auto bounds = getLocalBounds();
    const auto type =
        quadra::clampFxModuleType(rack.module(moduleIndex).type.load());
    const bool loaded = (type != quadra::FxModuleType::Empty);
    const bool active = loaded && !rack.module(moduleIndex).bypass.load();
    const juce::Colour fxCol = accentForFxType(type);
    const bool light = isLightFaceplate(type);

    // Photorealistic Nano Banana 500-series faceplate (with real walnut rails,
    // brushed anodized metal, brass screws, blank riveted plaque, recessed
    // bezel).
    const auto &plate = hw::fxChassisImage(type);
    if (plate.isValid()) {
      g.setOpacity(loaded ? 1.0f : 0.42f);
      g.drawImage(plate, bounds.toFloat(),
                  juce::RectanglePlacement::stretchToFit);
      g.setOpacity(1.0f);
    } else {
      g.fillAll(juce::Colour(0xff14181e));
    }

    if (dropHighlighted) {
      g.setColour(juce::Colour(kAccent));
      g.drawRoundedRectangle(bounds.toFloat().reduced(2.0f), 4.0f, 2.5f);
    }

    // Engraved MODULE N text directly onto the riveted brass plaque.
    g.setColour(juce::Colour(0xff22180a));
    g.setFont(hw::silkscreenFont(10.5f, true, 0.10f));
    g.drawText(TR_ID("quadra:fx.module", "MODULE") + " " +
                   juce::String(moduleIndex + 1),
               plaqueBounds, juce::Justification::centred);

    if (!loaded) {
      g.setColour(juce::Colour(kMutedText).withAlpha(0.45f));
      g.setFont(BoutiqueLookAndFeel::uiFont(11.0f, false));
      g.drawText(TR_ID("quadra:fx.selectModule", "Select FX module"),
                 oledBounds, juce::Justification::centred);
      return;
    }

    drawOled(g, type, active, fxCol);

    // Knob labels & mono value readouts.
    const auto *spec = layoutForType(type);
    if (spec != nullptr) {
      const juce::Colour lblCol =
          light ? juce::Colour(0xff231a0e) : juce::Colour(0xffe5d8be);
      const juce::Colour valCol =
          light ? juce::Colour(0xff3e2f1b) : juce::Colour(0xffbcc8d6);
      for (int i = 0; i < 7; ++i) {
        if (!knobs[static_cast<size_t>(i)].isVisible())
          continue;
        const KnobDef *def = (i < 3) ? &spec->row1[i] : &spec->row2[i - 3];
        g.setColour(lblCol);
        g.setFont(hw::silkscreenFont(i < 3 ? 9.8f : 8.8f, true, 0.06f));
        g.drawText(def->label, labelBounds[static_cast<size_t>(i)],
                   juce::Justification::centred);
        g.setColour(valCol);
        g.setFont(BoutiqueLookAndFeel::monoFont(i < 3 ? 8.8f : 7.8f, false));
        g.drawText(
            formatValue(def->unit, knobs[static_cast<size_t>(i)].getValue()),
            valueBounds[static_cast<size_t>(i)], juce::Justification::centred);
      }
    }
  }

  void mouseDown(const juce::MouseEvent &e) override {
    if (plaqueBounds.expanded(4).contains(e.getPosition())) {
      draggingCard = true;
      setMouseCursor(juce::MouseCursor::DraggingHandCursor);
      return;
    }
    const auto type =
        quadra::clampFxModuleType(rack.module(moduleIndex).type.load());
    if (type == quadra::FxModuleType::Eq3Band &&
        oledBounds.contains(e.getPosition())) {
      const float xn = (e.position.x - static_cast<float>(oledBounds.getX())) /
                       static_cast<float>(juce::jmax(1, oledBounds.getWidth()));
      draggingEqBand = (xn < 0.34f) ? 0 : (xn < 0.67f ? 1 : 2);
      applyEqDrag(e.position.y);
    }
  }

  void mouseDrag(const juce::MouseEvent &e) override {
    if (draggingCard) {
      if (onDragHover)
        onDragHover(moduleIndex, targetSlotForScreenPos(e.getScreenPosition()));
      return;
    }
    if (draggingEqBand >= 0)
      applyEqDrag(e.position.y);
  }

  void mouseUp(const juce::MouseEvent &e) override {
    if (draggingCard) {
      draggingCard = false;
      setMouseCursor(juce::MouseCursor::NormalCursor);
      const int target = targetSlotForScreenPos(e.getScreenPosition());
      if (onDragHover)
        onDragHover(-1, -1);
      if (target >= 0 && target != moduleIndex && onSwap)
        onSwap(moduleIndex, target);
      return;
    }
    draggingEqBand = -1;
  }

  void mouseMove(const juce::MouseEvent &e) override {
    if (plaqueBounds.expanded(2).contains(e.getPosition()))
      setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    else if (quadra::clampFxModuleType(rack.module(moduleIndex).type.load()) ==
                 quadra::FxModuleType::Eq3Band &&
             oledBounds.contains(e.getPosition()))
      setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    else
      setMouseCursor(juce::MouseCursor::NormalCursor);
  }

  void resized() override {
    const auto b = getLocalBounds();
    const float w = static_cast<float>(b.getWidth());
    const float h = static_cast<float>(b.getHeight());
    auto rel = [&](float rx, float ry, float rw, float rh) {
      return juce::Rectangle<int>(static_cast<int>(std::round(rx * w)),
                                  static_cast<int>(std::round(ry * h)),
                                  static_cast<int>(std::round(rw * w)),
                                  static_cast<int>(std::round(rh * h)));
    };

    // Plaque matches the riveted brass nameplate in the Nano Banana plate.
    plaqueBounds = rel(0.24f, 0.036f, 0.52f, 0.056f);
    // Compact BYP/SOLO + engine selector neatly right under the plaque.
    auto selectorRow = rel(0.085f, 0.105f, 0.83f, 0.052f);
    soloButton.setBounds(selectorRow.removeFromRight(42));
    selectorRow.removeFromRight(3);
    bypassButton.setBounds(selectorRow.removeFromRight(36));
    selectorRow.removeFromRight(4);
    typeBox.setBounds(selectorRow);

    // Milled dark glass OLED window matches the plate's recessed bezel.
    oledBounds = rel(0.145f, 0.180f, 0.710f, 0.145f);

    const auto type =
        quadra::clampFxModuleType(rack.module(moduleIndex).type.load());
    const auto *spec = layoutForType(type);
    if (spec == nullptr)
      return;

    // Row 1 (above the plate's horizontal trim groove at y=0.50).
    auto r1 = rel(0.085f, 0.352f, 0.83f, 0.142f);
    const int r1W = r1.getWidth() / 3;
    for (int i = 0; i < 3; ++i) {
      auto cell = r1.removeFromLeft(r1W).reduced(1, 0);
      valueBounds[static_cast<size_t>(i)] = cell.removeFromBottom(12);
      labelBounds[static_cast<size_t>(i)] = cell.removeFromBottom(12);
      const int ks =
          juce::jmin(56, juce::jmin(cell.getWidth(), cell.getHeight()));
      knobs[static_cast<size_t>(i)].setBounds(
          cell.withSizeKeepingCentre(ks, ks));
    }

    // Mode buttons right below the horizontal groove (y=0.525..0.575).
    const int numModes = countVisibleModes();
    if (numModes > 0) {
      auto modeRow = rel(0.085f, 0.528f, 0.83f, 0.048f);
      const int gap = 3;
      const int bw = (modeRow.getWidth() - gap * (numModes - 1)) / numModes;
      for (int i = 0; i < numModes; ++i) {
        modeButtons[static_cast<size_t>(i)].setBounds(
            modeRow.removeFromLeft(bw));
        modeRow.removeFromLeft(gap);
      }
    }

    // Row 2 (snug labels directly under knobs, centered in lower bay).
    int count2 = 0;
    for (int i = 0; i < 4; ++i)
      if (spec->row2[i].paramIdx >= 0)
        ++count2;
    if (count2 > 0) {
      auto r2 = rel(0.085f, numModes > 0 ? 0.635f : 0.585f, 0.83f, 0.185f);
      const int r2W = r2.getWidth() / count2;
      for (int i = 0; i < count2; ++i) {
        auto cell = r2.removeFromLeft(r2W).reduced(1, 0);
        auto packed = cell.withSizeKeepingCentre(
            cell.getWidth(), juce::jmin(76, cell.getHeight()));
        const int idx = 3 + i;
        valueBounds[static_cast<size_t>(idx)] = packed.removeFromBottom(11);
        labelBounds[static_cast<size_t>(idx)] = packed.removeFromBottom(11);
        const int ks =
            juce::jmin(48, juce::jmin(packed.getWidth(), packed.getHeight()));
        knobs[static_cast<size_t>(idx)].setBounds(
            packed.withSizeKeepingCentre(ks, ks));
      }
    }
  }

  void refreshFromRack() {
    const auto &m = rack.module(moduleIndex);
    const int rawType = m.type.load();
    if (!typeBox.isPopupActive() && typeBox.getSelectedId() != rawType + 1) {
      typeBox.setSelectedId(rawType + 1, juce::dontSendNotification);
      reconfigureParams();
    }
    bypassButton.setToggleState(m.bypass.load(), juce::dontSendNotification);
    soloButton.setToggleState(m.solo.load(), juce::dontSendNotification);

    for (int i = 0; i < 7; ++i) {
      const int pIdx = knobParamIdx[static_cast<size_t>(i)];
      if (pIdx >= 0 && knobs[static_cast<size_t>(i)].isVisible() &&
          !knobs[static_cast<size_t>(i)].isMouseButtonDown())
        knobs[static_cast<size_t>(i)].setValue(m.getParam(pIdx),
                                               juce::dontSendNotification);
    }

    refreshModeButtons(quadra::clampFxModuleType(rawType));
    animPhase += 0.08f;
    if (animPhase > 1000.0f)
      animPhase = 0.0f;
    repaint();
  }

private:
  int countVisibleModes() const {
    int c = 0;
    for (const auto &mb : modeButtons)
      if (mb.isVisible())
        ++c;
    return c;
  }

  void handleModeButton(int idx) {
    auto &m = rack.module(moduleIndex);
    const auto type = quadra::clampFxModuleType(m.type.load());
    if (type == quadra::FxModuleType::JunoChorus) {
      // 0=I, 1=II, 2=I+II, 3=MANUAL(0)
      const float map[4] = {1.0f, 2.0f, 3.0f, 0.0f};
      m.p3.store(map[idx], std::memory_order_release);
    } else if (type == quadra::FxModuleType::LushReverb) {
      // 0=ROOM(1), 1=PLATE(2), 2=HALL(0)
      const float map[3] = {1.0f, 2.0f, 0.0f};
      if (idx < 3)
        m.p3.store(map[idx], std::memory_order_release);
    } else if (type == quadra::FxModuleType::PingPongDelay) {
      if (idx == 0)
        m.p3.store(modeButtons[0].getToggleState() ? 1.0f : 0.0f,
                   std::memory_order_release);
      else if (idx == 1)
        m.p8.store(modeButtons[1].getToggleState() ? 1.0f : 0.0f,
                   std::memory_order_release);
    } else if (type == quadra::FxModuleType::BusComp) {
      if (idx == 0)
        m.p7.store(modeButtons[0].getToggleState() ? 1.0f : 0.0f,
                   std::memory_order_release);
      else if (idx == 1)
        m.p6.store(modeButtons[1].getToggleState() ? 0.55f : 0.0f,
                   std::memory_order_release);
    } else if (type == quadra::FxModuleType::TubeDrive) {
      m.p3.store(idx == 1 ? 1.0f : 0.0f, std::memory_order_release);
    }
    repaint();
  }

  void refreshModeButtons(quadra::FxModuleType type) {
    const auto &m = rack.module(moduleIndex);
    if (type == quadra::FxModuleType::JunoChorus) {
      const int raw = static_cast<int>(std::round(m.p3.load()));
      const int activeIdx =
          (raw == 1) ? 0 : (raw == 2 ? 1 : (raw == 3 ? 2 : 3));
      for (int i = 0; i < 4; ++i)
        modeButtons[static_cast<size_t>(i)].setToggleState(
            i == activeIdx, juce::dontSendNotification);
    } else if (type == quadra::FxModuleType::LushReverb) {
      const float v = m.p3.load();
      const int activeIdx = (v >= 1.5f) ? 1 : (v >= 0.5f ? 0 : 2);
      for (int i = 0; i < 3; ++i)
        modeButtons[static_cast<size_t>(i)].setToggleState(
            i == activeIdx, juce::dontSendNotification);
    } else if (type == quadra::FxModuleType::PingPongDelay) {
      modeButtons[0].setToggleState(m.p3.load() > 0.5f,
                                    juce::dontSendNotification);
      modeButtons[1].setToggleState(m.p8.load() > 0.5f,
                                    juce::dontSendNotification);
    } else if (type == quadra::FxModuleType::BusComp) {
      modeButtons[0].setToggleState(m.p7.load() > 0.5f,
                                    juce::dontSendNotification);
      modeButtons[1].setToggleState(m.p6.load() > 0.05f,
                                    juce::dontSendNotification);
    } else if (type == quadra::FxModuleType::TubeDrive) {
      const bool pentode = m.p3.load() > 0.5f;
      modeButtons[0].setToggleState(!pentode, juce::dontSendNotification);
      modeButtons[1].setToggleState(pentode, juce::dontSendNotification);
    }
  }

  void reconfigureParams() {
    const auto type =
        quadra::clampFxModuleType(rack.module(moduleIndex).type.load());
    const auto *spec = layoutForType(type);
    const juce::Colour accent = accentForFxType(type);

    for (int i = 0; i < 7; ++i) {
      auto &k = knobs[static_cast<size_t>(i)];
      k.setColour(juce::Slider::rotarySliderFillColourId, accent);
      const KnobDef *def = (spec != nullptr)
                               ? ((i < 3) ? &spec->row1[i] : &spec->row2[i - 3])
                               : nullptr;
      const bool used = (def != nullptr && def->paramIdx >= 0);
      k.setVisible(used);
      knobParamIdx[static_cast<size_t>(i)] = used ? def->paramIdx : -1;
      if (used)
        k.setRange(def->minV, def->maxV, def->interval);
    }

    for (auto &mb : modeButtons) {
      mb.setVisible(false);
      mb.setRadioGroupId(0);
    }
    if (type == quadra::FxModuleType::JunoChorus) {
      const char *lbl[4] = {"MODE I", "MODE II", "I+II", "MANUAL"};
      for (int i = 0; i < 4; ++i) {
        modeButtons[static_cast<size_t>(i)].setButtonText(lbl[i]);
        modeButtons[static_cast<size_t>(i)].setRadioGroupId(8100 + moduleIndex);
        modeButtons[static_cast<size_t>(i)].setVisible(true);
      }
    } else if (type == quadra::FxModuleType::LushReverb) {
      const char *lbl[3] = {"ROOM", "PLATE", "HALL"};
      for (int i = 0; i < 3; ++i) {
        modeButtons[static_cast<size_t>(i)].setButtonText(lbl[i]);
        modeButtons[static_cast<size_t>(i)].setRadioGroupId(8100 + moduleIndex);
        modeButtons[static_cast<size_t>(i)].setVisible(true);
      }
    } else if (type == quadra::FxModuleType::PingPongDelay) {
      modeButtons[0].setButtonText("SYNC");
      modeButtons[1].setButtonText("PING-PONG");
      modeButtons[0].setVisible(true);
      modeButtons[1].setVisible(true);
    } else if (type == quadra::FxModuleType::BusComp) {
      modeButtons[0].setButtonText("SC HPF");
      modeButtons[1].setButtonText("TUBE SAT");
      modeButtons[0].setVisible(true);
      modeButtons[1].setVisible(true);
    } else if (type == quadra::FxModuleType::TubeDrive) {
      modeButtons[0].setButtonText("TRIODE");
      modeButtons[1].setButtonText("PENTODE");
      modeButtons[0].setRadioGroupId(8100 + moduleIndex);
      modeButtons[1].setRadioGroupId(8100 + moduleIndex);
      modeButtons[0].setVisible(true);
      modeButtons[1].setVisible(true);
    }
    resized();
    repaint();
  }

  int targetSlotForScreenPos(juce::Point<int> screenPos) const {
    auto *parent = getParentComponent();
    if (parent == nullptr)
      return -1;
    const auto local = parent->getLocalPoint(nullptr, screenPos);
    for (int i = 0; i < parent->getNumChildComponents(); ++i) {
      if (auto *mc = dynamic_cast<ModuleCard *>(parent->getChildComponent(i))) {
        if (mc->getBounds().contains(local))
          return mc->moduleIndex;
      }
    }
    return -1;
  }

  void applyEqDrag(float localY) {
    if (draggingEqBand < 0 || draggingEqBand > 2)
      return;
    const auto plot = oledBounds.toFloat().reduced(10.0f, 14.0f);
    const float norm =
        1.0f - juce::jlimit(0.0f, 1.0f,
                            (localY - plot.getY()) /
                                juce::jmax(1.0f, plot.getHeight()));
    const float db = juce::jlimit(-12.0f, 12.0f, -12.0f + norm * 24.0f);
    rack.module(moduleIndex).setParam(draggingEqBand, db);
    knobs[static_cast<size_t>(draggingEqBand)].setValue(
        db, juce::dontSendNotification);
    repaint();
  }

  void drawOled(juce::Graphics &g, quadra::FxModuleType type, bool active,
                juce::Colour fxCol) {
    const auto r = oledBounds.toFloat();
    const auto &m = rack.module(moduleIndex);
    const juce::Colour liveCol = active ? fxCol : juce::Colour(0xff525c6b);

    // Special hardware window for BusComp / TubeDrive on the bronze plate:
    // twin clipped analog VU dials inside the plate's two milled square bezels
    // (leaving the photorealistic glowing 12AX7 tube untouched on the right!).
    if (type == quadra::FxModuleType::BusComp ||
        type == quadra::FxModuleType::TubeDrive) {
      const float bw = static_cast<float>(getWidth());
      const float bh = static_cast<float>(getHeight());
      juce::Rectangle<float> vuL(bw * 0.082f, bh * 0.228f, bw * 0.165f,
                                 bh * 0.072f);
      juce::Rectangle<float> vuR(bw * 0.280f, bh * 0.228f, bw * 0.165f,
                                 bh * 0.072f);
      if (type == quadra::FxModuleType::BusComp) {
        const float grDb =
            active ? juce::jlimit(-20.0f, 0.0f, m.comp.getGainReductionDb())
                   : 0.0f;
        const float grNorm = 1.0f - juce::jlimit(0.0f, 1.0f, -grDb / 20.0f);
        const float outNorm =
            active ? peakToMeterNorm(m.comp.getOutPeak()) : 0.0f;
        hw::drawClippedVuMeter(g, vuL, grNorm, "GR", true);
        hw::drawClippedVuMeter(g, vuR, outNorm, "OUT", false);
      } else {
        const float drv =
            active ? juce::jlimit(0.0f, 1.0f,
                                  0.15f + m.p0.load() * 0.55f +
                                      m.drive.getDriveLevel() * 0.35f)
                   : 0.0f;
        hw::drawClippedVuMeter(g, vuL, drv, "DRIVE", false);
        hw::drawClippedVuMeter(
            g, vuR, active ? peakToMeterNorm(m.outPeak.load()) : 0.0f, "OUT",
            false);
      }
      return;
    }

    drawOledScreen(g, r);
    const auto plot = r.reduced(8.0f, 8.0f);

    switch (type) {
    case quadra::FxModuleType::JunoChorus: {
      const float rate = m.p1.load();
      const float depth = m.p2.load();
      const float ph = animPhase * (0.7f + rate * 1.4f);

      // Stereo Lissajous ellipse + dual sine scope.
      g.setColour(liveCol.withAlpha(0.12f));
      g.drawHorizontalLine(static_cast<int>(plot.getCentreY()), plot.getX(),
                           plot.getRight());
      g.drawVerticalLine(static_cast<int>(plot.getCentreX()), plot.getY(),
                         plot.getBottom());

      juce::Path liss;
      const float lr = juce::jmin(plot.getWidth(), plot.getHeight()) * 0.42f;
      for (int i = 0; i <= 64; ++i) {
        const float t =
            static_cast<float>(i) / 64.0f * juce::MathConstants<float>::twoPi;
        const float x =
            plot.getCentreX() + std::sin(t + ph) * lr * (0.35f + 0.65f * depth);
        const float y =
            plot.getCentreY() + std::sin(t * 2.0f - ph * 0.5f) * lr * 0.55f;
        if (i == 0)
          liss.startNewSubPath(x, y);
        else
          liss.lineTo(x, y);
      }
      g.setColour(liveCol.withAlpha(0.35f));
      g.strokePath(liss, juce::PathStrokeType(1.5f));

      juce::Path wL, wR;
      for (int i = 0; i <= 52; ++i) {
        const float t = static_cast<float>(i) / 52.0f;
        const float x = plot.getX() + t * plot.getWidth();
        const float yL = plot.getCentreY() - std::sin(t * 9.0f + ph) * depth *
                                                 plot.getHeight() * 0.34f;
        const float yR = plot.getCentreY() - std::cos(t * 9.0f + ph) * depth *
                                                 plot.getHeight() * 0.34f;
        if (i == 0) {
          wL.startNewSubPath(x, yL);
          wR.startNewSubPath(x, yR);
        } else {
          wL.lineTo(x, yL);
          wR.lineTo(x, yR);
        }
      }
      g.setColour(liveCol.withAlpha(0.45f));
      g.strokePath(wR, juce::PathStrokeType(1.2f));
      g.setColour(liveCol);
      g.strokePath(wL, juce::PathStrokeType(1.8f));
      g.setColour(liveCol.withAlpha(0.85f));
      g.setFont(BoutiqueLookAndFeel::monoFont(8.0f, true));
      g.drawText("CHORUS L/R", plot.toNearestInt(),
                 juce::Justification::topRight);
      break;
    }

    case quadra::FxModuleType::Eq3Band: {
      g.setColour(juce::Colour(0x18ffffff));
      for (int i = 1; i < 4; ++i)
        g.drawHorizontalLine(
            static_cast<int>(plot.getY() + plot.getHeight() * i / 4.0f),
            plot.getX(), plot.getRight());
      for (float fx : {0.12f, 0.36f, 0.58f, 0.78f, 0.94f})
        g.drawVerticalLine(static_cast<int>(plot.getX() + fx * plot.getWidth()),
                           plot.getY(), plot.getBottom());

      juce::Path curve, fill;
      fill.startNewSubPath(plot.getX(), plot.getCentreY());
      const float low = m.p0.load(), mid = m.p1.load(), high = m.p2.load();
      const float hm = m.p5.load(), air = m.p6.load();
      for (int i = 0; i <= 56; ++i) {
        const float t = static_cast<float>(i) / 56.0f;
        const float db = evalEq5Db(t, low, mid, high, hm, air);
        const float x = plot.getX() + t * plot.getWidth();
        const float y =
            plot.getCentreY() - (db / 14.0f) * (plot.getHeight() * 0.45f);
        if (i == 0)
          curve.startNewSubPath(x, y);
        else
          curve.lineTo(x, y);
        fill.lineTo(x, y);
      }
      fill.lineTo(plot.getRight(), plot.getCentreY());
      fill.closeSubPath();
      g.setColour(liveCol.withAlpha(0.22f));
      g.fillPath(fill);
      g.setColour(liveCol);
      g.strokePath(curve, juce::PathStrokeType(1.9f));

      const float nx[5] = {0.12f, 0.36f, 0.58f, 0.78f, 0.94f};
      const float ndb[5] = {low, mid, hm, high, air};
      const juce::uint32 ncol[5] = {0xffe5a83b, 0xff5ac97c, 0xff62b6e5,
                                    0xffe07a6b, 0xffd28ce0};
      for (int b = 0; b < 5; ++b) {
        const float x = plot.getX() + nx[b] * plot.getWidth();
        const float y =
            plot.getCentreY() - (ndb[b] / 14.0f) * (plot.getHeight() * 0.45f);
        g.setColour(juce::Colour(ncol[b]).withAlpha(0.30f));
        g.fillEllipse(x - 6.5f, y - 6.5f, 13.0f, 13.0f);
        g.setColour(juce::Colour(ncol[b]));
        g.fillEllipse(x - 3.6f, y - 3.6f, 7.2f, 7.2f);
      }
      g.setColour(liveCol.withAlpha(0.8f));
      g.setFont(BoutiqueLookAndFeel::monoFont(7.8f, true));
      g.drawText("5-BAND CONSOLE EQ", plot.toNearestInt(),
                 juce::Justification::topRight);
      break;
    }

    case quadra::FxModuleType::PingPongDelay: {
      // Echo decay waveform top, animated spinning tape reels bottom.
      auto waveR = plot.withTrimmedBottom(plot.getHeight() * 0.42f);
      auto reelR = plot.withTop(waveR.getBottom() + 4.0f);
      const float fdbk = juce::jlimit(0.1f, 0.9f, m.p2.load());
      const bool sync = m.p3.load() > 0.5f;

      g.setColour(juce::Colour(0x1effffff));
      g.drawHorizontalLine(static_cast<int>(waveR.getCentreY()), waveR.getX(),
                           waveR.getRight());
      float amp = 0.85f;
      for (int i = 0; i < 8; ++i) {
        const float tx =
            waveR.getX() + 4.0f + i * ((waveR.getWidth() - 12.0f) / 8.0f);
        const float bh = amp * waveR.getHeight() * 0.42f;
        const bool isL = (i % 2 == 0);
        g.setColour(liveCol.withAlpha(juce::jlimit(0.2f, 1.0f, amp)));
        g.fillRoundedRectangle(
            tx, isL ? waveR.getCentreY() - bh : waveR.getCentreY(), 5.5f,
            juce::jmax(2.0f, bh), 2.0f);
        amp *= juce::jlimit(0.32f, 0.86f, fdbk + 0.14f);
      }
      g.setColour(liveCol);
      g.setFont(BoutiqueLookAndFeel::monoFont(8.2f, true));
      g.drawText(sync ? "1/4 NOTE"
                      : (juce::String(static_cast<int>(m.p1.load())) + " ms"),
                 waveR.toNearestInt(), juce::Justification::topRight);

      // Animated dual tape reels + tape ribbon.
      const float rr = juce::jmin(18.0f, reelR.getHeight() * 0.46f);
      const float rx1 = reelR.getX() + rr + 14.0f;
      const float rx2 = rx1 + rr * 2.5f;
      const float ry = reelR.getCentreY();
      g.setColour(juce::Colour(0xff2c3834));
      g.drawLine(rx1, ry - rr, rx2, ry - rr, 1.4f);
      drawTapeReel(g, rx1, ry, rr, active ? animPhase * 0.9f : 0.0f);
      drawTapeReel(g, rx2, ry, rr, active ? animPhase * 0.9f + 0.8f : 0.4f);
      g.setColour(liveCol.withAlpha(0.75f));
      g.setFont(BoutiqueLookAndFeel::monoFont(7.8f, false));
      g.drawText("TAPE ECHO", reelR.toNearestInt(),
                 juce::Justification::centredRight);
      break;
    }

    case quadra::FxModuleType::LushReverb: {
      const float mix = m.p0.load(), size = m.p1.load(), damp = m.p2.load();
      const float modeVal = m.p3.load();
      const char *mName =
          modeVal >= 1.5f ? "PLATE" : (modeVal >= 0.5f ? "ROOM" : "HALL");
      juce::Path tail, fill;
      const float decay = 1.4f + (1.0f - size) * 4.0f + damp * 1.4f;
      const float amp = juce::jlimit(0.25f, 1.0f, 0.35f + mix * 0.65f);
      fill.startNewSubPath(plot.getX(), plot.getBottom());
      for (int i = 0; i <= 48; ++i) {
        const float t = static_cast<float>(i) / 48.0f;
        const float env = std::exp(-t * decay) * amp;
        const float y = plot.getBottom() - env * (plot.getHeight() - 8.0f);
        const float x = plot.getX() + t * plot.getWidth();
        if (i == 0)
          tail.startNewSubPath(x, y);
        else
          tail.lineTo(x, y);
        fill.lineTo(x, y);
      }
      fill.lineTo(plot.getRight(), plot.getBottom());
      fill.closeSubPath();
      g.setColour(liveCol.withAlpha(0.22f));
      g.fillPath(fill);
      g.setColour(liveCol);
      g.strokePath(tail, juce::PathStrokeType(1.8f));
      g.setColour(liveCol);
      g.setFont(BoutiqueLookAndFeel::monoFont(8.5f, true));
      g.drawText(juce::String(mName) + " " +
                     juce::String(0.8f + size * 6.4f, 1) + "s",
                 plot.toNearestInt(), juce::Justification::topRight);
      break;
    }

    case quadra::FxModuleType::Phaser:
    case quadra::FxModuleType::Flanger: {
      const float depth = m.p2.load();
      const float ph =
          (type == quadra::FxModuleType::Phaser ? m.phaser.getLfoPhase()
                                                : m.flanger.getLfoPhase()) *
          6.283f;
      juce::Path pL, pR;
      for (int i = 0; i <= 56; ++i) {
        const float t = static_cast<float>(i) / 56.0f;
        const float x = plot.getX() + t * plot.getWidth();
        const float yL =
            (type == quadra::FxModuleType::Phaser)
                ? (std::abs(
                       std::sin((t * 3.0f - 0.5f * std::sin(ph)) * 3.14159f)) -
                   0.5f) *
                      depth * 0.8f
                : std::cos(t * (5.0f + 5.0f * (0.5f + 0.5f * std::sin(ph))) *
                           3.14159f) *
                      depth * 0.42f;
        const float yR =
            (type == quadra::FxModuleType::Phaser)
                ? (std::abs(
                       std::sin((t * 3.0f + 0.5f * std::sin(ph)) * 3.14159f)) -
                   0.5f) *
                      depth * 0.6f
                : std::sin(t * (5.0f + 5.0f * (0.5f + 0.5f * std::cos(ph))) *
                           3.14159f) *
                      depth * 0.30f;
        if (i == 0) {
          pL.startNewSubPath(x, plot.getCentreY() - yL * plot.getHeight());
          pR.startNewSubPath(x, plot.getCentreY() - yR * plot.getHeight());
        } else {
          pL.lineTo(x, plot.getCentreY() - yL * plot.getHeight());
          pR.lineTo(x, plot.getCentreY() - yR * plot.getHeight());
        }
      }
      g.setColour(liveCol.withAlpha(0.45f));
      g.strokePath(pR, juce::PathStrokeType(1.3f));
      g.setColour(liveCol);
      g.strokePath(pL, juce::PathStrokeType(1.8f));
      g.setColour(liveCol);
      g.setFont(BoutiqueLookAndFeel::monoFont(8.0f, true));
      g.drawText(type == quadra::FxModuleType::Phaser ? "6-STAGE PHASE"
                                                      : "COMB FLANGE",
                 plot.toNearestInt(), juce::Justification::topRight);
      break;
    }

    default:
      break;
    }
  }

  QuadraPluginProcessor &proc;
  quadra::QuadraFxRack &rack;
  const int moduleIndex;
  std::function<void(int, int)> onDragHover;
  std::function<void(int, int)> onSwap;

  bool draggingCard = false;
  bool dropHighlighted = false;
  int draggingEqBand = -1;
  float animPhase = 0.0f;

  juce::ComboBox typeBox;
  juce::TextButton bypassButton;
  juce::TextButton soloButton;
  std::array<juce::TextButton, 4> modeButtons;
  std::array<juce::Slider, 7> knobs;
  std::array<int, 7> knobParamIdx{};

  juce::Rectangle<int> plaqueBounds;
  juce::Rectangle<int> oledBounds;
  juce::Point<int> row2DividerY;
  std::array<juce::Rectangle<int>, 7> labelBounds;
  std::array<juce::Rectangle<int>, 7> valueBounds;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModuleCard)
};

// ---------------------------------------------------------------------------
// Aux rack panel: chain bar + signal-flow breadcrumb + 4 500-series modules
// ---------------------------------------------------------------------------
class QuadraMultiFxTab::AuxRackPanel : public juce::Component {
public:
  AuxRackPanel(QuadraPluginProcessor &procIn, int rackIndexIn)
      : proc(procIn), rackIndex(rackIndexIn),
        rack(procIn.getRack().getFxRack(rackIndexIn)) {
    namespace qp = quadra::preset;

    prevButton.setButtonText(TR_ID("quadra:preset.prev", "<"));
    prevButton.onClick = [this] { stepChain(-1); };
    addAndMakeVisible(prevButton);

    chainBox.onChange = [this] {
      if (updatingChainBox)
        return;
      const auto presets = qp::QuadraFxChainPreset::listAllPresets();
      const int idx = chainBox.getSelectedId() - 1;
      if (idx >= 0 && idx < presets.size())
        applyChain(presets.getUnchecked(idx));
    };
    addAndMakeVisible(chainBox);

    nextButton.setButtonText(TR_ID("quadra:preset.next", ">"));
    nextButton.onClick = [this] { stepChain(1); };
    addAndMakeVisible(nextButton);

    saveButton.setButtonText(TR_ID("quadra:fx.saveChain", "Save Chain"));
    saveButton.onClick = [this] {
      auto *aw = new juce::AlertWindow(
          TR_ID("quadra:fx.saveChainTitle", "Save FX Chain"),
          TR_ID("quadra:fx.saveChainMsg", "Name this FX chain:"),
          juce::AlertWindow::NoIcon);
      aw->addTextEditor("name", rack.chainName,
                        TR_ID("quadra:preset.name", "Name"));
      aw->addButton(TR_ID("quadra:preset.save", "Save"), 1,
                    juce::KeyPress(juce::KeyPress::returnKey));
      aw->addButton(TR_ID("quadra:preset.cancel", "Cancel"), 0,
                    juce::KeyPress(juce::KeyPress::escapeKey));
      aw->enterModalState(
          true, juce::ModalCallbackFunction::create([this, aw](int result) {
            if (result == 1) {
              const auto name = aw->getTextEditorContents("name").trim();
              if (name.isNotEmpty() &&
                  quadra::preset::QuadraFxChainPreset::saveCurrentAs(rack, name)
                      .existsAsFile())
                refreshChainList();
            }
            delete aw;
          }));
    };
    addAndMakeVisible(saveButton);

    initButton.setButtonText(TR_ID("quadra:preset.init", "Init"));
    initButton.onClick = [this] {
      const auto presets = qp::QuadraFxChainPreset::listFactoryPresets();
      if (!presets.isEmpty())
        applyChain(presets.getFirst());
    };
    addAndMakeVisible(initButton);

    style::configureLinear(returnSlider, 0.0, 1.0);
    returnSlider.setDoubleClickReturnValue(true, 0.8);
    returnSlider.onValueChange = [this] {
      proc.setParamValue("aux" + juce::String(rackIndex + 1) + "_return",
                         static_cast<float>(returnSlider.getValue()));
      repaint();
    };
    addAndMakeVisible(returnSlider);

    bypassToggle.setButtonText(TR_ID("quadra:fx.bypass", "Bypass"));
    bypassToggle.onClick = [this] {
      proc.setParamValue("aux" + juce::String(rackIndex + 1) + "_bypass",
                         bypassToggle.getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible(bypassToggle);

    for (int b = 0; b < 4; ++b)
      outBox.addItem(TR_ID(kOutIds[b], kOutEn[b]), b + 1);
    outBox.onChange = [this] {
      rack.outputBus.store(juce::jlimit(0, 3, outBox.getSelectedId() - 1),
                           std::memory_order_release);
    };
    addAndMakeVisible(outBox);

    auto onDragHover = [this](int /*from*/, int to) {
      for (int i = 0; i < quadra::kFxModulesPerRack; ++i)
        cards[static_cast<size_t>(i)]->setDropHighlighted(i == to);
    };
    auto onSwap = [this](int from, int to) {
      rack.swapModules(from, to);
      refreshFromRack();
    };

    for (int m = 0; m < quadra::kFxModulesPerRack; ++m) {
      cards[static_cast<size_t>(m)] =
          std::make_unique<ModuleCard>(proc, rack, m, onDragHover, onSwap);
      addAndMakeVisible(*cards[static_cast<size_t>(m)]);
    }

    refreshChainList();
    refreshFromRack();
  }

  void paint(juce::Graphics &g) override {
    if (!rackFrameBounds.isEmpty()) {
      g.setColour(juce::Colour(0xff0b0c0f));
      g.fillRoundedRectangle(rackFrameBounds.toFloat(), 6.0f);
      g.setColour(juce::Colour(0xff2c3340));
      g.drawRoundedRectangle(rackFrameBounds.toFloat().reduced(0.5f), 6.0f,
                             1.0f);
    }

    g.setColour(juce::Colour(kMutedText));
    g.setFont(hw::silkscreenFont(10.5f, true, 0.08f));
    g.drawText(TR_ID("quadra:fx.return", "RETURN"), returnLabelBounds,
               juce::Justification::centredLeft);
    g.setColour(juce::Colour(kText));
    g.setFont(hw::silkscreenFont(10.5f, false, 0.04f));
    g.drawText(gainToDbString(static_cast<float>(returnSlider.getValue())),
               returnValueBounds, juce::Justification::centredLeft);
    g.setColour(juce::Colour(kMutedText));
    g.setFont(hw::silkscreenFont(10.5f, true, 0.08f));
    g.drawText(TR_ID("quadra:fx.out", "OUT"), outLabelBounds,
               juce::Justification::centredLeft);

    // Live 1 -> 2 -> 3 -> 4 signal-flow breadcrumb.
    if (!flowBounds.isEmpty()) {
      int bx = flowBounds.getX();
      const int by = flowBounds.getCentreY() - 9;
      for (int m = 0; m < quadra::kFxModulesPerRack; ++m) {
        const auto &mod = rack.module(m);
        const bool loaded = quadra::clampFxModuleType(mod.type.load()) !=
                            quadra::FxModuleType::Empty;
        const bool active = loaded && !mod.bypass.load();
        juce::Rectangle<int> box(bx, by, 18, 18);
        g.setColour(active ? juce::Colour(kAccent).withAlpha(0.22f)
                           : juce::Colour(kCard));
        g.fillRoundedRectangle(box.toFloat(), 3.0f);
        g.setColour(active ? juce::Colour(kAccent) : juce::Colour(kBorder));
        g.drawRoundedRectangle(box.toFloat(), 3.0f, 1.0f);
        g.setColour(active ? juce::Colour(kAccent) : juce::Colour(kMutedText));
        g.setFont(BoutiqueLookAndFeel::monoFont(9.5f, true));
        g.drawText(juce::String(m + 1), box, juce::Justification::centred);
        bx += 20;
        if (m < quadra::kFxModulesPerRack - 1) {
          g.setColour(juce::Colour(kMutedText).withAlpha(0.65f));
          g.drawArrow(juce::Line<float>(static_cast<float>(bx),
                                        static_cast<float>(by + 9),
                                        static_cast<float>(bx + 12),
                                        static_cast<float>(by + 9)),
                      1.2f, 4.0f, 4.0f);
          bx += 14;
        }
      }
    }
  }

  void resized() override {
    auto area = getLocalBounds();
    auto chainRow = area.removeFromTop(26);
    prevButton.setBounds(chainRow.removeFromLeft(kNavButtonW));
    chainRow.removeFromLeft(4);
    initButton.setBounds(chainRow.removeFromRight(kInitButtonW));
    chainRow.removeFromRight(4);
    saveButton.setBounds(chainRow.removeFromRight(kSaveChainButtonW));
    chainRow.removeFromRight(4);
    nextButton.setBounds(chainRow.removeFromRight(kNavButtonW));
    chainRow.removeFromRight(4);
    chainBox.setBounds(chainRow);
    area.removeFromTop(5);

    auto controls = area.removeFromTop(24);
    returnLabelBounds = controls.removeFromLeft(48);
    returnSlider.setBounds(
        controls.removeFromLeft(126).withSizeKeepingCentre(126, 20));
    controls.removeFromLeft(6);
    returnValueBounds = controls.removeFromLeft(56);
    controls.removeFromLeft(10);
    bypassToggle.setBounds(
        controls.removeFromLeft(74).withSizeKeepingCentre(74, 20));
    controls.removeFromLeft(10);
    outLabelBounds = controls.removeFromLeft(28);
    outBox.setBounds(controls.removeFromLeft(kOutComboW)
                         .withSizeKeepingCentre(kOutComboW, 22));
    controls.removeFromLeft(14);
    flowBounds = controls.removeFromLeft(130);
    area.removeFromTop(6);

    rackFrameBounds = area;
    auto inner = area.reduced(4, 4);
    constexpr int kGap = 4;
    const int cardW =
        (inner.getWidth() - kGap * (quadra::kFxModulesPerRack - 1)) /
        quadra::kFxModulesPerRack;
    for (int m = 0; m < quadra::kFxModulesPerRack; ++m) {
      cards[static_cast<size_t>(m)]->setBounds(inner.removeFromLeft(cardW));
      inner.removeFromLeft(kGap);
    }
  }

  void refreshFromRack() {
    if (!returnSlider.isMouseButtonDown())
      returnSlider.setValue(rack.returnLevel.load(),
                            juce::dontSendNotification);
    bypassToggle.setToggleState(rack.bypass.load(), juce::dontSendNotification);
    if (!outBox.isPopupActive())
      outBox.setSelectedId(rack.outputBus.load() + 1,
                           juce::dontSendNotification);
    for (auto &card : cards)
      card->refreshFromRack();

    const auto presets = quadra::preset::QuadraFxChainPreset::listAllPresets();
    for (int i = 0; i < presets.size(); ++i)
      if (presets.getUnchecked(i).name == rack.chainName) {
        updatingChainBox = true;
        chainBox.setSelectedId(i + 1, juce::dontSendNotification);
        updatingChainBox = false;
        break;
      }
  }

private:
  void refreshChainList() {
    updatingChainBox = true;
    chainBox.clear(juce::dontSendNotification);
    const auto presets = quadra::preset::QuadraFxChainPreset::listAllPresets();
    int id = 1;
    for (const auto &p : presets)
      chainBox.addItem(p.name + (p.isFactory ? juce::String() : " *"), id++);
    updatingChainBox = false;
  }

  void applyChain(const quadra::preset::FxChainPresetInfo &info) {
    if (quadra::preset::QuadraFxChainPreset::applyPreset(rack, info))
      refreshFromRack();
  }

  void stepChain(int direction) {
    const auto presets = quadra::preset::QuadraFxChainPreset::listAllPresets();
    if (presets.isEmpty())
      return;
    int idx = chainBox.getSelectedId() - 1;
    if (idx < 0)
      idx = 0;
    idx = (idx + direction + presets.size()) % presets.size();
    applyChain(presets.getUnchecked(idx));
  }

  QuadraPluginProcessor &proc;
  const int rackIndex;
  quadra::QuadraFxRack &rack;

  juce::TextButton prevButton;
  juce::ComboBox chainBox;
  juce::TextButton nextButton;
  juce::TextButton saveButton;
  juce::TextButton initButton;
  juce::Slider returnSlider;
  juce::ToggleButton bypassToggle;
  juce::ComboBox outBox;
  std::array<std::unique_ptr<ModuleCard>, quadra::kFxModulesPerRack> cards;
  bool updatingChainBox = false;

  juce::Rectangle<int> returnLabelBounds;
  juce::Rectangle<int> returnValueBounds;
  juce::Rectangle<int> outLabelBounds;
  juce::Rectangle<int> flowBounds;
  juce::Rectangle<int> rackFrameBounds;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AuxRackPanel)
};

// ---------------------------------------------------------------------------
// Boutique Mastering Rack: Champagne-Silver 10-Band EQ + Walnut/Bronze Comp/Out
// ---------------------------------------------------------------------------
class QuadraMultiFxTab::MasterPanel : public juce::Component,
                                      private juce::Timer {
public:
  explicit MasterPanel(QuadraPluginProcessor &procIn, int initialBus = 0)
      : proc(procIn) {
    for (int b = 0; b < quadra::QuadraMasterBus::kNumOutputBuses; ++b) {
      auto &btn = busButtons[static_cast<size_t>(b)];
      btn.setButtonText(b == 0 ? TR_ID("quadra:mixer.outA", "OUT A (MAIN)")
                               : TR_ID(kOutIds[b], kOutEn[b]));
      btn.setClickingTogglesState(true);
      btn.setRadioGroupId(7350);
      btn.setColour(juce::TextButton::buttonOnColourId,
                    juce::Colour(kCardSelected));
      btn.setColour(juce::TextButton::buttonColourId, juce::Colour(kBarBg));
      btn.setColour(juce::TextButton::textColourOffId,
                    juce::Colour(kMutedText));
      btn.setColour(juce::TextButton::textColourOnId, juce::Colour(kText));
      btn.onClick = [this, b] { setSelectedBus(b); };
      addAndMakeVisible(btn);
    }

    // Left silver EQ chassis controls.
    styleHwToggle(enableEqButton, 0xffe5a83b, 0xffa6977b);
    enableEqButton.setButtonText(TR_ID("quadra:master.eqEnable", "ENABLE"));
    enableEqButton.onClick = [this] {
      currentBus().strip.eqEnabled.store(enableEqButton.getToggleState(),
                                         std::memory_order_relaxed);
      graphicEq.repaint();
    };
    addAndMakeVisible(enableEqButton);

    styleHwToggle(flatEqButton, 0xffe5a83b, 0xffa6977b);
    flatEqButton.setClickingTogglesState(false);
    flatEqButton.setButtonText(TR_ID("quadra:master.eqFlat", "FLAT"));
    flatEqButton.onClick = [this] {
      auto &strip = currentBus().strip;
      for (int i = 0; i < 10; ++i) {
        strip.eqBands[i].store(0.0f, std::memory_order_relaxed);
        strip.eqBandQs[i].store(1.414f, std::memory_order_relaxed);
        graphicEq.setBandGain(i, 0.0f);
        graphicEq.setBandQ(i, 1.414f);
        bandFaders[static_cast<size_t>(i)].setValue(0.0,
                                                    juce::dontSendNotification);
      }
      qKnob.setValue(1.414, juce::dontSendNotification);
      repaint();
    };
    addAndMakeVisible(flatEqButton);

    styleHwToggle(curveLinkButton, 0xffe5a83b, 0xffa6977b);
    curveLinkButton.setButtonText(
        TR_ID("quadra:master.curveLink", "CURVE LINK"));
    curveLinkButton.setToggleState(true, juce::dontSendNotification);
    addAndMakeVisible(curveLinkButton);

    styleHwToggle(analogButton, 0xffe5a83b, 0xffa6977b);
    analogButton.setButtonText("ANALOG");
    analogButton.onClick = [this] {
      currentBus().eqAnalogSat.store(analogButton.getToggleState(),
                                     std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(analogButton);

    hw::configureHwKnob(qKnob, 0.4, 8.0, 0.05);
    qKnob.setDoubleClickReturnValue(true, 1.414);
    qKnob.onValueChange = [this] {
      const float q = static_cast<float>(qKnob.getValue());
      currentBus().strip.eqBandQs[selectedBand].store(
          q, std::memory_order_relaxed);
      graphicEq.setBandQ(selectedBand, q);
      repaint();
    };
    addAndMakeVisible(qKnob);

    graphicEq.isEqEnabled = [this] { return enableEqButton.getToggleState(); };
    graphicEq.isCurveLinkEnabled = [this] {
      return curveLinkButton.getToggleState();
    };
    graphicEq.onBandChanged = [this](int idx, float db) {
      if (idx >= 0 && idx < 10) {
        currentBus().strip.eqBands[idx].store(db, std::memory_order_relaxed);
        bandFaders[static_cast<size_t>(idx)].setValue(
            db, juce::dontSendNotification);
      }
    };
    graphicEq.onBandQChanged = [this](int idx, float q) {
      if (idx >= 0 && idx < 10) {
        selectedBand = idx;
        currentBus().strip.eqBandQs[idx].store(q, std::memory_order_relaxed);
        qKnob.setValue(q, juce::dontSendNotification);
        repaint();
      }
    };
    graphicEq.onBandSelected = [this](int idx, float q) {
      if (idx >= 0 && idx < 10) {
        selectedBand = idx;
        qKnob.setValue(q, juce::dontSendNotification);
        repaint();
      }
    };
    addAndMakeVisible(graphicEq);

    // 10 real vertical brushed-aluminum EQ faders synced 2-way with
    // GraphicEQComponent.
    for (int i = 0; i < 10; ++i) {
      auto &f = bandFaders[static_cast<size_t>(i)];
      hw::configureHwVerticalFader(f, -12.0, 12.0, 0.1, true);
      f.setDoubleClickReturnValue(true, 0.0);
      f.onValueChange = [this, i] {
        const float db =
            static_cast<float>(bandFaders[static_cast<size_t>(i)].getValue());
        currentBus().strip.eqBands[i].store(db, std::memory_order_relaxed);
        graphicEq.setBandGain(i, db);
      };
      addAndMakeVisible(f);
    }

    // Bottom EQ utility strip: HPF, LPF, AUTO GAIN.
    styleHwToggle(hpfToggle, 0xffe5a83b, 0xffa6977b);
    hpfToggle.setButtonText("HPF");
    hpfToggle.onClick = [this] {
      currentBus().eqHpfEnabled.store(hpfToggle.getToggleState(),
                                      std::memory_order_release);
    };
    addAndMakeVisible(hpfToggle);

    hw::configureHwKnob(hpfKnob, 20.0, 300.0, 1.0);
    hpfKnob.onValueChange = [this] {
      currentBus().eqHpfHz.store(static_cast<float>(hpfKnob.getValue()),
                                 std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(hpfKnob);

    styleHwToggle(lpfToggle, 0xffe5a83b, 0xffa6977b);
    lpfToggle.setButtonText("LPF");
    lpfToggle.onClick = [this] {
      currentBus().eqLpfEnabled.store(lpfToggle.getToggleState(),
                                      std::memory_order_release);
    };
    addAndMakeVisible(lpfToggle);

    hw::configureHwKnob(lpfKnob, 4000.0, 18000.0, 50.0);
    lpfKnob.onValueChange = [this] {
      currentBus().eqLpfHz.store(static_cast<float>(lpfKnob.getValue()),
                                 std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(lpfKnob);

    styleHwToggle(autoGainButton, 0xffe5a83b, 0xffa6977b);
    autoGainButton.setButtonText("AUTO GAIN");
    autoGainButton.onClick = [this] {
      currentBus().eqAutoGain.store(autoGainButton.getToggleState(),
                                    std::memory_order_release);
    };
    addAndMakeVisible(autoGainButton);

    // Right Bronze Bus Comp controls (6 knobs + SC HPF + VCA/TUBE + BUS COMP
    // enable).
    styleHwToggle(compToggle, 0xffe5a83b, 0xff2b221a);
    compToggle.setButtonText(TR_ID("quadra:master.comp", "BUS COMP"));
    compToggle.onClick = [this] {
      currentBus().compEnabled.store(compToggle.getToggleState(),
                                     std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(compToggle);

    auto initCompKnob = [this](juce::Slider &s, double lo, double hi,
                               double step, std::function<void(float)> fn) {
      hw::configureHwKnob(s, lo, hi, step);
      s.onValueChange = [this, &s, fn] {
        fn(static_cast<float>(s.getValue()));
        repaint();
      };
      addAndMakeVisible(s);
    };
    initCompKnob(compAmtKnob, 0.0, 1.0, 0.01, [this](float v) {
      currentBus().compAmount.store(v, std::memory_order_release);
    });
    initCompKnob(compRatioKnob, 0.0, 1.0, 0.01, [this](float v) {
      currentBus().compRatio.store(v, std::memory_order_release);
    });
    initCompKnob(compAtkKnob, 1.0, 80.0, 0.5, [this](float v) {
      currentBus().compAttackMs.store(v, std::memory_order_release);
    });
    initCompKnob(compRelKnob, 30.0, 600.0, 1.0, [this](float v) {
      currentBus().compReleaseMs.store(v, std::memory_order_release);
    });
    initCompKnob(compMakeupKnob, 0.0, 12.0, 0.1, [this](float v) {
      currentBus().compMakeupDb.store(v, std::memory_order_release);
    });
    initCompKnob(compMixKnob, 0.0, 1.0, 0.01, [this](float v) {
      currentBus().compMix.store(v, std::memory_order_release);
    });

    styleHwToggle(scHpfToggle, 0xffe5a83b, 0xff2b221a);
    scHpfToggle.setButtonText("SC HPF");
    scHpfToggle.onClick = [this] {
      currentBus().compScHpf.store(scHpfToggle.getToggleState(),
                                   std::memory_order_release);
    };
    addAndMakeVisible(scHpfToggle);

    styleHwToggle(tubeToggle, 0xffe07b3a, 0xff2b221a);
    tubeToggle.setButtonText("TUBE");
    tubeToggle.onClick = [this] {
      currentBus().compTubeMode.store(tubeToggle.getToggleState(),
                                      std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(tubeToggle);

    // Master Output fader + ceiling + limiter drive + mute (B..D).
    hw::configureHwVerticalFader(outputFader, 0.0, 1.0, 0.001, true);
    outputFader.setDoubleClickReturnValue(true, 0.8);
    outputFader.onValueChange = [this] {
      const float g = static_cast<float>(outputFader.getValue());
      if (selectedBus == 0)
        proc.setParamValue("masterGain", g);
      else
        currentBus().gain.store(g, std::memory_order_release);
      repaint();
    };
    addAndMakeVisible(outputFader);

    initCompKnob(ceilingKnob, -12.0, -0.1, 0.1, [this](float v) {
      currentBus().limiterCeilingDb.store(v, std::memory_order_release);
    });
    initCompKnob(limiterDriveKnob, 0.0, 12.0, 0.1, [this](float v) {
      currentBus().limiterDriveDb.store(v, std::memory_order_release);
    });

    styleHwToggle(busMuteButton, 0xffe05252, 0xff2b221a);
    busMuteButton.setButtonText(TR_ID("quadra:mixer.mute", "MUTE"));
    busMuteButton.onClick = [this] {
      if (selectedBus > 0)
        currentBus().mute.store(busMuteButton.getToggleState(),
                                std::memory_order_release);
    };
    addChildComponent(busMuteButton);

    setSelectedBus(initialBus);
    startTimerHz(30);
  }

  ~MasterPanel() override {
    stopTimer();
    graphicEq.attachProcessor(nullptr);
    enableEqButton.setLookAndFeel(nullptr);
    flatEqButton.setLookAndFeel(nullptr);
    curveLinkButton.setLookAndFeel(nullptr);
    analogButton.setLookAndFeel(nullptr);
    hpfToggle.setLookAndFeel(nullptr);
    lpfToggle.setLookAndFeel(nullptr);
    autoGainButton.setLookAndFeel(nullptr);
    compToggle.setLookAndFeel(nullptr);
    scHpfToggle.setLookAndFeel(nullptr);
    tubeToggle.setLookAndFeel(nullptr);
    busMuteButton.setLookAndFeel(nullptr);
    qKnob.setLookAndFeel(nullptr);
    hpfKnob.setLookAndFeel(nullptr);
    lpfKnob.setLookAndFeel(nullptr);
    compAmtKnob.setLookAndFeel(nullptr);
    compRatioKnob.setLookAndFeel(nullptr);
    compAtkKnob.setLookAndFeel(nullptr);
    compRelKnob.setLookAndFeel(nullptr);
    compMakeupKnob.setLookAndFeel(nullptr);
    compMixKnob.setLookAndFeel(nullptr);
    outputFader.setLookAndFeel(nullptr);
    ceilingKnob.setLookAndFeel(nullptr);
    limiterDriveKnob.setLookAndFeel(nullptr);
    for (auto &f : bandFaders)
      f.setLookAndFeel(nullptr);
  }

  void setSelectedBus(int busIndex) {
    selectedBus =
        juce::jlimit(0, quadra::QuadraMasterBus::kNumOutputBuses - 1, busIndex);
    for (int b = 0; b < quadra::QuadraMasterBus::kNumOutputBuses; ++b)
      busButtons[static_cast<size_t>(b)].setToggleState(
          b == selectedBus, juce::dontSendNotification);
    auto &bus = currentBus();
    graphicEq.attachProcessor(&bus.strip);
    busMuteButton.setVisible(selectedBus > 0);
    qKnob.setValue(
        bus.strip.eqBandQs[selectedBand].load(std::memory_order_relaxed),
        juce::dontSendNotification);
    peakLSmooth = peakRSmooth = compGrSmooth = limitGrSmooth = 0.0f;
    rmsSmooth = -60.0f;
    refreshFromProcessor();
    resized();
    repaint();
  }

  void paintOverChildren(juce::Graphics &g) override {
    for (int b = 0; b < quadra::QuadraMasterBus::kNumOutputBuses; ++b) {
      const bool hostOn = proc.isOutputBusEnabled(b);
      auto &btn = busButtons[static_cast<size_t>(b)];
      btn.setTooltip(hostOn ? juce::String() : "HOST OFF (pre-dial EQ/Comp)");
      const auto br = btn.getBounds().toFloat();
      const float dx = br.getRight() - 9.0f;
      const float dy = br.getCentreY();
      if (hostOn) {
        g.setColour(juce::Colour(kDotActive).withAlpha(0.28f));
        g.fillEllipse(dx - 5.0f, dy - 5.0f, 10.0f, 10.0f);
      }
      g.setColour(hostOn ? juce::Colour(kDotActive) : juce::Colour(kDotIdle));
      g.fillEllipse(dx - 2.4f, dy - 2.4f, 4.8f, 4.8f);
    }
  }

  void paint(juce::Graphics &g) override {
    // Photorealistic Nano Banana Mastering Rack chassis plate (walnut rails,
    // brushed champagne-silver EQ with 10 milled fader slots, dark bronze Comp
    // & Out).
    const auto &plate = hw::masterChassisImage();
    if (plate.isValid()) {
      g.setOpacity(1.0f);
      g.drawImage(plate, chassisBounds.toFloat(),
                  juce::RectanglePlacement::stretchToFit);
    } else {
      g.fillAll(juce::Colour(kBackdrop));
    }

    g.setColour(juce::Colour(0xff231b11));
    g.setFont(hw::silkscreenFont(10.2f, true, 0.03f));
    g.drawText(TR_ID("quadra:master.eq", "10-BAND MASTER GRAPHIC EQ"),
               eqTitleBounds, juce::Justification::centredLeft);
    g.setFont(hw::silkscreenFont(10.4f, true, 0.04f));
    g.drawText("Q " + juce::String(qKnob.getValue(), 1), qLabelBounds,
               juce::Justification::centredRight);

    // Fader band frequency labels.
    g.setColour(juce::Colour(0xff2a2115));
    g.setFont(hw::silkscreenFont(9.2f, true, 0.03f));
    for (int i = 0; i < 10; ++i)
      g.drawText(kEqBandLabels[i], faderLblBounds[static_cast<size_t>(i)],
                 juce::Justification::centred);

    g.setColour(juce::Colour(0xcc2c2317));
    g.setFont(hw::silkscreenFont(8.8f, false, 0.02f));
    g.drawText(juce::String(static_cast<int>(hpfKnob.getValue())) + " Hz",
               hpfValBounds, juce::Justification::centredLeft);
    g.drawText(juce::String(lpfKnob.getValue() / 1000.0, 1) + " kHz",
               lpfValBounds, juce::Justification::centredLeft);

    // Engraved titles onto the plate's riveted brass plaques.
    g.setColour(juce::Colour(0xff22180a));
    g.setFont(hw::silkscreenFont(10.6f, true, 0.10f));
    g.drawText("MASTER BUS COMP", compPlaqueBounds,
               juce::Justification::centred);
    g.drawText(
        selectedBus == 0
            ? "MASTER OUTPUT"
            : TR_ID(kOutIds[selectedBus], kOutEn[selectedBus]).toUpperCase(),
        outPlaqueBounds, juce::Justification::centred);

    // Clipped analog GR VU meter inside the plate's milled VU bezel + GR OLED.
    const float grDb = juce::jlimit(-20.0f, 0.0f, compGrSmooth);
    const float grNorm = 1.0f - juce::jlimit(0.0f, 1.0f, -grDb / 20.0f);
    hw::drawClippedVuMeter(g, compVuBounds.toFloat(), grNorm, "GAIN REDUCTION",
                           true);
    drawOledScreen(g, compGrOled.toFloat());
    g.setColour(juce::Colour(grDb < -0.1f ? kAccent : 0xffd7cdb9));
    g.setFont(hw::silkscreenFont(9.8f, true, 0.04f));
    g.drawText("GR " + juce::String(grDb, 1) + " dB", compGrOled,
               juce::Justification::centred);

    auto drawLbl = [&](const juce::Rectangle<int> &r, const char *txt) {
      g.setColour(juce::Colour(0xffe0d2b6));
      g.setFont(hw::silkscreenFont(9.2f, true, 0.07f));
      g.drawText(txt, r, juce::Justification::centred);
    };
    drawLbl(compLblBounds[0], "THRESH");
    drawLbl(compLblBounds[1], "RATIO");
    drawLbl(compLblBounds[2], "ATTACK");
    drawLbl(compLblBounds[3], "RELEASE");
    drawLbl(compLblBounds[4], "MAKEUP");
    drawLbl(compLblBounds[5], "MIX");

    drawOledScreen(g, outDbOled.toFloat());
    g.setColour(juce::Colour(0xfff0dfbe));
    g.setFont(hw::silkscreenFont(10.0f, true, 0.04f));
    g.drawText(gainToDbString(static_cast<float>(outputFader.getValue())),
               outDbOled, juce::Justification::centred);

    drawOledScreen(g, lufsOled.toFloat());
    g.setColour(juce::Colour(0xff9ee0c2));
    g.setFont(hw::silkscreenFont(9.5f, true, 0.04f));
    g.drawText(juce::String(rmsSmooth, 1) + " LUFS", lufsOled,
               juce::Justification::centred);

    drawLbl(ceilingLblBounds, "CEILING");
    drawLbl(limDriveLblBounds, "LIMITER");

    g.setColour(juce::Colour(0xffd7c8ae));
    g.setFont(hw::silkscreenFont(8.6f, true, 0.06f));
    g.drawText("OUT L/R", outMeterLbl, juce::Justification::centred);
    g.drawText("LIMIT GR", limMeterLbl, juce::Justification::centred);
    BoutiqueLookAndFeel::drawStereoSegmentedMeter(
        g, outMeterBounds.toFloat(), peakToMeterNorm(peakLSmooth),
        peakToMeterNorm(peakRSmooth), 16, juce::Colour(kMeterGreen),
        juce::Colour(kMeterAmber), juce::Colour(kMeterRed));

    drawOledScreen(g, limMeterBounds.toFloat());
    const float lFrac = juce::jlimit(0.0f, 1.0f, -limitGrSmooth / 18.0f);
    if (lFrac > 0.005f) {
      g.setColour(juce::Colour(0xffe04e42));
      g.fillRoundedRectangle(limMeterBounds.toFloat().reduced(2.0f).withHeight(
                                 (limMeterBounds.getHeight() - 4.0f) * lFrac),
                             2.0f);
    }
  }

  void resized() override {
    auto area = getLocalBounds();
    auto busBar = area.removeFromTop(26);
    for (int b = 0; b < quadra::QuadraMasterBus::kNumOutputBuses; ++b) {
      busButtons[static_cast<size_t>(b)].setBounds(
          busBar.removeFromLeft(b == 0 ? 142 : 96));
      busBar.removeFromLeft(5);
    }
    area.removeFromTop(6);
    chassisBounds = area;

    const float bx = static_cast<float>(area.getX());
    const float by = static_cast<float>(area.getY());
    const float bw = static_cast<float>(area.getWidth());
    const float bh = static_cast<float>(area.getHeight());
    auto rel = [&](float rx, float ry, float rw, float rh) {
      return juce::Rectangle<int>(static_cast<int>(std::round(bx + rx * bw)),
                                  static_cast<int>(std::round(by + ry * bh)),
                                  static_cast<int>(std::round(rw * bw)),
                                  static_cast<int>(std::round(rh * bh)));
    };

    // Left brushed champagne-silver top bar (between corner screws).
    auto topBar = rel(0.068f, 0.012f, 0.528f, 0.068f);
    eqTitleBounds = topBar.removeFromLeft(166);
    enableEqButton.setBounds(topBar.removeFromLeft(58).reduced(0, 6));
    topBar.removeFromLeft(4);
    flatEqButton.setBounds(topBar.removeFromLeft(46).reduced(0, 6));
    topBar.removeFromLeft(4);
    curveLinkButton.setBounds(topBar.removeFromLeft(74).reduced(0, 6));
    topBar.removeFromLeft(4);
    analogButton.setBounds(topBar.removeFromLeft(54).reduced(0, 6));
    qKnob.setBounds(topBar.removeFromRight(32).withSizeKeepingCentre(30, 30));
    topBar.removeFromRight(3);
    qLabelBounds = topBar.removeFromRight(40);

    // GraphicEQComponent inside the exact milled dark OLED bezel.
    graphicEq.setBounds(rel(0.061f, 0.132f, 0.543f, 0.324f));

    // 10 physical EQ faders aligned pixel-exact to the 10 milled slots.
    static constexpr float kSlotX[10] = {0.0874f, 0.1417f, 0.1968f, 0.2511f,
                                         0.3058f, 0.3605f, 0.4152f, 0.4699f,
                                         0.5242f, 0.5792f};
    const int fTop = static_cast<int>(std::round(by + 0.544f * bh));
    const int fH = static_cast<int>(std::round(0.322f * bh));
    const int fW = juce::jmax(22, static_cast<int>(std::round(0.026f * bw)));
    for (int i = 0; i < 10; ++i) {
      const int cx = static_cast<int>(std::round(bx + kSlotX[i] * bw));
      bandFaders[static_cast<size_t>(i)].setBounds(cx - fW / 2, fTop, fW, fH);
      faderLblBounds[static_cast<size_t>(i)] = {cx - 16, fTop + fH + 2, 32, 13};
    }

    // Bottom silver utility strip (y=0.922..0.985).
    auto utilBar = rel(0.068f, 0.922f, 0.528f, 0.062f);
    hpfToggle.setBounds(utilBar.removeFromLeft(44).reduced(0, 4));
    utilBar.removeFromLeft(4);
    hpfKnob.setBounds(utilBar.removeFromLeft(28));
    utilBar.removeFromLeft(2);
    hpfValBounds = utilBar.removeFromLeft(48);
    utilBar.removeFromLeft(10);
    lpfToggle.setBounds(utilBar.removeFromLeft(44).reduced(0, 4));
    utilBar.removeFromLeft(4);
    lpfKnob.setBounds(utilBar.removeFromLeft(28));
    utilBar.removeFromLeft(2);
    lpfValBounds = utilBar.removeFromLeft(52);
    autoGainButton.setBounds(utilBar.removeFromRight(82).reduced(0, 4));

    // Right Top: Master Bus Comp aligned to plate's brass plaque & VU bezel.
    compPlaqueBounds = rel(0.768f, 0.030f, 0.098f, 0.045f);
    compToggle.setBounds(rel(0.875f, 0.032f, 0.072f, 0.042f));
    compVuBounds = rel(0.768f, 0.132f, 0.098f, 0.140f);
    compGrOled = rel(0.876f, 0.180f, 0.076f, 0.046f);

    auto placeK = [](juce::Rectangle<int> cell, juce::Slider &s,
                     juce::Rectangle<int> &lbl) {
      lbl = cell.removeFromBottom(12);
      const int ks =
          juce::jmin(46, juce::jmin(cell.getWidth(), cell.getHeight()));
      s.setBounds(cell.withSizeKeepingCentre(ks, ks));
    };
    auto cRow1 = rel(0.678f, 0.295f, 0.280f, 0.095f);
    const int kw1 = cRow1.getWidth() / 4;
    placeK(cRow1.removeFromLeft(kw1), compAmtKnob, compLblBounds[0]);
    placeK(cRow1.removeFromLeft(kw1), compRatioKnob, compLblBounds[1]);
    placeK(cRow1.removeFromLeft(kw1), compAtkKnob, compLblBounds[2]);
    placeK(cRow1, compRelKnob, compLblBounds[3]);

    auto cRow2 = rel(0.678f, 0.394f, 0.280f, 0.095f);
    const int kw2 = cRow2.getWidth() / 4;
    placeK(cRow2.removeFromLeft(kw2), compMakeupKnob, compLblBounds[4]);
    placeK(cRow2.removeFromLeft(kw2), compMixKnob, compLblBounds[5]);
    auto tCol = cRow2.reduced(4, 3);
    scHpfToggle.setBounds(tCol.removeFromTop(20));
    tCol.removeFromTop(5);
    tubeToggle.setBounds(tCol.removeFromTop(20));

    // Right Bottom: Master Output aligned to plate's brass plaque & fader slot.
    outPlaqueBounds = rel(0.768f, 0.530f, 0.098f, 0.044f);
    const int outCx = static_cast<int>(std::round(bx + 0.7141f * bw));
    const int outTop = static_cast<int>(std::round(by + 0.606f * bh));
    const int outH = static_cast<int>(std::round(0.312f * bh));
    outputFader.setBounds(outCx - 16, outTop, 32, outH);
    outDbOled = {outCx - 24, outTop - 24, 48, 19};

    auto ceCell = rel(0.766f, 0.610f, 0.096f, 0.115f);
    ceilingLblBounds = ceCell.removeFromBottom(12);
    const int cs =
        juce::jmin(48, juce::jmin(ceCell.getWidth(), ceCell.getHeight()));
    ceilingKnob.setBounds(ceCell.withSizeKeepingCentre(cs, cs));

    auto liCell = rel(0.766f, 0.735f, 0.096f, 0.115f);
    limDriveLblBounds = liCell.removeFromBottom(12);
    const int ls =
        juce::jmin(48, juce::jmin(liCell.getWidth(), liCell.getHeight()));
    limiterDriveKnob.setBounds(liCell.withSizeKeepingCentre(ls, ls));

    if (selectedBus > 0)
      busMuteButton.setBounds(rel(0.778f, 0.860f, 0.072f, 0.036f));
    lufsOled = rel(0.766f, 0.905f, 0.098f, 0.045f);

    outMeterLbl = rel(0.875f, 0.585f, 0.042f, 0.028f);
    limMeterLbl = rel(0.920f, 0.585f, 0.042f, 0.028f);
    outMeterBounds = rel(0.880f, 0.618f, 0.030f, 0.328f);
    limMeterBounds = rel(0.926f, 0.618f, 0.024f, 0.328f);
  }

  void refreshFromProcessor() {
    auto &bus = currentBus();
    enableEqButton.setToggleState(
        bus.strip.eqEnabled.load(std::memory_order_relaxed),
        juce::dontSendNotification);
    analogButton.setToggleState(bus.eqAnalogSat.load(std::memory_order_relaxed),
                                juce::dontSendNotification);
    hpfToggle.setToggleState(bus.eqHpfEnabled.load(std::memory_order_relaxed),
                             juce::dontSendNotification);
    lpfToggle.setToggleState(bus.eqLpfEnabled.load(std::memory_order_relaxed),
                             juce::dontSendNotification);
    autoGainButton.setToggleState(
        bus.eqAutoGain.load(std::memory_order_relaxed),
        juce::dontSendNotification);
    if (!hpfKnob.isMouseButtonDown())
      hpfKnob.setValue(bus.eqHpfHz.load(std::memory_order_relaxed),
                       juce::dontSendNotification);
    if (!lpfKnob.isMouseButtonDown())
      lpfKnob.setValue(bus.eqLpfHz.load(std::memory_order_relaxed),
                       juce::dontSendNotification);
    for (int i = 0; i < 10; ++i) {
      if (!bandFaders[static_cast<size_t>(i)].isMouseButtonDown())
        bandFaders[static_cast<size_t>(i)].setValue(
            bus.strip.eqBands[i].load(std::memory_order_relaxed),
            juce::dontSendNotification);
    }

    compToggle.setToggleState(bus.compEnabled.load(std::memory_order_relaxed),
                              juce::dontSendNotification);
    scHpfToggle.setToggleState(bus.compScHpf.load(std::memory_order_relaxed),
                               juce::dontSendNotification);
    tubeToggle.setToggleState(bus.compTubeMode.load(std::memory_order_relaxed),
                              juce::dontSendNotification);
    if (!compAmtKnob.isMouseButtonDown())
      compAmtKnob.setValue(bus.compAmount.load(), juce::dontSendNotification);
    if (!compRatioKnob.isMouseButtonDown())
      compRatioKnob.setValue(bus.compRatio.load(), juce::dontSendNotification);
    if (!compAtkKnob.isMouseButtonDown())
      compAtkKnob.setValue(bus.compAttackMs.load(), juce::dontSendNotification);
    if (!compRelKnob.isMouseButtonDown())
      compRelKnob.setValue(bus.compReleaseMs.load(),
                           juce::dontSendNotification);
    if (!compMakeupKnob.isMouseButtonDown())
      compMakeupKnob.setValue(bus.compMakeupDb.load(),
                              juce::dontSendNotification);
    if (!compMixKnob.isMouseButtonDown())
      compMixKnob.setValue(bus.compMix.load(), juce::dontSendNotification);
    if (!ceilingKnob.isMouseButtonDown())
      ceilingKnob.setValue(bus.limiterCeilingDb.load(),
                           juce::dontSendNotification);
    if (!limiterDriveKnob.isMouseButtonDown())
      limiterDriveKnob.setValue(bus.limiterDriveDb.load(),
                                juce::dontSendNotification);
    busMuteButton.setToggleState(bus.mute.load(std::memory_order_relaxed),
                                 juce::dontSendNotification);
    if (!outputFader.isMouseButtonDown()) {
      const float g =
          (selectedBus == 0)
              ? proc.getApvts().getRawParameterValue("masterGain")->load()
              : bus.gain.load(std::memory_order_relaxed);
      outputFader.setValue(g, juce::dontSendNotification);
    }
  }

private:
  quadra::QuadraMasterBus::OutputBusChain &currentBus() {
    return proc.getRack().getMasterBus().getBus(selectedBus);
  }

  void timerCallback() override {
    refreshFromProcessor();
    auto &bus = currentBus();
    peakLSmooth = juce::jmax(bus.peakL.load(std::memory_order_relaxed),
                             peakLSmooth * 0.88f);
    peakRSmooth = juce::jmax(bus.peakR.load(std::memory_order_relaxed),
                             peakRSmooth * 0.88f);
    if (peakLSmooth < 0.0005f)
      peakLSmooth = 0.0f;
    if (peakRSmooth < 0.0005f)
      peakRSmooth = 0.0f;
    compGrSmooth =
        juce::jmin(compGrSmooth * 0.88f, bus.getCompGainReductionDb());
    if (compGrSmooth > -0.05f)
      compGrSmooth = 0.0f;
    limitGrSmooth =
        juce::jmin(limitGrSmooth * 0.90f, bus.getLimiterGainReductionDb());
    if (limitGrSmooth > -0.05f)
      limitGrSmooth = 0.0f;
    const float r = bus.rmsDb.load(std::memory_order_relaxed);
    rmsSmooth = rmsSmooth * 0.85f + r * 0.15f;
    repaint();
  }

  QuadraPluginProcessor &proc;
  int selectedBus = 0;
  int selectedBand = 4;
  std::array<juce::TextButton, quadra::QuadraMasterBus::kNumOutputBuses>
      busButtons;

  Fanfare::GraphicEQComponent graphicEq;
  std::array<juce::Slider, 10> bandFaders;
  std::array<juce::Rectangle<int>, 10> faderLblBounds;
  juce::TextButton enableEqButton, flatEqButton, curveLinkButton, analogButton;
  juce::Slider qKnob, hpfKnob, lpfKnob;
  juce::TextButton hpfToggle, lpfToggle, autoGainButton;

  juce::TextButton compToggle, scHpfToggle, tubeToggle, busMuteButton;
  juce::Slider compAmtKnob, compRatioKnob, compAtkKnob, compRelKnob;
  juce::Slider compMakeupKnob, compMixKnob;
  juce::Slider outputFader, ceilingKnob, limiterDriveKnob;

  float peakLSmooth = 0.0f, peakRSmooth = 0.0f;
  float compGrSmooth = 0.0f, limitGrSmooth = 0.0f, rmsSmooth = -60.0f;

  juce::Rectangle<int> chassisBounds;
  juce::Rectangle<int> eqTitleBounds, qLabelBounds, hpfValBounds, lpfValBounds;
  juce::Rectangle<int> compPlaqueBounds, outPlaqueBounds;
  juce::Rectangle<int> compVuBounds, compGrOled;
  std::array<juce::Rectangle<int>, 6> compLblBounds;
  juce::Rectangle<int> outDbOled, lufsOled, ceilingLblBounds, limDriveLblBounds;
  juce::Rectangle<int> outMeterLbl, limMeterLbl, outMeterBounds, limMeterBounds;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MasterPanel)
};

// ---------------------------------------------------------------------------
// FX tab
// ---------------------------------------------------------------------------
QuadraMultiFxTab::QuadraMultiFxTab(QuadraPluginProcessor &p) : proc(p) {
  for (int t = 0; t < kNumTargets; ++t) {
    auto &button = targetButtons[t];
    button.setButtonText(TR_ID(kTargetIds[t], kTargetEn[t]));
    button.setClickingTogglesState(true);
    button.setRadioGroupId(7302);
    button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(kAccent));
    button.setColour(juce::TextButton::buttonColourId, juce::Colour(kCard));
    button.setColour(juce::TextButton::textColourOffId,
                     juce::Colour(kMutedText));
    button.setColour(juce::TextButton::textColourOnId, juce::Colour(kText));
    button.onClick = [this, t] { setTargetIndex(t); };
    addAndMakeVisible(button);
  }
  setTargetIndex(0);
  startTimerHz(30);
}

QuadraMultiFxTab::~QuadraMultiFxTab() { stopTimer(); }

void QuadraMultiFxTab::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(kBackdrop));
}

void QuadraMultiFxTab::resized() {
  auto area = getLocalBounds();
  auto pills = area.removeFromTop(26);
  const int pillW = juce::jmin(96, pills.getWidth() / kNumTargets);
  for (int t = 0; t < kNumTargets; ++t) {
    targetButtons[t].setBounds(pills.removeFromLeft(pillW).reduced(2, 0));
    pills.removeFromLeft(4);
  }
  area.removeFromTop(6);
  if (content != nullptr)
    content->setBounds(area);
}

void QuadraMultiFxTab::setTargetIndex(int index) {
  const int clamped = juce::jlimit(0, kNumTargets - 1, index);
  if (clamped == targetIndex)
    return;
  targetIndex = clamped;
  for (int t = 0; t < kNumTargets; ++t)
    targetButtons[t].setToggleState(t == clamped, juce::dontSendNotification);
  rebuildContent();
}

void QuadraMultiFxTab::setMasterBusIndex(int busIndex) {
  pendingMasterBus =
      juce::jlimit(0, quadra::QuadraMasterBus::kNumOutputBuses - 1, busIndex);
  if (targetIndex != kMasterTarget) {
    setTargetIndex(kMasterTarget);
    return;
  }
  if (auto *mp = dynamic_cast<MasterPanel *>(content.get()))
    mp->setSelectedBus(pendingMasterBus);
}

void QuadraMultiFxTab::rebuildContent() {
  if (content != nullptr) {
    removeChildComponent(content.get());
    content.reset();
  }
  if (targetIndex == kMasterTarget)
    content = std::make_unique<MasterPanel>(proc, pendingMasterBus);
  else if (targetIndex >= 0)
    content = std::make_unique<AuxRackPanel>(proc, targetIndex);
  if (content != nullptr)
    addAndMakeVisible(*content);
  resized();
}

void QuadraMultiFxTab::refreshLabels() {
  for (int t = 0; t < kNumTargets; ++t)
    targetButtons[t].setButtonText(TR_ID(kTargetIds[t], kTargetEn[t]));
  rebuildContent();
  repaint();
}

void QuadraMultiFxTab::timerCallback() {
  if (auto *panel = dynamic_cast<AuxRackPanel *>(content.get()))
    panel->refreshFromRack();
  repaint();
}

} // namespace quadra::ui
