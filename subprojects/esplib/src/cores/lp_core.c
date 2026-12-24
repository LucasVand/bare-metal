#include "cores/lp_core.h"
#include "lp_core_int.h"
#include "cores/lp_hal.h"
#include "mem.h"
#include "wakeup_int.h"
#include "interrupt/interrupt_hal.h"
#include "rtc_timer.h"
#include "task_cross_core.h"
#include "systimer.h"

extern const uint8_t __lp_image_start[], __lp_image_end[];

LpCoreStatus lp_core_get_status(void) {
  uint32_t power = PMU_LP_CPU_PWR0;
  return (LpCoreStatus){
      .sleep_pending = __lp_sleep_request == 1,
      .sleeping = __lp_boot_status == LP_BOOT_SLEEPING,
      .stalled = (power & PMU_LP_STALL_READY) != 0,
      .waiting_for_interrupt = (power & PMU_LP_WAITI_READY) != 0,
      .wakeup_cause = lp_core_get_wakeup_cause(),
      .wakeup_sources = pmu_hal_lp_wakeup_sources(),
  };
}

bool lp_core_is_running(void) {
  return __lp_boot_status == LP_BOOT_READY && !pmu_hal_lp_stalled();
}

static bool image_in_use(void) {
  uint32_t boot = __lp_boot_status;
  return boot == LP_BOOT_PENDING || boot == LP_BOOT_READY ||
         boot == LP_BOOT_FAILED || boot == LP_BOOT_SLEEPING;
}

bool lp_core_load_binary(const uint8_t *image, size_t size_bytes) {
  size_t capacity = (uintptr_t)&__lp_sleep_request - LP_SRAM_BASE;
  if (image_in_use() || !image || size_bytes < LP_RESET_OFFSET + 2 ||
      size_bytes > capacity) {
    return false;
  }
  memcpy((void *)LP_SRAM_BASE, image, size_bytes);
  asm volatile("fence rw, w" ::: "memory");
  __lp_sleep_request = 0;
  __lp_boot_status = LP_BOOT_LOADED;
  return true;
}

static void request_sleep(void) {
  pmu_hal_lp_set_wakeup_sources(0);
  pmu_hal_lp_sleep_configure(true, true);
  pmu_hal_lp_request_sleep();
  // Allow the PMU stall interval (up to 255 LP fast-clock cycles) before
  // touching the timer or reusing firmware memory.
  uint64_t start = systimer_now();
  while (systimer_now() - start < systimer_us_to_ticks(100)) {
  }
  wakeup_lp_stopped();
  rtc_timer_disable(RTC_TIMER_LP);
}

bool lp_core_sleep(void) {
  uint32_t boot = __lp_boot_status;
  if (boot == LP_BOOT_READY) {
    __lp_sleep_request = 1;
    return true;
  }
  return boot == LP_BOOT_SLEEPING;
}

void lp_core_stop(void) {
  bool enabled = interrupt_global_save_disable();
  if (image_in_use() || __lp_boot_status == LP_BOOT_LOADED ||
      __lp_boot_status == LP_BOOT_STOPPED) {
    // Never reset the other CPU while it owns a command queue lock.
    task_cross_core_suspend();
    request_sleep();
    task_cross_core_clear_lp();
    __lp_sleep_request = 0;
    __lp_boot_status = 0;
    task_cross_core_resume();
  }
  interrupt_global_restore(enabled);
}

bool lp_core_init(void) {
  // HP may have rebooted while the LP scheduler kept running.
  if (image_in_use()) {
    return lp_core_is_running() || __lp_boot_status == LP_BOOT_SLEEPING;
  }
  if (__lp_boot_status == LP_BOOT_LOADED) {
    return true;
  }
  if (__lp_boot_status == LP_BOOT_STOPPED) {
    lp_core_stop();
  } else {
    request_sleep();
  }
  lp_hal_select_lp_sram_clock();
  uint64_t start = systimer_now();
  while (!lp_hal_lp_sram_clock_ready()) {
    if (systimer_now() - start >= systimer_ms_to_ticks(10)) {
      return false;
    }
  }
  size_t size = (uintptr_t)__lp_image_end - (uintptr_t)__lp_image_start;
  return lp_core_load_binary(__lp_image_start, size);
}

static bool resume_lp(void) {
  uint64_t start = systimer_now();
  uint64_t retry = 0;
  for (;;) {
    uint32_t status = __lp_boot_status;
    if (status == LP_BOOT_READY && !__lp_sleep_request) {
      asm volatile("fence r, rw" ::: "memory");
      return true;
    }
    uint64_t elapsed = systimer_now() - start;
    if (elapsed >= systimer_ms_to_ticks(100)) {
      return false;
    }
    if (status == LP_BOOT_SLEEPING && elapsed >= retry) {
      pmu_hal_wake_lp();
      retry = elapsed + systimer_ms_to_ticks(1);
    }
  }
}

bool lp_core_start(void) {
  uint32_t boot = __lp_boot_status;
  if ((boot == LP_BOOT_READY && __lp_sleep_request) || boot == LP_BOOT_SLEEPING) {
    return resume_lp();
  }
  if (!image_in_use() && boot != LP_BOOT_LOADED && !lp_core_init()) {
    return false;
  }
  if (__lp_boot_status != LP_BOOT_LOADED) {
    return lp_core_is_running();
  }
  __lp_boot_status = LP_BOOT_PENDING;
  pmu_hal_lp_set_wakeup_sources(PMU_LP_WAKE_HP);
  pmu_hal_wake_lp();

  uint64_t start = systimer_now();
  uint32_t status;
  while ((status = __lp_boot_status) == LP_BOOT_PENDING) {
    if (systimer_now() - start >= systimer_ms_to_ticks(100)) {
      return false;
    }
  }
  asm volatile("fence r, rw" ::: "memory");
  // lp_main may have shut down before HP observed the ready word.
  return status == LP_BOOT_READY || status == LP_BOOT_STOPPED ||
         status == LP_BOOT_SLEEPING;
}
