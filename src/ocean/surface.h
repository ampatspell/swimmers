#pragma once

#include "../base/display.h"

typedef struct Surface *SurfaceRef; // opaque: struct is only defined in surface.cpp

typedef struct {
  int16_t top; // px from the top of the display: where the water's surface is on average, 0 or more
} SurfaceOptions;

// The water's surface, which isn't still: all of it rises and falls slowly, with the tide and faster with a swell, and
// small waves roll along it. Says where it is at any x and time; keeps no state that changes. Returns NULL if the
// options aren't valid or allocation fails. Owned by the app (app.h), which hands it to the ocean (ocean.h), which
// draws the water by it, and to the swimmers (swimmers.h), who float on it.
SurfaceRef surface_init(SurfaceOptions options);

// Where the surface is at `x` (display px) at `now` (millis()), in px from the top of the display. 0 for NULL.
float surface_get_y(SurfaceRef surface, float x, uint32_t now);

// The highest it ever gets, in px from the top of the display: everything above is always sky. 0 for NULL.
int16_t surface_get_highest(SurfaceRef surface);

// The lowest it ever gets: everything below is always water. 0 for NULL.
int16_t surface_get_lowest(SurfaceRef surface);

void surface_deinit(SurfaceRef surface);
