#pragma once

#include "../base/display.h"
#include "../sprites/sprite.h"
#include "blood.h"
#include "surface.h"

#define SWIMMERS_MAX_COUNT 8

typedef struct Swimmers *SwimmersRef; // opaque: struct is only defined in swimmers.cpp

// Asked on every update about each swimmer who's prey (swimmer_get_prey): `prey` is where he is, in display px. Any may
// be NULL. bite is asked first.
typedef struct {
  // Returns whether he was bitten from below; then he struggles in place for `hold_ms`, which the biter holds on to
  // him, and sinks.
  bool (*bite)(DisplayRect prey, uint32_t hold_ms, uint32_t now, void *context);
  // Returns whether he was snatched from above; then he's gone from the crowd, and whoever snatched him draws him, the
  // way `carried` says.
  bool (*snatch)(DisplayRect prey, SpriteClip carried, uint32_t now, void *context);
} SwimmersHandlers;

typedef struct {
  uint8_t min_count;         // 0 to SWIMMERS_MAX_COUNT
  uint8_t max_count;         // min_count to SWIMMERS_MAX_COUNT, at least 1; the same for a fixed number
  uint8_t scale;             // of each swimmer, 1 to SPRITE_MAX_SCALE (sprite.h); they have to fit between left and right
  int16_t left;              // where they swim along the water, px; they come in and go out at its left and right
  int16_t right;             // exclusive
  int16_t water_y;           // px: the line of the water's surface, which they swim on, half in the water
  SurfaceRef surface;        // if not NULL, they float on it instead, around water_y; not owned, must outlive them
  int16_t bottom;            // px: those who sink are gone below this, e.g. the display's height
  BloodRef blood;            // what the bitten and snatched bleed into; NULL: they don't; not owned, must outlive them
  SwimmersHandlers handlers; // what happens to prey; all NULL: nothing
  void *context;             // handed to the handlers
} SwimmersOptions;

// A crowd of people (swimmer.h) that swim along the water's surface, and pass each other. It starts with a random
// number from min_count to max_count, spread out from left to right; every 8 to 20 s one more swims in from the left
// or right, or one swims out, so that there are sometimes more and sometimes fewer, but never fewer than min_count or
// more than max_count, not counting one that's on its way out or sinking. A caveman whom the handlers say was bitten
// struggles a while, bleeding, and sinks out of sight; one who was snatched is gone at once, in a burst of blood.
// Returns NULL if the options aren't valid, the swimmers don't fit or allocation fails. Owned by the app (app.h), which
// hands it to the ocean (ocean.h) to move and draw.
SwimmersRef swimmers_init(SwimmersOptions options);

// Moves them all by `seconds`, asks the handlers about prey, and lets one come or go when it's time.
// `now` is millis(). No drawing. No-op for NULL.
void swimmers_update(SwimmersRef swimmers, uint32_t now, float seconds);

// Fills `prey` with where each swimmer who's prey is (swimmer_get_prey), in display px, up to max_count of them, so
// that hunters can go after them. Returns how many. 0 for NULL.
uint8_t swimmers_get_prey(SwimmersRef swimmers, DisplayRect *prey, uint8_t max_count);

// Draws them all on the display, at `now` (millis()). Draws every time, over what's there, which the caller clears
// first. No-op for NULL.
void swimmers_draw(SwimmersRef swimmers, DisplayRef display, uint32_t now);

void swimmers_deinit(SwimmersRef swimmers);
