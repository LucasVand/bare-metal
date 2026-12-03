
#include "collections.h"
#include "systimer.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

extern MinHeap task_waiting_queue;

extern Task *task_current;
extern uint32_t *scheduler_entry_sp;

uint32_t *scheduler_interrupt_next_task(void) {
  if (task_current != NULL) {
    if (task_current->status == READY) {
      task_queue_push(&task_current);
    }
    if (task_current->status == CANCELLED) {
      task_free(task_current);
    }
  }
  Task *next_task;
  for (;;) {
    task_wake_due();
    next_task = task_queue_next_ready();
    if (next_task != NULL || min_heap_size(&task_waiting_queue) == 0) {
      break;
    }

    asm volatile("fence iorw, iorw\n\twfi" ::: "memory");
    if ((systimer_int_status() & SYSTIMER_INT_TARGET0) != 0) {
      task_delay_interrupt();
    }
  }

  if (next_task == NULL) {
    uint32_t *save = scheduler_entry_sp;
    scheduler_entry_sp = NULL;
    task_current = NULL;
    return save;
  }
  task_current = next_task;

  return next_task->sp;
}
