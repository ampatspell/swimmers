#pragma once

#include <Arduino.h>

typedef struct Temperature *TemperatureRef; // opaque: struct is only defined in temperature.cpp

typedef struct {
  uint32_t interval_ms; // between readings, > 0
} TemperatureOptions;

// The RP2350's built-in temperature sensor, read through the ADC. It measures the chip, which is warmer than the room,
// in steps of about 0.5 °C, and can be several degrees off: good for changes rather than exact values. Takes the first
// reading right away. Returns NULL if the interval is 0 or allocation fails. Owned by the base (base.h).
TemperatureRef temperature_init(TemperatureOptions options);

// Takes a new reading if the interval has passed, which blocks for about 1 ms. Called by the base on every loop. No-op
// for NULL.
void temperature_update(TemperatureRef temperature);

// The last reading, in °C. 0 for NULL.
float temperature_get_celsius(TemperatureRef temperature);

void temperature_deinit(TemperatureRef temperature);
