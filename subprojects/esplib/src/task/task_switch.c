
#include "systimer.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

extern uint32_t *scheduler_entry_sp;

extern Task *task_int_current;

static void idle_entry(void *arg) {
  (void)arg;
  for (;;) {
    asm volatile("wfi" ::: "memory");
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

  Task *next_task;
  task_wake_due();
  next_task = task_int_ready_queue_next();
  if (next_task == NULL && task_count() != 0) {
    next_task = &idle_task;
  }

  if (next_task == NULL) {
    uint32_t *save = scheduler_entry_sp;
    scheduler_entry_sp = NULL;
    task_int_current = NULL;

    return save;
  }
  task_int_current = next_task;

  return next_task->sp;
}
