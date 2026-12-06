
#include "systimer.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

extern uint32_t *scheduler_entry_sp;

extern Task *task_int_current;

// This function is run on the scheduler sp so task deletion is valid here
//
// @return The sp of the next task to start
uint32_t *scheduler_interrupt_next_task(void) {
  task_int_lock();
  if (task_int_current != NULL) {
    if (task_int_current->status == READY) {
      task_int_ready_queue_push(task_int_current);
    }
  }
  task_cleanup();

  Task *next_task;
  for (;;) {
    task_wake_due();
    next_task = task_int_ready_queue_next();
    if (next_task != NULL || task_count() == 0) {
      break;
    }

    task_int_unlock();
    asm volatile("fence iorw, iorw\n\twfi" ::: "memory");
    task_int_lock();
    if ((systimer_int_status() & SYSTIMER_INT_TARGET0) != 0) {
      task_delay_interrupt();
    }
  }

  if (next_task == NULL) {
    uint32_t *save = scheduler_entry_sp;
    scheduler_entry_sp = NULL;
    task_int_current = NULL;

    task_int_unlock();
    return save;
  }
  task_int_current = next_task;

  task_int_unlock();
  return next_task->sp;
}
