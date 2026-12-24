#pragma once

#include <stdint.h>

// ESP32-C6 register fields, little-endian RV32. Bit positions follow the
// ESP-IDF C6 register definitions and the technical reference manual.
// Use .val for a single MMIO transaction and .bits to decode a snapshot.
// Avoid bitfield writes on registers with WT (write trigger), W1C (write
// one to clear) or hardware-updated flags. Unnamed bits are reserved.
#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "ESP32-C6 register fields require little-endian bit ordering"
#endif

typedef union {
  uint32_t val;
  struct {
    uint32_t : 24;
    uint32_t rng_ck_en : 1;        // [24] R/W
    uint32_t otp_dbg_ck_en : 1;    // [25] R/W
    uint32_t lp_uart_ck_en : 1;    // [26] R/W
    uint32_t lp_io_ck_en : 1;      // [27] R/W
    uint32_t lp_ext_i2c_ck_en : 1; // [28] R/W
    uint32_t lp_ana_i2c_ck_en : 1; // [29] R/W
    uint32_t efuse_ck_en : 1;      // [30] R/W
    uint32_t lp_cpu_ck_en : 1;     // [31] R/W
  } bits;
} LpPeriClkEnReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 23;
    uint32_t bus_reset_en : 1; // [23] WT
    uint32_t : 1;
    uint32_t otp_dbg_reset_en : 1;    // [25] R/W
    uint32_t lp_uart_reset_en : 1;    // [26] R/W
    uint32_t lp_io_reset_en : 1;      // [27] R/W
    uint32_t lp_ext_i2c_reset_en : 1; // [28] R/W
    uint32_t lp_ana_i2c_reset_en : 1; // [29] R/W
    uint32_t efuse_reset_en : 1;      // [30] R/W
    uint32_t lp_cpu_reset_en : 1;     // [31] WT
  } bits;
} LpPeriResetEnReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    uint32_t debug_unavailable : 1; // [31] R/W
  } bits;
} LpPeriCpuReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 14;
    uint32_t lp_peri_timeout_thres : 16;     // [29:14] R/W
    uint32_t lp_peri_timeout_int_clear : 1;  // [30] WT
    uint32_t lp_peri_timeout_protect_en : 1; // [31] R/W
  } bits;
} LpPeriBusTimeoutReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t lp_peri_timeout_uid : 7; // [6:0] RO
    uint32_t : 25;
  } bits;
} LpPeriBusTimeoutUidReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t uart_wakeup_flag_clr : 1; // [0] WT
    uint32_t uart_wakeup_flag : 1;     // [1] W1C
    uint32_t : 27;
    uint32_t uart_wakeup_en : 1;    // [29] R/W
    uint32_t uart_mem_force_pd : 1; // [30] R/W
    uint32_t uart_mem_force_pu : 1; // [31] R/W
  } bits;
} LpPeriMemCtrlReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t gpio : 1;  // [0] RO
    const uint32_t i2c : 1;   // [1] RO
    const uint32_t uart : 1;  // [2] RO
    const uint32_t timer : 1; // [3] RO
    uint32_t : 1;
    const uint32_t pmu : 1; // [5] RO
    uint32_t : 26;
  } bits;
} LpPeriInterruptSourceReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t lpperi_date : 31; // [30:0] R/W
    uint32_t clk_en : 1;       // [31] R/W
  } bits;
} LpPeriDateReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t gpio_mux_sel : 8; // [7:0] R/W
    uint32_t : 24;
  } bits;
} LpAonGpioMuxReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 30;
    uint32_t force_download_boot : 1; // [30] R/W
    uint32_t hpsys_sw_reset : 1;      // [31] WT
  } bits;
} LpAonSysCfgReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t cpu_core0_sw_stall : 8; // [7:0] R/W
    uint32_t : 20;
    uint32_t cpu_core0_sw_reset : 1;          // [28] WT
    uint32_t cpu_core0_ocd_halt_on_reset : 1; // [29] R/W
    uint32_t cpu_core0_stat_vector_sel : 1;   // [30] R/W
    uint32_t cpu_core0_dreset_mask : 1;       // [31] R/W
  } bits;
} LpAonCpucore0CfgReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    uint32_t io_mux_reset_disable : 1; // [31] R/W
  } bits;
} LpAonIoMuxReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t ext_wakeup_status : 8; // [7:0] RO
    uint32_t : 6;
    uint32_t ext_wakeup_status_clr : 1; // [14] WT
    uint32_t ext_wakeup_sel : 8;        // [22:15] R/W
    uint32_t ext_wakeup_lv : 8;         // [30:23] R/W
    uint32_t ext_wakeup_filter : 1;     // [31] R/W
  } bits;
} LpAonExtWakeupCntlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    uint32_t usb_reset_disable : 1; // [31] R/W
  } bits;
} LpAonUsbReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 16;
    uint32_t fast_mem_wpulse : 3; // [18:16] R/W
    uint32_t fast_mem_wa : 3;     // [21:19] R/W
    uint32_t fast_mem_ra : 2;     // [23:22] R/W
    uint32_t : 4;
    const uint32_t fast_mem_mux_fsm_idle : 1;   // [28] RO
    const uint32_t fast_mem_mux_sel_status : 1; // [29] RO
    uint32_t fast_mem_mux_sel_update : 1;       // [30] WT
    uint32_t fast_mem_mux_sel : 1;              // [31] R/W
  } bits;
} LpAonLpbusReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    uint32_t sdio_act_dnum : 10; // [31:22] R/W
  } bits;
} LpAonSdioActiveReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t lpcore_etm_wakeup_flag_clr : 1; // [0] WT
    uint32_t lpcore_etm_wakeup_flag : 1;     // [1] W1C
    uint32_t : 29;
    uint32_t lpcore_disable : 1; // [31] R/W
  } bits;
} LpAonLpcoreReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 29;
    uint32_t sar2_pwdet_cct : 3; // [31:29] R/W
  } bits;
} LpAonSarCctReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t date : 31;  // [30:0] R/W
    uint32_t clk_en : 1; // [31] R/W
  } bits;
} LpAonDateReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t slow_clk_sel : 2;    // [1:0] R/W
    uint32_t fast_clk_sel : 1;    // [2] R/W
    uint32_t lp_peri_div_num : 8; // [10:3] R/W
    uint32_t : 21;
  } bits;
} LpClkRstClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t aon_slow_oen : 1;   // [0] R/W
    uint32_t aon_fast_oen : 1;   // [1] R/W
    uint32_t sosc_oen : 1;       // [2] R/W
    uint32_t fosc_oen : 1;       // [3] R/W
    uint32_t osc32k_oen : 1;     // [4] R/W
    uint32_t xtal32k_oen : 1;    // [5] R/W
    uint32_t core_efuse_oen : 1; // [6] R/W
    uint32_t slow_oen : 1;       // [7] R/W
    uint32_t fast_oen : 1;       // [8] R/W
    uint32_t rng_oen : 1;        // [9] R/W
    uint32_t lpbus_oen : 1;      // [10] R/W
    uint32_t : 21;
  } bits;
} LpClkRstClkPoEnReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    uint32_t fast_ori_gate : 1; // [31] R/W
  } bits;
} LpClkRstClkEnReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 28;
    uint32_t aon_efuse_core_reset_en : 1; // [28] R/W
    uint32_t lp_timer_reset_en : 1;       // [29] R/W
    uint32_t wdt_reset_en : 1;            // [30] R/W
    uint32_t ana_peri_reset_en : 1;       // [31] R/W
  } bits;
} LpClkRstRstEnReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t reset_cause : 5;      // [4:0] RO
    const uint32_t core0_reset_flag : 1; // [5] RO
    uint32_t : 23;
    uint32_t core0_reset_cause_clr : 1; // [29] WT
    uint32_t core0_reset_flag_set : 1;  // [30] WT
    uint32_t core0_reset_flag_clr : 1;  // [31] WT
  } bits;
} LpClkRstResetCauseReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    uint32_t rtc_wdt_cpu_reset_length : 3; // [24:22] R/W
    uint32_t rtc_wdt_cpu_reset_en : 1;     // [25] R/W
    uint32_t cpu_stall_wait : 5;           // [30:26] R/W
    uint32_t cpu_stall_en : 1;             // [31] R/W
  } bits;
} LpClkRstCpuResetReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    uint32_t fosc_dfreq : 10; // [31:22] R/W
  } bits;
} LpClkRstFoscCntlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    uint32_t rc32k_dfreq : 10; // [31:22] R/W
  } bits;
} LpClkRstRc32kCntlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 28;
    uint32_t icg_hp_xtal32k : 1; // [28] R/W
    uint32_t icg_hp_sosc : 1;    // [29] R/W
    uint32_t icg_hp_osc32k : 1;  // [30] R/W
    uint32_t icg_hp_fosc : 1;    // [31] R/W
  } bits;
} LpClkRstClkToHpReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 31;
    uint32_t lpmem_clk_force_on : 1; // [31] R/W
  } bits;
} LpClkRstLpmemForceReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 30;
    uint32_t lp_i2c_clk_sel : 1;  // [30] R/W
    uint32_t lp_uart_clk_sel : 1; // [31] R/W
  } bits;
} LpClkRstLpperiReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 22;
    uint32_t dres_xtal32k : 3; // [24:22] R/W
    uint32_t dgm_xtal32k : 3;  // [27:25] R/W
    uint32_t dbuf_xtal32k : 1; // [28] R/W
    uint32_t dac_xtal32k : 3;  // [31:29] R/W
  } bits;
} LpClkRstXtal32kReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t clkrst_date : 31; // [30:0] R/W
    uint32_t clk_en : 1;       // [31] R/W
  } bits;
} LpClkRstDateReg;
