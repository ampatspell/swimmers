#include "sprite.h"
#include "../base/util.h"

#define TRANSPARENT 0 // palette index

// One row of the frame, as a rectangle for each run of pixels with the same colour. Skips the transparent ones.
static void prv_draw_row(const SpriteDrawOptions *options, const uint8_t *indexes, int y) {
  const SpriteSheet *sheet = options->sheet;
  int width = sheet->width;
  int scale = options->scale;
  int end;
  for (int start = 0; start < width; start = end) {
    uint8_t index = indexes[start];
    end = start + 1;
    while (end < width && indexes[end] == index) {
      end++;
    }
    if (index == TRANSPARENT) {
      continue;
    }
    int column = options->is_flipped ? width - end : start;
    options->display->fillRect(options->x + column * scale, y, (end - start) * scale, scale, sheet->palette[index]);
  }
}

void sprite_draw(SpriteDrawOptions options) {
  const SpriteSheet *sheet = options.sheet;
  if (!options.display || !sheet || options.animation >= sheet->animation_count || options.scale < 1 ||
      options.scale > SPRITE_MAX_SCALE) {
    return;
  }
  const SpriteAnimation *animation = &sheet->animations[options.animation];
  uint32_t pixels = sheet->width * sheet->height;
  const uint8_t *frame = &sheet->frames[(animation->first + options.frame % animation->count) * pixels];
  for (int row = 0; row < sheet->height; row++) {
    prv_draw_row(&options, &frame[row * sheet->width], options.y + row * options.scale);
  }
}

int16_t sprite_get_width(const SpriteSheet *sheet, uint8_t scale) {
  return sheet ? sheet->width * scale : 0;
}

int16_t sprite_get_height(const SpriteSheet *sheet, uint8_t scale) {
  return sheet ? sheet->height * scale : 0;
}
