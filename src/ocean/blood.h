#pragma once

#include "../base/display.h"
#include "../base/point.h"
#include "surface.h"

#define BLOOD_MAX_DROPS 384 // flying or spreading at once; a new one takes the place of the oldest

typedef struct Blood *BloodRef; // opaque: struct is only defined in blood.cpp

typedef struct {
  SurfaceRef surface; // where the water starts: drops fly above it and spread out in it; not owned, must outlive it
  int16_t left;       // px: drops that leave left, right or bottom are gone
  int16_t right;      // exclusive
  int16_t bottom;
  uint16_t water; // RGB565: the water's color, which blood in it fades into
} BloodOptions;

typedef struct {
  Point position; // where it comes from, display px
  Point velocity; // px a second, of whatever it comes from, which every drop keeps, e.g. a pterodactyl flying on
  uint8_t count;  // drops
  float speed;    // px a second: the most a drop is flung out with
  bool is_up;     // only upwards, in a fountain; else every way
} BloodSpurt;

// Blood: drops that fly through the air, fall into the water and spread out in it as red clouds, which fade into the
// water and are gone after a few seconds. Drops that start in the water spread out at once. Returns NULL if the options
// aren't valid or allocation fails. Owned by the app (app.h), which hands it to the swimmers (swimmers.h) and the
// pterodactyls (pterodactyls.h), who bleed into it, and to the ocean (ocean.h), which moves and draws it.
BloodRef blood_init(BloodOptions options);

// Flings out drops. No-op for NULL.
void blood_spurt(BloodRef blood, BloodSpurt spurt);

// Moves the drops by `seconds`, at `now` (millis()). No drawing. No-op for NULL.
void blood_update(BloodRef blood, uint32_t now, float seconds);

// Draws them all on the display. Draws every time, over what's there. No-op for NULL.
void blood_draw(BloodRef blood, DisplayRef display);

void blood_deinit(BloodRef blood);
