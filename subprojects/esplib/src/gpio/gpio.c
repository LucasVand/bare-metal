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

bool gpio_configure(const GpioConfig *config) {
  if (!config || !config->pin_mask || (config->pin_mask & ~GPIO_HAL_PIN_MASK) ||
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
  if (pins & ((1u << 12) | (1u << 13))) {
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

bool gpio_set_level(unsigned pin, bool high) {
  if (pin >= GPIO_HAL_PIN_COUNT) {
    return false;
  }
  gpio_hal_write(1u << pin, high);
  return true;
}

bool gpio_get_level(unsigned pin, bool *high) {
  if (pin >= GPIO_HAL_PIN_COUNT || !high) {
    return false;
  }
  *high = (gpio_hal_read_inputs() & (1u << pin)) != 0;
  return true;
}

bool gpio_toggle_level(unsigned pin) {
  if (pin >= GPIO_HAL_PIN_COUNT) {
    return false;
  }
  uint32_t mask = 1u << pin;
  bool enabled = interrupt_global_save_disable();
  gpio_hal_write(mask, (gpio_hal_read_output_latch() & mask) == 0);
  interrupt_global_restore(enabled);
  return true;
}

bool gpio_interrupt_enable(unsigned pin, bool enable) {
  return gpio_hal_cpu_interrupt_enable(pin, enable);
}

uint32_t gpio_interrupt_pending(void) {
  return gpio_hal_cpu_interrupt_status();
}

void gpio_interrupt_clear(uint32_t pin_mask) {
  gpio_hal_interrupt_clear(pin_mask);
}
