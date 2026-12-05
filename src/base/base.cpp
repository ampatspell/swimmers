#include "base.h"
#include "../app.h"
#include "util.h"

#define SERIAL_BAUD 115200
#define SERIAL_TIMEOUT_MS 2000 // how long to wait for something to read the log

#define LCD_DC 16
#define LCD_CS 17
#define LCD_CLK 18
#define LCD_DIN 19
#define LCD_RST 20
#define LCD_BL 21
#define RGB_LED_PIN 22

#define SCREENSHOT_REQUEST 'S' // sent over serial by tools/screenshot.py

#define TEMPERATURE_INTERVAL_MS 1000

#define LCD_WIDTH 172
#define LCD_HEIGHT 320
#define DISPLAY_SPI_HZ 40000000
#define DISPLAY_ROTATION 3       // quarter turns clockwise: 1 and 3 are landscape, 320 x 172
#define DISPLAY_COLUMN_OFFSET 34 // the panel's 172 columns are centred in the controller's 240

struct Base {
  DisplayRef display; // s_display, not owned
  RgbLedRef rgb_led;  // NULL if it didn't start
  TemperatureRef temperature;
  AppRef app;
};

// The library's C++ objects; static, so there's nothing to allocate or free.
// The LCD has no MISO, but the library always switches its MISO pin to SPI and defaults to GPIO16 (our DC). Passing
// LCD_DIN again makes that harmless.
static Arduino_RPiPicoSPI s_bus(LCD_DC, LCD_CS, LCD_CLK, LCD_DIN, LCD_DIN, spi0);
static Arduino_ST7789 s_display(&s_bus, LCD_RST, DISPLAY_ROTATION, true /* IPS */, LCD_WIDTH, LCD_HEIGHT, DISPLAY_COLUMN_OFFSET, 0,
                                DISPLAY_COLUMN_OFFSET, 0);

// Waits until the log is being read, so that its first lines aren't lost, but not for long: there may be no computer.
static void prv_serial_begin(void) {
  Serial.begin(SERIAL_BAUD);
  uint32_t start_ms = millis();
  while (!Serial && millis() - start_ms < SERIAL_TIMEOUT_MS) {
    delay(10);
  }
}

static DisplayRef prv_display_begin(void) {
  DisplayRef display = &s_display;
  GUARD_NOT_NULL(display->begin(DISPLAY_SPI_HZ), "Failed to start the display");
  display->fillScreen(BACKGROUND_COLOR); // before the backlight, so what was in its memory doesn't show
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);
  DisplaySize size = display_get_size(display);
  LOG_INFO("Display ready: %d x %d", size.width, size.height);
  return display;
}

BaseRef base_init(void) {
  prv_serial_begin();
  LOG_INFO("Base starting");
  randomSeed(rp2040.hwrand32()); // otherwise random() gives the same numbers after every start

  ALLOC_REF(BaseRef, base);

  base->display = prv_display_begin();
  GUARD_INIT(base->display, base_deinit, base);

  // Not guarded: without the LED there's still something to see.
  base->rgb_led = rgb_led_init(RgbLedOptions{
      .pin = RGB_LED_PIN,
  });
  rgb_led_set_color(base->rgb_led, RgbLedColor{.r = 0, .g = 0, .b = 0}); // it keeps its colour through a reset

  base->temperature = temperature_init(TemperatureOptions{
      .interval_ms = TEMPERATURE_INTERVAL_MS,
  });
  GUARD_INIT(base->temperature, base_deinit, base);

  base->app = app_init(AppOptions{
      .base = base,
  }); // last: it uses the rest
  GUARD_INIT(base->app, base_deinit, base);

  LOG_INFO("Base started");
  return base;
}

// Answers what was sent over serial: a screenshot for SCREENSHOT_REQUEST; anything else is ignored.
static void prv_serial_read(BaseRef base) {
  while (Serial.available() > 0) {
    if (Serial.read() == SCREENSHOT_REQUEST) {
      app_send_screenshot(base->app);
    }
  }
}

void base_loop(BaseRef base) {
  if (!base) {
    return;
  }
  temperature_update(base->temperature);
  app_update(base->app);
  app_draw(base->app);
  prv_serial_read(base); // after drawing, so the screenshot is what's on the display
  delay(5);              // let the CPU idle between updates
}

DisplayRef base_get_display(BaseRef base) {
  return base ? base->display : NULL;
}

RgbLedRef base_get_rgb_led(BaseRef base) {
  return base ? base->rgb_led : NULL;
}

TemperatureRef base_get_temperature(BaseRef base) {
  return base ? base->temperature : NULL;
}

void base_deinit(BaseRef base) {
  if (!base) {
    return;
  }
  app_deinit(base->app);
  temperature_deinit(base->temperature);
  rgb_led_deinit(base->rgb_led);
  free(base);
}
