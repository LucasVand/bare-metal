#include "gpio/gpio_hal.h"
#include "gpio_lp.h"
#include "interrupt/interrupt_hal.h"

static bool lp_pins_valid(GpioPinMask pins) {
  return pins && !(pins & ~GPIO_HAL_LP_PIN_MASK);
}

static bool lp_mode_valid(GpioMode mode) {
  return (unsigned)mode <= GPIO_MODE_INPUT_OUTPUT ||
         mode == GPIO_MODE_OUTPUT_OPEN_DRAIN ||
         mode == GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN;
}

bool gpio_lp_configure(const GpioConfig *config) {
  if (!config || !lp_pins_valid(config->pin_mask) ||
      !lp_mode_valid(config->mode) ||
      (unsigned)config->pull > GPIO_PULL_BOTH ||
      (unsigned)config->drive > GPIO_DRIVE_40MA ||
      (unsigned)config->interrupt > GPIO_INTERRUPT_HIGH) {
    return false;
  }

  uint32_t pins = config->pin_mask;
  bool output = config->mode == GPIO_MODE_OUTPUT ||
                config->mode == GPIO_MODE_INPUT_OUTPUT ||
                config->mode == GPIO_MODE_OUTPUT_OPEN_DRAIN ||
                config->mode == GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN;
  bool input = config->mode == GPIO_MODE_INPUT ||
               config->mode == GPIO_MODE_INPUT_OUTPUT ||
               config->mode == GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN;
  bool open_drain = config->mode == GPIO_MODE_OUTPUT_OPEN_DRAIN ||
                    config->mode == GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN;
  GpioHalPadConfig pad = {
      .function = GPIO_LP_IOMUX_FUNCTION_GPIO,
      .active = {.input_enable = input,
                 .pull = config->pull,
                 .drive = config->drive},
  };

  bool enabled = interrupt_global_save_disable();
  gpio_hal_lp_clock_enable(true);
  gpio_hal_lp_output_enable(pins, false);
  if (output) {
    gpio_hal_lp_write(pins, config->initial_level);
  }

  gpio_hal_lp_select(pins, true);
  for (uint32_t remaining = pins; remaining; remaining &= remaining - 1u) {
    unsigned pin = (unsigned)__builtin_ctz(remaining);
    gpio_hal_lp_configure_pin(pin, (GpioHalLpPinConfig){
                                                    .open_drain = open_drain,
                                                    .interrupt =
                                                        GPIO_INTERRUPT_DISABLED,
                                                    .wakeup = false,
                                                });
    gpio_hal_lp_iomux_configure(pin, pad);
  }

  if (output) {
    gpio_hal_lp_output_enable(pins, true);
  }
  gpio_hal_lp_interrupt_clear(pins);
  if (config->interrupt != GPIO_INTERRUPT_DISABLED) {
    for (uint32_t remaining = pins; remaining; remaining &= remaining - 1u) {
      unsigned pin = (unsigned)__builtin_ctz(remaining);
      gpio_hal_lp_configure_pin(pin, (GpioHalLpPinConfig){
                                                    .open_drain = open_drain,
                                                    .interrupt = config->interrupt,
                                                    .wakeup = false,
                                                });
    }
  }
  interrupt_global_restore(enabled);
  return true;
}

bool gpio_lp_set_level(GpioPinMask pin_mask, bool high) {
  if (!lp_pins_valid(pin_mask)) {
    return false;
  }
  gpio_hal_lp_write(pin_mask, high);
  return true;
}

bool gpio_lp_get_level(GpioPinMask pin_mask, bool *high) {
  if (!high || !lp_pins_valid(pin_mask) || (pin_mask & (pin_mask - 1u))) {
    return false;
  }
  *high = (gpio_hal_lp_read_inputs() & pin_mask) != 0;
  return true;
}

bool gpio_lp_toggle_level(GpioPinMask pin_mask) {
  if (!lp_pins_valid(pin_mask)) {
    return false;
  }
  bool enabled = interrupt_global_save_disable();
  uint32_t high = gpio_hal_lp_read_output_latch() & pin_mask;
  if (high) {
    gpio_hal_lp_write(high, false);
  }
  if (high != pin_mask) {
    gpio_hal_lp_write(pin_mask ^ high, true);
  }
  interrupt_global_restore(enabled);
  return true;
}

bool gpio_lp_interrupt_enable(GpioPinMask pin_mask, bool enable) {
  if (!lp_pins_valid(pin_mask)) {
    return false;
  }
  for (uint32_t remaining = pin_mask; remaining; remaining &= remaining - 1u) {
    unsigned pin = (unsigned)__builtin_ctz(remaining);
    if (!gpio_hal_lp_interrupt_enable(pin, enable)) {
      return false;
    }
  }
  return true;
}

GpioPinMask gpio_lp_interrupt_pending(void) {
  return gpio_hal_lp_interrupt_status();
}

void gpio_lp_interrupt_clear(GpioPinMask pin_mask) {
  gpio_hal_lp_interrupt_clear(pin_mask & GPIO_HAL_LP_PIN_MASK);
}
