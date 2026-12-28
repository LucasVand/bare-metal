

#include "gpio.h"
#include "gpio/gpio_config.h"
#include "gpio/gpio_hal.h"
#include "gpio/gpio_pin_mask.h"
#include "interrupt.h"
#include "stdio.h"
#include "systimer.h"
#include "task.h"

int count = 0;
int last_time = 0;
void isr(void *arg) {

  gpio_interrupt_clear(GPIO_MASK_0);
  if (systimer_now() - last_time < systimer_ticks_to_ms(30)) {
    return;
  }
  gpio_toggle_level(GPIO_MASK_1);

  count++;
}

void main() {

  PRINTLN("please work and print");
  gpio_pin_mode(GPIO_MASK_1, GPIO_MODE_OUTPUT);
  GpioConfig g = (GpioConfig){.pin_mask = GPIO_MASK_0,
                              .mode = GPIO_MODE_INPUT,
                              .pull = GPIO_PULL_DOWN,
                              .interrupt = GPIO_INTERRUPT_RISING,
                              .input_filter = true};

  if (!gpio_configure(&g)) {
    PRINTLN("register failed, gpio0");
    return;
  }

  IRQConfigIsr c = {
      .line = 10,
      .irq_priority = 10,
      .source = INTERRUPT_SOURCE_GPIO,
      .trigger = INTERRUPT_LEVEL,
      .isr = isr,
  };
  if (!irq_register_isr(&c)) {
    PRINTLN("register isr failed");
    return;
  }

  gpio_interrupt_enable(GPIO_MASK_0, true);
  PRINTLN("all registered");
}
