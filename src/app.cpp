#include "app.h"
#include "base/util.h"
#include "fishes/fishes.h"
#include "fishes/tank.h"
#include <hardware/clocks.h>

// Test sketch for the Waveshare RP2350-LCD-1.47-A

#define FISH_COUNT 1
#define FISH_SCALE 1 // 32 px

struct App {
  BaseRef base; // not owned
  FishesRef fishes;
  TankRef tank;
  uint32_t uptime_s;
  bool is_started; // whether uptime_s has been set, by the first update
};

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;
  app->fishes = fishes_init();
  GUARD_INIT(app->fishes, app_deinit, app);
  app->tank = tank_init(TankOptions{.fishes = app->fishes,
                                    .display = base_get_display(app->base),
                                    .count = FISH_COUNT,
                                    .scale = FISH_SCALE,
                                    .background = BACKGROUND_COLOR});
  GUARD_INIT(app->tank, app_deinit, app);
  return app;
}

void app_update(AppRef app) {
  if (!app) {
    return;
  }
  tank_update(app->tank);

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
  tank_draw(app->tank);
}

void app_deinit(AppRef app) {
  if (!app) {
    return;
  }
  tank_deinit(app->tank);
  fishes_deinit(app->fishes);
  free(app);
}
