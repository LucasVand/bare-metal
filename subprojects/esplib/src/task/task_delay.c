
#include "collections.h"
#include "interrupt.h"
#include "systimer.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

MinHeap task_waiting_queue;
extern Task *task_current;

uint64_t task_next_time_slice_end;

void check_systimer_wake_up_time() {
  if (systimer_now() >= task_next_time_slice_end) {
    task_next_time_slice_end +=
        systimer_ms_to_ticks(TASK_PREEMPTIVE_TIME_SLICE_DURATION_MS);
  }
  Task *next;

  if (!min_heap_peek(&task_waiting_queue, &next)) {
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
  task_current->wake_up = wake_up;
  task_current->status = WAITING;
  min_heap_push(&task_waiting_queue, &task_current);

  check_systimer_wake_up_time();
  interrupt_global_restore(enabled);
  task_yield();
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
  Task *task = NULL;
  while (min_heap_peek(&task_waiting_queue, &task) && task->wake_up <= now) {
    min_heap_pop(&task_waiting_queue, &task);
    if (task->status == WAITING) {
      task->status = READY;
      task_queue_push(&task);
    }
  }
  check_systimer_wake_up_time();
}
