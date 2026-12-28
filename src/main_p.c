#include "cores.h"
#include "cores/hp_core.h"
#include "cores/lp_core.h"
#include "gpio.h"
#include "gpio/gpio_config.h"
#include "gpio/gpio_pin_mask.h"
#include "gpio_lp.h"
#include "stdio.h"
#include "task.h"
#include "usb_serial_console.h"
#include <stdint.h>

LPSHARED _Atomic int counter;

void main(void) {
  gpio_pin_mode(GPIO_MASK_10, GPIO_MODE_OUTPUT);
  gpio_pin_mode(GPIO_MASK_11, GPIO_MODE_OUTPUT);
  gpio_write(GPIO_MASK_10, false);
  gpio_write(GPIO_MASK_11, false);
  PRINTLN("hp core start counter: %d", lp_core_is_running());

  /* if (!lp_core_init()) { */
  /*   PRINTLN("Failed to init lp core"); */
  /*   return; */
  /* } */
  /* if (hp_core_get_wakeup_cause() == HP_WAKE_NONE) { */
  /*   counter = 0; */
  /* } */
  /**/
  /* if (!lp_core_start()) { */
  /*   PRINTLN("failed to start lp core"); */
  /*   return; */
  /* } */

  /* gpio_write(GPIO_MASK_10, true); */
  /* PRINTLN("wake cause %d", hp_core_get_wakeup_cause()); */
  /* if (hp_core_get_wakeup_cause() == HP_WAKE_NONE) { */
  /*   PRINTLN("hp stopping"); */
  /*   return; */
  /*   usb_serial_console_flush_blocking(); */
  /*   gpio_write(GPIO_MASK_11, true); */
  /*   task_delay_ms(100); */
  /*   if (!hp_core_stop()) { */
  /*     PRINTLN("hp stopping failed"); */
  /*   } */
  /* } */

  gpio_write(GPIO_MASK_11, false);
  while (1) {
    PRINTLN("hp core loop counter: %d, running: %d", counter,
            lp_core_is_running());

    gpio_toggle_level(GPIO_MASK_10);
    task_delay_ms(1000);
  }
}

void hp_wake_task(void *arg) {
  task_delay_ms(5000);
  while (hp_core_is_running()) {
    task_delay_ms(5000);
  }
  gpio_lp_toggle_level(GPIO_MASK_1);
  counter = 100;
  /* hp_core_start(); */
}

void lp_main() {
  gpio_lp_pin_mode(GPIO_MASK_1, GPIO_MODE_OUTPUT);
  task_create(hp_wake_task, NULL, 10);
  /* while (true) { */
  /*   counter += 1; */
  /*   gpio_lp_toggle_level(GPIO_MASK_1); */
  /*   task_delay_ms(500); */
  /* } */
}
