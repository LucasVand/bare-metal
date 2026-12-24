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
    uint32_t priority : 4; // [3:0] R/W
    uint32_t : 28;
  } bits;
} HpIntPriPriorityReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t threshold : 8; // [7:0] R/W
    uint32_t : 24;
  } bits;
} HpIntPriThresholdReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t trigger : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpIntPriFromCpuReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t date : 28; // [27:0] R/W
    uint32_t : 4;
  } bits;
} HpDateReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t clk_en : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpClockGateReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t redcy_ena : 1;          // [0] W/R
    const uint32_t redcy_result : 1; // [1] RO
    uint32_t : 30;
  } bits;
} HpRndEcoReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t sip : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpClintSipReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t counter_en : 1;             // [0] R/W
    uint32_t timerint_en : 1;            // [1] R/W
    const uint32_t timerint_pending : 1; // [2] RO
    uint32_t counter_overflow : 1;       // [3] R/W
    uint32_t sampling_mode : 2;          // [5:4] R/W
    uint32_t : 26;
  } bits;
} HpClintMTimectlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 1;
    uint32_t timerint_en : 1;            // [1] R/W
    const uint32_t timerint_pending : 1; // [2] RO
    uint32_t counter_overflow : 1;       // [3] R/W
    uint32_t sampling_mode : 2;          // [5:4] R/W
    uint32_t : 26;
  } bits;
} HpClintUTimectlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t enable_spi_manual_encrypt : 1;      // [0] R/W
    uint32_t enable_download_db_encrypt : 1;     // [1] R/W
    uint32_t enable_download_g0cb_decrypt : 1;   // [2] R/W
    uint32_t enable_download_manual_encrypt : 1; // [3] R/W
    uint32_t : 28;
  } bits;
} HpSystemExternalDeviceEncryptDecryptControlReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t cache_usage : 1; // [0] HRO
    uint32_t : 7;
    uint32_t sram_usage : 4; // [11:8] R/W
    uint32_t : 4;
    uint32_t mac_dump_alloc : 1; // [16] R/W
    uint32_t : 15;
  } bits;
} HpSystemSramUsageConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t sec_dpa_level : 2;   // [1:0] R/W
    uint32_t sec_dpa_cfg_sel : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpSystemSecDpaConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t cpu_peri_timeout_thres : 16;     // [15:0] R/W
    uint32_t cpu_peri_timeout_int_clear : 1;  // [16] WT
    uint32_t cpu_peri_timeout_protect_en : 1; // [17] R/W
    uint32_t : 14;
  } bits;
} HpSystemCpuPeriTimeoutConfReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t cpu_peri_timeout_uid : 7; // [6:0] RO
    uint32_t : 25;
  } bits;
} HpSystemCpuPeriTimeoutUidReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t hp_peri_timeout_thres : 16;     // [15:0] R/W
    uint32_t hp_peri_timeout_int_clear : 1;  // [16] WT
    uint32_t hp_peri_timeout_protect_en : 1; // [17] R/W
    uint32_t : 14;
  } bits;
} HpSystemHpPeriTimeoutConfReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t hp_peri_timeout_uid : 7; // [6:0] RO
    uint32_t : 25;
  } bits;
} HpSystemHpPeriTimeoutUidReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t modem_peri_timeout_thres : 16;     // [15:0] R/W
    uint32_t modem_peri_timeout_int_clear : 1;  // [16] WT
    uint32_t modem_peri_timeout_protect_en : 1; // [17] R/W
    uint32_t : 14;
  } bits;
} HpSystemModemPeriTimeoutConfReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t modem_peri_timeout_uid : 7; // [6:0] RO
    uint32_t : 25;
  } bits;
} HpSystemModemPeriTimeoutUidReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t dis_sdio_prob : 1;      // [0] R/W
    uint32_t sdio_win_access_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpSystemSdioCtrlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t retention_disable : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpSystemRetentionConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t rom_table_lock : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpSystemRomTableLockReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t core_debug_runstall_enable : 1; // [0] R/W
    uint32_t : 31;
  } bits;
} HpSystemCoreDebugRunstallConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t hp_mem_wpulse : 3; // [2:0] R/W
    uint32_t hp_mem_wa : 3;     // [5:3] R/W
    uint32_t hp_mem_ra : 2;     // [7:6] R/W
    uint32_t : 24;
  } bits;
} HpSystemMemTestConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t uart0_clk_en : 1; // [0] R/W
    uint32_t uart0_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrUart0ConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t uart0_sclk_div_a : 6;   // [5:0] R/W
    uint32_t uart0_sclk_div_b : 6;   // [11:6] R/W
    uint32_t uart0_sclk_div_num : 8; // [19:12] R/W
    uint32_t uart0_sclk_sel : 2;     // [21:20] R/W
    uint32_t uart0_sclk_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrUart0SclkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 1;
    uint32_t uart0_mem_force_pu : 1; // [1] R/W
    uint32_t uart0_mem_force_pd : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrUart0PdCtrlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t uart1_clk_en : 1; // [0] R/W
    uint32_t uart1_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrUart1ConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t uart1_sclk_div_a : 6;   // [5:0] R/W
    uint32_t uart1_sclk_div_b : 6;   // [11:6] R/W
    uint32_t uart1_sclk_div_num : 8; // [19:12] R/W
    uint32_t uart1_sclk_sel : 2;     // [21:20] R/W
    uint32_t uart1_sclk_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrUart1SclkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 1;
    uint32_t uart1_mem_force_pu : 1; // [1] R/W
    uint32_t uart1_mem_force_pd : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrUart1PdCtrlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t mspi_clk_en : 1;     // [0] R/W
    uint32_t mspi_rst_en : 1;     // [1] R/W
    uint32_t mspi_pll_clk_en : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrMspiConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t mspi_fast_ls_div_num : 8; // [7:0] R/W
    uint32_t mspi_fast_hs_div_num : 8; // [15:8] R/W
    uint32_t : 16;
  } bits;
} HpPcrMspiClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t i2c_clk_en : 1; // [0] R/W
    uint32_t i2c_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrI2cConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t i2c_sclk_div_a : 6;   // [5:0] R/W
    uint32_t i2c_sclk_div_b : 6;   // [11:6] R/W
    uint32_t i2c_sclk_div_num : 8; // [19:12] R/W
    uint32_t i2c_sclk_sel : 1;     // [20] R/W
    uint32_t : 1;
    uint32_t i2c_sclk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrI2cSclkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t uhci_clk_en : 1; // [0] R/W
    uint32_t uhci_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrUhciConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t rmt_clk_en : 1; // [0] R/W
    uint32_t rmt_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrRmtConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t rmt_sclk_div_a : 6;   // [5:0] R/W
    uint32_t rmt_sclk_div_b : 6;   // [11:6] R/W
    uint32_t rmt_sclk_div_num : 8; // [19:12] R/W
    uint32_t rmt_sclk_sel : 2;     // [21:20] R/W
    uint32_t rmt_sclk_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrRmtSclkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t ledc_clk_en : 1; // [0] R/W
    uint32_t ledc_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrLedcConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t ledc_sclk_sel : 2; // [21:20] R/W
    uint32_t ledc_sclk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrLedcSclkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t tg0_clk_en : 1; // [0] R/W
    uint32_t tg0_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTimergroup0ConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t tg0_timer_clk_sel : 2; // [21:20] R/W
    uint32_t tg0_timer_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTimergroup0TimerClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t tg0_wdt_clk_sel : 2; // [21:20] R/W
    uint32_t tg0_wdt_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTimergroup0WdtClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t tg1_clk_en : 1; // [0] R/W
    uint32_t tg1_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTimergroup1ConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t tg1_timer_clk_sel : 2; // [21:20] R/W
    uint32_t tg1_timer_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTimergroup1TimerClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t tg1_wdt_clk_sel : 2; // [21:20] R/W
    uint32_t tg1_wdt_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTimergroup1WdtClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t systimer_clk_en : 1; // [0] R/W
    uint32_t systimer_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrSystimerConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t systimer_func_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    uint32_t systimer_func_clk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrSystimerFuncClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t twai0_clk_en : 1; // [0] R/W
    uint32_t twai0_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTwai0ConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t twai0_func_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    uint32_t twai0_func_clk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTwai0FuncClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t twai1_clk_en : 1; // [0] R/W
    uint32_t twai1_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTwai1ConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t twai1_func_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    uint32_t twai1_func_clk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrTwai1FuncClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t i2s_clk_en : 1; // [0] R/W
    uint32_t i2s_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrI2sConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 12;
    uint32_t i2s_tx_clkm_div_num : 8; // [19:12] R/W
    uint32_t i2s_tx_clkm_sel : 2;     // [21:20] R/W
    uint32_t i2s_tx_clkm_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrI2sTxClkmConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t i2s_tx_clkm_div_z : 9;   // [8:0] R/W
    uint32_t i2s_tx_clkm_div_y : 9;   // [17:9] R/W
    uint32_t i2s_tx_clkm_div_x : 9;   // [26:18] R/W
    uint32_t i2s_tx_clkm_div_yn1 : 1; // [27] R/W
    uint32_t : 4;
  } bits;
} HpPcrI2sTxClkmDivConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 12;
    uint32_t i2s_rx_clkm_div_num : 8; // [19:12] R/W
    uint32_t i2s_rx_clkm_sel : 2;     // [21:20] R/W
    uint32_t i2s_rx_clkm_en : 1;      // [22] R/W
    uint32_t i2s_mclk_sel : 1;        // [23] R/W
    uint32_t : 8;
  } bits;
} HpPcrI2sRxClkmConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t i2s_rx_clkm_div_z : 9;   // [8:0] R/W
    uint32_t i2s_rx_clkm_div_y : 9;   // [17:9] R/W
    uint32_t i2s_rx_clkm_div_x : 9;   // [26:18] R/W
    uint32_t i2s_rx_clkm_div_yn1 : 1; // [27] R/W
    uint32_t : 4;
  } bits;
} HpPcrI2sRxClkmDivConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t saradc_clk_en : 1;     // [0] R/W
    uint32_t saradc_rst_en : 1;     // [1] R/W
    uint32_t saradc_reg_clk_en : 1; // [2] R/W
    uint32_t saradc_reg_rst_en : 1; // [3] R/W
    uint32_t : 28;
  } bits;
} HpPcrSaradcConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t saradc_clkm_div_a : 6;   // [5:0] R/W
    uint32_t saradc_clkm_div_b : 6;   // [11:6] R/W
    uint32_t saradc_clkm_div_num : 8; // [19:12] R/W
    uint32_t saradc_clkm_sel : 2;     // [21:20] R/W
    uint32_t saradc_clkm_en : 1;      // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrSaradcClkmConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t tsens_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    uint32_t tsens_clk_en : 1; // [22] R/W
    uint32_t tsens_rst_en : 1; // [23] R/W
    uint32_t : 8;
  } bits;
} HpPcrTsensClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t usb_device_clk_en : 1; // [0] R/W
    uint32_t usb_device_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrUsbDeviceConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t intmtx_clk_en : 1; // [0] R/W
    uint32_t intmtx_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrIntmtxConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t pcnt_clk_en : 1; // [0] R/W
    uint32_t pcnt_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrPcntConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t etm_clk_en : 1; // [0] R/W
    uint32_t etm_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrEtmConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t pwm_clk_en : 1; // [0] R/W
    uint32_t pwm_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrPwmConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 12;
    uint32_t pwm_div_num : 8;  // [19:12] R/W
    uint32_t pwm_clkm_sel : 2; // [21:20] R/W
    uint32_t pwm_clkm_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrPwmClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t parl_clk_en : 1; // [0] R/W
    uint32_t parl_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrParlIoConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t parl_clk_rx_div_num : 16; // [15:0] R/W
    uint32_t parl_clk_rx_sel : 2;      // [17:16] R/W
    uint32_t parl_clk_rx_en : 1;       // [18] R/W
    uint32_t parl_rx_rst_en : 1;       // [19] R/W
    uint32_t : 12;
  } bits;
} HpPcrParlClkRxConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t parl_clk_tx_div_num : 16; // [15:0] R/W
    uint32_t parl_clk_tx_sel : 2;      // [17:16] R/W
    uint32_t parl_clk_tx_en : 1;       // [18] R/W
    uint32_t parl_tx_rst_en : 1;       // [19] R/W
    uint32_t : 12;
  } bits;
} HpPcrParlClkTxConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t sdio_slave_clk_en : 1; // [0] R/W
    uint32_t sdio_slave_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrSdioSlaveConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t pvt_monitor_clk_en : 1;       // [0] R/W
    uint32_t pvt_monitor_rst_en : 1;       // [1] R/W
    uint32_t pvt_monitor_site1_clk_en : 1; // [2] R/W
    uint32_t pvt_monitor_site2_clk_en : 1; // [3] R/W
    uint32_t pvt_monitor_site3_clk_en : 1; // [4] R/W
    uint32_t : 27;
  } bits;
} HpPcrPvtMonitorConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t pvt_monitor_func_clk_div_num : 4; // [3:0] R/W
    uint32_t : 16;
    uint32_t pvt_monitor_func_clk_sel : 1; // [20] R/W
    uint32_t : 1;
    uint32_t pvt_monitor_func_clk_en : 1; // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrPvtMonitorFuncClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t gdma_clk_en : 1; // [0] R/W
    uint32_t gdma_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrGdmaConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t spi2_clk_en : 1; // [0] R/W
    uint32_t spi2_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrSpi2ConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t spi2_clkm_sel : 2; // [21:20] R/W
    uint32_t spi2_clkm_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrSpi2ClkmConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t aes_clk_en : 1; // [0] R/W
    uint32_t aes_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrAesConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t sha_clk_en : 1; // [0] R/W
    uint32_t sha_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrShaConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t rsa_clk_en : 1; // [0] R/W
    uint32_t rsa_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrRsaConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t rsa_mem_pd : 1;       // [0] R/W
    uint32_t rsa_mem_force_pu : 1; // [1] R/W
    uint32_t rsa_mem_force_pd : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrRsaPdCtrlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t ecc_clk_en : 1; // [0] R/W
    uint32_t ecc_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrEccConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t ecc_mem_pd : 1;       // [0] R/W
    uint32_t ecc_mem_force_pu : 1; // [1] R/W
    uint32_t ecc_mem_force_pd : 1; // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrEccPdCtrlReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t ds_clk_en : 1; // [0] R/W
    uint32_t ds_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrDsConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t hmac_clk_en : 1; // [0] R/W
    uint32_t hmac_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrHmacConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t iomux_clk_en : 1; // [0] R/W
    uint32_t iomux_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrIomuxConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 20;
    uint32_t iomux_func_clk_sel : 2; // [21:20] R/W
    uint32_t iomux_func_clk_en : 1;  // [22] R/W
    uint32_t : 9;
  } bits;
} HpPcrIomuxClkConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t mem_monitor_clk_en : 1; // [0] R/W
    uint32_t mem_monitor_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrMemMonitorConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t regdma_clk_en : 1; // [0] R/W
    uint32_t regdma_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrRegdmaConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t retention_clk_en : 1; // [0] R/W
    uint32_t retention_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrRetentionConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t trace_clk_en : 1; // [0] R/W
    uint32_t trace_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrTraceConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t assist_clk_en : 1; // [0] R/W
    uint32_t assist_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrAssistConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t cache_clk_en : 1; // [0] R/W
    uint32_t cache_rst_en : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrCacheConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t modem_apb_clk_en : 1; // [0] R/W
    uint32_t modem_rst_en : 1;     // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrModemApbConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t : 1;
    uint32_t cpu_timeout_rst_en : 1; // [1] R/W
    uint32_t hp_timeout_rst_en : 1;  // [2] R/W
    uint32_t : 29;
  } bits;
} HpPcrTimeoutConfReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t ls_div_num : 8; // [7:0] HRO
    const uint32_t hs_div_num : 8; // [15:8] HRO
    uint32_t soc_clk_sel : 2;      // [17:16] R/W
    uint32_t : 6;
    const uint32_t clk_xtal_freq : 7; // [30:24] RO
    uint32_t : 1;
  } bits;
} HpPcrSysclkConfReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t cpuperiod_sel : 2;    // [1:0] HRO
    const uint32_t pll_freq_sel : 1;     // [2] HRO
    uint32_t cpu_wait_mode_force_on : 1; // [3] R/W
    uint32_t cpu_waiti_delay_num : 4;    // [7:4] R/W
    uint32_t : 24;
  } bits;
} HpPcrCpuWaitiConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t cpu_ls_div_num : 8;    // [7:0] R/W
    uint32_t cpu_hs_div_num : 8;    // [15:8] R/W
    uint32_t cpu_hs_120m_force : 1; // [16] R/W
    uint32_t : 15;
  } bits;
} HpPcrCpuFreqConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t ahb_ls_div_num : 8; // [7:0] R/W
    uint32_t ahb_hs_div_num : 8; // [15:8] R/W
    uint32_t : 16;
  } bits;
} HpPcrAhbFreqConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t apb_decrease_div_num : 8; // [7:0] R/W
    uint32_t apb_div_num : 8;          // [15:8] R/W
    uint32_t : 16;
  } bits;
} HpPcrApbFreqConfReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t fosc_freq : 8; // [7:0] HRO
    const uint32_t pll_freq : 10; // [17:8] HRO
    uint32_t : 14;
  } bits;
} HpPcrSysclkFreqQuery0Reg;

typedef union {
  uint32_t val;
  struct {
    uint32_t pll_240m_clk_en : 1; // [0] R/W
    uint32_t pll_160m_clk_en : 1; // [1] R/W
    uint32_t pll_120m_clk_en : 1; // [2] R/W
    uint32_t pll_80m_clk_en : 1;  // [3] R/W
    uint32_t pll_48m_clk_en : 1;  // [4] R/W
    uint32_t pll_40m_clk_en : 1;  // [5] R/W
    uint32_t pll_20m_clk_en : 1;  // [6] R/W
    uint32_t : 25;
  } bits;
} HpPcrPllDivClkEnReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t clk20_oen : 1;       // [0] R/W
    uint32_t clk22_oen : 1;       // [1] R/W
    uint32_t clk44_oen : 1;       // [2] R/W
    uint32_t clk_bb_oen : 1;      // [3] R/W
    uint32_t clk80_oen : 1;       // [4] R/W
    uint32_t clk160_oen : 1;      // [5] R/W
    uint32_t clk_320m_oen : 1;    // [6] R/W
    uint32_t clk_adc_inf_oen : 1; // [7] R/W
    uint32_t clk_dac_cpu_oen : 1; // [8] R/W
    uint32_t clk40x_bb_oen : 1;   // [9] R/W
    uint32_t clk_xtal_oen : 1;    // [10] R/W
    uint32_t : 21;
  } bits;
} HpPcrCtrlClkOutEnReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t xtal_tick_num : 8; // [7:0] R/W
    uint32_t fosc_tick_num : 8; // [15:8] R/W
    uint32_t tick_enable : 1;   // [16] R/W
    uint32_t rst_tick_cnt : 1;  // [17] R/W
    uint32_t : 14;
  } bits;
} HpPcrCtrlTickConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t clk_32k_sel : 2; // [1:0] R/W
    uint32_t : 30;
  } bits;
} HpPcrCtrl32kConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t sram_force_pu : 4;         // [3:0] R/W
    uint32_t sram_force_pd : 4;         // [7:4] R/W
    uint32_t sram_clkgate_force_on : 4; // [11:8] R/W
    uint32_t rom_force_pu : 3;          // [14:12] R/W
    uint32_t rom_force_pd : 3;          // [17:15] R/W
    uint32_t rom_clkgate_force_on : 3;  // [20:18] R/W
    uint32_t : 11;
  } bits;
} HpPcrSramPowerConfReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t reset_event_bypass_apm : 1; // [0] R/W
    uint32_t reset_event_bypass : 1;     // [1] R/W
    uint32_t : 30;
  } bits;
} HpPcrResetEventBypassReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t area_dram0_0_rd_ena : 1;         // [0] R/W
    uint32_t area_dram0_0_wr_ena : 1;         // [1] R/W
    uint32_t area_dram0_1_rd_ena : 1;         // [2] R/W
    uint32_t area_dram0_1_wr_ena : 1;         // [3] R/W
    uint32_t area_pif_0_rd_ena : 1;           // [4] R/W
    uint32_t area_pif_0_wr_ena : 1;           // [5] R/W
    uint32_t area_pif_1_rd_ena : 1;           // [6] R/W
    uint32_t area_pif_1_wr_ena : 1;           // [7] R/W
    uint32_t sp_spill_min_ena : 1;            // [8] R/W
    uint32_t sp_spill_max_ena : 1;            // [9] R/W
    uint32_t iram0_exception_monitor_ena : 1; // [10] R/W
    uint32_t dram0_exception_monitor_ena : 1; // [11] R/W
    uint32_t : 20;
  } bits;
} HpAssistDebugIntrEnaReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t area_dram0_0_rd_raw : 1;         // [0] RO
    const uint32_t area_dram0_0_wr_raw : 1;         // [1] RO
    const uint32_t area_dram0_1_rd_raw : 1;         // [2] RO
    const uint32_t area_dram0_1_wr_raw : 1;         // [3] RO
    const uint32_t area_pif_0_rd_raw : 1;           // [4] RO
    const uint32_t area_pif_0_wr_raw : 1;           // [5] RO
    const uint32_t area_pif_1_rd_raw : 1;           // [6] RO
    const uint32_t area_pif_1_wr_raw : 1;           // [7] RO
    const uint32_t sp_spill_min_raw : 1;            // [8] RO
    const uint32_t sp_spill_max_raw : 1;            // [9] RO
    const uint32_t iram0_exception_monitor_raw : 1; // [10] RO
    const uint32_t dram0_exception_monitor_raw : 1; // [11] RO
    uint32_t : 20;
  } bits;
} HpAssistDebugIntrRawReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t area_dram0_0_rd_rls : 1;         // [0] R/W
    uint32_t area_dram0_0_wr_rls : 1;         // [1] R/W
    uint32_t area_dram0_1_rd_rls : 1;         // [2] R/W
    uint32_t area_dram0_1_wr_rls : 1;         // [3] R/W
    uint32_t area_pif_0_rd_rls : 1;           // [4] R/W
    uint32_t area_pif_0_wr_rls : 1;           // [5] R/W
    uint32_t area_pif_1_rd_rls : 1;           // [6] R/W
    uint32_t area_pif_1_wr_rls : 1;           // [7] R/W
    uint32_t sp_spill_min_rls : 1;            // [8] R/W
    uint32_t sp_spill_max_rls : 1;            // [9] R/W
    uint32_t iram0_exception_monitor_rls : 1; // [10] R/W
    uint32_t dram0_exception_monitor_rls : 1; // [11] R/W
    uint32_t : 20;
  } bits;
} HpAssistDebugIntrRlsReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t area_dram0_0_rd_clr : 1;         // [0] WT
    uint32_t area_dram0_0_wr_clr : 1;         // [1] WT
    uint32_t area_dram0_1_rd_clr : 1;         // [2] WT
    uint32_t area_dram0_1_wr_clr : 1;         // [3] WT
    uint32_t area_pif_0_rd_clr : 1;           // [4] WT
    uint32_t area_pif_0_wr_clr : 1;           // [5] WT
    uint32_t area_pif_1_rd_clr : 1;           // [6] WT
    uint32_t area_pif_1_wr_clr : 1;           // [7] WT
    uint32_t sp_spill_min_clr : 1;            // [8] WT
    uint32_t sp_spill_max_clr : 1;            // [9] WT
    uint32_t iram0_exception_monitor_clr : 1; // [10] WT
    uint32_t dram0_exception_monitor_clr : 1; // [11] WT
    uint32_t : 20;
  } bits;
} HpAssistDebugIntrClrReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t rcd_recorden : 1; // [0] R/W
    uint32_t rcd_pdebugen : 1; // [1] R/W
    uint32_t : 30;
  } bits;
} HpAssistDebugRcdEnReg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t iram0_recording_addr_0 : 24;     // [23:0] RO
    const uint32_t iram0_recording_wr_0 : 1;        // [24] RO
    const uint32_t iram0_recording_loadstore_0 : 1; // [25] RO
    uint32_t : 6;
  } bits;
} HpAssistDebugIram0ExceptionMonitor0Reg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t iram0_recording_addr_1 : 24;     // [23:0] RO
    const uint32_t iram0_recording_wr_1 : 1;        // [24] RO
    const uint32_t iram0_recording_loadstore_1 : 1; // [25] RO
    uint32_t : 6;
  } bits;
} HpAssistDebugIram0ExceptionMonitor1Reg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t dram0_recording_addr_0 : 24;  // [23:0] RO
    const uint32_t dram0_recording_wr_0 : 1;     // [24] RO
    const uint32_t dram0_recording_byteen_0 : 4; // [28:25] RO
    uint32_t : 3;
  } bits;
} HpAssistDebugDram0ExceptionMonitor0Reg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t dram0_recording_addr_1 : 24;  // [23:0] RO
    const uint32_t dram0_recording_wr_1 : 1;     // [24] RO
    const uint32_t dram0_recording_byteen_1 : 4; // [28:25] RO
    uint32_t : 3;
  } bits;
} HpAssistDebugDram0ExceptionMonitor2Reg;

typedef union {
  uint32_t val;
  struct {
    uint32_t iram0_dram0_limit_cycle_0 : 20; // [19:0] R/W
    uint32_t : 12;
  } bits;
} HpAssistDebugIram0Dram0ExceptionMonitor0Reg;

typedef union {
  uint32_t val;
  struct {
    uint32_t iram0_dram0_limit_cycle_1 : 20; // [19:0] R/W
    uint32_t : 12;
  } bits;
} HpAssistDebugIram0Dram0ExceptionMonitor1Reg;

typedef union {
  uint32_t val;
  struct {
    const uint32_t debug_mode : 1;          // [0] RO
    const uint32_t debug_module_active : 1; // [1] RO
    uint32_t : 30;
  } bits;
} HpAssistDebugDebugModeReg;

typedef union {
  uint32_t val;
  struct {
    uint32_t assist_debug_date : 28; // [27:0] R/W
    uint32_t : 4;
  } bits;
} HpAssistDebugDateReg;
