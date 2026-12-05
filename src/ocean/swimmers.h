#pragma once

#include "../base/display.h"

#define SWIMMERS_MAX_COUNT 8

typedef struct Swimmers *SwimmersRef; // opaque: struct is only defined in swimmers.cpp

typedef struct {
  uint8_t min_count; // 0 to SWIMMERS_MAX_COUNT
  uint8_t max_count; // min_count to SWIMMERS_MAX_COUNT, at least 1; the same for a fixed number
  uint8_t scale;     // of each swimmer, 1 to SPRITE_MAX_SCALE (sprite.h); they have to fit between left and right
  int16_t left;      // where they swim along the water, px; they come in and go out at its left and right
  int16_t right;     // exclusive
  int16_t water_y;   // px: the line of the water's surface, which they swim on, half in the water
} SwimmersOptions;

// A crowd of people (swimmer.h) that swim along the water's surface and see each other. It starts with a random number
// from min_count to max_count, spread out from left to right; every 8 to 20 s one more swims in from the left or
// right, or one swims out, so that there are sometimes more and sometimes fewer, but never fewer than min_count or more
// than max_count, not counting one that's on its way out. Returns NULL if the options aren't valid, the swimmers don't
// fit or allocation fails. Owned by the app (app.h), which hands it to the ocean (ocean.h) to move and draw.
SwimmersRef swimmers_init(SwimmersOptions options);

// Moves them all by `seconds`, and lets one come or go when it's time. `now` is millis(). No drawing. No-op for NULL.
void swimmers_update(SwimmersRef swimmers, uint32_t now, float seconds);

// Draws them all on the display, at `now` (millis()). Draws every time, over what's there, which the caller clears
// first. No-op for NULL.
void swimmers_draw(SwimmersRef swimmers, DisplayRef display, uint32_t now);

void swimmers_deinit(SwimmersRef swimmers);
