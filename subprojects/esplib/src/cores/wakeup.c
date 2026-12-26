#include "cores/hp_core.h"
#include "cores/lp_core.h"
#include "cores/lp_hal.h"
#include "wakeup_int.h"
#include <stdatomic.h>

// STORE9 is a single MMIO word. Serialize masked writes even while HP
// SRAM is offline. LP has priority. Neither LP SRAM nor MMIO needs AMOs.
static struct {
  _Atomic uint32_t hp;
  _Atomic uint32_t lp;
} writers __attribute__((section(".wake_lock"), used));

uint32_t pmu_hal_get_wakeup_store(void) { return LP_AON->store[9]; }

HpWakeCause hp_core_get_wakeup_cause(void) {
  uint32_t field = pmu_hal_get_wakeup_store() & PMU_STORE9_HP_MASK;
  return (HpWakeCause)(field >> PMU_STORE9_HP_SHIFT);
}

LpWakeCause lp_core_get_wakeup_cause(void) {
  uint32_t field = pmu_hal_get_wakeup_store() & PMU_STORE9_LP_MASK;
  return (LpWakeCause)(field >> PMU_STORE9_LP_SHIFT);
}

// Startup and sleep transitions call this with local interrupts masked.
static uint32_t update_store(uint32_t mask, uint32_t value) {
#ifdef ESPLIB_LP_CORE
  atomic_store(&writers.lp, 1);
  while (atomic_load(&writers.hp)) {
  }
#else
  atomic_store(&writers.hp, 1);
  while (atomic_load(&writers.lp)) {
    atomic_store(&writers.hp, 0);
    while (atomic_load(&writers.lp)) {
    }
    atomic_store(&writers.hp, 1);
  }
#endif
  asm volatile("fence iorw, iorw" ::: "memory");
  uint32_t old = pmu_hal_get_wakeup_store();
  LP_AON->store[9] = (old & ~mask) | (value & mask);
  asm volatile("fence iorw, iorw" ::: "memory");
#ifdef ESPLIB_LP_CORE
  atomic_store(&writers.lp, 0);
#else
  atomic_store(&writers.hp, 0);
#endif
  return old;
}

// LP sleep can clear the C6 PMU wake register before HP reaches startup.
void wakeup_capture_hp(void) {
  uint32_t cause = pmu_hal_hp_wakeup_cause();
  if (cause) {
    update_store(PMU_STORE9_HP_MASK, cause << PMU_STORE9_HP_SHIFT);
  }
}

#ifndef ESPLIB_LP_CORE
// A forced LP reset may have interrupted a STORE9 update.
void wakeup_lp_stopped(void) { atomic_store(&writers.lp, 0); }

bool wakeup_set_rom_sleep_mode(bool deep) {
  return (update_store(1u, deep) & 1u) != 0;
}

void wakeup_hp_boot(void) {
  enum { POWER_ON = 1, DEEP_SLEEP_WAKE = 5 };
  uint32_t reset = LP_CLKRST->reset_cause.bits.reset_cause;
  atomic_store(&writers.hp, 0);
  if (reset == POWER_ON) {
    atomic_store(&writers.lp, 0);
    update_store(PMU_STORE9_HP_MASK | PMU_STORE9_LP_MASK, 0);
  } else if (reset == DEEP_SLEEP_WAKE) {
    wakeup_capture_hp();
  } else {
    update_store(PMU_STORE9_HP_MASK, 0);
  }
}
#else
#include "../gpio/gpio_regs.h"
#include "gpio/gpio_hal.h"
#include "rtc_timer.h"

// Sample enabled sources before the HP trigger or any driver IRQ is cleared.
// GPIO, UART and timer acknowledgement remains with their owning drivers.
void wakeup_capture_lp(void) {
  uint32_t enabled = pmu_hal_lp_wakeup_sources();
  uint32_t cause = 0;
  if ((enabled & PMU_LP_WAKE_HP) && (PMU->lp_int_raw.val & PMU_LP_IRQ_HP_TRIGGER))
    cause |= PMU_LP_WAKE_HP;
  if ((enabled & PMU_LP_WAKE_GPIO) && (GPIO_MMIO(LP_IO_STATUS) & GPIO_HAL_LP_PIN_MASK))
    cause |= PMU_LP_WAKE_GPIO;
  if ((enabled & PMU_LP_WAKE_UART) && lp_hal_uart_wakeup_pending())
    cause |= PMU_LP_WAKE_UART;
  if ((enabled & PMU_LP_WAKE_ETM) && lp_hal_etm_wakeup_pending()) {
    cause |= PMU_LP_WAKE_ETM;
    lp_hal_clear_etm_wakeup();
  }
  if ((enabled & PMU_LP_WAKE_TIMER) && (RTC_TIMER->irq[RTC_TIMER_LP].raw & RTC_TIMER_ENABLE))
    cause |= PMU_LP_WAKE_TIMER;
  update_store(PMU_STORE9_LP_MASK, cause << PMU_STORE9_LP_SHIFT);
}
#endif
