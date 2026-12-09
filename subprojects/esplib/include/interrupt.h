#pragma once

#include "interrupt/interrupt_hal.h"
#include <stddef.h>
#include <stdint.h>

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
