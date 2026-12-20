#pragma once

#include <stdint.h>

// Everything you are likely to change lives in this file.

// ---------------------------------------------------------------- Wiring
// Numbers are GPIO numbers, as printed on the board.
#if CONFIG_IDF_TARGET_ESP32C3
constexpr int PIN_SCL = 4;   // screen SCL / SCK
constexpr int PIN_SDA = 6;   // screen SDA / MOSI / DIN
constexpr int PIN_DC  = 5;
constexpr int PIN_CS  = 7;
constexpr int PIN_RES = 10;  // screen RES / RST
constexpr int PIN_BLK = 3;   // screen BLK / BL; leave unconnected on a 7-pin screen
constexpr int PIN_POT = 1;   // middle leg of the potentiometer
constexpr int PIN_BUTTON = 9;  // BOOT button, already on the board
#elif CONFIG_IDF_TARGET_ESP32S3
constexpr int PIN_SCL = 12;
constexpr int PIN_SDA = 11;
constexpr int PIN_DC  = 9;
constexpr int PIN_CS  = 10;
constexpr int PIN_RES = 8;
constexpr int PIN_BLK = 7;
constexpr int PIN_POT = 4;
constexpr int PIN_BUTTON = 0;
#endif

// ---------------------------------------------------------------- Button
constexpr uint32_t BUTTON_TAP_MS = 1000;   // up to this long: next theme
constexpr uint32_t BUTTON_HOLD_MS = 3000;  // from this long: next unit

// ---------------------------------------------------------------- Pressure
// Everything outside the themes works in kg/cm2, like the stock gauge.
//
// Normal for the 1990 1.6 engine: 2.0-3.0 at 1000 rpm and 3.0-4.0 at 3000 rpm
// (28-43 and 43-57 psi, mossmiata.com/miata-1990). The warning level is the
// lowest figure quoted for a warm idle, about 11 psi. It suits idle only: with
// no engine speed signal, pressure too low for high rpm cannot be recognised.
constexpr float PRESSURE_WARN = 0.8f;        // warn below this
constexpr float PRESSURE_WARN_CLEAR = 0.2f;  // and stop once this much above it

constexpr uint32_t WARN_DELAY_MS = 500;         // ignore shorter dips
constexpr uint32_t WARN_START_GRACE_MS = 5000;  // no flashing this soon after power-on
constexpr uint32_t WARN_FLASH_MS = 250;         // red, then normal: 2 flashes a second

// ---------------------------------------------------------------- Input
// Desk setup only: potentiometer voltage in millivolts for zero and full scale.
// 2400 stays inside the range the ESP32-C3 can measure, so the dial reaches
// maximum at roughly three quarters of a turn.
constexpr float INPUT_MV_AT_ZERO = 100.0f;
constexpr float INPUT_MV_AT_MAX  = 2400.0f;
constexpr float INPUT_PRESSURE_AT_MAX = 6.0f;  // kg/cm2

constexpr int SCREEN_BRIGHTNESS = 200;  // 0-255, needs the BLK wire
