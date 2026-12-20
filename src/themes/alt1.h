#pragma once

#include "../config.h"
#include "../draw.h"
#include "../theme.h"

// Alt 1: the first design of this project. A wide 270 degree sweep in psi, an
// orange needle and the reading as a number.
namespace gauge {
namespace alt1 {

constexpr float PSI_PER_KG_CM2 = 14.2233f;
constexpr float MAX_PSI = 120.0f;
constexpr float MAJOR_PSI = 30.0f;  // a number at every one of these
constexpr int MINOR = 3;            // small divisions between two numbers

constexpr Point PIVOT = {(SIZE - 1) / 2.0f, (SIZE - 1) / 2.0f};
constexpr float START_DEG = -135.0f;  // from straight up: lower left
constexpr float SWEEP_DEG = 270.0f;

constexpr uint32_t GREY = 0x8A8A8Au;
constexpr uint32_t RED = 0xE02020u;
constexpr uint32_t NEEDLE = 0xFF5A1Fu;
constexpr uint32_t HUB = 0x2A2A2Au;

inline float angleFromPsi(float psi) {
  return START_DEG + SWEEP_DEG * clampf(psi / MAX_PSI, 0.0f, 1.0f);
}

inline void radialLine(lgfx::LovyanGFX& g, float deg, float r0, float r1, float w0,
                       float w1, uint32_t colour) {
  const Point a = polar(PIVOT, deg, r0), b = polar(PIVOT, deg, r1);
  g.drawWedgeLine(lroundf(a.x), lroundf(a.y), lroundf(b.x), lroundf(b.y), w0, w1, colour);
}

inline void drawFace(lgfx::LovyanGFX& g) {
  const int cx = lroundf(PIVOT.x), cy = lroundf(PIVOT.y);
  g.fillScreen(BLACK);
  // fillArc counts its angles from 3 o'clock, hence the 90 degrees.
  g.fillArc(cx, cy, 112, 117, START_DEG - 90.0f + 360.0f,
            angleFromPsi(PRESSURE_WARN * PSI_PER_KG_CM2) - 90.0f + 360.0f, RED);

  const int majors = lroundf(MAX_PSI / MAJOR_PSI);
  g.setTextDatum(textdatum_t::middle_center);
  g.setFont(&fonts::FreeSansBold12pt7b);
  g.setTextColor(WHITE);
  for (int i = 0; i <= majors * MINOR; ++i) {
    const float psi = MAJOR_PSI * i / MINOR;
    const float deg = angleFromPsi(psi);
    if (i % MINOR == 0) {
      radialLine(g, deg, 94, 108, 2.0f, 2.0f, WHITE);
      const Point p = polar(PIVOT, deg, 73);
      g.drawNumber(lroundf(psi), lroundf(p.x), lroundf(p.y));
    } else {
      radialLine(g, deg, 101, 108, 1.0f, 1.0f, GREY);
    }
  }

  g.setFont(&fonts::FreeSansBold9pt7b);
  g.setTextColor(GREY);
  g.drawString("OIL", cx, 84);
  g.drawString("psi", cx, 221);
}

inline void drawReading(lgfx::LovyanGFX& g, float kgPerCm2) {
  const int cx = lroundf(PIVOT.x), cy = lroundf(PIVOT.y);
  const float psi = kgPerCm2 * PSI_PER_KG_CM2;
  g.setTextDatum(textdatum_t::middle_center);
  g.setFont(&fonts::FreeSansBold18pt7b);
  g.setTextColor(kgPerCm2 < PRESSURE_WARN ? RED : WHITE);
  g.drawNumber(lroundf(psi), cx, 196);

  radialLine(g, angleFromPsi(psi), -18, 98, 4.0f, 1.2f, NEEDLE);
  g.fillSmoothCircle(cx, cy, 13, HUB);
}

constexpr Theme THEME = {"alt1", "Alt 1", MAX_PSI / PSI_PER_KG_CM2, drawFace, drawReading};

}  // namespace alt1
}  // namespace gauge
