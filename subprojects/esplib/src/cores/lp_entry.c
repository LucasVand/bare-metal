#include "cores/lp_core.h"
#include "cores/lp_hal.h"
#include "heap_int.h"
#include "lp_core_int.h"
#include "mem.h"
#include "pmu_hal.h"
#include "rtc_timer.h"
#include "scheduler_hal.h"
#include "task_int.h"
#include "wakeup_int.h"

extern uint8_t __bss_start[], __bss_end[];
extern void lp_main(void *arg) __attribute__((weak));

// Reset enters at 0x50000080. Establish the ABI before any C prologue.
// The HP loader has already copied the initialized data into LP SRAM.
__attribute__((naked, section(".lp_entry"), noreturn)) void lp_start(void) {
  asm volatile("csrci mstatus, 8\n"
               ".option push\n"
               ".option norelax\n"
               "la gp, __global_pointer$\n"
               "la sp, __lp_stack_top\n"
               ".option pop\n"
               "li tp, 0\n"
               "tail lp_start_c");
}

static void lp_first_task(void *arg) {
  __lp_boot_ack = LP_ACK_READY;
  asm volatile("fence iorw, iorw" ::: "memory");
  if (lp_main) {
    lp_main(arg);
  }
}

__attribute__((used, noreturn)) static void lp_start_c(void) {
  wakeup_capture_lp();
  pmu_hal_lp_ack_hp_trigger();
  memset(__bss_start, 0, (uintptr_t)__bss_end - (uintptr_t)__bss_start);
  if (heap_start()) {
    scheduler_start();
    if (task_create(lp_first_task, NULL, 0)) {
      scheduler_entry();
    }
  }

  __lp_boot_ack = LP_ACK_FAILED;
  asm volatile("fence iorw, iorw" ::: "memory");
  rtc_timer_disable(RTC_TIMER_LP);
  for (;;) {
    scheduler_hal_idle();
  }
}

bool lp_core_sleep(void) {
  bool enabled = scheduler_hal_irq_save_disable();
  uint16_t sources = pmu_hal_lp_wakeup_sources();
  pmu_hal_lp_set_wakeup_sources(sources | PMU_LP_WAKE_HP);
  pmu_hal_lp_sleep_configure(true, false);
  PMU->lp_int_clear.val = PMU_LP_IRQ_WAKEUP | PMU_LP_IRQ_HP_TRIGGER;
  asm volatile("fence iorw, iorw" ::: "memory");
  __lp_boot_ack = LP_ACK_SLEEPING;
  __lp_sleep_request = 0;
  asm volatile("fence w, r" ::: "memory");
  if (__lp_stop_request == 1) {
    lp_core_stop();
  }
  wakeup_capture_hp();
  pmu_hal_lp_request_sleep();
  // The PMU can take several cycles to gate the CPU clock. Do not run
  // another task or publish READY until a wake event has actually arrived.
  while (!(PMU->lp_int_raw.val & (PMU_LP_IRQ_WAKEUP | PMU_LP_IRQ_HP_TRIGGER))) {
  }
  wakeup_capture_lp();
  pmu_hal_lp_ack_hp_trigger();
  pmu_hal_lp_sleep_configure(true, true);
  pmu_hal_lp_set_wakeup_sources(sources);
  asm volatile("fence iorw, iorw" ::: "memory");
  if (__lp_stop_request == 1) {
    lp_core_stop();
  }
  __lp_boot_ack = LP_ACK_READY;
  asm volatile("fence iorw, iorw" ::: "memory");
  scheduler_hal_irq_restore(enabled);
  return true;
}

// A task may shut down even when HP is asleep. Only touch LP resources here.
_Noreturn void lp_core_stop(void) {
  scheduler_hal_irq_save_disable();
  pmu_hal_lp_set_wakeup_sources(0);
  pmu_hal_lp_sleep_configure(true, true);
  rtc_timer_disable(RTC_TIMER_LP);
  asm volatile("fence iorw, iorw" ::: "memory");
  wakeup_capture_hp();
  __lp_sleep_request = 0;
  __lp_stop_request = 0;
  __lp_boot_ack = LP_ACK_STOPPED;
  asm volatile("fence iorw, iorw" ::: "memory");
  pmu_hal_lp_request_sleep();
  for (;;) {
    scheduler_hal_idle();
  }
}
