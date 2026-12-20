#include <Arduino.h>

#include "gauge.h"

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
static bool faceCached = false;

// Boards differ in which USB socket carries the log, so write to both.
template <typename... Args>
static void logf(const char* format, Args... args) {
  Serial.printf(format, args...);
  Serial0.printf(format, args...);
}

static void show(float value) {
  if (faceCached) {
    face.pushSprite(&frame, 0, 0);
  } else {
    gauge::drawFace(frame);
  }
  gauge::drawReading(frame, value);
  frame.pushSprite(0, 0);
}

static float readMillivolts() {
  constexpr int SAMPLES = 16;
  uint32_t total = 0;
  for (int i = 0; i < SAMPLES; ++i) total += analogReadMilliVolts(PIN_POT);
  return (float)total / SAMPLES;
}

// Sweep the needle once at power-on. This proves the screen works even before
// the potentiometer is connected.
static void startupSweep() {
  constexpr uint32_t DURATION_MS = 1800;
  const uint32_t start = millis();
  uint32_t elapsed;
  while ((elapsed = millis() - start) < DURATION_MS) {
    const float t = (float)elapsed / DURATION_MS;
    show(GAUGE_MAX * (1.0f - fabsf(2.0f * t - 1.0f)));
    delay(1);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // never stall the gauge when no computer listens
  Serial0.begin(115200);

  screen.init();
  screen.setBrightness(SCREEN_BRIGHTNESS);
  screen.fillScreen(gauge::BLACK);

  frame.setColorDepth(16);
  if (!frame.createSprite(gauge::SIZE, gauge::SIZE)) {
    screen.setTextColor(gauge::WHITE);
    screen.drawCenterString("Out of memory", 120, 112);
    while (true) {
      logf("Out of memory for the screen buffer\n");
      delay(1000);
    }
  }
  face.setColorDepth(16);
  faceCached = face.createSprite(gauge::SIZE, gauge::SIZE) != nullptr;
  if (faceCached) gauge::drawFace(face);

  startupSweep();
}

void loop() {
  static float shown = 0.0f;
  static uint32_t lastFrame = millis();
  static uint32_t lastLog = 0;

  const float mv = readMillivolts();
  const float target = gauge::valueFromMillivolts(mv);

  // Ease toward the reading so the needle moves like a real one.
  const uint32_t now = millis();
  const float dt = (now - lastFrame) / 1000.0f;
  lastFrame = now;
  shown += (target - shown) * (1.0f - expf(-dt / 0.12f));
  show(shown);

  if (now - lastLog >= 500) {
    lastLog = now;
    logf("input %4.0f mV  ->  %5.1f %s   (frame %u ms, face cached: %s)\n", mv,
         target, GAUGE_UNIT, (unsigned)(dt * 1000.0f), faceCached ? "yes" : "no");
  }
  delay(1);
}
