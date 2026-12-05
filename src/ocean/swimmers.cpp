#include "swimmers.h"
#include "../base/util.h"
#include "swimmer.h"

#define MIN_CHANGE_MS 8000 // between one swimmer arriving or leaving and the next
#define MAX_CHANGE_MS 20000

struct Swimmers {
  SwimmersOptions options;
  uint32_t changed_ms;                   // when a swimmer last arrived or left
  uint32_t change_ms;                    // how long until the next
  uint8_t count;                         // of swimmers, those on their way out included
  SwimmerRef people[SWIMMERS_MAX_COUNT]; // the first count of them
};

static SwimmerRef prv_create(SwimmersRef swimmers, bool is_arriving, float start_x) {
  SwimmersOptions *options = &swimmers->options;
  return swimmer_init(SwimmerOptions{
      .scale = options->scale,
      .left = options->left,
      .right = options->right,
      .water_y = options->water_y,
      .surface = options->surface,
      .bottom = options->bottom,
      .start_x = start_x,
      .is_arriving = is_arriving,
      .blood = options->blood,
  });
}

// Now and then one more swims in, or one swims out.
static void prv_change(SwimmersRef swimmers, uint32_t now) {
  if (now - swimmers->changed_ms < swimmers->change_ms) {
    return;
  }
  swimmers->changed_ms = now;
  swimmers->change_ms = random(MIN_CHANGE_MS, MAX_CHANGE_MS);

  uint8_t staying = 0;
  for (int i = 0; i < swimmers->count; i++) {
    staying += !swimmer_is_leaving(swimmers->people[i]);
  }
  bool can_arrive = staying < swimmers->options.max_count && swimmers->count < SWIMMERS_MAX_COUNT;
  bool can_leave = staying > swimmers->options.min_count;
  if (can_arrive && (!can_leave || random(2) == 0)) {
    SwimmerRef swimmer = prv_create(swimmers, true, 0);
    if (swimmer) { // without memory, the crowd stays as it is
      swimmers->people[swimmers->count++] = swimmer;
    }
  } else if (can_leave) {
    uint8_t leaving = random(staying); // the how-manyth of those staying
    for (int i = 0; i < swimmers->count; i++) {
      if (!swimmer_is_leaving(swimmers->people[i]) && leaving-- == 0) {
        swimmer_leave(swimmers->people[i]);
        break;
      }
    }
  }
}

// Lets those who were bitten struggle and sink, and lets go of those who were snatched.
static void prv_hunt(SwimmersRef swimmers, uint32_t now) {
  SwimmersHandlers *handlers = &swimmers->options.handlers;
  void *context = swimmers->options.context;
  for (int i = 0; i < swimmers->count; i++) {
    SwimmerRef swimmer = swimmers->people[i];
    DisplayRect prey;
    if (!swimmer_get_prey(swimmer, &prey)) {
      continue;
    }
    if (handlers->bite && handlers->bite(prey, SWIMMER_STRUGGLE_MS, now, context)) {
      LOG_INFO("A piranha bit a caveman");
      swimmer_sink(swimmer);
    } else if (handlers->snatch && handlers->snatch(prey, swimmer_get_carried(swimmer), now, context)) {
      LOG_INFO("A pterodactyl snatched a caveman");
      swimmer_snatch(swimmer);
    }
  }
}

// Deinits those that have left, and moves the last swimmer into their place.
static void prv_remove_gone(SwimmersRef swimmers) {
  for (int i = swimmers->count - 1; i >= 0; i--) {
    if (swimmer_is_gone(swimmers->people[i])) {
      swimmer_deinit(swimmers->people[i]);
      swimmers->count--;
      swimmers->people[i] = swimmers->people[swimmers->count];
      swimmers->people[swimmers->count] = NULL;
    }
  }
}

SwimmersRef swimmers_init(SwimmersOptions options) {
  GUARD_OPTIONS(options.min_count <= options.max_count && options.max_count >= 1 &&
                    options.max_count <= SWIMMERS_MAX_COUNT,
                "Swimmers need min_count <= max_count, 1 <= max_count <= %d", SWIMMERS_MAX_COUNT);

  ALLOC_REF(SwimmersRef, swimmers);
  swimmers->options = options;

  // Spread out from left to right, so that they don't start on top of each other.
  uint8_t count = random(options.min_count, options.max_count + 1);
  for (int i = 0; i < count; i++) {
    swimmers->people[i] = prv_create(swimmers, false, (i + 0.5f) / count);
    GUARD_INIT(swimmers->people[i], swimmers_deinit, swimmers);
    swimmers->count++;
  }
  swimmers->changed_ms = millis();
  swimmers->change_ms = random(MIN_CHANGE_MS, MAX_CHANGE_MS);
  return swimmers;
}

uint8_t swimmers_get_prey(SwimmersRef swimmers, DisplayRect *prey, uint8_t max_count) {
  if (!swimmers || !prey) {
    return 0;
  }
  uint8_t count = 0;
  for (int i = 0; i < swimmers->count && count < max_count; i++) {
    count += swimmer_get_prey(swimmers->people[i], &prey[count]);
  }
  return count;
}

void swimmers_update(SwimmersRef swimmers, uint32_t now, float seconds) {
  if (!swimmers) {
    return;
  }
  for (int i = 0; i < swimmers->count; i++) {
    swimmer_steer(swimmers->people[i], now, seconds);
    swimmer_move(swimmers->people[i], seconds);
  }
  prv_hunt(swimmers, now);
  prv_remove_gone(swimmers);
  prv_change(swimmers, now);
}

void swimmers_draw(SwimmersRef swimmers, DisplayRef display, uint32_t now) {
  if (!swimmers) {
    return;
  }
  for (int i = 0; i < swimmers->count; i++) {
    swimmer_draw(swimmers->people[i], display, now);
  }
}

void swimmers_deinit(SwimmersRef swimmers) {
  if (!swimmers) {
    return;
  }
  for (int i = SWIMMERS_MAX_COUNT - 1; i >= 0; i--) {
    swimmer_deinit(swimmers->people[i]);
  }
  free(swimmers);
}
