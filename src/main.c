#include "gpio.h"
#include "gpio/gpio_pin_mask.h"
#include "stdio.h"
#include "task.h"
void main() {
  gpio_pin_mode(GPIO_MASK_1, GPIO_MODE_OUTPUT);
  while (true) {
    gpio_toggle_level(GPIO_MASK_1);
    bool level = gpio_read(GPIO_MASK_1);
    PRINTLN("Set level %d", level);
    task_delay(1000);
  }
}
