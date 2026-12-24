#include "cores/lp_core.h"
#include "lp_core_int.h"
#include "cores/lp_hal.h"
#include "mem.h"
#include "systimer.h"

extern const uint8_t __lp_image_start[], __lp_image_end[];
static volatile LpCoreStatus state = LP_OFF;

LpCoreStatus lp_core_get_status(void) { return state; }

bool lp_core_is_running(void) { return lp_core_get_status() == LP_RUNNING; }

bool lp_core_load_binary(const uint8_t *image, size_t size_bytes) {
  size_t capacity = (uintptr_t)&__lp_boot_status - LP_SRAM_BASE;
  if (state != LP_OFF || !image || size_bytes < LP_RESET_OFFSET + 2 ||
      size_bytes > capacity) {
    return false;
  }
  memcpy((void *)LP_SRAM_BASE, image, size_bytes);
  return true;
}

bool lp_core_init(void) {
  if (state != LP_OFF) {
    return state == LP_LOADED;
  }
  pmu_hal_lp_set_wakeup_sources(0);
  pmu_hal_lp_sleep_configure(true, true);
  pmu_hal_lp_request_sleep();
  lp_hal_select_lp_sram_clock();
  uint64_t start = systimer_now();
  while (!lp_hal_lp_sram_clock_ready()) {
    if (systimer_now() - start >= systimer_ms_to_ticks(10)) {
      return false;
    }
  }
  size_t size = (uintptr_t)__lp_image_end - (uintptr_t)__lp_image_start;
  if (!lp_core_load_binary(__lp_image_start, size)) {
    return false;
  }
  state = LP_LOADED;
  return true;
}

bool lp_core_start(void) {
  if (state != LP_LOADED) {
    return state == LP_RUNNING;
  }
  state = LP_STARTING;
  __lp_boot_status = LP_BOOT_PENDING;
  pmu_hal_lp_set_wakeup_sources(PMU_LP_WAKE_HP);
  pmu_hal_wake_lp();

  uint64_t start = systimer_now();
  while (__lp_boot_status == LP_BOOT_PENDING) {
    if (systimer_now() - start >= systimer_ms_to_ticks(100)) {
      return false;
    }
  }
  asm volatile("fence r, rw" ::: "memory");
  if (__lp_boot_status != LP_BOOT_READY) {
    return false;
  }
  state = LP_RUNNING;
  return true;
}
