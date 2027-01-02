#pragma once

#include <JuceHeader.h>
#include <array>

#include "QuadraGrand73Processor.h"

namespace quadra::ui {

// Boutique hardware faceplate for Quadraq's Grand 73 piano bodies:
// Chateau Grand, Yamaha Church Grand, Family Upright, and Family Upright (Felt)
// - Dynamic panoramic banners with sample/engine attribution and bank-loading overlay
// - Chunky 4x-supersampled radial-brushed knobs with continuous glowing amber
//   LED arc collars + recessed dark digital readout pills
// - Recessed backlit hardware keycaps + 3D metallic bat-handle toggle switches
//   (vertical HALF-PEDAL On/Off, horizontal CLOSE / ROOM)
// - Three recessed glass displays with diagonal sheen:
//     * Tone EQ: +12..-12 dB & 31..16k axes, cyan RTA fill, glowing amber nodes
//     * Room Spaces: recessed title bar + dense glowing amber impulse waveform
//     * Velocity Curve: smooth glowing spline + 5 draggable control points
// - 3D-shaded 73-key weighted ivory/ebony piano keyboard with crimson felt rail
class QuadraGrand73Component : public juce::Component,
                               private juce::Timer {
public:
  explicit QuadraGrand73Component(quadra::Grand73Processor &engine);
  ~QuadraGrand73Component() override;

  void paint(juce::Graphics &g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent &e) override;
  void mouseDrag(const juce::MouseEvent &e) override;
  void mouseUp(const juce::MouseEvent &e) override;
  void mouseDoubleClick(const juce::MouseEvent &e) override;

private:
  class Grand73LookAndFeel;
  class BatToggleSwitch;

  void timerCallback() override;
  void refreshFromEngine();
  int keyAtPoint(juce::Point<int> p) const;
  void paintKeyboard(juce::Graphics &g, juce::Rectangle<int> area) const;
  int velPointAtPoint(juce::Point<float> p) const;
  void applyVelocityDrag(juce::Point<float> localPt);
  int eqBandAtPoint(juce::Point<float> p) const;
  void applyEqDrag(int band, juce::Point<float> localPt);

  quadra::Grand73Processor &engine;
  std::unique_ptr<Grand73LookAndFeel> laf;
  juce::Image studioBanner;
  juce::Image churchBanner;
  juce::Image uprightBanner;

  // Header controls
  juce::ComboBox pianoBodyBox;
  juce::ComboBox presetBox;
  juce::TextButton saveButton;
  juce::TextButton initButton;
  juce::Slider masterKnob;

  // Bay 1: Tone EQ
  juce::TextButton eqEnableBtn;
  juce::TextButton eqAnalogBtn;
  std::array<juce::Slider, 5> eqKnobs;

  // Bay 2: Room Spaces
  std::array<juce::TextButton, 4> roomBtns;
  std::array<juce::Slider, 5> roomKnobs;
  std::unique_ptr<BatToggleSwitch> micBatSwitch; // horizontal CLOSE / ROOM

  // Bay 3: MIDI & Expression
  std::array<juce::TextButton, 3> velModeBtns;
  std::array<juce::Slider, 3> velKnobs; // curve, min, max
  std::unique_ptr<BatToggleSwitch> halfPedalBatSwitch; // vertical On / Off
  std::array<juce::TextButton, 4> ccEnableBtns; // CC64, CC11, CC67, CC1 ON/OFF toggles

  float vuLSmooth = 0.0f;
  float vuRSmooth = 0.0f;
  float animPhase = 0.0f;
  int mouseHeldNote = -1;
  int draggingVelPoint = -1;
  int draggingEqBand = -1;

  // Layout bounds
  juce::Rectangle<int> headerBounds, bannerBounds, baysBounds, keyboardBounds;
  juce::Rectangle<int> bay1Bounds, bay2Bounds, bay3Bounds;
  juce::Rectangle<int> plaqueBounds, vuLBounds, vuRBounds, masterLblBounds;
  juce::Rectangle<int> eqOledBounds, roomOledBounds, velOledBounds;
  juce::Rectangle<int> eqHeaderBounds, roomHeaderBounds, midiHeaderBounds;
  juce::Rectangle<int> velSubHdrBounds, ccSubHdrBounds;
  juce::Rectangle<int> micCloseLblBounds, micRoomLblBounds;
  juce::Rectangle<int> halfPedTitleBounds, halfPedOnBounds, halfPedOffBounds;
  std::array<juce::Rectangle<int>, 5> eqLblBounds, eqPillBounds;
  std::array<juce::Rectangle<int>, 5> roomLblBounds;
  std::array<juce::Rectangle<int>, 3> velLblBounds;
  std::array<juce::Rectangle<int>, 4> ccTopLblBounds, ccBotLblBounds, ccMeterBounds;

  juce::TooltipWindow tooltipWindow{this, 450};

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuadraGrand73Component)
};

} // namespace quadra::ui
