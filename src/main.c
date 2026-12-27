#include "cores.h"
#include "cores/hp_core.h"
#include "cores/lp_core.h"
#include "gpio/gpio_config.h"
#include "gpio/gpio_pin_mask.h"
#include "gpio_lp.h"
#include "stdio.h"
#include "task.h"
#include <stdint.h>

LPSHARED _Atomic int counter;

void main(void) {
  PRINTLN("hp core start counter: %d", lp_core_is_running());

  if (!lp_core_init()) {
    PRINTLN("Failed to init lp core");
    return;
  }
  if (hp_core_get_wakeup_cause() == HP_WAKE_NONE) {
    counter = 0;
  }
  for (int i = 0; i < 10; i++) {
    PRINTLN("Ghis is a long sentence to show that it prints when it gerts alot "
            "of outout");
  }
  usb_serial_console_flush_blocking();

  /* if (!lp_core_start()) { */
  /*   PRINTLN("failed to start lp core"); */
  /*   return; */
  /* } */

  /* if (hp_core_get_wakeup_cause() == HP_WAKE_NONE) { */
  /*   PRINTLN("hp stopping"); */
  /*   if (!hp_core_stop()) { */
  /*     PRINTLN("hp stopping failed"); */
  /*   } */
  /* } */

  /* while (1) { */
  /*   PRINTLN("hp core loop counter: %d, running: %d", counter, */
  /*           lp_core_is_running()); */
  /**/
  /*   task_delay_ms(1000); */
  /* } */
}

void hp_wake_task(void *arg) {
  task_delay_ms(5000);
  hp_core_start();
}

void lp_main() {
  task_create(hp_wake_task, NULL, 10);
  gpio_lp_pin_mode(GPIO_MASK_1, GPIO_MODE_OUTPUT);
  while (true) {
    counter += 1;
    gpio_lp_toggle_level(GPIO_MASK_1);
    task_delay_ms(500);
  }
}
