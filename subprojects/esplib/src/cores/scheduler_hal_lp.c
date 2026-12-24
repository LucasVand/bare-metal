#include "cores/lp_hal.h"
#include "rtc_timer.h"
#include "scheduler_hal.h"

extern const uint32_t lp_scheduler_vectors[];

void scheduler_hal_init(void) {
  bool enabled = scheduler_hal_irq_save_disable();
  lp_hal_set_vector_table((uintptr_t)lp_scheduler_vectors);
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
