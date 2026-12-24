#pragma once

#include "interrupt.h"

#ifdef ESPLIB_LP_CORE
#define IRQ_WORKER_COUNT 4u
#else
// HP lines 0 and 1 are reserved for exceptions and the scheduler.
#define IRQ_WORKER_COUNT (INTERRUPT_LINE_COUNT - 2u)
#endif

// Return IRQ_WORKER_COUNT for an unsupported or unavailable configuration.
uint32_t irq_hal_slot(const IRQConfig *config);
void irq_hal_enable(const IRQConfig *config);
void irq_hal_disable(const IRQConfig *config);
void irq_hal_ack(const IRQConfig *config);
