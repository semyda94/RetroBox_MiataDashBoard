#pragma once

#include <LovyanGFX.hpp>
#include <math.h>

#include "config.h"

// Drawing and scaling only, with no pins or board code.
namespace gauge {

constexpr int SIZE = 240;
constexpr float CENTRE = (SIZE - 1) / 2.0f;
constexpr float START_DEG = 135.0f;  // clockwise from 3 o'clock: lower left
constexpr float SWEEP_DEG = 270.0f;

constexpr uint32_t BLACK  = 0x000000u;
constexpr uint32_t WHITE  = 0xF2F2F2u;
constexpr uint32_t GREY   = 0x8A8A8Au;
constexpr uint32_t RED    = 0xE02020u;
constexpr uint32_t NEEDLE = 0xFF5A1Fu;
constexpr uint32_t HUB    = 0x2A2A2Au;

inline float clampf(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

inline float valueFromMillivolts(float mv) {
  const float t = (mv - INPUT_MV_AT_ZERO) / (INPUT_MV_AT_MAX - INPUT_MV_AT_ZERO);
  return clampf(t, 0.0f, 1.0f) * GAUGE_MAX;
}

inline float angleFromValue(float value) {
  return START_DEG + SWEEP_DEG * clampf(value / GAUGE_MAX, 0.0f, 1.0f);
}

inline void polar(float deg, float r, float& x, float& y) {
  const float a = deg * (float)M_PI / 180.0f;
  x = CENTRE + r * cosf(a);
  y = CENTRE + r * sinf(a);
}

inline void radialLine(lgfx::LovyanGFX& g, float deg, float r0, float r1,
                       float w0, float w1, uint32_t colour) {
  float x0, y0, x1, y1;
  polar(deg, r0, x0, y0);
  polar(deg, r1, x1, y1);
  g.drawWedgeLine(lroundf(x0), lroundf(y0), lroundf(x1), lroundf(y1), w0, w1, colour);
}

// The parts that never move.
inline void drawFace(lgfx::LovyanGFX& g) {
  g.fillScreen(BLACK);
  g.fillArc(lroundf(CENTRE), lroundf(CENTRE), 112, 117, START_DEG,
            angleFromValue(GAUGE_WARN), RED);

  const int majors = lroundf(GAUGE_MAX / GAUGE_MAJOR);
  g.setTextDatum(textdatum_t::middle_center);
  g.setFont(&fonts::FreeSansBold12pt7b);
  g.setTextColor(WHITE);
  for (int i = 0; i <= majors * GAUGE_MINOR; ++i) {
    const float value = GAUGE_MAJOR * i / GAUGE_MINOR;
    const float deg = angleFromValue(value);
    if (i % GAUGE_MINOR == 0) {
      radialLine(g, deg, 94, 108, 2.0f, 2.0f, WHITE);
      float x, y;
      polar(deg, 73, x, y);
      g.drawNumber(lroundf(value), lroundf(x), lroundf(y));
    } else {
      radialLine(g, deg, 101, 108, 1.0f, 1.0f, GREY);
    }
  }

  g.setFont(&fonts::FreeSansBold9pt7b);
  g.setTextColor(GREY);
  g.drawString(GAUGE_LABEL, lroundf(CENTRE), 84);
  g.drawString(GAUGE_UNIT, lroundf(CENTRE), 221);
}

// The parts that change with the reading.
inline void drawReading(lgfx::LovyanGFX& g, float value) {
  g.setTextDatum(textdatum_t::middle_center);
  g.setFont(&fonts::FreeSansBold18pt7b);
  g.setTextColor(value < GAUGE_WARN ? RED : WHITE);
  g.drawNumber(lroundf(value), lroundf(CENTRE), 196);

  const float deg = angleFromValue(value);
  radialLine(g, deg, -18, 98, 4.0f, 1.2f, NEEDLE);
  g.fillSmoothCircle(lroundf(CENTRE), lroundf(CENTRE), 13, HUB);
}

}  // namespace gauge
