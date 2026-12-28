#include "collections.h"
#include "critical.h"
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
  bool taken = true;
  CRITICAL_SECTION_START();

  if (!mutex_is_locked(mut) || mut->held == task_current_get()) {
    mutex_lock(mut);
  } else if (timeout == 0) {
    taken = false;
  } else {
    Task *current_task = task_int_current;
    current_task->status = WAITING;
    dll_push_sorted(&mut->waiting_queue, &current_task->event_link,
                    task_cmp_event_link);

    if (timeout == TASK_WAIT_FOREVER) {
      task_yield();
    } else {
      task_delay(timeout);
    }

    dll_remove(&current_task->link);
    taken = !current_task->wait_timed_out;
  }

  if (taken && out) {
    *out = mut->data;
  }
  CRITICAL_SECTION_END();
  return taken;
}

static Task *mutex_next_task(Mutex *mut) {
  return dll_pop_Task_event_link(&mut->waiting_queue);
}
bool mutex_release(Mutex *mut) {
  bool released = false;
  CRITICAL_SECTION_START();

  if (mut->held == task_current_get()) {
    released = true;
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
  }

  CRITICAL_SECTION_END();
  return released;
}

bool mutex_is_locked(const Mutex *mut) { return mut->held != TASK_HANDLE_INVALID; }
TaskHandle mutex_get_owner(const Mutex *mut) { return mut->held; }
