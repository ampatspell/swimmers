#include "piranhas.h"
#include "../base/util.h"
#include "piranha.h"

#define MIN_CHANGE_MS 5000 // between one fish arriving or leaving and the next
#define MAX_CHANGE_MS 15000

struct Piranhas {
  PiranhasOptions options;
  uint32_t changed_ms;                 // when a fish last arrived or left
  uint32_t change_ms;                  // how long until the next
  uint8_t count;                       // of fish, those on their way out included
  PiranhaRef fish[PIRANHAS_MAX_COUNT]; // the first count of them
  PiranhaRef hunter;                   // one of them that goes after prey; NULL: none yet
};

static PiranhaRef prv_create(PiranhasRef piranhas, bool is_arriving, float start_y) {
  PiranhasOptions *options = &piranhas->options;
  return piranha_init(PiranhaOptions{
      .scale = options->scale,
      .left = options->left,
      .top = options->top,
      .right = options->right,
      .bottom = options->bottom,
      .start_y = start_y,
      .is_arriving = is_arriving,
  });
}

// Now and then one more swims in, or one swims out.
static void prv_change(PiranhasRef piranhas, uint32_t now) {
  if (now - piranhas->changed_ms < piranhas->change_ms) {
    return;
  }
  piranhas->changed_ms = now;
  piranhas->change_ms = random(MIN_CHANGE_MS, MAX_CHANGE_MS);

  uint8_t staying = 0;
  for (int i = 0; i < piranhas->count; i++) {
    staying += !piranha_is_leaving(piranhas->fish[i]);
  }
  bool can_arrive = staying < piranhas->options.max_count && piranhas->count < PIRANHAS_MAX_COUNT;
  bool can_leave = staying > piranhas->options.min_count;
  if (can_arrive && (!can_leave || random(2) == 0)) {
    PiranhaRef fish = prv_create(piranhas, true, 0);
    if (fish) { // without memory, the school stays as it is
      piranhas->fish[piranhas->count++] = fish;
    }
  } else if (can_leave) {
    uint8_t leaving = random(staying); // the how-manyth of those staying
    for (int i = 0; i < piranhas->count; i++) {
      if (!piranha_is_leaving(piranhas->fish[i]) && leaving-- == 0) {
        piranha_leave(piranhas->fish[i]);
        break;
      }
    }
  }
}

// Deinits those that have left, and moves the last fish into their place.
static void prv_remove_gone(PiranhasRef piranhas) {
  for (int i = piranhas->count - 1; i >= 0; i--) {
    if (piranha_is_gone(piranhas->fish[i])) {
      if (piranhas->fish[i] == piranhas->hunter) {
        piranhas->hunter = NULL;
      }
      piranha_deinit(piranhas->fish[i]);
      piranhas->count--;
      piranhas->fish[i] = piranhas->fish[piranhas->count];
      piranhas->fish[piranhas->count] = NULL;
    }
  }
}

PiranhasRef piranhas_init(PiranhasOptions options) {
  GUARD_OPTIONS(options.min_count >= 1 && options.min_count <= options.max_count &&
                    options.max_count <= PIRANHAS_MAX_COUNT,
                "Piranhas need 1 <= min_count <= max_count <= %d", PIRANHAS_MAX_COUNT);

  ALLOC_REF(PiranhasRef, piranhas);
  piranhas->options = options;

  // Spread out from the top to the bottom, so that they don't start on top of each other.
  uint8_t count = random(options.min_count, options.max_count + 1);
  for (int i = 0; i < count; i++) {
    piranhas->fish[i] = prv_create(piranhas, false, (i + 0.5f) / count);
    GUARD_INIT(piranhas->fish[i], piranhas_deinit, piranhas);
    piranhas->count++;
  }
  piranhas->changed_ms = millis();
  piranhas->change_ms = random(MIN_CHANGE_MS, MAX_CHANGE_MS);
  return piranhas;
}

void piranhas_update(PiranhasRef piranhas, uint32_t now, float seconds) {
  if (!piranhas) {
    return;
  }
  // Each step for all of them before the next, so the order doesn't matter.
  uint8_t count = piranhas->count;
  for (int i = 0; i < count; i++) {
    piranha_steer(piranhas->fish[i], piranhas->fish, count, now, seconds);
  }
  for (int i = 0; i < count; i++) {
    piranha_move(piranhas->fish[i], seconds);
  }
  for (int i = 0; i < count; i++) {
    piranha_bite(piranhas->fish[i], piranhas->fish, count, now);
  }
  prv_remove_gone(piranhas);
  prv_change(piranhas, now);
}

void piranhas_set_prey(PiranhasRef piranhas, const DisplayRect *prey, uint8_t count) {
  if (!piranhas) {
    return;
  }
  if (piranhas->hunter && piranha_is_leaving(piranhas->hunter)) {
    piranha_set_prey(piranhas->hunter, NULL, 0);
    piranhas->hunter = NULL;
  }
  if (!piranhas->hunter) {
    uint8_t staying = 0;
    for (int i = 0; i < piranhas->count; i++) {
      staying += !piranha_is_leaving(piranhas->fish[i]);
    }
    uint8_t hunter = staying ? random(staying) : 0; // the how-manyth of those staying
    for (int i = 0; staying && i < piranhas->count; i++) {
      if (!piranha_is_leaving(piranhas->fish[i]) && hunter-- == 0) {
        piranhas->hunter = piranhas->fish[i];
        break;
      }
    }
  }
  piranha_set_prey(piranhas->hunter, prey, count);
}

bool piranhas_bite_prey(PiranhasRef piranhas, DisplayRect prey, uint32_t hold_ms, uint32_t now) {
  if (!piranhas) {
    return false;
  }
  for (int i = 0; i < piranhas->count; i++) {
    if (piranha_bite_prey(piranhas->fish[i], prey, hold_ms, now)) {
      return true;
    }
  }
  return false;
}

void piranhas_draw(PiranhasRef piranhas, DisplayRef display, uint32_t now) {
  if (!piranhas) {
    return;
  }
  for (int i = 0; i < piranhas->count; i++) {
    piranha_draw(piranhas->fish[i], display, now);
  }
}

void piranhas_deinit(PiranhasRef piranhas) {
  if (!piranhas) {
    return;
  }
  for (int i = PIRANHAS_MAX_COUNT - 1; i >= 0; i--) {
    piranha_deinit(piranhas->fish[i]);
  }
  free(piranhas);
}
