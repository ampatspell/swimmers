#pragma once

#include "../base/display.h"
#include "../sprites/sprite.h"
#include "blood.h"
#include "surface.h"

#define SWIMMER_STRUGGLE_MS 3000 // how long a bitten caveman struggles in place before he sinks (swimmer_sink)

typedef struct Swimmer *SwimmerRef; // opaque: struct is only defined in swimmer.cpp

typedef struct {
  uint8_t scale;      // 1 to SPRITE_MAX_SCALE (sprite.h)
  int16_t left;       // where it swims along the water, px; all of it stays in there, so it has to fit
  int16_t right;      // exclusive
  int16_t water_y;    // px: the line of the water's surface, which the middle of it stays on
  SurfaceRef surface; // if not NULL, it floats on it instead, rising and falling around water_y; not owned
  int16_t bottom;     // px: one that sinks is gone once all of it is below this, e.g. the display's height
  float start_x;      // 0 to 1: how far along it starts; not used when it's arriving
  bool is_arriving;   // whether it swims in from outside instead, from the left or right
  bool is_from_right; // when it's arriving: from the right instead of the left
  BloodRef blood;     // what he bleeds into when he's bitten or snatched; NULL: he doesn't; not owned
} SwimmerOptions;

// Someone swimming along the water's surface, half in the water: a caveman or cavewoman of the sprite sheet
// (sprites/generated/caveman.h, cavewoman.h), picked at random. Swims left or right at its own speed and bobs up and
// down a little. It turns at the edges and now and then elsewhere, and passes others in front of or behind them. It can
// arrive from outside and leave again (swimmer_leave). A caveman, but not a cavewoman, is prey
// (swimmer_get_prey): bitten from below he sinks, snatched from above he's carried off. Returns NULL if the options
// aren't valid or allocation fails. Created by the crowd (swimmers.h), which owns it.
SwimmerRef swimmer_init(SwimmerOptions options);

// Floats on the surface, changes its speed now and then, and turns at the edges or by chance. `now` is millis() and
// `seconds` the time since the last move. Call before swimmer_move. No-op for NULL.
void swimmer_steer(SwimmerRef swimmer, uint32_t now, float seconds);

// Moves it by its speed, or sinks it; it stops at the edges. No-op for NULL.
void swimmer_move(SwimmerRef swimmer, float seconds);

// Sends it out, the nearer way left or right. It doesn't turn back, and is gone once it's all outside
// (swimmer_is_gone). No-op for NULL or if it's leaving already.
void swimmer_leave(SwimmerRef swimmer);

// Whether he can be bitten or snatched, and where: all of his frame, in display px. Only a caveman who isn't sinking or
// snatched yet is, and only while all of him is in his area (left to right), not partly outside on his way in or out.
// false for NULL.
bool swimmer_get_prey(SwimmerRef swimmer, DisplayRect *prey);

// How he looks when he's carried off: panicking, at his scale. A clip without a sheet for NULL or one who isn't prey.
SpriteClip swimmer_get_carried(SwimmerRef swimmer);

// Takes him out of the water, in a burst of blood: whoever snatched him draws him from now on (swimmer_get_carried),
// and he's gone at once (swimmer_is_gone). No-op for NULL or one who isn't prey.
void swimmer_snatch(SwimmerRef swimmer);

// Stops him where he is, in a burst of blood: he struggles, panicking, shaking and spurting blood, for
// SWIMMER_STRUGGLE_MS, and then sinks, panicking and from halfway down still, straight down to below `bottom`, leaving
// a trail of blood, where he's gone (swimmer_is_gone). No-op for NULL or one that can't be bitten (swimmer_get_prey).
void swimmer_sink(SwimmerRef swimmer);

// Where all of its frame is, in display px, as it swims along: without its bob, rise or sinking. {0} for NULL.
DisplayRect swimmer_get_frame(SwimmerRef swimmer);

// Whether it has been sent away, is sinking or was snatched, gone or not: it won't stay. false for NULL.
bool swimmer_is_leaving(SwimmerRef swimmer);

// Whether it has left, sunk or been snatched: the caller can deinit it. false for NULL.
bool swimmer_is_gone(SwimmerRef swimmer);

// Draws it where it is on the display, with the frame of its animation and its bob at `now` (millis()). Draws every
// time, over what's there, which the caller clears first. No-op for NULL.
void swimmer_draw(SwimmerRef swimmer, DisplayRef display, uint32_t now);

void swimmer_deinit(SwimmerRef swimmer);
