#include "cores/lp_core.h"
#include "cores/lp_hal.h"
#include "interrupt/interrupt_hal.h"
#include "lp_core_int.h"
#include "mem.h"
#include "rtc_timer.h"
#include "systimer.h"
#include "task_cross_core.h"
#include "wakeup_int.h"

extern const uint8_t __lp_image_start[], __lp_image_end[];

typedef enum {
  LP_STATE_UNINIT = 0,
  LP_STATE_LOADED,
  LP_STATE_STARTING,
  LP_STATE_READY,
  LP_STATE_SLEEPING,
  LP_STATE_STOPPING,
  LP_STATE_FAILED,
} LpControllerState;

// HP owns the lifecycle state. LP only publishes explicit acknowledgements
// through __lp_boot_ack; stale retained values are ignored by this state
// machine.
static LpControllerState lp_state = LP_STATE_UNINIT;

static uint32_t lp_read_ack(void) {
  uint32_t ack = __lp_boot_ack;
  asm volatile("fence iorw, iorw" ::: "memory");
  return ack;
}

static void lp_write_ack(uint32_t ack) {
  __lp_boot_ack = ack;
  asm volatile("fence iorw, iorw" ::: "memory");
}

static void lp_clear_requests(void) {
  __lp_sleep_request = 0;
  __lp_stop_request = 0;
  asm volatile("fence iorw, iorw" ::: "memory");
}

static void lp_refresh_state(void) {
  uint32_t ack = lp_read_ack();
  switch (lp_state) {
  case LP_STATE_STARTING:
    if (ack == LP_ACK_READY) {
      lp_state = LP_STATE_READY;
    } else if (ack == LP_ACK_FAILED) {
      lp_state = LP_STATE_FAILED;
    }
    break;
  case LP_STATE_READY:
    if (ack == LP_ACK_SLEEPING) {
      lp_state = LP_STATE_SLEEPING;
    } else if (ack == LP_ACK_FAILED) {
      lp_state = LP_STATE_FAILED;
    }
    break;
  case LP_STATE_SLEEPING:
    if (ack == LP_ACK_READY) {
      lp_state = LP_STATE_READY;
    } else if (ack == LP_ACK_FAILED) {
      lp_state = LP_STATE_FAILED;
    }
    break;
  case LP_STATE_STOPPING:
    if (ack == LP_ACK_STOPPED) {
      lp_state = LP_STATE_UNINIT;
    }
    break;
  default:
    break;
  }
}

LpCoreStatus lp_core_get_status(void) {
  lp_refresh_state();
  uint32_t power = PMU->lp_cpu_pwr0.val;
  return (LpCoreStatus){
      .sleep_pending = __lp_sleep_request == 1 || __lp_stop_request == 1,
      .sleeping = lp_state == LP_STATE_SLEEPING,
      .stalled = (power & PMU_LP_STALL_READY) != 0,
      .waiting_for_interrupt = (power & PMU_LP_WAITI_READY) != 0,
      .wakeup_cause = lp_core_get_wakeup_cause(),
      .wakeup_sources = pmu_hal_lp_wakeup_sources(),
  };
}

bool lp_core_is_running(void) {
  lp_refresh_state();
  return lp_state == LP_STATE_READY && !pmu_hal_lp_stalled();
}

bool lp_core_load_binary(const uint8_t *image, size_t size_bytes) {
  if (lp_state != LP_STATE_UNINIT) {
    return false;
  }
  size_t capacity = (uintptr_t)&__lp_sleep_request - LP_SRAM_BASE;
  if (!image || size_bytes < LP_RESET_OFFSET + 2 || size_bytes > capacity) {
    return false;
  }
  memcpy((void *)LP_SRAM_BASE, image, size_bytes);
  asm volatile("fence rw, w" ::: "memory");
  lp_clear_requests();
  lp_write_ack(LP_ACK_NONE);
  lp_state = LP_STATE_LOADED;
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
  lp_refresh_state();
  if (lp_state == LP_STATE_READY) {
    __lp_sleep_request = 1;
    asm volatile("fence iorw, iorw" ::: "memory");
    return true;
  }
  return lp_state == LP_STATE_SLEEPING;
}

// Only use when there is no live LP scheduler to process a request.
static void reset_inactive_lp(void) {
  bool enabled = interrupt_global_save_disable();
  task_cross_core_suspend();
  request_sleep();
  task_cross_core_clear_lp();
  lp_clear_requests();
  lp_write_ack(LP_ACK_NONE);
  lp_state = LP_STATE_UNINIT;
  task_cross_core_resume();
  interrupt_global_restore(enabled);
}

void lp_core_stop(void) {
  lp_refresh_state();
  switch (lp_state) {
  case LP_STATE_STARTING:
  case LP_STATE_READY:
  case LP_STATE_SLEEPING: {
    bool waking = lp_state == LP_STATE_SLEEPING;
    __lp_stop_request = 1;
    asm volatile("fence iorw, iorw" ::: "memory");
    lp_state = LP_STATE_STOPPING;
    if (waking) {
      pmu_hal_wake_lp();
    }
    break;
  }
  default:
    reset_inactive_lp();
    break;
  }
}

bool lp_core_init(void) {
  lp_refresh_state();
  switch (lp_state) {
  case LP_STATE_LOADED:
    return true;
  case LP_STATE_STARTING:
  case LP_STATE_READY:
    return lp_core_is_running();
  case LP_STATE_SLEEPING:
    return true;
  case LP_STATE_FAILED:
  case LP_STATE_STOPPING:
    return false;
  case LP_STATE_UNINIT:
    break;
  }

  reset_inactive_lp();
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
  lp_refresh_state();
  switch (lp_state) {
  case LP_STATE_READY:
  case LP_STATE_STARTING:
    lp_clear_requests();
    return true;
  case LP_STATE_SLEEPING:
    lp_clear_requests();
    lp_state = LP_STATE_STARTING;
    pmu_hal_wake_lp();
    return true;
  case LP_STATE_FAILED:
  case LP_STATE_STOPPING:
    return false;
  case LP_STATE_UNINIT:
    if (!lp_core_init()) {
      return false;
    }
    if (lp_state != LP_STATE_LOADED) {
      return lp_state == LP_STATE_READY || lp_state == LP_STATE_STARTING ||
             lp_state == LP_STATE_SLEEPING;
    }
    break;
  case LP_STATE_LOADED:
    break;
  }

  lp_clear_requests();
  lp_write_ack(LP_ACK_NONE);
  lp_state = LP_STATE_STARTING;
  lp_hal_debug_enable(true);
  pmu_hal_lp_set_wakeup_sources(PMU_LP_WAKE_HP);
  pmu_hal_wake_lp();
  return true;
}
