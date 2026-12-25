#include "cores/lp_core.h"
#include "gpio.h"
#include "stdio.h"

LPSHARED bool alive = false;
void main() {
  PRINTLN("Main start");
  gpio_pin_mode(GPIO_MASK_1, GPIO_MODE_INPUT_OUTPUT);

  /* lp_core_init(); */
  /* lp_core_start(); */
  PRINTLN("LP core started");
  gpio_write(GPIO_MASK_1, true);
  while (!alive) {
  }
  PRINTLN("LP core is active");
}

/* void main_lp() { */
/**/
/*   gpio_lp_pin_mode(GPIO_MASK_1, GPIO_MODE_INPUT_OUTPUT); */
/*   alive = true; */
/*   while (true) { */
/*     gpio_lp_toggle_level(GPIO_MASK_1); */
/*     task_delay_ms(1000); */
/*   } */
/* } */
