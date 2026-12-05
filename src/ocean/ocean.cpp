#include "ocean.h"
#include "../base/canvas.h"
#include "../base/util.h"

#define UPDATE_MS 33      // between moves
#define MAX_UPDATE_MS 100 // the most time a move makes up for, so fish don't jump after a pause

struct Ocean {
  OceanOptions options;
  CanvasRef canvas;
  uint32_t last_ms; // when the fish moved last
  bool is_dirty;
};

OceanRef ocean_init(OceanOptions options) {
  GUARD_OPTIONS(options.display && options.piranhas, "Ocean needs a display and piranhas");
  int16_t width = options.display->width();
  int16_t height = options.display->height();
  GUARD_OPTIONS(options.water_top >= 0 && options.water_top <= height, "Ocean's water_top must be 0 to %d", height);

  ALLOC_REF(OceanRef, ocean);
  ocean->options = options;
  ocean->canvas = canvas_init(CanvasOptions{.width = width, .height = height});
  GUARD_INIT(ocean->canvas, ocean_deinit, ocean);
  ocean->last_ms = millis();
  ocean->is_dirty = true;
  return ocean;
}

void ocean_update(OceanRef ocean) {
  if (!ocean) {
    return;
  }
  uint32_t now = millis();
  uint32_t elapsed_ms = now - ocean->last_ms;
  if (elapsed_ms < UPDATE_MS) {
    return;
  }
  ocean->last_ms = now;
  piranhas_update(ocean->options.piranhas, now, min(elapsed_ms, (uint32_t)MAX_UPDATE_MS) / 1000.0f);
  ocean->is_dirty = true;
}

void ocean_draw(OceanRef ocean) {
  if (!ocean || !ocean->is_dirty) {
    return;
  }
  ocean->is_dirty = false;

  DisplayRef display = canvas_get_display(ocean->canvas);
  int16_t width = display->width();
  int16_t water_top = ocean->options.water_top;
  display->fillRect(0, 0, width, water_top, ocean->options.sky);
  display->fillRect(0, water_top, width, display->height() - water_top, ocean->options.water);
  piranhas_draw(ocean->options.piranhas, display, ocean->last_ms);
  canvas_draw(ocean->canvas, ocean->options.display, 0, 0);
}

void ocean_deinit(OceanRef ocean) {
  if (!ocean) {
    return;
  }
  canvas_deinit(ocean->canvas);
  free(ocean);
}
