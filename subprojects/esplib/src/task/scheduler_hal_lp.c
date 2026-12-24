#include "rtc_timer.h"
#include "scheduler_hal.h"

extern const uint32_t lp_scheduler_vectors[];
enum { LP_EXTERNAL_IRQ = 30 };

void scheduler_hal_init(void) {
  bool enabled = scheduler_hal_irq_save_disable();
  uintptr_t vector = (uintptr_t)lp_scheduler_vectors | 1u;
  asm volatile("csrw mtvec, %0" ::"r"(vector) : "memory");
  rtc_timer_init(RTC_TIMER_LP);
  asm volatile("csrs mie, %0" ::"r"(1u << LP_EXTERNAL_IRQ) : "memory");
  scheduler_hal_irq_restore(enabled);
}

uint64_t scheduler_hal_now(void) { return rtc_timer_now(); }
uint64_t scheduler_hal_ms_to_ticks(uint64_t ms) {
  return rtc_timer_ticks(ms, 1000);
}
uint64_t scheduler_hal_us_to_ticks(uint64_t us) {
  return rtc_timer_ticks(us, 1000000);
}
void scheduler_hal_set_alarm(uint64_t deadline) {
  rtc_timer_set_alarm(RTC_TIMER_LP, deadline);
}

bool scheduler_hal_handle_irq(uint32_t line) {
  // All LP external sources share the same vector.
  return line == LP_EXTERNAL_IRQ && rtc_timer_ack(RTC_TIMER_LP);
}

extern void lp_scheduler_external_irq(void);

// Called by the same context.S trap handler used on HP.
void common_c_int_handler(uint32_t cause, bool synchronous) {
  if (!synchronous && !scheduler_hal_handle_irq(cause)) {
    lp_scheduler_external_irq();
  }
}
