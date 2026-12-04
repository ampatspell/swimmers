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

#define LCD_WIDTH 172
#define LCD_HEIGHT 320
#define DISPLAY_SPI_HZ 40000000
#define DISPLAY_ROTATION 0       // quarter turns clockwise: 0 is portrait, 172 x 320
#define DISPLAY_COLUMN_OFFSET 34 // the panel's 172 columns are centred in the controller's 240

struct Base {
  DisplayRef display; // s_display, not owned
  RgbLedRef rgb_led;  // NULL if it didn't start
  AppRef app;
};

// The library's C++ objects; static, so there's nothing to allocate or free.
// The LCD has no MISO, but the library always switches its MISO pin to SPI and defaults to GPIO16 (our DC). Passing
// LCD_DIN again makes that harmless.
static Arduino_RPiPicoSPI s_bus(LCD_DC, LCD_CS, LCD_CLK, LCD_DIN, LCD_DIN, spi0);
static Arduino_ST7789 s_display(&s_bus, LCD_RST, DISPLAY_ROTATION, true /* IPS */, LCD_WIDTH, LCD_HEIGHT,
                                DISPLAY_COLUMN_OFFSET, 0, DISPLAY_COLUMN_OFFSET, 0);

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
  LOG_INFO("Display ready: %d x %d", display->width(), display->height());
  return display;
}

BaseRef base_init(void) {
  prv_serial_begin();
  LOG_INFO("Base starting");

  ALLOC_REF(BaseRef, base);

  base->display = prv_display_begin();
  GUARD_INIT(base->display, base_deinit, base);

  // Not guarded: without the LED there's still something to see.
  base->rgb_led = rgb_led_init(RgbLedOptions{.pin = RGB_LED_PIN});

  base->app = app_init(AppOptions{.base = base}); // last: it uses the rest
  GUARD_INIT(base->app, base_deinit, base);

  LOG_INFO("Base started");
  return base;
}

void base_loop(BaseRef base) {
  if (!base) {
    return;
  }
  app_update(base->app);
  app_draw(base->app);
  delay(5); // let the CPU idle between updates
}

DisplayRef base_get_display(BaseRef base) {
  return base ? base->display : NULL;
}

RgbLedRef base_get_rgb_led(BaseRef base) {
  return base ? base->rgb_led : NULL;
}

void base_deinit(BaseRef base) {
  if (!base) {
    return;
  }
  app_deinit(base->app);
  rgb_led_deinit(base->rgb_led);
  free(base);
}
