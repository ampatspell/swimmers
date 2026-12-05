#pragma once

#include <Arduino_GFX_Library.h>

// The GFX library's display. The base sets it up (base.h) and passes it to the modules that draw.
typedef Arduino_GFX *DisplayRef;

typedef struct {
  int16_t width; // px
  int16_t height;
} DisplaySize;

typedef struct {
  int16_t x; // of the top left corner, px
  int16_t y;
  int16_t width; // px
  int16_t height;
} DisplayRect;

// The display's size as it's turned, in px. {0, 0} for NULL.
inline DisplaySize display_get_size(DisplayRef display) {
  if (!display) {
    return DisplaySize{0, 0};
  }
  return DisplaySize{.width = display->width(), .height = display->height()};
}
