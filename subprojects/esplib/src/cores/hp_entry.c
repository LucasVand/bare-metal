
#include "alloc.h"
#include "heap_int.h"
#include "hp_core_int.h"
#include "interrupt_int.h"
#include "lp_core_int.h"
#include "scheduler_hal.h"
#include "stdio.h"
#include "sys_start.h"
#include "systimer.h"
#include "task_cross_core.h"
#include "task_int.h"
#include "timg.h"
#include "usb_serial_console_int.h"
#include "wakeup_int.h"
#include <stddef.h>

extern void main(void *);

// Switch off the ROM loader's call frames before entering C.
__attribute__((naked, noreturn)) void call_start_cpu0(void) {
  asm volatile("csrci mstatus, 8\n"
               ".option push\n"
               ".option norelax\n"
               "la sp, __hp_stack_top\n"
               ".option pop\n"
               "tail hp_start_c");
}

__attribute__((used, noreturn)) static void hp_start_c(void) {
  // has to be the start because other systems use static data
  start_bss();

  wakeup_hp_boot();
  lp_core_restore_boot_state();
  PRINTLN("Starting system...");

  systimer_init();
  interrupt_start();
  heap_start();
  task_cross_core_init();
  hp_core_init();
  // The USB PHY requires the system PLL configured by hp_core_init().
  if (!usb_serial_console_start()) {
    PRINTLN("(FATAL) Unable to start USB console interrupt");
  }

  // The super watchdog runs independently of the LP CPU and RTC watchdog.
  RTC_WDT->swdwprotect = WDT_WPROTECT_KEY;
  RTC_WDT->swdconfig.bits.auto_feed_en = 1;
  RTC_WDT->swdwprotect = 0;

  rwdt_unlock();
  RTC_WDT->wdtconfig0.bits.en = 0;
  RTC_WDT->wdtconfig0.bits.flashboot_mod_en = 0;
  rwdt_lock();

  mwdt_unlock(TIMG0);
  TIMG0->wdtconfig0.bits.en = 0;
  TIMG0->wdtconfig0.bits.flashboot_mod_en = 0;
  mwdt_conf_update(TIMG0);
  mwdt_lock(TIMG0);

  scheduler_start();

  TaskHandle handle = task_create(main, NULL, 0);

  interrupt_global_enable();
  if (handle == TASK_HANDLE_INVALID) {
    PRINTLN("(FATAL) Unable to create main task");
    for (;;) {
      scheduler_hal_idle();
    }
  }

  PRINTLN("Starting scheduler");
  scheduler_entry();
}
