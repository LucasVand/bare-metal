
#include "collections.h"
#include "interrupt.h"
#include "systimer.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

Task *task_waiting_queue_backing[TASK_MAX];
MinHeap task_waiting_queue;
extern Task *task_current;

void check_systimer_wake_up_time() {
  Task *next;

  if (!min_heap_peek(&task_waiting_queue, &next)) {
    systimer_target_disable(0);
    return;
  }

  systimer_target_oneshot(0, 0, next->wake_up);
}

void scheduler_interrupt_start() {
  systimer_target_select_unit(0, 0);
  systimer_target_disable(0);

  interrupt_matrix_route(INTERRUPT_SOURCE_SYSTIMER_TARGET0, 1);
  interrupt_line_configure(1, INTERRUPT_LEVEL, 5);

  systimer_int_clear(SYSTIMER_INT_TARGET0);
  systimer_int_enable(SYSTIMER_INT_TARGET0);
  interrupt_line_enable(1);
}

void task_delay_absolute(uint64_t wake_up) {
  task_current->wake_up = wake_up;
  task_current->status = WAITING;
  min_heap_push(&task_waiting_queue, &task_current);

  check_systimer_wake_up_time();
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
