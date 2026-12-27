#pragma once

#include <JuceHeader.h>
#include <cmath>

#include "BoutiqueLookAndFeel.h"
#include "I18n.h"
#include "QuadraChassisAssetsData.h"
#include "QuadraHwSpritesData.h"
#include "QuadraSlotConfig.h"

// Shared boutique hardware styling primitives for Quadraq:
// - DIN 1451 (Bahnschrift / Helvetica Neue) studio silkscreen typography
//   with automatic CJK / Indic / Thai fallback via BoutiqueLookAndFeel::uiFont
// - 4x-supersampled zero-wobble machined knob with continuous glowing LED arc
// - Concave brushed-aluminum fader caps in recessed dark slots
// - Recessed dark-bezel backlit hardware keycaps (push & toggle)
// - Circular 4-screw vintage backlit analog VU meters & recessed glass frames
// - Photorealistic Nano Banana orthographic chassis plates (500-series FX,
//   Master Mastering Rack, Grand 73 Studio C)
namespace quadra::ui::hw {

inline juce::Font silkscreenFont(float height, bool bold = true,
                                 float kerning = 0.06f) {
  if (Fanfare::I18n::getInstance().isCjkActive())
    return BoutiqueLookAndFeel::uiFont(height, bold);
  if (Fanfare::I18n::getInstance().isCjkActive())
    return BoutiqueLookAndFeel::uiFont(height, bold);
#if JUCE_WINDOWS
  auto f = juce::Font(
      juce::FontOptions("Bahnschrift", height,
                        bold ? juce::Font::bold : juce::Font::plain));
#elif JUCE_MAC
  auto f = juce::Font(
      juce::FontOptions("Helvetica Neue", height,
                        bold ? juce::Font::bold : juce::Font::plain));
#else
  auto f = BoutiqueLookAndFeel::uiFont(height, bold);
#endif
  f.setExtraKerningFactor(kerning);
  return f;
}

inline void drawWalnutRail(juce::Graphics &g, juce::Rectangle<float> r) {
  juce::ColourGradient wood(juce::Colour(0xff52321e), r.getX(), r.getY(),
                            juce::Colour(0xff26140a), r.getRight(), r.getY(),
                            false);
  g.setGradientFill(wood);
  g.fillRoundedRectangle(r, 3.0f);
  g.setColour(juce::Colour(0x22000000));
  for (float x = r.getX() + 2.5f; x < r.getRight() - 2.0f; x += 3.0f)
    g.drawLine(x, r.getY() + 3.0f, x, r.getBottom() - 3.0f, 0.9f);
  g.setColour(juce::Colour(0x28dfa977));
  g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 0.8f);
}

inline void drawBrassScrew(juce::Graphics &g, float cx, float cy,
                           float r = 3.8f) {
  g.setColour(juce::Colour(0x90000000));
  g.fillEllipse(cx - r + 0.7f, cy - r + 1.0f, r * 2.0f, r * 2.0f);
  juce::ColourGradient head(juce::Colour(0xffdfc28a), cx - r * 0.5f,
                            cy - r * 0.5f, juce::Colour(0xff775a2b),
                            cx + r * 0.6f, cy + r * 0.7f, true);
  g.setGradientFill(head);
  g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
  g.setColour(juce::Colour(0xff3e2d14));
  g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 0.75f);
  g.setColour(juce::Colour(0xff2c1f0c));
  g.drawLine(cx - r * 0.65f, cy - r * 0.28f, cx + r * 0.65f, cy + r * 0.28f,
             1.15f);
}

inline void drawBrassNameplate(juce::Graphics &g, juce::Rectangle<float> r,
                               const juce::String &text, float fontH = 11.0f) {
  g.setColour(juce::Colour(0x88000000));
  g.fillRoundedRectangle(r.translated(0.0f, 1.4f), 3.0f);
  juce::ColourGradient brass(juce::Colour(0xffdec182), r.getX(), r.getY(),
                             juce::Colour(0xff9c7a3d), r.getX(), r.getBottom(),
                             false);
  g.setGradientFill(brass);
  g.fillRoundedRectangle(r, 3.0f);
  g.setColour(juce::Colour(0xff5a431d));
  g.drawRoundedRectangle(r, 3.0f, 1.0f);
  g.setColour(juce::Colour(0x55fff4d6));
  g.drawLine(r.getX() + 3.0f, r.getY() + 1.1f, r.getRight() - 3.0f,
             r.getY() + 1.1f, 0.9f);
  // Corner rivets.
  g.setColour(juce::Colour(0xff4c3818));
  g.fillEllipse(r.getX() + 5.0f, r.getCentreY() - 1.5f, 3.0f, 3.0f);
  g.fillEllipse(r.getRight() - 8.0f, r.getCentreY() - 1.5f, 3.0f, 3.0f);
  g.setColour(juce::Colour(0xff1e160a));
  g.setFont(silkscreenFont(fontH, true, 0.10f));
  g.drawText(text, r.reduced(12.0f, 0.0f).toNearestInt(),
             juce::Justification::centred, true);
}

inline void drawReadoutPill(juce::Graphics &g, juce::Rectangle<float> r,
                            const juce::String &text,
                            juce::Colour textCol = juce::Colour(0xffecdcc0),
                            float fontH = 10.2f) {
  g.setColour(juce::Colour(0xff0b0c0e));
  g.fillRoundedRectangle(r, 3.0f);
  g.setColour(juce::Colour(0x90000000));
  g.drawRoundedRectangle(r.reduced(0.5f), 3.0f, 1.0f);
  g.setColour(juce::Colour(0x20ffffff));
  g.drawLine(r.getX() + 3.0f, r.getBottom() - 0.8f, r.getRight() - 3.0f,
             r.getBottom() - 0.8f, 0.7f);
  g.setColour(textCol);
  g.setFont(silkscreenFont(fontH, false, 0.04f));
  g.drawText(text, r.reduced(2.0f, 0.0f).toNearestInt(),
             juce::Justification::centred, true);
}

inline void drawRecessedGlassFrame(juce::Graphics &g, juce::Rectangle<float> r) {
  g.setColour(juce::Colour(0xff090c10));
  g.fillRoundedRectangle(r, 5.0f);
  g.setColour(juce::Colour(0xff2c333d));
  g.drawRoundedRectangle(r.expanded(0.5f), 5.5f, 1.1f);
  g.setColour(juce::Colour(0xcc000000));
  g.drawRoundedRectangle(r.reduced(0.8f), 4.2f, 1.6f);
}

inline void drawDiagonalGlassSheen(juce::Graphics &g,
                                   juce::Rectangle<float> inner) {
  g.saveState();
  juce::Path clip;
  clip.addRoundedRectangle(inner, 3.5f);
  g.reduceClipRegion(clip);
  juce::Path sheen;
  sheen.startNewSubPath(inner.getX(), inner.getY());
  sheen.lineTo(inner.getX() + inner.getWidth() * 0.62f, inner.getY());
  sheen.lineTo(inner.getX() + inner.getWidth() * 0.24f, inner.getBottom());
  sheen.lineTo(inner.getX(), inner.getBottom());
  sheen.closeSubPath();
  juce::ColourGradient gloss(juce::Colour(0x16ffffff), inner.getX(),
                             inner.getY(), juce::Colour(0x00ffffff),
                             inner.getX() + inner.getWidth() * 0.45f,
                             inner.getBottom(), false);
  g.setGradientFill(gloss);
  g.fillPath(sheen);
  g.restoreState();
}

// Circular 4-screw vintage backlit analog VU meter (matches Grand 73 header).
inline void drawVintageRoundVu(juce::Graphics &g, juce::Rectangle<float> box,
                               float peakNorm, const juce::String &label,
                               bool isGr = false) {
  g.setColour(juce::Colour(0xff101114));
  g.fillRoundedRectangle(box, 5.0f);
  g.setColour(juce::Colour(0xff383a40));
  g.drawRoundedRectangle(box.reduced(0.5f), 5.0f, 1.0f);

  // 4 corner chassis screws.
  const float sc = 3.6f;
  for (auto pt : {juce::Point<float>(box.getX() + sc, box.getY() + sc),
                  juce::Point<float>(box.getRight() - sc, box.getY() + sc),
                  juce::Point<float>(box.getX() + sc, box.getBottom() - sc),
                  juce::Point<float>(box.getRight() - sc, box.getBottom() - sc)}) {
    g.setColour(juce::Colour(0xff2c2f35));
    g.fillEllipse(pt.x - 1.7f, pt.y - 1.7f, 3.4f, 3.4f);
    g.setColour(juce::Colour(0xff0b0c0e));
    g.drawLine(pt.x - 1.1f, pt.y - 0.7f, pt.x + 1.1f, pt.y + 0.7f, 0.75f);
  }

  const float diam = juce::jmin(box.getWidth(), box.getHeight()) - 6.0f;
  if (diam < 14.0f)
    return;
  const float cx = box.getCentreX();
  const float cy = box.getCentreY();
  const float rad = diam * 0.5f;

  // Recessed metallic bezel ring.
  g.setColour(juce::Colour(0xff050607));
  g.fillEllipse(cx - rad - 1.4f, cy - rad - 1.4f, (rad + 1.4f) * 2.0f,
                (rad + 1.4f) * 2.0f);

  g.saveState();
  juce::Path clip;
  clip.addEllipse(cx - rad, cy - rad, diam, diam);
  g.reduceClipRegion(clip);

  // Warm backlit cream dial face.
  juce::ColourGradient dial(juce::Colour(0xfffff2d4), cx, cy - rad * 0.35f,
                            juce::Colour(0xffc9a667), cx, cy + rad, true);
  g.setGradientFill(dial);
  g.fillEllipse(cx - rad, cy - rad, diam, diam);

  // Upward fan scale anchored below lower rim.
  const float pivotY = cy + rad * 0.62f;
  const float arcR = rad * 1.14f;
  constexpr float kPi = juce::MathConstants<float>::pi;
  constexpr float kStart = -0.74f * kPi;
  constexpr float kEnd = -0.26f * kPi;

  juce::Path scaleArc;
  scaleArc.addCentredArc(cx, pivotY, arcR, arcR, 0.0f,
                         kStart + juce::MathConstants<float>::halfPi,
                         kEnd + juce::MathConstants<float>::halfPi, true);
  g.setColour(juce::Colour(0xff2c2112));
  g.strokePath(scaleArc, juce::PathStrokeType(0.95f));

  for (int i = 0; i <= 6; ++i) {
    const float f = static_cast<float>(i) / 6.0f;
    const float ang = kStart + f * (kEnd - kStart);
    const bool red = isGr ? (i <= 1) : (i >= 5);
    g.setColour(red ? juce::Colour(0xffbe2b1f) : juce::Colour(0xff2c2112));
    g.drawLine(cx + std::cos(ang) * (arcR - 4.2f),
               pivotY + std::sin(ang) * (arcR - 4.2f),
               cx + std::cos(ang) * (arcR + 1.2f),
               pivotY + std::sin(ang) * (arcR + 1.2f), red ? 1.5f : 1.0f);
  }

  g.setColour(juce::Colour(0xff382a16));
  g.setFont(silkscreenFont(juce::jlimit(6.5f, 9.0f, diam * 0.21f), true, 0.04f));
  g.drawText(label,
             juce::Rectangle<float>(cx - rad, cy - rad * 0.14f, diam,
                                    rad * 0.62f)
                 .toNearestInt(),
             juce::Justification::centred);

  // Needle.
  const float clamped = juce::jlimit(0.0f, 1.0f, peakNorm);
  const float nAng = kStart + clamped * (kEnd - kStart);
  g.setColour(juce::Colour(0x55000000));
  g.drawLine(cx + 1.0f, pivotY + 1.0f,
             cx + std::cos(nAng) * (arcR + 2.0f) + 1.0f,
             pivotY + std::sin(nAng) * (arcR + 2.0f) + 1.0f, 1.5f);
  g.setColour(juce::Colour(0xff18120a));
  g.drawLine(cx, pivotY, cx + std::cos(nAng) * (arcR + 2.0f),
             pivotY + std::sin(nAng) * (arcR + 2.0f), 1.4f);

  // Dark bottom pivot cap.
  g.setColour(juce::Colour(0xff14161a));
  g.fillEllipse(cx - rad * 0.36f, cy + rad * 0.44f, rad * 0.72f, rad * 0.72f);

  // Curved glass specular highlight.
  juce::ColourGradient glass(juce::Colour(0x30ffffff), cx, cy - rad,
                             juce::Colour(0x00ffffff), cx, cy, false);
  g.setGradientFill(glass);
  g.fillEllipse(cx - rad, cy - rad, diam, diam);
  g.restoreState();

  g.setColour(juce::Colour(0xff52565e));
  g.drawEllipse(cx - rad - 0.6f, cy - rad - 0.6f, (rad + 0.6f) * 2.0f,
                (rad + 0.6f) * 2.0f, 1.0f);
}

class BoutiqueKnobLookAndFeel : public juce::LookAndFeel_V4 {
public:
  BoutiqueKnobLookAndFeel() {
    knobSprite = juce::ImageFileFormat::loadFrom(
        quadra::assets::kHwKnobSpritePng,
        quadra::assets::kHwKnobSpritePngSize);
    faderCapSprite = juce::ImageFileFormat::loadFrom(
        quadra::assets::kHwFaderCapSpritePng,
        quadra::assets::kHwFaderCapSpritePngSize);
  }

  void drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height,
                        float sliderPos, float rotaryStartAngle,
                        float rotaryEndAngle, juce::Slider &slider) override {
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float outerR = juce::jmin(width, height) * 0.5f - 2.0f;
    if (outerR < 6.0f)
      return;

    const juce::Colour accent =
        slider.isColourSpecified(juce::Slider::rotarySliderFillColourId)
            ? slider.findColour(juce::Slider::rotarySliderFillColourId)
            : juce::Colour(0xfff0a942);

    // Continuous recessed LED collar track around the 270-degree sweep.
    const float arcR = outerR - 1.2f;
    juce::Path bgTrack;
    bgTrack.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle,
                          rotaryEndAngle, true);
    g.setColour(juce::Colour(0x990c0e11));
    g.strokePath(bgTrack,
                 juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));

    const float valAngle =
        rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    if (sliderPos > 0.005f) {
      juce::Path litArc;
      litArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, valAngle,
                           true);
      g.setColour(accent.withAlpha(0.28f));
      g.strokePath(litArc,
                   juce::PathStrokeType(5.4f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
      g.setColour(accent);
      g.strokePath(litArc,
                   juce::PathStrokeType(2.2f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
      g.setColour(accent.brighter(0.55f));
      g.strokePath(litArc,
                   juce::PathStrokeType(0.95f, juce::PathStrokeType::curved,
                                        juce::PathStrokeType::rounded));
    }

    // Soft drop shadow beneath the machined knob body.
    const float targetDiam = outerR * 1.66f;
    g.setColour(juce::Colour(0x78000000));
    g.fillEllipse(cx - targetDiam * 0.48f, cy - targetDiam * 0.44f + 1.8f,
                  targetDiam * 0.96f, targetDiam * 0.96f);

    // 4x-supersampled zero-wobble machined knob sprite (pointer points UP at 0 rad).
    if (knobSprite.isValid()) {
      const float scale = targetDiam / static_cast<float>(knobSprite.getWidth());
      const float halfW = static_cast<float>(knobSprite.getWidth()) * 0.5f;
      const float halfH = static_cast<float>(knobSprite.getHeight()) * 0.5f;
      auto xform = juce::AffineTransform::translation(-halfW, -halfH)
                       .scaled(scale)
                       .rotated(valAngle)
                       .translated(cx, cy);
      g.setOpacity(1.0f);
      g.drawImageTransformed(knobSprite, xform, false);
    }
  }

  void drawLinearSlider(juce::Graphics &g, int x, int y, int width, int height,
                        float sliderPos, float minSliderPos, float maxSliderPos,
                        juce::Slider::SliderStyle style,
                        juce::Slider &slider) override {
    if (style != juce::Slider::LinearVertical) {
      juce::LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos,
                                             minSliderPos, maxSliderPos, style,
                                             slider);
      return;
    }

    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float slotTop = static_cast<float>(y) + 8.0f;
    const float slotBot = static_cast<float>(y + height) - 8.0f;
    const bool onChassisSlot = (slider.getComponentID() == "chassis_slot_fader");

    if (!onChassisSlot) {
      const float slotW = 5.0f;
      const float slotH = juce::jmax(10.0f, slotBot - slotTop);
      g.setColour(juce::Colour(0xff07080a));
      g.fillRoundedRectangle(cx - slotW * 0.5f, slotTop, slotW, slotH, 2.2f);
      g.setColour(juce::Colour(0x28ffffff));
      g.drawRoundedRectangle(cx - slotW * 0.5f - 0.5f, slotTop - 0.5f,
                             slotW + 1.0f, slotH + 1.0f, 2.5f, 0.7f);
    }

    const float clampedY = juce::jlimit(slotTop, slotBot, sliderPos);
    const float capW = juce::jlimit(18.0f, 32.0f, static_cast<float>(width) * 0.92f);
    const float capH = capW * 0.72f;
    const juce::Rectangle<float> capRect(cx - capW * 0.5f, clampedY - capH * 0.5f,
                                         capW, capH);
    // Subtle drop shadow beneath aluminum fader cap.
    g.setColour(juce::Colour(0x70000000));
    g.fillRoundedRectangle(capRect.translated(0.0f, 2.0f), 2.5f);
    if (faderCapSprite.isValid()) {
      g.setOpacity(1.0f);
      g.drawImage(faderCapSprite, capRect, juce::RectanglePlacement::stretchToFit);
    }
  }

  void drawButtonBackground(juce::Graphics &g, juce::Button &b,
                            const juce::Colour & /*bg*/, bool highlighted,
                            bool down) override {
    const auto outer = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = b.getToggleState();
    const juce::Colour onCol =
        b.isColourSpecified(juce::TextButton::buttonOnColourId)
            ? b.findColour(juce::TextButton::buttonOnColourId)
            : juce::Colour(0xfff0aa3c);
    const juce::Colour offCol =
        b.isColourSpecified(juce::TextButton::buttonColourId)
            ? b.findColour(juce::TextButton::buttonColourId)
            : juce::Colour(0xff23252a);

    // Outer recessed bezel socket.
    g.setColour(juce::Colour(0xff0b0c0e));
    g.fillRoundedRectangle(outer, 4.0f);
    g.setColour(juce::Colour(0x38ffffff));
    g.drawRoundedRectangle(outer, 4.0f, 0.8f);

    const auto cap = outer.reduced(1.6f);
    if (on) {
      g.setColour(onCol.withAlpha(0.32f));
      g.fillRoundedRectangle(outer.expanded(1.2f), 5.0f);
      juce::ColourGradient lit(onCol.brighter(down ? 0.05f : 0.42f),
                               cap.getCentreX(), cap.getY(),
                               onCol.darker(0.14f), cap.getCentreX(),
                               cap.getBottom(), false);
      g.setGradientFill(lit);
      g.fillRoundedRectangle(cap, 2.8f);
      g.setColour(onCol.brighter(0.65f).withAlpha(0.85f));
      g.drawRoundedRectangle(cap, 2.8f, 0.9f);
    } else {
      juce::Colour base = highlighted ? offCol.brighter(0.14f) : offCol;
      if (down)
        base = base.darker(0.12f);
      juce::ColourGradient keycap(base.brighter(0.16f), cap.getX(), cap.getY(),
                                  base.darker(0.24f), cap.getX(),
                                  cap.getBottom(), false);
      g.setGradientFill(keycap);
      g.fillRoundedRectangle(cap, 2.8f);
      g.setColour(juce::Colour(0x30ffffff));
      g.drawLine(cap.getX() + 2.5f, cap.getY() + 0.9f, cap.getRight() - 2.5f,
                 cap.getY() + 0.9f, 0.9f);
      g.setColour(juce::Colour(0x88000000));
      g.drawRoundedRectangle(cap, 2.8f, 0.8f);
    }
  }

  void drawToggleButton(juce::Graphics &g, juce::ToggleButton &b,
                        bool highlighted, bool down) override {
    const auto outer = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool on = b.getToggleState();
    const juce::Colour onCol(0xffeba43a);

    g.setColour(juce::Colour(0xff0b0c0e));
    g.fillRoundedRectangle(outer, 4.0f);
    g.setColour(juce::Colour(0x30ffffff));
    g.drawRoundedRectangle(outer, 4.0f, 0.8f);

    const auto cap = outer.reduced(1.5f);
    if (on) {
      g.setColour(onCol.withAlpha(0.24f));
      g.fillRoundedRectangle(outer.expanded(0.8f), 4.5f);
      juce::ColourGradient lit(onCol.brighter(down ? 0.05f : 0.35f),
                               cap.getX(), cap.getY(), onCol.darker(0.18f),
                               cap.getX(), cap.getBottom(), false);
      g.setGradientFill(lit);
      g.fillRoundedRectangle(cap, 2.6f);
      g.setColour(onCol.brighter(0.55f));
      g.drawRoundedRectangle(cap, 2.6f, 0.8f);
    } else {
      juce::Colour base = highlighted ? juce::Colour(0xff2c313a)
                                      : juce::Colour(0xff1e2229);
      juce::ColourGradient off(base.brighter(0.14f), cap.getX(), cap.getY(),
                               base.darker(0.22f), cap.getX(), cap.getBottom(),
                               false);
      g.setGradientFill(off);
      g.fillRoundedRectangle(cap, 2.6f);
      g.setColour(juce::Colour(0x28ffffff));
      g.drawLine(cap.getX() + 2.0f, cap.getY() + 0.8f, cap.getRight() - 2.0f,
                 cap.getY() + 0.8f, 0.8f);
    }

    g.setColour(on ? juce::Colour(0xff171005) : juce::Colour(0xffb8c0cc));
    g.setFont(silkscreenFont(
        juce::jlimit(8.5f, 10.8f, outer.getHeight() * 0.48f), true, 0.05f));
    g.drawText(b.getButtonText().toUpperCase(), cap.toNearestInt(),
               juce::Justification::centred, true);
  }

  juce::Font getTextButtonFont(juce::TextButton &, int buttonHeight) override {
    return silkscreenFont(
        juce::jlimit(8.5f, 11.2f, buttonHeight * 0.48f), true, 0.06f);
  }

private:
  juce::Image knobSprite;
  juce::Image faderCapSprite;
};

// Held in DeletedAtShutdown so Direct2D images and LookAndFeel are always
// destroyed during shutdownJuce_GUI() on the message thread — never inside
// Windows DllMain(DLL_PROCESS_DETACH) under the loader lock.
struct SharedHwResources : public juce::DeletedAtShutdown {
  BoutiqueKnobLookAndFeel laf;
  juce::Image fxNavy;
  juce::Image fxGold;
  juce::Image fxOlive;
  juce::Image fxBronze;
  juce::Image masterChassis;
  juce::Image grand73Chassis;

  SharedHwResources() = default;
  ~SharedHwResources() override { instanceSlot() = nullptr; }

  static SharedHwResources *&instanceSlot() {
    static SharedHwResources *ptr = nullptr;
    return ptr;
  }

  static SharedHwResources &get() {
    auto *&ptr = instanceSlot();
    if (ptr == nullptr)
      ptr = new SharedHwResources();
    return *ptr;
  }
};

inline BoutiqueKnobLookAndFeel &sharedHwLaf() {
  return SharedHwResources::get().laf;
}

inline const juce::Image &fxChassisImage(quadra::FxModuleType type) {
  auto &res = SharedHwResources::get();
  switch (type) {
  case quadra::FxModuleType::Eq3Band:
    if (!res.fxGold.isValid())
      res.fxGold = juce::ImageFileFormat::loadFrom(
          quadra::assets::kFxPlateGoldJpg, quadra::assets::kFxPlateGoldJpgSize);
    return res.fxGold;
  case quadra::FxModuleType::PingPongDelay:
  case quadra::FxModuleType::LushReverb:
    if (!res.fxOlive.isValid())
      res.fxOlive = juce::ImageFileFormat::loadFrom(
          quadra::assets::kFxPlateOliveJpg,
          quadra::assets::kFxPlateOliveJpgSize);
    return res.fxOlive;
  case quadra::FxModuleType::BusComp:
  case quadra::FxModuleType::TubeDrive:
    if (!res.fxBronze.isValid())
      res.fxBronze = juce::ImageFileFormat::loadFrom(
          quadra::assets::kFxPlateBronzeJpg,
          quadra::assets::kFxPlateBronzeJpgSize);
    return res.fxBronze;
  case quadra::FxModuleType::JunoChorus:
  case quadra::FxModuleType::Phaser:
  case quadra::FxModuleType::Flanger:
  default:
    if (!res.fxNavy.isValid())
      res.fxNavy = juce::ImageFileFormat::loadFrom(
          quadra::assets::kFxPlateNavyJpg, quadra::assets::kFxPlateNavyJpgSize);
    return res.fxNavy;
  }
}

inline const juce::Image &masterChassisImage() {
  auto &res = SharedHwResources::get();
  if (!res.masterChassis.isValid())
    res.masterChassis = juce::ImageFileFormat::loadFrom(
        quadra::assets::kMasterChassisJpg,
        quadra::assets::kMasterChassisJpgSize);
  return res.masterChassis;
}

inline const juce::Image &grand73ChassisImage() {
  auto &res = SharedHwResources::get();
  if (!res.grand73Chassis.isValid())
    res.grand73Chassis = juce::ImageFileFormat::loadFrom(
        quadra::assets::kGrand73ChassisJpg,
        quadra::assets::kGrand73ChassisJpgSize);
  return res.grand73Chassis;
}

// Clipped backlit analog VU meter: needle NEVER pokes outside the glass.
inline void drawClippedVuMeter(juce::Graphics &g, juce::Rectangle<float> r,
                               float normValue, const juce::String &title,
                               bool isGr) {
  g.saveState();
  juce::Path clip;
  clip.addRoundedRectangle(r, 2.5f);
  g.reduceClipRegion(clip);

  // Warm backlit cream dial face.
  juce::ColourGradient dial(juce::Colour(0xfff5e6c4), r.getCentreX(),
                            r.getY() + r.getHeight() * 0.1f,
                            juce::Colour(0xffc9ae78), r.getCentreX(),
                            r.getBottom(), true);
  g.setGradientFill(dial);
  g.fillRect(r);

  const float cx = r.getCentreX();
  const float cy = r.getBottom() + r.getHeight() * 0.20f;
  const float rad = juce::jmin(r.getWidth() * 0.45f, r.getHeight() * 0.94f);

  juce::Path arcPath;
  arcPath.addCentredArc(cx, cy, rad - 3.0f, rad - 3.0f, 0.0f,
                        -0.78f * juce::MathConstants<float>::pi + juce::MathConstants<float>::halfPi,
                        -0.22f * juce::MathConstants<float>::pi + juce::MathConstants<float>::halfPi,
                        true);
  g.setColour(juce::Colour(0xff2a2114));
  g.strokePath(arcPath, juce::PathStrokeType(1.0f));

  const int ticks = 6;
  for (int i = 0; i <= ticks; ++i) {
    const float f = static_cast<float>(i) / static_cast<float>(ticks);
    const float ang = juce::MathConstants<float>::pi * (-0.78f + 0.56f * f);
    const bool redZone = isGr ? (i <= 1) : (i >= 5);
    g.setColour(redZone ? juce::Colour(0xffb82a20) : juce::Colour(0xff2b2214));
    g.drawLine(cx + std::cos(ang) * (rad - 6.0f),
               cy + std::sin(ang) * (rad - 6.0f),
               cx + std::cos(ang) * rad,
               cy + std::sin(ang) * rad, redZone ? 1.8f : 1.1f);
  }

  g.setColour(juce::Colour(0xff3e311d));
  g.setFont(BoutiqueLookAndFeel::condensedFont(
      juce::jlimit(6.5f, 8.8f, r.getHeight() * 0.18f)));
  g.drawText(title, r.reduced(2.0f, 4.0f).toNearestInt(),
             juce::Justification::centred);

  const float clamped = juce::jlimit(0.0f, 1.0f, normValue);
  const float nAng = juce::MathConstants<float>::pi * (-0.78f + 0.56f * clamped);
  g.setColour(juce::Colour(0xff19130c));
  g.drawLine(cx, cy, cx + std::cos(nAng) * (rad - 1.5f),
             cy + std::sin(nAng) * (rad - 1.5f), 1.6f);

  juce::ColourGradient sheen(juce::Colour(0x30ffffff), r.getX(), r.getY(),
                             juce::Colour(0x00ffffff), r.getX(),
                             r.getY() + r.getHeight() * 0.42f, false);
  g.setGradientFill(sheen);
  g.fillRect(r);

  g.restoreState();
}

inline void configureHwKnob(juce::Slider &s, double minV, double maxV,
                            double interval = 0.001,
                            juce::uint32 accentHex = 0xffe5a83b) {
  s.setLookAndFeel(&sharedHwLaf());
  s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
  s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  s.setRange(minV, maxV, interval);
  s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(accentHex));
}

inline void configureHwVerticalFader(juce::Slider &s, double minV, double maxV,
                                     double interval = 0.01,
                                     bool onChassisSlot = true) {
  s.setLookAndFeel(&sharedHwLaf());
  s.setSliderStyle(juce::Slider::LinearVertical);
  s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  s.setRange(minV, maxV, interval);
  if (onChassisSlot)
    s.setComponentID("chassis_slot_fader");
}

} // namespace quadra::ui::hw
