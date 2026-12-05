#include "pterodactyl.h"
#include "../base/point.h"
#include "../base/util.h"
#include "../sprites/generated/pterodactyl.h"

#define FRAME_MS 110 // how long each frame of the animation shows

#define MIN_SPEED 30 // px a second, along x
#define MAX_SPEED 55

#define CLIMB_SPEED 8   // px a second, up, at scale 1, while it carries prey
#define HUNT_SPEED 6    // px a second, up or down, at scale 1, toward prey ahead of it (pterodactyl_set_prey)
#define HUNT_DEPTH 0.4f // of the prey's height, from its top: where its feet aim

// In its frame at scale 1, px.
#define FEET_X 28 // where it holds prey, under its belly
#define FEET_Y 34
#define CARRIED_TOP 8 // of what it carries, from the top of its frame: where its hands are

// Blood that drips from what it carries (blood.h), at scale 1.
#define MIN_DRIP_MS 30 // between drips
#define MAX_DRIP_MS 110
#define DRIP_DROPS 3  // the most at once
#define DRIP_SPEED 25 // px a second, the most, besides its own

#define GLIDE_HEIGHT 4    // px up and down, at scale 1
#define MIN_GLIDE_MS 2000 // for once up and down
#define MAX_GLIDE_MS 3500

struct Pterodactyl {
  uint8_t scale;
  int16_t width; // px
  Point min;     // of its top left corner, px: x just outside the area, y before the glide
  Point max;
  int16_t glide; // px up and down
  uint16_t glide_ms;
  Point position;     // of the top left corner, px, before the glide
  float speed;        // along x, negative is left
  SpriteClip carried; // without a sheet when it carries nothing
  BloodRef blood;     // not owned; NULL: what it carries doesn't bleed
  float drip;         // seconds until what it carries drips next
  bool has_prey;      // ahead of it, that it goes after
  float prey_y;       // where its top left corner would be to meet it, px
};

static float prv_random(float from, float to) {
  return from + (to - from) * random(1001) / 1000.0f;
}

PterodactylRef pterodactyl_init(PterodactylOptions options) {
  GUARD_OPTIONS(options.scale >= 1 && options.scale <= SPRITE_MAX_SCALE, "Pterodactyl scale must be 1 to %d", SPRITE_MAX_SCALE);
  int16_t width = sprite_get_width(&pterodactyl_sheet, options.scale);
  int16_t height = sprite_get_height(&pterodactyl_sheet, options.scale);
  int16_t glide = GLIDE_HEIGHT * options.scale;
  GUARD_OPTIONS(options.left < options.right && options.top + height + 2 * glide <= options.bottom, "Pterodactyl doesn't fit in its area");

  ALLOC_REF(PterodactylRef, pterodactyl);
  pterodactyl->scale = options.scale;
  pterodactyl->blood = options.blood;
  pterodactyl->width = width;
  pterodactyl->min.x = options.left - width;
  pterodactyl->max.x = options.right;
  pterodactyl->glide = glide;
  pterodactyl->glide_ms = random(MIN_GLIDE_MS, MAX_GLIDE_MS);
  pterodactyl->min.y = options.top + glide;
  pterodactyl->max.y = options.bottom - height - glide;
  pterodactyl->position.y = prv_random(pterodactyl->min.y, pterodactyl->max.y);

  bool is_right = random(2) == 0;
  float speed = prv_random(MIN_SPEED, MAX_SPEED) * options.scale;
  pterodactyl->position.x = is_right ? pterodactyl->min.x : pterodactyl->max.x;
  pterodactyl->speed = is_right ? speed : -speed;
  return pterodactyl;
}

// Up and down, px, at `now`.
static float prv_get_glide(PterodactylRef pterodactyl, uint32_t now) {
  return sinf(2 * PI * (now % pterodactyl->glide_ms) / pterodactyl->glide_ms) * pterodactyl->glide;
}

// Where its feet are, px, before the glide: under its belly, whichever way it faces.
static Point prv_get_feet(PterodactylRef pterodactyl) {
  int16_t feet_x = pterodactyl->speed < 0 ? pterodactyl->width - FEET_X * pterodactyl->scale : FEET_X * pterodactyl->scale;
  return Point{
      .x = pterodactyl->position.x + feet_x,
      .y = pterodactyl->position.y + FEET_Y * pterodactyl->scale,
  };
}

// Now and then a few drops fall from the middle of what it carries.
static void prv_drip(PterodactylRef pterodactyl, uint32_t now, float seconds) {
  pterodactyl->drip -= seconds;
  if (!pterodactyl->blood || pterodactyl->drip > 0) {
    return;
  }
  pterodactyl->drip = random(MIN_DRIP_MS, MAX_DRIP_MS) / 1000.0f;
  SpriteClip *carried = &pterodactyl->carried;
  Point feet = prv_get_feet(pterodactyl);
  float carried_top = feet.y + prv_get_glide(pterodactyl, now) - CARRIED_TOP * carried->scale;
  Point position = {
      .x = feet.x,
      .y = carried_top + sprite_get_height(carried->sheet, carried->scale) * 0.6f,
  };
  Point velocity = {
      .x = pterodactyl->speed,
      .y = -(float)CLIMB_SPEED * pterodactyl->scale,
  };
  blood_spurt(pterodactyl->blood, BloodSpurt{
                                      .position = position,
                                      .velocity = velocity,
                                      .count = (uint8_t)random(1, DRIP_DROPS + 1),
                                      .speed = (float)DRIP_SPEED * pterodactyl->scale,
                                      .is_up = false,
                                  });
}

void pterodactyl_move(PterodactylRef pterodactyl, uint32_t now, float seconds) {
  if (!pterodactyl) {
    return;
  }
  pterodactyl->position.x += pterodactyl->speed * seconds;
  if (pterodactyl->carried.sheet) {
    pterodactyl->position.y = max(pterodactyl->position.y - CLIMB_SPEED * pterodactyl->scale * seconds, pterodactyl->min.y);
    prv_drip(pterodactyl, now, seconds);
  } else if (pterodactyl->has_prey) {
    float step = HUNT_SPEED * pterodactyl->scale * seconds;
    float y = pterodactyl->position.y + constrain(pterodactyl->prey_y - pterodactyl->position.y, -step, step);
    pterodactyl->position.y = constrain(y, pterodactyl->min.y, pterodactyl->max.y);
  }
}

void pterodactyl_set_prey(PterodactylRef pterodactyl, const DisplayRect *prey, uint8_t count) {
  if (!pterodactyl) {
    return;
  }
  pterodactyl->has_prey = false;
  Point feet = prv_get_feet(pterodactyl);
  float nearest = 0;
  for (int i = 0; prey && i < count; i++) {
    float ahead = (prey[i].x + prey[i].width / 2.0f - feet.x) * (pterodactyl->speed > 0 ? 1 : -1);
    if (ahead > 0 && (!pterodactyl->has_prey || ahead < nearest)) {
      pterodactyl->has_prey = true;
      pterodactyl->prey_y = prey[i].y + prey[i].height * HUNT_DEPTH - FEET_Y * pterodactyl->scale;
      nearest = ahead;
    }
  }
}

bool pterodactyl_snatch(PterodactylRef pterodactyl, DisplayRect prey, SpriteClip carried) {
  if (!pterodactyl || pterodactyl->carried.sheet || !carried.sheet) {
    return false;
  }
  Point feet = prv_get_feet(pterodactyl);
  float reach = pterodactyl->width * PTERODACTYL_REACH;
  if (feet.x < prey.x - reach || feet.x > prey.x + prey.width + reach || feet.y < prey.y - reach || feet.y > prey.y + prey.height + reach) {
    return false;
  }
  pterodactyl->carried = carried;
  return true;
}

bool pterodactyl_is_gone(PterodactylRef pterodactyl) {
  if (!pterodactyl) {
    return false;
  }
  return pterodactyl->speed > 0 ? pterodactyl->position.x >= pterodactyl->max.x : pterodactyl->position.x <= pterodactyl->min.x;
}

void pterodactyl_draw(PterodactylRef pterodactyl, DisplayRef display, uint32_t now) {
  if (!pterodactyl || !display) {
    return;
  }
  float glide = prv_get_glide(pterodactyl, now);
  bool is_flipped = pterodactyl->speed < 0;
  SpriteClip *carried = &pterodactyl->carried;
  if (carried->sheet) { // behind it, hanging from its feet by the hands
    Point feet = prv_get_feet(pterodactyl);
    sprite_draw(SpriteDrawOptions{.display = display,
                                  .sheet = carried->sheet,
                                  .x = (int16_t)(lroundf(feet.x) - sprite_get_width(carried->sheet, carried->scale) / 2),
                                  .y = (int16_t)(lroundf(feet.y + glide) - CARRIED_TOP * carried->scale),
                                  .animation = carried->animation,
                                  .frame = now / FRAME_MS,
                                  .scale = carried->scale,
                                  .is_flipped = is_flipped});
  }
  sprite_draw(SpriteDrawOptions{.display = display,
                                .sheet = &pterodactyl_sheet,
                                .x = (int16_t)lroundf(pterodactyl->position.x),
                                .y = (int16_t)lroundf(pterodactyl->position.y + glide),
                                .animation = PTERODACTYL_ANIMATION_FLY,
                                .frame = now / FRAME_MS,
                                .scale = pterodactyl->scale,
                                .is_flipped = is_flipped});
}

void pterodactyl_deinit(PterodactylRef pterodactyl) {
  if (!pterodactyl) {
    return;
  }
  free(pterodactyl);
}
