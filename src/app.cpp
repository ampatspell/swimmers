#include "app.h"
#include "base/util.h"
#include <hardware/clocks.h>

// Test sketch for the Waveshare RP2350-LCD-1.47-A

#define LED_BRIGHTNESS 30 // of 255
#define COLOR_COUNT 3

typedef struct {
  const char *name;
  uint16_t fill;       // of its bar on the display
  uint16_t text_color; // on the bar
  RgbLedColor led;
} TestColor;

struct App {
  BaseRef base; // not owned
  uint32_t uptime_s;
  bool is_started;       // whether uptime_s has been set, by the first update
  bool is_picture_dirty; // everything but the uptime; only drawn once
  bool is_uptime_dirty;
};

static const TestColor s_colors[COLOR_COUNT] = {
    {.name = "RED", .fill = RGB565_RED, .text_color = TEXT_COLOR, .led = {.r = LED_BRIGHTNESS, .g = 0, .b = 0}},
    {.name = "GREEN", .fill = RGB565_GREEN, .text_color = RGB565_BLACK, .led = {.r = 0, .g = LED_BRIGHTNESS, .b = 0}},
    {.name = "BLUE", .fill = RGB565_BLUE, .text_color = TEXT_COLOR, .led = {.r = 0, .g = 0, .b = LED_BRIGHTNESS}},
};

static void prv_draw_picture(DisplayRef display) {
  display->fillScreen(BACKGROUND_COLOR);
  // The border touches every edge, so a wrong offset is easy to spot.
  display->drawRect(0, 0, display->width(), display->height(), TEXT_COLOR);

  display->setTextColor(TEXT_COLOR);
  display->setTextSize(3);
  display->setCursor(32, 20);
  display->print("RP2350");
  display->setTextSize(1);
  display->setCursor(32, 52);
  display->print("LCD 1.47  172x320");

  display->setTextSize(2);
  for (int i = 0; i < COLOR_COUNT; i++) {
    int16_t y = 80 + i * 50;
    display->fillRect(10, y, 152, 40, s_colors[i].fill);
    display->setTextColor(s_colors[i].text_color);
    display->setCursor(20, y + 12);
    display->print(s_colors[i].name);
  }
}

// Over the previous one: the text has a background and never gets shorter.
static void prv_draw_uptime(DisplayRef display, uint32_t uptime_s) {
  display->setTextSize(2);
  display->setTextColor(RGB565_YELLOW, BACKGROUND_COLOR);
  display->setCursor(20, 260);
  display->printf("up %lu s", (unsigned long)uptime_s);
}

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;
  app->is_picture_dirty = true;
  return app;
}

void app_update(AppRef app) {
  if (!app) {
    return;
  }
  uint32_t uptime_s = millis() / 1000;
  if (app->is_started && app->uptime_s == uptime_s) {
    return;
  }
  app->is_started = true;
  app->uptime_s = uptime_s;
  app->is_uptime_dirty = true;

  const TestColor *color = &s_colors[uptime_s % COLOR_COUNT];
  RgbLedRef led = base_get_rgb_led(app->base);
  rgb_led_set_color(led, color->led);

  LOG_INFO("up %lu s, led %s, rgb pio %s, sys %lu MHz, flash %lu MB", (unsigned long)uptime_s, color->name,
           led ? "ok" : "FAILED", (unsigned long)(clock_get_hz(clk_sys) / 1000000),
           (unsigned long)(PICO_FLASH_SIZE_BYTES / 1048576));
}

void app_draw(AppRef app) {
  if (!app) {
    return;
  }
  DisplayRef display = base_get_display(app->base);
  if (app->is_picture_dirty) {
    app->is_picture_dirty = false;
    prv_draw_picture(display);
  }
  if (app->is_uptime_dirty) {
    app->is_uptime_dirty = false;
    prv_draw_uptime(display, app->uptime_s);
  }
}

void app_deinit(AppRef app) {
  if (!app) {
    return;
  }
  free(app);
}
