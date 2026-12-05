#include "app.h"
#include "base/util.h"
#include "ocean/ocean.h"
#include <hardware/clocks.h>

// Test sketch for the Waveshare RP2350-LCD-1.47-A

#define FISH_MIN_COUNT 2               // the ocean has from this many fish
#define FISH_MAX_COUNT 5               // to this many
#define FISH_SCALE 1                   // 32 px
#define WATER_TOP 0.15f                // of the display's height, from the top; the fish stay below it
#define SKY_COLOR RGB565(90, 150, 210) // light blue, above the water

struct App {
  BaseRef base; // not owned
  PiranhasRef piranhas;
  OceanRef ocean;
  uint32_t uptime_s;
  bool is_started; // whether uptime_s has been set, by the first update
};

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;
  DisplayRef display = base_get_display(app->base);
  int16_t water_top = lroundf(display->height() * WATER_TOP);
  app->piranhas = piranhas_init(PiranhasOptions{.min_count = FISH_MIN_COUNT,
                                                .max_count = FISH_MAX_COUNT,
                                                .scale = FISH_SCALE,
                                                .left = 0,
                                                .top = water_top,
                                                .right = display->width(),
                                                .bottom = display->height()});
  GUARD_INIT(app->piranhas, app_deinit, app);
  app->ocean = ocean_init(OceanOptions{.display = display,
                                       .piranhas = app->piranhas,
                                       .water_top = water_top,
                                       .sky = SKY_COLOR,
                                       .water = BACKGROUND_COLOR});
  GUARD_INIT(app->ocean, app_deinit, app);
  return app;
}

void app_update(AppRef app) {
  if (!app) {
    return;
  }
  ocean_update(app->ocean);

  uint32_t uptime_s = millis() / 1000;
  if (app->is_started && app->uptime_s == uptime_s) {
    return;
  }
  app->is_started = true;
  app->uptime_s = uptime_s;

  LOG_INFO("up %lu s, temp %.1f C, sys %lu MHz, flash %lu MB", (unsigned long)uptime_s,
           temperature_get_celsius(base_get_temperature(app->base)), (unsigned long)(clock_get_hz(clk_sys) / 1000000),
           (unsigned long)(PICO_FLASH_SIZE_BYTES / 1048576));
}

void app_draw(AppRef app) {
  if (!app) {
    return;
  }
  ocean_draw(app->ocean);
}

void app_deinit(AppRef app) {
  if (!app) {
    return;
  }
  ocean_deinit(app->ocean);
  piranhas_deinit(app->piranhas);
  free(app);
}
