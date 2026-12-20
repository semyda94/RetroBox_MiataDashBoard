#pragma once

#include <stdint.h>

#include "config.h"

// Tells a tap from a long hold. A tap counts when the button is released, so
// that starting a hold does not also trigger it. A press between the two
// limits does nothing.
class Button {
 public:
  enum Event { NONE, TAP, HOLD };

  Event update(bool down, uint32_t now) {
    if (down && !wasDown_) {
      wasDown_ = true;
      holdSent_ = false;
      pressedAt_ = now;
    } else if (down && !holdSent_ && now - pressedAt_ >= BUTTON_HOLD_MS) {
      holdSent_ = true;
      return HOLD;
    } else if (!down && wasDown_) {
      wasDown_ = false;
      if (!holdSent_ && now - pressedAt_ <= BUTTON_TAP_MS) return TAP;
    }
    return NONE;
  }

 private:
  bool wasDown_ = false;
  bool holdSent_ = false;
  uint32_t pressedAt_ = 0;
};
