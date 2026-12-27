
#include "collections.h"
#include "scheduler_hal.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

DoubleLinkedListNode task_waiting_queue_head = {
    .next = &task_waiting_queue_head,
    .prev = &task_waiting_queue_head,
};
static uint64_t task_next_time_slice_end;

void task_timer_start(void) {
  task_next_time_slice_end =
      scheduler_hal_now() +
      scheduler_hal_ms_to_ticks(TASK_PREEMPTIVE_TIME_SLICE_DURATION_MS);
}

size_t task_int_waiting_queue_size() {
  return dll_size(&task_waiting_queue_head);
}

void task_int_waiting_queue_push(Task *task) {
  task->status = WAITING;
  task->wait_timed_out = false;
  dll_push_sorted(&task_waiting_queue_head, &task->link, task_waiting_cmp);
}

Task *task_int_waiting_queue_next() {
  Task *out = dll_pop_Task_link(&task_waiting_queue_head);
  while (out != NULL && out->status != WAITING) {
    out = dll_pop_Task_link(&task_waiting_queue_head);
  }
  return out;
}

static void schedule_next_alarm(void) {
  if (scheduler_hal_now() >= task_next_time_slice_end) {
    task_next_time_slice_end =
        scheduler_hal_now() +
        scheduler_hal_ms_to_ticks(TASK_PREEMPTIVE_TIME_SLICE_DURATION_MS);
  }
  Task *next = dll_peek_Task_link(&task_waiting_queue_head);

  uint64_t deadline = task_next_time_slice_end;
  if (next && next->wake_up < deadline) {
    deadline = next->wake_up;
  }
  scheduler_hal_set_alarm(deadline);
}

void task_delay_absolute(uint64_t wake_up) {
  bool enabled = scheduler_hal_irq_save_disable();

  Task *task_current = task_int_current;
  task_current->wake_up = wake_up;

  task_int_waiting_queue_push(task_current);

  schedule_next_alarm();

  task_yield();
  scheduler_hal_irq_restore(enabled);
}
void task_delay(uint64_t ticks) {
  task_delay_absolute(ticks + scheduler_hal_now());
}
void task_delay_ms(uint64_t ms) {
  task_delay_absolute(scheduler_hal_ms_to_ticks(ms) + scheduler_hal_now());
}
void task_delay_us(uint64_t us) {
  task_delay_absolute(scheduler_hal_us_to_ticks(us) + scheduler_hal_now());
}

void task_wake_due() {
  uint64_t now = scheduler_hal_now();
  Task *task;
  while ((task = dll_peek_Task_link(&task_waiting_queue_head)) &&
         task->wake_up <= now) {
    dll_pop(&task_waiting_queue_head);

    if (task->status != CANCELLED) {
      task->status = READY;
    }
    task->wait_timed_out = true;
    dll_remove(&task->event_link);
    task_int_ready_queue_push(task);
  }
  schedule_next_alarm();
}
