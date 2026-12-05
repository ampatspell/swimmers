#pragma once

#include "../base/display.h"

typedef struct Pterodactyl *PterodactylRef; // opaque: struct is only defined in pterodactyl.cpp

typedef struct {
  uint8_t scale; // 1 to SPRITE_MAX_SCALE (sprite.h)
  int16_t left;  // the area it flies across, px: it comes in at its left or right and goes out at the other side
  int16_t top;   // all of it stays between top and bottom, so it has to fit, with room to glide up and down
  int16_t right; // exclusive
  int16_t bottom;
} PterodactylOptions;

// A pterodactyl (sprites/generated/pterodactyl.h) that flies once across an area at its own speed and height, from
// just outside it on a random side to just outside the other, gliding up and down a little. It doesn't turn. Returns
// NULL if the options aren't valid or allocation fails. Created by the flock (pterodactyls.h), which owns it.
PterodactylRef pterodactyl_init(PterodactylOptions options);

// Moves it by its speed, `seconds` being the time since the last move. No-op for NULL.
void pterodactyl_move(PterodactylRef pterodactyl, float seconds);

// Whether it has flown out of the other side: the caller can deinit it. false for NULL.
bool pterodactyl_is_gone(PterodactylRef pterodactyl);

// Draws it where it is on the display, with the frame of its animation and its glide at `now` (millis()). Draws every
// time, over what's there, which the caller clears first. No-op for NULL.
void pterodactyl_draw(PterodactylRef pterodactyl, DisplayRef display, uint32_t now);

void pterodactyl_deinit(PterodactylRef pterodactyl);
