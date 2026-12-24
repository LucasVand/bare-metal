#pragma once

#include "hp_regs.h"

#include "interrupt/interrupt_hal.h"
#include "pmu_hal.h"
#include <stddef.h>
#include <stdint.h>

// ESP32-C6 HP CPU, TRM chapters 1, 5, 8 and 10. These addresses are for
// the HP core. CSR instructions always address the hart executing them.
#define HP_SRAM_BASE 0x40800000u
#define HP_SRAM_SIZE 0x80000u
#define HP_CSR_MVENDORID 0xf11
#define HP_CSR_MARCHID 0xf12
#define HP_CSR_MIMPID 0xf13
#define HP_CSR_MHARTID 0xf14
#define HP_CSR_MSTATUS 0x300
#define HP_CSR_MISA 0x301
#define HP_CSR_MIDELEG 0x303
#define HP_CSR_MIE 0x304
#define HP_CSR_MTVEC 0x305
#define HP_CSR_MSCRATCH 0x340
#define HP_CSR_MEPC 0x341
#define HP_CSR_MCAUSE 0x342
#define HP_CSR_MTVAL 0x343
#define HP_CSR_MIP 0x344
#define HP_CSR_USTATUS 0x000
#define HP_CSR_UIE 0x004
#define HP_CSR_UTVEC 0x005
#define HP_CSR_USCRATCH 0x040
#define HP_CSR_UEPC 0x041
#define HP_CSR_UCAUSE 0x042
#define HP_CSR_UIP 0x044
#define HP_CSR_PMPCFG(n) (0x3a0 + (n))   // 0..3
#define HP_CSR_PMPADDR(n) (0x3b0 + (n))  // 0..15
#define HP_CSR_PMA_CFG(n) (0xbc0 + (n))  // 0..15
#define HP_CSR_PMA_ADDR(n) (0xbd0 + (n)) // 0..15
#define HP_CSR_TSELECT 0x7a0
#define HP_CSR_TDATA1 0x7a1
#define HP_CSR_TDATA2 0x7a2
#define HP_CSR_TCONTROL 0x7a5
// Debug mode only.
#define HP_CSR_DCSR 0x7b0
#define HP_CSR_DPC 0x7b1
#define HP_CSR_DSCRATCH0 0x7b2
#define HP_CSR_DSCRATCH1 0x7b3
#define HP_CSR_MPCER 0x7e0
#define HP_CSR_MPCMR 0x7e1
#define HP_CSR_MPCCR 0x7e2
#define HP_CSR_CPU_GPIO_OEN 0x803
#define HP_CSR_CPU_GPIO_IN 0x804
#define HP_CSR_CPU_GPIO_OUT 0x805

// INTMTX and PLIC_MX come from interrupt_hal.h. The user PLIC has the
// same register layout. INTPRI below has a different priority offset.
#define HP_PLIC_UX_BASE 0x20001400u
#define HP_PLIC_UX ((volatile interrupt_plic_mx_t *)HP_PLIC_UX_BASE)
#define HP_PLIC_MX_CONF (*(volatile uint32_t *)(PLIC_MX_BASE + 0x3fcu))
#define HP_PLIC_UX_CONF (*(volatile uint32_t *)(HP_PLIC_UX_BASE + 0x3fcu))

typedef struct {
  uint32_t enable;
  uint32_t type;
  const uint32_t pending;
  HpIntPriPriorityReg priority[32];
  HpIntPriThresholdReg threshold;
  HpIntPriFromCpuReg from_cpu[4];
  HpDateReg date;
  HpClockGateReg clock_gate;
  uint32_t clear;
  HpRndEcoReg rnd_eco;
  uint32_t rnd_eco_low;
  uint32_t reserved[210];
  uint32_t rnd_eco_high;
} HpIntPri;

#define HP_INTPRI_BASE 0x600c5000u
#define HP_INTPRI ((volatile HpIntPri *)HP_INTPRI_BASE)

// Machine and user CLINT views share the counter. User time is read-only.
typedef struct {
  HpClintSipReg sip;
  HpClintMTimectlReg timectl;
  uint32_t time_low;
  uint32_t time_high;
  uint32_t compare_low;
  uint32_t compare_high;
} HpClintM;

typedef struct {
  HpClintSipReg sip;
  HpClintUTimectlReg timectl;
  const uint32_t time_low;
  const uint32_t time_high;
  uint32_t compare_low;
  uint32_t compare_high;
} HpClintU;

#define HP_CLINT_M_BASE 0x20001800u
#define HP_CLINT_U_BASE 0x20001c00u
#define HP_CLINT_M ((volatile HpClintM *)HP_CLINT_M_BASE)
#define HP_CLINT_U ((volatile HpClintU *)HP_CLINT_U_BASE)
#define HP_CLINT_COUNTER_ENABLE (1u << 0)
#define HP_CLINT_IRQ_ENABLE (1u << 1)
#define HP_CLINT_IRQ_PENDING (1u << 2)
#define HP_CLINT_OVERFLOW (1u << 3)
#define HP_CLINT_SAMPLING_MODE (3u << 4)

// HP_SYSTEM register offsets in bytes. WT = write trigger, W1C = write one to
// clear.
typedef struct {
  HpSystemExternalDeviceEncryptDecryptControlReg
      external_device_encrypt_decrypt_control;                 // 0x000
  HpSystemSramUsageConfReg sram_usage_conf;                    // 0x004
  HpSystemSecDpaConfReg sec_dpa_conf;                          // 0x008
  HpSystemCpuPeriTimeoutConfReg cpu_peri_timeout_conf;         // 0x00c WT
  const uint32_t cpu_peri_timeout_addr;                        // 0x010
  const HpSystemCpuPeriTimeoutUidReg cpu_peri_timeout_uid;     // 0x014
  HpSystemHpPeriTimeoutConfReg hp_peri_timeout_conf;           // 0x018 WT
  const uint32_t hp_peri_timeout_addr;                         // 0x01c
  const HpSystemHpPeriTimeoutUidReg hp_peri_timeout_uid;       // 0x020
  HpSystemModemPeriTimeoutConfReg modem_peri_timeout_conf;     // 0x024 WT
  const uint32_t modem_peri_timeout_addr;                      // 0x028
  const HpSystemModemPeriTimeoutUidReg modem_peri_timeout_uid; // 0x02c
  HpSystemSdioCtrlReg sdio_ctrl;                               // 0x030
  HpSystemRetentionConfReg retention_conf;                     // 0x034
  HpSystemRomTableLockReg rom_table_lock;                      // 0x038
  uint32_t rom_table;                                          // 0x03c
  HpSystemCoreDebugRunstallConfReg core_debug_runstall_conf;   // 0x040
  HpSystemMemTestConfReg mem_test_conf;                        // 0x044
  uint32_t reserved0[230];
  HpRndEcoReg rnd_eco;   // 0x3e0
  uint32_t rnd_eco_low;  // 0x3e4
  uint32_t rnd_eco_high; // 0x3e8
  uint32_t reserved1[3];
  HpClockGateReg clock_gate; // 0x3f8
  HpDateReg date;            // 0x3fc
} HpSystem;

#define HP_SYSTEM_BASE 0x60095000u
#define HP_SYSTEM ((volatile HpSystem *)HP_SYSTEM_BASE)

// PCR register offsets in bytes. WT = write trigger, W1C = write one to clear.
typedef struct {
  HpPcrUart0ConfReg uart0_conf;                               // 0x000
  HpPcrUart0SclkConfReg uart0_sclk_conf;                      // 0x004
  HpPcrUart0PdCtrlReg uart0_pd_ctrl;                          // 0x008
  HpPcrUart1ConfReg uart1_conf;                               // 0x00c
  HpPcrUart1SclkConfReg uart1_sclk_conf;                      // 0x010
  HpPcrUart1PdCtrlReg uart1_pd_ctrl;                          // 0x014
  HpPcrMspiConfReg mspi_conf;                                 // 0x018
  HpPcrMspiClkConfReg mspi_clk_conf;                          // 0x01c
  HpPcrI2cConfReg i2c_conf;                                   // 0x020
  HpPcrI2cSclkConfReg i2c_sclk_conf;                          // 0x024
  HpPcrUhciConfReg uhci_conf;                                 // 0x028
  HpPcrRmtConfReg rmt_conf;                                   // 0x02c
  HpPcrRmtSclkConfReg rmt_sclk_conf;                          // 0x030
  HpPcrLedcConfReg ledc_conf;                                 // 0x034
  HpPcrLedcSclkConfReg ledc_sclk_conf;                        // 0x038
  HpPcrTimergroup0ConfReg timergroup0_conf;                   // 0x03c
  HpPcrTimergroup0TimerClkConfReg timergroup0_timer_clk_conf; // 0x040
  HpPcrTimergroup0WdtClkConfReg timergroup0_wdt_clk_conf;     // 0x044
  HpPcrTimergroup1ConfReg timergroup1_conf;                   // 0x048
  HpPcrTimergroup1TimerClkConfReg timergroup1_timer_clk_conf; // 0x04c
  HpPcrTimergroup1WdtClkConfReg timergroup1_wdt_clk_conf;     // 0x050
  HpPcrSystimerConfReg systimer_conf;                         // 0x054
  HpPcrSystimerFuncClkConfReg systimer_func_clk_conf;         // 0x058
  HpPcrTwai0ConfReg twai0_conf;                               // 0x05c
  HpPcrTwai0FuncClkConfReg twai0_func_clk_conf;               // 0x060
  HpPcrTwai1ConfReg twai1_conf;                               // 0x064
  HpPcrTwai1FuncClkConfReg twai1_func_clk_conf;               // 0x068
  HpPcrI2sConfReg i2s_conf;                                   // 0x06c
  HpPcrI2sTxClkmConfReg i2s_tx_clkm_conf;                     // 0x070
  HpPcrI2sTxClkmDivConfReg i2s_tx_clkm_div_conf;              // 0x074
  HpPcrI2sRxClkmConfReg i2s_rx_clkm_conf;                     // 0x078
  HpPcrI2sRxClkmDivConfReg i2s_rx_clkm_div_conf;              // 0x07c
  HpPcrSaradcConfReg saradc_conf;                             // 0x080
  HpPcrSaradcClkmConfReg saradc_clkm_conf;                    // 0x084
  HpPcrTsensClkConfReg tsens_clk_conf;                        // 0x088
  HpPcrUsbDeviceConfReg usb_device_conf;                      // 0x08c
  HpPcrIntmtxConfReg intmtx_conf;                             // 0x090
  HpPcrPcntConfReg pcnt_conf;                                 // 0x094
  HpPcrEtmConfReg etm_conf;                                   // 0x098
  HpPcrPwmConfReg pwm_conf;                                   // 0x09c
  HpPcrPwmClkConfReg pwm_clk_conf;                            // 0x0a0
  HpPcrParlIoConfReg parl_io_conf;                            // 0x0a4
  HpPcrParlClkRxConfReg parl_clk_rx_conf;                     // 0x0a8
  HpPcrParlClkTxConfReg parl_clk_tx_conf;                     // 0x0ac
  HpPcrSdioSlaveConfReg sdio_slave_conf;                      // 0x0b0
  HpPcrPvtMonitorConfReg pvt_monitor_conf;                    // 0x0b4
  HpPcrPvtMonitorFuncClkConfReg pvt_monitor_func_clk_conf;    // 0x0b8
  HpPcrGdmaConfReg gdma_conf;                                 // 0x0bc
  HpPcrSpi2ConfReg spi2_conf;                                 // 0x0c0
  HpPcrSpi2ClkmConfReg spi2_clkm_conf;                        // 0x0c4
  HpPcrAesConfReg aes_conf;                                   // 0x0c8
  HpPcrShaConfReg sha_conf;                                   // 0x0cc
  HpPcrRsaConfReg rsa_conf;                                   // 0x0d0
  HpPcrRsaPdCtrlReg rsa_pd_ctrl;                              // 0x0d4
  HpPcrEccConfReg ecc_conf;                                   // 0x0d8
  HpPcrEccPdCtrlReg ecc_pd_ctrl;                              // 0x0dc
  HpPcrDsConfReg ds_conf;                                     // 0x0e0
  HpPcrHmacConfReg hmac_conf;                                 // 0x0e4
  HpPcrIomuxConfReg iomux_conf;                               // 0x0e8
  HpPcrIomuxClkConfReg iomux_clk_conf;                        // 0x0ec
  HpPcrMemMonitorConfReg mem_monitor_conf;                    // 0x0f0
  HpPcrRegdmaConfReg regdma_conf;                             // 0x0f4
  HpPcrRetentionConfReg retention_conf;                       // 0x0f8
  HpPcrTraceConfReg trace_conf;                               // 0x0fc
  HpPcrAssistConfReg assist_conf;                             // 0x100
  HpPcrCacheConfReg cache_conf;                               // 0x104
  HpPcrModemApbConfReg modem_apb_conf;                        // 0x108
  HpPcrTimeoutConfReg timeout_conf;                           // 0x10c
  HpPcrSysclkConfReg sysclk_conf;                             // 0x110
  HpPcrCpuWaitiConfReg cpu_waiti_conf;                        // 0x114
  HpPcrCpuFreqConfReg cpu_freq_conf;                          // 0x118
  HpPcrAhbFreqConfReg ahb_freq_conf;                          // 0x11c
  HpPcrApbFreqConfReg apb_freq_conf;                          // 0x120
  const HpPcrSysclkFreqQuery0Reg sysclk_freq_query_0;         // 0x124
  HpPcrPllDivClkEnReg pll_div_clk_en;                         // 0x128
  HpPcrCtrlClkOutEnReg ctrl_clk_out_en;                       // 0x12c
  HpPcrCtrlTickConfReg ctrl_tick_conf;                        // 0x130
  HpPcrCtrl32kConfReg ctrl_32k_conf;                          // 0x134
  HpPcrSramPowerConfReg sram_power_conf;                      // 0x138
  uint32_t reserved0[941];
  HpPcrResetEventBypassReg reset_event_bypass; // 0xff0
  uint32_t fpga_debug;                         // 0xff4
  HpClockGateReg clock_gate;                   // 0xff8
  HpDateReg date;                              // 0xffc
} HpPcr;

#define HP_PCR_BASE 0x60096000u
#define HP_PCR ((volatile HpPcr *)HP_PCR_BASE)

// ASSIST_DEBUG register offsets in bytes. WT = write trigger, W1C = write one
// to clear.
typedef struct {
  HpAssistDebugIntrEnaReg intr_ena;       // 0x000
  const HpAssistDebugIntrRawReg intr_raw; // 0x004
  HpAssistDebugIntrRlsReg intr_rls;       // 0x008
  HpAssistDebugIntrClrReg intr_clr;       // 0x00c WT
  uint32_t area_dram0_0_min;              // 0x010
  uint32_t area_dram0_0_max;              // 0x014
  uint32_t area_dram0_1_min;              // 0x018
  uint32_t area_dram0_1_max;              // 0x01c
  uint32_t area_pif_0_min;                // 0x020
  uint32_t area_pif_0_max;                // 0x024
  uint32_t area_pif_1_min;                // 0x028
  uint32_t area_pif_1_max;                // 0x02c
  const uint32_t area_pc;                 // 0x030
  const uint32_t area_sp;                 // 0x034
  uint32_t sp_min;                        // 0x038
  uint32_t sp_max;                        // 0x03c
  const uint32_t sp_pc;                   // 0x040
  HpAssistDebugRcdEnReg rcd_en;           // 0x044
  const uint32_t rcd_pdebugpc;            // 0x048
  const uint32_t rcd_pdebugsp;            // 0x04c
  const HpAssistDebugIram0ExceptionMonitor0Reg
      iram0_exception_monitor_0; // 0x050
  const HpAssistDebugIram0ExceptionMonitor1Reg
      iram0_exception_monitor_1; // 0x054
  const HpAssistDebugDram0ExceptionMonitor0Reg
      dram0_exception_monitor_0;            // 0x058
  const uint32_t dram0_exception_monitor_1; // 0x05c
  const HpAssistDebugDram0ExceptionMonitor2Reg
      dram0_exception_monitor_2;            // 0x060
  const uint32_t dram0_exception_monitor_3; // 0x064
  HpAssistDebugIram0Dram0ExceptionMonitor0Reg
      iram0_dram0_exception_monitor_0; // 0x068
  HpAssistDebugIram0Dram0ExceptionMonitor1Reg
      iram0_dram0_exception_monitor_1;        // 0x06c
  const uint32_t lastpc_before_exception;     // 0x070
  const HpAssistDebugDebugModeReg debug_mode; // 0x074
  HpClockGateReg clock_gate;                  // 0x078
  uint32_t reserved0[224];
  HpAssistDebugDateReg date; // 0x3fc
} HpAssistDebug;

#define HP_ASSIST_DEBUG_BASE 0x600c2000u
#define HP_ASSIST_DEBUG ((volatile HpAssistDebug *)HP_ASSIST_DEBUG_BASE)

// HP_SYSTEM timeout control fields apply to CPU, HP and modem buses.
#define HP_TIMEOUT_THRESHOLD 0xffffu
#define HP_TIMEOUT_CLEAR (1u << 16)
#define HP_TIMEOUT_ENABLE (1u << 17)
#define HP_TIMEOUT_UID_MASK 0x7fu
#define HP_RETENTION_DISABLE (1u << 0)
#define HP_DEBUG_RUNSTALL_ENABLE (1u << 0)
#define HP_SRAM_USAGE (0xfu << 8)
#define HP_SRAM_MAC_DUMP (1u << 16)

// PCR root clock, CPU WAITI and divider controls.
#define HP_CLK_SOURCE_MASK (3u << 16)
#define HP_XTAL_MHZ_MASK (0x7fu << 24)
#define HP_CPU_WAIT_FORCE_ON (1u << 3)
#define HP_CPU_WAIT_DELAY (0xfu << 4)
#define HP_CLK_LS_DIV_MASK 0xffu
#define HP_CLK_HS_DIV_MASK (0xffu << 8)
#define HP_CPU_FORCE_120MHZ (1u << 16)
#define HP_SRAM_FORCE_UP 0xfu
#define HP_SRAM_FORCE_DOWN (0xfu << 4)
#define HP_SRAM_CLOCK_FORCE_ON (0xfu << 8)
#define HP_SYSTIMER_CLK_EN (1u << 0)
#define HP_SYSTIMER_RESET (1u << 1)
#define HP_SYSTIMER_FUNC_CLK_SEL (1u << 20)
#define HP_SYSTIMER_FUNC_CLK_EN (1u << 22)
#define HP_DEBUG_MODE (1u << 0)
#define HP_DEBUG_MODULE_ACTIVE (1u << 1)

_Static_assert(offsetof(HpSystem, core_debug_runstall_conf) == 0x40,
               "HP debug control");
_Static_assert(offsetof(HpPcr, systimer_conf) == 0x54, "SYSTIMER clock");
_Static_assert(offsetof(HpPcr, cpu_freq_conf) == 0x118, "CPU divider");
_Static_assert(offsetof(HpPcr, sram_power_conf) == 0x138, "SRAM power");
_Static_assert(offsetof(HpAssistDebug, debug_mode) == 0x74, "Debug status");
_Static_assert(offsetof(HpIntPri, clear) == 0xa8, "Interrupt clear");
_Static_assert(offsetof(HpClintM, compare_high) == 0x14 &&
                   offsetof(HpClintU, compare_high) == 0x14,
               "CLINT compare");
_Static_assert(sizeof(HpIntPri) == 0x400 && sizeof(HpSystem) == 0x400 &&
                   sizeof(HpPcr) == 0x1000 && sizeof(HpAssistDebug) == 0x400,
               "HP register bank sizes");

static inline uint32_t hp_hal_xtal_mhz(void) {
  HpPcrSysclkConfReg clock = {.val = HP_PCR->sysclk_conf.val};
  return clock.bits.clk_xtal_freq;
}

static inline bool hp_hal_debug_active(void) {
  HpAssistDebugDebugModeReg status = {.val = HP_ASSIST_DEBUG->debug_mode.val};
  return status.bits.debug_module_active;
}

// The core-local timer is independent of the scheduler's SYSTIMER.
static inline uint64_t hp_hal_mtime(void) {
  uint32_t high, low;
  do {
    high = HP_CLINT_M->time_high;
    low = HP_CLINT_M->time_low;
  } while (high != HP_CLINT_M->time_high);
  return ((uint64_t)high << 32) | low;
}

// Avoid a transient match between the two RV32 writes.
static inline void hp_hal_set_mtimecmp(uint64_t deadline) {
  HP_CLINT_M->compare_low = UINT32_MAX;
  HP_CLINT_M->compare_high = (uint32_t)(deadline >> 32);
  HP_CLINT_M->compare_low = (uint32_t)deadline;
}

static inline uintptr_t hp_hal_set_vector_table(uintptr_t address) {
  uintptr_t previous;
  uintptr_t mask = ~(uintptr_t)(INTERRUPT_VECTOR_ALIGNMENT - 1u);
  uintptr_t vectored = (address & mask) | 1u;
  asm volatile("csrrw %0, mtvec, %1"
               : "=r"(previous)
               : "r"(vectored)
               : "memory");
  return previous & mask;
}
