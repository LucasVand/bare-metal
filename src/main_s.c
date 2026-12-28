
#include "gpio.h"
#include "gpio/gpio_pin_mask.h"
#include "stdio.h"
#include "task.h"
#include "usb_serial_console.h"
void main() {
  gpio_pin_mode(GPIO_MASK_1, GPIO_MODE_OUTPUT);
  PRINTLN("help this is maybe working with a longer string");
  /* while (1) { */
  /*   task_delay_ms(100); */
  /*   gpio_write(GPIO_MASK_1, usb_serial_console_tx_empty()); */
  /* } */
}
