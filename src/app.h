#pragma once

#include "base/base.h"

#define BACKGROUND_COLOR RGB565(0, 20, 70) // dark blue; the base clears the display to it

typedef struct App *AppRef; // opaque: struct is only defined in app.cpp

typedef struct {
  BaseRef base; // its display and temperature have to be set up already; not owned, must outlive the app
} AppOptions;

// What the device does, on top of the base: tests the board. Shows a fish swimming around, and logs the status with the
// chip's temperature every second. Draws nothing until app_draw. Returns NULL without a base or if allocation fails.
// Owned by the base (base.h).
AppRef app_init(AppOptions options);

// State and the log, no drawing. Called by the base on every loop, before app_draw. No-op for NULL.
void app_update(AppRef app);

// Draws what changed since the last call, if anything. Called by the base on every loop. No-op for NULL.
void app_draw(AppRef app);

void app_deinit(AppRef app);
