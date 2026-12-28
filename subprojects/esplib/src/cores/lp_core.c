#include "cores/lp_core.h"
#include "cores/lp_hal.h"
#include "critical.h"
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

enum { DEEP_SLEEP_WAKE = 5 };

// HP owns the lifecycle state, stored in retained LP RAM so it survives HP
// deep sleep. LP only publishes explicit epoch-tagged acknowledgements through
// __lp_control.lp_ack; stale retained values are ignored by this state machine.
static LpControllerState lp_get_state(void) {
  return (LpControllerState)__lp_control.state;
}

static void lp_set_state(LpControllerState state) {
  __lp_control.state = (uint32_t)state;
  asm volatile("fence iorw, iorw" ::: "memory");
}

static uint32_t lp_read_ack(void) { return lp_control_get_ack(); }

static void lp_write_ack(uint32_t ack) { lp_control_set_ack(ack); }

static void lp_advance_epoch(void) {
  uint32_t epoch = (__lp_control.epoch + 1u) & LP_CONTROL_EPOCH_MASK;
  if (epoch == 0) {
    epoch = 1;
  }
  __lp_control.epoch = epoch;
  asm volatile("fence iorw, iorw" ::: "memory");
}

void lp_core_restore_boot_state(void) {
  bool deep_wake = LP_CLKRST->reset_cause.bits.reset_cause == DEEP_SLEEP_WAKE;
  uint32_t magic = __lp_control.magic;
  uint32_t version = __lp_control.version;
  uint32_t epoch = __lp_control.epoch & LP_CONTROL_EPOCH_MASK;
  uint32_t state = __lp_control.state;
  bool ack_valid = lp_control_ack_epoch_matches();

  if (deep_wake && magic == LP_CONTROL_MAGIC && version == LP_CONTROL_VERSION &&
      epoch != 0 && state <= LP_STATE_FAILED &&
      (state == LP_STATE_UNINIT || ack_valid)) {
    return;
  }

  // Cold boot, non-deep-sleep reset or invalid retained content: invalidate
  // any old LP acknowledgement before the next load or start request.
  __lp_control.magic = LP_CONTROL_MAGIC;
  __lp_control.version = LP_CONTROL_VERSION;
  __lp_control.epoch = 1;
  __lp_control.state = LP_STATE_UNINIT;
  __lp_control.lp_ack = 0;
  asm volatile("fence iorw, iorw" ::: "memory");
}

static void lp_clear_requests(void) {
  __lp_sleep_request = 0;
  __lp_stop_request = 0;
  asm volatile("fence iorw, iorw" ::: "memory");
}

static void lp_refresh_state(void) {
  LpControllerState state = lp_get_state();
  uint32_t ack = lp_read_ack();
  switch (state) {
  case LP_STATE_STARTING:
    if (ack == LP_ACK_READY) {
      lp_set_state(LP_STATE_READY);
    } else if (ack == LP_ACK_FAILED) {
      lp_set_state(LP_STATE_FAILED);
    } else if (ack == LP_ACK_STOPPED) {
      lp_set_state(LP_STATE_UNINIT);
    }
    break;
  case LP_STATE_READY:
    if (ack == LP_ACK_SLEEPING) {
      lp_set_state(LP_STATE_SLEEPING);
    } else if (ack == LP_ACK_FAILED) {
      lp_set_state(LP_STATE_FAILED);
    } else if (ack == LP_ACK_STOPPED) {
      lp_set_state(LP_STATE_UNINIT);
    }
    break;
  case LP_STATE_SLEEPING:
    if (ack == LP_ACK_READY) {
      lp_set_state(LP_STATE_READY);
    } else if (ack == LP_ACK_FAILED) {
      lp_set_state(LP_STATE_FAILED);
    } else if (ack == LP_ACK_STOPPED) {
      lp_set_state(LP_STATE_UNINIT);
    }
    break;
  case LP_STATE_STOPPING:
    if (ack == LP_ACK_STOPPED) {
      lp_set_state(LP_STATE_UNINIT);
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
      .sleeping = lp_get_state() == LP_STATE_SLEEPING,
      .stalled = (power & PMU_LP_STALL_READY) != 0,
      .waiting_for_interrupt = (power & PMU_LP_WAITI_READY) != 0,
      .wakeup_cause = lp_core_get_wakeup_cause(),
      .wakeup_sources = pmu_hal_lp_wakeup_sources(),
  };
}

bool lp_core_is_running(void) {
  lp_refresh_state();
  return lp_get_state() == LP_STATE_READY && !pmu_hal_lp_stalled();
}

bool lp_core_load_binary(const uint8_t *image, size_t size_bytes) {
  if (lp_get_state() != LP_STATE_UNINIT) {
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
  lp_set_state(LP_STATE_LOADED);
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
  LpControllerState state = lp_get_state();
  if (state == LP_STATE_READY) {
    __lp_sleep_request = 1;
    asm volatile("fence iorw, iorw" ::: "memory");
    return true;
  }
  return state == LP_STATE_SLEEPING;
}

// Only use when there is no live LP scheduler to process a request.
static void reset_inactive_lp(void) {
  CRITICAL_SECTION_START();
  task_cross_core_suspend();
  request_sleep();
  task_cross_core_clear_lp();
  lp_advance_epoch();
  lp_clear_requests();
  lp_write_ack(LP_ACK_NONE);
  lp_set_state(LP_STATE_UNINIT);
  task_cross_core_resume();
  CRITICAL_SECTION_END();
}

void lp_core_stop(void) {
  lp_refresh_state();
  switch (lp_get_state()) {
  case LP_STATE_STARTING:
  case LP_STATE_READY:
  case LP_STATE_SLEEPING: {
    bool waking = lp_get_state() == LP_STATE_SLEEPING;
    __lp_stop_request = 1;
    asm volatile("fence iorw, iorw" ::: "memory");
    lp_set_state(LP_STATE_STOPPING);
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
  switch (lp_get_state()) {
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
  // Reset selects the crystal divided by two for LP_FAST_CLK. Use RC_FAST
  // instead so LP keeps running when HP deep sleep powers down the crystal.
  LpClkRstClkConfReg lp_clock = {.val = LP_CLKRST->clk_conf.val};
  lp_clock.bits.fast_clk_sel = 0;
  LP_CLKRST->clk_conf.val = lp_clock.val;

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
  switch (lp_get_state()) {
  case LP_STATE_READY:
  case LP_STATE_STARTING:
    lp_clear_requests();
    return true;
  case LP_STATE_SLEEPING:
    lp_clear_requests();
    lp_set_state(LP_STATE_STARTING);
    pmu_hal_wake_lp();
    return true;
  case LP_STATE_FAILED:
  case LP_STATE_STOPPING:
    return false;
  case LP_STATE_UNINIT:
    if (!lp_core_init()) {
      return false;
    }
    {
      LpControllerState state = lp_get_state();
      if (state != LP_STATE_LOADED) {
        return state == LP_STATE_READY || state == LP_STATE_STARTING ||
               state == LP_STATE_SLEEPING;
      }
    }
    break;
  case LP_STATE_LOADED:
    break;
  }

  lp_advance_epoch();
  lp_clear_requests();
  lp_write_ack(LP_ACK_NONE);
  lp_set_state(LP_STATE_STARTING);
  lp_hal_debug_enable(true);
  pmu_hal_lp_set_wakeup_sources(PMU_LP_WAKE_HP);
  pmu_hal_wake_lp();
  return true;
}
