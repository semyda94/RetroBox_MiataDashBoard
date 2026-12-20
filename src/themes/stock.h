#pragma once

#include "../config.h"
#include "../draw.h"
#include "../theme.h"

// Stock: a copy of the original 1990 oil pressure gauge, measured from a photo.
namespace gauge {
namespace stock {

// Degrees from straight up, clockwise. The spacing is uneven on purpose: the
// original is too.
struct ScaleMark {
  float value;  // kg/cm2
  float degrees;
  bool wide;  // the thick marks at both ends
};
constexpr ScaleMark SCALE[] = {
    {0.0f, -40.0f, true},
    {2.0f, -6.0f, false},
    {4.0f, 21.0f, false},
    {6.0f, 40.0f, true},
};
constexpr int SCALE_MARKS = sizeof(SCALE) / sizeof(SCALE[0]);

constexpr Point PIVOT = {119.5f, 162.0f};  // below centre, like the original
constexpr float MARK_RADIUS = 126.0f;      // pivot to the middle of a mark
constexpr float MARK_LENGTH = 19.5f;
constexpr int HUB_RADIUS = 40;

constexpr uint32_t MARKS = 0xCFE3E6u;
constexpr uint32_t NEEDLE = 0xF0ECEEu;
constexpr uint32_t HUB = 0x343737u;
constexpr uint32_t HUB_EDGE = 0x565A5Au;

// Interpolated between the marks of the scale.
inline float angleFromPressure(float kgPerCm2) {
  if (kgPerCm2 <= SCALE[0].value) return SCALE[0].degrees;
  for (int i = 1; i < SCALE_MARKS; ++i) {
    const ScaleMark& a = SCALE[i - 1];
    const ScaleMark& b = SCALE[i];
    if (kgPerCm2 <= b.value) {
      return a.degrees + (b.degrees - a.degrees) * (kgPerCm2 - a.value) / (b.value - a.value);
    }
  }
  return SCALE[SCALE_MARKS - 1].degrees;
}

// A square-ended mark pointing at the pivot.
inline void drawMark(lgfx::LovyanGFX& g, float degrees, float width) {
  const Point c = polar(PIVOT, degrees, MARK_RADIUS);
  const float a = degrees * (float)M_PI / 180.0f;
  const float s = sinf(a), k = cosf(a);
  const int reach = ceilf(MARK_LENGTH / 2 + width / 2 + 1);
  for (int y = floorf(c.y) - reach; y <= c.y + reach; ++y) {
    for (int x = floorf(c.x) - reach; x <= c.x + reach; ++x) {
      const float along = fabsf((x - c.x) * s - (y - c.y) * k) - MARK_LENGTH / 2;
      const float across = fabsf((x - c.x) * k + (y - c.y) * s) - width / 2;
      blend(g, x, y, 0.5f - fmaxf(along, across), MARKS);
    }
  }
}

// Square-shouldered lettering like the original. Each glyph is one line drawn
// in a box 1 wide and 1 high; y runs downward and 1 is the baseline.
inline void drawGlyph(lgfx::LovyanGFX& g, char ch, float left, float top, float w,
                      float h, float halfWidth) {
  static constexpr Point ZERO[] = {{.25, 0}, {.75, 0}, {1, .2}, {1, .8}, {.75, 1}, {.25, 1}, {0, .8}, {0, .2}, {.25, 0}};
  static constexpr Point TWO[] = {{0, .24}, {.2, 0}, {.8, 0}, {1, .17}, {1, .36}, {.8, .5}, {.2, .57}, {0, .74}, {0, 1}, {1, 1}};
  static constexpr Point FOUR[] = {{.72, 1}, {.72, 0}, {0, .74}, {1, .74}};
  static constexpr Point SIX[] = {{.95, .16}, {.78, 0}, {.22, 0}, {0, .2}, {0, .8}, {.22, 1}, {.78, 1}, {1, .82}, {1, .6}, {.78, .43}, {0, .43}};
  static constexpr Point K[] = {{0, 0}, {0, 1}, {0, .68}, {.38, .56}, {.95, .3}, {.38, .56}, {1, 1}};
  static constexpr Point G[] = {{1, 1}, {.22, 1}, {0, .85}, {0, .45}, {.22, .3}, {1, .3}, {1, 1.2}, {.8, 1.36}, {.1, 1.36}};
  static constexpr Point SLASH[] = {{0, 1.05}, {1, 0}};
  static constexpr Point C[] = {{1, .45}, {.8, .3}, {.2, .3}, {0, .45}, {0, .85}, {.2, 1}, {.8, 1}, {1, .85}};
  static constexpr Point M[] = {{0, 1}, {0, .3}, {.42, .3}, {.5, .4}, {.5, 1}, {.5, .4}, {.58, .3}, {.9, .3}, {1, .42}, {1, 1}};

  const Point* p = nullptr;
  int n = 0;
#define GAUGE_GLYPH(c, table) \
  case c: p = table; n = sizeof(table) / sizeof(table[0]); break;
  switch (ch) {
    GAUGE_GLYPH('0', ZERO)
    GAUGE_GLYPH('2', TWO)
    GAUGE_GLYPH('4', FOUR)
    GAUGE_GLYPH('6', SIX)
    GAUGE_GLYPH('k', K)
    GAUGE_GLYPH('g', G)
    GAUGE_GLYPH('/', SLASH)
    GAUGE_GLYPH('c', C)
    GAUGE_GLYPH('m', M)
  }
#undef GAUGE_GLYPH
  if (!p) return;

  // Keep the ink, not just its centre line, inside the box.
  Point scaled[16];
  for (int i = 0; i < n; ++i) {
    scaled[i] = {left + halfWidth + p[i].x * (w - 2 * halfWidth),
                 top + halfWidth + p[i].y * (h - 2 * halfWidth)};
  }
  strokePath(g, scaled, n, halfWidth, MARKS);
}

// ---- Oil can symbol, traced from the stock gauge.
constexpr Point CAN_HANDLE[] = {{101.3f, 86.7f}, {111.5f, 91.8f}, {107.3f, 101.4f}, {96.7f, 95.9f}};
constexpr Point CAN_BODY[] = {{157.0f, 88.8f}, {147.2f, 91.8f}, {132.2f, 100.3f}, {125.5f, 96.0f}, {110.8f, 97.6f}, {111.0f, 111.4f}, {136.5f, 110.2f}, {149.8f, 93.5f}, {157.0f, 88.8f}};
constexpr Point CAN_CAP[] = {{116.4f, 88.8f}, {125.2f, 88.4f}, {121.0f, 88.6f}, {121.3f, 95.7f}};
constexpr Point CAN_DROP[] = {{157.6f, 101.9f}, {157.7f, 104.7f}};
constexpr int CAN_LEFT = 94, CAN_TOP = 81, CAN_RIGHT = 163, CAN_BOTTOM = 114;

inline void drawOilCan(lgfx::LovyanGFX& g) {
  strokePath(g, CAN_HANDLE, 4, 1.0f, MARKS);
  const Point closing[] = {CAN_HANDLE[3], CAN_HANDLE[0]};
  strokePath(g, closing, 2, 1.0f, MARKS);
  strokePath(g, CAN_BODY, 9, 1.1f, MARKS);
  strokePath(g, CAN_CAP, 4, 0.9f, MARKS);
  strokePath(g, CAN_DROP, 2, 1.3f, MARKS);
}

// Recolours the symbol in place, keeping its smooth edges.
inline void tintOilCanRed(lgfx::LovyanGFX& g) {
  for (int y = CAN_TOP; y <= CAN_BOTTOM; ++y) {
    for (int x = CAN_LEFT; x <= CAN_RIGHT; ++x) {
      const uint32_t level = g.readPixelRGB(x, y).G8();
      if (level) g.drawPixel(x, y, (level << 16) | ((level / 7) << 8) | (level / 8));
    }
  }
}

// The parts that never move.
inline void drawFace(lgfx::LovyanGFX& g) {
  g.fillScreen(BLACK);
  for (const ScaleMark& mark : SCALE) drawMark(g, mark.degrees, mark.wide ? 11.0f : 6.0f);

  constexpr float W = 15.0f, H = 18.5f, STROKE = 1.85f;
  drawGlyph(g, '0', 38.5f - W / 2, 99.0f - H / 2, W, H, STROKE);
  drawGlyph(g, '2', 103.5f - W / 2, 62.0f - H / 2, W, H, STROKE);
  drawGlyph(g, '4', 160.5f - W / 2, 67.5f - H / 2, W + 1.5f, H, STROKE);
  drawGlyph(g, '6', 200.5f - W / 2, 99.0f - H / 2, W, H, STROKE);

  drawOilCan(g);

  constexpr float TOP = 209.0f, UNIT_H = 14.5f, UNIT_STROKE = 1.6f;
  drawGlyph(g, 'k', 76.0f, TOP, 13.0f, UNIT_H, UNIT_STROKE);
  drawGlyph(g, 'g', 91.0f, TOP, 13.5f, UNIT_H, UNIT_STROKE);
  drawGlyph(g, '/', 106.5f, TOP, 9.5f, UNIT_H, UNIT_STROKE);
  drawGlyph(g, 'c', 118.5f, TOP, 13.5f, UNIT_H, UNIT_STROKE);
  drawGlyph(g, 'm', 134.5f, TOP, 22.0f, UNIT_H, UNIT_STROKE);
  drawGlyph(g, '2', 159.0f, TOP - 5.0f, 7.5f, 10.5f, 0.95f);
}

// The parts that change with the reading.
inline void drawReading(lgfx::LovyanGFX& g, float kgPerCm2) {
  if (kgPerCm2 < PRESSURE_WARN) tintOilCanRed(g);

  const Point tip = polar(PIVOT, angleFromPressure(kgPerCm2), MARK_RADIUS + 6.0f);
  g.drawWideLine(lroundf(PIVOT.x), lroundf(PIVOT.y), lroundf(tip.x), lroundf(tip.y), 3.3f, NEEDLE);

  g.fillSmoothCircle(lroundf(PIVOT.x), lroundf(PIVOT.y), HUB_RADIUS, HUB_EDGE);
  g.fillSmoothCircle(lroundf(PIVOT.x), lroundf(PIVOT.y), HUB_RADIUS - 1, HUB);
}

constexpr Theme THEME = {"stock", "Stock", SCALE[SCALE_MARKS - 1].value, drawFace, drawReading};

}  // namespace stock
}  // namespace gauge
