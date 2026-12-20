#pragma once

namespace gauge {

// A unit of pressure and the dial that goes with it. The gauge itself always
// works in kg/cm2, like the stock one.
struct Unit {
  const char* id;        // remembered by the board, so never change it later
  const char* label;     // a 2 at the end is drawn raised
  float perKgCm2;        // how many of this unit make 1 kg/cm2
  float marks[4];        // the numbers on the dial, lowest to highest
  int minorDivisions;    // small steps between two numbers, where a theme has them
  int decimals;          // for themes that show the reading as a number
};

// In the order a long press steps through them. The first one is the default.
constexpr Unit UNITS[] = {
    {"kgcm2", "kg/cm2", 1.0f, {0, 2, 4, 6}, 4, 1},
    {"psi", "psi", 14.2233f, {0, 30, 60, 90}, 3, 0},
};
constexpr int UNIT_COUNT = sizeof(UNITS) / sizeof(UNITS[0]);

// The pressure in kg/cm2 at the end of the dial.
inline float fullScale(const Unit& unit) { return unit.marks[3] / unit.perKgCm2; }

}  // namespace gauge
