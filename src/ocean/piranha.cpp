#include "piranha.h"
#include "../base/point.h"
#include "../base/util.h"
#include "../sprites/generated/piranha.h"

#define FRAME_MS 150 // how long each frame of the animation shows

// Speeds in px a second.
#define MIN_SPEED 15 // along x
#define MAX_SPEED 40
#define MAX_CLIMB 10     // along y, up or down
#define EASE 1.5f        // how quickly it gets to the speed it wants, per second
#define EDGE_DISTANCE 10 // px from the edge where it turns

#define MIN_DECISION_MS 2000 // between changes of mind
#define MAX_DECISION_MS 6000
#define TURN_CHANCE 4 // it turns around at one in this many

#define AVOID_DISTANCE 1.25f // between the middles of two fish, in fish sizes: closer, they steer away
#define AVOID_SPEED_X 15.0f  // added to the speed it wants, when they're at the same place
#define AVOID_SPEED_Y 30.0f  // larger: fish pass above or below each other
#define AVOID_MIN_SPEED 5.0f // along x: it slows down for others, but doesn't swim backwards

// Going after prey (piranha_set_prey), a little.
#define HUNT_TURN_CHANCE 3 // it turns toward the prey at all but one in this many changes of mind
#define HUNT_SPEED_Y 12.0f // px a second, added to the speed it wants along y, toward the prey
#define HUNT_DEPTH 0.15f   // in fish sizes: how far up into the prey it aims its mouth, from the prey's bottom

// Holding on to prey (piranha_bite_prey), it closes in on him first.
#define HOLD_DEPTH 0.2f // in fish sizes: how far into the prey it gets its mouth, from his side and his bottom
#define HOLD_EASE 4.0f  // how quickly it gets there, per second

#define BITE_MS (PIRANHA_BITE_FRAME_COUNT * FRAME_MS) // the animation, once
#define BITE_CHANCE 4                                 // it bites at one in this many meetings
#define ALONE_BITE_CHANCE 2                           // the same when it's alone, each time it has rested
#define BITE_DISTANCE_X 1.1f                          // in fish sizes: how close in front of it another has to be
#define BITE_DISTANCE_Y 0.6f
#define MIN_REST_MS 2000 // between meetings that count, longer than BITE_MS
#define MAX_REST_MS 5000

struct Piranha {
  uint8_t scale;
  int16_t size; // width, px
  Point min;    // of its top left corner, px
  Point max;
  Point position; // of the top left corner, px
  Point speed;    // px a second: negative x is left, negative y is up
  float cruise;   // the speed it wants along x, either way
  float climb;    // the speed it wants along y
  bool is_right;  // the way it wants to go; it faces the way it goes
  uint32_t decided_ms;
  uint32_t decision_ms; // how long until it changes its mind
  uint32_t met_ms;      // when it last met another (or could have, alone), and started to bite if is_biting
  uint32_t rest_ms;     // how long until it can meet the next one
  bool is_biting;
  bool is_holding;  // on to prey, biting, since met_ms; it doesn't move
  uint32_t hold_ms; // how long
  Point hold;       // where it closes in to while it holds on: its top left corner, px
  uint8_t phase;    // frames ahead of the others when swimming, so they aren't all in step
  bool is_arriving; // still coming in from outside the area
  bool is_leaving;  // on its way out, the way is_right says
  bool has_prey;    // that it goes after
  Point prey;       // where it aims its mouth, px
};

static float prv_random(float from, float to) {
  return from + (to - from) * random(1001) / 1000.0f;
}

static void prv_decide(PiranhaRef piranha, uint32_t now) {
  piranha->cruise = prv_random(MIN_SPEED, MAX_SPEED);
  piranha->climb = prv_random(-MAX_CLIMB, MAX_CLIMB);
  piranha->decided_ms = now;
  piranha->decision_ms = random(MIN_DECISION_MS, MAX_DECISION_MS);
}

static bool prv_is_facing_right(PiranhaRef piranha) {
  return piranha->speed.x == 0 ? piranha->is_right : piranha->speed.x > 0;
}

// Where its mouth is, px.
static Point prv_get_mouth(PiranhaRef piranha) {
  return Point{
      .x = prv_is_facing_right(piranha) ? piranha->position.x + piranha->size : piranha->position.x,
      .y = piranha->position.y + piranha->size / 2.0f,
  };
}

// Whether there's another right in front of its mouth.
static bool prv_is_meeting(PiranhaRef piranha, const PiranhaRef *school, uint8_t count) {
  for (int i = 0; i < count; i++) {
    PiranhaRef other = school[i];
    if (!other || other == piranha) {
      continue;
    }
    float dx = other->position.x - piranha->position.x;
    float dy = other->position.y - piranha->position.y;
    float ahead = prv_is_facing_right(piranha) ? dx : -dx;
    if (ahead > 0 && ahead < piranha->size * BITE_DISTANCE_X && fabsf(dy) < piranha->size * BITE_DISTANCE_Y) {
      return true;
    }
  }
  return false;
}

// Changes of mind, and turning at the edges, except on the way out.
static void prv_choose_way(PiranhaRef piranha, uint32_t now) {
  if (has_elapsed(now, piranha->decided_ms, piranha->decision_ms)) {
    prv_decide(piranha, now);
    if (piranha->is_leaving) {
      // keeps going
    } else if (piranha->has_prey && random(HUNT_TURN_CHANCE) != 0) {
      piranha->is_right = piranha->prey.x > piranha->position.x + piranha->size / 2.0f;
    } else if (random(TURN_CHANCE) == 0) {
      piranha->is_right = !piranha->is_right;
    }
  }
  // Also turns one that's arriving into the area.
  if (piranha->is_leaving) {
    // keeps going
  } else if (piranha->position.x < piranha->min.x + EDGE_DISTANCE) {
    piranha->is_right = true;
  } else if (piranha->position.x > piranha->max.x - EDGE_DISTANCE) {
    piranha->is_right = false;
  }
  if (piranha->position.y < piranha->min.y + EDGE_DISTANCE) {
    piranha->climb = fabsf(piranha->climb);
  } else if (piranha->position.y > piranha->max.y - EDGE_DISTANCE) {
    piranha->climb = -fabsf(piranha->climb);
  }
}

// Along one axis; stops at the edges.
static void prv_move(float *position, float *speed, float min_position, float max_position, float seconds) {
  *position += *speed * seconds;
  if (*position < min_position || *position > max_position) {
    *position = *position < min_position ? min_position : max_position;
    *speed = 0;
  }
}

PiranhaRef piranha_init(PiranhaOptions options) {
  GUARD_OPTIONS(options.scale >= 1 && options.scale <= SPRITE_MAX_SCALE, "Piranha scale must be 1 to %d", SPRITE_MAX_SCALE);
  int16_t width = sprite_get_width(&piranha_sheet, options.scale);
  int16_t height = sprite_get_height(&piranha_sheet, options.scale);
  GUARD_OPTIONS(options.left + width <= options.right && options.top + height <= options.bottom, "Piranha doesn't fit in its area");
  GUARD_OPTIONS(options.start_y >= 0 && options.start_y <= 1, "Piranha's start_y must be 0 to 1");

  ALLOC_REF(PiranhaRef, piranha);
  piranha->scale = options.scale;
  piranha->size = width;
  piranha->min.x = options.left;
  piranha->min.y = options.top;
  piranha->max.x = options.right - width;
  piranha->max.y = options.bottom - height;

  uint32_t now = millis();
  prv_decide(piranha, now);
  piranha->is_right = random(2) == 0;
  piranha->is_arriving = options.is_arriving;
  if (options.is_arriving) {
    piranha->position.x = piranha->is_right ? piranha->min.x - width : piranha->max.x + width; // just outside
    piranha->position.y = prv_random(piranha->min.y, piranha->max.y);
  } else {
    piranha->position.x = prv_random(piranha->min.x, piranha->max.x);
    piranha->position.y = piranha->min.y + (piranha->max.y - piranha->min.y) * options.start_y;
  }
  piranha->speed.x = piranha->is_right ? piranha->cruise : -piranha->cruise;
  piranha->speed.y = piranha->climb;
  piranha->met_ms = now;
  piranha->rest_ms = random(MIN_REST_MS, MAX_REST_MS);
  piranha->phase = random(PIRANHA_SWIM_FRAME_COUNT);
  return piranha;
}

void piranha_steer(PiranhaRef piranha, const PiranhaRef *school, uint8_t count, uint32_t now, float seconds) {
  if (!piranha) {
    return;
  }
  if (piranha->is_holding) {
    if (!has_elapsed(now, piranha->met_ms, piranha->hold_ms)) {
      return;
    }
    piranha->is_holding = false;
    piranha->is_biting = false;
    piranha->met_ms = now;
    piranha->rest_ms = random(MIN_REST_MS, MAX_REST_MS);
  }
  prv_choose_way(piranha, now);
  Point want = {
      .x = piranha->is_right ? piranha->cruise : -piranha->cruise,
      .y = piranha->climb,
  };

  float avoid_distance = piranha->size * AVOID_DISTANCE;
  for (int i = 0; i < count; i++) {
    PiranhaRef other = school[i];
    if (!other || other == piranha) {
      continue;
    }
    float dx = piranha->position.x - other->position.x;
    float dy = piranha->position.y - other->position.y;
    float distance = sqrtf(dx * dx + dy * dy);
    if (distance >= avoid_distance) {
      continue;
    }
    float closeness = 1 - distance / avoid_distance;
    if (distance > 0) {
      want.x += dx / distance * closeness * AVOID_SPEED_X;
    }
    // At the same height they'd have nowhere to go: one of them, always the same, goes up and the other down.
    float way = fabsf(dy) >= 1 ? dy / distance : (piranha < other ? -1 : 1);
    want.y += way * closeness * AVOID_SPEED_Y;
  }
  if (piranha->has_prey && !piranha->is_leaving) {
    float dy = piranha->prey.y - (piranha->position.y + piranha->size / 2.0f); // from its mouth
    want.y += constrain(dy / piranha->size, -1.0f, 1.0f) * HUNT_SPEED_Y;
  }
  want.x = piranha->is_right ? max(want.x, AVOID_MIN_SPEED) : min(want.x, -AVOID_MIN_SPEED);

  piranha->speed.x += (want.x - piranha->speed.x) * EASE * seconds;
  piranha->speed.y += (want.y - piranha->speed.y) * EASE * seconds;
}

void piranha_move(PiranhaRef piranha, float seconds) {
  if (!piranha) {
    return;
  }
  if (piranha->is_holding) {
    float ease = min(HOLD_EASE * seconds, 1.0f);
    piranha->position.x += (piranha->hold.x - piranha->position.x) * ease;
    piranha->position.y += (piranha->hold.y - piranha->position.y) * ease;
    return;
  }
  // Coming in or going out, it can be up to all of itself outside the area.
  int16_t outside = piranha->is_arriving || piranha->is_leaving ? piranha->size : 0;
  prv_move(&piranha->position.x, &piranha->speed.x, piranha->min.x - outside, piranha->max.x + outside, seconds);
  prv_move(&piranha->position.y, &piranha->speed.y, piranha->min.y, piranha->max.y, seconds);
  if (piranha->is_arriving && piranha->position.x >= piranha->min.x && piranha->position.x <= piranha->max.x) {
    piranha->is_arriving = false;
  }
}

void piranha_set_prey(PiranhaRef piranha, const DisplayRect *prey, uint8_t count) {
  if (!piranha) {
    return;
  }
  piranha->has_prey = false;
  Point mouth = prv_get_mouth(piranha);
  float nearest = 0;
  for (int i = 0; prey && i < count; i++) {
    Point aim = {
        .x = prey[i].x + prey[i].width / 2.0f,
        .y = prey[i].y + prey[i].height - piranha->size * HUNT_DEPTH,
    };
    float distance = (aim.x - mouth.x) * (aim.x - mouth.x) + (aim.y - mouth.y) * (aim.y - mouth.y);
    if (!piranha->has_prey || distance < nearest) {
      piranha->has_prey = true;
      piranha->prey = aim;
      nearest = distance;
    }
  }
}

void piranha_leave(PiranhaRef piranha) {
  if (!piranha || piranha->is_leaving) {
    return;
  }
  piranha->is_leaving = true;
  piranha->is_arriving = false;
  piranha->is_right = piranha->max.x - piranha->position.x < piranha->position.x - piranha->min.x;
}

bool piranha_is_leaving(PiranhaRef piranha) {
  return piranha && piranha->is_leaving;
}

bool piranha_is_gone(PiranhaRef piranha) {
  if (!piranha || !piranha->is_leaving) {
    return false;
  }
  return piranha->position.x <= piranha->min.x - piranha->size || piranha->position.x >= piranha->max.x + piranha->size;
}

void piranha_bite(PiranhaRef piranha, const PiranhaRef *school, uint8_t count, uint32_t now) {
  if (!piranha || piranha->is_holding) {
    return;
  }
  if (has_elapsed(now, piranha->met_ms, BITE_MS)) {
    piranha->is_biting = false;
  }
  bool is_alone = count <= 1; // there's nobody to meet: it bites at nothing
  if (!has_elapsed(now, piranha->met_ms, piranha->rest_ms) || !(is_alone || prv_is_meeting(piranha, school, count))) {
    return;
  }
  piranha->is_biting = random(is_alone ? ALONE_BITE_CHANCE : BITE_CHANCE) == 0;
  piranha->met_ms = now;
  piranha->rest_ms = random(MIN_REST_MS, MAX_REST_MS);
}

bool piranha_bite_prey(PiranhaRef piranha, DisplayRect prey, uint32_t hold_ms, uint32_t now) {
  if (!piranha || piranha->is_holding) {
    return false;
  }
  Point mouth = prv_get_mouth(piranha);
  float reach = piranha->size * PIRANHA_REACH;
  if (mouth.x < prey.x - reach || mouth.x > prey.x + prey.width + reach || mouth.y < prey.y - reach ||
      mouth.y > prey.y + prey.height + reach) {
    return false;
  }
  if (!piranha->is_biting || hold_ms > 0) {
    piranha->is_biting = true;
    piranha->met_ms = now;
    piranha->rest_ms = random(MIN_REST_MS, MAX_REST_MS);
  }
  if (hold_ms > 0) {
    piranha->is_right = prv_is_facing_right(piranha);
    piranha->speed.x = 0;
    piranha->speed.y = 0;
    piranha->is_holding = true;
    piranha->hold_ms = hold_ms;
    // Its mouth into him, a little in from his side and his bottom, but still in its area.
    float depth = piranha->size * HOLD_DEPTH;
    Point inset = {.x = min(depth, prey.width / 2.0f), .y = min(depth, prey.height / 2.0f)};
    Point to = {
        .x = constrain(mouth.x, prey.x + inset.x, prey.x + prey.width - inset.x),
        .y = constrain(mouth.y, prey.y + inset.y, prey.y + prey.height - inset.y),
    };
    piranha->hold.x = constrain(piranha->position.x + to.x - mouth.x, piranha->min.x, piranha->max.x);
    piranha->hold.y = constrain(piranha->position.y + to.y - mouth.y, piranha->min.y, piranha->max.y);
  }
  return true;
}

void piranha_draw(PiranhaRef piranha, DisplayRef display, uint32_t now) {
  if (!piranha || !display) {
    return;
  }
  // A bite from its first frame, over and over while it holds on.
  uint32_t frame = piranha->is_biting ? (now - piranha->met_ms) / FRAME_MS : now / FRAME_MS + piranha->phase;
  uint8_t animation = piranha->is_biting ? PIRANHA_ANIMATION_BITE : PIRANHA_ANIMATION_SWIM;
  sprite_draw(SpriteDrawOptions{.display = display,
                                .sheet = &piranha_sheet,
                                .x = (int16_t)lroundf(piranha->position.x),
                                .y = (int16_t)lroundf(piranha->position.y),
                                .animation = animation,
                                .frame = frame,
                                .scale = piranha->scale,
                                .is_flipped = !prv_is_facing_right(piranha)});
}

void piranha_deinit(PiranhaRef piranha) {
  if (!piranha) {
    return;
  }
  free(piranha);
}
