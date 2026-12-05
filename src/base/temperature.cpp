#include "temperature.h"
#include "util.h"

struct Temperature {
  uint32_t interval_ms;
  uint32_t last_ms; // when celsius was read
  float celsius;
};

static void prv_read(TemperatureRef temperature, uint32_t now) {
  temperature->last_ms = now;
  temperature->celsius = analogReadTemp();
}

TemperatureRef temperature_init(TemperatureOptions options) {
  GUARD_OPTIONS(options.interval_ms > 0, "Temperature interval must be > 0");
  ALLOC_REF(TemperatureRef, temperature);
  temperature->interval_ms = options.interval_ms;
  prv_read(temperature, millis());
  return temperature;
}

void temperature_update(TemperatureRef temperature) {
  if (!temperature) {
    return;
  }
  uint32_t now = millis();
  if (!has_elapsed(now, temperature->last_ms, temperature->interval_ms)) {
    return;
  }
  prv_read(temperature, now);
}

float temperature_get_celsius(TemperatureRef temperature) {
  return temperature ? temperature->celsius : 0;
}

void temperature_deinit(TemperatureRef temperature) {
  if (!temperature) {
    return;
  }
  free(temperature);
}
