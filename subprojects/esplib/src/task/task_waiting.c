
#include "collections.h"
#include "interrupt.h"
#include "sync.h"
#include "systimer.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

DoubleLinkedListNode task_waiting_queue_head = {
    .next = &task_waiting_queue_head,
    .prev = &task_waiting_queue_head,
};
static SpinLock task_waiting_queue_lock;

uint64_t task_next_time_slice_end;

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

void check_systimer_wake_up_time() {
  if (systimer_now() >= task_next_time_slice_end) {
    task_next_time_slice_end +=
        systimer_ms_to_ticks(TASK_PREEMPTIVE_TIME_SLICE_DURATION_MS);
  }
  Task *next = dll_peek_Task_link(&task_waiting_queue_head);

  if (!next) {
    systimer_target_oneshot(0, 0, task_next_time_slice_end);
    return;
  }

  if (next->wake_up < task_next_time_slice_end) {
    systimer_target_oneshot(0, 0, next->wake_up);
  } else {
    systimer_target_oneshot(0, 0, task_next_time_slice_end);
  }
}

void task_delay_absolute(uint64_t wake_up) {
  bool enabled = interrupt_global_save_disable();

  task_int_lock();
  Task *task_current = task_current_get();
  task_current->wake_up = wake_up;

  task_int_waiting_queue_push(task_current);

  check_systimer_wake_up_time();

  task_int_unlock();
  task_yield();
  interrupt_global_restore(enabled);
}
void task_delay(uint64_t ticks) { task_delay_absolute(ticks + systimer_now()); }
void task_delay_ms(uint64_t ms) {
  task_delay_absolute(systimer_ms_to_ticks(ms) + systimer_now());
}
void task_delay_us(uint64_t us) {
  task_delay_absolute(systimer_us_to_ticks(us) + systimer_now());
}

void task_delay_interrupt() {
  systimer_int_clear(SYSTIMER_INT_TARGET0);
  systimer_int_enable(SYSTIMER_INT_TARGET0);
}

void task_wake_due() {
  uint64_t now = systimer_now();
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
  check_systimer_wake_up_time();
}
void task_int_waiting_start() { spinlock_new(&task_waiting_queue_lock); }
