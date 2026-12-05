#pragma once

#include "../base/display.h"
#include "../sprites/sprite.h"
#include "blood.h"

#define PTERODACTYL_REACH 0.05f // in pterodactyl sizes, around prey (pterodactyl_snatch)

typedef struct Pterodactyl *PterodactylRef; // opaque: struct is only defined in pterodactyl.cpp

typedef struct {
  uint8_t scale; // 1 to SPRITE_MAX_SCALE (sprite.h)
  int16_t left;  // the area it flies across, px: it comes in at its left or right and goes out at the other side
  int16_t top;   // all of it stays between top and bottom, so it has to fit, with room to glide up and down
  int16_t right; // exclusive
  int16_t bottom;
  BloodRef blood; // what what it carries bleeds into; NULL: it doesn't; not owned
} PterodactylOptions;

// A pterodactyl (sprites/generated/pterodactyl.h) that flies once across an area at its own speed and height, from
// just outside it on a random side to just outside the other, gliding up and down a little. It doesn't turn. It can
// snatch prey on its way (pterodactyl_snatch) and carry it off, climbing a little, dripping blood. Returns NULL if the
// options aren't valid or allocation fails. Created by the flock (pterodactyls.h), which owns it.
PterodactylRef pterodactyl_init(PterodactylOptions options);

// Moves it by its speed, `seconds` being the time since the last move, and lets what it carries bleed. `now` is
// millis(). No-op for NULL.
void pterodactyl_move(PterodactylRef pterodactyl, uint32_t now, float seconds);

// Lets it go after the nearest of `prey` ahead of it (rects in display px; `count` of them), a little: it flies up or
// down toward where its feet would meet it, as far as its area lets it. 0 or NULL, or with prey already: it keeps its
// height. The prey is kept until the next call. No-op for NULL.
void pterodactyl_set_prey(PterodactylRef pterodactyl, const DisplayRect *prey, uint8_t count);

// Snatches prey, if it isn't carrying any yet and its feet are at it: within PTERODACTYL_REACH of the rect, in display
// px. From then on it draws `carried` hanging below it, until it's gone. Returns whether it did. false for NULL.
bool pterodactyl_snatch(PterodactylRef pterodactyl, DisplayRect prey, SpriteClip carried);

// Whether it has flown out of the other side: the caller can deinit it. false for NULL.
bool pterodactyl_is_gone(PterodactylRef pterodactyl);

// Draws it, and what it carries, where it is on the display, with the frame of its animation and its glide at `now`
// (millis()). Draws every time, over what's there, which the caller clears first. No-op for NULL.
void pterodactyl_draw(PterodactylRef pterodactyl, DisplayRef display, uint32_t now);

void pterodactyl_deinit(PterodactylRef pterodactyl);
