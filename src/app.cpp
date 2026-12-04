#include "app.h"
#include "base/util.h"
#include <hardware/clocks.h>

// Test sketch for the Waveshare RP2350-LCD-1.47-A

#define TEXT_SIZE 6
#define TEXT_WIDTH (6 * 6 * TEXT_SIZE) // "27.5 C": 6 characters, 6 x 8 pixels each at size 1
#define TEXT_HEIGHT (8 * TEXT_SIZE)

struct App {
  BaseRef base; // not owned
  uint32_t uptime_s;
  float celsius;   // of the chip, as of uptime_s
  bool is_started; // whether uptime_s has been set, by the first update
  bool is_temperature_dirty;
};

// Centred, over the previous one: the text has a background. The space at the end clears what's left of a longer one,
// from 100 or -10 degrees.
static void prv_draw_temperature(DisplayRef display, float celsius) {
  display->setTextSize(TEXT_SIZE);
  display->setTextColor(RGB565_YELLOW, BACKGROUND_COLOR);
  display->setCursor((display->width() - TEXT_WIDTH) / 2, (display->height() - TEXT_HEIGHT) / 2);
  display->printf("%4.1f C ", celsius);
}

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;
  app->is_temperature_dirty = true;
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

  float celsius = temperature_get_celsius(base_get_temperature(app->base));
  if (app->celsius != celsius) {
    app->celsius = celsius;
    app->is_temperature_dirty = true;
  }

  LOG_INFO("up %lu s, temp %.1f C, sys %lu MHz, flash %lu MB", (unsigned long)uptime_s, celsius,
           (unsigned long)(clock_get_hz(clk_sys) / 1000000), (unsigned long)(PICO_FLASH_SIZE_BYTES / 1048576));
}

void app_draw(AppRef app) {
  if (!app) {
    return;
  }
  if (app->is_temperature_dirty) {
    app->is_temperature_dirty = false;
    prv_draw_temperature(base_get_display(app->base), app->celsius);
  }
}

void app_deinit(AppRef app) {
  if (!app) {
    return;
  }
  free(app);
}
