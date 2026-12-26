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
  uint32_t power = PMU->lp_cpu_pwr0.val;
  return (LpCoreStatus){
      .sleep_pending = __lp_sleep_request == 1 || __lp_stop_request == 1,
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
  __lp_stop_request = 0;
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

// Only use when there is no live LP scheduler to process a request.
static void reset_inactive_lp(void) {
  bool enabled = interrupt_global_save_disable();
  task_cross_core_suspend();
  request_sleep();
  task_cross_core_clear_lp();
  __lp_stop_request = 0;
  __lp_sleep_request = 0;
  __lp_boot_status = 0;
  task_cross_core_resume();
  interrupt_global_restore(enabled);
}

void lp_core_stop(void) {
  switch (__lp_boot_status) {
  case LP_BOOT_PENDING:
  case LP_BOOT_READY:
  case LP_BOOT_SLEEPING:
    __lp_stop_request = 1;
    asm volatile("fence w, r" ::: "memory");
    if (__lp_boot_status == LP_BOOT_SLEEPING) {
      pmu_hal_wake_lp();
    }
    break;
  case LP_BOOT_FAILED:
  case LP_BOOT_LOADED:
    reset_inactive_lp();
    break;
  }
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
    reset_inactive_lp();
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

bool lp_core_start(void) {
  __lp_stop_request = 0;
  __lp_sleep_request = 0;
  asm volatile("fence w, r" ::: "memory");
  switch (__lp_boot_status) {
  case LP_BOOT_READY:
  case LP_BOOT_PENDING:
    return true;
  case LP_BOOT_SLEEPING:
    pmu_hal_wake_lp();
    return true;
  case LP_BOOT_FAILED:
    return false;
  case LP_BOOT_LOADED:
    break;
  default:
    if (!lp_core_init()) {
      return false;
    }
    break;
  }

  __lp_boot_status = LP_BOOT_PENDING;
  pmu_hal_lp_set_wakeup_sources(PMU_LP_WAKE_HP);
  pmu_hal_wake_lp();
  return true;
}
