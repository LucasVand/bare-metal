/**
 * @file lp_regs.h
 * @brief ESP32-C6 LP register views for little-endian RV32.
 *
 * Each union covers one 32-bit register. Read val once through the volatile
 * peripheral, then inspect bits on the local copy for a consistent snapshot.
 * Brackets give inclusive bit positions, with bit 0 least significant.
 * Reset values describe hardware reset, before firmware configuration.
 *
 * R/W and W/R allow reads and writes. RO and HRO are read-only. WT triggers
 * an action when written with 1. W1C clears the selected flags on a 1.
 * Avoid bitfield writes to triggers, clear flags or mixed status registers.
 * A read-modify-write can acknowledge unrelated events or repeat a command.
 * Use a deliberate full-word write that preserves ordinary control bits.
 *
 * Unnamed bits are reserved. Some named layout fields also occupy reserved
 * or unspecified positions. Their names and access labels describe the C
 * layout only. Preserve those positions and do not rely on their readback.
 */
#pragma once

#include <stdint.h>

#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "ESP32-C6 register fields require little-endian bit ordering"
#endif

typedef union {
  uint32_t val;
  struct {
    uint32_t : 24;
    /**
     * No public gate polarity or switching sequence is specified for the
     * random number generator clock.
     */
    uint32_t rng_ck_en : 1;        // [24] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * one-time programmable memory debug clock.
     */
    uint32_t otp_dbg_ck_en : 1;    // [25] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * LP UART clock.
     */
    uint32_t lp_uart_ck_en : 1;    // [26] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * LP IO clock.
     */
    uint32_t lp_io_ck_en : 1;      // [27] R/W
    /**
     * Set to 1 to enable the LP I2C serial clock source. Recalculate bus
     * timing after changing the source frequency.
     */
    uint32_t lp_ext_i2c_ck_en : 1; // [28] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * analog I2C clock.
     */
    uint32_t lp_ana_i2c_ck_en : 1; // [29] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * eFuse controller clock.
     */
    uint32_t efuse_ck_en : 1;      // [30] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * LP CPU clock.
     */
    uint32_t lp_cpu_ck_en : 1;     // [31] R/W
  } bits;
} LpPeriClkEnReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 23;
    /** No public reset sequence is specified for the LP bus. */
    uint32_t bus_reset_en : 1; // [23] WT
    uint32_t : 1;
    /**
     * No public reset sequence is specified for the one-time programmable
     * memory debug.
     */
    uint32_t otp_dbg_reset_en : 1;    // [25] R/W
    /** No public reset sequence is specified for the LP UART. */
    uint32_t lp_uart_reset_en : 1;    // [26] R/W
    /** No public reset sequence is specified for the LP IO. */
    uint32_t lp_io_reset_en : 1;      // [27] R/W
    /** No public reset sequence is specified for the external LP I2C. */
    uint32_t lp_ext_i2c_reset_en : 1; // [28] R/W
    /** No public reset sequence is specified for the analog I2C. */
    uint32_t lp_ana_i2c_reset_en : 1; // [29] R/W
    /** No public reset sequence is specified for the eFuse controller. */
    uint32_t efuse_reset_en : 1;      // [30] R/W
    /** No public reset sequence is specified for the LP CPU. */
    uint32_t lp_cpu_reset_en : 1;     // [31] WT
  } bits;
} LpPeriResetEnReg;

/**
 * LPPERI_CPU_REG at offset 0x000C.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    /**
     * Zero permits an LP JTAG connection. One makes LP unavailable to the
     * debugger. Reset value 1.
     */
    uint32_t debug_unavailable : 1; // [31] R/W
  } bits;
} LpPeriCpuReg;

/**
 * LP_PERI_BUS_TIMEOUT_CONF_REG at offset 0x0010.
 * @warning Layout mismatch. The LP bus timeout register specifies
 * threshold bits 15 through 0, clear bit 16 and protection bit 17. This
 * type places them at bits 29 through 14, 30 and 31. Do not use this
 * bitfield layout for MMIO without verifying the target.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 14;
    /**
     * Access timeout for LP peripheral registers, measured in cycles of
     * the corresponding bus clock domain. The hardware field occupies bits
     * 15 through 0 and resets to 0xFFFF.
     */
    uint32_t lp_peri_timeout_thres : 16;     // [29:14] R/W
    /**
     * Write 1 to acknowledge an LP bus timeout. Read the requester ID
     * before clearing the interrupt. The hardware trigger is bit 16.
     */
    uint32_t lp_peri_timeout_int_clear : 1;  // [30] WT
    /**
     * Set to 1 to monitor LP peripheral accesses for timeouts. Zero
     * disables protection. The hardware enable is bit 17 and resets to 1.
     */
    uint32_t lp_peri_timeout_protect_en : 1; // [31] R/W
  } bits;
} LpPeriBusTimeoutReg;

/**
 * LP_PERI_BUS_TIMEOUT_UID_REG at offset 0x0018.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Requester at the LP peripheral timeout. Bits 4 through 0 hold the
     * bus master ID and bits 6 and 5 its permissions. Clearing the
     * interrupt clears this record. Reset value 0x0.
     */
    const uint32_t lp_peri_timeout_uid : 7; // [6:0] RO
    uint32_t : 25;
  } bits;
} LpPeriBusTimeoutUidReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * LP UART wake acknowledgement. No independent clear sequence is
     * specified.
     */
    uint32_t uart_wakeup_flag_clr : 1; // [0] WT
    /**
     * LP UART wake indication. The relationship to the separate clear
     * trigger is unspecified.
     */
    uint32_t uart_wakeup_flag : 1;     // [1] W1C
    uint32_t : 27;
    /**
     * Set to 1 to allow the LP UART receive pulse count to trigger
     * wake-up. Select UART as a power management wake source as well.
     */
    uint32_t uart_wakeup_en : 1;    // [29] R/W
    /**
     * LP UART memory power-down override. Priority relative to the
     * power-up override is unspecified.
     */
    uint32_t uart_mem_force_pd : 1; // [30] R/W
    /**
     * LP UART memory power-up override. Priority relative to the
     * power-down override is unspecified.
     */
    uint32_t uart_mem_force_pu : 1; // [31] R/W
  } bits;
} LpPeriMemCtrlReg;

/**
 * LPPERI_INTERRUPT_SOURCE_REG at offset 0x0020. LP interrupt source
 * bitmap. Bits identify requesting peripherals and may be set together.
 * Bit 4 is reserved. Service each source at its peripheral.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * One indicates an LP GPIO interrupt. Check the LP IO pin status to
     * identify the requesting pin. Reset value 0.
     */
    const uint32_t gpio : 1;  // [0] RO
    /**
     * One indicates an LP I2C interrupt. Inspect the controller interrupt
     * status for the event. Reset value 0.
     */
    const uint32_t i2c : 1;   // [1] RO
    /**
     * One indicates an LP UART interrupt. Inspect the UART interrupt
     * status for the event. Reset value 0.
     */
    const uint32_t uart : 1;  // [2] RO
    /**
     * One indicates the LP interrupt output from the RTC timer. Reset
     * value 0.
     */
    const uint32_t timer : 1; // [3] RO
    uint32_t : 1;
    /**
     * One indicates an interrupt from the LP power management unit. Reset
     * value 0.
     */
    const uint32_t pmu : 1; // [5] RO
    uint32_t : 26;
  } bits;
} LpPeriInterruptSourceReg;

typedef union {
  uint32_t val;
  struct {
    /** LP peripheral version field. No revision encoding is specified. */
    uint32_t lpperi_date : 31; // [30:0] R/W
    /** No register clock gating polarity is specified for this block. */
    uint32_t clk_en : 1;       // [31] R/W
  } bits;
} LpPeriDateReg;

/**
 * LP_AON_GPIO_MUX_REG at offset 0x0028.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Bit n controls GPIO n for pins 0 through 7. Set the bit for LP IO
     * MUX control of input and output, or clear it for normal IO MUX
     * control. Only GPIO0 through GPIO7 support deep-sleep wake. Reset
     * value 0.
     */
    uint32_t gpio_mux_sel : 8; // [7:0] R/W
    uint32_t : 24;
  } bits;
} LpAonGpioMuxReg;

/**
 * LP_AON_SYS_CFG_REG at offset 0x0034.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 30;
    /**
     * Write 1 to reset the CPU and switch SPI boot to joint download boot
     * if EFUSE_DIS_FORCE_DOWNLOAD is clear. Zero has no effect. Reset
     * value 0.
     */
    uint32_t force_download_boot : 1; // [30] R/W
    /**
     * Write 1 to trigger a software reset of the HP system. Zero has no
     * effect. The reset cause is 0x03. Reset value 0.
     */
    uint32_t hpsys_sw_reset : 1;      // [31] WT
  } bits;
} LpAonSysCfgReg;

/**
 * LP_AON_CPUCORE0_CFG_REG at offset 0x0038.
 */
typedef union {
  uint32_t val;
  struct {
    /** Reserved CPU stall field. No stall or release code is specified. */
    uint32_t cpu_core0_sw_stall : 8; // [7:0] R/W
    uint32_t : 20;
    /**
     * Write 1 to reset the HP CPU alone. Zero has no effect. The reset
     * cause is 0x0C. Reset value 0.
     */
    uint32_t cpu_core0_sw_reset : 1;          // [28] WT
    /** Reserved debug control. No halt-on-reset behavior is defined here. */
    uint32_t cpu_core0_ocd_halt_on_reset : 1; // [29] R/W
    /**
     * Select the HP CPU startup vector. 1 starts from RTC fast memory. 0
     * selects the normal startup path. Reset value 1.
     */
    uint32_t cpu_core0_stat_vector_sel : 1;   // [30] R/W
    /** Reserved debug reset mask. The affected reset paths are unspecified. */
    uint32_t cpu_core0_dreset_mask : 1;       // [31] R/W
  } bits;
} LpAonCpucore0CfgReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    /**
     * IO multiplexer reset override. The reset events it covers are
     * unspecified.
     */
    uint32_t io_mux_reset_disable : 1; // [31] R/W
  } bits;
} LpAonIoMuxReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * External wake status. The pin mapping and lifetime of this snapshot
     * are unspecified.
     */
    const uint32_t ext_wakeup_status : 8; // [7:0] RO
    uint32_t : 6;
    /**
     * External wake acknowledgement. The set of flags affected is
     * unspecified.
     */
    uint32_t ext_wakeup_status_clr : 1; // [14] WT
    /**
     * External wake input selection. No per-pin encoding is specified for
     * this field.
     */
    uint32_t ext_wakeup_sel : 8;        // [22:15] R/W
    /**
     * External wake polarity. No mapping of bit values to active levels is
     * specified here.
     */
    uint32_t ext_wakeup_lv : 8;         // [30:23] R/W
    /**
     * External wake filter. No pulse duration or sampling rule is
     * specified.
     */
    uint32_t ext_wakeup_filter : 1;     // [31] R/W
  } bits;
} LpAonExtWakeupCntlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    /** USB reset override. The reset events it covers are unspecified. */
    uint32_t usb_reset_disable : 1; // [31] R/W
  } bits;
} LpAonUsbReg;

/**
 * LP_AON_LPBUS_REG at offset 0x0048. LP SRAM clock handover. Select the
 * target mode, trigger an update, then wait for completion. Avoid
 * switching modes during a memory access.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 16;
    /**
     * LP SRAM write pulse trim. No timing scale or calibration procedure
     * is specified.
     */
    uint32_t fast_mem_wpulse : 3; // [18:16] R/W
    /**
     * LP SRAM write adjustment trim. No timing scale or calibration
     * procedure is specified.
     */
    uint32_t fast_mem_wa : 3;     // [21:19] R/W
    /**
     * LP SRAM read adjustment trim. No timing scale or calibration
     * procedure is specified.
     */
    uint32_t fast_mem_ra : 2;     // [23:22] R/W
    uint32_t : 4;
    /**
     * Reserved. Check fast_mem_mux_sel_status for completion of an LP SRAM
     * mode switch.
     */
    const uint32_t fast_mem_mux_fsm_idle : 1;   // [28] RO
    /**
     * Read after triggering an LP SRAM clock switch. Zero indicates
     * completion. One means the switch has not completed. Reset value 1.
     */
    const uint32_t fast_mem_mux_sel_status : 1; // [29] RO
    /**
     * Write 1 after setting fast_mem_mux_sel to start the access mode
     * change. Wait for fast_mem_mux_sel_status to clear before relying on
     * the new mode. Reset value 0.
     */
    uint32_t fast_mem_mux_sel_update : 1;       // [30] WT
    /**
     * LP SRAM clock. 0 uses the LP CPU clock and favors LP access. 1 uses
     * the HP CPU clock and favors HP access. The other core incurs
     * synchronization latency. Apply with fast_mem_mux_sel_update. Reset
     * value 1.
     */
    uint32_t fast_mem_mux_sel : 1;              // [31] R/W
  } bits;
} LpAonLpbusReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    /**
     * SDIO active timing. No time unit or conversion from code to duration
     * is specified.
     */
    uint32_t sdio_act_dnum : 10; // [31:22] R/W
  } bits;
} LpAonSdioActiveReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * LP event task matrix wake acknowledgement. No independent clear
     * sequence is defined.
     */
    uint32_t lpcore_etm_wakeup_flag_clr : 1; // [0] WT
    /**
     * LP event task matrix wake indication. The relationship to the
     * separate clear trigger is unspecified.
     */
    uint32_t lpcore_etm_wakeup_flag : 1;     // [1] W1C
    uint32_t : 29;
    /**
     * LP core disable control. No stop or restart sequence is defined for
     * this field.
     */
    uint32_t lpcore_disable : 1; // [31] R/W
  } bits;
} LpAonLpcoreReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 29;
    /** SAR ADC2 power detector trim. No physical scale is specified. */
    uint32_t sar2_pwdet_cct : 3; // [31:29] R/W
  } bits;
} LpAonSarCctReg;

typedef union {
  uint32_t val;
  struct {
    /** Always-on block revision. No encoding is specified. */
    uint32_t date : 31;  // [30:0] R/W
    /** No register clock gating polarity is specified for this block. */
    uint32_t clk_en : 1; // [31] R/W
  } bits;
} LpAonDateReg;

/**
 * LP_CLKRST_LP_CLK_CONF_REG at offset 0x0000.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * LP slow clock source. 0 selects the slow RC oscillator, 1 the 32 kHz
     * crystal, 2 the external slow clock on GPIO0. 3 is invalid. Reset
     * value 0x0.
     */
    uint32_t slow_clk_sel : 2;    // [1:0] R/W
    /**
     * LP fast clock source. 0 selects the fast RC oscillator. 1 selects
     * the main crystal divided by two. Reset value 1.
     */
    uint32_t fast_clk_sel : 1;    // [2] R/W
    /** Reserved. No LP peripheral divisor encoding is defined here. */
    uint32_t lp_peri_div_num : 8; // [10:3] R/W
    uint32_t : 21;
  } bits;
} LpClkRstClkConfReg;

/**
 * LP_CLKRST_LP_CLK_PO_EN_REG at offset 0x0004.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Route LP_DYN_SLOW_CLK toward the output pad with 1. Zero blocks this
     * output path. Reset value 1.
     */
    uint32_t aon_slow_oen : 1;   // [0] R/W
    /**
     * Route LP_DYN_FAST_CLK toward the output pad with 1. Zero blocks this
     * output path. Reset value 1.
     */
    uint32_t aon_fast_oen : 1;   // [1] R/W
    /**
     * Route OSC_SLOW_CLK toward the output pad with 1. Zero blocks this
     * output path. Reset value 1.
     */
    uint32_t sosc_oen : 1;       // [2] R/W
    /**
     * Route RC_FAST_CLK toward the output pad with 1. Zero blocks this
     * output path. Reset value 1.
     */
    uint32_t fosc_oen : 1;       // [3] R/W
    /** Reserved. Use xtal32k_oen for the 32 kHz crystal output path. */
    uint32_t osc32k_oen : 1;     // [4] R/W
    /**
     * Route XTAL32K_CLK toward the output pad with 1. Zero blocks this
     * output path. Reset value 1.
     */
    uint32_t xtal32k_oen : 1;    // [5] R/W
    /**
     * Route the eFuse controller clock toward the output pad with 1. Zero
     * blocks this output path. Reset value 1.
     */
    uint32_t core_efuse_oen : 1; // [6] R/W
    /**
     * Route LP_SLOW_CLK toward the output pad with 1. Zero blocks this
     * output path. Reset value 1.
     */
    uint32_t slow_oen : 1;       // [7] R/W
    /**
     * Route LP_FAST_CLK toward the output pad with 1. Zero blocks this
     * output path. Reset value 1.
     */
    uint32_t fast_oen : 1;       // [8] R/W
    /**
     * Route the random number generator clock toward the output pad with
     * 1. Zero blocks this output path. Reset value 1.
     */
    uint32_t rng_oen : 1;        // [9] R/W
    /**
     * Route the LP bus clock toward the output pad with 1. Zero blocks
     * this output path. Reset value 1.
     */
    uint32_t lpbus_oen : 1;      // [10] R/W
    uint32_t : 21;
  } bits;
} LpClkRstClkPoEnReg;

/**
 * LP_CLKRST_LP_CLK_EN_REG at offset 0x0008.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    /**
     * Set to 1 to keep the LP fast clock gate open. Zero lets hardware
     * manage the gate. Reset value 0.
     */
    uint32_t fast_ori_gate : 1; // [31] R/W
  } bits;
} LpClkRstClkEnReg;

/**
 * LP_CLKRST_LP_RST_EN_REG at offset 0x000C.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 28;
    /**
     * Write 1 to reset the always-on portion of the eFuse controller. Zero
     * has no effect. Reset value 0.
     */
    uint32_t aon_efuse_core_reset_en : 1; // [28] R/W
    /** Write 1 to reset the RTC timer. Zero has no effect. Reset value 0. */
    uint32_t lp_timer_reset_en : 1;       // [29] R/W
    /**
     * Write 1 to reset the RTC watchdog and super watchdog. Zero has no
     * effect. Reset value 0.
     */
    uint32_t wdt_reset_en : 1;            // [30] R/W
    /**
     * Write 1 to reset the analog peripherals, including the brownout
     * controller. Zero has no effect. Reset value 0.
     */
    uint32_t ana_peri_reset_en : 1;       // [31] R/W
  } bits;
} LpClkRstRstEnReg;

/**
 * LP_CLKRST_RESET_CAUSE_REG at offset 0x0010. Reset history. The reset
 * cause identifies why the CPU restarted. A deep-sleep reset code does not
 * identify the wake source.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Last reset code. Zero means cleared. Chip reset (0x01) can follow
     * power-on or brownout. Other reset sources are
     * - 0x03 software system reset, 0x05 deep-sleep wake, 0x06 reserved.
     * - 0x07, 0x08 and 0x09 core reset by main watchdog 0, main watchdog 1
     *   and RTC watchdog respectively.
     * - 0x0B CPU reset by main watchdog 0, 0x0C software CPU reset, 0x0D
     *   CPU reset by RTC watchdog, 0x11 CPU reset by main watchdog 1.
     * - 0x0F brownout, 0x10 RTC watchdog system reset, 0x12 super
     *   watchdog.
     * - 0x14 eFuse CRC error, 0x15 USB serial reset, 0x16 USB JTAG reset
     *   and 0x18 JTAG CPU reset. Reset value 0.
     */
    const uint32_t reset_cause : 5;      // [4:0] RO
    /** Reserved. Use reset_cause to identify the reset event. */
    const uint32_t core0_reset_flag : 1; // [5] RO
    uint32_t : 23;
    /**
     * Write 1 to erase the recorded reset cause. Read reset_cause first if
     * the application needs it. Zero has no effect. Reset value 0.
     */
    uint32_t core0_reset_cause_clr : 1; // [29] WT
    /** Reserved. No software reset flag set operation is defined here. */
    uint32_t core0_reset_flag_set : 1;  // [30] WT
    /** Reserved. Use core0_reset_cause_clr to erase the reset cause. */
    uint32_t core0_reset_flag_clr : 1;  // [31] WT
  } bits;
} LpClkRstResetCauseReg;

/**
 * LP_CLKRST_CPU_RESET_REG at offset 0x0014.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    /**
     * Duration of the CPU reset pulse from the RTC watchdog, in
     * LP_DYN_FAST_CLK cycles. Reset value 1.
     */
    uint32_t rtc_wdt_cpu_reset_length : 3; // [24:22] R/W
    /**
     * Set to 1 to allow the RTC watchdog to reset the CPU on timeout. Zero
     * blocks this reset path. Reset value 0.
     */
    uint32_t rtc_wdt_cpu_reset_en : 1;     // [25] R/W
    /**
     * Delay from CPU stall to CPU reset, in LP_DYN_FAST_CLK cycles, when
     * cpu_stall_en is set. Reset value 1.
     */
    uint32_t cpu_stall_wait : 5;           // [30:26] R/W
    /**
     * Set to 1 to stall the CPU before RTC watchdog or software CPU reset.
     * Zero skips the preliminary stall. Reset value 0.
     */
    uint32_t cpu_stall_en : 1;             // [31] R/W
  } bits;
} LpClkRstCpuResetReg;

/**
 * LP_CLKRST_FOSC_CNTL_REG at offset 0x0018.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    /**
     * Fast RC oscillator trim. Larger values increase the oscillator
     * frequency. The code is not a frequency in Hz. Reset value 0xac.
     */
    uint32_t fosc_dfreq : 10; // [31:22] R/W
  } bits;
} LpClkRstFoscCntlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    /** RC oscillator trim. No frequency transfer function is specified. */
    uint32_t rc32k_dfreq : 10; // [31:22] R/W
  } bits;
} LpClkRstRc32kCntlReg;

/**
 * LP_CLKRST_CLK_TO_HP_REG at offset 0x0020.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 28;
    /**
     * Set to 1 to pass the 32 kHz crystal clock into the HP system. Zero
     * blocks that path. Reset value 1.
     */
    uint32_t icg_hp_xtal32k : 1; // [28] R/W
    /**
     * Set to 1 to pass the slow RC oscillator clock into the HP system.
     * Zero blocks that path. Reset value 1.
     */
    uint32_t icg_hp_sosc : 1;    // [29] R/W
    /** Reserved. Use icg_hp_xtal32k to route the 32 kHz crystal to HP. */
    uint32_t icg_hp_osc32k : 1;  // [30] R/W
    /**
     * Set to 1 to pass the fast RC oscillator clock into the HP system.
     * Zero blocks that path. Reset value 1.
     */
    uint32_t icg_hp_fosc : 1;    // [31] R/W
  } bits;
} LpClkRstClkToHpReg;

/**
 * LP_CLKRST_LPMEM_FORCE_REG at offset 0x0024.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    /**
     * Set to 1 to keep the LP memory clock gate open. Zero restores
     * automatic hardware gating. Reset value 0.
     */
    uint32_t lpmem_clk_force_on : 1; // [31] R/W
  } bits;
} LpClkRstLpmemForceReg;

/**
 * LP_CLKRST_LPPERI_REG at offset 0x0028.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 30;
    /**
     * LP I2C source. 0 selects LP_FAST_CLK. 1 selects the main crystal
     * divided by two. Enable the source with lp_ext_i2c_ck_en and adjust
     * bus timing to match. Reset value 0.
     */
    uint32_t lp_i2c_clk_sel : 1;  // [30] R/W
    /**
     * LP UART source. 0 selects LP_FAST_CLK. 1 selects the main crystal
     * divided by two. Reset value 0.
     */
    uint32_t lp_uart_clk_sel : 1; // [31] R/W
  } bits;
} LpClkRstLpperiReg;

/**
 * LP_CLKRST_XTAL32K_REG at offset 0x002C.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    /**
     * DRES setting for the 32 kHz crystal oscillator. No physical scale or
     * tuning procedure is specified. Preserve the board setting. Reset
     * value 3.
     */
    uint32_t dres_xtal32k : 3; // [24:22] R/W
    /**
     * DGM setting for the 32 kHz crystal oscillator. No physical scale or
     * tuning procedure is specified. Preserve the board setting. Reset
     * value 3.
     */
    uint32_t dgm_xtal32k : 3;  // [27:25] R/W
    /**
     * DBUF setting for the 32 kHz crystal oscillator. No physical scale or
     * tuning procedure is specified. Preserve the board setting. Reset
     * value 0.
     */
    uint32_t dbuf_xtal32k : 1; // [28] R/W
    /**
     * DAC setting for the 32 kHz crystal oscillator. No physical scale or
     * tuning procedure is specified. Preserve the board setting. Reset
     * value 3.
     */
    uint32_t dac_xtal32k : 3;  // [31:29] R/W
  } bits;
} LpClkRstXtal32kReg;

/**
 * LP_CLKRST_DATE_REG at offset 0x03FC.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Revision identifier for the LP clock and reset block. Reset value
     * 0x2206090.
     */
    uint32_t clkrst_date : 31; // [30:0] R/W
    /** Reserved. No register clock gating behavior is specified here. */
    uint32_t clk_en : 1;       // [31] R/W
  } bits;
} LpClkRstDateReg;
