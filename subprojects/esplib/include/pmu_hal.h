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
#include <stddef.h>
#include <stdint.h>

#ifndef PMU_BASE
/** Shared power management register bank base address. */
#define PMU_BASE 0x600B0000u
#endif

/** HP sleep digital power register at offset 0x068. */
typedef union {
  uint32_t val;
  struct {
    /** [20:0] Reserved. */
    uint32_t reserved_0 : 21;
    /** [21] Power down external flash in HP sleep. */
    uint32_t vdd_spi_pd_en : 1;
    /** [22] Enable deep sleep for HP SRAM. */
    uint32_t hp_mem_dslp : 1;
    /** [26:23] Power down each HP SRAM bank group. */
    uint32_t pd_hp_mem : 4;
    /** [27] Power down the modem domain. */
    uint32_t pd_modem : 1;
    /** [28] Reserved. */
    uint32_t reserved_28 : 1;
    /** [29] Power down the HP CPU domain. */
    uint32_t pd_cpu : 1;
    /** [30] Power down the HP AON domain. */
    uint32_t pd_aon : 1;
    /** [31] Power down the HP peripheral domain. */
    uint32_t pd_top : 1;
  } bits;
} PmuHpSleepDigPowerReg;

/** HP sleep system control register at offset 0x078. */
typedef union {
  uint32_t val;
  struct {
    /** [23:0] Reserved. */
    uint32_t reserved_0 : 24;
    /** [24] Enable UART wake in HP sleep. */
    uint32_t uart_wakeup_en : 1;
    /** [25] Hold LP pad configuration in HP sleep. */
    uint32_t lp_pad_hold_all : 1;
    /** [26] Hold HP pad configuration in HP sleep. */
    uint32_t hp_pad_hold_all : 1;
    /** [27] Use light-sleep pad configuration in HP sleep. */
    uint32_t dig_pad_slp_sel : 1;
    /** [28] Pause the watchdog in HP sleep. */
    uint32_t pause_wdt : 1;
    /** [29] Stall the HP CPU in HP sleep. */
    uint32_t cpu_stall : 1;
    /** [31:30] Reserved. */
    uint32_t reserved_30 : 2;
  } bits;
} PmuHpSleepSysCtrlReg;

/** LP digital power register in HP sleep at offset 0x0a8. */
typedef union {
  uint32_t val;
  struct {
    /** [29:0] Reserved. */
    uint32_t reserved_0 : 30;
    /** [30] Enable deep sleep for LP SRAM. */
    uint32_t lp_mem_dslp : 1;
    /** [31] Power down the LP peripheral domain. */
    uint32_t pd_lp_peri : 1;
  } bits;
} PmuLpSleepDigPowerReg;

/** Immediate pad hold trigger register at offset 0x0e4. */
typedef union {
  uint32_t val;
  struct {
    /** [27:0] Reserved. */
    uint32_t reserved_0 : 28;
    /** [28] Enable the global LP pad hold. */
    uint32_t tie_high_lp_pad_hold_all : 1;
    /** [29] Disable the global LP pad hold. */
    uint32_t tie_low_lp_pad_hold_all : 1;
    /** [30] Enable the global HP pad hold. */
    uint32_t tie_high_hp_pad_hold_all : 1;
    /** [31] Disable the global HP pad hold. */
    uint32_t tie_low_hp_pad_hold_all : 1;
  } bits;
} PmuImmPadHoldAllReg;

/** Sleep request register at offset 0x120. */
typedef union {
  uint32_t val;
  struct {
    /** [30:0] Reserved. */
    uint32_t reserved_0 : 31;
    /** [31] Request HP or LP sleep. */
    uint32_t sleep_req : 1;
  } bits;
} PmuSlpWakeupCntl0Reg;

/** Sleep reject configuration register at offset 0x124. */
typedef union {
  uint32_t val;
  struct {
    /** [30:0] Sleep rejection source mask. */
    uint32_t reject_source : 31;
    /** [31] Enable sleep rejection. */
    uint32_t reject_en : 1;
  } bits;
} PmuSlpWakeupCntl1Reg;

/** Wake source enable register at offset 0x128. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Wake source enable mask. */
    uint32_t wakeup_ena : 32;
  } bits;
} PmuSlpWakeupCntl2Reg;

/** Sleep reject cause clear register at offset 0x130. */
typedef union {
  uint32_t val;
  struct {
    /** [30:0] Reserved. */
    uint32_t reserved_0 : 31;
    /** [31] Clear the rejection cause. */
    uint32_t reject_cause_clr : 1;
  } bits;
} PmuSlpWakeupCntl4Reg;

/** Wake cause register at offset 0x140. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Wake cause value. */
    uint32_t wakeup_cause : 32;
  } bits;
} PmuSlpWakeupStatus0Reg;

/** Reject cause register at offset 0x144. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Reject cause value. */
    uint32_t reject_cause : 32;
  } bits;
} PmuSlpWakeupStatus1Reg;

/** HP interrupt register shared by offsets 0x15c, 0x160, 0x164 and 0x168. */
typedef union {
  uint32_t val;
  struct {
    /** [26:0] Reserved. */
    uint32_t reserved_0 : 27;
    /** [27] LP CPU exception interrupt. */
    uint32_t lp_cpu_exc : 1;
    /** [28] SDIO idle interrupt. */
    uint32_t sdio_idle : 1;
    /** [29] Software interrupt. */
    uint32_t sw : 1;
    /** [30] Sleep rejection interrupt. */
    uint32_t sleep_reject : 1;
    /** [31] Wakeup interrupt. */
    uint32_t wakeup : 1;
  } bits;
} PmuHpIntReg;

/** LP interrupt register shared by offsets 0x16c, 0x170, 0x174 and 0x178. */
typedef union {
  uint32_t val;
  struct {
    /** [19:0] Reserved. */
    uint32_t reserved_0 : 20;
    /** [20] LP CPU wakeup interrupt. */
    uint32_t lp_cpu_wakeup : 1;
    /** [21] Modem to active end interrupt. */
    uint32_t modem_switch_active_end : 1;
    /** [22] Sleep to active end interrupt. */
    uint32_t sleep_switch_active_end : 1;
    /** [23] Sleep to modem end interrupt. */
    uint32_t sleep_switch_modem_end : 1;
    /** [24] Modem to sleep end interrupt. */
    uint32_t modem_switch_sleep_end : 1;
    /** [25] Active to sleep end interrupt. */
    uint32_t active_switch_sleep_end : 1;
    /** [26] Modem to active start interrupt. */
    uint32_t modem_switch_active_start : 1;
    /** [27] Sleep to active start interrupt. */
    uint32_t sleep_switch_active_start : 1;
    /** [28] Sleep to modem start interrupt. */
    uint32_t sleep_switch_modem_start : 1;
    /** [29] Modem to sleep start interrupt. */
    uint32_t modem_switch_sleep_start : 1;
    /** [30] Active to sleep start interrupt. */
    uint32_t active_switch_sleep_start : 1;
    /** [31] HP software trigger interrupt. */
    uint32_t hp_sw_trigger : 1;
  } bits;
} PmuLpIntReg;

/** LP CPU power register 0 at offset 0x17c. */
typedef union {
  uint32_t val;
  struct {
    /** [20:0] Reserved. */
    uint32_t reserved_0 : 21;
    /** [28:21] Stall wait time in LP fast clock cycles. */
    uint32_t slp_stall_wait : 8;
    /** [29] Stall LP CPU in sleep. */
    uint32_t slp_stall_en : 1;
    /** [30] Reset LP CPU in sleep. */
    uint32_t slp_reset_en : 1;
    /** [31] Bypass interrupts in sleep. */
    uint32_t slp_bypass_intr_en : 1;
  } bits;
} PmuLpCpuPwr0Reg;

/** LP CPU power register 1 at offset 0x180. */
typedef union {
  uint32_t val;
  struct {
    /** [15:0] LP wake source mask. */
    uint32_t wakeup_ena : 16;
    /** [30:16] Reserved. */
    uint32_t reserved_16 : 15;
    /** [31] Request LP sleep. */
    uint32_t sleep_req : 1;
  } bits;
} PmuLpCpuPwr1Reg;

/** HP/LP CPU communication register at offset 0x184. */
typedef union {
  uint32_t val;
  struct {
    /** [29:0] Reserved. */
    uint32_t reserved_0 : 30;
    /** [30] LP triggers HP. */
    uint32_t lp_trigger_hp : 1;
    /** [31] HP triggers LP. */
    uint32_t hp_trigger_lp : 1;
  } bits;
} PmuHpLpCpuCommReg;

/** PMU version register at offset 0x3fc. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Version value. */
    uint32_t pmu_date : 32;
  } bits;
} PmuDateReg;

/** HP digital power register shared by active, modem and sleep states. */
typedef PmuHpSleepDigPowerReg PmuHpDigPowerReg;

/** 32-bit clock-gating bitmap for HP peripherals. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Peripheral function or APB clock enable mask. */
    uint32_t enable : 32;
  } bits;
} PmuHpIcgReg;

/** HP system control register shared by active, modem and sleep states. */
typedef PmuHpSleepSysCtrlReg PmuHpSysCtrlReg;

/** HP clock power register. */
typedef union {
  uint32_t val;
  struct {
    /** [25:0] Reserved. */
    uint32_t reserved_0 : 26;
    /** [26] Isolate the analog I2C bus in this PMU state. */
    uint32_t i2c_iso_en : 1;
    /** [27] Retain the analog I2C bus state in this PMU state. */
    uint32_t i2c_retention : 1;
    /** [28] Power the analog I2C bus in this PMU state. */
    uint32_t xpd_bb_i2c : 1;
    /** [29] Power the PLL analog I2C controls in this PMU state. */
    uint32_t xpd_bbpll_i2c : 1;
    /** [30] Enable the system PLL in this PMU state. */
    uint32_t xpd_bbpll : 1;
    /** [31] Reserved. */
    uint32_t reserved_31 : 1;
  } bits;
} PmuHpCkPowerReg;

/** HP bias and power-sense control register. */
typedef union {
  uint32_t val;
  struct {
    /** [24:0] Reserved. */
    uint32_t reserved_0 : 25;
    /** [25] Enable the analog bias in this PMU state. */
    uint32_t xpd_bias : 1;
    /** [29:26] Analog debug attenuation setting. */
    uint32_t dbg_atten : 4;
    /** [30] Disable the current source in this PMU state. */
    uint32_t pd_cur : 1;
    /** [31] Enable low-power bias mode in this PMU state. */
    uint32_t bias_sleep : 1;
  } bits;
} PmuHpBiasReg;

/** HP modem clock-gating selection register. */
typedef union {
  uint32_t val;
  struct {
    /** [29:0] Reserved. */
    uint32_t reserved_0 : 30;
    /** [31:30] Clock-gating selection code for the active/modem/sleep state. */
    uint32_t code : 2;
  } bits;
} PmuHpIcgModemReg;

/** Sleep wakeup minimum-time and protection selection register at 0x12c. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Minimum LP sleep duration in slow clock cycles. */
    uint32_t lp_min_slp_val : 8;
    /** [15:8] Minimum HP sleep duration in slow clock cycles. */
    uint32_t hp_min_slp_val : 8;
    /** [17:16] Sleep protection mode selection. */
    uint32_t sleep_prt_sel : 2;
    /** [31:18] Reserved. */
    uint32_t reserved_18 : 14;
  } bits;
} PmuSlpWakeupCntl3Reg;

/** Sleep wakeup analog and modem wait targets at 0x134. */
typedef union {
  uint32_t val;
  struct {
    /** [19:0] Modem wakeup wait target in fast clock cycles. */
    uint32_t modem_wait_target : 20;
    /** [23:20] Reserved. */
    uint32_t reserved_20 : 4;
    /** [31:24] LP analog wait target in slow clock cycles. */
    uint32_t lp_ana_wait_target : 8;
  } bits;
} PmuSlpWakeupCntl5Reg;

/** Sleep wakeup HP analog wait target at 0x13c. */
typedef union {
  uint32_t val;
  struct {
    /** [15:0] Reserved. */
    uint32_t reserved_0 : 16;
    /** [31:16] HP analog wait target in fast clock cycles. */
    uint32_t ana_wait_target : 16;
  } bits;
} PmuSlpWakeupCntl7Reg;

/** HP digital power sequencing timers at 0xec. */
typedef union {
  uint32_t val;
  struct {
    /** [4:0] Reserved. */
    uint32_t reserved_0 : 5;
    /** [13:5] Power-down wait in fast clock cycles. */
    uint32_t powerdown_timer : 9;
    /** [22:14] Power-up wait in fast clock cycles. */
    uint32_t powerup_timer : 9;
    /** [31:23] Supply-stable wait in fast clock cycles. */
    uint32_t wait_timer : 9;
  } bits;
} PmuPowerWaitTimer0Reg;

/** LP digital power sequencing timers at 0xf0. */
typedef union {
  uint32_t val;
  struct {
    /** [8:0] Reserved. */
    uint32_t reserved_0 : 9;
    /** [15:9] Power-down wait in fast clock cycles. */
    uint32_t powerdown_timer : 7;
    /** [22:16] Power-up wait in fast clock cycles. */
    uint32_t powerup_timer : 7;
    /** [31:23] Supply-stable wait in fast clock cycles. */
    uint32_t wait_timer : 9;
  } bits;
} PmuPowerWaitTimer1Reg;

/** Clock-switch update strobe at 0xd0. */
typedef union {
  uint32_t val;
  struct {
    /** [27:0] Reserved. */
    uint32_t reserved_0 : 28;
    /** [28] Write one to update the digital ICG switch selection; WT. */
    uint32_t update_dig_icg_switch : 1;
    /** [29] Tie the ICG sleep select low; WT. */
    uint32_t tie_low_icg_slp_sel : 1;
    /** [30] Tie the ICG sleep select high; WT. */
    uint32_t tie_high_icg_slp_sel : 1;
    /** [31] Write one to update the digital system clock selection; WT. */
    uint32_t update_dig_sysclk_sel : 1;
  } bits;
} PmuImmSleepSysclkReg;

/** Modem clock-gating update strobe at 0xdc. */
typedef union {
  uint32_t val;
  struct {
    /** [30:0] Reserved. */
    uint32_t reserved_0 : 31;
    /** [31] Write one to update the modem clock-gating code; WT. */
    uint32_t update_dig_icg_modem_en : 1;
  } bits;
} PmuImmIcgUpdateReg;

/** HP backup configuration register. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Backup configuration value. */
    uint32_t value : 32;
  } bits;
} PmuHpBackupReg;

/** HP system clock configuration register. */
typedef union {
  uint32_t val;
  struct {
    /** [25:0] Reserved. */
    uint32_t reserved_0 : 26;
    /** [26] Select the divided root clock. */
    uint32_t dig_sysclk_nodiv : 1;
    /** [27] Enable HP_ROOT_CLK in this PMU state. */
    uint32_t icg_sys_clock_en : 1;
    /** [28] Allow PMU control of the clock source in this PMU state. */
    uint32_t sys_clk_slp_sel : 1;
    /** [29] Allow PMU control of clock gating in this PMU state. */
    uint32_t icg_slp_sel : 1;
    /** [31:30] HP_ROOT_CLK source selection. */
    uint32_t dig_sys_clk_sel : 2;
  } bits;
} PmuHpSysClkReg;

/** HP regulator control register. */
typedef union {
  uint32_t val;
  struct {
    /** [16:0] Reserved. */
    uint32_t reserved_0 : 17;
    /** [17] Reserved regulator field. */
    uint32_t reserved_17 : 1;
    /** [18] Reserved regulator field. */
    uint32_t reserved_18 : 1;
    /** [19] Enable the HP system regulator. */
    uint32_t xpd_hp_regulator : 1;
    /** [31:20] Reserved. */
    uint32_t reserved_20 : 12;
  } bits;
} PmuHpRegulatorReg;

/** HP XTAL control register. */
typedef union {
  uint32_t val;
  struct {
    /** [30:0] Reserved. */
    uint32_t reserved_0 : 31;
    /** [31] Enable the XTAL clock analog source. */
    uint32_t xpd_xtal : 1;
  } bits;
} PmuHpXtalReg;

/** HP/LP low-speed clock power register. */
typedef union {
  uint32_t val;
  struct {
    /** [27:0] Reserved. */
    uint32_t reserved_0 : 28;
    /** [28] Power up the XTAL32K clock analog source. */
    uint32_t xpd_xtal32k : 1;
    /** [29] Power up the RC32K clock analog source. */
    uint32_t xpd_rc32k : 1;
    /** [30] Power up the RC_FAST clock analog source. */
    uint32_t xpd_fosc_clk : 1;
    /** [31] Power down the selected slow clock oscillator. */
    uint32_t pd_osc_clk : 1;
  } bits;
} PmuHpLpCkPowerReg;

/** LP regulator control register. */
typedef union {
  uint32_t val;
  struct {
    /** [20:0] Reserved. */
    uint32_t reserved_0 : 21;
    /** [21] Power the sleeping LP regulator in LP_SLEEP. */
    uint32_t slp_xpd : 1;
    /** [22] Enable the LP regulator. */
    uint32_t xpd : 1;
    /** [26:23] Sleeping LP regulator bias code. */
    uint32_t slp_dbias : 4;
    /** [31:27] Active LP regulator bias code. */
    uint32_t dbias : 5;
  } bits;
} PmuLpRegulatorReg;

/** LP regulator drive-strength register. */
typedef union {
  uint32_t val;
  struct {
    /** [27:0] Reserved. */
    uint32_t reserved_0 : 28;
    /** [31:28] LP regulator driver bar setting. */
    uint32_t drv_b : 4;
  } bits;
} PmuLpRegulator1Reg;

/** LP bias control register. */
typedef PmuHpBiasReg PmuLpBiasReg;

/** LP XTAL control register. */
typedef PmuHpXtalReg PmuLpXtalReg;

/** LP low-speed clock power register. */
typedef PmuHpLpCkPowerReg PmuLpCkPowerReg;

/** PMU memory power mask register. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Memory power mask value. */
    uint32_t value : 32;
  } bits;
} PmuPowerPdMemMaskReg;

/** PMU VDD_SPI control register. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] VDD_SPI control value. */
    uint32_t value : 32;
  } bits;
} PmuPowerVddSpiCntlReg;

/** PMU clock wait control register. */
typedef union {
  uint32_t val;
  struct {
    /** [15:0] CLK_DYN_FAST cycles to wait for a stable PLL. */
    uint32_t wait_pll_stable : 16;
    /** [31:16] CLK_DYN_FAST cycles to wait for a stable XTAL. */
    uint32_t wait_xtal_stable : 16;
  } bits;
} PmuPowerCkWaitCntlReg;

/** Volatile typed view of the PMU register bank. */
typedef struct {
  /** HP active digital power register; offset 0x000 (R/W). */
  PmuHpDigPowerReg hp_active_dig_power; // 0x000
  /** HP active peripheral function clock gate; offset 0x004 (R/W). */
  PmuHpIcgReg hp_active_icg_hp_func; // 0x004
  /** HP active peripheral APB clock gate; offset 0x008 (R/W). */
  PmuHpIcgReg hp_active_icg_hp_apb; // 0x008
  /** HP active modem clock-gating code register; offset 0x00c (R/W). */
  PmuHpIcgModemReg hp_active_icg_modem; // 0x00c
  /** HP active system control register; offset 0x010 (R/W). */
  PmuHpSysCtrlReg hp_active_hp_sys_cntl; // 0x010
  /** HP active clock power register; offset 0x014 (R/W). */
  PmuHpCkPowerReg hp_active_hp_ck_power; // 0x014
  /** HP active bias control register; offset 0x018 (R/W). */
  PmuHpBiasReg hp_active_bias; // 0x018
  /** HP active backup configuration register; offset 0x01c (R/W). */
  PmuHpBackupReg hp_active_backup; // 0x01c
  /** HP active backup clock gate; offset 0x020 (R/W). */
  PmuHpIcgReg hp_active_backup_clk; // 0x020
  /** HP active system clock register; offset 0x024 (R/W). */
  PmuHpSysClkReg hp_active_sysclk; // 0x024
  /** HP active regulator control register; offset 0x028 (R/W). */
  PmuHpRegulatorReg hp_active_hp_regulator0; // 0x028
  /** Address gap. Leave untouched. */
  uint32_t reserved_2c; // 0x02c
  /** HP active XTAL control register; offset 0x030 (R/W). */
  PmuHpXtalReg hp_active_xtal; // 0x030
  /** HP modem digital power register; offset 0x034 (R/W). */
  PmuHpDigPowerReg hp_modem_dig_power; // 0x034
  /** HP modem peripheral function clock gate; offset 0x038 (R/W). */
  PmuHpIcgReg hp_modem_icg_hp_func; // 0x038
  /** HP modem peripheral APB clock gate; offset 0x03c (R/W). */
  PmuHpIcgReg hp_modem_icg_hp_apb; // 0x03c
  /** Address gap. Leave untouched. */
  uint32_t reserved_40; // 0x040
  /** HP modem system control register; offset 0x044 (R/W). */
  PmuHpSysCtrlReg hp_modem_hp_sys_cntl; // 0x044
  /** HP modem clock power register; offset 0x048 (R/W). */
  PmuHpCkPowerReg hp_modem_hp_ck_power; // 0x048
  /** Address gap. Leave untouched. */
  uint32_t reserved_4c; // 0x04c
  /** HP modem backup configuration register; offset 0x050 (R/W). */
  PmuHpBackupReg hp_modem_backup; // 0x050
  /** HP modem backup clock gate; offset 0x054 (R/W). */
  PmuHpIcgReg hp_modem_backup_clk; // 0x054
  /** HP modem system clock register; offset 0x058 (R/W). */
  PmuHpSysClkReg hp_modem_sysclk; // 0x058
  /** HP modem regulator control register; offset 0x05c (R/W). */
  PmuHpRegulatorReg hp_modem_hp_regulator0; // 0x05c
  /** Address gap. Leave untouched. */
  uint32_t reserved_60; // 0x060
  /** HP modem XTAL control register; offset 0x064 (R/W). */
  PmuHpXtalReg hp_modem_xtal; // 0x064
  /** Digital power domain control register in HP sleep; offset 0x068. */
  PmuHpSleepDigPowerReg hp_sleep_dig_power; // 0x068
  /** HP sleep peripheral function clock gate; offset 0x06c (R/W). */
  PmuHpIcgReg hp_sleep_icg_hp_func; // 0x06c
  /** HP sleep peripheral APB clock gate; offset 0x070 (R/W). */
  PmuHpIcgReg hp_sleep_icg_hp_apb; // 0x070
  /** HP sleep modem clock-gating code register; offset 0x074 (R/W). */
  PmuHpIcgModemReg hp_sleep_icg_modem; // 0x074
  /** System control register in HP sleep; offset 0x078. */
  PmuHpSleepSysCtrlReg hp_sleep_sys_ctrl; // 0x078
  /** HP sleep clock power register; offset 0x07c (R/W). */
  PmuHpCkPowerReg hp_sleep_hp_ck_power; // 0x07c
  /** HP sleep bias control register; offset 0x080 (R/W). */
  PmuHpBiasReg hp_sleep_bias; // 0x080
  /** HP sleep backup configuration register; offset 0x084 (R/W). */
  PmuHpBackupReg hp_sleep_backup; // 0x084
  /** HP sleep backup clock gate; offset 0x088 (R/W). */
  PmuHpIcgReg hp_sleep_backup_clk; // 0x088
  /** HP sleep system clock register; offset 0x08c (R/W). */
  PmuHpSysClkReg hp_sleep_sysclk; // 0x08c
  /** HP sleep regulator control register; offset 0x090 (R/W). */
  PmuHpRegulatorReg hp_sleep_hp_regulator0; // 0x090
  /** Address gap. Leave untouched. */
  uint32_t reserved_094; // 0x094
  /** HP sleep XTAL control register; offset 0x098 (R/W). */
  PmuHpXtalReg hp_sleep_xtal; // 0x098
  /** LP active regulator control register; offset 0x09c (R/W). */
  PmuLpRegulatorReg lp_active_regulator0; // 0x09c
  /** LP active regulator drive setting; offset 0x0a0 (R/W). */
  PmuLpRegulator1Reg lp_active_regulator1; // 0x0a0
  /** LP active XTAL control register; offset 0x0a4 (R/W). */
  PmuLpXtalReg lp_active_xtal; // 0x0a4
  /** LP system digital power domains in HP sleep; offset 0x0a8. */
  PmuLpSleepDigPowerReg lp_sleep_dig_power; // 0x0a8
  /** HP sleep LP clock power register; offset 0x0ac (R/W). */
  PmuHpLpCkPowerReg hp_sleep_lp_ck_power; // 0x0ac
  /** LP sleep bias reserve register; offset 0x0b0 (WT). */
  uint32_t lp_sleep_bias_reserve; // 0x0b0
  /** LP sleep regulator control register; offset 0x0b4 (R/W). */
  PmuLpRegulatorReg lp_sleep_lp_regulator0; // 0x0b4
  /** LP sleep regulator drive setting; offset 0x0b8 (R/W). */
  PmuLpRegulator1Reg lp_sleep_lp_regulator1; // 0x0b8
  /** LP sleep XTAL control register; offset 0x0bc (R/W). */
  PmuLpXtalReg lp_sleep_xtal; // 0x0bc
  /** LP digital power register in LP sleep; offset 0x0c0 (R/W). */
  PmuLpSleepDigPowerReg lp_sleep_lp_dig_power; // 0x0c0
  /** LP clock power register in LP sleep; offset 0x0c4 (R/W). */
  PmuLpCkPowerReg lp_sleep_lp_ck_power; // 0x0c4
  /** LP sleep bias control register; offset 0x0c8 (R/W). */
  PmuLpBiasReg lp_sleep_bias; // 0x0c8
  /** Immediate clock power override register; offset 0x0cc (WT). */
  uint32_t imm_hp_ck_power; // 0x0cc
  /** Immediate sleep clock selection update register; offset 0x0d0 (WT). */
  PmuImmSleepSysclkReg imm_sleep_sysclk; // 0x0d0
  /** Immediate HP function clock-gate update register; offset 0x0d4 (WT). */
  uint32_t imm_hp_func_icg; // 0x0d4
  /** Immediate HP APB clock-gate update register; offset 0x0d8 (WT). */
  uint32_t imm_hp_apb_icg; // 0x0d8
  /** Immediate modem clock-gating update register; offset 0x0dc (WT). */
  PmuImmIcgUpdateReg imm_modem_icg; // 0x0dc
  /** Immediate LP clock override register; offset 0x0e0 (WT). */
  uint32_t imm_lp_icg; // 0x0e0
  /** Hold signal configuration register; offset 0x0e4 (WT). */
  PmuImmPadHoldAllReg imm_pad_hold_all; // 0x0e4
  /** Address gap. Leave untouched. */
  uint32_t reserved_0e8; // 0x0e8
  /** HP digital power sequencing timers; offset 0x0ec (R/W). */
  PmuPowerWaitTimer0Reg power_wait_timer0; // 0x0ec
  /** LP digital power sequencing timers; offset 0x0f0 (R/W). */
  PmuPowerWaitTimer1Reg power_wait_timer1; // 0x0f0
  /** Address gap. Leave untouched. */
  uint32_t reserved_0f4; // 0x0f4
  /** Address gap. Leave untouched. */
  uint32_t reserved_0f8; // 0x0f8
  /** Address gap. Leave untouched. */
  uint32_t reserved_0fc; // 0x0fc
  /** Address gap. Leave untouched. */
  uint32_t reserved_100; // 0x100
  /** Address gap. Leave untouched. */
  uint32_t reserved_104; // 0x104
  /** Address gap. Leave untouched. */
  uint32_t reserved_108; // 0x108
  /** Address gap. Leave untouched. */
  uint32_t reserved_10c; // 0x10c
  /** Internal SRAM power mask register; offset 0x110 (R/W). */
  PmuPowerPdMemMaskReg power_pd_mem_mask; // 0x110
  /** Address gap. Leave untouched. */
  uint32_t reserved_114; // 0x114
  /** VDD_SPI control register; offset 0x118 (R/W). */
  PmuPowerVddSpiCntlReg power_vdd_spi_cntl; // 0x118
  /** Clock wait control register; offset 0x11c (R/W). */
  PmuPowerCkWaitCntlReg power_ck_wait_cntl; // 0x11c
  /** Sleep request register; offset 0x120 (WT). */
  PmuSlpWakeupCntl0Reg slp_wakeup_cntl0; // 0x120
  /** Sleep reject register; offset 0x124 (R/W). */
  PmuSlpWakeupCntl1Reg hp_reject_config; // 0x124
  /** Wake up source enable register; offset 0x128 (R/W). */
  PmuSlpWakeupCntl2Reg hp_wakeup_sources; // 0x128
  /** Sleep minimum-time and protection register; offset 0x12c (R/W). */
  PmuSlpWakeupCntl3Reg slp_wakeup_cntl3; // 0x12c
  /** Sleep reject cause clear register; offset 0x130 (WT). */
  PmuSlpWakeupCntl4Reg slp_wakeup_cntl4; // 0x130
  /** Sleep wakeup analog and modem wait targets; offset 0x134 (R/W). */
  PmuSlpWakeupCntl5Reg slp_wakeup_cntl5; // 0x134
  /** Address gap. Leave untouched. */
  uint32_t reserved_138; // 0x138
  /** Sleep wakeup HP analog wait target; offset 0x13c (R/W). */
  PmuSlpWakeupCntl7Reg slp_wakeup_cntl7; // 0x13c
  /** Wake up cause register; offset 0x140 (RO). */
  const PmuSlpWakeupStatus0Reg hp_wakeup_cause; // 0x140
  /** Reset reject cause register; offset 0x144 (RO). */
  const PmuSlpWakeupStatus1Reg hp_reject_cause; // 0x144
  /** Address gap. Leave untouched. */
  uint32_t reserved7[5]; // 0x148-0x158
  /** HP sleep/wake-up raw interrupt; offset 0x15c. */
  PmuHpIntReg hp_int_raw; // 0x15c
  /** HP sleep/wake-up state interrupt; offset 0x160 (RO). */
  const PmuHpIntReg hp_int_status; // 0x160
  /** HP sleep/wake-up interrupt enable; offset 0x164 (R/W). */
  PmuHpIntReg hp_int_enable; // 0x164
  /** HP sleep/wake-up raw interrupt clear; offset 0x168 (WT). */
  PmuHpIntReg hp_int_clear; // 0x168
  /** LP raw interrupt; offset 0x16c. */
  PmuLpIntReg lp_int_raw; // 0x16c
  /** LP interrupt state; offset 0x170 (RO). */
  const PmuLpIntReg lp_int_status; // 0x170
  /** LP interrupt enable; offset 0x174 (R/W). */
  PmuLpIntReg lp_int_enable; // 0x174
  /** LP interrupt clear; offset 0x178 (WT). */
  PmuLpIntReg lp_int_clear; // 0x178
  /** LP CPU control register; offset 0x17c (R/W). */
  PmuLpCpuPwr0Reg lp_cpu_pwr0; // 0x17c
  /** LP CPU sleep request register; offset 0x180. */
  PmuLpCpuPwr1Reg lp_cpu_pwr1; // 0x180
  /** Software interrupt register; offset 0x184 (WT). */
  PmuHpLpCpuCommReg hp_lp_cpu_comm; // 0x184
  /** Address gap. Leave untouched. */
  uint32_t reserved8[157]; // 0x188-0x3f8
  /** Version control register; offset 0x3fc (R/W). */
  PmuDateReg date; // 0x3fc
} Pmu;

/** Volatile PMU register bank. */
#define PMU ((volatile Pmu *)PMU_BASE)

_Static_assert(offsetof(Pmu, hp_active_icg_modem) == 0x00c,
               "HP active modem gate offset");
_Static_assert(offsetof(Pmu, hp_active_bias) == 0x018, "HP active bias offset");
_Static_assert(offsetof(Pmu, hp_active_sysclk) == 0x024,
               "HP active sysclk offset");
_Static_assert(offsetof(Pmu, hp_sleep_icg_modem) == 0x074,
               "HP sleep modem gate offset");
_Static_assert(offsetof(Pmu, hp_sleep_bias) == 0x080, "HP sleep bias offset");
_Static_assert(offsetof(Pmu, hp_sleep_sysclk) == 0x08c,
               "HP sleep sysclk offset");
_Static_assert(offsetof(Pmu, lp_active_regulator0) == 0x09c,
               "LP active regulator offset");
_Static_assert(offsetof(Pmu, lp_sleep_lp_regulator0) == 0x0b4,
               "LP sleep regulator offset");
_Static_assert(offsetof(Pmu, lp_sleep_bias) == 0x0c8, "LP sleep bias offset");
_Static_assert(offsetof(Pmu, imm_sleep_sysclk) == 0x0d0,
               "Immediate sleep sysclk offset");
_Static_assert(offsetof(Pmu, imm_modem_icg) == 0x0dc,
               "Immediate modem gate offset");
_Static_assert(offsetof(Pmu, power_wait_timer0) == 0x0ec,
               "HP power timer offset");
_Static_assert(offsetof(Pmu, slp_wakeup_cntl3) == 0x12c,
               "Sleep minimum-time offset");
_Static_assert(offsetof(Pmu, slp_wakeup_cntl5) == 0x134,
               "Sleep wait target offset");
_Static_assert(offsetof(Pmu, slp_wakeup_cntl7) == 0x13c,
               "HP analog wait target offset");
_Static_assert(offsetof(Pmu, hp_lp_cpu_comm) == 0x184,
               "HP/LP software trigger offset");
_Static_assert(sizeof(Pmu) == 0x400, "PMU register bank size");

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
  PMU->imm_pad_hold_all.val = 1u << ((lp ? 28u : 30u) + (hold ? 0u : 1u));
}

/**
 * @brief Modify bit 18 of LP_CPU_PWR0. This position is reserved and has no
 * guaranteed stall effect.
 * @param stall True sets the bit, false clears it.
 */
static inline void pmu_hal_lp_force_stall(bool stall) {
  const uint32_t mask = PMU_LP_FORCE_STALL;
  PMU->lp_cpu_pwr0.val = (PMU->lp_cpu_pwr0.val & ~mask) | (stall ? mask : 0);
}

/**
 * @brief Sample bit 1 of LP_CPU_PWR0.
 * @return True when set. This reserved bit has no guaranteed status meaning.
 */
static inline bool pmu_hal_lp_stalled(void) {
  return (PMU->lp_cpu_pwr0.val & PMU_LP_STALL_READY) != 0;
}

/**
 * @brief Sample bit 0 of LP_CPU_PWR0.
 * @return True when set. This reserved bit cannot reliably distinguish waiting
 * from running.
 */
static inline bool pmu_hal_lp_waiting(void) {
  return (PMU->lp_cpu_pwr0.val & PMU_LP_WAITI_READY) != 0;
}

/**
 * @brief Set LP entry behavior without initiating sleep.
 * @param stall Stall LP during sleep.
 * @param reset Reset LP on entry. Use false to retain the CPU context.
 */
static inline void pmu_hal_lp_sleep_configure(bool stall, bool reset) {
  const uint32_t control = PMU->lp_cpu_pwr0.val & ~(PMU_LP_SLEEP_STALL_ENABLE |
                                                    PMU_LP_SLEEP_RESET_ENABLE);
  PMU->lp_cpu_pwr0.val = control | (stall ? PMU_LP_SLEEP_STALL_ENABLE : 0) |
                         (reset ? PMU_LP_SLEEP_RESET_ENABLE : 0);
}

/**
 * @brief Replace the LP wake mask without issuing a sleep trigger.
 * @param sources Combined PmuLpWakeSource bits. Zero removes all selected
 *     sources.
 */
static inline void pmu_hal_lp_set_wakeup_sources(uint16_t sources) {
  PMU->lp_cpu_pwr1.val = sources;
}

/**
 * @brief Read enabled LP wake sources.
 * @return Low 16 bits of LP_CPU_PWR1. These are enables, independent of the
 * cause.
 */
static inline uint16_t pmu_hal_lp_wakeup_sources(void) {
  return (uint16_t)PMU->lp_cpu_pwr1.val;
}

/**
 * @brief Order prior memory and peripheral writes, then request LP sleep with
 * the current wake mask. The caller must handle the transition.
 */
static inline void pmu_hal_lp_request_sleep(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU->lp_cpu_pwr1.val = PMU_LP_SLEEP_REQUEST | pmu_hal_lp_wakeup_sources();
}

/**
 * @brief Send one HP-to-LP trigger after publishing previous writes. No retry
 * or acknowledgement wait. LP must enable PMU_LP_WAKE_HP for wake.
 */
static inline void pmu_hal_wake_lp(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU->hp_lp_cpu_comm.val = PMU_HP_TRIGGER_LP;
}

/**
 * @brief Send one LP-to-HP trigger after publishing previous writes. No retry
 * or acknowledgement wait. HP must enable PMU_HP_WAKE_LP for wake.
 */
static inline void pmu_hal_wake_hp(void) {
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU->hp_lp_cpu_comm.val = PMU_LP_TRIGGER_HP;
}

/**
 * @brief Check the raw HP trigger on LP and clear just that event if present.
 * @return True if the event was pending even when its interrupt was masked.
 */
static inline bool pmu_hal_lp_ack_hp_trigger(void) {
  if (!(PMU->lp_int_raw.val & PMU_LP_IRQ_HP_TRIGGER))
    return false;
  PMU->lp_int_clear.val = PMU_LP_IRQ_HP_TRIGGER;
  return true;
}

/**
 * @brief Check the raw LP trigger on HP and clear just that event if present.
 * @return True if the event was pending even when its interrupt was masked.
 */
static inline bool pmu_hal_hp_ack_lp_trigger(void) {
  if (!(PMU->hp_int_raw.val & PMU_HP_IRQ_LP_TRIGGER))
    return false;
  PMU->hp_int_clear.val = PMU_HP_IRQ_LP_TRIGGER;
  return true;
}

/**
 * @brief Replace the HP wake mask at offset 0x128.
 * @param sources Combined PmuHpWakeSource flags. Zero selects none.
 */
static inline void pmu_hal_hp_set_wakeup_sources(uint32_t sources) {
  PMU->hp_wakeup_sources.val = sources;
}

/**
 * @brief Read HP wake enables at offset 0x128.
 * @return Current HP wake source mask.
 */
static inline uint32_t pmu_hal_hp_wakeup_sources(void) {
  return PMU->hp_wakeup_sources.val;
}

/**
 * @brief Read the hardware wake snapshot at offset 0x140 without clearing it.
 * @return Combined HP cause flags. Use hp_core_get_wakeup_cause() for the
 * retained copy.
 */
static inline uint32_t pmu_hal_hp_wakeup_cause(void) {
  return PMU->hp_wakeup_cause.val;
}

/**
 * @brief Allow selected active events to prevent sleep entry.
 * @param sources Combined HP wake flags. A nonzero mask enables rejection.
 *     Zero disables it.
 */
static inline void pmu_hal_hp_set_reject_sources(uint32_t sources) {
  PMU->hp_reject_config.val = sources ? (1u << 31) | sources : 0;
}

/**
 * @brief Read sleep rejection status at offset 0x144.
 * @return HP source mask explaining why a sleep request was refused.
 */
static inline uint32_t pmu_hal_hp_reject_cause(void) {
  return PMU->hp_reject_cause.val;
}

/**
 * @brief Erase the recorded rejection cause with a write trigger at offset
 * 0x130. Clear the interrupt separately.
 */
static inline void pmu_hal_hp_clear_reject_cause(void) {
  PMU->slp_wakeup_cntl4.val = 1u << 31;
}

/**
 * @brief Initialize PMU mode state and sleep timing for HP light and deep
 * sleep.
 *
 * HP only, and must run before the first sleep request. Programs usable HP
 * active and sleep clock, power and bias settings, keeps the LP domain clocks
 * available while HP sleeps, and loads the analog, digital and clock
 * stabilization times used by the PMU wake sequencer. Call again after every
 * reset; resets restore PMU registers to modes that cannot wake on silicon.
 */
void pmu_hal_init(void);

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
 * Bit 27 (dig_pad_slp_sel) in PMU->hp_sleep_sys_ctrl. One applies light-sleep
 * pad settings. Zero keeps normal settings.
 */
#define PMU_HP_SLEEP_PAD_SELECT (1u << 27)
/** Set to power down external flash power during HP sleep. */
#define PMU_HP_SLEEP_VDD_SPI_PD (1u << 21)
/** Set to put HP SRAM into deep-sleep retention mode. */
#define PMU_HP_SLEEP_HP_MEM_DSLP (1u << 22)
/**
 * Power-down bits for the four HP SRAM bank groups. The groups are controlled
 * by the peripheral domain unless the corresponding mask bits keep them up.
 */
#define PMU_HP_SLEEP_PD_HP_MEM (15u << 23)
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
/** Set to stall the HP CPU while the sleep state is active. */
#define PMU_HP_SLEEP_CPU_STALL (1u << 29)
/** Set to pause the watchdog during HP sleep. Clear to leave it running. */
#define PMU_HP_SLEEP_PAUSE_WDT (1u << 28)
/**
 * @brief Check the current masks at offsets 0x68 and 0xA8. The result covers
 * only the tested fields and does not validate the wake configuration.
 * @return True when bits 31 through 29 and 26 through 22 of the HP word and
 * bits 31 through 30 of the LP word are clear.
 */
static inline bool pmu_hal_hp_retention_safe(void) {
  const uint32_t hp_pd = (7u << 29) | (15u << 23) | (1u << 22);
  const uint32_t lp_pd = 3u << 30;
  return !(PMU->hp_sleep_dig_power.val & hp_pd) &&
         !(PMU->lp_sleep_dig_power.val & lp_pd);
}

/**
 * @brief Enable the HP active-state system PLL (BBPLL).
 *
 * Sets PMU_HP_ACTIVE_XPD_BBPLL and programs the PLL stabilization delay.
 * This prepares and powers the PLL; it does not select it as HP_ROOT_CLK.
 *
 */
static inline void pmu_hal_hp_bbpll_start() {
  PMU->hp_active_hp_ck_power.bits.xpd_bbpll = 1;

  /* Default reset value is 0x0100. */
  PMU->power_ck_wait_cntl.bits.wait_pll_stable = 0x0100;
}
