#include "collections.h"
#include "interrupt/interrupt_hal.h"
#include "sync.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

void mutex_new(Mutex *mut, void *data) {
  if (!mut) {
    return;
  }
  *mut = (Mutex){.data = data,
                 .held = TASK_HANDLE_INVALID,
                 .held_count = 0,
                 .waiting_queue = (DoubleLinkedListNode){0}};
  dll_new(&mut->waiting_queue);
}

static void mutex_lock(Mutex *mut) {
  mut->held = task_current_get();
  mut->held_count += 1;
}

bool mutex_take(Mutex *mut, void **out) {
  return mutex_take_timeout(mut, out, TASK_WAIT_FOREVER);
}
bool mutex_take_try(Mutex *mut, void **out) {
  return mutex_take_timeout(mut, out, 0);
}
bool mutex_take_timeout(Mutex *mut, void **out, uint64_t timeout) {
  bool enabled = interrupt_global_save_disable();

  if (!mutex_is_locked(mut)) {
    mutex_lock(mut);
    interrupt_global_restore(enabled);
    return true;
  }
  Task *current_task = task_int_current;
  if (mut->held == task_current_get()) {
    mutex_lock(mut);
    interrupt_global_restore(enabled);
    return true;
  }

  if (timeout == 0) {
    interrupt_global_restore(enabled);
    return false;
  }

  current_task->status = WAITING;
  dll_push_sorted(&mut->waiting_queue, &current_task->event_link,
                  task_cmp_event_link);

  if (timeout == TASK_WAIT_FOREVER) {
    task_yield();
  } else {
    task_delay(timeout);
  }

  *out = mut->data;

  dll_remove(&current_task->link);

  interrupt_global_restore(enabled);

  if (current_task->wait_timed_out) {
    return false;
  }

  return true;
}

static Task *mutex_next_task(Mutex *mut) {
  return dll_pop_Task_event_link(&mut->waiting_queue);
}
bool mutex_release(Mutex *mut) {
  bool enabled = interrupt_global_save_disable();

  if (mut->held != task_current_get()) {
    interrupt_global_restore(enabled);
    return false;
  }

  mut->held_count -= 1;
  if (mut->held_count == 0) {
    if (!dll_is_empty(&mut->waiting_queue)) {
      Task *next = mutex_next_task(mut);

      mut->held = next->handle;
      mut->held_count = 1;

      next->status = READY;
      next->wait_timed_out = false;

      dll_remove(&next->link);
      task_int_ready_queue_push(next);

    } else {
      mut->held = TASK_HANDLE_INVALID;
      mut->held_count = 0;
    }
  }

  interrupt_global_restore(enabled);
  return true;
}

bool mutex_is_locked(const Mutex *mut) { return mut->held != TASK_HANDLE_INVALID; }
TaskHandle mutex_get_owner(const Mutex *mut) { return mut->held; }
