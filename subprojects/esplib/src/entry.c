
#include "alloc.h"
#include "interrupt.h"
#include "interrupt_int.h"
#include "stdio.h"
#include "sys_start.h"
#include "systimer.h"
#include "task_int.h"
#include "task_cross_core.h"
#include "timg.h"
#include <stddef.h>

extern void main(void *);

void call_start_cpu0(void) {
  printf("Starting system...\n\r");

  start_bss();
  systimer_init();
  interrupt_start();
  heap_start();
  task_cross_core_init();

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
    printf("(FATAL) Unable to create main task\r\n");
  } else {
    printf("Starting scheduler \r\n");
    scheduler_entry();
  }

  printf("All tasks completed\r\n");
  while (1) {
    asm volatile("nop");
  }
}
