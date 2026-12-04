#pragma once

#include "fishes.h"

#define TANK_MAX_FISH 24

typedef struct Tank *TankRef; // opaque: struct is only defined in tank.cpp

typedef struct {
  FishesRef fishes;    // not owned, must outlive the tank
  DisplayRef display;  // not owned; the tank takes all of it
  uint8_t count;       // of fish, 1 to TANK_MAX_FISH
  uint8_t scale;       // of the fish, 1 to FISHES_MAX_SCALE, see fishes_draw; they have to fit on the display
  uint16_t background; // RGB565
} TankOptions;

// Fish that swim around on the display, each at its own speed. They turn at the edges and now and then elsewhere, and
// steer a little away from each other, mostly up or down: they can still overlap. Now and then one bites at
// another that's right in front of it, which does nothing to the other; a fish that's alone bites at nothing. Draws on
// a canvas as large as the display first (canvas.h), so it doesn't flicker. Returns NULL if the options aren't valid or
// allocation fails. Owned by the app (app.h).
TankRef tank_init(TankOptions options);

// Moves the fish by the time that has passed, about 30 times a second; no drawing. Call on every loop. No-op for NULL.
void tank_update(TankRef tank);

// Draws the fish if they moved since the last call, which blocks for about 25 ms. No-op for NULL.
void tank_draw(TankRef tank);

void tank_deinit(TankRef tank);
