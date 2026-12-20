#include <Arduino.h>
#include <Preferences.h>

#include "config.h"
#include "themes.h"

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
static int themeIndex = 0;

static const gauge::Theme& theme() { return gauge::THEMES[themeIndex]; }

// Boards differ in which USB socket carries the log, so write to both. A line
// that does not fit is dropped: the gauge must never wait for a computer.
template <typename... Args>
static void logf(const char* format, Args... args) {
  char text[128];
  const int wanted = snprintf(text, sizeof(text), format, args...);
  const int length = min(wanted, (int)sizeof(text) - 1);
  if (length <= 0) return;
  if (Serial.availableForWrite() >= length) Serial.write((const uint8_t*)text, length);
  if (Serial0.availableForWrite() >= length) Serial0.write((const uint8_t*)text, length);
}

static void show(float pressure) {
  face.pushSprite(&frame, 0, 0);
  theme().drawReading(frame, pressure);
  frame.pushSprite(0, 0);
}

// Picks up the theme used last time, or the first one if there is none.
static void loadTheme() {
  settings.begin("gauge", false);
  const String saved = settings.getString("theme", "");
  for (int i = 0; i < gauge::THEME_COUNT; ++i) {
    if (saved == gauge::THEMES[i].id) themeIndex = i;
  }
}

static void nextTheme() {
  themeIndex = (themeIndex + 1) % gauge::THEME_COUNT;
  theme().drawFace(face);
  settings.putString("theme", theme().id);
  logf("theme: %s\n", theme().name);
}

// True once per press. One look per frame (about 40 ms) is slow enough to
// ignore contact bounce and quick enough to catch a normal tap.
static bool buttonPressed() {
  static bool wasDown = false;
  const bool down = digitalRead(PIN_BUTTON) == LOW;
  const bool pressed = down && !wasDown;
  wasDown = down;
  return pressed;
}

static float readMillivolts() {
  constexpr int SAMPLES = 16;
  uint32_t total = 0;
  for (int i = 0; i < SAMPLES; ++i) total += analogReadMilliVolts(PIN_POT);
  return (float)total / SAMPLES;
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
    show(theme().fullScale * (1.0f - fabsf(2.0f * t - 1.0f)));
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

  loadTheme();
  theme().drawFace(face);
  startupSweep();
}

void loop() {
  static float shown = 0.0f;
  static uint32_t lastFrame = millis();
  static uint32_t lastLog = 0;
  static uint32_t frames = 0;

  // The button, or the letter t sent over USB, moves to the next theme.
  if (buttonPressed() || Serial.read() == 't') nextTheme();

  const float mv = readMillivolts();
  const float target = pressureFromMillivolts(mv);

  // Ease toward the reading so the needle moves like a real one.
  const uint32_t now = millis();
  const float dt = (now - lastFrame) / 1000.0f;
  lastFrame = now;
  shown += (target - shown) * (1.0f - expf(-dt / 0.12f));
  show(shown);
  ++frames;

  if (now - lastLog >= 500) {
    lastLog = now;
    logf("%7.1fs  input %4.0f mV  ->  %4.2f kg/cm2   (theme %s, frame %u, %u ms)\n",
         now / 1000.0f, mv, target, theme().name, (unsigned)frames,
         (unsigned)(dt * 1000.0f));
  }
  delay(1);
}
