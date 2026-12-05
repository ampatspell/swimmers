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
#define PTERODACTYL_MAX_COUNT 1        // flying over at once, now and then
#define PTERODACTYL_SCALE 1            // 56 px
#define PTERODACTYL_DIP 16             // px below the water's top that its wings can reach, so it flies higher or lower
#define WATER_TOP 0.4f                 // of the display's height, from the top: fish below, room for pterodactyls above
#define SKY_COLOR RGB565(90, 150, 210) // light blue, above the water

struct App {
  BaseRef base; // not owned
  PiranhasRef piranhas;
  SwimmersRef swimmers;
  PterodactylsRef pterodactyls;
  SurfaceRef surface;
  BloodRef blood;
  OceanRef ocean;
};

// A caveman is bitten if a piranha's mouth is at him; it holds on while he struggles.
static bool prv_bite_handler(DisplayRect prey, uint32_t hold_ms, uint32_t now, void *context) {
  AppRef app = (AppRef)context;
  return piranhas_bite_prey(app->piranhas, prey, hold_ms, now);
}

// A caveman is snatched if a pterodactyl's feet are at him.
static bool prv_snatch_handler(DisplayRect prey, SpriteClip carried, uint32_t now, void *context) {
  AppRef app = (AppRef)context;
  return pterodactyls_snatch(app->pterodactyls, prey, carried);
}

AppRef app_init(AppOptions options) {
  GUARD_OPTIONS(options.base, "App needs a base");
  ALLOC_REF(AppRef, app);
  app->base = options.base;
  DisplayRef display = base_get_display(app->base);
  DisplaySize size = display_get_size(display);
  int16_t water_top = lroundf(size.height * WATER_TOP);
  app->surface = surface_init(SurfaceOptions{.top = water_top});
  GUARD_INIT(app->surface, app_deinit, app);
  app->blood = blood_init(BloodOptions{
      .surface = app->surface,
      .left = 0,
      .right = size.width,
      .bottom = size.height,
      .water = BACKGROUND_COLOR,
  });
  GUARD_INIT(app->blood, app_deinit, app);
  app->piranhas = piranhas_init(PiranhasOptions{.min_count = FISH_MIN_COUNT,
                                                .max_count = FISH_MAX_COUNT,
                                                .scale = FISH_SCALE,
                                                .left = 0,
                                                .top = surface_get_lowest(app->surface), // always in the water
                                                .right = size.width,
                                                .bottom = size.height});
  GUARD_INIT(app->piranhas, app_deinit, app);
  app->swimmers = swimmers_init(SwimmersOptions{.min_count = PEOPLE_MIN_COUNT,
                                                .max_count = PEOPLE_MAX_COUNT,
                                                .scale = PEOPLE_SCALE,
                                                .left = 0,
                                                .right = size.width,
                                                .water_y = water_top,
                                                .surface = app->surface,
                                                .bottom = size.height,
                                                .blood = app->blood,
                                                .handlers = {.bite = prv_bite_handler, .snatch = prv_snatch_handler},
                                                .context = app});
  GUARD_INIT(app->swimmers, app_deinit, app);
  app->pterodactyls = pterodactyls_init(PterodactylsOptions{.max_count = PTERODACTYL_MAX_COUNT,
                                                            .scale = PTERODACTYL_SCALE,
                                                            .left = 0,
                                                            .top = 0,
                                                            .right = size.width,
                                                            .bottom = (int16_t)(water_top + PTERODACTYL_DIP),
                                                            .blood = app->blood});
  GUARD_INIT(app->pterodactyls, app_deinit, app);
  app->ocean = ocean_init(OceanOptions{.display = display,
                                       .piranhas = app->piranhas,
                                       .swimmers = app->swimmers,
                                       .pterodactyls = app->pterodactyls,
                                       .surface = app->surface,
                                       .blood = app->blood,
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
  pterodactyls_deinit(app->pterodactyls);
  swimmers_deinit(app->swimmers);
  piranhas_deinit(app->piranhas);
  blood_deinit(app->blood);
  surface_deinit(app->surface);
  free(app);
}
