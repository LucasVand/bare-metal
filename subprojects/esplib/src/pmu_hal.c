#include "pmu_hal.h"
#include "task_cross_core.h"

// Values follow Espressif's ESP-IDF and esp-hal PMU initialization and sleep
// parameter defaults for the ESP32-C6. The manual documents the register
// fields but does not specify all of these recommended values or constants.
// The minimum-sleep and LP analog-wait cycle counts assume a 150 kHz slow
// clock; longer waits occur when a different slow clock is selected. Each
// wait is measured in the clock domain named by the field, not microseconds.
enum {
  PMU_ICG_MODEM_SLEEP = 0,
  PMU_ICG_MODEM_ACTIVE = 2,
  // 450 us minimum sleep at the default 150 kHz slow clock.
  PMU_HP_MIN_SLP_CYCLES = 68,
  PMU_LP_MIN_SLP_CYCLES = 68,
  PMU_SLEEP_PROTECT_HP_LP = 2,
  PMU_HP_ANALOG_WAIT_CYCLES = 2419,
  // 500 us analog wake wait at the default 150 kHz slow clock.
  PMU_LP_ANALOG_WAIT_CYCLES = 75,
  PMU_MODEM_WAIT_CYCLES = 20700,
  PMU_HP_DIGITAL_WAIT_CYCLES = 32,
  PMU_LP_DIGITAL_WAIT_CYCLES = 32,
  PMU_XTAL_STABLE_CYCLES = 30,
  PMU_PLL_STABLE_CYCLES = 2,
  PMU_IMM_UPDATE_DIG_ICG_SWITCH = 1u << 28,
  PMU_IMM_UPDATE_DIG_ICG_MODEM = 1u << 31,
};

void pmu_hal_init(void) {
  // HP_ACTIVE defaults. The PMU applies this state again when waking from
  // sleep, so its root clock gate and analog bias must be enabled.
  PmuHpSysClkReg active_sysclk = {.val = 0};
  active_sysclk.bits.icg_sys_clock_en = 1;
  active_sysclk.bits.sys_clk_slp_sel = 0;
  active_sysclk.bits.icg_slp_sel = 0;
  active_sysclk.bits.dig_sys_clk_sel = 0;
  PMU->hp_active_dig_power.val = 0;
  PMU->hp_active_icg_hp_func.val = 0xffffffffu;
  PMU->hp_active_icg_hp_apb.val = 0xffffffffu;
  PMU->hp_active_icg_modem.bits.code = PMU_ICG_MODEM_ACTIVE;
  PMU->hp_active_hp_sys_cntl.val = 0;
  PmuHpCkPowerReg active_clk = {.val = 0};
  active_clk.bits.xpd_bb_i2c = 1;
  active_clk.bits.xpd_bbpll_i2c = 1;
  active_clk.bits.xpd_bbpll = 1;
  PMU->hp_active_hp_ck_power.val = active_clk.val;
  PmuHpBiasReg active_bias = {.val = 0};
  active_bias.bits.xpd_bias = 1;
  PMU->hp_active_bias.val = active_bias.val;
  PMU->hp_active_sysclk.val = active_sysclk.val;
  PMU->hp_active_xtal.bits.xpd_xtal = 1;

  // HP_SLEEP defaults. PMU takes control of the root clock source and gating
  // on entry, selects the crystal as the sleep source and keeps the modem and
  // PLL clock trees isolated.
  PmuHpSysClkReg sleep_sysclk = {.val = 0};
  sleep_sysclk.bits.icg_sys_clock_en = 0;
  sleep_sysclk.bits.sys_clk_slp_sel = 1;
  sleep_sysclk.bits.icg_slp_sel = 1;
  sleep_sysclk.bits.dig_sys_clk_sel = 0;
  PMU->hp_sleep_dig_power.val = 0;
  PMU->hp_sleep_icg_hp_func.val = 0;
  PMU->hp_sleep_icg_hp_apb.val = 0;
  PMU->hp_sleep_icg_modem.bits.code = PMU_ICG_MODEM_SLEEP;
  PMU->hp_sleep_sys_ctrl.val = 0;
  PmuHpCkPowerReg sleep_clk = {.val = 0};
  sleep_clk.bits.i2c_iso_en = 1;
  sleep_clk.bits.i2c_retention = 1;
  sleep_clk.bits.xpd_bb_i2c = 1;
  sleep_clk.bits.xpd_bbpll_i2c = 0;
  sleep_clk.bits.xpd_bbpll = 0;
  PMU->hp_sleep_hp_ck_power.val = sleep_clk.val;
  PMU->hp_sleep_bias.val = 0;
  PMU->hp_sleep_sysclk.val = sleep_sysclk.val;
  PMU->hp_sleep_xtal.bits.xpd_xtal = 1;

  // LP state used while HP sleeps. Keep XTAL32K, RC32K and RC_FAST available
  // so LP timers, GPIO wake detection and the LP CPU continue running.
  PMU->lp_sleep_dig_power.val = 0;
  PmuHpLpCkPowerReg lp_active_clk = {.val = 0};
  lp_active_clk.bits.xpd_xtal32k = 1;
  lp_active_clk.bits.xpd_rc32k = 1;
  lp_active_clk.bits.xpd_fosc_clk = 1;
  PMU->hp_sleep_lp_ck_power.val = lp_active_clk.val;

  PMU->lp_sleep_lp_dig_power.val = 0;
  PmuLpCkPowerReg lp_sleep_clk = {.val = 0};
  lp_sleep_clk.bits.xpd_xtal32k = 1;
  lp_sleep_clk.bits.xpd_rc32k = 1;
  lp_sleep_clk.bits.xpd_fosc_clk = 1;
  PMU->lp_sleep_lp_ck_power.val = lp_sleep_clk.val;
  PMU->lp_sleep_xtal.bits.xpd_xtal = 1;

  // Minimum sleep durations, sleep protection and stabilization waits.
  PmuSlpWakeupCntl3Reg min_sleep = {.val = 0};
  min_sleep.bits.hp_min_slp_val = PMU_HP_MIN_SLP_CYCLES;
  min_sleep.bits.lp_min_slp_val = PMU_LP_MIN_SLP_CYCLES;
  min_sleep.bits.sleep_prt_sel = PMU_SLEEP_PROTECT_HP_LP;
  PMU->slp_wakeup_cntl3.val = min_sleep.val;

  PmuSlpWakeupCntl5Reg waits = {.val = 0};
  waits.bits.modem_wait_target = PMU_MODEM_WAIT_CYCLES;
  waits.bits.lp_ana_wait_target = PMU_LP_ANALOG_WAIT_CYCLES;
  PMU->slp_wakeup_cntl5.val = waits.val;

  PmuSlpWakeupCntl7Reg hp_analog_wait = {.val = 0};
  hp_analog_wait.bits.ana_wait_target = PMU_HP_ANALOG_WAIT_CYCLES;
  PMU->slp_wakeup_cntl7.val = hp_analog_wait.val;

  PmuPowerWaitTimer0Reg hp_timer = {.val = PMU->power_wait_timer0.val};
  hp_timer.bits.powerup_timer = PMU_HP_DIGITAL_WAIT_CYCLES;
  hp_timer.bits.wait_timer = PMU_HP_DIGITAL_WAIT_CYCLES;
  PMU->power_wait_timer0.val = hp_timer.val;

  PmuPowerWaitTimer1Reg lp_timer = {.val = PMU->power_wait_timer1.val};
  lp_timer.bits.powerup_timer = PMU_LP_DIGITAL_WAIT_CYCLES;
  lp_timer.bits.wait_timer = PMU_LP_DIGITAL_WAIT_CYCLES;
  PMU->power_wait_timer1.val = lp_timer.val;

  PMU->power_ck_wait_cntl.bits.wait_xtal_stable = PMU_XTAL_STABLE_CYCLES;
  PMU->power_ck_wait_cntl.bits.wait_pll_stable = PMU_PLL_STABLE_CYCLES;

  // Apply the newly written clock-gating and sleep clock selection values.
  PMU->imm_sleep_sysclk.val = PMU_IMM_UPDATE_DIG_ICG_SWITCH;
  PMU->imm_modem_icg.val = PMU_IMM_UPDATE_DIG_ICG_MODEM;
}

void pmu_hal_hp_request_sleep(void) {
  task_cross_core_suspend();
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU->slp_wakeup_cntl0.val = 1u << 31;
}

void pmu_hal_hp_resume_queues(void) { task_cross_core_resume(); }

