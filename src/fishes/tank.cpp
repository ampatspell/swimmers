#include "tank.h"
#include "../base/canvas.h"
#include "../base/util.h"
#include "../sprites/generated/piranha.h"

#define UPDATE_MS 33      // between moves
#define MAX_UPDATE_MS 100 // the most time a move makes up for, so fish don't jump after a pause
#define FRAME_MS 150      // how long each frame of the animation shows

// Speeds in px a second.
#define MIN_SPEED 15 // along x
#define MAX_SPEED 40
#define MAX_CLIMB 10     // along y, up or down
#define EASE 1.5f        // how quickly fish get to the speed they want, per second
#define EDGE_DISTANCE 10 // px from the edge where they turn

#define MIN_DECISION_MS 2000 // between changes of mind
#define MAX_DECISION_MS 6000
#define TURN_CHANCE 4 // they turn around at one in this many

#define AVOID_DISTANCE 1.25f // between the middles of two fish, in fish sizes: closer, they steer away
#define AVOID_SPEED_X 15.0f  // added to the speed they want, when they're at the same place
#define AVOID_SPEED_Y 30.0f  // larger: fish pass above or below each other
#define AVOID_MIN_SPEED 5.0f // along x: they slow down for others, but don't swim backwards

#define BITE_MS (PIRANHA_BITE_FRAME_COUNT * FRAME_MS) // the animation, once
#define BITE_CHANCE 4                                 // they bite at one in this many meetings
#define ALONE_BITE_CHANCE 2                           // the same for a fish that's alone, each time it has rested
#define BITE_DISTANCE_X 1.1f                          // in fish sizes: how close in front of it another fish has to be
#define BITE_DISTANCE_Y 0.6f
#define MIN_REST_MS 2000 // between meetings that count, longer than BITE_MS
#define MAX_REST_MS 5000

typedef struct {
  float x; // of the top left corner, px
  float y;
  float speed_x; // negative is left
  float speed_y; // negative is up
  float cruise;  // the speed it wants along x, either way
  float climb;   // the speed it wants along y
  bool is_right; // the way it wants to go; it faces the way it goes
  uint32_t decided_ms;
  uint32_t decision_ms; // how long until it changes its mind
  uint32_t met_ms;      // when it last met another fish (or could have, alone), and started to bite if is_biting
  uint32_t rest_ms;     // how long until it can meet the next one
  bool is_biting;
} Fish;

struct Tank {
  TankOptions options;
  CanvasRef canvas;
  int16_t size;  // width of a fish, px
  int16_t max_x; // of a fish's top left corner, px
  int16_t max_y;
  uint32_t last_ms; // when the fish moved last
  bool is_dirty;
  Fish fish[TANK_MAX_FISH];
};

static float prv_random(float from, float to) {
  return from + (to - from) * random(1001) / 1000.0f;
}

static void prv_decide(Fish *fish, uint32_t now) {
  fish->cruise = prv_random(MIN_SPEED, MAX_SPEED);
  fish->climb = prv_random(-MAX_CLIMB, MAX_CLIMB);
  fish->decided_ms = now;
  fish->decision_ms = random(MIN_DECISION_MS, MAX_DECISION_MS);
}

static bool prv_is_facing_right(const Fish *fish) {
  return fish->speed_x == 0 ? fish->is_right : fish->speed_x > 0;
}

// Whether there's another fish right in front of its mouth.
static bool prv_is_meeting(TankRef tank, int index) {
  const Fish *fish = &tank->fish[index];
  for (int i = 0; i < tank->options.count; i++) {
    float dx = tank->fish[i].x - fish->x;
    float dy = tank->fish[i].y - fish->y;
    float ahead = prv_is_facing_right(fish) ? dx : -dx;
    if (i != index && ahead > 0 && ahead < tank->size * BITE_DISTANCE_X && fabsf(dy) < tank->size * BITE_DISTANCE_Y) {
      return true;
    }
  }
  return false;
}

// Starts and ends bites.
static void prv_bite(TankRef tank, int index, uint32_t now) {
  Fish *fish = &tank->fish[index];
  uint32_t elapsed_ms = now - fish->met_ms;
  if (elapsed_ms >= BITE_MS) {
    fish->is_biting = false;
  }
  bool is_alone = tank->options.count == 1; // there's nobody to meet: it bites at nothing
  if (elapsed_ms < fish->rest_ms || !(is_alone || prv_is_meeting(tank, index))) {
    return;
  }
  fish->is_biting = random(is_alone ? ALONE_BITE_CHANCE : BITE_CHANCE) == 0;
  fish->met_ms = now;
  fish->rest_ms = random(MIN_REST_MS, MAX_REST_MS);
}

// Spread out from top to bottom, so that they don't start on top of each other.
static void prv_place(TankRef tank, int index, uint32_t now) {
  Fish *fish = &tank->fish[index];
  prv_decide(fish, now);
  fish->x = prv_random(0, tank->max_x);
  fish->y = tank->max_y * (index + 0.5f) / tank->options.count;
  fish->is_right = random(2) == 0;
  fish->speed_x = fish->is_right ? fish->cruise : -fish->cruise;
  fish->speed_y = fish->climb;
  fish->met_ms = now;
  fish->rest_ms = random(MIN_REST_MS, MAX_REST_MS);
}

// Changes of mind, and turning at the edges.
static void prv_choose_way(TankRef tank, Fish *fish, uint32_t now) {
  if (now - fish->decided_ms >= fish->decision_ms) {
    prv_decide(fish, now);
    if (random(TURN_CHANCE) == 0) {
      fish->is_right = !fish->is_right;
    }
  }
  if (fish->x < EDGE_DISTANCE) {
    fish->is_right = true;
  } else if (fish->x > tank->max_x - EDGE_DISTANCE) {
    fish->is_right = false;
  }
  if (fish->y < EDGE_DISTANCE) {
    fish->climb = fabsf(fish->climb);
  } else if (fish->y > tank->max_y - EDGE_DISTANCE) {
    fish->climb = -fabsf(fish->climb);
  }
}

// Changes the fish's speed towards the one it wants, with the others around it. Reads only the others' places.
static void prv_steer(TankRef tank, int index, float seconds) {
  Fish *fish = &tank->fish[index];
  float want_x = fish->is_right ? fish->cruise : -fish->cruise;
  float want_y = fish->climb;

  float avoid_distance = tank->size * AVOID_DISTANCE;
  for (int i = 0; i < tank->options.count; i++) {
    float dx = fish->x - tank->fish[i].x;
    float dy = fish->y - tank->fish[i].y;
    float distance = sqrtf(dx * dx + dy * dy);
    if (i == index || distance >= avoid_distance) {
      continue;
    }
    float closeness = 1 - distance / avoid_distance;
    if (distance > 0) {
      want_x += dx / distance * closeness * AVOID_SPEED_X;
    }
    // At the same height they'd have nowhere to go: the one that comes first goes up.
    float way_y = fabsf(dy) >= 1 ? dy / distance : (index < i ? -1 : 1);
    want_y += way_y * closeness * AVOID_SPEED_Y;
  }
  want_x = fish->is_right ? max(want_x, AVOID_MIN_SPEED) : min(want_x, -AVOID_MIN_SPEED);

  fish->speed_x += (want_x - fish->speed_x) * EASE * seconds;
  fish->speed_y += (want_y - fish->speed_y) * EASE * seconds;
}

// Along one axis; stops at the edges.
static void prv_move(float *position, float *speed, float max_position, float seconds) {
  *position += *speed * seconds;
  if (*position < 0 || *position > max_position) {
    *position = *position < 0 ? 0 : max_position;
    *speed = 0;
  }
}

TankRef tank_init(TankOptions options) {
  GUARD_OPTIONS(options.display, "Tank needs a display");
  GUARD_OPTIONS(options.count >= 1 && options.count <= TANK_MAX_FISH, "Tank needs 1 to %d fish", TANK_MAX_FISH);
  GUARD_OPTIONS(options.scale >= 1 && options.scale <= SPRITE_MAX_SCALE, "Tank scale must be 1 to %d",
                SPRITE_MAX_SCALE);
  int16_t width = options.display->width();
  int16_t height = options.display->height();
  int16_t size = sprite_get_width(&piranha_sheet, options.scale);
  int16_t fish_height = sprite_get_height(&piranha_sheet, options.scale);
  GUARD_OPTIONS(size <= width && fish_height <= height, "Tank's fish don't fit on the display");

  ALLOC_REF(TankRef, tank);
  tank->options = options;
  tank->size = size;
  tank->max_x = width - size;
  tank->max_y = height - fish_height;
  tank->canvas = canvas_init(CanvasOptions{.width = width, .height = height});
  GUARD_INIT(tank->canvas, tank_deinit, tank);

  tank->last_ms = millis();
  for (int i = 0; i < options.count; i++) {
    prv_place(tank, i, tank->last_ms);
  }
  tank->is_dirty = true;
  return tank;
}

void tank_update(TankRef tank) {
  if (!tank) {
    return;
  }
  uint32_t now = millis();
  uint32_t elapsed_ms = now - tank->last_ms;
  if (elapsed_ms < UPDATE_MS) {
    return;
  }
  tank->last_ms = now;
  float seconds = min(elapsed_ms, (uint32_t)MAX_UPDATE_MS) / 1000.0f;

  // All of them steer before any moves, so the order doesn't matter.
  for (int i = 0; i < tank->options.count; i++) {
    prv_choose_way(tank, &tank->fish[i], now);
    prv_steer(tank, i, seconds);
  }
  for (int i = 0; i < tank->options.count; i++) {
    Fish *fish = &tank->fish[i];
    prv_move(&fish->x, &fish->speed_x, tank->max_x, seconds);
    prv_move(&fish->y, &fish->speed_y, tank->max_y, seconds);
  }
  for (int i = 0; i < tank->options.count; i++) {
    prv_bite(tank, i, now);
  }
  tank->is_dirty = true;
}

void tank_draw(TankRef tank) {
  if (!tank || !tank->is_dirty) {
    return;
  }
  tank->is_dirty = false;

  DisplayRef display = canvas_get_display(tank->canvas);
  display->fillScreen(tank->options.background);
  for (int i = 0; i < tank->options.count; i++) {
    const Fish *fish = &tank->fish[i];
    // Swimming not all in step, but a bite from its first frame.
    uint32_t frame = fish->is_biting ? (tank->last_ms - fish->met_ms) / FRAME_MS : tank->last_ms / FRAME_MS + i;
    uint8_t animation = fish->is_biting ? PIRANHA_ANIMATION_BITE : PIRANHA_ANIMATION_SWIM;
    sprite_draw(SpriteDrawOptions{.display = display,
                                  .sheet = &piranha_sheet,
                                  .x = (int16_t)lroundf(fish->x),
                                  .y = (int16_t)lroundf(fish->y),
                                  .animation = animation,
                                  .frame = frame,
                                  .scale = tank->options.scale,
                                  .is_flipped = !prv_is_facing_right(fish)});
  }
  canvas_draw(tank->canvas, tank->options.display, 0, 0);
}

void tank_deinit(TankRef tank) {
  if (!tank) {
    return;
  }
  canvas_deinit(tank->canvas);
  free(tank);
}
