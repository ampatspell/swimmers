#pragma once

#include "../base/display.h"

// The types of the generated sprites (generated/<kind>.h, written by tools/sprites/sprites.py), and how to draw them.
// Each kind has an enum of its animations, and a SpriteSheet for each of its variants. Sideways animations face right.

#define SPRITE_MAX_SCALE 8

// The frames of an animation, in a SpriteSheet's frames.
typedef struct {
  uint16_t first; // index of the first frame
  uint16_t count; // frames, at least 1
} SpriteAnimation;

typedef struct {
  uint16_t width; // px, of every frame
  uint16_t height;
  const uint16_t *palette;           // RGB565, by palette index; 0 is transparent
  const SpriteAnimation *animations; // by the kind's animation enum
  uint8_t animation_count;           // in animations
  const uint8_t *frames;             // one palette index a pixel, row by row from the top left, frame after frame
} SpriteSheet;

// A sprite's look, wherever it is: a sheet, one of its animations and a scale, e.g. to hand to whoever draws it.
typedef struct {
  const SpriteSheet *sheet; // NULL for nothing; not owned
  uint8_t animation;        // of the sheet's kind
  uint8_t scale;            // 1 to SPRITE_MAX_SCALE
} SpriteClip;

typedef struct {
  DisplayRef display;       // what to draw on
  const SpriteSheet *sheet; // which sprite, e.g. &caveman_red_sheet; not owned
  int16_t x;                // of the top left corner, px
  int16_t y;
  uint8_t animation; // of the sheet's kind, e.g. CAVEMAN_ANIMATION_WALK
  uint32_t frame;    // of the animation; goes round, so a counter that only goes up will do
  uint8_t scale;     // 1 to SPRITE_MAX_SCALE: the sprite is its width and height times this, in px
  bool is_flipped;   // mirrored left to right, so that sideways animations face left
} SpriteDrawOptions;

// Draws a frame of a sprite straight to options.display; what's outside the display is cut off. Leaves what's around
// the sprite, and under its transparent pixels, as it is, so sprites can overlap, but the last frame has to be cleared
// first: draw on a canvas (canvas.h) to avoid flicker. Keeps nothing: the caller decides where a sprite is and which
// frame it shows. Draws nothing without a display or sheet, or if the animation or scale isn't valid.
void sprite_draw(SpriteDrawOptions options);

// The width or height of a sheet's frames at a scale, in px. 0 for NULL.
int16_t sprite_get_width(const SpriteSheet *sheet, uint8_t scale);
int16_t sprite_get_height(const SpriteSheet *sheet, uint8_t scale);
