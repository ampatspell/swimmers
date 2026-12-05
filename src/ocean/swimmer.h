#pragma once

#include "../base/display.h"

typedef struct Swimmer *SwimmerRef; // opaque: struct is only defined in swimmer.cpp

typedef struct {
  uint8_t scale;    // 1 to SPRITE_MAX_SCALE (sprite.h)
  int16_t left;     // where it swims along the water, px; all of it stays in there, so it has to fit
  int16_t right;    // exclusive
  int16_t water_y;  // px: the line of the water's surface, which the middle of it stays on
  float start_x;    // 0 to 1: how far along it starts; not used when it's arriving
  bool is_arriving; // whether it swims in from outside instead, from the left or right
} SwimmerOptions;

// Someone swimming along the water's surface, half in the water: a caveman or cavewoman of the sprite sheet
// (sprites/generated/caveman.h, cavewoman.h), picked at random. Swims left or right at its own speed and bobs up and
// down a little. It turns at the edges, now and then elsewhere, and when it's about to swim into another of the crowd;
// those arriving or leaving don't turn, so they can overlap. It can arrive from outside and leave again
// (swimmer_leave). Returns NULL if the options aren't valid or allocation fails. Created by the crowd (swimmers.h),
// which owns it.
SwimmerRef swimmer_init(SwimmerOptions options);

// A crowd is everyone who swims together, this one included: they see each other. Call swimmer_steer for all of the
// crowd before swimmer_move, so the order doesn't matter. `now` is millis() and `seconds` the time since the last move.
// No-op for NULL.

// Changes its speed now and then, and turns at the edges, by chance, or for another in its way.
void swimmer_steer(SwimmerRef swimmer, const SwimmerRef *crowd, uint8_t count, uint32_t now, float seconds);

// Moves it by its speed; it stops at the edges.
void swimmer_move(SwimmerRef swimmer, float seconds);

// Sends it out, the nearer way left or right. It doesn't turn back, and is gone once it's all outside
// (swimmer_is_gone). No-op for NULL or if it's leaving already.
void swimmer_leave(SwimmerRef swimmer);

// Whether it has been sent away, gone or not. false for NULL.
bool swimmer_is_leaving(SwimmerRef swimmer);

// Whether it has left: the caller can deinit it. false for NULL.
bool swimmer_is_gone(SwimmerRef swimmer);

// Draws it where it is on the display, with the frame of its animation and its bob at `now` (millis()). Draws every
// time, over what's there, which the caller clears first. No-op for NULL.
void swimmer_draw(SwimmerRef swimmer, DisplayRef display, uint32_t now);

void swimmer_deinit(SwimmerRef swimmer);
