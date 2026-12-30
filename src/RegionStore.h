#pragma once

#include <Arduino.h>

// One selectable tuner region. FM fields are wired up to the actual SI4735
// calls (see RadioTuner::applyRegion()); AM fields are stored for when AM
// support gets added later -- this firmware is FM-only today, so they're
// unused for now.
struct RegionEntry {
  const char *label;
  uint8_t fmDeEmphasis;  // SI4735 setFMDeEmphasis(): 1 = 50us, 2 = 75us
  uint16_t fmBandStart;  // 10kHz units, e.g. 8750 = 87.50 MHz
  uint16_t fmBandEnd;    // 10kHz units
  // Tuning grid spacing, 10kHz units -- channels fall at fmBandStart + k*fmStep.
  // Americas' real channel spacing is 200kHz (20), landing exclusively on
  // odd tenths of a MHz (88.1, 88.3, ...) by regulation -- an "even" 0.1MHz
  // offset between those isn't a real, legally assigned station. Most of
  // the rest of the world (and this firmware's Europe/RoW and Japan
  // entries) allots channels every 100kHz (10) instead, so any tenth is
  // potentially valid there. See RadioTuner::tune()'s grid-snapping comment
  // for why this actually matters to more than just stepUp()/stepDown().
  uint16_t fmStep;
  uint8_t amDeEmphasis;  // reserved for future AM support
  uint16_t amStep;       // kHz units, reserved for future AM support
};

// User-selectable tuner region, persisted to NVS -- same shape as
// TimezoneStore (index into a small curated list). Defaults to Americas
// (index 0) on first boot.
class RegionStore {
 public:
  void begin();

  uint8_t index() const { return index_; }
  void setIndex(uint8_t index);  // persisted; an out-of-range index selects 0
  const RegionEntry &current() const;

  static uint8_t count();
  static const RegionEntry &entry(uint8_t index);

 private:
  void save();
  void load();

  uint8_t index_ = 0;
};
