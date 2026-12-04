#include "canvas.h"
#include "util.h"

// The library's canvas, allocated like the other modules' structs: new returns NULL if there's no memory. The library's
// destructor frees the pixels.
class HeapCanvas final : public Arduino_Canvas {
public:
  HeapCanvas(int16_t width, int16_t height) : Arduino_Canvas(width, height, NULL) {
  }

  static void *operator new(size_t size) noexcept {
    return calloc(1, size);
  }

  static void operator delete(void *canvas) {
    free(canvas);
  }
};

struct Canvas {
  HeapCanvas *display;
};

CanvasRef canvas_init(CanvasOptions options) {
  GUARD_OPTIONS(options.width > 0 && options.height > 0, "Canvas size must be > 0");
  ALLOC_REF(CanvasRef, canvas);
  canvas->display = new HeapCanvas(options.width, options.height);
  bool is_ready = canvas->display && canvas->display->begin();
  if (!is_ready) {
    LOG_ERROR("Failed to allocate a %d x %d canvas", options.width, options.height);
  }
  GUARD_INIT(is_ready, canvas_deinit, canvas);
  return canvas;
}

DisplayRef canvas_get_display(CanvasRef canvas) {
  return canvas ? canvas->display : NULL;
}

void canvas_draw(CanvasRef canvas, DisplayRef display, int16_t x, int16_t y) {
  if (!canvas || !display) {
    return;
  }
  display->draw16bitRGBBitmap(x, y, canvas->display->getFramebuffer(), canvas->display->width(),
                              canvas->display->height());
}

void canvas_deinit(CanvasRef canvas) {
  if (!canvas) {
    return;
  }
  delete canvas->display;
  free(canvas);
}
