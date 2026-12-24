#include "scheduler_hal.h"
#include "task.h"
#include "task_int.h"
#include "task_cross_core.h"
#include <stdint.h>

#ifndef ESPLIB_LP_CORE
#include "hp_core_int.h"
extern uint32_t *scheduler_entry_sp;
#else
#include "cores/lp_core.h"
#include "lp_core_int.h"
#endif

static void idle_entry(void *arg) {
  (void)arg;
  for (;;) {
    scheduler_hal_idle();
  }
}

_Alignas(16) static uint8_t idle_stack[TASK_STACK_SIZE];

Task idle_task = {
    .entry = idle_entry,
    .sp = (uint32_t *)((uintptr_t)idle_stack + TASK_STACK_SIZE),
    .arg = NULL,
    .status = __IDLE_TASK,
};

// This function is run on the scheduler sp so task deletion is valid here
//
// @return The sp of the next task to start
uint32_t *scheduler_interrupt_next_task(void) {
  if (task_int_current != NULL) {
    if (task_int_current->status == READY) {
      task_int_ready_queue_push(task_int_current);
    }
  }
  task_cleanup();
  task_cross_core_drain();
#ifndef ESPLIB_LP_CORE
  hp_core_handle_sleep_request();
#else
  if (__lp_stop_request == 1) {
    lp_core_stop();
  }
  if (__lp_sleep_request == 1) {
    lp_core_sleep();
  }
#endif

  Task *next_task;
  task_wake_due();
  next_task = task_int_ready_queue_next();
#ifndef ESPLIB_LP_CORE
  if (!next_task && task_count() == 0) {
    uint32_t *save = scheduler_entry_sp;
    scheduler_entry_sp = NULL;
    task_int_current = NULL;

    return save;
  }
#endif
  // LP must keep servicing the inbox even after lp_main returns.
  if (!next_task) {
    next_task = &idle_task;
  }
  task_int_current = next_task;

  return next_task->sp;
}
