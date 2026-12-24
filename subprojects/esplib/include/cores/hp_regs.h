/**
 * @file hp_regs.h
 * @brief ESP32-C6 HP register views for little-endian RV32.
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

/**
 * INTPRI_CORE0_CPU_INT_PRI_n_REG at offset 0x000C + 4 times the line
 * number n (0 through 31).
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * External CPU interrupt priority, from 1 (lowest) through 15
     * (highest). Use the enable mask to disable a line. Lines 0, 3, 4 and
     * 7 are reserved for local interrupts with fixed priorities. Reset
     * value 0.
     */
    uint32_t priority : 4; // [3:0] R/W
    uint32_t : 28;
  } bits;
} HpIntPriPriorityReg;

/**
 * INTPRI_CORE0_CPU_INT_THRESH_REG at offset 0x008C.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Lowest external priority admitted. Equality passes. Zero admits all
     * enabled priorities and values above 15 block all external lines.
     * Local interrupts bypass this filter. Reset value 0.
     */
    uint32_t threshold : 8; // [7:0] R/W
    uint32_t : 24;
  } bits;
} HpIntPriThresholdReg;

/**
 * INTPRI_CPU_INTR_FROM_CPU_n_REG at offset 0x0090 + 4 times the input
 * number n (0 through 3).
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Software interrupt input n, where n is 0 through 3. These inputs map
     * to interrupt matrix sources 22 through 25 respectively. Route the
     * chosen source to an enabled CPU line. Reset value 0.
     */
    uint32_t trigger : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpIntPriFromCpuReg;

/**
 * Shared version field. Reset identifiers are 0x2201090 for interrupt
 * priority and 0x2206110 for HP system control.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Module revision identifier. Its value depends on the peripheral
     * using this layout.
     */
    uint32_t date : 28; // [27:0] R/W
    uint32_t : 4;
  } bits;
} HpDateReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * Register clock gate control. On the debug assistant, 1 enables clock
     * gating and 0 disables gating. Other blocks may assign different
     * meanings to this bit.
     */
    uint32_t clk_en : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpClockGateReg;

typedef union {
  uint32_t val;
  struct {
    /** Redundancy control. No public enable sequence is defined. */
    uint32_t redcy_ena : 1;          // [0] W/R
    /** Redundancy result. No pass or fail encoding is defined. */
    const uint32_t redcy_result : 1; // [1] RO
    uint32_t : 30;
  } bits;
} HpRndEcoReg;

/**
 * MSIP and USIP at CPU subsystem offsets 0x1800 and 0x1C00.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Software interrupt pending bit for the addressed privilege mode.
     * Write 1 to request service and 0 to withdraw it. Machine and user
     * software interrupts use IDs 3 and 0 respectively. Reset value 0.
     */
    uint32_t sip : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpClintSipReg;

/**
 * MTIMECTL at CPU subsystem offset 0x1804. Machine timer control,
 * interrupt ID 7. MTIME and UTIME share one counter. Each mode has its own
 * compare value and interrupt enable.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Set to 1 to run the shared 64-bit timer counter. Zero disables
     * counting. User mode reads the same count through UTIME. Reset value
     * 0.
     */
    uint32_t counter_en : 1;             // [0] R/W
    /**
     * Set to 1 to enable the machine timer interrupt. Also enable MTIE in
     * the CPU interrupt enable CSR. Zero deasserts this timer interrupt.
     * Reset value 0.
     */
    uint32_t timerint_en : 1;            // [1] R/W
    /**
     * One when the enabled machine timer interrupt is pending. The shared
     * count has exceeded MTIMECMP. Move the compare value forward or
     * disable the interrupt to deassert it. Reset value 0.
     */
    const uint32_t timerint_pending : 1; // [2] RO
    /**
     * Hardware sets this machine flag when the shared 64-bit timer wraps.
     * Clear it to zero after handling overflow. Reset value 0.
     */
    uint32_t counter_overflow : 1;       // [3] R/W
    /** Reserved timer control bits. No sampling modes are defined. */
    uint32_t sampling_mode : 2;          // [5:4] R/W
    uint32_t : 26;
  } bits;
} HpClintMTimectlReg;

/**
 * UTIMECTL at CPU subsystem offset 0x1C04. User timer control, interrupt
 * ID 4. The counter runs only when enabled in machine mode. User mode can
 * read the counter but cannot write it.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 1;
    /**
     * Set to 1 to enable the user timer interrupt. Also enable UTIE in the
     * CPU interrupt enable CSR. Zero deasserts this timer interrupt. Reset
     * value 0.
     */
    uint32_t timerint_en : 1;            // [1] R/W
    /**
     * One when the enabled user timer interrupt is pending. The shared
     * count has exceeded UTIMECMP. Move the compare value forward or
     * disable the interrupt to deassert it. Reset value 0.
     */
    const uint32_t timerint_pending : 1; // [2] RO
    /**
     * Hardware sets this user flag when the shared 64-bit timer wraps.
     * Clear it to zero after handling overflow. Reset value 0.
     */
    uint32_t counter_overflow : 1;       // [3] R/W
    /** Reserved timer control bits. No sampling modes are defined. */
    uint32_t sampling_mode : 2;          // [5:4] R/W
    uint32_t : 26;
  } bits;
} HpClintUTimectlReg;

/**
 * HP_SYSTEM_EXTERNAL_DEVICE_ENCRYPT_DECRYPT_CONTROL_REG at offset 0x0000.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Set to 1 to allow software-triggered MSPI XTS encryption during SPI
     * boot. Zero disables this path. Reset value 0.
     */
    uint32_t enable_spi_manual_encrypt : 1;      // [0] R/W
    /**
     * Reserved in the download encryption controls. Use the separate
     * manual encryption and automatic decryption fields.
     */
    uint32_t enable_download_db_encrypt : 1;     // [1] R/W
    /**
     * Set to 1 to allow automatic MSPI XTS decryption in download boot
     * mode. Zero disables this path. Reset value 0.
     */
    uint32_t enable_download_g0cb_decrypt : 1;   // [2] R/W
    /**
     * Set to 1 to allow software-triggered MSPI XTS encryption in download
     * boot mode. Zero disables this path. Reset value 0.
     */
    uint32_t enable_download_manual_encrypt : 1; // [3] R/W
    uint32_t : 28;
  } bits;
} HpSystemExternalDeviceEncryptDecryptControlReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * Cache allocation status. No mapping between the bit and a cache
     * configuration is defined.
     */
    const uint32_t cache_usage : 1; // [0] HRO
    uint32_t : 7;
    /** SRAM allocation. No mapping from codes to memory regions is defined. */
    uint32_t sram_usage : 4; // [11:8] R/W
    uint32_t : 4;
    /**
     * MAC capture allocation. No buffer sizes or allocation codes are
     * specified.
     */
    uint32_t mac_dump_alloc : 1; // [16] R/W
    uint32_t : 15;
  } bits;
} HpSystemSramUsageConfReg;

/**
 * HP_SYSTEM_SEC_DPA_CONF_REG at offset 0x0008.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Differential power analysis protection when sec_dpa_cfg_sel is 1.
     * Zero disables protection. Levels 1 through 3 increase protection in
     * that order. Reset value 0x0.
     */
    uint32_t sec_dpa_level : 2;   // [1:0] R/W
    /**
     * Select the protection level from eFuse (0) or the sec_dpa_level
     * field (1). Reset value 0.
     */
    uint32_t sec_dpa_cfg_sel : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpSystemSecDpaConfReg;

/**
 * HP_SYSTEM_CPU_PERI_TIMEOUT_CONF_REG at offset 0x000C.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Access timeout for CPU peripheral registers, measured in cycles of
     * the corresponding bus clock domain. Reset value 0xffff.
     */
    uint32_t cpu_peri_timeout_thres : 16;     // [15:0] R/W
    /**
     * Write 1 to clear the CPU peripheral timeout interrupt. Save the
     * requester information first because acknowledgement clears it. Reset
     * value 0.
     */
    uint32_t cpu_peri_timeout_int_clear : 1;  // [16] WT
    /**
     * Set to 1 to monitor CPU peripheral accesses for timeouts. Zero
     * disables protection. Reset value 1.
     */
    uint32_t cpu_peri_timeout_protect_en : 1; // [17] R/W
    uint32_t : 14;
  } bits;
} HpSystemCpuPeriTimeoutConfReg;

/**
 * HP_SYSTEM_CPU_PERI_TIMEOUT_UID_REG at offset 0x0014.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Requester at the CPU peripheral timeout. Bits 4 through 0 hold the
     * bus master ID and bits 6 and 5 its permissions. Clearing the
     * interrupt clears this record. Reset value 0x0.
     */
    const uint32_t cpu_peri_timeout_uid : 7; // [6:0] RO
    uint32_t : 25;
  } bits;
} HpSystemCpuPeriTimeoutUidReg;

/**
 * HP_SYSTEM_HP_PERI_TIMEOUT_CONF_REG at offset 0x0018.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Access timeout for HP peripheral registers, measured in cycles of
     * the corresponding bus clock domain. Reset value 0xffff.
     */
    uint32_t hp_peri_timeout_thres : 16;     // [15:0] R/W
    /**
     * Write 1 to clear the HP peripheral timeout interrupt. Save the
     * requester information first because acknowledgement clears it. Reset
     * value 0.
     */
    uint32_t hp_peri_timeout_int_clear : 1;  // [16] WT
    /**
     * Set to 1 to monitor HP peripheral accesses for timeouts. Zero
     * disables protection. Reset value 1.
     */
    uint32_t hp_peri_timeout_protect_en : 1; // [17] R/W
    uint32_t : 14;
  } bits;
} HpSystemHpPeriTimeoutConfReg;

/**
 * HP_SYSTEM_HP_PERI_TIMEOUT_UID_REG at offset 0x0020.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Requester at the HP peripheral timeout. Bits 4 through 0 hold the
     * bus master ID and bits 6 and 5 its permissions. Clearing the
     * interrupt clears this record. Reset value 0x0.
     */
    const uint32_t hp_peri_timeout_uid : 7; // [6:0] RO
    uint32_t : 25;
  } bits;
} HpSystemHpPeriTimeoutUidReg;

typedef union {
  uint32_t val;
  struct {
    /** Modem bus timeout threshold and clock units are unspecified. */
    uint32_t modem_peri_timeout_thres : 16;     // [15:0] R/W
    /** Modem bus timeout interrupt acknowledgement behavior is unspecified. */
    uint32_t modem_peri_timeout_int_clear : 1;  // [16] WT
    /** Modem bus timeout protection scope is unspecified. */
    uint32_t modem_peri_timeout_protect_en : 1; // [17] R/W
    uint32_t : 14;
  } bits;
} HpSystemModemPeriTimeoutConfReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * Modem bus timeout requester ID and permission encoding are
     * unspecified.
     */
    const uint32_t modem_peri_timeout_uid : 7; // [6:0] RO
    uint32_t : 25;
  } bits;
} HpSystemModemPeriTimeoutUidReg;

typedef union {
  uint32_t val;
  struct {
    /** SDIO probe control. Probe behavior and polarity are unspecified. */
    uint32_t dis_sdio_prob : 1;      // [0] R/W
    /**
     * SDIO window access control. The affected address range and
     * permissions are unspecified.
     */
    uint32_t sdio_win_access_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpSystemSdioCtrlReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * Retention override. The affected state and power transitions are
     * unspecified.
     */
    uint32_t retention_disable : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpSystemRetentionConfReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * ROM table lock. Neither the protected entries nor the conditions for
     * unlocking are specified.
     */
    uint32_t rom_table_lock : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpSystemRomTableLockReg;

/**
 * HP_SYSTEM_CORE_DEBUG_RUNSTALL_CONF_REG at offset 0x0040.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Set to 1 to enable debug run-stall coordination between HP and LP.
     * Zero disables this coupling. Reset value 0.
     */
    uint32_t core_debug_runstall_enable : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpSystemCoreDebugRunstallConfReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * HP memory write pulse trim. No timing scale or calibration procedure
     * is specified.
     */
    uint32_t hp_mem_wpulse : 3; // [2:0] R/W
    /**
     * HP memory write adjustment trim. No timing scale or calibration
     * procedure is specified.
     */
    uint32_t hp_mem_wa : 3;     // [5:3] R/W
    /**
     * HP memory read adjustment trim. No timing scale or calibration
     * procedure is specified.
     */
    uint32_t hp_mem_ra : 2;     // [7:6] R/W
    uint32_t : 24;
  } bits;
} HpSystemMemTestConfReg;

/**
 * PCR_UART0_CONF_REG at offset 0x0000.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the UART0 APB clock. 0 gates it off. Reset value 1. */
    uint32_t uart0_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the UART0. 0 releases reset. Reset value 0. */
    uint32_t uart0_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrUart0ConfReg;

/**
 * PCR_UART0_SCLK_CONF_REG at offset 0x0004.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Denominator A of the UART0 clock divisor. The fractional part is
     * B/A. The total divisor ranges from 1 to 256. Reset value 0.
     */
    uint32_t uart0_sclk_div_a : 6;   // [5:0] R/W
    /**
     * Numerator B of the UART0 clock divisor. The fractional part is B/A.
     * The total divisor ranges from 1 to 256. Reset value 0.
     */
    uint32_t uart0_sclk_div_b : 6;   // [11:6] R/W
    /**
     * Integer part of the UART0 clock divisor. The fractional part is B/A.
     * The total divisor ranges from 1 to 256. Reset value 0.
     */
    uint32_t uart0_sclk_div_num : 8; // [19:12] R/W
    /**
     * UART0 clock source. 0 off, 1 PLL 80 MHz, 2 fast RC, 3 crystal. Reset
     * value 3.
     */
    uint32_t uart0_sclk_sel : 2;     // [21:20] R/W
    /** 1 enables the UART0 function clock. 0 gates it off. Reset value 1. */
    uint32_t uart0_sclk_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrUart0SclkConfReg;

/**
 * PCR_UART0_PD_CTRL_REG at offset 0x0008.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 1;
    /**
     * 1 forces UART0 internal memory to power up. 0 removes this override.
     * Reset value 1.
     */
    uint32_t uart0_mem_force_pu : 1; // [1] R/W
    /**
     * 1 forces UART0 internal memory to power down. 0 removes this
     * override. Reset value 0.
     */
    uint32_t uart0_mem_force_pd : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrUart0PdCtrlReg;

/**
 * PCR_UART1_CONF_REG at offset 0x000C.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the UART1 APB clock. 0 gates it off. Reset value 1. */
    uint32_t uart1_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the UART1. 0 releases reset. Reset value 0. */
    uint32_t uart1_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrUart1ConfReg;

/**
 * PCR_UART1_SCLK_CONF_REG at offset 0x0010.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Denominator A of the UART1 clock divisor. The fractional part is
     * B/A. The total divisor ranges from 1 to 256. Reset value 0.
     */
    uint32_t uart1_sclk_div_a : 6;   // [5:0] R/W
    /**
     * Numerator B of the UART1 clock divisor. The fractional part is B/A.
     * The total divisor ranges from 1 to 256. Reset value 0.
     */
    uint32_t uart1_sclk_div_b : 6;   // [11:6] R/W
    /**
     * Integer part of the UART1 clock divisor. The fractional part is B/A.
     * The total divisor ranges from 1 to 256. Reset value 0.
     */
    uint32_t uart1_sclk_div_num : 8; // [19:12] R/W
    /**
     * UART1 clock source. 0 off, 1 PLL 80 MHz, 2 fast RC, 3 crystal. Reset
     * value 3.
     */
    uint32_t uart1_sclk_sel : 2;     // [21:20] R/W
    /** 1 enables the UART1 function clock. 0 gates it off. Reset value 1. */
    uint32_t uart1_sclk_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrUart1SclkConfReg;

/**
 * PCR_UART1_PD_CTRL_REG at offset 0x0014.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 1;
    /**
     * 1 forces UART1 internal memory to power up. 0 removes this override.
     * Reset value 1.
     */
    uint32_t uart1_mem_force_pu : 1; // [1] R/W
    /**
     * 1 forces UART1 internal memory to power down. 0 removes this
     * override. Reset value 0.
     */
    uint32_t uart1_mem_force_pd : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrUart1PdCtrlReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * No public gate polarity or switching sequence is specified for the
     * memory SPI clock.
     */
    uint32_t mspi_clk_en : 1;     // [0] R/W
    /** No public reset sequence is specified for the memory SPI. */
    uint32_t mspi_rst_en : 1;     // [1] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * memory SPI PLL clock.
     */
    uint32_t mspi_pll_clk_en : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrMspiConfReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * Low-speed memory SPI divider. The conversion from code to divisor is
     * unspecified.
     */
    uint32_t mspi_fast_ls_div_num : 8; // [7:0] R/W
    /**
     * High-speed memory SPI divider. The conversion from code to divisor
     * is unspecified.
     */
    uint32_t mspi_fast_hs_div_num : 8; // [15:8] R/W
    uint32_t : 16;
  } bits;
} HpPcrMspiClkConfReg;

/**
 * PCR_I2C_CONF_REG at offset 0x0020.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the I2C APB clock. 0 gates it off. Reset value 1. */
    uint32_t i2c_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the I2C. 0 releases reset. Reset value 0. */
    uint32_t i2c_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrI2cConfReg;

/**
 * PCR_I2C_SCLK_CONF_REG at offset 0x0024.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Denominator A of the I2C clock divisor. The fractional part is B/A.
     * Reset value 0.
     */
    uint32_t i2c_sclk_div_a : 6;   // [5:0] R/W
    /**
     * Numerator B of the I2C clock divisor. The fractional part is B/A.
     * Reset value 0.
     */
    uint32_t i2c_sclk_div_b : 6;   // [11:6] R/W
    /**
     * Integer part of the I2C clock divisor. The fractional part is B/A.
     * Reset value 0.
     */
    uint32_t i2c_sclk_div_num : 8; // [19:12] R/W
    /** I2C clock source. 0 crystal, 1 fast RC. Reset value 0. */
    uint32_t i2c_sclk_sel : 1;     // [20] R/W
    uint32_t : 1;
    /** 1 enables the I2C function clock. 0 gates it off. Reset value 1. */
    uint32_t i2c_sclk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrI2cSclkConfReg;

/**
 * PCR_UHCI_CONF_REG at offset 0x0028.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the UART host controller clock. 0 gates it off. Reset
     * value 1.
     */
    uint32_t uhci_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the UART host controller. 0 releases reset.
     * Reset value 0.
     */
    uint32_t uhci_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrUhciConfReg;

/**
 * PCR_RMT_CONF_REG at offset 0x002C.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the remote control peripheral APB clock. 0 gates it off.
     * Reset value 1.
     */
    uint32_t rmt_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the remote control peripheral. 0 releases reset.
     * Reset value 0.
     */
    uint32_t rmt_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrRmtConfReg;

/**
 * PCR_RMT_SCLK_CONF_REG at offset 0x0030.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Denominator A of the RMT clock divisor. The fractional part is B/A.
     * Reset value 0.
     */
    uint32_t rmt_sclk_div_a : 6;   // [5:0] R/W
    /**
     * Numerator B of the RMT clock divisor. The fractional part is B/A.
     * Reset value 0.
     */
    uint32_t rmt_sclk_div_b : 6;   // [11:6] R/W
    /**
     * Integer part of the RMT clock divisor. The fractional part is B/A.
     * Reset value 1.
     */
    uint32_t rmt_sclk_div_num : 8; // [19:12] R/W
    /**
     * RMT clock source. 0 off, 1 PLL 80 MHz, 2 fast RC, 3 crystal. Reset
     * value 1.
     */
    uint32_t rmt_sclk_sel : 2;     // [21:20] R/W
    /** 1 enables the RMT function clock. 0 gates it off. Reset value 1. */
    uint32_t rmt_sclk_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrRmtSclkConfReg;

/**
 * PCR_LEDC_CONF_REG at offset 0x0034.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the LED PWM controller APB clock. 0 gates it off. Reset
     * value 1.
     */
    uint32_t ledc_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the LED PWM controller. 0 releases reset. Reset
     * value 0.
     */
    uint32_t ledc_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrLedcConfReg;

/**
 * PCR_LEDC_SCLK_CONF_REG at offset 0x0038.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /**
     * LEDC clock source. 0 off, 1 PLL 80 MHz, 2 fast RC, 3 crystal. Reset
     * value 0.
     */
    uint32_t ledc_sclk_sel : 2; // [21:20] R/W
    /** 1 enables the LEDC function clock. 0 gates it off. Reset value 1. */
    uint32_t ledc_sclk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrLedcSclkConfReg;

/**
 * PCR_TIMERGROUP0_CONF_REG at offset 0x003C.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the timer group 0 APB clock. 0 gates it off. Reset value
     * 1.
     */
    uint32_t tg0_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the timer group 0. 0 releases reset. Reset value
     * 0.
     */
    uint32_t tg0_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTimergroup0ConfReg;

/**
 * PCR_TIMERGROUP0_TIMER_CLK_CONF_REG at offset 0x0040.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /**
     * TG0 TIMER clock source. 0 crystal, 1 PLL 80 MHz, 2 fast RC, 3
     * reserved. Reset value 0.
     */
    uint32_t tg0_timer_clk_sel : 2; // [21:20] R/W
    /**
     * 1 enables the TG0 TIMER function clock. 0 gates it off. Reset value
     * 1.
     */
    uint32_t tg0_timer_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTimergroup0TimerClkConfReg;

/**
 * PCR_TIMERGROUP0_WDT_CLK_CONF_REG at offset 0x0044.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /**
     * TG0 watchdog clock source. 0 crystal, 1 PLL 80 MHz, 2 fast RC, 3
     * reserved. Reset value 0.
     */
    uint32_t tg0_wdt_clk_sel : 2; // [21:20] R/W
    /**
     * 1 enables the TG0 watchdog function clock. 0 gates it off. Reset
     * value 1.
     */
    uint32_t tg0_wdt_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTimergroup0WdtClkConfReg;

/**
 * PCR_TIMERGROUP1_CONF_REG at offset 0x0048.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the timer group 1 APB clock. 0 gates it off. Reset value
     * 1.
     */
    uint32_t tg1_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the timer group 1. 0 releases reset. Reset value
     * 0.
     */
    uint32_t tg1_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTimergroup1ConfReg;

/**
 * PCR_TIMERGROUP1_TIMER_CLK_CONF_REG at offset 0x004C.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /**
     * TG1 TIMER clock source. 0 crystal, 1 PLL 80 MHz, 2 fast RC, 3
     * reserved. Reset value 0.
     */
    uint32_t tg1_timer_clk_sel : 2; // [21:20] R/W
    /**
     * 1 enables the TG1 TIMER function clock. 0 gates it off. Reset value
     * 1.
     */
    uint32_t tg1_timer_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTimergroup1TimerClkConfReg;

/**
 * PCR_TIMERGROUP1_WDT_CLK_CONF_REG at offset 0x0050.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /**
     * TG1 watchdog clock source. 0 crystal, 1 PLL 80 MHz, 2 fast RC, 3
     * reserved. Reset value 0.
     */
    uint32_t tg1_wdt_clk_sel : 2; // [21:20] R/W
    /**
     * 1 enables the TG1 watchdog function clock. 0 gates it off. Reset
     * value 1.
     */
    uint32_t tg1_wdt_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTimergroup1WdtClkConfReg;

/**
 * PCR_SYSTIMER_CONF_REG at offset 0x0054.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the system timer APB clock. 0 gates it off. Reset value 1. */
    uint32_t systimer_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the system timer. 0 releases reset. Reset value
     * 0.
     */
    uint32_t systimer_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrSystimerConfReg;

/**
 * PCR_SYSTIMER_FUNC_CLK_CONF_REG at offset 0x0058.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /** SYSTIMER clock source. 0 crystal, 1 fast RC. Reset value 0. */
    uint32_t systimer_func_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    /**
     * 1 enables the SYSTIMER function clock. 0 gates it off. Reset value
     * 1.
     */
    uint32_t systimer_func_clk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrSystimerFuncClkConfReg;

/**
 * PCR_TWAI0_CONF_REG at offset 0x005C.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the TWAI0 APB clock. 0 gates it off. Reset value 1. */
    uint32_t twai0_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the TWAI0. 0 releases reset. Reset value 0. */
    uint32_t twai0_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTwai0ConfReg;

/**
 * PCR_TWAI0_FUNC_CLK_CONF_REG at offset 0x0060.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /** TWAI0 clock source. 0 crystal, 1 fast RC. Reset value 0. */
    uint32_t twai0_func_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    /** 1 enables the TWAI0 function clock. 0 gates it off. Reset value 1. */
    uint32_t twai0_func_clk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTwai0FuncClkConfReg;

/**
 * PCR_TWAI1_CONF_REG at offset 0x0064.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the TWAI1 APB clock. 0 gates it off. Reset value 1. */
    uint32_t twai1_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the TWAI1. 0 releases reset. Reset value 0. */
    uint32_t twai1_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTwai1ConfReg;

/**
 * PCR_TWAI1_FUNC_CLK_CONF_REG at offset 0x0068.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /** TWAI1 clock source. 0 crystal, 1 fast RC. Reset value 0. */
    uint32_t twai1_func_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    /** 1 enables the TWAI1 function clock. 0 gates it off. Reset value 1. */
    uint32_t twai1_func_clk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTwai1FuncClkConfReg;

/**
 * PCR_I2S_CONF_REG at offset 0x006C.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the I2S APB clock. 0 gates it off. Reset value 1. */
    uint32_t i2s_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the I2S. 0 releases reset. Reset value 0. */
    uint32_t i2s_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrI2sConfReg;

/**
 * PCR_I2S_TX_CLKM_CONF_REG at offset 0x0070.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 12;
    /**
     * I2S TX divider. Integer divisor N. Code 0 gives 256, 1 gives 2, and
     * 2 through 255 give their numeric value. Reset value 2.
     */
    uint32_t i2s_tx_clkm_div_num : 8; // [19:12] R/W
    /**
     * I2S TX clock source. 0 crystal, 1 PLL 240 MHz, 2 PLL 160 MHz, 3
     * external MCLK. Reset value 0.
     */
    uint32_t i2s_tx_clkm_sel : 2;     // [21:20] R/W
    /** 1 enables the I2S TX function clock. 0 gates it off. Reset value 1. */
    uint32_t i2s_tx_clkm_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrI2sTxClkmConfReg;

/**
 * PCR_I2S_TX_CLKM_DIV_CONF_REG at offset 0x0074. I2S TX fractional
 * divider. For a nonzero fraction b/a of the divisor N + b/a, a is the
 * denominator and b the numerator. Choose YN1 and Z first, then compute X
 * and Y using Z. For example, 2/5 gives YN1 = 0, Z = 2, X = 1 and Y = 1.
 * For integer division, set X and Z to zero and Y to one. Fractional
 * operation can introduce clock jitter.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * I2S TX divider. For fractional part b/a, use b when yn1 is 0 and a
     * minus b when yn1 is 1. Reset value 0.
     */
    uint32_t i2s_tx_clkm_div_z : 9;   // [8:0] R/W
    /**
     * I2S TX divider. For a nonzero fraction b/a, use the remainder after
     * dividing a by Z. Reset value 1.
     */
    uint32_t i2s_tx_clkm_div_y : 9;   // [17:9] R/W
    /**
     * I2S TX divider. For a nonzero fraction b/a, divide a by Z, discard
     * the remainder and subtract one. Reset value 0.
     */
    uint32_t i2s_tx_clkm_div_x : 9;   // [26:18] R/W
    /**
     * I2S TX divider. For fractional part b/a, use 0 when twice b is at
     * most a and 1 otherwise. Reset value 0.
     */
    uint32_t i2s_tx_clkm_div_yn1 : 1; // [27] R/W
    uint32_t : 4;
  } bits;
} HpPcrI2sTxClkmDivConfReg;

/**
 * PCR_I2S_RX_CLKM_CONF_REG at offset 0x0078.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 12;
    /**
     * I2S RX divider. Integer divisor N. Code 0 gives 256, 1 gives 2, and
     * 2 through 255 give their numeric value. Reset value 2.
     */
    uint32_t i2s_rx_clkm_div_num : 8; // [19:12] R/W
    /**
     * I2S RX clock source. 0 off, 1 PLL 240 MHz, 2 PLL 160 MHz, 3 external
     * MCLK. Reset value 0.
     */
    uint32_t i2s_rx_clkm_sel : 2;     // [21:20] R/W
    /** 1 enables the I2S RX function clock. 0 gates it off. Reset value 1. */
    uint32_t i2s_rx_clkm_en : 1;      // [22] R/W
    /**
     * Select the I2S master clock from the receive path (0) or transmit
     * path (1). Reset value 0.
     */
    uint32_t i2s_mclk_sel : 1;        // [23] R/W
    uint32_t : 8;
  } bits;
} HpPcrI2sRxClkmConfReg;

/**
 * PCR_I2S_RX_CLKM_DIV_CONF_REG at offset 0x007C. I2S RX fractional
 * divider. For a nonzero fraction b/a of the divisor N + b/a, a is the
 * denominator and b the numerator. Choose YN1 and Z first, then compute X
 * and Y using Z. For example, 2/5 gives YN1 = 0, Z = 2, X = 1 and Y = 1.
 * For integer division, set X and Z to zero and Y to one. Fractional
 * operation can introduce clock jitter.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * I2S RX divider. For fractional part b/a, use b when yn1 is 0 and a
     * minus b when yn1 is 1. Reset value 0.
     */
    uint32_t i2s_rx_clkm_div_z : 9;   // [8:0] R/W
    /**
     * I2S RX divider. For a nonzero fraction b/a, use the remainder after
     * dividing a by Z. Reset value 1.
     */
    uint32_t i2s_rx_clkm_div_y : 9;   // [17:9] R/W
    /**
     * I2S RX divider. For a nonzero fraction b/a, divide a by Z, discard
     * the remainder and subtract one. Reset value 0.
     */
    uint32_t i2s_rx_clkm_div_x : 9;   // [26:18] R/W
    /**
     * I2S RX divider. For fractional part b/a, use 0 when twice b is at
     * most a and 1 otherwise. Reset value 0.
     */
    uint32_t i2s_rx_clkm_div_yn1 : 1; // [27] R/W
    uint32_t : 4;
  } bits;
} HpPcrI2sRxClkmDivConfReg;

/**
 * PCR_SARADC_CONF_REG at offset 0x0080.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Reserved bit. Use saradc_reg_clk_en for register access and
     * saradc_clkm_en for the conversion clock.
     */
    uint32_t saradc_clk_en : 1;     // [0] R/W
    /**
     * 1 asserts reset for the SAR ADC function registers. 0 releases
     * reset. Reset value 0.
     */
    uint32_t saradc_rst_en : 1;     // [1] R/W
    /**
     * 1 enables the SAR ADC APB registers clock. 0 gates it off. Reset
     * value 1.
     */
    uint32_t saradc_reg_clk_en : 1; // [2] R/W
    /**
     * 1 asserts reset for the SAR ADC APB registers. 0 releases reset.
     * Reset value 0.
     */
    uint32_t saradc_reg_rst_en : 1; // [3] R/W
    uint32_t : 28;
  } bits;
} HpPcrSaradcConfReg;

/**
 * PCR_SARADC_CLKM_CONF_REG at offset 0x0084.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Denominator A of the SAR ADC clock divisor. The fractional part is
     * B/A. Reset value 0.
     */
    uint32_t saradc_clkm_div_a : 6;   // [5:0] R/W
    /**
     * Numerator B of the SAR ADC clock divisor. The fractional part is
     * B/A. Reset value 0.
     */
    uint32_t saradc_clkm_div_b : 6;   // [11:6] R/W
    /**
     * Integer part of the SAR ADC clock divisor. The fractional part is
     * B/A. Reset value 4.
     */
    uint32_t saradc_clkm_div_num : 8; // [19:12] R/W
    /**
     * SAR ADC clock source. 0 crystal, 1 PLL 80 MHz, 2 fast RC, 3
     * reserved. Reset value 0.
     */
    uint32_t saradc_clkm_sel : 2;     // [21:20] R/W
    /** 1 enables the SAR ADC function clock. 0 gates it off. Reset value 1. */
    uint32_t saradc_clkm_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrSaradcClkmConfReg;

/**
 * PCR_TSENS_CLK_CONF_REG at offset 0x0088.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /**
     * Temperature sensor clock source. 0 fast RC, 1 crystal. Reset value
     * 0.
     */
    uint32_t tsens_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    /**
     * 1 enables the Temperature sensor function clock. 0 gates it off.
     * Reset value 1.
     */
    uint32_t tsens_clk_en : 1; // [22] R/W
    /**
     * 1 asserts reset for the temperature sensor. 0 releases reset. Reset
     * value 0.
     */
    uint32_t tsens_rst_en : 1; // [23] R/W
    uint32_t : 8;
  } bits;
} HpPcrTsensClkConfReg;

/**
 * PCR_USB_SERIAL_JTAG_CONF_REG at offset 0x008C.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the USB Serial/JTAG controller clock. 0 gates it off.
     * Reset value 1.
     */
    uint32_t usb_device_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the USB Serial/JTAG controller. 0 releases
     * reset. Reset value 0.
     */
    uint32_t usb_device_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrUsbDeviceConfReg;

/**
 * PCR_INTMTX_CONF_REG at offset 0x0090.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the interrupt matrix clock. 0 gates it off. Reset value 1. */
    uint32_t intmtx_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the interrupt matrix. 0 releases reset. Reset
     * value 0.
     */
    uint32_t intmtx_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrIntmtxConfReg;

/**
 * PCR_PCNT_CONF_REG at offset 0x0094.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the pulse counter clock. 0 gates it off. Reset value 1. */
    uint32_t pcnt_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the pulse counter. 0 releases reset. Reset value
     * 0.
     */
    uint32_t pcnt_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrPcntConfReg;

/**
 * PCR_ETM_CONF_REG at offset 0x0098.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the event task matrix clock. 0 gates it off. Reset value
     * 1.
     */
    uint32_t etm_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the event task matrix. 0 releases reset. Reset
     * value 0.
     */
    uint32_t etm_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrEtmConfReg;

/**
 * PCR_PWM_CONF_REG at offset 0x009C.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the motor control PWM clock. 0 gates it off. Reset value
     * 1.
     */
    uint32_t pwm_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the motor control PWM. 0 releases reset. Reset
     * value 0.
     */
    uint32_t pwm_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrPwmConfReg;

/**
 * PCR_PWM_CLK_CONF_REG at offset 0x00A0.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 12;
    /**
     * Integer part of the divider applied to the selected PWM clock. Reset
     * value 4.
     */
    uint32_t pwm_div_num : 8;  // [19:12] R/W
    /**
     * PWM clock source. 0 off, 1 PLL 160 MHz, 2 crystal, 3 fast RC. Reset
     * value 0.
     */
    uint32_t pwm_clkm_sel : 2; // [21:20] R/W
    /** 1 enables the PWM function clock. 0 gates it off. Reset value 1. */
    uint32_t pwm_clkm_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrPwmClkConfReg;

/**
 * PCR_PARL_IO_CONF_REG at offset 0x00A4.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the parallel IO APB clock. 0 gates it off. Reset value 1. */
    uint32_t parl_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the parallel IO APB registers. 0 releases reset.
     * Reset value 0.
     */
    uint32_t parl_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrParlIoConfReg;

/**
 * PCR_PARL_CLK_RX_CONF_REG at offset 0x00A8.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Division factor for the selected PARALLEL IO RX clock, up to 65535.
     * Reset value 0.
     */
    uint32_t parl_clk_rx_div_num : 16; // [15:0] R/W
    /**
     * PARALLEL IO RX clock source. 0 crystal, 1 PLL 240 MHz, 2 fast RC, 3
     * external pin. Reset value 0.
     */
    uint32_t parl_clk_rx_sel : 2;      // [17:16] R/W
    /**
     * 1 enables the PARALLEL IO RX function clock. 0 gates it off. Reset
     * value 1.
     */
    uint32_t parl_clk_rx_en : 1;       // [18] R/W
    /**
     * 1 asserts reset for the parallel IO receiver. 0 releases reset.
     * Reset value 0.
     */
    uint32_t parl_rx_rst_en : 1;       // [19] R/W
    uint32_t : 12;
  } bits;
} HpPcrParlClkRxConfReg;

/**
 * PCR_PARL_CLK_TX_CONF_REG at offset 0x00AC.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Division factor for the selected PARALLEL IO TX clock, up to 65535.
     * Reset value 0.
     */
    uint32_t parl_clk_tx_div_num : 16; // [15:0] R/W
    /**
     * PARALLEL IO TX clock source. 0 crystal, 1 PLL 240 MHz, 2 fast RC, 3
     * external pin. Reset value 0.
     */
    uint32_t parl_clk_tx_sel : 2;      // [17:16] R/W
    /**
     * 1 enables the PARALLEL IO TX function clock. 0 gates it off. Reset
     * value 1.
     */
    uint32_t parl_clk_tx_en : 1;       // [18] R/W
    /**
     * 1 asserts reset for the parallel IO transmitter. 0 releases reset.
     * Reset value 0.
     */
    uint32_t parl_tx_rst_en : 1;       // [19] R/W
    uint32_t : 12;
  } bits;
} HpPcrParlClkTxConfReg;

/**
 * PCR_SDIO_SLAVE_CONF_REG at offset 0x00B0.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the SDIO slave clock. 0 gates it off. Reset value 1. */
    uint32_t sdio_slave_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the SDIO slave. 0 releases reset. Reset value 0. */
    uint32_t sdio_slave_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrSdioSlaveConfReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * No public gate polarity or switching sequence is specified for the
     * PVT monitor clock.
     */
    uint32_t pvt_monitor_clk_en : 1;       // [0] R/W
    /** No public reset sequence is specified for the PVT monitor. */
    uint32_t pvt_monitor_rst_en : 1;       // [1] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * PVT monitor site 1 clock.
     */
    uint32_t pvt_monitor_site1_clk_en : 1; // [2] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * PVT monitor site 2 clock.
     */
    uint32_t pvt_monitor_site2_clk_en : 1; // [3] R/W
    /**
     * No public gate polarity or switching sequence is specified for the
     * PVT monitor site 3 clock.
     */
    uint32_t pvt_monitor_site3_clk_en : 1; // [4] R/W
    uint32_t : 27;
  } bits;
} HpPcrPvtMonitorConfReg;

typedef union {
  uint32_t val;
  struct {
    /** Monitor clock divider. The code-to-divisor mapping is unspecified. */
    uint32_t pvt_monitor_func_clk_div_num : 4; // [3:0] R/W
    uint32_t : 16;
    /**
     * Monitor clock source. No source is assigned to either code in the
     * public interface.
     */
    uint32_t pvt_monitor_func_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    /**
     * No public gate polarity or switching sequence is specified for the
     * PVT monitor function clock.
     */
    uint32_t pvt_monitor_func_clk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrPvtMonitorFuncClkConfReg;

/**
 * PCR_GDMA_CONF_REG at offset 0x00BC.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the general DMA controller clock. 0 gates it off. Reset
     * value 1.
     */
    uint32_t gdma_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the general DMA controller. 0 releases reset.
     * Reset value 0.
     */
    uint32_t gdma_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrGdmaConfReg;

/**
 * PCR_SPI2_CONF_REG at offset 0x00C0.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the SPI2 APB clock. 0 gates it off. Reset value 1. */
    uint32_t spi2_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the SPI2. 0 releases reset. Reset value 0. */
    uint32_t spi2_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrSpi2ConfReg;

/**
 * PCR_SPI2_CLKM_CONF_REG at offset 0x00C4.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /**
     * SPI2 clock source. 0 crystal, 1 PLL 80 MHz, 2 fast RC, 3 reserved.
     * Reset value 0.
     */
    uint32_t spi2_clkm_sel : 2; // [21:20] R/W
    /** 1 enables the SPI2 function clock. 0 gates it off. Reset value 1. */
    uint32_t spi2_clkm_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrSpi2ClkmConfReg;

/**
 * PCR_AES_CONF_REG at offset 0x00C8.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the AES accelerator clock. 0 gates it off. Reset value 1. */
    uint32_t aes_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the AES accelerator. 0 releases reset. Reset
     * value 0.
     */
    uint32_t aes_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrAesConfReg;

/**
 * PCR_SHA_CONF_REG at offset 0x00CC.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the SHA accelerator clock. 0 gates it off. Reset value 1. */
    uint32_t sha_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the SHA accelerator. 0 releases reset. Reset
     * value 0.
     */
    uint32_t sha_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrShaConfReg;

/**
 * PCR_RSA_CONF_REG at offset 0x00D0.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the RSA accelerator clock. 0 gates it off. Reset value 1. */
    uint32_t rsa_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the RSA accelerator. 0 releases reset. Reset
     * value 0.
     */
    uint32_t rsa_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrRsaConfReg;

/**
 * PCR_RSA_PD_CTRL_REG at offset 0x00D4.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 powers down RSA internal memory. 0 disables this power-down
     * request. Reset value 0.
     */
    uint32_t rsa_mem_pd : 1;       // [0] R/W
    /**
     * 1 forces RSA internal memory to power up. 0 removes this override.
     * Reset value 1.
     */
    uint32_t rsa_mem_force_pu : 1; // [1] R/W
    /**
     * 1 forces RSA internal memory to power down. 0 removes this override.
     * Reset value 0.
     */
    uint32_t rsa_mem_force_pd : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrRsaPdCtrlReg;

/**
 * PCR_ECC_CONF_REG at offset 0x00D8.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the ECC accelerator clock. 0 gates it off. Reset value 1. */
    uint32_t ecc_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the ECC accelerator. 0 releases reset. Reset
     * value 0.
     */
    uint32_t ecc_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrEccConfReg;

/**
 * PCR_ECC_PD_CTRL_REG at offset 0x00DC.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 powers down ECC internal memory. 0 disables this power-down
     * request. Reset value 0.
     */
    uint32_t ecc_mem_pd : 1;       // [0] R/W
    /**
     * 1 forces ECC internal memory to power up. 0 removes this override.
     * Reset value 1.
     */
    uint32_t ecc_mem_force_pu : 1; // [1] R/W
    /**
     * 1 forces ECC internal memory to power down. 0 removes this override.
     * Reset value 0.
     */
    uint32_t ecc_mem_force_pd : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrEccPdCtrlReg;

/**
 * PCR_DS_CONF_REG at offset 0x00E0.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the RSA digital signature peripheral clock. 0 gates it
     * off. Reset value 1.
     */
    uint32_t ds_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the RSA digital signature peripheral. 0 releases
     * reset. Reset value 0.
     */
    uint32_t ds_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrDsConfReg;

/**
 * PCR_HMAC_CONF_REG at offset 0x00E4.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the HMAC accelerator clock. 0 gates it off. Reset value 1. */
    uint32_t hmac_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the HMAC accelerator. 0 releases reset. Reset
     * value 0.
     */
    uint32_t hmac_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrHmacConfReg;

/**
 * PCR_IOMUX_CONF_REG at offset 0x00E8.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the IO multiplexer APB clock. 0 gates it off. Reset value
     * 1.
     */
    uint32_t iomux_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the IO multiplexer. 0 releases reset. Reset
     * value 0.
     */
    uint32_t iomux_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrIomuxConfReg;

/**
 * PCR_IOMUX_CLK_CONF_REG at offset 0x00EC.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    /**
     * IOMUX clock source. 0 off, 1 PLL 80 MHz, 2 fast RC, 3 crystal. Reset
     * value 3.
     */
    uint32_t iomux_func_clk_sel : 2; // [21:20] R/W
    /** 1 enables the IOMUX function clock. 0 gates it off. Reset value 1. */
    uint32_t iomux_func_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrIomuxClkConfReg;

/**
 * PCR_MEM_MONITOR_CONF_REG at offset 0x00F0.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the memory monitor clock. 0 gates it off. Reset value 1. */
    uint32_t mem_monitor_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the memory monitor. 0 releases reset. Reset
     * value 0.
     */
    uint32_t mem_monitor_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrMemMonitorConfReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * No public gate polarity or switching sequence is specified for the
     * register DMA clock.
     */
    uint32_t regdma_clk_en : 1; // [0] R/W
    /** No public reset sequence is specified for the register DMA. */
    uint32_t regdma_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrRegdmaConfReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * No public gate polarity or switching sequence is specified for the
     * retention logic clock.
     */
    uint32_t retention_clk_en : 1; // [0] R/W
    /** No public reset sequence is specified for the retention logic. */
    uint32_t retention_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrRetentionConfReg;

/**
 * PCR_TRACE_CONF_REG at offset 0x00FC.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the trace module clock. 0 gates it off. Reset value 1. */
    uint32_t trace_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the trace module. 0 releases reset. Reset value
     * 0.
     */
    uint32_t trace_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTraceConfReg;

/**
 * PCR_ASSIST_CONF_REG at offset 0x0100.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the debug assistant clock. 0 gates it off. Reset value 1. */
    uint32_t assist_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the debug assistant. 0 releases reset. Reset
     * value 0.
     */
    uint32_t assist_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrAssistConfReg;

/**
 * PCR_CACHE_CONF_REG at offset 0x0104.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the cache clock. 0 gates it off. Reset value 1. */
    uint32_t cache_clk_en : 1; // [0] R/W
    /** 1 asserts reset for the cache. 0 releases reset. Reset value 0. */
    uint32_t cache_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrCacheConfReg;

/**
 * PCR_MODEM_APB_CONF_REG at offset 0x0108.
 */
typedef union {
  uint32_t val;
  struct {
    /** 1 enables the modem APB clock. 0 gates it off. Reset value 1. */
    uint32_t modem_apb_clk_en : 1; // [0] R/W
    /**
     * 1 asserts reset for the modem subsystem. 0 releases reset. Reset
     * value 0.
     */
    uint32_t modem_rst_en : 1;     // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrModemApbConfReg;

/**
 * PCR_TIMEOUT_CONF_REG at offset 0x010C.
 */
typedef union {
  uint32_t val;
  struct {
    uint32_t : 1;
    /**
     * 1 asserts reset for the CPU peripheral timeout monitor. 0 releases
     * reset. Reset value 0.
     */
    uint32_t cpu_timeout_rst_en : 1; // [1] R/W
    /**
     * 1 asserts reset for the HP peripheral and modem timeout monitors. 0
     * releases reset. Reset value 0.
     */
    uint32_t hp_timeout_rst_en : 1;  // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrTimeoutConfReg;

/**
 * PCR_SYSCLK_CONF_REG at offset 0x0110.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Fixed low-speed root divider. The crystal or fast RC source passes
     * through at its original frequency. Reset value 0.
     */
    const uint32_t ls_div_num : 8; // [7:0] HRO
    /**
     * Fixed high-speed root divider. The 480 MHz system PLL supplies a 160
     * MHz root after division by three. Reset value 2.
     */
    const uint32_t hs_div_num : 8; // [15:8] HRO
    /**
     * HP root source. 0 selects the crystal, 1 the system PLL, 2 the fast
     * RC oscillator. 3 is reserved. Reset value 0.
     */
    uint32_t soc_clk_sel : 2;      // [17:16] R/W
    uint32_t : 6;
    /**
     * Crystal frequency in MHz. This reports the source frequency before
     * clock division. Reset value 40.
     */
    const uint32_t clk_xtal_freq : 7; // [30:24] RO
    uint32_t : 1;
  } bits;
} HpPcrSysclkConfReg;

/**
 * PCR_CPU_WAITI_CONF_REG at offset 0x0114.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Reserved. Use cpu_ls_div_num or cpu_hs_div_num to determine the CPU
     * divider.
     */
    const uint32_t cpuperiod_sel : 2;    // [1:0] HRO
    /** Reserved. Read pll_freq for the system PLL frequency. */
    const uint32_t pll_freq_sel : 1;     // [2] HRO
    /**
     * Set to 1 to force the CPU wait-mode clock on. Zero releases the
     * override. Reset value 1.
     */
    uint32_t cpu_wait_mode_force_on : 1; // [3] R/W
    /**
     * Delay in clock cycles when the CPU enters wait-for-interrupt mode.
     * Reset value 0.
     */
    uint32_t cpu_waiti_delay_num : 4;    // [7:4] R/W
    uint32_t : 24;
  } bits;
} HpPcrCpuWaitiConfReg;

/**
 * PCR_CPU_FREQ_CONF_REG at offset 0x0118.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * CPU divider with the crystal or fast RC source. Divide HP_ROOT_CLK
     * by the code plus one. Valid codes are 0, 1, 3, 7, 15, 31. Keep AHB
     * at or below 40 MHz and CPU at an integer multiple of AHB. Reset
     * value 0.
     */
    uint32_t cpu_ls_div_num : 8;    // [7:0] R/W
    /**
     * CPU divider with the system PLL source. Divide HP_ROOT_CLK by the
     * code plus one. Valid codes are 0, 1, 3. Keep AHB at or below 40 MHz
     * and CPU at an integer multiple of AHB. Reset value 0.
     */
    uint32_t cpu_hs_div_num : 8;    // [15:8] R/W
    /**
     * With the system PLL selected and cpu_hs_div_num equal to zero, 1
     * forces 120 MHz and 0 uses the ordinary divider. Other configurations
     * do not support this override. Reset value 0.
     */
    uint32_t cpu_hs_120m_force : 1; // [16] R/W
    uint32_t : 15;
  } bits;
} HpPcrCpuFreqConfReg;

/**
 * PCR_AHB_FREQ_CONF_REG at offset 0x011C.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * AHB divider with the crystal or fast RC source. Divide HP_ROOT_CLK
     * by the code plus one. Valid codes are 0, 1, 3, 7, 15, 31. Keep AHB
     * at or below 40 MHz and CPU at an integer multiple of AHB. Reset
     * value 0.
     */
    uint32_t ahb_ls_div_num : 8; // [7:0] R/W
    /**
     * AHB divider with the system PLL source. Divide HP_ROOT_CLK by the
     * code plus one. Valid codes are 3, 7, 15. Keep AHB at or below 40 MHz
     * and CPU at an integer multiple of AHB. Reset value 3.
     */
    uint32_t ahb_hs_div_num : 8; // [15:8] R/W
    uint32_t : 16;
  } bits;
} HpPcrAhbFreqConfReg;

/**
 * PCR_APB_FREQ_CONF_REG at offset 0x0120.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Extra APB division while no host requests register access. 0 keeps
     * the normal rate. 1 halves it until the next request, which restores
     * the normal rate. Reset value 0.
     */
    uint32_t apb_decrease_div_num : 8; // [7:0] R/W
    /**
     * Divide AHB by this value plus one to obtain the active APB clock.
     * Codes 0, 1 and 3 select divisors 1, 2 and 4. Reset value 0.
     */
    uint32_t apb_div_num : 8;          // [15:8] R/W
    uint32_t : 16;
  } bits;
} HpPcrApbFreqConfReg;

/**
 * PCR_SYSCLK_FREQ_QUERY_0_REG at offset 0x0124.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Fast RC oscillator frequency in MHz before downstream division.
     * Reset value 20.
     */
    const uint32_t fosc_freq : 8; // [7:0] HRO
    /**
     * System PLL frequency in MHz before downstream division. Reset value
     * 480.
     */
    const uint32_t pll_freq : 10; // [17:8] HRO
    uint32_t : 14;
  } bits;
} HpPcrSysclkFreqQuery0Reg;

/**
 * PCR_PLL_DIV_CLK_EN_REG at offset 0x0128.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables the 240 MHz output of the system PLL (480 MHz divided by
     * 2). 0 gates off this branch. Reset value 1.
     */
    uint32_t pll_240m_clk_en : 1; // [0] R/W
    /**
     * 1 enables the 160 MHz output of the system PLL (480 MHz divided by
     * 3). 0 gates off this branch. Reset value 1.
     */
    uint32_t pll_160m_clk_en : 1; // [1] R/W
    /**
     * 1 enables the 120 MHz output of the system PLL (480 MHz divided by
     * 4). 0 gates off this branch. Reset value 1.
     */
    uint32_t pll_120m_clk_en : 1; // [2] R/W
    /**
     * 1 enables the 80 MHz output of the system PLL (480 MHz divided by
     * 6). 0 gates off this branch. Reset value 1.
     */
    uint32_t pll_80m_clk_en : 1;  // [3] R/W
    /**
     * 1 enables the 48 MHz output of the system PLL (480 MHz divided by
     * 10). 0 gates off this branch. Reset value 1.
     */
    uint32_t pll_48m_clk_en : 1;  // [4] R/W
    /**
     * 1 enables the 40 MHz output of the system PLL (480 MHz divided by
     * 12). 0 gates off this branch. Reset value 1.
     */
    uint32_t pll_40m_clk_en : 1;  // [5] R/W
    /**
     * 1 enables the 20 MHz output of the system PLL (480 MHz divided by
     * 24). 0 gates off this branch. Reset value 1.
     */
    uint32_t pll_20m_clk_en : 1;  // [6] R/W
    uint32_t : 25;
  } bits;
} HpPcrPllDivClkEnReg;

typedef union {
  uint32_t val;
  struct {
    /**
     * No output route or enable polarity is specified for the CLK20 clock
     * output.
     */
    uint32_t clk20_oen : 1;       // [0] R/W
    /**
     * No output route or enable polarity is specified for the CLK22 clock
     * output.
     */
    uint32_t clk22_oen : 1;       // [1] R/W
    /**
     * No output route or enable polarity is specified for the CLK44 clock
     * output.
     */
    uint32_t clk44_oen : 1;       // [2] R/W
    /**
     * No output route or enable polarity is specified for the baseband
     * clock output.
     */
    uint32_t clk_bb_oen : 1;      // [3] R/W
    /**
     * No output route or enable polarity is specified for the CLK80 clock
     * output.
     */
    uint32_t clk80_oen : 1;       // [4] R/W
    /**
     * No output route or enable polarity is specified for the CLK160 clock
     * output.
     */
    uint32_t clk160_oen : 1;      // [5] R/W
    /**
     * No output route or enable polarity is specified for the CLK_320M
     * clock output.
     */
    uint32_t clk_320m_oen : 1;    // [6] R/W
    /**
     * No output route or enable polarity is specified for the ADC
     * interface clock output.
     */
    uint32_t clk_adc_inf_oen : 1; // [7] R/W
    /**
     * No output route or enable polarity is specified for the DAC CPU
     * clock output.
     */
    uint32_t clk_dac_cpu_oen : 1; // [8] R/W
    /**
     * No output route or enable polarity is specified for the CLK40X
     * baseband clock output.
     */
    uint32_t clk40x_bb_oen : 1;   // [9] R/W
    /**
     * No output route or enable polarity is specified for the crystal
     * clock output.
     */
    uint32_t clk_xtal_oen : 1;    // [10] R/W
    uint32_t : 21;
  } bits;
} HpPcrCtrlClkOutEnReg;

/**
 * PCR_CTRL_TICK_CONF_REG at offset 0x0130.
 */
typedef union {
  uint32_t val;
  struct {
    /** Reserved. No crystal calibration divisor is defined here. */
    uint32_t xtal_tick_num : 8; // [7:0] R/W
    /**
     * Divisor applied to the fast RC clock before it reaches the
     * calibration unit. Reset value 7.
     */
    uint32_t fosc_tick_num : 8; // [15:8] R/W
    /** Reserved. No software calibration enable is defined here. */
    uint32_t tick_enable : 1;   // [16] R/W
    /** Reserved. No counter reset sequence is defined here. */
    uint32_t rst_tick_cnt : 1;  // [17] R/W
    uint32_t : 14;
  } bits;
} HpPcrCtrlTickConfReg;

/**
 * PCR_CTRL_32K_CONF_REG at offset 0x0134.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Shared 32 kHz source for the modem and timer groups. 1 selects the
     * 32 kHz crystal. 2 and 3 select the external slow clock on GPIO0. 0
     * is invalid. Reset value 0.
     */
    uint32_t clk_32k_sel : 2; // [1:0] R/W
    uint32_t : 30;
  } bits;
} HpPcrCtrl32kConfReg;

/**
 * PCR_SRAM_POWER_CONF_REG at offset 0x0138.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * SRAM control mask. Set a bit to force power on for the corresponding
     * memory. Clear it to release the override. Reset value 0xf.
     */
    uint32_t sram_force_pu : 4;         // [3:0] R/W
    /**
     * SRAM control mask. Set a bit to force power off for the
     * corresponding memory. Clear it to release the override. Reset value
     * 0x0.
     */
    uint32_t sram_force_pd : 4;         // [7:4] R/W
    /**
     * SRAM control mask. Set a bit to keep the clock on and bypass
     * automatic gating for the corresponding memory. Clear it to release
     * the override. Reset value 0x0.
     */
    uint32_t sram_clkgate_force_on : 4; // [11:8] R/W
    /**
     * ROM control mask. Set a bit to force power on for the corresponding
     * memory. Clear it to release the override. Reset value 0x7.
     */
    uint32_t rom_force_pu : 3;          // [14:12] R/W
    /**
     * ROM control mask. Set a bit to force power off for the corresponding
     * memory. Clear it to release the override. Reset value 0x0.
     */
    uint32_t rom_force_pd : 3;          // [17:15] R/W
    /**
     * ROM control mask. Set a bit to keep the clock on and bypass
     * automatic gating for the corresponding memory. Clear it to release
     * the override. Reset value 0x0.
     */
    uint32_t rom_clkgate_force_on : 3;  // [20:18] R/W
    uint32_t : 11;
  } bits;
} HpPcrSramPowerConfReg;

/**
 * PCR_RESET_EVENT_BYPASS_REG at offset 0x0FF0.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Select reset coverage for TEE, access permission management and HP
     * system registers. 1 restricts reset to power reset. 0 allows other
     * system reset events too. Reset value 0.
     */
    uint32_t reset_event_bypass_apm : 1; // [0] R/W
    /**
     * Select reset coverage for the system bus arbiters and routers. 1
     * restricts reset to power reset. 0 allows additional reset events.
     * Reset value 1.
     */
    uint32_t reset_event_bypass : 1;     // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrResetEventBypassReg;

/**
 * ASSIST_DEBUG_CORE_0_MONTR_ENA_REG at offset 0x0000. Select which
 * accesses and stack violations to detect. Program the region or stack
 * bounds first. Use the separate delivery mask to request a CPU interrupt.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables monitoring for an HP CPU read from data bus region 0. 0
     * disables detection. Reset value 0.
     */
    uint32_t area_dram0_0_rd_ena : 1;         // [0] R/W
    /**
     * 1 enables monitoring for an HP CPU write to data bus region 0. 0
     * disables detection. Reset value 0.
     */
    uint32_t area_dram0_0_wr_ena : 1;         // [1] R/W
    /**
     * 1 enables monitoring for an HP CPU read from data bus region 1. 0
     * disables detection. Reset value 0.
     */
    uint32_t area_dram0_1_rd_ena : 1;         // [2] R/W
    /**
     * 1 enables monitoring for an HP CPU write to data bus region 1. 0
     * disables detection. Reset value 0.
     */
    uint32_t area_dram0_1_wr_ena : 1;         // [3] R/W
    /**
     * 1 enables monitoring for an HP CPU read from peripheral bus region
     * 0. 0 disables detection. Reset value 0.
     */
    uint32_t area_pif_0_rd_ena : 1;           // [4] R/W
    /**
     * 1 enables monitoring for an HP CPU write to peripheral bus region 0.
     * 0 disables detection. Reset value 0.
     */
    uint32_t area_pif_0_wr_ena : 1;           // [5] R/W
    /**
     * 1 enables monitoring for an HP CPU read from peripheral bus region
     * 1. 0 disables detection. Reset value 0.
     */
    uint32_t area_pif_1_rd_ena : 1;           // [6] R/W
    /**
     * 1 enables monitoring for an HP CPU write to peripheral bus region 1.
     * 0 disables detection. Reset value 0.
     */
    uint32_t area_pif_1_wr_ena : 1;           // [7] R/W
    /**
     * 1 enables monitoring for the stack pointer falling below the lower
     * bound. 0 disables detection. Reset value 0.
     */
    uint32_t sp_spill_min_ena : 1;            // [8] R/W
    /**
     * 1 enables monitoring for the stack pointer rising above the upper
     * bound. 0 disables detection. Reset value 0.
     */
    uint32_t sp_spill_max_ena : 1;            // [9] R/W
    /**
     * Reserved. No IRAM0 exception detection behavior is specified at this
     * bit.
     */
    uint32_t iram0_exception_monitor_ena : 1; // [10] R/W
    /**
     * Reserved. No DRAM0 exception detection behavior is specified at this
     * bit.
     */
    uint32_t dram0_exception_monitor_ena : 1; // [11] R/W
    uint32_t : 20;
  } bits;
} HpAssistDebugIntrEnaReg;

/**
 * ASSIST_DEBUG_CORE_0_INTR_RAW_REG at offset 0x0004. Pending debug events
 * before interrupt masking. Read captured program and stack pointers
 * before clearing events.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 records an HP CPU read from data bus region 0, regardless of the
     * delivery mask. Zero indicates no pending event. Reset value 0.
     */
    const uint32_t area_dram0_0_rd_raw : 1;         // [0] RO
    /**
     * 1 records an HP CPU write to data bus region 0, regardless of the
     * delivery mask. Zero indicates no pending event. Reset value 0.
     */
    const uint32_t area_dram0_0_wr_raw : 1;         // [1] RO
    /**
     * 1 records an HP CPU read from data bus region 1, regardless of the
     * delivery mask. Zero indicates no pending event. Reset value 0.
     */
    const uint32_t area_dram0_1_rd_raw : 1;         // [2] RO
    /**
     * 1 records an HP CPU write to data bus region 1, regardless of the
     * delivery mask. Zero indicates no pending event. Reset value 0.
     */
    const uint32_t area_dram0_1_wr_raw : 1;         // [3] RO
    /**
     * 1 records an HP CPU read from peripheral bus region 0, regardless of
     * the delivery mask. Zero indicates no pending event. Reset value 0.
     */
    const uint32_t area_pif_0_rd_raw : 1;           // [4] RO
    /**
     * 1 records an HP CPU write to peripheral bus region 0, regardless of
     * the delivery mask. Zero indicates no pending event. Reset value 0.
     */
    const uint32_t area_pif_0_wr_raw : 1;           // [5] RO
    /**
     * 1 records an HP CPU read from peripheral bus region 1, regardless of
     * the delivery mask. Zero indicates no pending event. Reset value 0.
     */
    const uint32_t area_pif_1_rd_raw : 1;           // [6] RO
    /**
     * 1 records an HP CPU write to peripheral bus region 1, regardless of
     * the delivery mask. Zero indicates no pending event. Reset value 0.
     */
    const uint32_t area_pif_1_wr_raw : 1;           // [7] RO
    /**
     * 1 records the stack pointer falling below the lower bound,
     * regardless of the delivery mask. Zero indicates no pending event.
     * Reset value 0.
     */
    const uint32_t sp_spill_min_raw : 1;            // [8] RO
    /**
     * 1 records the stack pointer rising above the upper bound, regardless
     * of the delivery mask. Zero indicates no pending event. Reset value
     * 0.
     */
    const uint32_t sp_spill_max_raw : 1;            // [9] RO
    /**
     * Reserved. No IRAM0 exception status behavior is specified at this
     * bit.
     */
    const uint32_t iram0_exception_monitor_raw : 1; // [10] RO
    /**
     * Reserved. No DRAM0 exception status behavior is specified at this
     * bit.
     */
    const uint32_t dram0_exception_monitor_raw : 1; // [11] RO
    uint32_t : 20;
  } bits;
} HpAssistDebugIntrRawReg;

/**
 * ASSIST_DEBUG_CORE_0_INTR_ENA_REG at offset 0x0008. Interrupt delivery
 * mask. Each bit corresponds to the same event in the monitor enable, raw
 * status and clear registers.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * 1 enables interrupt delivery for an HP CPU read from data bus region
     * 0. 0 masks delivery. Enable detection separately. Reset value 0.
     */
    uint32_t area_dram0_0_rd_rls : 1;         // [0] R/W
    /**
     * 1 enables interrupt delivery for an HP CPU write to data bus region
     * 0. 0 masks delivery. Enable detection separately. Reset value 0.
     */
    uint32_t area_dram0_0_wr_rls : 1;         // [1] R/W
    /**
     * 1 enables interrupt delivery for an HP CPU read from data bus region
     * 1. 0 masks delivery. Enable detection separately. Reset value 0.
     */
    uint32_t area_dram0_1_rd_rls : 1;         // [2] R/W
    /**
     * 1 enables interrupt delivery for an HP CPU write to data bus region
     * 1. 0 masks delivery. Enable detection separately. Reset value 0.
     */
    uint32_t area_dram0_1_wr_rls : 1;         // [3] R/W
    /**
     * 1 enables interrupt delivery for an HP CPU read from peripheral bus
     * region 0. 0 masks delivery. Enable detection separately. Reset value
     * 0.
     */
    uint32_t area_pif_0_rd_rls : 1;           // [4] R/W
    /**
     * 1 enables interrupt delivery for an HP CPU write to peripheral bus
     * region 0. 0 masks delivery. Enable detection separately. Reset value
     * 0.
     */
    uint32_t area_pif_0_wr_rls : 1;           // [5] R/W
    /**
     * 1 enables interrupt delivery for an HP CPU read from peripheral bus
     * region 1. 0 masks delivery. Enable detection separately. Reset value
     * 0.
     */
    uint32_t area_pif_1_rd_rls : 1;           // [6] R/W
    /**
     * 1 enables interrupt delivery for an HP CPU write to peripheral bus
     * region 1. 0 masks delivery. Enable detection separately. Reset value
     * 0.
     */
    uint32_t area_pif_1_wr_rls : 1;           // [7] R/W
    /**
     * 1 enables interrupt delivery for the stack pointer falling below the
     * lower bound. 0 masks delivery. Enable detection separately. Reset
     * value 0.
     */
    uint32_t sp_spill_min_rls : 1;            // [8] R/W
    /**
     * 1 enables interrupt delivery for the stack pointer rising above the
     * upper bound. 0 masks delivery. Enable detection separately. Reset
     * value 0.
     */
    uint32_t sp_spill_max_rls : 1;            // [9] R/W
    /**
     * Reserved. No IRAM0 exception interrupt delivery behavior is
     * specified at this bit.
     */
    uint32_t iram0_exception_monitor_rls : 1; // [10] R/W
    /**
     * Reserved. No DRAM0 exception interrupt delivery behavior is
     * specified at this bit.
     */
    uint32_t dram0_exception_monitor_rls : 1; // [11] R/W
    uint32_t : 20;
  } bits;
} HpAssistDebugIntrRlsReg;

/**
 * ASSIST_DEBUG_CORE_0_INTR_CLR_REG at offset 0x000C.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Write 1 to clear the interrupt for an HP CPU read from data bus
     * region 0. Zero leaves the event pending. Reset value 0.
     */
    uint32_t area_dram0_0_rd_clr : 1;         // [0] WT
    /**
     * Write 1 to clear the interrupt for an HP CPU write to data bus
     * region 0. Zero leaves the event pending. Reset value 0.
     */
    uint32_t area_dram0_0_wr_clr : 1;         // [1] WT
    /**
     * Write 1 to clear the interrupt for an HP CPU read from data bus
     * region 1. Zero leaves the event pending. Reset value 0.
     */
    uint32_t area_dram0_1_rd_clr : 1;         // [2] WT
    /**
     * Write 1 to clear the interrupt for an HP CPU write to data bus
     * region 1. Zero leaves the event pending. Reset value 0.
     */
    uint32_t area_dram0_1_wr_clr : 1;         // [3] WT
    /**
     * Write 1 to clear the interrupt for an HP CPU read from peripheral
     * bus region 0. Zero leaves the event pending. Reset value 0.
     */
    uint32_t area_pif_0_rd_clr : 1;           // [4] WT
    /**
     * Write 1 to clear the interrupt for an HP CPU write to peripheral bus
     * region 0. Zero leaves the event pending. Reset value 0.
     */
    uint32_t area_pif_0_wr_clr : 1;           // [5] WT
    /**
     * Write 1 to clear the interrupt for an HP CPU read from peripheral
     * bus region 1. Zero leaves the event pending. Reset value 0.
     */
    uint32_t area_pif_1_rd_clr : 1;           // [6] WT
    /**
     * Write 1 to clear the interrupt for an HP CPU write to peripheral bus
     * region 1. Zero leaves the event pending. Reset value 0.
     */
    uint32_t area_pif_1_wr_clr : 1;           // [7] WT
    /**
     * Write 1 to clear the interrupt for the stack pointer falling below
     * the lower bound. Zero leaves the event pending. Reset value 0.
     */
    uint32_t sp_spill_min_clr : 1;            // [8] WT
    /**
     * Write 1 to clear the interrupt for the stack pointer rising above
     * the upper bound. Zero leaves the event pending. Reset value 0.
     */
    uint32_t sp_spill_max_clr : 1;            // [9] WT
    /**
     * Reserved. No IRAM0 exception acknowledgement behavior is specified
     * at this bit.
     */
    uint32_t iram0_exception_monitor_clr : 1; // [10] WT
    /**
     * Reserved. No DRAM0 exception acknowledgement behavior is specified
     * at this bit.
     */
    uint32_t dram0_exception_monitor_clr : 1; // [11] WT
    uint32_t : 20;
  } bits;
} HpAssistDebugIntrClrReg;

/**
 * ASSIST_DEBUG_CORE_0_RCD_EN_REG at offset 0x0044.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * Set to 1 to continuously capture the HP program counter for
     * inspection after reset. Zero disables capture. Enable CPU debug
     * output with rcd_pdebugen. Reset value 0.
     */
    uint32_t rcd_recorden : 1; // [0] R/W
    /**
     * Set to 1 to output the HP program counter to the debug assistant.
     * Zero disables output. Reset value 0.
     */
    uint32_t rcd_pdebugen : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpAssistDebugRcdEnReg;

typedef union {
  uint32_t val;
  struct {
    /** IRAM0 capture 0. No address units specified. */
    const uint32_t iram0_recording_addr_0 : 24;     // [23:0] RO
    /** IRAM0 capture 0. No read/write polarity specified. */
    const uint32_t iram0_recording_wr_0 : 1;        // [24] RO
    /** IRAM0 capture 0. No access type codes specified. */
    const uint32_t iram0_recording_loadstore_0 : 1; // [25] RO
    uint32_t : 6;
  } bits;
} HpAssistDebugIram0ExceptionMonitor0Reg;

typedef union {
  uint32_t val;
  struct {
    /** IRAM0 capture 1. No address units specified. */
    const uint32_t iram0_recording_addr_1 : 24;     // [23:0] RO
    /** IRAM0 capture 1. No read/write polarity specified. */
    const uint32_t iram0_recording_wr_1 : 1;        // [24] RO
    /** IRAM0 capture 1. No access type codes specified. */
    const uint32_t iram0_recording_loadstore_1 : 1; // [25] RO
    uint32_t : 6;
  } bits;
} HpAssistDebugIram0ExceptionMonitor1Reg;

typedef union {
  uint32_t val;
  struct {
    /** DRAM0 capture 0. No address units specified. */
    const uint32_t dram0_recording_addr_0 : 24;  // [23:0] RO
    /** DRAM0 capture 0. No read/write polarity specified. */
    const uint32_t dram0_recording_wr_0 : 1;     // [24] RO
    /** DRAM0 capture 0. No byte lane mapping specified. */
    const uint32_t dram0_recording_byteen_0 : 4; // [28:25] RO
    uint32_t : 3;
  } bits;
} HpAssistDebugDram0ExceptionMonitor0Reg;

typedef union {
  uint32_t val;
  struct {
    /** DRAM0 capture 1. No address units specified. */
    const uint32_t dram0_recording_addr_1 : 24;  // [23:0] RO
    /** DRAM0 capture 1. No read/write polarity specified. */
    const uint32_t dram0_recording_wr_1 : 1;     // [24] RO
    /** DRAM0 capture 1. No byte lane mapping specified. */
    const uint32_t dram0_recording_byteen_1 : 4; // [28:25] RO
    uint32_t : 3;
  } bits;
} HpAssistDebugDram0ExceptionMonitor2Reg;

typedef union {
  uint32_t val;
  struct {
    /**
     * Exception monitor 0 cycle limit. The clock source and threshold
     * behavior are unspecified.
     */
    uint32_t iram0_dram0_limit_cycle_0 : 20; // [19:0] R/W
    uint32_t : 12;
  } bits;
} HpAssistDebugIram0Dram0ExceptionMonitor0Reg;

typedef union {
  uint32_t val;
  struct {
    /**
     * Exception monitor 1 cycle limit. The clock source and threshold
     * behavior are unspecified.
     */
    uint32_t iram0_dram0_limit_cycle_1 : 20; // [19:0] R/W
    uint32_t : 12;
  } bits;
} HpAssistDebugIram0Dram0ExceptionMonitor1Reg;

/**
 * ASSIST_DEBUG_CORE_0_DEBUG_MODE_REG at offset 0x0074.
 */
typedef union {
  uint32_t val;
  struct {
    /**
     * One while the HP CPU is in RISC-V debug mode. Zero during normal
     * execution. Reset value 0.
     */
    const uint32_t debug_mode : 1;          // [0] RO
    /**
     * One while the HP RISC-V debug module is active. Zero when inactive.
     * Read debug_mode separately to determine CPU state. Reset value 0.
     */
    const uint32_t debug_module_active : 1; // [1] RO
    uint32_t : 30;
  } bits;
} HpAssistDebugDebugModeReg;

/**
 * ASSIST_DEBUG_DATE_REG at offset 0x03FC.
 */
typedef union {
  uint32_t val;
  struct {
    /** Debug assistant revision identifier. Reset value 0x2202140. */
    uint32_t assist_debug_date : 28; // [27:0] R/W
    uint32_t : 4;
  } bits;
} HpAssistDebugDateReg;
