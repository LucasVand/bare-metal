#include "interrupt_worker_hal.h"
#include "interrupt_int.h"
#include "scheduler_hal.h"

uint32_t irq_hal_slot(const IRQConfig *config) {
  if (config->line < 2 || !interrupt_line_valid(config->line) ||
      config->source >= INTMTX_SOURCE_COUNT ||
      config->source == INTERRUPT_SOURCE_SYSTIMER_TARGET0 ||
      interrupt_line_enabled(config->line) ||
      interrupt_matrix_get_route(config->source) != INTERRUPT_LINE_DISABLED ||
      !config->irq_priority || config->irq_priority > INTERRUPT_PRIORITY_MAX ||
      (config->trigger != INTERRUPT_LEVEL && config->trigger != INTERRUPT_EDGE)) {
    return IRQ_WORKER_COUNT;
  }
  return config->line - 2;
}

void irq_hal_enable(const IRQConfig *config) {
  interrupt_line_configure(config->line, config->trigger, config->irq_priority);
  interrupt_matrix_route(config->source, config->line);
  interrupt_line_enable(config->line);
}

void irq_hal_ack(const IRQConfig *config) {
  if (config->trigger == INTERRUPT_EDGE) {
    interrupt_line_ack_edge(config->line);
  }
}

void irq_hal_disable(const IRQConfig *config) {
  interrupt_line_disable(config->line);
  interrupt_matrix_route(config->source, INTERRUPT_LINE_DISABLED);
  irq_hal_ack(config);
}

void common_c_int_handler(uint32_t cause, bool synchronous) {
  if (!synchronous && !scheduler_hal_handle_irq(cause) && cause >= 2) {
    irq_handle_interrupt(cause - 2);
  }
}
