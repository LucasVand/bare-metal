#include "interrupt.h"
#include "interrupt/interrupt_hal.h"
#include "scheduler_hal.h"
#include "systimer.h"

enum { TASK_WAKEUP_INTERRUPT_LINE = 1 };

void scheduler_hal_init(void) {
  interrupt_line_ack_edge(1);
  systimer_target_select_unit(0, 0);
  systimer_target_disable(0);

  interrupt_matrix_route(INTERRUPT_SOURCE_SYSTIMER_TARGET0,
                         TASK_WAKEUP_INTERRUPT_LINE);
  interrupt_line_configure(TASK_WAKEUP_INTERRUPT_LINE, INTERRUPT_LEVEL, 5);

  systimer_int_clear(SYSTIMER_INT_TARGET0);
  systimer_int_enable(SYSTIMER_INT_TARGET0);

  interrupt_line_enable(TASK_WAKEUP_INTERRUPT_LINE);
}

uint64_t scheduler_hal_now(void) { return systimer_now(); }
uint64_t scheduler_hal_ms_to_ticks(uint64_t ms) {
  return systimer_ms_to_ticks(ms);
}
uint64_t scheduler_hal_us_to_ticks(uint64_t us) {
  return systimer_us_to_ticks(us);
}

void scheduler_hal_set_alarm(uint64_t deadline) {
  systimer_target_oneshot(0, 0, deadline);
}

bool scheduler_hal_handle_irq(uint32_t line) {
  if (line != TASK_WAKEUP_INTERRUPT_LINE) {
    return false;
  }
  systimer_int_clear(SYSTIMER_INT_TARGET0);
  systimer_int_enable(SYSTIMER_INT_TARGET0);
  return true;
}
