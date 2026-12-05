#pragma once

#include "../base/display.h"

#define SWIMMERS_MAX_COUNT 8

typedef struct Swimmers *SwimmersRef; // opaque: struct is only defined in swimmers.cpp

// Asked for each swimmer who can be bitten (swimmer_get_prey) on every update: `prey` is where he is, in display px.
// Returns whether he was bitten; then he sinks.
typedef bool (*SwimmersBiteHandler)(DisplayRect prey, uint32_t now, void *context);

typedef struct {
  uint8_t min_count; // 0 to SWIMMERS_MAX_COUNT
  uint8_t max_count; // min_count to SWIMMERS_MAX_COUNT, at least 1; the same for a fixed number
  uint8_t scale;     // of each swimmer, 1 to SPRITE_MAX_SCALE (sprite.h); they have to fit between left and right
  int16_t left;      // where they swim along the water, px; they come in and go out at its left and right
  int16_t right;     // exclusive
  int16_t water_y;   // px: the line of the water's surface, which they swim on, half in the water
  int16_t bottom;    // px: those who sink are gone below this, e.g. the display's height
  SwimmersBiteHandler bite_handler; // NULL: nobody is bitten
  void *context;                    // handed to bite_handler
} SwimmersOptions;

// A crowd of people (swimmer.h) that swim along the water's surface, and pass each other. It starts with a random
// number from min_count to max_count, spread out from left to right; every 8 to 20 s one more swims in from the left
// or right, or one swims out, so that there are sometimes more and sometimes fewer, but never fewer than min_count or
// more than max_count, not counting one that's on its way out or sinking. A caveman whom bite_handler says was bitten
// sinks out of sight. Returns NULL if the options aren't valid, the swimmers don't fit or allocation fails. Owned by
// the app (app.h), which hands it to the ocean (ocean.h) to move and draw.
SwimmersRef swimmers_init(SwimmersOptions options);

// Moves them all by `seconds`, asks bite_handler about those who can be bitten, and lets one come or go when it's time.
// `now` is millis(). No drawing. No-op for NULL.
void swimmers_update(SwimmersRef swimmers, uint32_t now, float seconds);

// Draws them all on the display, at `now` (millis()). Draws every time, over what's there, which the caller clears
// first. No-op for NULL.
void swimmers_draw(SwimmersRef swimmers, DisplayRef display, uint32_t now);

void swimmers_deinit(SwimmersRef swimmers);
