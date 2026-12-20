#pragma once

#include <string.h>

#include "../config.h"
#include "../draw.h"
#include "../theme.h"

// Alt 1: the first design of this project. A wide, even 270 degree sweep, an
// orange needle and the reading as a number.
namespace gauge {
namespace alt1 {

constexpr Point PIVOT = {(SIZE - 1) / 2.0f, (SIZE - 1) / 2.0f};
constexpr float START_DEG = -135.0f;  // from straight up: lower left
constexpr float SWEEP_DEG = 270.0f;

constexpr uint32_t GREY = 0x8A8A8Au;
constexpr uint32_t RED = 0xE02020u;
constexpr uint32_t NEEDLE = 0xFF5A1Fu;
constexpr uint32_t HUB = 0x2A2A2Au;

inline float angleFromPressure(const Unit& unit, float kgPerCm2) {
  return START_DEG + SWEEP_DEG * clampf(kgPerCm2 / fullScale(unit), 0.0f, 1.0f);
}

inline void radialLine(lgfx::LovyanGFX& g, float deg, float r0, float r1, float w0,
                       float w1, uint32_t colour) {
  const Point a = polar(PIVOT, deg, r0), b = polar(PIVOT, deg, r1);
  g.drawWedgeLine(lroundf(a.x), lroundf(a.y), lroundf(b.x), lroundf(b.y), w0, w1, colour);
}

// FreeSans has no raised 2, so a small one is added after the text.
inline void drawUnitLabel(lgfx::LovyanGFX& g, const char* label, int cx, int cy) {
  char text[12];
  strlcpy(text, label, sizeof(text));
  const size_t last = strlen(text) - 1;
  const bool squared = text[last] == '2';
  if (squared) text[last] = 0;
  const int width = g.textWidth(text);
  const int left = cx - (width + (squared ? 7 : 0)) / 2;
  g.drawString(text, left + width / 2, cy);
  if (squared) {
    g.setFont(&fonts::Font0);
    g.drawString("2", left + width + 5, cy - 6);
  }
}

inline void drawFace(lgfx::LovyanGFX& g, const Unit& unit) {
  const int cx = lroundf(PIVOT.x), cy = lroundf(PIVOT.y);
  g.fillScreen(BLACK);
  // fillArc counts its angles from 3 o'clock, hence the 90 degrees.
  g.fillArc(cx, cy, 112, 117, START_DEG - 90.0f + 360.0f,
            angleFromPressure(unit, PRESSURE_WARN) - 90.0f + 360.0f, RED);

  const int steps = 3 * unit.minorDivisions;  // three gaps between four numbers
  g.setTextDatum(textdatum_t::middle_center);
  g.setFont(&fonts::FreeSansBold12pt7b);
  g.setTextColor(WHITE);
  for (int i = 0; i <= steps; ++i) {
    const float deg = START_DEG + SWEEP_DEG * i / steps;
    if (i % unit.minorDivisions == 0) {
      radialLine(g, deg, 94, 108, 2.0f, 2.0f, WHITE);
      const Point p = polar(PIVOT, deg, 73);
      g.drawNumber(lroundf(unit.marks[i / unit.minorDivisions]), lroundf(p.x), lroundf(p.y));
    } else {
      radialLine(g, deg, 101, 108, 1.0f, 1.0f, GREY);
    }
  }

  g.setFont(&fonts::FreeSansBold9pt7b);
  g.setTextColor(GREY);
  g.drawString("OIL", cx, 84);
  drawUnitLabel(g, unit.label, cx, 221);
}

inline void drawReading(lgfx::LovyanGFX& g, const Unit& unit, float kgPerCm2, Warning warning) {
  const int cx = lroundf(PIVOT.x), cy = lroundf(PIVOT.y);
  g.setTextDatum(textdatum_t::middle_center);
  g.setFont(&fonts::FreeSansBold18pt7b);
  g.setTextColor(warning == Warning::STEADY ? RED : WHITE);
  g.drawFloat(kgPerCm2 * unit.perKgCm2, unit.decimals, cx, 196);

  radialLine(g, angleFromPressure(unit, kgPerCm2), -18, 98, 4.0f, 1.2f,
             warning == Warning::RED_SCREEN ? WHITE : NEEDLE);
  g.fillSmoothCircle(cx, cy, 13, HUB);
}

constexpr Theme THEME = {"alt1", "Alt 1", drawFace, drawReading};

}  // namespace alt1
}  // namespace gauge
