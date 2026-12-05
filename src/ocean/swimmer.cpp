#include "swimmer.h"
#include "../base/point.h"
#include "../base/util.h"
#include "../sprites/generated/caveman.h"
#include "../sprites/generated/cavewoman.h"

#define FRAME_MS 130 // how long each frame of the animation shows

// Speeds in px a second, along x.
#define MIN_SPEED 8
#define MAX_SPEED 20
#define EASE 1.5f       // how quickly it gets to the speed it wants, per second
#define EDGE_DISTANCE 5 // px from the edge where it turns

#define MIN_DECISION_MS 3000 // between changes of speed
#define MAX_DECISION_MS 8000
#define TURN_CHANCE 5 // it turns around at one in this many

#define SINK_SPEED 30 // px a second, down, at scale 1

#define SHAKE_WIDTH 1.0f // px left and right while he struggles, at scale 1
#define SHAKE_MS 160     // for once left and right

// Blood, at scale 1: a burst when he's bitten or snatched, spurts now and then while he struggles, and a trail as he
// sinks (blood.h).
#define BITE_DROPS 40    // up from the water, and as many again into it
#define BITE_SPEED 110   // px a second, the most
#define SNATCH_DROPS 30  // every way from him
#define SNATCH_SPEED 90  // px a second
#define MIN_SPURT_MS 120 // between spurts while he struggles
#define MAX_SPURT_MS 350
#define SPURT_DROPS 10 // up from the water
#define SPURT_SPEED 95 // px a second
#define TRAIL_MS 90    // between drops he leaves as he sinks
#define TRAIL_SPEED 12 // px a second

#define BOB_HEIGHT 1.5f // px up and down, at scale 1
#define MIN_BOB_MS 1200 // for once up and down
#define MAX_BOB_MS 2000

// Who can swim: a sheet, its swimming animation, and whether piranhas bite them.
typedef struct {
  const SpriteSheet *sheet;
  uint8_t animation;
  bool is_prey;
  uint8_t sink_animation; // when bitten, if is_prey, for the first half of the way down; also when carried off
  uint8_t sunk_animation; // for the rest of the way
} Person;

static const Person s_people[] = {
    {&caveman_dark_sheet, CAVEMAN_ANIMATION_SWIM, true, CAVEMAN_ANIMATION_PANIC, CAVEMAN_ANIMATION_IDLE},
    {&caveman_red_sheet, CAVEMAN_ANIMATION_SWIM, true, CAVEMAN_ANIMATION_PANIC, CAVEMAN_ANIMATION_IDLE},
    {&cavewoman_blonde_sheet, CAVEWOMAN_ANIMATION_SWIM, false, 0, 0},
    {&cavewoman_dark_sheet, CAVEWOMAN_ANIMATION_SWIM, false, 0, 0},
};
#define PEOPLE_COUNT (sizeof(s_people) / sizeof(s_people[0]))

struct Swimmer {
  const Person *person;
  uint8_t scale;
  int16_t width; // px
  int16_t min_x; // of its top left corner, px
  int16_t max_x;
  int16_t height;     // px
  int16_t water_y;    // px
  SurfaceRef surface; // not owned; NULL: the water is still
  float rise;         // px the surface is below water_y under its middle, negative above; it stops once it sinks
  int16_t bottom;     // px: sunk below this, it's gone
  float depth;        // px it has sunk
  Point position;     // of the top left corner, px; y before the bob, rise and sinking
  float speed;        // along x, negative is left
  float cruise;       // the speed it wants, either way
  bool is_right;      // the way it wants to go; it faces the way it goes
  uint32_t decided_ms;
  uint32_t decision_ms; // how long until it changes its speed
  uint16_t bob_ms;      // for once up and down
  uint8_t phase;        // frames ahead of the others, so they aren't all in step
  bool is_arriving;     // still coming in from outside
  bool is_leaving;      // on its way out, the way is_right says
  bool is_sinking;      // bitten; it doesn't swim any more
  float struggle;       // seconds it still struggles in place before it sinks
  bool is_snatched;     // carried off; it's gone
  BloodRef blood;       // not owned; NULL: it doesn't bleed
  float bleed;          // seconds until it bleeds next, while sinking
};

static float prv_random(float from, float to) {
  return from + (to - from) * random(1001) / 1000.0f;
}

static void prv_decide(SwimmerRef swimmer, uint32_t now) {
  swimmer->cruise = prv_random(MIN_SPEED, MAX_SPEED);
  swimmer->decided_ms = now;
  swimmer->decision_ms = random(MIN_DECISION_MS, MAX_DECISION_MS);
}

static bool prv_is_facing_right(SwimmerRef swimmer) {
  return swimmer->speed == 0 ? swimmer->is_right : swimmer->speed > 0;
}

// Its animation: swimming, or sinking, panicking and then still from halfway down.
static uint8_t prv_get_animation(SwimmerRef swimmer) {
  if (!swimmer->is_sinking) {
    return swimmer->person->animation;
  }
  if (swimmer->struggle > 0) {
    return swimmer->person->sink_animation;
  }
  bool is_halfway = swimmer->depth >= (swimmer->bottom - swimmer->position.y) / 2.0f;
  return is_halfway ? swimmer->person->sunk_animation : swimmer->person->sink_animation;
}

// Flings out blood from his middle, where the water is, or `offset_y` px below; while he sinks, from where he is now.
static void prv_spurt(SwimmerRef swimmer, float offset_y, uint8_t count, float speed, bool is_up) {
  if (!swimmer->blood || count == 0) {
    return;
  }
  Point position = {
      .x = swimmer->position.x + swimmer->width / 2.0f,
      .y = swimmer->position.y + swimmer->rise + swimmer->depth + swimmer->height / 2.0f + offset_y,
  };
  blood_spurt(swimmer->blood, BloodSpurt{
                                  .position = position,
                                  .velocity = {.x = swimmer->speed, .y = 0},
                                  .count = count,
                                  .speed = speed * swimmer->scale,
                                  .is_up = is_up,
                              });
}

// Spurts blood up out of the water and into it now and then while he struggles, and leaves a trail as he sinks.
static void prv_bleed(SwimmerRef swimmer, float seconds) {
  swimmer->bleed -= seconds;
  if (swimmer->bleed > 0) {
    return;
  }
  if (swimmer->struggle > 0) {
    swimmer->bleed = random(MIN_SPURT_MS, MAX_SPURT_MS) / 1000.0f;
    prv_spurt(swimmer, -1, random(SPURT_DROPS / 2, SPURT_DROPS + 1), SPURT_SPEED, true);
    prv_spurt(swimmer, swimmer->height / 4.0f, random(1, 4), SPURT_SPEED / 3, false);
  } else {
    swimmer->bleed = TRAIL_MS / 1000.0f;
    prv_spurt(swimmer, 0, random(1, 3), TRAIL_SPEED, false);
  }
}

// Along x; stops at the edges.
static void prv_move(SwimmerRef swimmer, float min_x, float max_x, float seconds) {
  swimmer->position.x += swimmer->speed * seconds;
  if (swimmer->position.x < min_x || swimmer->position.x > max_x) {
    swimmer->position.x = swimmer->position.x < min_x ? min_x : max_x;
    swimmer->speed = 0;
  }
}

SwimmerRef swimmer_init(SwimmerOptions options) {
  GUARD_OPTIONS(options.scale >= 1 && options.scale <= SPRITE_MAX_SCALE, "Swimmer scale must be 1 to %d", SPRITE_MAX_SCALE);
  const Person *person = &s_people[random(PEOPLE_COUNT)];
  int16_t width = sprite_get_width(person->sheet, options.scale);
  GUARD_OPTIONS(options.left + width <= options.right, "Swimmer doesn't fit in its area");
  GUARD_OPTIONS(options.start_x >= 0 && options.start_x <= 1, "Swimmer's start_x must be 0 to 1");

  ALLOC_REF(SwimmerRef, swimmer);
  swimmer->person = person;
  swimmer->scale = options.scale;
  swimmer->width = width;
  swimmer->min_x = options.left;
  swimmer->max_x = options.right - width;
  swimmer->height = sprite_get_height(person->sheet, options.scale);
  swimmer->position.y = options.water_y - swimmer->height / 2;
  swimmer->water_y = options.water_y;
  swimmer->surface = options.surface;
  swimmer->bottom = options.bottom;
  swimmer->blood = options.blood;

  uint32_t now = millis();
  prv_decide(swimmer, now);
  swimmer->is_right = options.is_arriving ? !options.is_from_right : random(2) == 0;
  swimmer->is_arriving = options.is_arriving;
  if (options.is_arriving) {
    swimmer->position.x = swimmer->is_right ? swimmer->min_x - width : swimmer->max_x + width; // just outside
  } else {
    swimmer->position.x = swimmer->min_x + (swimmer->max_x - swimmer->min_x) * options.start_x;
  }
  swimmer->speed = swimmer->is_right ? swimmer->cruise : -swimmer->cruise;
  swimmer->bob_ms = random(MIN_BOB_MS, MAX_BOB_MS);
  swimmer->phase = random(person->sheet->animations[person->animation].count);
  return swimmer;
}

void swimmer_steer(SwimmerRef swimmer, uint32_t now, float seconds) {
  if (!swimmer) {
    return;
  }
  if (swimmer->surface && (!swimmer->is_sinking || swimmer->struggle > 0)) {
    swimmer->rise = surface_get_y(swimmer->surface, swimmer->position.x + swimmer->width / 2.0f, now) - swimmer->water_y;
  }
  if (swimmer->is_sinking) {
    return;
  }
  if (has_elapsed(now, swimmer->decided_ms, swimmer->decision_ms)) {
    prv_decide(swimmer, now);
    if (!swimmer->is_arriving && !swimmer->is_leaving && random(TURN_CHANCE) == 0) {
      swimmer->is_right = !swimmer->is_right;
    }
  }
  // Also turns one that's arriving into the area.
  if (swimmer->is_leaving) {
    // keeps going
  } else if (swimmer->position.x < swimmer->min_x + EDGE_DISTANCE) {
    swimmer->is_right = true;
  } else if (swimmer->position.x > swimmer->max_x - EDGE_DISTANCE) {
    swimmer->is_right = false;
  }
  float want = swimmer->is_right ? swimmer->cruise : -swimmer->cruise;
  swimmer->speed += (want - swimmer->speed) * EASE * seconds;
}

void swimmer_move(SwimmerRef swimmer, float seconds) {
  if (!swimmer) {
    return;
  }
  if (swimmer->is_sinking) {
    prv_bleed(swimmer, seconds);
  }
  if (swimmer->is_sinking && swimmer->struggle > 0) {
    swimmer->struggle -= seconds;
    return;
  }
  if (swimmer->is_sinking) {
    swimmer->depth += SINK_SPEED * swimmer->scale * seconds;
    return;
  }
  // Coming in or going out, it can be up to all of itself outside the area.
  int16_t outside = swimmer->is_arriving || swimmer->is_leaving ? swimmer->width : 0;
  prv_move(swimmer, swimmer->min_x - outside, swimmer->max_x + outside, seconds);
  if (swimmer->is_arriving && swimmer->position.x >= swimmer->min_x && swimmer->position.x <= swimmer->max_x) {
    swimmer->is_arriving = false;
  }
}

DisplayRect swimmer_get_frame(SwimmerRef swimmer) {
  if (!swimmer) {
    return DisplayRect{};
  }
  return DisplayRect{
      .x = (int16_t)lroundf(swimmer->position.x),
      .y = (int16_t)lroundf(swimmer->position.y),
      .width = swimmer->width,
      .height = swimmer->height,
  };
}

bool swimmer_get_prey(SwimmerRef swimmer, DisplayRect *prey) {
  if (!swimmer || !swimmer->person->is_prey || swimmer->is_sinking || swimmer->is_snatched) {
    return false;
  }
  // Only where all of him can be seen, so that nobody bites or snatches him outside of it.
  if (swimmer->position.x < swimmer->min_x || swimmer->position.x > swimmer->max_x) {
    return false;
  }
  if (prey) {
    *prey = DisplayRect{.x = (int16_t)lroundf(swimmer->position.x),
                        .y = (int16_t)lroundf(swimmer->position.y + swimmer->rise),
                        .width = swimmer->width,
                        .height = swimmer->height};
  }
  return true;
}

SpriteClip swimmer_get_carried(SwimmerRef swimmer) {
  if (!swimmer_get_prey(swimmer, NULL)) {
    return SpriteClip{};
  }
  return SpriteClip{.sheet = swimmer->person->sheet, .animation = swimmer->person->sink_animation, .scale = swimmer->scale};
}

void swimmer_snatch(SwimmerRef swimmer) {
  if (!swimmer_get_prey(swimmer, NULL)) {
    return;
  }
  swimmer->is_snatched = true;
  prv_spurt(swimmer, 0, SNATCH_DROPS, SNATCH_SPEED, false);
  prv_spurt(swimmer, -1, SNATCH_DROPS / 2, SNATCH_SPEED, true);
}

void swimmer_sink(SwimmerRef swimmer) {
  if (!swimmer_get_prey(swimmer, NULL)) {
    return;
  }
  swimmer->is_right = prv_is_facing_right(swimmer);
  swimmer->speed = 0;
  swimmer->is_sinking = true;
  swimmer->struggle = SWIMMER_STRUGGLE_MS / 1000.0f;
  swimmer->is_arriving = false;
  prv_spurt(swimmer, -1, BITE_DROPS, BITE_SPEED, true);
  prv_spurt(swimmer, swimmer->height / 4.0f, BITE_DROPS, BITE_SPEED / 2, false);
}

void swimmer_leave(SwimmerRef swimmer) {
  if (!swimmer || swimmer->is_leaving || swimmer->is_sinking || swimmer->is_snatched) {
    return;
  }
  swimmer->is_leaving = true;
  swimmer->is_arriving = false;
  swimmer->is_right = swimmer->max_x - swimmer->position.x < swimmer->position.x - swimmer->min_x;
}

bool swimmer_is_leaving(SwimmerRef swimmer) {
  return swimmer && (swimmer->is_leaving || swimmer->is_sinking || swimmer->is_snatched);
}

bool swimmer_is_gone(SwimmerRef swimmer) {
  if (swimmer && swimmer->is_snatched) {
    return true;
  }
  if (swimmer && swimmer->is_sinking) {
    return swimmer->position.y + swimmer->rise + swimmer->depth >= swimmer->bottom;
  }
  if (!swimmer || !swimmer->is_leaving) {
    return false;
  }
  return swimmer->position.x <= swimmer->min_x - swimmer->width || swimmer->position.x >= swimmer->max_x + swimmer->width;
}

void swimmer_draw(SwimmerRef swimmer, DisplayRef display, uint32_t now) {
  if (!swimmer || !display) {
    return;
  }
  bool is_struggling = swimmer->is_sinking && swimmer->struggle > 0;
  bool is_bobbing = !swimmer->is_sinking || is_struggling;
  float bob = is_bobbing ? sinf(2 * PI * (now % swimmer->bob_ms) / swimmer->bob_ms) * BOB_HEIGHT * swimmer->scale : 0;
  float shake = is_struggling ? sinf(2 * PI * (now % SHAKE_MS) / SHAKE_MS) * SHAKE_WIDTH * swimmer->scale : 0;
  sprite_draw(SpriteDrawOptions{.display = display,
                                .sheet = swimmer->person->sheet,
                                .x = (int16_t)lroundf(swimmer->position.x + shake),
                                .y = (int16_t)lroundf(swimmer->position.y + swimmer->rise + swimmer->depth + bob),
                                .animation = prv_get_animation(swimmer),
                                .frame = now / FRAME_MS + swimmer->phase,
                                .scale = swimmer->scale,
                                .is_flipped = !prv_is_facing_right(swimmer)});
}

void swimmer_deinit(SwimmerRef swimmer) {
  if (!swimmer) {
    return;
  }
  free(swimmer);
}
