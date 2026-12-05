#pragma once

#include "../base/display.h"
#include "../sprites/sprite.h"
#include "blood.h"

#define PTERODACTYLS_MAX_COUNT 4

typedef struct Pterodactyls *PterodactylsRef; // opaque: struct is only defined in pterodactyls.cpp

typedef struct {
  uint8_t max_count; // 1 to PTERODACTYLS_MAX_COUNT: how many can be flying at once
  uint8_t scale;     // of each pterodactyl, 1 to SPRITE_MAX_SCALE (sprite.h); they have to fit in the area
  int16_t left;      // the area they fly across, px; they come in and go out at its left and right
  int16_t top;
  int16_t right; // exclusive
  int16_t bottom;
  BloodRef blood; // what what they carry bleeds into; NULL: it doesn't; not owned, must outlive them
} PterodactylsOptions;

// Pterodactyls (pterodactyl.h) that fly over the area from time to time: none at first, then every 10 to 30 s one
// flies in from the left or right and out at the other side, unless max_count of them are flying already. They pass
// each other. Returns NULL if the options aren't valid or allocation fails; whether they fit is only seen when the
// first one comes, which then doesn't. Owned by the app (app.h), which hands it to the ocean (ocean.h) to move and
// draw.
PterodactylsRef pterodactyls_init(PterodactylsOptions options);

// Moves them all by `seconds`, and lets one come when it's time. `now` is millis(). No drawing. No-op for NULL.
void pterodactyls_update(PterodactylsRef pterodactyls, uint32_t now, float seconds);

// Lets each of them go after the nearest of `prey` ahead of it (rects in display px; `count` of them), a little
// (pterodactyl_set_prey). Call before pterodactyls_update. No-op for NULL.
void pterodactyls_set_prey(PterodactylsRef pterodactyls, const DisplayRect *prey, uint8_t count);

// Lets the first of them that isn't carrying anything and whose feet are at the prey (a rect in display px) snatch it
// (pterodactyl_snatch), and carry it off looking like `carried`. Returns whether one did. false for NULL.
bool pterodactyls_snatch(PterodactylsRef pterodactyls, DisplayRect prey, SpriteClip carried);

// Draws them all on the display, at `now` (millis()). Draws every time, over what's there, which the caller clears
// first. No-op for NULL.
void pterodactyls_draw(PterodactylsRef pterodactyls, DisplayRef display, uint32_t now);

void pterodactyls_deinit(PterodactylsRef pterodactyls);
