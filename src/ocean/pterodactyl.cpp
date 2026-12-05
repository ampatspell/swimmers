#include "pterodactyl.h"
#include "../base/util.h"
#include "../sprites/generated/pterodactyl.h"

#define FRAME_MS 110 // how long each frame of the animation shows

#define MIN_SPEED 30 // px a second, along x
#define MAX_SPEED 55

#define GLIDE_HEIGHT 4    // px up and down, at scale 1
#define MIN_GLIDE_MS 2000 // for once up and down
#define MAX_GLIDE_MS 3500

struct Pterodactyl {
  uint8_t scale;
  int16_t width; // px
  int16_t min_x; // of its top left corner, px, just outside the area
  int16_t max_x;
  int16_t y;     // of its top left corner, before the glide
  int16_t glide; // px up and down
  uint16_t glide_ms;
  float x;     // of the top left corner, px
  float speed; // along x, negative is left
};

static float prv_random(float from, float to) {
  return from + (to - from) * random(1001) / 1000.0f;
}

PterodactylRef pterodactyl_init(PterodactylOptions options) {
  GUARD_OPTIONS(options.scale >= 1 && options.scale <= SPRITE_MAX_SCALE, "Pterodactyl scale must be 1 to %d",
                SPRITE_MAX_SCALE);
  int16_t width = sprite_get_width(&pterodactyl_sheet, options.scale);
  int16_t height = sprite_get_height(&pterodactyl_sheet, options.scale);
  int16_t glide = GLIDE_HEIGHT * options.scale;
  GUARD_OPTIONS(options.left < options.right && options.top + height + 2 * glide <= options.bottom,
                "Pterodactyl doesn't fit in its area");

  ALLOC_REF(PterodactylRef, pterodactyl);
  pterodactyl->scale = options.scale;
  pterodactyl->width = width;
  pterodactyl->min_x = options.left - width;
  pterodactyl->max_x = options.right;
  pterodactyl->glide = glide;
  pterodactyl->glide_ms = random(MIN_GLIDE_MS, MAX_GLIDE_MS);
  pterodactyl->y = lroundf(prv_random(options.top + glide, options.bottom - height - glide));

  bool is_right = random(2) == 0;
  float speed = prv_random(MIN_SPEED, MAX_SPEED) * options.scale;
  pterodactyl->x = is_right ? pterodactyl->min_x : pterodactyl->max_x;
  pterodactyl->speed = is_right ? speed : -speed;
  return pterodactyl;
}

void pterodactyl_move(PterodactylRef pterodactyl, float seconds) {
  if (!pterodactyl) {
    return;
  }
  pterodactyl->x += pterodactyl->speed * seconds;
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
  float glide = sinf(2 * PI * (now % pterodactyl->glide_ms) / pterodactyl->glide_ms) * pterodactyl->glide;
  sprite_draw(SpriteDrawOptions{.display = display,
                                .sheet = &pterodactyl_sheet,
                                .x = (int16_t)lroundf(pterodactyl->x),
                                .y = (int16_t)lroundf(pterodactyl->y + glide),
                                .animation = PTERODACTYL_ANIMATION_FLY,
                                .frame = now / FRAME_MS,
                                .scale = pterodactyl->scale,
                                .is_flipped = pterodactyl->speed < 0});
}

void pterodactyl_deinit(PterodactylRef pterodactyl) {
  if (!pterodactyl) {
    return;
  }
  free(pterodactyl);
}
