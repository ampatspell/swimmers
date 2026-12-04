#pragma once

#include <Arduino.h>

typedef struct RgbLed *RgbLedRef; // opaque: struct is only defined in rgb_led.cpp

// Brightness of each colour, 0 to 255.
typedef struct {
  uint8_t r;
  uint8_t g;
  uint8_t b;
} RgbLedColor;

typedef struct {
  int pin; // GPIO of the LED's data line
} RgbLedOptions;

// A single WS2812 LED, driven by a PIO state machine. Sends nothing until the first rgb_led_set_color: after a reset
// without a power cycle the LED still shows its last colour. Returns NULL if the pin is negative, no state machine or
// program space is free, or allocation fails. Owned by the base (base.h).
RgbLedRef rgb_led_init(RgbLedOptions options);

// Sends the colour if it's another one than the last. The LED needs about 0.3 ms between colours to tell them apart, so
// don't set them in quick succession. No-op for NULL.
void rgb_led_set_color(RgbLedRef led, RgbLedColor color);

// Frees the state machine. The LED keeps its colour.
void rgb_led_deinit(RgbLedRef led);
