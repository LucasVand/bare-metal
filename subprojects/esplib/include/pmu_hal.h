#pragma once

#include "cores/hp_core.h"
#include "cores/lp_core.h"
#include <stdbool.h>
#include <stdint.h>

// ESP32-C6 TRM chapters 3 and 12. Both CPUs see the same PMU.
// Serialize configuration changes to a given register between cores.
#ifndef PMU_BASE
#define PMU_BASE 0x600B0000u
#endif
#define PMU_REG(offset) (*(volatile uint32_t *)((uintptr_t)PMU_BASE + (offset)))

// LP CPU power, wake-up communication and interrupt registers.
#define PMU_LP_INT_RAW PMU_REG(0x16c)
#define PMU_LP_INT_STATUS PMU_REG(0x170)
#define PMU_LP_INT_ENABLE PMU_REG(0x174)
#define PMU_LP_INT_CLEAR PMU_REG(0x178)
#define PMU_LP_CPU_PWR0 PMU_REG(0x17c)
#define PMU_LP_CPU_PWR1 PMU_REG(0x180)
#define PMU_HP_LP_CPU_COMM PMU_REG(0x184)
#define PMU_HP_INT_RAW PMU_REG(0x15c)
#define PMU_HP_INT_STATUS PMU_REG(0x160)
#define PMU_HP_INT_ENABLE PMU_REG(0x164)
#define PMU_HP_INT_CLEAR PMU_REG(0x168)
#define PMU_LP_WAITI_READY (1u << 0)
#define PMU_LP_STALL_READY (1u << 1)
#define PMU_LP_FORCE_STALL (1u << 18)
#define PMU_LP_SLEEP_WAITI_FLAG_ENABLE (1u << 19)
#define PMU_LP_SLEEP_STALL_FLAG_ENABLE (1u << 20)
#define PMU_LP_SLEEP_STALL_WAIT (0xffu << 21)
#define PMU_LP_SLEEP_STALL_ENABLE (1u << 29)
#define PMU_LP_SLEEP_RESET_ENABLE (1u << 30)
#define PMU_LP_SLEEP_BYPASS_IRQ (1u << 31)
#define PMU_LP_WAKE_MASK 0xffffu
#define PMU_LP_SLEEP_REQUEST (1u << 31)
#define PMU_LP_TRIGGER_HP (1u << 30)
#define PMU_HP_TRIGGER_LP (1u << 31)
#define PMU_LP_IRQ_WAKEUP (1u << 20)
#define PMU_LP_IRQ_HP_TRIGGER (1u << 31)
#define PMU_HP_IRQ_LP_EXCEPTION (1u << 27)
#define PMU_HP_IRQ_LP_TRIGGER (1u << 29)

// Application layout of LP_AON_STORE9. Bit 0 belongs to the ROM.
// HP [12:1] and LP [17:13] hold the native wake-source bitmasks.
#define PMU_STORE9_HP_SHIFT 1u
#define PMU_STORE9_LP_SHIFT 13u
#define PMU_STORE9_HP_MASK (0xfffu << PMU_STORE9_HP_SHIFT)
#define PMU_STORE9_LP_MASK (0x1fu << PMU_STORE9_LP_SHIFT)
uint32_t pmu_hal_get_wakeup_store(void);

typedef enum {
  PMU_LP_WAKE_NONE = LP_WAKE_NONE,
  PMU_LP_WAKE_HP = LP_WAKE_HP,
  PMU_LP_WAKE_UART = LP_WAKE_UART,
  PMU_LP_WAKE_GPIO = LP_WAKE_GPIO,
  PMU_LP_WAKE_ETM = LP_WAKE_ETM,
  PMU_LP_WAKE_TIMER = LP_WAKE_TIMER,
} PmuLpWakeSource;

typedef enum {
  PMU_HP_WAKE_NONE = HP_WAKE_NONE,
  PMU_HP_WAKE_GPIO = HP_WAKE_GPIO,
  PMU_HP_WAKE_BEACON = HP_WAKE_BEACON,
  PMU_HP_WAKE_TIMER = HP_WAKE_TIMER,
  PMU_HP_WAKE_WIFI = HP_WAKE_WIFI,
  PMU_HP_WAKE_UART0 = HP_WAKE_UART0,
  PMU_HP_WAKE_UART1 = HP_WAKE_UART1,
  PMU_HP_WAKE_SDIO = HP_WAKE_SDIO,
  PMU_HP_WAKE_BLUETOOTH = HP_WAKE_BLUETOOTH,
  PMU_HP_WAKE_LP = HP_WAKE_LP,
} PmuHpWakeSource;

static inline void pmu_hal_pad_hold_all(bool lp, bool hold) {
  // Immediate pad hold is a write-trigger register.
  PMU_REG(0xe4) = 1u << ((lp ? 28u : 30u) + (hold ? 0u : 1u));
}

static inline void pmu_hal_lp_force_stall(bool stall) {
  const uint32_t mask = PMU_LP_FORCE_STALL;
  PMU_LP_CPU_PWR0 = (PMU_LP_CPU_PWR0 & ~mask) | (stall ? mask : 0);
}

static inline bool pmu_hal_lp_stalled(void) {
  return (PMU_LP_CPU_PWR0 & PMU_LP_STALL_READY) != 0;
}

static inline bool pmu_hal_lp_waiting(void) {
  return (PMU_LP_CPU_PWR0 & PMU_LP_WAITI_READY) != 0;
}

static inline void pmu_hal_lp_sleep_configure(bool stall, bool reset) {
  const uint32_t control = PMU_LP_CPU_PWR0 & ~(PMU_LP_SLEEP_STALL_ENABLE |
                                               PMU_LP_SLEEP_RESET_ENABLE);
  PMU_LP_CPU_PWR0 = control | (stall ? PMU_LP_SLEEP_STALL_ENABLE : 0) |
                    (reset ? PMU_LP_SLEEP_RESET_ENABLE : 0);
}

// Replace the wake mask. Bit 31 is a write trigger, never replay it.
static inline void pmu_hal_lp_set_wakeup_sources(uint16_t sources) {
  PMU_LP_CPU_PWR1 = sources;
}

static inline uint16_t pmu_hal_lp_wakeup_sources(void) {
  return (uint16_t)PMU_LP_CPU_PWR1;
}

static inline void pmu_hal_lp_request_sleep(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU_LP_CPU_PWR1 = PMU_LP_SLEEP_REQUEST | pmu_hal_lp_wakeup_sources();
}

// Publish firmware or shared data before triggering the other core.
// Configure the destination's wake source separately.
static inline void pmu_hal_wake_lp(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU_HP_LP_CPU_COMM = PMU_HP_TRIGGER_LP;
}

static inline void pmu_hal_wake_hp(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU_HP_LP_CPU_COMM = PMU_LP_TRIGGER_HP;
}

// Raw software triggers are visible even when interrupt routing is masked.
// Acknowledge only the selected source using its write-one-to-clear register.
static inline bool pmu_hal_lp_ack_hp_trigger(void) {
  if (!(PMU_LP_INT_RAW & PMU_LP_IRQ_HP_TRIGGER))
    return false;
  PMU_LP_INT_CLEAR = PMU_LP_IRQ_HP_TRIGGER;
  return true;
}

static inline bool pmu_hal_hp_ack_lp_trigger(void) {
  if (!(PMU_HP_INT_RAW & PMU_HP_IRQ_LP_TRIGGER))
    return false;
  PMU_HP_INT_CLEAR = PMU_HP_IRQ_LP_TRIGGER;
  return true;
}

static inline void pmu_hal_hp_set_wakeup_sources(uint32_t sources) {
  PMU_REG(0x128) = sources;
}

static inline uint32_t pmu_hal_hp_wakeup_sources(void) {
  return PMU_REG(0x128);
}
static inline uint32_t pmu_hal_hp_wakeup_cause(void) { return PMU_REG(0x140); }

static inline void pmu_hal_hp_set_reject_sources(uint32_t sources) {
  PMU_REG(0x124) = sources ? (1u << 31) | sources : 0;
}

static inline uint32_t pmu_hal_hp_reject_cause(void) { return PMU_REG(0x144); }

static inline void pmu_hal_hp_clear_reject_cause(void) {
  PMU_REG(0x130) = 1u << 31;
}

// HP only. Configure domains, retention and wake sources first. This closes
// the command queues before requesting sleep. After rejection or a retained
// wake, call pmu_hal_hp_resume_queues(). Cold boot reinitializes them instead.
void pmu_hal_hp_request_sleep(void);
void pmu_hal_hp_resume_queues(void);

#define PMU_HP_IRQ_REJECT (1u << 30)
#define PMU_HP_IRQ_WAKEUP (1u << 31)
#define PMU_HP_SLEEP_DIG_POWER PMU_REG(0x68)
#define PMU_HP_SLEEP_PAD_SELECT (1u << 27)
#define PMU_HP_SLEEP_PD_MEMORY (15u << 23)
#define PMU_HP_SLEEP_PD_MODEM (1u << 27)
#define PMU_HP_SLEEP_PD_CPU (1u << 29)
#define PMU_HP_SLEEP_PD_AON (1u << 30)
#define PMU_HP_SLEEP_PD_TOP (1u << 31)
#define PMU_HP_SLEEP_SYS_CTRL PMU_REG(0x78)
#define PMU_HP_SLEEP_CPU_STALL (1u << 29)
#define PMU_HP_SLEEP_PAUSE_WDT (1u << 28)
#define PMU_HP_REJECT_CONFIG PMU_REG(0x124)

// Refuse a power-down profile that could destroy the suspended context,
// LP peripherals or either CPU's SRAM.
static inline bool pmu_hal_hp_retention_safe(void) {
  const uint32_t hp_pd = (7u << 29) | (15u << 23) | (1u << 22);
  const uint32_t lp_pd = 3u << 30;
  return !(PMU_REG(0x68) & hp_pd) && !(PMU_REG(0xa8) & lp_pd);
}
