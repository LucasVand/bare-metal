#include "cores/lp_hal.h"
#include "interrupt_worker_hal.h"
#include "interrupt_int.h"
#include "scheduler_hal.h"

// All four peripherals share vector 30. The RTC timer belongs to the scheduler.
static const struct {
  interrupt_source_t source;
  uint32_t mask;
} sources[IRQ_WORKER_COUNT] = {
    {INTERRUPT_SOURCE_GPIO, LP_IRQ_GPIO},
    {INTERRUPT_SOURCE_LP_I2C, LP_IRQ_I2C},
    {INTERRUPT_SOURCE_LP_UART, LP_IRQ_UART},
    {INTERRUPT_SOURCE_PMU, LP_IRQ_PMU},
};

uint32_t irq_hal_slot(const IRQConfig *config) {
  if (config->trigger == INTERRUPT_LEVEL) {
    for (uint32_t i = 0; i < IRQ_WORKER_COUNT; ++i) {
      if (sources[i].source == config->source) {
        return i;
      }
    }
  }
  return IRQ_WORKER_COUNT;
}

// The scheduler enables the shared vector. Each driver enables and clears
// its own peripheral interrupt via its device registers.
void irq_hal_enable(const IRQConfig *config) { (void)config; }
// Keep vector 30 enabled for the scheduler and the other peripherals.
void irq_hal_disable(const IRQConfig *config) { (void)config; }
void irq_hal_ack(const IRQConfig *config) { (void)config; }

extern void lp_scheduler_external_irq(void);

void common_c_int_handler(uint32_t cause, bool synchronous) {
  if (synchronous) {
    return;
  }
  if (cause != LP_EXTERNAL_IRQ) {
    lp_scheduler_external_irq();
    return;
  }

  uint32_t pending = lp_hal_interrupt_sources();
  bool timer = scheduler_hal_handle_irq(cause);
  if (timer) {
    pending &= ~LP_IRQ_TIMER;
  }
  if (!timer && !pending) {
    lp_scheduler_external_irq();
    return;
  }
  for (uint32_t i = 0; i < IRQ_WORKER_COUNT; ++i) {
    if ((pending & sources[i].mask) && irq_handle_interrupt(i)) {
      pending &= ~sources[i].mask;
    }
  }
  if (pending) {
    lp_scheduler_external_irq();
  }
}
