#pragma once

#include <LovyanGFX.hpp>

namespace gauge {

// One look for the gauge. Pressure is always handed over in kg/cm2; a theme
// that shows another unit converts it itself.
struct Theme {
  const char* id;    // remembered by the board, so never change it later
  const char* name;
  float fullScale;   // kg/cm2 at the end of the dial
  void (*drawFace)(lgfx::LovyanGFX& g);                    // what never moves
  void (*drawReading)(lgfx::LovyanGFX& g, float kgPerCm2);  // what does
};

}  // namespace gauge
