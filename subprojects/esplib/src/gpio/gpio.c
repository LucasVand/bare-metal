#include "gpio.h"
#include "interrupt/interrupt_hal.h"

enum {
  MODE_INPUT_BIT = GPIO_MODE_INPUT,
  MODE_OUTPUT_BIT = GPIO_MODE_OUTPUT,
  MODE_OPEN_DRAIN_BIT = GPIO_MODE_OUTPUT_OPEN_DRAIN ^ GPIO_MODE_OUTPUT,
};

static bool mode_valid(GpioMode mode) {
  return (unsigned)mode <= GPIO_MODE_INPUT_OUTPUT ||
         mode == GPIO_MODE_OUTPUT_OPEN_DRAIN ||
         mode == GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN;
}

static bool pins_valid(GpioPinMask pins) {
  return pins && !(pins & ~GPIO_HAL_PIN_MASK);
}

bool gpio_configure(const GpioConfig *config) {
  if (!config || !pins_valid(config->pin_mask) ||
      !mode_valid(config->mode) || (unsigned)config->pull > GPIO_PULL_BOTH ||
      (unsigned)config->drive > GPIO_DRIVE_40MA ||
      (unsigned)config->interrupt > GPIO_INTERRUPT_HIGH) {
    return false;
  }

  uint32_t pins = config->pin_mask;
  bool output = (config->mode & MODE_OUTPUT_BIT) != 0;
  GpioHalPadConfig pad = {
      .function = GPIO_IOMUX_FUNCTION_GPIO,
      .active = {.input_enable = (config->mode & MODE_INPUT_BIT) != 0,
                 .pull = config->pull,
                 .drive = config->drive},
  };
  GpioHalPinConfig pin_config = {
      .open_drain = (config->mode & MODE_OPEN_DRAIN_BIT) != 0,
  };

  bool enabled = interrupt_global_save_disable();
  gpio_hal_output_enable(pins, false);
  if (output) {
    gpio_hal_write(pins, config->initial_level);
  }

  for (uint32_t remaining = pins; remaining; remaining &= remaining - 1u) {
    unsigned pin = (unsigned)__builtin_ctz(remaining);
    gpio_hal_configure_interrupt(pin, GPIO_INTERRUPT_DISABLED,
                                 GPIO_IRQ_ROUTE_NONE);
    gpio_hal_route_output(pin, GPIO_MATRIX_OUT_SOFTWARE, false, true, false);
    gpio_hal_configure_pin(pin, pin_config);
    gpio_hal_iomux_configure(pin, pad, config->input_filter);
  }

  if (pins & GPIO_HAL_LP_PIN_MASK) {
    gpio_hal_lp_select(pins, false);
  }
  if (pins & (GPIO_MASK_12 | GPIO_MASK_13)) {
    gpio_hal_usb_pullup(true, false);
    gpio_hal_usb_pad_enable(false);
  }
  if (output) {
    gpio_hal_output_enable(pins, true);
  }

  gpio_hal_interrupt_clear(pins);
  if (config->interrupt != GPIO_INTERRUPT_DISABLED) {
    for (uint32_t remaining = pins; remaining; remaining &= remaining - 1u) {
      unsigned pin = (unsigned)__builtin_ctz(remaining);
      gpio_hal_configure_interrupt(pin, config->interrupt, GPIO_IRQ_ROUTE_CPU);
    }
  }
  interrupt_global_restore(enabled);
  return true;
}

bool gpio_set_level(GpioPinMask pin_mask, bool high) {
  if (!pins_valid(pin_mask)) {
    return false;
  }
  gpio_hal_write(pin_mask, high);
  return true;
}

bool gpio_get_level(GpioPinMask pin_mask, bool *high) {
  if (!high || !pins_valid(pin_mask) || (pin_mask & (pin_mask - 1u))) {
    return false;
  }
  *high = (gpio_hal_read_inputs() & pin_mask) != 0;
  return true;
}

bool gpio_toggle_level(GpioPinMask pin_mask) {
  if (!pins_valid(pin_mask)) {
    return false;
  }
  bool enabled = interrupt_global_save_disable();
  uint32_t high = gpio_hal_read_output_latch() & pin_mask;
  if (high) {
    gpio_hal_write(high, false);
  }
  if (high != pin_mask) {
    gpio_hal_write(pin_mask ^ high, true);
  }
  interrupt_global_restore(enabled);
  return true;
}

bool gpio_interrupt_enable(GpioPinMask pin_mask, bool enable) {
  if (!pins_valid(pin_mask)) {
    return false;
  }
  for (uint32_t pins = pin_mask; pins; pins &= pins - 1u) {
    if (!gpio_hal_cpu_interrupt_enable((unsigned)__builtin_ctz(pins), enable)) {
      return false;
    }
  }
  return true;
}

GpioPinMask gpio_interrupt_pending(void) {
  return gpio_hal_cpu_interrupt_status();
}

void gpio_interrupt_clear(GpioPinMask pin_mask) {
  gpio_hal_interrupt_clear(pin_mask);
}
