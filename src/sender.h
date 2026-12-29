#pragma once

#include "config.h"

// Turns the voltage on the sender wire into oil pressure. The sender's
// resistance falls as pressure rises, and so does the voltage.
namespace sender {

// The sender is the lower half of a divider fed from 3.3 V through SENDER_FEED_OHMS.
inline float ohmsFromMillivolts(float mv) {
  if (mv <= 0.0f) return 0.0f;
  if (mv >= SENDER_SUPPLY_MV - 1.0f) return 99999.0f;  // nothing connected
  return SENDER_FEED_OHMS * mv / (SENDER_SUPPLY_MV - mv);
}

// A broken wire reads far too high and a shorted one far too low. A short would
// otherwise look like excellent pressure.
inline bool plausible(float ohms) {
  return ohms >= SENDER_MIN_OHMS && ohms <= SENDER_MAX_OHMS;
}

inline float pressureFromOhms(float ohms) {
  constexpr int LAST = sizeof(SENDER_CURVE) / sizeof(SENDER_CURVE[0]) - 1;
  if (ohms >= SENDER_CURVE[0].ohms) return SENDER_CURVE[0].kgPerCm2;
  for (int i = 0; i < LAST; ++i) {
    const SenderPoint& a = SENDER_CURVE[i];
    const SenderPoint& b = SENDER_CURVE[i + 1];
    if (ohms >= b.ohms) {
      const float t = (a.ohms - ohms) / (a.ohms - b.ohms);
      return a.kgPerCm2 + t * (b.kgPerCm2 - a.kgPerCm2);
    }
  }
  return SENDER_CURVE[LAST].kgPerCm2;
}

}  // namespace sender
