#pragma once

#include "../config.h"
#include "../draw.h"
#include "../theme.h"

// Stock: a copy of the original 1990 oil pressure gauge, measured from a photo.
namespace gauge {
namespace stock {

// Where the four marks sit, in degrees from straight up, clockwise. The spacing
// is uneven on purpose: the original is too. Other units keep these positions
// and only change the numbers, and the needle follows the numbers.
constexpr float MARK_DEGREES[4] = {-40.0f, -6.0f, 21.0f, 40.0f};

constexpr Point PIVOT = {119.5f, 162.0f};  // below centre, like the original
constexpr float MARK_RADIUS = 126.0f;      // pivot to the middle of a mark
constexpr float MARK_LENGTH = 19.5f;
constexpr int HUB_RADIUS = 40;

constexpr uint32_t MARKS = 0xCFE3E6u;
constexpr uint32_t NEEDLE = 0xF0ECEEu;
constexpr uint32_t HUB = 0x343737u;
constexpr uint32_t HUB_EDGE = 0x565A5Au;

// Interpolated between the marks of the scale.
inline float angleFromPressure(const Unit& unit, float kgPerCm2) {
  const float value = kgPerCm2 * unit.perKgCm2;
  if (value <= unit.marks[0]) return MARK_DEGREES[0];
  for (int i = 1; i < 4; ++i) {
    const float v0 = unit.marks[i - 1], v1 = unit.marks[i];
    const float d0 = MARK_DEGREES[i - 1], d1 = MARK_DEGREES[i];
    if (value <= v1) return d0 + (d1 - d0) * (value - v0) / (v1 - v0);
  }
  return MARK_DEGREES[3];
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
  static constexpr Point THREE[] = {{0, .2}, {.2, 0}, {.8, 0}, {1, .17}, {1, .33}, {.82, .48}, {.35, .48}, {.82, .48}, {1, .64}, {1, .82}, {.8, 1}, {.2, 1}, {0, .8}};
  static constexpr Point FOUR[] = {{.72, 1}, {.72, 0}, {0, .74}, {1, .74}};
  static constexpr Point SIX[] = {{.95, .16}, {.78, 0}, {.22, 0}, {0, .2}, {0, .8}, {.22, 1}, {.78, 1}, {1, .82}, {1, .6}, {.78, .43}, {0, .43}};
  static constexpr Point NINE[] = {{.05, .84}, {.22, 1}, {.78, 1}, {1, .8}, {1, .2}, {.78, 0}, {.22, 0}, {0, .18}, {0, .4}, {.22, .57}, {1, .57}};
  static constexpr Point K[] = {{0, 0}, {0, 1}, {0, .68}, {.38, .56}, {.95, .3}, {.38, .56}, {1, 1}};
  static constexpr Point G[] = {{1, 1}, {.22, 1}, {0, .85}, {0, .45}, {.22, .3}, {1, .3}, {1, 1.2}, {.8, 1.36}, {.1, 1.36}};
  static constexpr Point SLASH[] = {{0, 1.05}, {1, 0}};
  static constexpr Point C[] = {{1, .45}, {.8, .3}, {.2, .3}, {0, .45}, {0, .85}, {.2, 1}, {.8, 1}, {1, .85}};
  static constexpr Point M[] = {{0, 1}, {0, .3}, {.42, .3}, {.5, .4}, {.5, 1}, {.5, .4}, {.58, .3}, {.9, .3}, {1, .42}, {1, 1}};
  static constexpr Point P[] = {{0, 1.36}, {0, .3}, {.78, .3}, {1, .45}, {1, .85}, {.78, 1}, {0, 1}};
  static constexpr Point S[] = {{1, .42}, {.85, .3}, {.15, .3}, {0, .42}, {0, .54}, {.15, .65}, {.85, .65}, {1, .76}, {1, .88}, {.85, 1}, {.15, 1}, {0, .88}};
  static constexpr Point I[] = {{0, .3}, {0, 1}};
  static constexpr Point DOT[] = {{0, 0}, {0, .02}};

  const Point* p = nullptr;
  int n = 0;
#define GAUGE_GLYPH(c, table) \
  case c: p = table; n = sizeof(table) / sizeof(table[0]); break;
  switch (ch) {
    GAUGE_GLYPH('0', ZERO)
    GAUGE_GLYPH('2', TWO)
    GAUGE_GLYPH('3', THREE)
    GAUGE_GLYPH('4', FOUR)
    GAUGE_GLYPH('6', SIX)
    GAUGE_GLYPH('9', NINE)
    GAUGE_GLYPH('k', K)
    GAUGE_GLYPH('g', G)
    GAUGE_GLYPH('/', SLASH)
    GAUGE_GLYPH('c', C)
    GAUGE_GLYPH('m', M)
    GAUGE_GLYPH('p', P)
    GAUGE_GLYPH('s', S)
    GAUGE_GLYPH('i', I)
    GAUGE_GLYPH('.', DOT)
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

// The number at one of the four marks, centred on a point.
inline void drawMarkNumber(lgfx::LovyanGFX& g, int number, Point centre) {
  constexpr float H = 18.5f, STROKE = 1.85f, GAP = 2.0f;
  const float top = centre.y - H / 2;
  if (number < 10) {
    const float w = number == 4 ? 16.5f : 15.0f;  // the 4 is drawn wider
    drawGlyph(g, '0' + number, centre.x - 7.5f, top, w, H, STROKE);
  } else {
    constexpr float W = 13.0f;
    drawGlyph(g, '0' + number / 10, centre.x - GAP / 2 - W, top, W, H, STROKE);
    drawGlyph(g, '0' + number % 10, centre.x + GAP / 2, top, W, H, STROKE);
  }
}

struct Spacing {
  char ch;
  float width;
  float advance;  // from the left of this letter to the left of the next
};
constexpr Spacing SPACING[] = {
    {'k', 13.0f, 15.0f}, {'g', 13.5f, 15.5f}, {'/', 9.5f, 12.0f}, {'c', 13.5f, 16.0f},
    {'m', 22.0f, 24.5f}, {'p', 13.5f, 16.0f}, {'s', 13.0f, 15.5f}, {'i', 3.2f, 5.7f},
    {'2', 7.5f, 7.5f},
};

inline const Spacing& spacing(char ch) {
  for (const Spacing& s : SPACING) {
    if (s.ch == ch) return s;
  }
  return SPACING[0];
}

inline void drawUnitLabel(lgfx::LovyanGFX& g, const char* label) {
  constexpr float CENTRE_X = 121.25f, TOP = 209.0f, H = 14.5f, STROKE = 1.6f;
  float width = 0.0f;
  for (const char* c = label; *c; ++c) width += c[1] ? spacing(*c).advance : spacing(*c).width;
  float x = CENTRE_X - width / 2;
  for (const char* c = label; *c; ++c) {
    const Spacing& s = spacing(*c);
    if (*c == '2') {
      drawGlyph(g, '2', x, TOP - 5.0f, s.width, 10.5f, 0.95f);
    } else {
      drawGlyph(g, *c, x, TOP, s.width, H, STROKE);
      if (*c == 'i') drawGlyph(g, '.', x, TOP, s.width, H, STROKE);
    }
    x += s.advance;
  }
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
inline void drawFace(lgfx::LovyanGFX& g, const Unit& unit) {
  static constexpr Point NUMBERS[4] = {{38.5f, 99.0f}, {103.5f, 62.0f}, {160.5f, 67.5f}, {200.5f, 99.0f}};
  g.fillScreen(BLACK);
  for (int i = 0; i < 4; ++i) {
    drawMark(g, MARK_DEGREES[i], i == 0 || i == 3 ? 11.0f : 6.0f);  // thick at both ends
    drawMarkNumber(g, lroundf(unit.marks[i]), NUMBERS[i]);
  }
  drawOilCan(g);
  drawUnitLabel(g, unit.label);
}

// The parts that change with the reading.
inline void drawReading(lgfx::LovyanGFX& g, const Unit& unit, float kgPerCm2, Warning warning) {
  if (warning == Warning::STEADY) tintOilCanRed(g);

  const Point tip = polar(PIVOT, angleFromPressure(unit, kgPerCm2), MARK_RADIUS + 6.0f);
  g.drawWideLine(lroundf(PIVOT.x), lroundf(PIVOT.y), lroundf(tip.x), lroundf(tip.y), 3.3f, NEEDLE);

  g.fillSmoothCircle(lroundf(PIVOT.x), lroundf(PIVOT.y), HUB_RADIUS, HUB_EDGE);
  g.fillSmoothCircle(lroundf(PIVOT.x), lroundf(PIVOT.y), HUB_RADIUS - 1, HUB);
}

constexpr Theme THEME = {"stock", "Stock", drawFace, drawReading};

}  // namespace stock
}  // namespace gauge
