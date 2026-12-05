#pragma once

#include "display.h"
#include "rgb_led.h"
#include "temperature.h"

typedef struct Base *BaseRef; // opaque: struct is only defined in base.cpp

// The foundation: sets up the serial log and the display, owns the RGB LED, the temperature sensor and the app.
// Also seeds random(). Create only one; returns NULL if the display doesn't start or allocation fails. If the LED
// doesn't start, it goes on without it. First waits up to 2 s for the serial log to be read. Owned by the sketch
// (swimmers.ino): setup() creates it, and it lives as long as the board runs.
BaseRef base_init(void);

// Call from loop(). Updates the temperature, then updates and draws the app, then sends a screenshot if one was asked
// for over serial (tools/screenshot.py). No-op for NULL.
void base_loop(BaseRef base);

// The display, set up, cleared to BACKGROUND_COLOR (app.h) and ready to draw on before the app is created. Don't free
// it. NULL for NULL.
DisplayRef base_get_display(BaseRef base);

// The RGB LED on the board, switched off at startup. Owned by the base. NULL for NULL, and if it didn't start;
// rgb_led_set_color takes that too.
RgbLedRef base_get_rgb_led(BaseRef base);

// The chip's temperature sensor. Owned by the base, which also updates it. NULL for NULL.
TemperatureRef base_get_temperature(BaseRef base);

void base_deinit(BaseRef base);
