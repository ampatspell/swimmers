#include "surface.h"
#include "../base/util.h"

// The whole surface rises and falls slowly, by two tides out of step, so it doesn't repeat in an obvious way.
#define TIDE_HEIGHT 6.0f // px up and down, both tides at their highest together
#define TIDE_MS 23000    // for once up and down
#define TIDE_2_MS 37000  // the other one

// And faster, a little.
#define SWELL_HEIGHT 3.0f // px up and down
#define SWELL_MS 7000     // for once up and down

// Waves roll along it, two of them, so it doesn't look too regular. Their crests are pointed and troughs round.
#define WAVE_HEIGHT 1.2f    // px up and down
#define WAVE_LENGTH 30.0f   // px from crest to crest
#define WAVE_MS 2200        // for a crest to move one wave length, to the right
#define RIPPLE_HEIGHT 0.7f  // px up and down
#define RIPPLE_LENGTH 13.0f // px
#define RIPPLE_MS 1300      // to the left

struct Surface {
  int16_t top;
};

// A sine of `ms` that repeats every `period_ms`, -1 to 1, shifted by `phase` periods.
static float prv_wave(uint32_t ms, uint32_t period_ms, float phase) {
  return sinf(2 * PI * ((float)(ms % period_ms) / period_ms + phase));
}

// A wave of `ms` that repeats every `period_ms`, shifted by `phase` periods: -1 at its pointed crest, up, to 1 at
// its round trough.
static float prv_pointed_wave(uint32_t ms, uint32_t period_ms, float phase) {
  float trough = fabsf(sinf(PI * ((float)(ms % period_ms) / period_ms + phase))); // 0 at the crest, 1 at the trough
  return 2 * trough - 1;
}

SurfaceRef surface_init(SurfaceOptions options) {
  GUARD_OPTIONS(options.top >= 0, "Surface's top must be 0 or more");
  ALLOC_REF(SurfaceRef, surface);
  surface->top = options.top;
  return surface;
}

float surface_get_y(SurfaceRef surface, float x, uint32_t now) {
  if (!surface) {
    return 0;
  }
  float tide = (prv_wave(now, TIDE_MS, 0) + prv_wave(now, TIDE_2_MS, 0.25f)) / 2 * TIDE_HEIGHT;
  float swell = prv_wave(now, SWELL_MS, 0) * SWELL_HEIGHT;
  float wave = prv_pointed_wave(now, WAVE_MS, -x / WAVE_LENGTH) * WAVE_HEIGHT;
  float ripple = prv_pointed_wave(now, RIPPLE_MS, x / RIPPLE_LENGTH) * RIPPLE_HEIGHT;
  return surface->top + tide + swell + wave + ripple;
}

int16_t surface_get_highest(SurfaceRef surface) {
  if (!surface) {
    return 0;
  }
  return (int16_t)floorf(surface->top - TIDE_HEIGHT - SWELL_HEIGHT - WAVE_HEIGHT - RIPPLE_HEIGHT);
}

int16_t surface_get_lowest(SurfaceRef surface) {
  if (!surface) {
    return 0;
  }
  return (int16_t)ceilf(surface->top + TIDE_HEIGHT + SWELL_HEIGHT + WAVE_HEIGHT + RIPPLE_HEIGHT);
}

void surface_deinit(SurfaceRef surface) {
  if (!surface) {
    return;
  }
  free(surface);
}
