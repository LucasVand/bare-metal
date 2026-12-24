/**
 * @file pmu_hal.h
 * @brief Shared ESP32-C6 power management registers, sleep requests and wake
 * signals.
 *
 * Serialize updates across HP and LP. Addresses are byte offsets from
 * PMU_BASE. Keep the intended wake source powered, configure its peripheral
 * and select it in the destination wake mask before requesting sleep.
 * Interrupt delivery, wake enables and rejection enables have separate
 * controls.
 *
 * HP interrupt bits 27 through 31 indicate LP CPU exception, SDIO idle,
 * software trigger, sleep rejection and wake respectively. On LP, bit 20
 * indicates LP wake and bit 31 the HP software trigger. Bits 21 through 25
 * indicate completed transitions from modem to active, sleep to active, sleep
 * to modem, modem to sleep and active to sleep. Bits 26 through 30 indicate
 * the starts of those same transitions.
 *
 * Register reads and single requests take constant time. Requests do not wait
 * for the destination to finish booting. HP queue suspension can wait for an
 * in-flight LP queue access.
 */
#pragma once

#include "cores/hp_core.h"
#include "cores/lp_core.h"
#include <stdbool.h>
#include <stdint.h>

#ifndef PMU_BASE
/** Shared power management register bank base address. */
#define PMU_BASE 0x600B0000u
#endif
/** Volatile 32-bit access at the specified aligned byte offset. */
#define PMU_REG(offset) (*(volatile uint32_t *)((uintptr_t)PMU_BASE + (offset)))

/**
 * LP interrupts. Latched events before masking. Use the clear register to
 * acknowledge only serviced events.
 */
#define PMU_LP_INT_RAW PMU_REG(0x16c)
/** LP interrupts. Read-only event status after applying interrupt enables. */
#define PMU_LP_INT_STATUS PMU_REG(0x170)
/**
 * LP interrupts. One enables delivery of the corresponding event. Zero masks
 * delivery.
 */
#define PMU_LP_INT_ENABLE PMU_REG(0x174)
/**
 * LP interrupts. Write 1 per event to clear its pending flag. A zero leaves
 * the flag unchanged.
 */
#define PMU_LP_INT_CLEAR PMU_REG(0x178)
/**
 * LP sleep behavior. Bits 28 through 21 set the stall delay. Bits 29, 30 and
 * 31 control stall, reset and interrupt bypass. Bits 20 through 0 are
 * reserved.
 */
#define PMU_LP_CPU_PWR0 PMU_REG(0x17c)
/**
 * LP wake mask in bits 15 through 0 and write-trigger sleep request at bit 31.
 * Preserve the mask when issuing a request.
 */
#define PMU_LP_CPU_PWR1 PMU_REG(0x180)
/**
 * Write one trigger at a time. Bit 30 signals HP from LP and bit 31 signals LP
 * from HP. Neither bit reports completion.
 */
#define PMU_HP_LP_CPU_COMM PMU_REG(0x184)
/**
 * HP interrupts. Latched events before masking. Use the clear register to
 * acknowledge only serviced events.
 */
#define PMU_HP_INT_RAW PMU_REG(0x15c)
/** HP interrupts. Read-only event status after applying interrupt enables. */
#define PMU_HP_INT_STATUS PMU_REG(0x160)
/**
 * HP interrupts. One enables delivery of the corresponding event. Zero masks
 * delivery.
 */
#define PMU_HP_INT_ENABLE PMU_REG(0x164)
/**
 * HP interrupts. Write 1 per event to clear its pending flag. A zero leaves
 * the flag unchanged.
 */
#define PMU_HP_INT_CLEAR PMU_REG(0x168)
/**
 * HAL tests bit 0 for LP wait state. Reserved in this register layout, so a
 * set bit cannot establish sleep.
 */
#define PMU_LP_WAITI_READY (1u << 0)
/**
 * HAL tests bit 1 for LP stall state. Reserved in this register layout, so a
 * stall acknowledgement is unspecified.
 */
#define PMU_LP_STALL_READY (1u << 1)
/**
 * Bit 18 falls in the reserved range. No supported force-stall operation is
 * defined there.
 */
#define PMU_LP_FORCE_STALL (1u << 18)
/** Reserved bit 19. No wait-state flag selection is specified. */
#define PMU_LP_SLEEP_WAITI_FLAG_ENABLE (1u << 19)
/** Reserved bit 20. No stall flag selection is specified. */
#define PMU_LP_SLEEP_STALL_FLAG_ENABLE (1u << 20)
/**
 * Delay in LP_DYN_FAST_CLK cycles for the stall to take effect on entry. Shift
 * the eight-bit count left by 21.
 */
#define PMU_LP_SLEEP_STALL_WAIT (0xffu << 21)
/** One stalls LP on entry to sleep. Zero leaves the stall disabled. */
#define PMU_LP_SLEEP_STALL_ENABLE (1u << 29)
/**
 * One resets LP on entry. Clear for a retained wake that resumes execution.
 */
#define PMU_LP_SLEEP_RESET_ENABLE (1u << 30)
/**
 * One lets interrupt signals reach sleeping LP. Zero suppresses them during
 * sleep.
 */
#define PMU_LP_SLEEP_BYPASS_IRQ (1u << 31)
/**
 * Low 16 bits of LP_CPU_PWR1. Use PmuLpWakeSource flags in bits 0 through 4.
 */
#define PMU_LP_WAKE_MASK 0xffffu
/**
 * Write 1 to request LP sleep. Do not replay the command when changing wake
 * sources.
 */
#define PMU_LP_SLEEP_REQUEST (1u << 31)
/** Write 1 from LP to signal HP. Select PMU_HP_WAKE_LP on HP for wake. */
#define PMU_LP_TRIGGER_HP (1u << 30)
/** Write 1 from HP to signal LP. Select PMU_LP_WAKE_HP on LP for wake. */
#define PMU_HP_TRIGGER_LP (1u << 31)
/** LP interrupt flag for an LP CPU wake event. */
#define PMU_LP_IRQ_WAKEUP (1u << 20)
/** LP interrupt flag for a software signal sent by HP. */
#define PMU_LP_IRQ_HP_TRIGGER (1u << 31)
/** HP interrupt flag reporting an exception on LP. */
#define PMU_HP_IRQ_LP_EXCEPTION (1u << 27)
/** HP software interrupt flag used for signals from LP. */
#define PMU_HP_IRQ_LP_TRIGGER (1u << 29)

/**
 * Firmware stores the HP wake snapshot starting at bit 1. Bit 0 is reserved
 * for the boot path.
 */
#define PMU_STORE9_HP_SHIFT 1u
/** Firmware stores the LP wake snapshot starting at bit 13. */
#define PMU_STORE9_LP_SHIFT 13u
/**
 * Select stored HP flags in bits 12 through 1. Shift right by
 * PMU_STORE9_HP_SHIFT to recover HpWakeCause.
 */
#define PMU_STORE9_HP_MASK (0xfffu << PMU_STORE9_HP_SHIFT)
/**
 * Select stored LP flags in bits 17 through 13. Shift right by
 * PMU_STORE9_LP_SHIFT to recover LpWakeCause.
 */
#define PMU_STORE9_LP_MASK (0x1fu << PMU_STORE9_LP_SHIFT)

/**
 * @brief Read the entire retained STORE9 word without clearing it.
 * @return Packed firmware snapshot including the boot bit and both wake masks.
 * Use the per-core getters for decoded flags.
 */
uint32_t pmu_hal_get_wakeup_store(void);

/** LP wake mask flags. Combine with bitwise OR. */
typedef enum {
  /** Select no LP wake events. */
  PMU_LP_WAKE_NONE = LP_WAKE_NONE,
  /** Software trigger issued by HP. */
  PMU_LP_WAKE_HP = LP_WAKE_HP,
  /** LP UART receive pulse threshold. Enable UART wake detection too. */
  PMU_LP_WAKE_UART = LP_WAKE_UART,
  /** Active LP IO interrupt status for GPIO0 through GPIO7. */
  PMU_LP_WAKE_GPIO = LP_WAKE_GPIO,
  /** Wake event routed by the event task matrix. */
  PMU_LP_WAKE_ETM = LP_WAKE_ETM,
  /** RTC timer target 1 timeout. */
  PMU_LP_WAKE_TIMER = LP_WAKE_TIMER,
} PmuLpWakeSource;

/**
 * HP wake and sleep rejection flags. Combine with bitwise OR. Sources marked
 * light sleep only require their supporting domains to remain available.
 */
typedef enum {
  /** Select no HP events. */
  PMU_HP_WAKE_NONE = HP_WAKE_NONE,
  /**
   * GPIO wake. Deep sleep supports only GPIO0 through GPIO7 in the LP domain.
   */
  PMU_HP_WAKE_GPIO = HP_WAKE_GPIO,
  /** Wi-Fi beacon wake from light or deep sleep. */
  PMU_HP_WAKE_BEACON = HP_WAKE_BEACON,
  /** RTC timer alarm for light or deep sleep. */
  PMU_HP_WAKE_TIMER = HP_WAKE_TIMER,
  /** Wi-Fi activity during light sleep. */
  PMU_HP_WAKE_WIFI = HP_WAKE_WIFI,
  /** UART0 receive wake during light sleep. */
  PMU_HP_WAKE_UART0 = HP_WAKE_UART0,
  /** UART1 receive wake during light sleep. */
  PMU_HP_WAKE_UART1 = HP_WAKE_UART1,
  /** SDIO activity during light sleep. */
  PMU_HP_WAKE_SDIO = HP_WAKE_SDIO,
  /** Bluetooth wake during light sleep. */
  PMU_HP_WAKE_BLUETOOTH = HP_WAKE_BLUETOOTH,
  /** LP software trigger during light or deep sleep. */
  PMU_HP_WAKE_LP = HP_WAKE_LP,
} PmuHpWakeSource;

/**
 * @brief Issue a group hold or release trigger at offset 0xE4. Per-pin holds
 * remain independent.
 * @param lp True selects LP pads, false selects HP pads.
 * @param hold True freezes pad configuration, false releases the group.
 */
static inline void pmu_hal_pad_hold_all(bool lp, bool hold) {
  // Immediate pad hold is a write-trigger register.
  PMU_REG(0xe4) = 1u << ((lp ? 28u : 30u) + (hold ? 0u : 1u));
}

/**
 * @brief Modify bit 18 of LP_CPU_PWR0. This position is reserved and has no
 * guaranteed stall effect.
 * @param stall True sets the bit, false clears it.
 */
static inline void pmu_hal_lp_force_stall(bool stall) {
  const uint32_t mask = PMU_LP_FORCE_STALL;
  PMU_LP_CPU_PWR0 = (PMU_LP_CPU_PWR0 & ~mask) | (stall ? mask : 0);
}

/**
 * @brief Sample bit 1 of LP_CPU_PWR0.
 * @return True when set. This reserved bit has no guaranteed status meaning.
 */
static inline bool pmu_hal_lp_stalled(void) {
  return (PMU_LP_CPU_PWR0 & PMU_LP_STALL_READY) != 0;
}

/**
 * @brief Sample bit 0 of LP_CPU_PWR0.
 * @return True when set. This reserved bit cannot reliably distinguish waiting
 * from running.
 */
static inline bool pmu_hal_lp_waiting(void) {
  return (PMU_LP_CPU_PWR0 & PMU_LP_WAITI_READY) != 0;
}

/**
 * @brief Set LP entry behavior without initiating sleep.
 * @param stall Stall LP during sleep.
 * @param reset Reset LP on entry. Use false to retain the CPU context.
 */
static inline void pmu_hal_lp_sleep_configure(bool stall, bool reset) {
  const uint32_t control = PMU_LP_CPU_PWR0 & ~(PMU_LP_SLEEP_STALL_ENABLE |
                                               PMU_LP_SLEEP_RESET_ENABLE);
  PMU_LP_CPU_PWR0 = control | (stall ? PMU_LP_SLEEP_STALL_ENABLE : 0) |
                    (reset ? PMU_LP_SLEEP_RESET_ENABLE : 0);
}

/**
 * @brief Replace the LP wake mask without issuing a sleep trigger.
 * @param sources Combined PmuLpWakeSource bits. Zero removes all selected
 *     sources.
 */
static inline void pmu_hal_lp_set_wakeup_sources(uint16_t sources) {
  PMU_LP_CPU_PWR1 = sources;
}

/**
 * @brief Read enabled LP wake sources.
 * @return Low 16 bits of LP_CPU_PWR1. These are enables, independent of the
 * cause.
 */
static inline uint16_t pmu_hal_lp_wakeup_sources(void) {
  return (uint16_t)PMU_LP_CPU_PWR1;
}

/**
 * @brief Order prior memory and peripheral writes, then request LP sleep with
 * the current wake mask. The caller must handle the transition.
 */
static inline void pmu_hal_lp_request_sleep(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU_LP_CPU_PWR1 = PMU_LP_SLEEP_REQUEST | pmu_hal_lp_wakeup_sources();
}

/**
 * @brief Send one HP-to-LP trigger after publishing previous writes. No retry
 * or acknowledgement wait. LP must enable PMU_LP_WAKE_HP for wake.
 */
static inline void pmu_hal_wake_lp(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU_HP_LP_CPU_COMM = PMU_HP_TRIGGER_LP;
}

/**
 * @brief Send one LP-to-HP trigger after publishing previous writes. No retry
 * or acknowledgement wait. HP must enable PMU_HP_WAKE_LP for wake.
 */
static inline void pmu_hal_wake_hp(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU_HP_LP_CPU_COMM = PMU_LP_TRIGGER_HP;
}

/**
 * @brief Check the raw HP trigger on LP and clear just that event if present.
 * @return True if the event was pending even when its interrupt was masked.
 */
static inline bool pmu_hal_lp_ack_hp_trigger(void) {
  if (!(PMU_LP_INT_RAW & PMU_LP_IRQ_HP_TRIGGER))
    return false;
  PMU_LP_INT_CLEAR = PMU_LP_IRQ_HP_TRIGGER;
  return true;
}

/**
 * @brief Check the raw LP trigger on HP and clear just that event if present.
 * @return True if the event was pending even when its interrupt was masked.
 */
static inline bool pmu_hal_hp_ack_lp_trigger(void) {
  if (!(PMU_HP_INT_RAW & PMU_HP_IRQ_LP_TRIGGER))
    return false;
  PMU_HP_INT_CLEAR = PMU_HP_IRQ_LP_TRIGGER;
  return true;
}

/**
 * @brief Replace the HP wake mask at offset 0x128.
 * @param sources Combined PmuHpWakeSource flags. Zero selects none.
 */
static inline void pmu_hal_hp_set_wakeup_sources(uint32_t sources) {
  PMU_REG(0x128) = sources;
}

/**
 * @brief Read HP wake enables at offset 0x128.
 * @return Current HP wake source mask.
 */
static inline uint32_t pmu_hal_hp_wakeup_sources(void) {
  return PMU_REG(0x128);
}

/**
 * @brief Read the hardware wake snapshot at offset 0x140 without clearing it.
 * @return Combined HP cause flags. Use hp_core_get_wakeup_cause() for the
 * retained copy.
 */
static inline uint32_t pmu_hal_hp_wakeup_cause(void) { return PMU_REG(0x140); }

/**
 * @brief Allow selected active events to prevent sleep entry.
 * @param sources Combined HP wake flags. A nonzero mask enables rejection.
 *     Zero disables it.
 */
static inline void pmu_hal_hp_set_reject_sources(uint32_t sources) {
  PMU_REG(0x124) = sources ? (1u << 31) | sources : 0;
}

/**
 * @brief Read sleep rejection status at offset 0x144.
 * @return HP source mask explaining why a sleep request was refused.
 */
static inline uint32_t pmu_hal_hp_reject_cause(void) { return PMU_REG(0x144); }

/**
 * @brief Erase the recorded rejection cause with a write trigger at offset
 * 0x130. Clear the interrupt separately.
 */
static inline void pmu_hal_hp_clear_reject_cause(void) {
  PMU_REG(0x130) = 1u << 31;
}

/**
 * @brief HP only. Configure power, retention, wake and rejection first.
 * Suspend cross-core queues, wait for outstanding LP access and issue the
 * sleep request. Restore queues after rejection or retained wake.
 */
void pmu_hal_hp_request_sleep(void);

/**
 * @brief HP only. Reopen retained command queues once HP SRAM is accessible. A
 * fresh boot must initialize queues instead.
 */
void pmu_hal_hp_resume_queues(void);

/**
 * HP sleep request rejected. Inspect the rejection cause before clearing it.
 */
#define PMU_HP_IRQ_REJECT (1u << 30)
/** HP wake event. Inspect the wake cause before another sleep transition. */
#define PMU_HP_IRQ_WAKEUP (1u << 31)
/**
 * HP sleep power profile. Bit 21 powers down external flash, bit 22 selects
 * SRAM deep sleep and bits 27, 29, 30 and 31 control domain power-down.
 */
#define PMU_HP_SLEEP_DIG_POWER PMU_REG(0x68)
/**
 * Bit 27 in PMU_HP_SLEEP_SYS_CTRL. One applies light-sleep pad settings. Zero
 * keeps normal settings.
 */
#define PMU_HP_SLEEP_PAD_SELECT (1u << 27)
/**
 * Layout warning. This mask covers reserved bits 26 through 23. The HP SRAM
 * deep-sleep control is bit 22. Do not infer SRAM retention from this mask.
 */
#define PMU_HP_SLEEP_PD_MEMORY (15u << 23)
/** Set to power down the modem domain during HP sleep. */
#define PMU_HP_SLEEP_PD_MODEM (1u << 27)
/**
 * Set to power down the HP CPU domain. Execution cannot resume on the existing
 * CPU context.
 */
#define PMU_HP_SLEEP_PD_CPU (1u << 29)
/** Bit 30 selects power-down of the HP AON domain during HP sleep. */
#define PMU_HP_SLEEP_PD_AON (1u << 30)
/** Set to power down the HP peripheral domain during sleep. */
#define PMU_HP_SLEEP_PD_TOP (1u << 31)
/**
 * HP sleep controls. Bit 24 enables UART wake. Bits 25 and 26 control LP and
 * HP group pad holds, bit 27 selects sleep pad configuration, bit 28 pauses
 * the watchdog and bit 29 stalls HP.
 */
#define PMU_HP_SLEEP_SYS_CTRL PMU_REG(0x78)
/** Set to stall the HP CPU while the sleep state is active. */
#define PMU_HP_SLEEP_CPU_STALL (1u << 29)
/** Set to pause the watchdog during HP sleep. Clear to leave it running. */
#define PMU_HP_SLEEP_PAUSE_WDT (1u << 28)
/**
 * Bit 31 enables sleep rejection. Bits 30 through 0 select rejection events
 * with the HP wake source encoding.
 */
#define PMU_HP_REJECT_CONFIG PMU_REG(0x124)

/**
 * @brief Check the current masks at offsets 0x68 and 0xA8. The result covers
 * only the tested fields and does not validate the wake configuration.
 * @return True when bits 31 through 29 and 26 through 22 of the HP word and
 * bits 31 through 30 of the LP word are clear.
 */
static inline bool pmu_hal_hp_retention_safe(void) {
  const uint32_t hp_pd = (7u << 29) | (15u << 23) | (1u << 22);
  const uint32_t lp_pd = 3u << 30;
  return !(PMU_REG(0x68) & hp_pd) && !(PMU_REG(0xa8) & lp_pd);
}
