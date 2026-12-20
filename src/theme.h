#pragma once

#include <LovyanGFX.hpp>

#include "units.h"

namespace gauge {

enum class Warning {
  NONE,
  STEADY,      // show the theme's own low pressure sign
  RED_SCREEN,  // the background will be flooded red: draw everything in white
};

// One look for the gauge. A theme draws its dial in whichever unit is chosen.
// Pressure is always handed over in kg/cm2.
struct Theme {
  const char* id;    // remembered by the board, so never change it later
  const char* name;
  void (*drawFace)(lgfx::LovyanGFX& g, const Unit& unit);  // what never moves
  void (*drawReading)(lgfx::LovyanGFX& g, const Unit& unit, float kgPerCm2,
                      Warning warning);  // what does
};

}  // namespace gauge
