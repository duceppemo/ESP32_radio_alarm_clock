#pragma once

#include <Arduino.h>

// Debounced digital input with press/release edges. Defaults to active-low
// (buttons wired to GND with an internal pull-up) -- true for the snooze/
// volume panel buttons and the Reverse TFT Feather's own D0 button. That
// board's D1/D2 buttons read HIGH when pressed (and need the ESP32's own
// INPUT_PULLDOWN at rest -- see MenuSystem::begin()), so those two need
// activeHigh=true.
class DebouncedButton {
 public:
  explicit DebouncedButton(uint8_t pin, bool activeHigh = false)
      : pin_(pin), activeHigh_(activeHigh) {}

  // Call every loop iteration. A new level only counts once it has been
  // read continuously for kDebounceMs -- so contact bounce *and* a single
  // noisy sample (a glitch on a long panel-button wire, or on D1/D2 before
  // their pull-down wins) are both ignored. It used to commit on the first
  // differing sample and only lock out further changes for 30ms, which
  // turned one stray sample into a complete press-and-release.
  void update() {
    uint32_t now = millis();
    bool reading = activeHigh_ ? digitalRead(pin_) == HIGH : digitalRead(pin_) == LOW;
    justPressed_ = false;
    justReleased_ = false;
    if (reading != candidate_) {
      candidate_ = reading;
      candidateSinceMs_ = now;
    }
    if (candidate_ != stableState_ && now - candidateSinceMs_ >= kDebounceMs) {
      stableState_ = candidate_;
      justPressed_ = stableState_;
      justReleased_ = !stableState_;
      if (justPressed_) {
        repeatFromMs_ = now;
        repeatWaitMs_ = kRepeatDelayMs;
      }
    }
  }

  bool justPressed() const { return justPressed_; }
  bool justReleased() const { return justReleased_; }
  bool isDown() const { return stableState_; }

  // True on the initial press, and again periodically while held past an
  // initial delay -- for auto-repeating value-adjustment buttons (the
  // volume buttons in main.cpp, and the menu's Set Time / alarm-field
  // editing), so holding up/down keeps changing the value instead of
  // needing repeated taps. Has a side effect (advances the internal repeat
  // schedule when it fires), so call it exactly once per update() cycle and
  // reuse the result -- not once per place that needs it.
  //
  // Timed as elapsed-since-start (millis() - start >= wait), not against a
  // precomputed deadline: a deadline computed just before the ~49.7-day
  // millis() rollover wraps to a small number, which a plain >= comparison
  // then reads as "already due" on every single loop pass.
  bool triggered() {
    if (justPressed_) return true;
    if (stableState_ && millis() - repeatFromMs_ >= repeatWaitMs_) {
      repeatFromMs_ = millis();
      repeatWaitMs_ = kRepeatIntervalMs;
      return true;
    }
    return false;
  }

 private:
  static constexpr uint16_t kDebounceMs = 30;
  static constexpr uint16_t kRepeatDelayMs = 450;    // hold time before repeat kicks in
  static constexpr uint16_t kRepeatIntervalMs = 150; // cadence once it has
  uint8_t pin_;
  bool activeHigh_;
  bool stableState_ = false;
  bool candidate_ = false;        // latest raw reading, not yet trusted
  bool justPressed_ = false;
  bool justReleased_ = false;
  uint32_t candidateSinceMs_ = 0; // when candidate_ last changed
  uint32_t repeatFromMs_ = 0;
  uint32_t repeatWaitMs_ = kRepeatDelayMs;
};
