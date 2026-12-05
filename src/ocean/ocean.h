#pragma once

#include "../base/display.h"
#include "blood.h"
#include "piranhas.h"
#include "pterodactyls.h"
#include "surface.h"
#include "swimmers.h"

typedef struct Ocean *OceanRef; // opaque: struct is only defined in ocean.cpp

typedef struct {
  DisplayRef display;           // not owned; the ocean takes all of it
  PiranhasRef piranhas;         // the fish, which swim in the water; not owned, must outlive the ocean
  SwimmersRef swimmers;         // the people, who swim on top of the water, over the fish; not owned, must outlive the ocean
  PterodactylsRef pterodactyls; // which fly over now and then, over everyone; not owned, must outlive the ocean
  SurfaceRef surface;           // where the water starts, with sky above; not owned, must outlive the ocean
  BloodRef blood;               // that the bitten and snatched bleed, over the fish and swimmers; not owned, must outlive the ocean
  uint16_t sky;                 // RGB565
  uint16_t water;               // RGB565
} OceanOptions;

// Water from its surface (surface.h), which rises and falls, down to the bottom of the display, with sky above it, a
// school of piranhas (piranhas.h) that swims in it, a crowd of people (swimmers.h) that swims on top of it and
// pterodactyls (pterodactyls.h) that fly over it, and the blood (blood.h) of those who are caught: the ocean moves and
// draws them, but whoever created them gives them
// their areas. Draws on a canvas as large as the display first (canvas.h), so it doesn't flicker. Returns NULL if the
// options aren't valid or allocation fails. Owned by the app (app.h).
OceanRef ocean_init(OceanOptions options);

// Moves the fish, the swimmers, the pterodactyls and the blood by the time that has passed, about 30 times a second; no
// drawing. Call on every loop. No-op for NULL.
void ocean_update(OceanRef ocean);

// Draws them if they moved since the last call, which blocks for about 25 ms. No-op for NULL.
void ocean_draw(OceanRef ocean);

// Sends what it drew last over the serial log as a screenshot (canvas_send in canvas.h). No-op for NULL.
void ocean_send(OceanRef ocean);

void ocean_deinit(OceanRef ocean);
