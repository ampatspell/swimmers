#include "rgb_led.h"
#include "util.h"
#include <hardware/clocks.h>
#include <hardware/pio.h>

#define BIT_HZ 800000
#define CYCLES_PER_BIT 10 // of the PIO program

struct RgbLed {
  PIO pio;
  uint sm;
  uint offset;     // of the program in the PIO's memory
  bool is_claimed; // whether there's a state machine and program to free
  bool is_sent;    // whether color has been sent; false until the first one
  RgbLedColor color;
};

// Standard WS2812 PIO program: 10 cycles per bit, one side-set pin.
static const uint16_t s_instructions[] = {0x6221, 0x1123, 0x1400, 0xa442};
static const pio_program_t s_program = {
    .instructions = s_instructions,
    .length = 4,
    .origin = -1,
};

static void prv_start(RgbLedRef led, int pin) {
  pio_gpio_init(led->pio, pin);
  pio_sm_set_consecutive_pindirs(led->pio, led->sm, pin, 1, true);

  pio_sm_config config = pio_get_default_sm_config();
  sm_config_set_wrap(&config, led->offset, led->offset + s_program.length - 1);
  sm_config_set_sideset(&config, 1, false, false);
  sm_config_set_sideset_pins(&config, pin);
  sm_config_set_out_shift(&config, false, true, 24);
  sm_config_set_fifo_join(&config, PIO_FIFO_JOIN_TX);
  sm_config_set_clkdiv(&config, clock_get_hz(clk_sys) / ((float)BIT_HZ * CYCLES_PER_BIT));
  pio_sm_init(led->pio, led->sm, led->offset, &config);
  pio_sm_set_enabled(led->pio, led->sm, true);
}

RgbLedRef rgb_led_init(RgbLedOptions options) {
  GUARD_OPTIONS(options.pin >= 0, "RGB LED needs a pin");
  ALLOC_REF(RgbLedRef, led);

  led->is_claimed = pio_claim_free_sm_and_add_program(&s_program, &led->pio, &led->sm, &led->offset);
  if (!led->is_claimed) {
    LOG_ERROR("No free PIO state machine for the RGB LED");
  }
  GUARD_INIT(led->is_claimed, rgb_led_deinit, led);

  prv_start(led, options.pin);
  return led;
}

void rgb_led_set_color(RgbLedRef led, RgbLedColor color) {
  if (!led) {
    return;
  }
  if (led->is_sent && led->color.r == color.r && led->color.g == color.g && led->color.b == color.b) {
    return;
  }
  led->color = color;
  led->is_sent = true;
  uint32_t grb = ((uint32_t)color.g << 16) | ((uint32_t)color.r << 8) | color.b;
  pio_sm_put_blocking(led->pio, led->sm, grb << 8); // the program sends the upper 24 bits
}

void rgb_led_deinit(RgbLedRef led) {
  if (!led) {
    return;
  }
  if (led->is_claimed) {
    pio_sm_set_enabled(led->pio, led->sm, false);
    pio_remove_program_and_unclaim_sm(&s_program, led->pio, led->sm, led->offset);
  }
  free(led);
}
