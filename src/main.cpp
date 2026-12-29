#include <Arduino.h>
#include <Preferences.h>
#include <driver/adc.h>
#include <driver/gpio.h>
#if CONFIG_IDF_TARGET_ESP32S3
#include <driver/rtc_io.h>
#endif

#include "alarm.h"
#include "button.h"
#include "config.h"
#include "sender.h"
#include "themes.h"
#include "units.h"

class Screen : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;

 public:
  Screen() {
    auto bus = bus_.config();
    bus.spi_host = SPI2_HOST;
    bus.freq_write = 27000000;  // gentle enough for loose jumper wires
    bus.pin_sclk = PIN_SCL;
    bus.pin_mosi = PIN_SDA;
    bus.pin_miso = -1;
    bus.pin_dc = PIN_DC;
    bus_.config(bus);
    panel_.setBus(&bus_);

    auto panel = panel_.config();
    panel.pin_cs = PIN_CS;
    panel.pin_rst = PIN_RES;
    panel.pin_busy = -1;
    panel.panel_width = gauge::SIZE;
    panel.panel_height = gauge::SIZE;
    panel.readable = false;
    panel.invert = true;      // set to false if black shows as white
    panel.rgb_order = false;  // set to true if red and blue are swapped
    panel.bus_shared = false;
    panel_.config(panel);

    auto light = light_.config();
    light.pin_bl = PIN_BLK;
    light.freq = 12000;
    light.pwm_channel = 1;
    light_.config(light);
    panel_.setLight(&light_);

    setPanel(&panel_);
  }
};

static Screen screen;
static LGFX_Sprite face(&screen);
static LGFX_Sprite frame(&screen);
static Preferences settings;
static Button button;
static LowPressureAlarm alarm_;
static int themeIndex = 0;
static int unitIndex = 0;

static const gauge::Theme& theme() { return gauge::THEMES[themeIndex]; }
static const gauge::Unit& unit() { return gauge::UNITS[unitIndex]; }

// Boards differ in which USB socket carries the log, so write to both. A line
// that does not fit is dropped: the gauge must never wait for a computer.
template <typename... Args>
static void logf(const char* format, Args... args) {
  char text[224];
  const int wanted = snprintf(text, sizeof(text), format, args...);
  const int length = min(wanted, (int)sizeof(text) - 1);
  if (length <= 0) return;
  if (Serial.availableForWrite() >= length) Serial.write((const uint8_t*)text, length);
  if (Serial0.availableForWrite() >= length) Serial0.write((const uint8_t*)text, length);
}

static void show(float pressure, gauge::Warning warning = gauge::Warning::NONE,
                 bool noSignal = false) {
  face.pushSprite(&frame, 0, 0);
  theme().drawReading(frame, unit(), pressure, warning);
  if (warning == gauge::Warning::RED_SCREEN) gauge::floodRed(frame);
  if (noSignal) {
    frame.fillRect(40, 100, 160, 40, gauge::BLACK);
    frame.setFont(&fonts::FreeSansBold12pt7b);
    frame.setTextColor(gauge::WHITE);
    frame.setTextDatum(textdatum_t::middle_center);
    frame.drawString("NO SENDER", 120, 120);
  }
  frame.pushSprite(0, 0);
}

// Picks up the theme and unit used last time, or the first ones if there are none.
static void loadSettings() {
  settings.begin("gauge", false);
  const String savedTheme = settings.getString("theme", "");
  for (int i = 0; i < gauge::THEME_COUNT; ++i) {
    if (savedTheme == gauge::THEMES[i].id) themeIndex = i;
  }
  const String savedUnit = settings.getString("unit", "");
  for (int i = 0; i < gauge::UNIT_COUNT; ++i) {
    if (savedUnit == gauge::UNITS[i].id) unitIndex = i;
  }
}

static void nextTheme() {
  themeIndex = (themeIndex + 1) % gauge::THEME_COUNT;
  theme().drawFace(face, unit());
  settings.putString("theme", theme().id);
  logf("theme: %s\n", theme().name);
}

static void nextUnit() {
  unitIndex = (unitIndex + 1) % gauge::UNIT_COUNT;
  theme().drawFace(face, unit());
  settings.putString("unit", unit().id);
  logf("unit: %s\n", unit().label);
}

static float readMillivolts() {
  constexpr int SAMPLES = 16;
  uint32_t total = 0;
  for (int i = 0; i < SAMPLES; ++i) total += analogReadMilliVolts(PIN_POT);
  return (float)total / SAMPLES;
}

// On the S3 a pin in analog use belongs to the RTC block, which has its own
// pull-up switch. gpio_pullup_en() has no effect there.
static void setPullUp(bool on) {
  const gpio_num_t pin = (gpio_num_t)PIN_POT;
#if CONFIG_IDF_TARGET_ESP32S3
  if (on) rtc_gpio_pullup_en(pin); else rtc_gpio_pullup_dis(pin);
#else
  if (on) gpio_pullup_en(pin); else gpio_pullup_dis(pin);
#endif
}

// A loose signal wire leaves the input floating, where it can drift through
// believable pressures. Between readings the chip's weak pull-up (about 45k) is
// on. A connected sender easily holds the input down against it; a loose wire
// rises to 3.3 V. The pull-up shifts a real reading slightly, so it is off for
// the reading that counts.
//
// Returns the raw count, 0-4095. analogRead() would switch the pull-up off first.
static int pulledUpCount() {
  const int count = adc1_get_raw((adc1_channel_t)digitalPinToAnalogChannel(PIN_POT));
  setPullUp(false);
  delay(1);  // R2 and C1 settle in about 0.5 ms
  return count;
}

static float pressureFromMillivolts(float mv) {
  const float t = (mv - INPUT_MV_AT_ZERO) / (INPUT_MV_AT_MAX - INPUT_MV_AT_ZERO);
  return gauge::clampf(t, 0.0f, 1.0f) * INPUT_PRESSURE_AT_MAX;
}

// Sweep the needle once at power-on. This proves the screen works even before
// the potentiometer is connected.
static void startupSweep() {
  constexpr uint32_t DURATION_MS = 1800;
  const uint32_t start = millis();
  uint32_t elapsed;
  while ((elapsed = millis() - start) < DURATION_MS) {
    const float t = (float)elapsed / DURATION_MS;
    show(gauge::fullScale(unit()) * (1.0f - fabsf(2.0f * t - 1.0f)));
    delay(1);
  }
}

void setup() {
  Serial.begin(115200);
  // Not 0: this framework version then waits forever once a computer that was
  // listening goes away, which freezes the whole gauge.
  Serial.setTxTimeoutMs(1);
  Serial0.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  screen.init();
  screen.setBrightness(SCREEN_BRIGHTNESS);
  screen.fillScreen(gauge::BLACK);

  frame.setColorDepth(16);
  face.setColorDepth(16);
  bool ready = frame.createSprite(gauge::SIZE, gauge::SIZE) != nullptr;
  if (ready && !face.createSprite(gauge::SIZE, gauge::SIZE)) {
    face.setColorDepth(8);  // half the memory, slightly coarser colours
    ready = face.createSprite(gauge::SIZE, gauge::SIZE) != nullptr;
  }
  if (!ready) {
    screen.setTextColor(gauge::WHITE);
    screen.drawCenterString("Out of memory", 120, 112);
    while (true) {
      logf("Out of memory for the screen buffers\n");
      delay(1000);
    }
  }

  if (INPUT_IS_SENDER) {
    readMillivolts();  // sets the input up for pulledUpCount()
    setPullUp(true);
  }

  loadSettings();
  theme().drawFace(face, unit());
  startupSweep();
}

void loop() {
  static float shown = 0.0f;
  static uint32_t lastFrame = millis();
  static uint32_t lastLog = 0;
  static uint32_t frames = 0;
  static bool testing = false;
  static uint32_t testSince = 0;

  // A tap changes the theme and a 3 second hold the unit. For testing, the
  // letters t and u sent over USB do the same, and w acts out 5 seconds
  // without oil pressure.
  const Button::Event event = button.update(digitalRead(PIN_BUTTON) == LOW, millis());
  const int command = Serial.read();
  if (event == Button::TAP || command == 't') nextTheme();
  if (event == Button::HOLD || command == 'u') nextUnit();

  if (command == 'w') {
    testing = true;
    testSince = millis();
  }
  if (testing && millis() - testSince >= 5000) testing = false;

  const int pulledUp = INPUT_IS_SENDER ? pulledUpCount() : 0;
  const float mv = readMillivolts();
  if (INPUT_IS_SENDER) setPullUp(true);
  const float ohms = sender::ohmsFromMillivolts(mv);
  const bool wireLoose = pulledUp > SENDER_LOOSE_COUNT;
  const bool noSignal = INPUT_IS_SENDER && !testing && (wireLoose || !sender::plausible(ohms));
  float target = INPUT_IS_SENDER ? sender::pressureFromOhms(ohms) : pressureFromMillivolts(mv);
  if (testing || noSignal) target = 0.0f;

  // Ease toward the reading so the needle moves like a real one.
  const uint32_t now = millis();
  const float dt = (now - lastFrame) / 1000.0f;
  lastFrame = now;
  shown += (target - shown) * (1.0f - expf(-dt / 0.12f));
  show(shown, alarm_.update(target, now), noSignal);  // the warning does not wait for the needle
  ++frames;

  if (now - lastLog >= 500) {
    lastLog = now;
    logf("%7.1fs  input %4.0f mV (pulled up %4d), %5.0f ohm%s  ->  %4.2f kg/cm2   (theme %s, unit %s, oil %s, frame %u, %u ms)\n",
         now / 1000.0f, mv, pulledUp, ohms, noSignal ? " NO SENDER" : "", target, theme().name, unit().label,
         alarm_.flashing() ? "FLASHING" : (alarm_.low() ? "low" : "ok"), (unsigned)frames,
         (unsigned)(dt * 1000.0f));
  }
  delay(1);
}
