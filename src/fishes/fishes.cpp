#include "fishes.h"
#include "../base/util.h"

#define SIZE PIRANHA_32X32_SIZE // px, width and height of a sprite
#define TRANSPARENT 0           // palette index

struct Fishes {
  const uint16_t *palette; // RGB565, by palette index; not owned
};

// One row of the sprite, as a rectangle for each run of pixels with the same colour. Skips the transparent ones.
static void prv_draw_row(FishesRef fishes, const FishesDrawOptions *options, const uint8_t *indexes, int y) {
  int scale = options->scale;
  int end;
  for (int start = 0; start < SIZE; start = end) {
    uint8_t index = indexes[start];
    end = start + 1;
    while (end < SIZE && indexes[end] == index) {
      end++;
    }
    if (index == TRANSPARENT) {
      continue;
    }
    int column = options->is_right ? start : SIZE - end; // it faces right in the data
    options->display->fillRect(options->x + column * scale, y, (end - start) * scale, scale, fishes->palette[index]);
  }
}

FishesRef fishes_init(void) {
  ALLOC_REF(FishesRef, fishes);
  fishes->palette = piranha_32x32_palette;
  return fishes;
}

void fishes_draw(FishesRef fishes, FishesDrawOptions options) {
  if (!fishes || !options.display || options.animation >= FISH_ANIMATION_COUNT || options.scale < 1 ||
      options.scale > FISHES_MAX_SCALE) {
    return;
  }
  const uint8_t *sprite = piranha_32x32_data[options.animation][options.frame % FISHES_FRAME_COUNT];
  for (int row = 0; row < SIZE; row++) {
    prv_draw_row(fishes, &options, &sprite[row * SIZE], options.y + row * options.scale);
  }
}

int16_t fishes_get_size(FishesRef fishes, uint8_t scale) {
  return fishes ? SIZE * scale : 0;
}

void fishes_deinit(FishesRef fishes) {
  if (!fishes) {
    return;
  }
  free(fishes);
}
