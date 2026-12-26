#include "interrupt/interrupt_hal.h"
#include "stdio.h"
#include "systimer.h"
#include "task.h"
#include <stdint.h>

static volatile unsigned timer_runs;

static void timer_ack(void *arg) {
  (void)arg;
  systimer_int_clear(SYSTIMER_INT_TARGET1);
}

static void timer_handler(void *arg) {
  (void)arg;
  ++timer_runs;
  PRINTLN("timer worker run %u", timer_runs);
}

void main(void) {
  uint64_t unit_val = systimer_unit_read(0);
  uint64_t cmp_val = systimer_target_real(0);
  int i = 0;
  while (++i < (1 << 24)) {
  }
  PRINTLN("Main start");
  PRINTLN("unit %llums, target %llums", systimer_ticks_to_ms(unit_val),
          systimer_ticks_to_ms(cmp_val));

  IRQConfig config = {
      .source = INTERRUPT_SOURCE_SYSTIMER_TARGET1,
      .line = 2,
      .priority = 2,
      .irq_priority = 5,
      .trigger = INTERRUPT_LEVEL,
      .handler = timer_handler,
      .ack = timer_ack,
      .arg = NULL,
  };

  /* if (!irq_register(&config)) { */
  /*   PRINTLN("irq_register failed"); */
  /*   return; */
  /* } */

  systimer_int_clear(SYSTIMER_INT_TARGET1);
  systimer_int_enable(SYSTIMER_INT_TARGET1);
  systimer_target_periodic(1, 0, systimer_ms_to_ticks(100));

  for (;;) {
    PRINTLN("main loop, timer_runs=%u", timer_runs);
    task_delay_ms(1000);
  }
}
