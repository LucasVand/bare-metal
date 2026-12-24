#pragma once

#include "interrupt/interrupt_hal.h"
#include <stddef.h>
#include <stdint.h>

// HP uses lines 2..31 and irq_priority 1..15. LP ignores both fields and
// accepts INTERRUPT_LEVEL with INTERRUPT_SOURCE_GPIO (LP GPIO), _LP_UART,
// _LP_I2C or _PMU. Register before enabling the peripheral interrupt.
// ack clears the peripheral in ISR context. handler runs at task priority.
typedef struct {
  interrupt_source_t source;
  uint32_t line;
  size_t priority;
  size_t irq_priority;
  interrupt_trigger_t trigger;

  void (*handler)(void *);
  void (*ack)(void *);
  void *arg;

} IRQConfig;

bool irq_register(IRQConfig *config);
