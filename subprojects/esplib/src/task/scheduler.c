#include "scheduler_hal.h"
#include "task_int.h"

void scheduler_entry(void) {
  task_yield();
}

void scheduler_start(void) {
  scheduler_hal_init();
  task_timer_start();
  task_idle_task_start();
}
