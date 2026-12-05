#pragma once

#include "../base/display.h"

#define PIRANHAS_MAX_COUNT 24

typedef struct Piranhas *PiranhasRef; // opaque: struct is only defined in piranhas.cpp

typedef struct {
  uint8_t min_count; // 1 to PIRANHAS_MAX_COUNT
  uint8_t max_count; // min_count to PIRANHAS_MAX_COUNT; the same for a fixed number
  uint8_t scale;     // of each fish, 1 to SPRITE_MAX_SCALE (sprite.h); they have to fit in the area
  int16_t left;      // the area they swim in, px; they come in and go out at its left and right
  int16_t top;
  int16_t right; // exclusive
  int16_t bottom;
} PiranhasOptions;

// A school of piranhas (piranha.h) that swim around in an area and see each other. It starts with a random number from
// min_count to max_count, spread out from the top to the bottom; every 5 to 15 s one more swims in from the left or
// right, or one swims out, so that there are sometimes more and sometimes fewer, but never fewer than min_count or more
// than max_count, not counting one that's on its way out. Returns NULL if the options aren't valid, the fish don't fit
// or allocation fails. Owned by the app (app.h), which hands it to the ocean (ocean.h) to move and draw.
PiranhasRef piranhas_init(PiranhasOptions options);

// Moves them all by `seconds`, and lets one come or go when it's time. `now` is millis(). No drawing. No-op for NULL.
void piranhas_update(PiranhasRef piranhas, uint32_t now, float seconds);

// Lets the first of them whose mouth is at the prey (a rect in display px) bite it and hold on for `hold_ms`
// (piranha_bite_prey). Returns whether one did. false for NULL.
bool piranhas_bite_prey(PiranhasRef piranhas, DisplayRect prey, uint32_t hold_ms, uint32_t now);

// Lets one of them, the hunter, go after the nearest of `prey` (rects in display px; `count` of them), a little
// (piranha_set_prey). Another becomes the hunter when it leaves. Call before piranhas_update. No-op for NULL.
void piranhas_set_prey(PiranhasRef piranhas, const DisplayRect *prey, uint8_t count);

// Draws them all on the display, with their animations at `now` (millis()). Draws every time, over what's there, which
// the caller clears first. No-op for NULL.
void piranhas_draw(PiranhasRef piranhas, DisplayRef display, uint32_t now);

void piranhas_deinit(PiranhasRef piranhas);
