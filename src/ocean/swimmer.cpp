#include "swimmer.h"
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

#define AVOID_DISTANCE 1.1f // in swimmer widths: closer than this in front of it, another is in its way

#define BOB_HEIGHT 1.5f // px up and down, at scale 1
#define MIN_BOB_MS 1200 // for once up and down
#define MAX_BOB_MS 2000

// Who can swim: a sheet and its swimming animation.
typedef struct {
  const SpriteSheet *sheet;
  uint8_t animation;
} Person;

static const Person s_people[] = {
    {&caveman_dark_sheet, CAVEMAN_ANIMATION_SWIM},
    {&caveman_red_sheet, CAVEMAN_ANIMATION_SWIM},
    {&cavewoman_blonde_sheet, CAVEWOMAN_ANIMATION_SWIM},
    {&cavewoman_dark_sheet, CAVEWOMAN_ANIMATION_SWIM},
};
#define PEOPLE_COUNT (sizeof(s_people) / sizeof(s_people[0]))

struct Swimmer {
  const Person *person;
  uint8_t scale;
  int16_t width; // px
  int16_t min_x; // of its top left corner, px
  int16_t max_x;
  int16_t y;     // of its top left corner, before the bob
  float x;       // of the top left corner, px
  float speed;   // along x, negative is left
  float cruise;  // the speed it wants, either way
  bool is_right; // the way it wants to go; it faces the way it goes
  uint32_t decided_ms;
  uint32_t decision_ms; // how long until it changes its speed
  uint16_t bob_ms;      // for once up and down
  uint8_t phase;        // frames ahead of the others, so they aren't all in step
  bool is_arriving;     // still coming in from outside
  bool is_leaving;      // on its way out, the way is_right says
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

// Whether another of the crowd is close in front of it, the way it wants to go.
static bool prv_is_blocked(SwimmerRef swimmer, const SwimmerRef *crowd, uint8_t count) {
  for (int i = 0; i < count; i++) {
    SwimmerRef other = crowd[i];
    if (!other || other == swimmer || other->is_arriving || other->is_leaving) {
      continue;
    }
    float ahead = swimmer->is_right ? other->x - swimmer->x : swimmer->x - other->x;
    if (ahead > 0 && ahead < swimmer->width * AVOID_DISTANCE) {
      return true;
    }
  }
  return false;
}

// Along x; stops at the edges.
static void prv_move(SwimmerRef swimmer, float min_x, float max_x, float seconds) {
  swimmer->x += swimmer->speed * seconds;
  if (swimmer->x < min_x || swimmer->x > max_x) {
    swimmer->x = swimmer->x < min_x ? min_x : max_x;
    swimmer->speed = 0;
  }
}

SwimmerRef swimmer_init(SwimmerOptions options) {
  GUARD_OPTIONS(options.scale >= 1 && options.scale <= SPRITE_MAX_SCALE, "Swimmer scale must be 1 to %d",
                SPRITE_MAX_SCALE);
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
  swimmer->y = options.water_y - sprite_get_height(person->sheet, options.scale) / 2;

  uint32_t now = millis();
  prv_decide(swimmer, now);
  swimmer->is_right = random(2) == 0;
  swimmer->is_arriving = options.is_arriving;
  if (options.is_arriving) {
    swimmer->x = swimmer->is_right ? swimmer->min_x - width : swimmer->max_x + width; // just outside
  } else {
    swimmer->x = swimmer->min_x + (swimmer->max_x - swimmer->min_x) * options.start_x;
  }
  swimmer->speed = swimmer->is_right ? swimmer->cruise : -swimmer->cruise;
  swimmer->bob_ms = random(MIN_BOB_MS, MAX_BOB_MS);
  swimmer->phase = random(person->sheet->animations[person->animation].count);
  return swimmer;
}

void swimmer_steer(SwimmerRef swimmer, const SwimmerRef *crowd, uint8_t count, uint32_t now, float seconds) {
  if (!swimmer) {
    return;
  }
  if (now - swimmer->decided_ms >= swimmer->decision_ms) {
    prv_decide(swimmer, now);
    if (!swimmer->is_arriving && !swimmer->is_leaving && random(TURN_CHANCE) == 0) {
      swimmer->is_right = !swimmer->is_right;
    }
  }
  // Also turns one that's arriving into the area.
  if (swimmer->is_leaving) {
    // keeps going
  } else if (swimmer->x < swimmer->min_x + EDGE_DISTANCE) {
    swimmer->is_right = true;
  } else if (swimmer->x > swimmer->max_x - EDGE_DISTANCE) {
    swimmer->is_right = false;
  } else if (!swimmer->is_arriving && prv_is_blocked(swimmer, crowd, count)) {
    swimmer->is_right = !swimmer->is_right;
  }
  float want = swimmer->is_right ? swimmer->cruise : -swimmer->cruise;
  swimmer->speed += (want - swimmer->speed) * EASE * seconds;
}

void swimmer_move(SwimmerRef swimmer, float seconds) {
  if (!swimmer) {
    return;
  }
  // Coming in or going out, it can be up to all of itself outside the area.
  int16_t outside = swimmer->is_arriving || swimmer->is_leaving ? swimmer->width : 0;
  prv_move(swimmer, swimmer->min_x - outside, swimmer->max_x + outside, seconds);
  if (swimmer->is_arriving && swimmer->x >= swimmer->min_x && swimmer->x <= swimmer->max_x) {
    swimmer->is_arriving = false;
  }
}

void swimmer_leave(SwimmerRef swimmer) {
  if (!swimmer || swimmer->is_leaving) {
    return;
  }
  swimmer->is_leaving = true;
  swimmer->is_arriving = false;
  swimmer->is_right = swimmer->max_x - swimmer->x < swimmer->x - swimmer->min_x;
}

bool swimmer_is_leaving(SwimmerRef swimmer) {
  return swimmer && swimmer->is_leaving;
}

bool swimmer_is_gone(SwimmerRef swimmer) {
  if (!swimmer || !swimmer->is_leaving) {
    return false;
  }
  return swimmer->x <= swimmer->min_x - swimmer->width || swimmer->x >= swimmer->max_x + swimmer->width;
}

void swimmer_draw(SwimmerRef swimmer, DisplayRef display, uint32_t now) {
  if (!swimmer || !display) {
    return;
  }
  float bob = sinf(2 * PI * (now % swimmer->bob_ms) / swimmer->bob_ms) * BOB_HEIGHT * swimmer->scale;
  sprite_draw(SpriteDrawOptions{.display = display,
                                .sheet = swimmer->person->sheet,
                                .x = (int16_t)lroundf(swimmer->x),
                                .y = (int16_t)lroundf(swimmer->y + bob),
                                .animation = swimmer->person->animation,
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
