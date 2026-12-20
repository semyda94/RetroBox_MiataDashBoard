#pragma once

#include <LovyanGFX.hpp>
#include <math.h>

// Drawing helpers shared by all themes.
namespace gauge {

constexpr int SIZE = 240;  // the screen is 240 x 240 pixels

constexpr uint32_t BLACK = 0x000000u;
constexpr uint32_t WHITE = 0xF2F2F2u;

struct Point {
  float x, y;
};

inline float clampf(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

// A point at a distance from a pivot; degrees run clockwise from straight up.
inline Point polar(Point pivot, float degrees, float radius) {
  const float a = degrees * (float)M_PI / 180.0f;
  return {pivot.x + radius * sinf(a), pivot.y - radius * cosf(a)};
}

// Turns the black background red and leaves white things white. Needs a 16-bit
// sprite, where the first byte of each pixel holds five bits of red.
inline void floodRed(LGFX_Sprite& sprite) {
  constexpr uint8_t RED_LEVEL = 0xC0;
  uint8_t* pixel = static_cast<uint8_t*>(sprite.getBuffer());
  for (int i = 0; i < SIZE * SIZE; ++i, pixel += 2) {
    if ((*pixel & 0xF8) < RED_LEVEL) *pixel = (*pixel & 0x07) | RED_LEVEL;
  }
}

// The two functions below give smooth edges but are slow. Use them only for
// the face, which is drawn once, and only on a black background.

// Adds light to a pixel, so shapes may touch without dark seams.
inline void blend(lgfx::LovyanGFX& g, int x, int y, float alpha, uint32_t colour) {
  if (alpha <= 0.0f || x < 0 || y < 0 || x >= SIZE || y >= SIZE) return;
  if (alpha > 1.0f) alpha = 1.0f;
  const auto old = g.readPixelRGB(x, y);
  const int oldC[3] = {old.R8(), old.G8(), old.B8()};
  uint32_t out = 0;
  for (int i = 0; i < 3; ++i) {
    const int c = lroundf(((colour >> (16 - 8 * i)) & 0xFF) * alpha);
    out = (out << 8) | (uint32_t)(c > oldC[i] ? c : oldC[i]);
  }
  g.drawPixel(x, y, out);
}

// A line of the given half-width through all points, with round joints.
inline void strokePath(lgfx::LovyanGFX& g, const Point* p, int n, float halfWidth,
                       uint32_t colour) {
  float x0 = p[0].x, x1 = x0, y0 = p[0].y, y1 = y0;
  for (int i = 1; i < n; ++i) {
    x0 = fminf(x0, p[i].x); x1 = fmaxf(x1, p[i].x);
    y0 = fminf(y0, p[i].y); y1 = fmaxf(y1, p[i].y);
  }
  const float m = halfWidth + 1.0f;
  for (int y = floorf(y0 - m); y <= ceilf(y1 + m); ++y) {
    for (int x = floorf(x0 - m); x <= ceilf(x1 + m); ++x) {
      float best = 1e9f;
      for (int i = 1; i < n; ++i) {
        const float dx = p[i].x - p[i - 1].x, dy = p[i].y - p[i - 1].y;
        const float px = x - p[i - 1].x, py = y - p[i - 1].y;
        const float t = clampf((px * dx + py * dy) / (dx * dx + dy * dy + 1e-6f), 0.0f, 1.0f);
        best = fminf(best, hypotf(px - t * dx, py - t * dy));
      }
      blend(g, x, y, halfWidth + 0.5f - best, colour);
    }
  }
}

}  // namespace gauge
