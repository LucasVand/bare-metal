#include "gpio.h"
#include "gpio_lp.h"

bool gpio_lp_configure(const GpioConfig *config) {
  return gpio_configure(config);
}

bool gpio_lp_set_level(GpioPinMask pin_mask, bool high) {
  return gpio_set_level(pin_mask, high);
}

bool gpio_lp_get_level(GpioPinMask pin_mask, bool *high) {
  return gpio_get_level(pin_mask, high);
}

bool gpio_lp_toggle_level(GpioPinMask pin_mask) {
  return gpio_toggle_level(pin_mask);
}

bool gpio_lp_interrupt_enable(GpioPinMask pin_mask, bool enable) {
  return gpio_interrupt_enable(pin_mask, enable);
}

GpioPinMask gpio_lp_interrupt_pending(void) {
  return gpio_interrupt_pending();
}

void gpio_lp_interrupt_clear(GpioPinMask pin_mask) {
  gpio_interrupt_clear(pin_mask);
}
