#include "app.h"
#include "base/util.h"
#include "ocean/ocean.h"

// Test sketch for the Waveshare RP2350-LCD-1.47-A

#define FISH_MIN_COUNT 2               // the ocean has from this many fish
#define FISH_MAX_COUNT 5               // to this many
#define FISH_SCALE 1                   // 32 px
#define PEOPLE_MIN_COUNT 1             // swimming on top of the water, from this many people
#define PEOPLE_MAX_COUNT 3             // to this many
#define PEOPLE_SCALE 1                 // 40 px
#define WATER_TOP 0.15f                // of the display's height, from the top; the fish stay below it
#define SKY_COLOR RGB565(90, 150, 210) // light blue, above the water

struct App {
  BaseRef base; // not owned
  PiranhasRef piranhas;
  SwimmersRef swimmers;
  OceanRef ocean;
};

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;
  DisplayRef display = base_get_display(app->base);
  DisplaySize size = display_get_size(display);
  int16_t water_top = lroundf(size.height * WATER_TOP);
  app->piranhas = piranhas_init(PiranhasOptions{.min_count = FISH_MIN_COUNT,
                                                .max_count = FISH_MAX_COUNT,
                                                .scale = FISH_SCALE,
                                                .left = 0,
                                                .top = water_top,
                                                .right = size.width,
                                                .bottom = size.height});
  GUARD_INIT(app->piranhas, app_deinit, app);
  app->swimmers = swimmers_init(SwimmersOptions{.min_count = PEOPLE_MIN_COUNT,
                                                .max_count = PEOPLE_MAX_COUNT,
                                                .scale = PEOPLE_SCALE,
                                                .left = 0,
                                                .right = size.width,
                                                .water_y = water_top});
  GUARD_INIT(app->swimmers, app_deinit, app);
  app->ocean = ocean_init(OceanOptions{.display = display,
                                       .piranhas = app->piranhas,
                                       .swimmers = app->swimmers,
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
  swimmers_deinit(app->swimmers);
  piranhas_deinit(app->piranhas);
  free(app);
}
