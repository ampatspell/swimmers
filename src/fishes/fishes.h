#pragma once

#include "../base/display.h"
#include "generated/piranha_32x32.h" // FishAnimation

#define FISHES_MAX_SCALE 8
#define FISHES_FRAME_COUNT PIRANHA_32X32_FRAME_COUNT // in every animation

typedef struct Fishes *FishesRef; // opaque: struct is only defined in fishes.cpp

typedef struct {
  DisplayRef display; // what to draw on
  int16_t x;          // of the top left corner, px
  int16_t y;
  FishAnimation animation;
  uint32_t frame; // of the animation; goes round, so a counter that only goes up will do
  uint8_t scale;  // 1 to FISHES_MAX_SCALE: the sprite is 32 px times this wide and high
  bool is_right;  // whether the fish faces right instead of left
} FishesDrawOptions;

// Draws the piranha's sprites (generated/piranha_32x32.h): it swims and bites, in 4 frames each. It keeps no positions
// or time: the caller decides where a fish is and which frame it shows. Returns NULL if allocation fails. Owned by the
// app (app.h).
FishesRef fishes_init(void);

// Draws a sprite straight to options.display; what's outside the display is cut off. Leaves what's around the fish as
// it is, so fish can overlap, but the last frame has to be cleared first: draw on a canvas (canvas.h) to avoid flicker.
// Draws nothing for NULL, without a display, or if the animation or scale isn't valid.
void fishes_draw(FishesRef fishes, FishesDrawOptions options);

// The width and height of a sprite at a scale, in px. 0 for NULL.
int16_t fishes_get_size(FishesRef fishes, uint8_t scale);

void fishes_deinit(FishesRef fishes);
