#pragma once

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

typedef enum {
  PMU_LP_WAKE_HP = 1u << 0,
  PMU_LP_WAKE_UART = 1u << 1,
  PMU_LP_WAKE_GPIO = 1u << 2,
  PMU_LP_WAKE_ETM = 1u << 3,
  PMU_LP_WAKE_TIMER = 1u << 4,
} PmuLpWakeSource;

typedef enum {
  PMU_HP_WAKE_GPIO = 1u << 2,
  PMU_HP_WAKE_BEACON = 1u << 3,
  PMU_HP_WAKE_TIMER = 1u << 4,
  PMU_HP_WAKE_WIFI = 1u << 5,
  PMU_HP_WAKE_UART0 = 1u << 6,
  PMU_HP_WAKE_UART1 = 1u << 7,
  PMU_HP_WAKE_SDIO = 1u << 8,
  PMU_HP_WAKE_BLUETOOTH = 1u << 10,
  PMU_HP_WAKE_LP = 1u << 11,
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
