#pragma once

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
#elif CONFIG_IDF_TARGET_ESP32S3
constexpr int PIN_SCL = 12;
constexpr int PIN_SDA = 11;
constexpr int PIN_DC  = 9;
constexpr int PIN_CS  = 10;
constexpr int PIN_RES = 8;
constexpr int PIN_BLK = 7;
constexpr int PIN_POT = 4;
#endif

// ---------------------------------------------------------------- Dial
// psi: 120 / 30    kPa: 800 / 200    bar: 8 / 2
constexpr const char* GAUGE_LABEL = "OIL";
constexpr const char* GAUGE_UNIT  = "psi";
constexpr float GAUGE_MAX   = 120.0f;
constexpr float GAUGE_MAJOR = 30.0f;  // a number at every one of these
constexpr int   GAUGE_MINOR = 3;      // small divisions between two numbers
constexpr float GAUGE_WARN  = 10.0f;  // below this the reading turns red

// ---------------------------------------------------------------- Input
// Desk setup only: potentiometer voltage in millivolts for zero and full scale.
// 2400 stays inside the range the ESP32-C3 can measure, so the dial reaches
// maximum at roughly three quarters of a turn.
constexpr float INPUT_MV_AT_ZERO = 100.0f;
constexpr float INPUT_MV_AT_MAX  = 2400.0f;

constexpr int SCREEN_BRIGHTNESS = 200;  // 0-255, needs the BLK wire
