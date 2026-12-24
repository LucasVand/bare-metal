#include "scheduler_hal.h"
#include "task.h"
#include "task_int.h"

typedef enum {
  TASK_NOTIFY_SET,
  TASK_NOTIFY_OR,
  TASK_NOTIFY_AND,
} NotifyOperation;

static bool task_notify_update(TaskHandle handle, uint32_t bits,
                               NotifyOperation operation) {
  bool enabled = scheduler_hal_irq_save_disable();
  Task *task = task_int_lookup(handle);
  if (!task || task->status == CANCELLED || task->status == __IDLE_TASK) {
    scheduler_hal_irq_restore(enabled);
    return false;
  }

  switch (operation) {
  case TASK_NOTIFY_SET:
    task->notification_bits = bits;
    break;
  case TASK_NOTIFY_OR:
    task->notification_bits |= bits;
    break;
  case TASK_NOTIFY_AND:
    task->notification_bits &= bits;
    break;
  }

  task->notification_pending = true;
  if (task->status == WAITING && task->notification_waiting) {
    dll_remove(&task->link);
    task->status = READY;
    task->wait_timed_out = false;
    task_int_ready_queue_push(task);
  }

  scheduler_hal_irq_restore(enabled);
  return true;
}

bool task_notify_set(TaskHandle handle, uint32_t bits) {
  return task_notify_update(handle, bits, TASK_NOTIFY_SET);
}

bool task_notify_or(TaskHandle handle, uint32_t bits) {
  return task_notify_update(handle, bits, TASK_NOTIFY_OR);
}

bool task_notify_and(TaskHandle handle, uint32_t mask) {
  return task_notify_update(handle, mask, TASK_NOTIFY_AND);
}

bool task_notify_wait(uint32_t *out_bits) {
  return task_notify_wait_timeout(out_bits, TASK_WAIT_FOREVER);
}
bool task_notify_wait_timeout(uint32_t *out_bits, uint64_t timeout_ticks) {
  bool enabled = scheduler_hal_irq_save_disable();
  Task *task = task_int_current;
  if (!task) {
    scheduler_hal_irq_restore(enabled);
    return false;
  }

  bool received = task->notification_pending;
  if (!received && timeout_ticks != 0) {
    task->notification_waiting = true;
    if (timeout_ticks == TASK_WAIT_FOREVER) {
      task->status = WAITING;
      task_yield();
    } else {
      task_delay(timeout_ticks);
    }

    task->notification_waiting = false;

    // Leave notifications that arrived after a timeout pending for the next
    // wait.
    received = !task->wait_timed_out && task->notification_pending;
  }

  if (received) {
    if (out_bits) {
      *out_bits = task->notification_bits;
    }
    task->notification_bits = 0;
    task->notification_pending = false;
  }

  scheduler_hal_irq_restore(enabled);
  return received;
}
