#include "apm_hal.h"
#include "cores/hp_core.h"
#include "cores/hp_hal.h"
#include "critical.h"
#include "pmu_hal.h"
#include "wakeup_int.h"
#include <stdatomic.h>

enum { HP_AWAKE, HP_LIGHT, HP_DEEP };

// Both CPUs access these words with aligned loads/stores only. They must
// remain accessible while HP SRAM and the command queues are offline.
static struct {
  _Atomic uint32_t pending;
  _Atomic uint32_t sleeping;
} control __attribute__((section(".hp_control"), used));

HpCoreStatus hp_core_get_status(void) {
  uint32_t mode = atomic_load(&control.sleeping);
  return (HpCoreStatus){
      .wakeup_sources = pmu_hal_hp_wakeup_sources(),
      .wakeup_cause = hp_core_get_wakeup_cause(),
      .reject_cause = pmu_hal_hp_reject_cause(),
      .sleep_pending = atomic_load(&control.pending),
      .sleeping = mode != HP_AWAKE,
      .deep_sleep = mode == HP_DEEP,
  };
}

bool hp_core_is_running(void) { return !atomic_load(&control.sleeping); }

#ifdef ESPLIB_LP_CORE
static bool request_sleep(uint32_t mode) {
  uint32_t active = atomic_load(&control.sleeping);
  if (active != HP_AWAKE) {
    return active == mode;
  }
  atomic_store(&control.pending, mode);
  return true;
}

bool hp_core_sleep(void) { return request_sleep(HP_LIGHT); }
bool hp_core_stop(void) { return request_sleep(HP_DEEP); }

bool hp_core_start(void) {
  atomic_store(&control.pending, 0);
  if (!hp_core_is_running()) {
    pmu_hal_wake_hp();
  }
  return true;
}
#else
#include "hp_core_int.h"

void hp_core_init(void) {
  atomic_store(&control.pending, 0);
  atomic_store(&control.sleeping, 0);

  // LP boots in REE2 mode. Disable reset-enabled APM filters so LP can fetch
  // from LP SRAM and reach its peripherals.
  apm_hal_disable_filters();
  pmu_hal_init();
  hp_hal_set_clock_source_bbpll();
}

bool hp_core_start(void) {
  atomic_store(&control.pending, 0);
  return true;
}

static bool sleep_hp(uint32_t mode, bool remote) {
  bool deep = mode == HP_DEEP;
  uint32_t wake = pmu_hal_hp_wakeup_sources();
  uint32_t sources = wake & ~PMU_HP_WAKE_LP;
  if (deep) {
    sources &= PMU_HP_WAKE_GPIO | PMU_HP_WAKE_BEACON | PMU_HP_WAKE_TIMER;
  }
  // LP can wake HP after an LP-side wake source (GPIO, timer, UART) resumes
  // it, so always enable the LP software trigger even if LP is currently
  // sleeping or has not reported ready yet.
  sources |= PMU_HP_WAKE_LP;
  if (!pmu_hal_hp_retention_safe()) {
    atomic_store(&control.pending, 0);
    return false;
  }

  atomic_store(&control.sleeping, mode);
  if (remote && atomic_load(&control.pending) != mode) {
    atomic_store(&control.sleeping, 0);
    return false;
  }
  atomic_store(&control.pending, 0);
  uint32_t sys = PMU->hp_sleep_sys_ctrl.val;
  uint32_t reject = PMU->hp_reject_config.val;
  uint32_t power = PMU->hp_sleep_dig_power.val;
  uint32_t sleep_xtal = PMU->hp_sleep_xtal.val;
  // ROM uses STORE9 bit 0 to select the deep-sleep boot path.
  bool sleep_bit = wakeup_set_rom_sleep_mode(deep);
  if (deep) {
    PMU->hp_sleep_dig_power.val =
        PMU_HP_SLEEP_VDD_SPI_PD | PMU_HP_SLEEP_PD_MODEM |
        PMU_HP_SLEEP_PD_CPU | PMU_HP_SLEEP_PD_AON | PMU_HP_SLEEP_PD_TOP;
    PMU->hp_sleep_sys_ctrl.val = (sys & ~PMU_HP_SLEEP_CPU_STALL) |
                                 PMU_HP_SLEEP_PAD_SELECT |
                                 PMU_HP_SLEEP_PAUSE_WDT;
    PMU->hp_sleep_xtal.bits.xpd_xtal = 0;
  } else {
    PMU->hp_sleep_dig_power.val = 0;
    PMU->hp_sleep_sys_ctrl.val =
        sys | PMU_HP_SLEEP_CPU_STALL | PMU_HP_SLEEP_PAUSE_WDT;
    PMU->hp_sleep_xtal.bits.xpd_xtal = 1;
  }
  pmu_hal_hp_set_wakeup_sources(sources);
  if (deep) {
    pmu_hal_hp_set_reject_sources(0);
  } else {
    uint32_t active_reject = (reject & (1u << 31)) ? reject : 0;
    pmu_hal_hp_set_reject_sources(sources | active_reject);
  }
  uint32_t clear = PMU_HP_IRQ_LP_EXCEPTION | PMU_HP_IRQ_LP_TRIGGER |
                   PMU_HP_IRQ_WAKEUP | PMU_HP_IRQ_REJECT;
  PMU->hp_int_clear.val = clear;
  pmu_hal_hp_clear_reject_cause();
  // The PLL is powered down in HP_SLEEP; leave the root mux on the crystal.
  hp_hal_set_clock_source_xtal_for_sleep();
  pmu_hal_hp_request_sleep();

  // The PMU stalls HP until wake. Only access the queues after completion.
  uint32_t result;
  do {
    result = PMU->hp_int_raw.val;
  } while (!(result & (PMU_HP_IRQ_WAKEUP | PMU_HP_IRQ_REJECT)));
  PMU->hp_int_clear.val = clear;
  if (result & PMU_HP_IRQ_WAKEUP) {
    wakeup_capture_hp();
  }
  pmu_hal_hp_ack_lp_trigger();
  // Reached after a retained wake or rejection. Deep wake starts in ROM.
  wakeup_set_rom_sleep_mode(sleep_bit);
  PMU->hp_sleep_dig_power.val = power;
  PMU->hp_sleep_sys_ctrl.val = sys;
  PMU->hp_sleep_xtal.val = sleep_xtal;
  PMU->hp_reject_config.val = reject;
  pmu_hal_hp_set_wakeup_sources(wake);
  pmu_hal_hp_resume_queues();
  atomic_store(&control.sleeping, 0);
  if (!deep) {
    hp_hal_set_clock_source_bbpll();
  }
  return !deep && !(result & PMU_HP_IRQ_REJECT);
}

static bool enter_sleep(uint32_t mode) {
  bool woke;
  CRITICAL_SECTION_START();
  woke = sleep_hp(mode, false);
  CRITICAL_SECTION_END();
  return woke;
}

bool hp_core_sleep(void) { return enter_sleep(HP_LIGHT); }
bool hp_core_stop(void) { return enter_sleep(HP_DEEP); }

void hp_core_handle_sleep_request(void) {
  uint32_t mode = atomic_load(&control.pending);
  if (mode == HP_LIGHT || mode == HP_DEEP) {
    sleep_hp(mode, true);
  }
}
#endif
