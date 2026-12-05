#include "pterodactyls.h"
#include "../base/util.h"
#include "pterodactyl.h"

#define MIN_ARRIVAL_MS 10000 // between one pterodactyl flying in and the next
#define MAX_ARRIVAL_MS 30000

struct Pterodactyls {
  PterodactylsOptions options;
  uint32_t arrived_ms;                          // when one last flew in, or was due to
  uint32_t arrival_ms;                          // how long until the next
  uint8_t count;                                // flying now
  PterodactylRef flock[PTERODACTYLS_MAX_COUNT]; // the first count of them
};

// Now and then one flies in, if there's room for it.
static void prv_arrive(PterodactylsRef pterodactyls, uint32_t now) {
  if (now - pterodactyls->arrived_ms < pterodactyls->arrival_ms) {
    return;
  }
  pterodactyls->arrived_ms = now;
  pterodactyls->arrival_ms = random(MIN_ARRIVAL_MS, MAX_ARRIVAL_MS);
  if (pterodactyls->count >= pterodactyls->options.max_count) {
    return;
  }
  PterodactylsOptions *options = &pterodactyls->options;
  PterodactylRef pterodactyl = pterodactyl_init(PterodactylOptions{.scale = options->scale,
                                                                   .left = options->left,
                                                                   .top = options->top,
                                                                   .right = options->right,
                                                                   .bottom = options->bottom,
                                                                   .blood = options->blood});
  if (pterodactyl) { // without memory, or room, none comes this time
    pterodactyls->flock[pterodactyls->count++] = pterodactyl;
  }
}

// Deinits those that have flown out, and moves the last one into their place.
static void prv_remove_gone(PterodactylsRef pterodactyls) {
  for (int i = pterodactyls->count - 1; i >= 0; i--) {
    if (pterodactyl_is_gone(pterodactyls->flock[i])) {
      pterodactyl_deinit(pterodactyls->flock[i]);
      pterodactyls->count--;
      pterodactyls->flock[i] = pterodactyls->flock[pterodactyls->count];
      pterodactyls->flock[pterodactyls->count] = NULL;
    }
  }
}

PterodactylsRef pterodactyls_init(PterodactylsOptions options) {
  GUARD_OPTIONS(options.max_count >= 1 && options.max_count <= PTERODACTYLS_MAX_COUNT,
                "Pterodactyls need 1 <= max_count <= %d", PTERODACTYLS_MAX_COUNT);

  ALLOC_REF(PterodactylsRef, pterodactyls);
  pterodactyls->options = options;
  pterodactyls->arrived_ms = millis();
  pterodactyls->arrival_ms = random(MIN_ARRIVAL_MS, MAX_ARRIVAL_MS);
  return pterodactyls;
}

void pterodactyls_update(PterodactylsRef pterodactyls, uint32_t now, float seconds) {
  if (!pterodactyls) {
    return;
  }
  for (int i = 0; i < pterodactyls->count; i++) {
    pterodactyl_move(pterodactyls->flock[i], now, seconds);
  }
  prv_remove_gone(pterodactyls);
  prv_arrive(pterodactyls, now);
}

bool pterodactyls_snatch(PterodactylsRef pterodactyls, DisplayRect prey, SpriteClip carried) {
  if (!pterodactyls) {
    return false;
  }
  for (int i = 0; i < pterodactyls->count; i++) {
    if (pterodactyl_snatch(pterodactyls->flock[i], prey, carried)) {
      return true;
    }
  }
  return false;
}

void pterodactyls_draw(PterodactylsRef pterodactyls, DisplayRef display, uint32_t now) {
  if (!pterodactyls) {
    return;
  }
  for (int i = 0; i < pterodactyls->count; i++) {
    pterodactyl_draw(pterodactyls->flock[i], display, now);
  }
}

void pterodactyls_deinit(PterodactylsRef pterodactyls) {
  if (!pterodactyls) {
    return;
  }
  for (int i = PTERODACTYLS_MAX_COUNT - 1; i >= 0; i--) {
    pterodactyl_deinit(pterodactyls->flock[i]);
  }
  free(pterodactyls);
}
