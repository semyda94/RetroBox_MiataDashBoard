#pragma once

#include <stdint.h>

#include "config.h"
#include "theme.h"

// Decides when low oil pressure deserves a warning. Short dips are ignored,
// and the gap between the on and off levels stops it flickering at the limit.
class LowPressureAlarm {
 public:
  gauge::Warning update(float kgPerCm2, uint32_t now) {
    if (now >= WARN_START_GRACE_MS) started_ = true;  // stays set when the clock wraps

    if (!low_ && kgPerCm2 < PRESSURE_WARN) {
      low_ = true;
      lowSince_ = now;
    } else if (low_ && kgPerCm2 >= PRESSURE_WARN + PRESSURE_WARN_CLEAR) {
      low_ = false;
    }

    if (!low_) {
      flashing_ = false;
      return gauge::Warning::NONE;
    }
    if (!flashing_ && started_ && now - lowSince_ >= WARN_DELAY_MS) {
      flashing_ = true;
      flashSince_ = now;
    }
    if (!flashing_) return gauge::Warning::STEADY;
    const bool red = (now - flashSince_) % (2 * WARN_FLASH_MS) < WARN_FLASH_MS;
    return red ? gauge::Warning::RED_SCREEN : gauge::Warning::STEADY;
  }

  bool flashing() const { return flashing_; }
  bool low() const { return low_; }

 private:
  bool started_ = false;
  bool low_ = false;
  bool flashing_ = false;
  uint32_t lowSince_ = 0;
  uint32_t flashSince_ = 0;
};
