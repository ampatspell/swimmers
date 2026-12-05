#pragma once

#include "display.h"

typedef struct Canvas *CanvasRef; // opaque: struct is only defined in canvas.cpp

typedef struct {
  int16_t width;  // px, > 0
  int16_t height; // px, > 0
} CanvasOptions;

// An off-screen buffer to draw on like on the display, to show a picture only once it's finished. It takes
// width * height * 2 bytes of RAM: 110 KB for the whole display. Its pixels are undefined until they're drawn. Returns
// NULL if a size isn't > 0 or allocation fails. Owned by the module that creates it.
CanvasRef canvas_init(CanvasOptions options);

// Draws on the canvas. Owned by the canvas. NULL for NULL.
DisplayRef canvas_get_display(CanvasRef canvas);

// Draws the whole canvas on a display, with its top left corner at x, y; what's outside the display is cut off. Blocks
// until it's sent: about 25 ms for the whole display. No-op for a NULL canvas or display.
void canvas_draw(CanvasRef canvas, DisplayRef display, int16_t x, int16_t y);

// Sends the canvas over the serial log as a screenshot: a line "SCREENSHOT <width> <height>", then width * height RGB565
// pixels, 2 bytes each, low byte first, row by row from the top left. tools/screenshot.py reads it. Blocks until it's
// sent. No-op for NULL.
void canvas_send(CanvasRef canvas);

void canvas_deinit(CanvasRef canvas);
