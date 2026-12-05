#pragma once

#include "../base/display.h"
#include "piranhas.h"
#include "swimmers.h"

typedef struct Ocean *OceanRef; // opaque: struct is only defined in ocean.cpp

typedef struct {
  DisplayRef display;   // not owned; the ocean takes all of it
  PiranhasRef piranhas; // the fish, which swim in the water; not owned, must outlive the ocean
  SwimmersRef swimmers; // the people, who swim on top of the water, over the fish; not owned, must outlive the ocean
  int16_t water_top;    // px from the top of the display, 0 to its height; above it is sky
  uint16_t sky;         // RGB565
  uint16_t water;       // RGB565
} OceanOptions;

// Water from water_top down to the bottom of the display, with sky above it, a school of piranhas (piranhas.h) that
// swims in it and a crowd of people (swimmers.h) that swims on top of it: the ocean moves and draws them, but whoever
// created them gives them the water as their area. Draws
// on a canvas as large as the display first (canvas.h), so it doesn't flicker. Returns NULL if the options aren't valid
// or allocation fails. Owned by the app (app.h).
OceanRef ocean_init(OceanOptions options);

// Moves the fish and the swimmers by the time that has passed, about 30 times a second; no drawing. Call on every loop.
// No-op for NULL.
void ocean_update(OceanRef ocean);

// Draws them if they moved since the last call, which blocks for about 25 ms. No-op for NULL.
void ocean_draw(OceanRef ocean);

void ocean_deinit(OceanRef ocean);
