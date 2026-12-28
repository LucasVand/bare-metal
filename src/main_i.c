

#include "gpio.h"
#include "gpio/gpio_config.h"
#include "gpio/gpio_hal.h"
#include "gpio/gpio_pin_mask.h"
#include "interrupt.h"
#include "stdio.h"
#include "systimer.h"
#include "task.h"
#include "uart.h"
#include "uart/uart_hal.h"
#include "usb_serial.h"
#include "usb_serial_console.h"
#include "usb_serial_jtag/usb_serial_jtag_hal.h"

int count = 0;
int last_time = 0;
void isr(void *arg) {

  gpio_interrupt_clear(GPIO_MASK_0);
  if (systimer_now() - last_time < systimer_ticks_to_ms(100)) {
    return;
  }
  gpio_toggle_level(GPIO_MASK_1);

  count++;
}

void main() {

  PRINTLN("please work and print");
  gpio_pin_mode(GPIO_MASK_1 | GPIO_MASK_11 | GPIO_MASK_10, GPIO_MODE_OUTPUT);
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
  char buf[65];
  PRINTLN("all registered");
  while (1) {
    task_delay_ms(500);

    gpio_write(GPIO_MASK_11, usb_serial_console_tx_empty());

    if (!usb_serial_console_rx_empty()) {
      gpio_write(GPIO_MASK_10, true);
    } else {
      gpio_write(GPIO_MASK_10, false);
    }
    size_t s = usb_serial_console_read(&buf, 64);
    buf[s] = '\0';
    PRINT("%s", buf);
  }
}
