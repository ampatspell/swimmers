#include "pterodactyl.h"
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
  int16_t min_x; // of its top left corner, px, just outside the area
  int16_t max_x;
  int16_t min_y; // of its top left corner, px, before the glide
  int16_t max_y;
  float y;       // of its top left corner, before the glide
  int16_t glide; // px up and down
  uint16_t glide_ms;
  float x;            // of the top left corner, px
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
  pterodactyl->min_x = options.left - width;
  pterodactyl->max_x = options.right;
  pterodactyl->glide = glide;
  pterodactyl->glide_ms = random(MIN_GLIDE_MS, MAX_GLIDE_MS);
  pterodactyl->min_y = options.top + glide;
  pterodactyl->max_y = options.bottom - height - glide;
  pterodactyl->y = prv_random(pterodactyl->min_y, pterodactyl->max_y);

  bool is_right = random(2) == 0;
  float speed = prv_random(MIN_SPEED, MAX_SPEED) * options.scale;
  pterodactyl->x = is_right ? pterodactyl->min_x : pterodactyl->max_x;
  pterodactyl->speed = is_right ? speed : -speed;
  return pterodactyl;
}

// Up and down, px, at `now`.
static float prv_get_glide(PterodactylRef pterodactyl, uint32_t now) {
  return sinf(2 * PI * (now % pterodactyl->glide_ms) / pterodactyl->glide_ms) * pterodactyl->glide;
}

// Now and then a few drops fall from the middle of what it carries.
static void prv_drip(PterodactylRef pterodactyl, uint32_t now, float seconds) {
  pterodactyl->drip -= seconds;
  if (!pterodactyl->blood || pterodactyl->drip > 0) {
    return;
  }
  pterodactyl->drip = random(MIN_DRIP_MS, MAX_DRIP_MS) / 1000.0f;
  SpriteClip *carried = &pterodactyl->carried;
  int16_t feet_x = pterodactyl->speed < 0 ? pterodactyl->width - FEET_X * pterodactyl->scale : FEET_X * pterodactyl->scale;
  float carried_top = pterodactyl->y + prv_get_glide(pterodactyl, now) + FEET_Y * pterodactyl->scale - CARRIED_TOP * carried->scale;
  blood_spurt(pterodactyl->blood, BloodSpurt{.x = pterodactyl->x + feet_x,
                                             .y = carried_top + sprite_get_height(carried->sheet, carried->scale) * 0.6f,
                                             .vx = pterodactyl->speed,
                                             .vy = -(float)CLIMB_SPEED * pterodactyl->scale,
                                             .count = (uint8_t)random(1, DRIP_DROPS + 1),
                                             .speed = (float)DRIP_SPEED * pterodactyl->scale,
                                             .is_up = false});
}

void pterodactyl_move(PterodactylRef pterodactyl, uint32_t now, float seconds) {
  if (!pterodactyl) {
    return;
  }
  pterodactyl->x += pterodactyl->speed * seconds;
  if (pterodactyl->carried.sheet) {
    pterodactyl->y = max(pterodactyl->y - CLIMB_SPEED * pterodactyl->scale * seconds, (float)pterodactyl->min_y);
    prv_drip(pterodactyl, now, seconds);
  } else if (pterodactyl->has_prey) {
    float step = HUNT_SPEED * pterodactyl->scale * seconds;
    float y = pterodactyl->y + constrain(pterodactyl->prey_y - pterodactyl->y, -step, step);
    pterodactyl->y = constrain(y, (float)pterodactyl->min_y, (float)pterodactyl->max_y);
  }
}

void pterodactyl_set_prey(PterodactylRef pterodactyl, const DisplayRect *prey, uint8_t count) {
  if (!pterodactyl) {
    return;
  }
  pterodactyl->has_prey = false;
  float feet_x = pterodactyl->x + FEET_X * pterodactyl->scale;
  float nearest = 0;
  for (int i = 0; prey && i < count; i++) {
    float ahead = (prey[i].x + prey[i].width / 2.0f - feet_x) * (pterodactyl->speed > 0 ? 1 : -1);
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
  float feet_x = pterodactyl->x + FEET_X * pterodactyl->scale;
  float feet_y = pterodactyl->y + FEET_Y * pterodactyl->scale;
  float reach = pterodactyl->width * PTERODACTYL_REACH;
  if (feet_x < prey.x - reach || feet_x > prey.x + prey.width + reach || feet_y < prey.y - reach || feet_y > prey.y + prey.height + reach) {
    return false;
  }
  pterodactyl->carried = carried;
  return true;
}

bool pterodactyl_is_gone(PterodactylRef pterodactyl) {
  if (!pterodactyl) {
    return false;
  }
  return pterodactyl->speed > 0 ? pterodactyl->x >= pterodactyl->max_x : pterodactyl->x <= pterodactyl->min_x;
}

void pterodactyl_draw(PterodactylRef pterodactyl, DisplayRef display, uint32_t now) {
  if (!pterodactyl || !display) {
    return;
  }
  float glide = prv_get_glide(pterodactyl, now);
  bool is_flipped = pterodactyl->speed < 0;
  SpriteClip *carried = &pterodactyl->carried;
  if (carried->sheet) { // behind it, hanging from its feet by the hands
    int16_t feet_x = (is_flipped ? pterodactyl->width - FEET_X * pterodactyl->scale : FEET_X * pterodactyl->scale);
    sprite_draw(
        SpriteDrawOptions{.display = display,
                          .sheet = carried->sheet,
                          .x = (int16_t)(lroundf(pterodactyl->x) + feet_x - sprite_get_width(carried->sheet, carried->scale) / 2),
                          .y = (int16_t)(lroundf(pterodactyl->y + glide) + FEET_Y * pterodactyl->scale - CARRIED_TOP * carried->scale),
                          .animation = carried->animation,
                          .frame = now / FRAME_MS,
                          .scale = carried->scale,
                          .is_flipped = is_flipped});
  }
  sprite_draw(SpriteDrawOptions{.display = display,
                                .sheet = &pterodactyl_sheet,
                                .x = (int16_t)lroundf(pterodactyl->x),
                                .y = (int16_t)lroundf(pterodactyl->y + glide),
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
