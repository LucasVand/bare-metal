#include "heap.h"
#include "alloc.h"
#include "collections.h"
#include "scheduler_hal.h"
#include "task.h"
#include "task_int.h"

static DoubleLinkedListNode task_deleted_queue_head = {
    .next = &task_deleted_queue_head,
    .prev = &task_deleted_queue_head,
};
extern size_t task_int_count;

void task_cancel(TaskHandle handle) {
  bool enabled = scheduler_hal_irq_save_disable();

  Task *task = task_int_unregister(handle);
  if (!task) {
    scheduler_hal_irq_restore(enabled);
    return;
  }
  task->status = CANCELLED;
  dll_remove(&task->event_link);
  dll_remove(&task->link);
  dll_push(&task_deleted_queue_head, &task->link);
  scheduler_hal_irq_restore(enabled);
}

static void task_int_free(Task *task) {
  heap_free(task->original_sp);
  heap_free(task);
  task_int_count -= 1;
}

// Reclaim tasks from the scheduler stack with interrupts masked.
void task_cleanup() {
  Task *task;
  while ((task = dll_pop_Task_link(&task_deleted_queue_head)) && task != NULL) {
    task_int_free(task);
  }
}
