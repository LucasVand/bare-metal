#include "heap.h"
#include "mem.h"
#include "rtc_timer.h"
#include "scheduler_hal.h"
#include "task_int.h"

extern uint8_t __bss_start[], __bss_end[];
extern void lp_main(void *arg);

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

__attribute__((used, noreturn)) static void lp_start_c(void) {
  memset(__bss_start, 0, (uintptr_t)__bss_end - (uintptr_t)__bss_start);
  if (heap_start()) {
    scheduler_start();
    if (task_create(lp_main, NULL, 0)) {
      scheduler_entry();
    }
  }

  rtc_timer_disable(RTC_TIMER_LP);
  for (;;) {
    scheduler_hal_idle();
  }
}
