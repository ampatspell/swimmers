#include "ocean.h"
#include "../base/canvas.h"
#include "../base/util.h"

#define UPDATE_MS 33      // between moves
#define MAX_UPDATE_MS 100 // the most time a move makes up for, so nobody jumps after a pause

struct Ocean {
  OceanOptions options;
  CanvasRef canvas;
  uint32_t last_ms; // when they all moved last
  bool is_dirty;
};

// Sky above the surface and water below it, column by column where the surface moves.
static void prv_draw_water(OceanRef ocean, DisplayRef display, DisplaySize size) {
  SurfaceRef surface = ocean->options.surface;
  int16_t highest = constrain(surface_get_highest(surface), 0, size.height);
  int16_t lowest = constrain(surface_get_lowest(surface), highest, size.height);
  display->fillRect(0, 0, size.width, highest, ocean->options.sky);
  display->fillRect(0, lowest, size.width, size.height - lowest, ocean->options.water);
  for (int16_t x = 0; x < size.width; x++) {
    int16_t y = constrain((int16_t)lroundf(surface_get_y(surface, x + 0.5f, ocean->last_ms)), highest, lowest);
    if (y > highest) {
      display->drawFastVLine(x, highest, y - highest, ocean->options.sky);
    }
    if (lowest > y) {
      display->drawFastVLine(x, y, lowest - y, ocean->options.water);
    }
  }
}

OceanRef ocean_init(OceanOptions options) {
  GUARD_OPTIONS(options.display && options.piranhas && options.swimmers && options.pterodactyls && options.surface && options.blood,
                "Ocean needs a display, piranhas, swimmers, pterodactyls, a surface and blood");
  DisplaySize size = display_get_size(options.display);

  ALLOC_REF(OceanRef, ocean);
  ocean->options = options;
  ocean->canvas = canvas_init(CanvasOptions{
      .width = size.width,
      .height = size.height,
  });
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
  float seconds = min(elapsed_ms, (uint32_t)MAX_UPDATE_MS) / 1000.0f;
  piranhas_update(ocean->options.piranhas, now, seconds);
  swimmers_update(ocean->options.swimmers, now, seconds);
  pterodactyls_update(ocean->options.pterodactyls, now, seconds);
  blood_update(ocean->options.blood, now, seconds);
  ocean->is_dirty = true;
}

void ocean_draw(OceanRef ocean) {
  if (!ocean || !ocean->is_dirty) {
    return;
  }
  ocean->is_dirty = false;

  DisplayRef display = canvas_get_display(ocean->canvas);
  DisplaySize size = display_get_size(display);
  prv_draw_water(ocean, display, size);
  piranhas_draw(ocean->options.piranhas, display, ocean->last_ms);
  swimmers_draw(ocean->options.swimmers, display, ocean->last_ms);
  blood_draw(ocean->options.blood, display);
  pterodactyls_draw(ocean->options.pterodactyls, display, ocean->last_ms);
  canvas_draw(ocean->canvas, ocean->options.display, 0, 0);
}

void ocean_send(OceanRef ocean) {
  if (!ocean) {
    return;
  }
  canvas_send(ocean->canvas);
}

void ocean_deinit(OceanRef ocean) {
  if (!ocean) {
    return;
  }
  canvas_deinit(ocean->canvas);
  free(ocean);
}
