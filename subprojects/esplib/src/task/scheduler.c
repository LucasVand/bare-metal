
#include "interrupt.h"
#include "stdio.h"
#include "systimer.h"
#include "task_int.h"
#include <stdint.h>
extern uint32_t *scheduler_entry_sp;

extern uint64_t task_next_time_slice_end;

void scheduler_entry() {
  printf("Starting scheduler \r\n");

  task_yield();
}
void scheduler_interrupt_start() {
  systimer_target_select_unit(0, 0);
  systimer_target_disable(0);

  interrupt_matrix_route(INTERRUPT_SOURCE_SYSTIMER_TARGET0,
                         TASK_WAKEUP_INTERRUPT_LINE);
  interrupt_line_configure(TASK_WAKEUP_INTERRUPT_LINE, INTERRUPT_LEVEL, 5);

  systimer_int_clear(SYSTIMER_INT_TARGET0);
  systimer_int_enable(SYSTIMER_INT_TARGET0);

  interrupt_line_enable(TASK_WAKEUP_INTERRUPT_LINE);
  task_next_time_slice_end =
      systimer_ms_to_ticks(TASK_PREEMPTIVE_TIME_SLICE_DURATION_MS);
}
void scheduler_start() {
  scheduler_interrupt_start();
  task_int_deleting_start();
  task_int_ready_start();
  task_int_waiting_start();
}
