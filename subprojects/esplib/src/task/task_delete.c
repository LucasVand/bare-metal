#include "collections.h"
#include "interrupt.h"
#include "sync.h"
#include "task.h"
#include "task_int.h"
#include <stdatomic.h>

static DoubleLinkedListNode task_deleted_queue_head = {
    .next = &task_deleted_queue_head,
    .prev = &task_deleted_queue_head,
};
static SpinLock task_deleting_queue_lock;

extern atomic_size_t task_int_count;

void task_cancel(TaskHandle handle) {
  bool enabled = interrupt_global_save_disable();

  task_int_lock();
  Task *task = (Task *)handle;
  task->status = CANCELLED;
  dll_remove(&task->event_link);
  dll_remove(&task->link);
  dll_push(&task_deleted_queue_head, &task->link);
  task_int_unlock();

  interrupt_global_restore(enabled);
}

static void task_int_free(Task *task) {
  heap_free(task->original_sp);
  heap_free(task);
  atomic_fetch_add_explicit(&task_int_count, -1, memory_order_relaxed);
}

// Must be run on the scheduler task or leaks memory
void task_cleanup() {
  Task *task;
  while ((task = dll_pop_Task_link(&task_deleted_queue_head)) && task != NULL) {
    task_int_free(task);
  }
}
void task_int_deleting_start() { spinlock_new(&task_deleting_queue_lock); }
