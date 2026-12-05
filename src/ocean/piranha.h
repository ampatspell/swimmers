#pragma once

#include "../base/display.h"

#define PIRANHA_REACH 0.25f // in fish sizes, around prey (piranha_bite_prey)

typedef struct Piranha *PiranhaRef; // opaque: struct is only defined in piranha.cpp

typedef struct {
  uint8_t scale; // 1 to SPRITE_MAX_SCALE (sprite.h)
  int16_t left;  // the area it swims in, px; all of the fish stays in it, so it has to fit
  int16_t top;
  int16_t right; // exclusive
  int16_t bottom;
  float start_y;    // 0 to 1: how far down the area it starts, at a random x; not used when it's arriving
  bool is_arriving; // whether it swims in from outside the area instead, from the left or right at a random height
} PiranhaOptions;

// A piranha (sprites/generated/piranha.h) that swims around in an area at its own speed. It turns at the edges and now
// and then elsewhere, and steers a little away from the others of its school, mostly up or down: they can still
// overlap. Now and then it bites at another that's right in front of it, which does nothing to the other; one that's
// alone bites at nothing. It can arrive from outside the area and leave it again (piranha_leave). Returns NULL if the
// options aren't valid or allocation fails. Created by the school (piranhas.h), which owns it.
PiranhaRef piranha_init(PiranhaOptions options);

// A school is every piranha that swims together, this one included: they see each other. Call each step for all of the
// school before the next step, so the order doesn't matter: piranha_steer, piranha_move, then piranha_bite. `now` is
// millis() and `seconds` the time since the last move. No-op for NULL.

// Changes its mind now and then, turns at the edges and changes its speed, with the others around it. Lets go of prey
// it held long enough.
void piranha_steer(PiranhaRef piranha, const PiranhaRef *school, uint8_t count, uint32_t now, float seconds);

// Moves it by its speed; it stops at the edges.
void piranha_move(PiranhaRef piranha, float seconds);

// Starts and ends bites.
void piranha_bite(PiranhaRef piranha, const PiranhaRef *school, uint8_t count, uint32_t now);

// Bites at prey of another kind, if its mouth is at it: within PIRANHA_REACH of the rect, which is in display px.
// Starts the bite and returns true, or returns true already if it's biting. With a `hold_ms` it then holds on: it closes
// in until its mouth is a little into the prey (HOLD_* in piranha.cpp) and stays there, biting, for that long, and swims
// on after. false for NULL, if the prey is out of reach or if it's
// holding on to other prey already.
bool piranha_bite_prey(PiranhaRef piranha, DisplayRect prey, uint32_t hold_ms, uint32_t now);

// Lets it go after the nearest of `prey` (rects in display px; `count` of them), a little: it turns toward it more
// often than not when it changes its mind, and swims up or down toward it. 0 or NULL: it swims as it likes. The prey
// is kept until the next call. No-op for NULL.
void piranha_set_prey(PiranhaRef piranha, const DisplayRect *prey, uint8_t count);

// Sends it out of the area, the nearer way left or right. It doesn't turn back, and is gone once it's all outside
// (piranha_is_gone). No-op for NULL or if it's leaving already.
void piranha_leave(PiranhaRef piranha);

// Whether it has been sent away, gone or not. false for NULL.
bool piranha_is_leaving(PiranhaRef piranha);

// Whether it has left the area: the caller can deinit it. false for NULL.
bool piranha_is_gone(PiranhaRef piranha);

// Draws it where it is on the display, with the frame of its animation at `now` (millis()). Draws every time, over
// what's there, which the caller clears first. No-op for NULL.
void piranha_draw(PiranhaRef piranha, DisplayRef display, uint32_t now);

void piranha_deinit(PiranhaRef piranha);
