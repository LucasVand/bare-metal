#pragma once

#include "lp_regs.h"

#include "pmu_hal.h"
#include <stddef.h>
#include <stdint.h>

// ESP32-C6 TRM chapters 3, 5, 8 and 12. MMIO is visible to either CPU.
// RO fields are const. Do not replay write-trigger (WT) or write-one-to-clear
// (W1C) bits when changing other fields in the same register.
#define LP_SRAM_BASE 0x50000000u
#define LP_SRAM_SIZE 0x4000u
#define LP_RESET_OFFSET 0x80u
#define LP_EXTERNAL_IRQ 30u
#define LP_VECTOR_ALIGNMENT 256u

// Machine CSRs are local to the executing hart. These are CSR numbers,
// not addresses in the HP memory map. Debug CSRs require debug mode.
#define LP_CSR_MHARTID 0xf14
#define LP_CSR_MSTATUS 0x300
#define LP_CSR_MISA 0x301
#define LP_CSR_MIE 0x304
#define LP_CSR_MTVEC 0x305
#define LP_CSR_MCOUNTINHIBIT 0x320
#define LP_CSR_MSCRATCH 0x340
#define LP_CSR_MEPC 0x341
#define LP_CSR_MCAUSE 0x342
#define LP_CSR_MTVAL 0x343
#define LP_CSR_MIP 0x344
#define LP_CSR_TSELECT 0x7a0
#define LP_CSR_TDATA1 0x7a1
#define LP_CSR_TDATA2 0x7a2
#define LP_CSR_DCSR 0x7b0
#define LP_CSR_DPC 0x7b1
#define LP_CSR_DSCRATCH0 0x7b2
#define LP_CSR_DSCRATCH1 0x7b3
#define LP_CSR_MCYCLE 0xb00
#define LP_CSR_MINSTRET 0xb02
#define LP_CSR_MCYCLEH 0xb80
#define LP_CSR_MINSTRETH 0xb82
// Performance counter indices 3 through 12.
#define LP_CSR_MHPMCOUNTER(n) (0xb00 + (n))
#define LP_CSR_MHPMCOUNTERH(n) (0xb80 + (n))

// LPPERI. Clock and reset controls share bit positions 25 through 31.
typedef struct {
  LpPeriClkEnReg clk_en;                        // 0x00
  LpPeriResetEnReg reset_en;                    // 0x04 CPU and bus reset are WT
  const uint32_t rng_data;                      // 0x08
  LpPeriCpuReg cpu;                             // 0x0c
  LpPeriBusTimeoutReg bus_timeout;              // 0x10
  const uint32_t bus_timeout_addr;              // 0x14
  const LpPeriBusTimeoutUidReg bus_timeout_uid; // 0x18
  LpPeriMemCtrlReg mem_ctrl;                    // 0x1c
  const LpPeriInterruptSourceReg interrupt_source; // 0x20
  uint32_t reserved[246];
  LpPeriDateReg date; // 0x3fc
} LpPeri;

#define LP_PERI_BASE 0x600b2800u
#define LP_PERI ((volatile LpPeri *)LP_PERI_BASE)
#define LP_PERI_BUS_RESET (1u << 23)
#define LP_PERI_RNG_CLOCK (1u << 24)
#define LP_PERI_OTP_DEBUG (1u << 25)
#define LP_PERI_UART (1u << 26)
#define LP_PERI_IO (1u << 27)
#define LP_PERI_EXT_I2C (1u << 28)
#define LP_PERI_ANA_I2C (1u << 29)
#define LP_PERI_EFUSE (1u << 30)
#define LP_PERI_CPU (1u << 31)
#define LP_CPU_DEBUG_UNAVAILABLE (1u << 31)
#define LP_BUS_TIMEOUT_THRESHOLD (0xffffu << 14)
#define LP_BUS_TIMEOUT_CLEAR (1u << 30)
#define LP_BUS_TIMEOUT_ENABLE (1u << 31)
#define LP_BUS_TIMEOUT_UID_MASK 0x7fu
#define LP_UART_WAKE_CLEAR (1u << 0)
#define LP_UART_WAKE_FLAG (1u << 1)
#define LP_UART_WAKE_ENABLE (1u << 29)
#define LP_UART_MEM_FORCE_DOWN (1u << 30)
#define LP_UART_MEM_FORCE_UP (1u << 31)

// All five sources share vector 30. Bit 4 is reserved.
#define LP_IRQ_GPIO (1u << 0)
#define LP_IRQ_I2C (1u << 1)
#define LP_IRQ_UART (1u << 2)
#define LP_IRQ_TIMER (1u << 3)
#define LP_IRQ_PMU (1u << 5)

// LP_AON. CPUCORE0 controls the HP CPU, not the LP CPU.
typedef struct {
  uint32_t store[10];                    // 0x00..0x24
  LpAonGpioMuxReg gpio_mux;              // 0x28
  uint32_t gpio_hold[2];                 // 0x2c..0x30
  LpAonSysCfgReg sys_cfg;                // 0x34
  LpAonCpucore0CfgReg cpucore0_cfg;      // 0x38
  LpAonIoMuxReg io_mux;                  // 0x3c
  LpAonExtWakeupCntlReg ext_wakeup_cntl; // 0x40
  LpAonUsbReg usb;                       // 0x44
  LpAonLpbusReg lpbus;                   // 0x48
  LpAonSdioActiveReg sdio_active;        // 0x4c
  LpAonLpcoreReg lpcore;                 // 0x50
  LpAonSarCctReg sar_cct;                // 0x54
  uint32_t reserved[233];
  LpAonDateReg date; // 0x3fc
} LpAon;

#define LP_AON_BASE 0x600b1000u
#define LP_AON ((volatile LpAon *)LP_AON_BASE)
#define LP_AON_EXT_WAKE_STATUS 0xffu
#define LP_AON_EXT_WAKE_CLEAR (1u << 14)
#define LP_AON_EXT_WAKE_SELECT (0xffu << 15)
#define LP_AON_EXT_WAKE_LEVEL (0xffu << 23)
#define LP_AON_EXT_WAKE_FILTER (1u << 31)
#define LP_MEM_WPULSE (7u << 16)
#define LP_MEM_WA (7u << 19)
#define LP_MEM_RA (3u << 22)
#define LP_MEM_MUX_IDLE (1u << 28)
#define LP_MEM_MUX_STATUS (1u << 29)
#define LP_MEM_MUX_UPDATE (1u << 30)
#define LP_MEM_MUX_FAST (1u << 31)
#define LP_CORE_ETM_WAKE_CLEAR (1u << 0)
#define LP_CORE_ETM_WAKE_FLAG (1u << 1)
#define LP_CORE_DISABLE (1u << 31)

// LP_CLKRST
typedef struct {
  LpClkRstClkConfReg clk_conf;       // 0x00
  LpClkRstClkPoEnReg clk_po_en;      // 0x04
  LpClkRstClkEnReg clk_en;           // 0x08
  LpClkRstRstEnReg rst_en;           // 0x0c
  LpClkRstResetCauseReg reset_cause; // 0x10 status and WT controls
  LpClkRstCpuResetReg cpu_reset;     // 0x14
  LpClkRstFoscCntlReg fosc_cntl;     // 0x18
  LpClkRstRc32kCntlReg rc32k_cntl;   // 0x1c
  LpClkRstClkToHpReg clk_to_hp;      // 0x20
  LpClkRstLpmemForceReg lpmem_force; // 0x24
  LpClkRstLpperiReg lpperi;          // 0x28
  LpClkRstXtal32kReg xtal32k;        // 0x2c
  uint32_t reserved[243];
  LpClkRstDateReg date; // 0x3fc
} LpClkRst;

#define LP_CLKRST_BASE 0x600b0400u
#define LP_CLKRST ((volatile LpClkRst *)LP_CLKRST_BASE)
#define LP_CLK_SLOW_SEL 3u
#define LP_CLK_FAST_SEL (1u << 2)
#define LP_CLK_PERI_DIV (0xffu << 3)
#define LP_CLK_AON_SLOW (1u << 0)
#define LP_CLK_AON_FAST (1u << 1)
#define LP_CLK_SOSC (1u << 2)
#define LP_CLK_FOSC (1u << 3)
#define LP_CLK_OSC32K (1u << 4)
#define LP_CLK_XTAL32K (1u << 5)
#define LP_CLK_EFUSE (1u << 6)
#define LP_CLK_SLOW (1u << 7)
#define LP_CLK_FAST (1u << 8)
#define LP_CLK_RNG (1u << 9)
#define LP_CLK_BUS (1u << 10)
#define LP_CLK_FAST_ORI_GATE (1u << 31)
#define LP_RST_EFUSE (1u << 28)
#define LP_RST_TIMER (1u << 29)
#define LP_RST_WDT (1u << 30)
#define LP_RST_ANALOG (1u << 31)
#define LP_RESET_CAUSE_MASK 0x1fu
#define LP_CORE0_RESET_FLAG (1u << 5)
#define LP_CORE0_RESET_CAUSE_CLEAR (1u << 29)
#define LP_CORE0_RESET_FLAG_SET (1u << 30)
#define LP_CORE0_RESET_FLAG_CLEAR (1u << 31)
#define LP_RTC_WDT_RESET_LENGTH (7u << 22)
#define LP_RTC_WDT_RESET_ENABLE (1u << 25)
#define LP_CPU_STALL_WAIT (0x1fu << 26)
#define LP_CPU_STALL_ENABLE (1u << 31)
#define LP_MEM_CLOCK_FORCE_ON (1u << 31)
#define LP_I2C_CLK_SEL (1u << 30)
#define LP_UART_CLK_SEL (1u << 31)

_Static_assert(offsetof(LpPeri, cpu) == 0xc, "LP CPU control");
_Static_assert(offsetof(LpPeri, interrupt_source) == 0x20, "LP IRQ sources");
_Static_assert(offsetof(LpAon, lpbus) == 0x48, "LP SRAM clock");
_Static_assert(offsetof(LpAon, lpcore) == 0x50, "LP core control");
_Static_assert(offsetof(LpClkRst, reset_cause) == 0x10, "Reset status");
_Static_assert(sizeof(LpPeri) == 0x400 && sizeof(LpAon) == 0x400 &&
                   sizeof(LpClkRst) == 0x400,
               "LP register bank sizes");

static inline uint32_t lp_hal_interrupt_sources(void) {
  return LP_PERI->interrupt_source.val &
         (LP_IRQ_GPIO | LP_IRQ_I2C | LP_IRQ_UART | LP_IRQ_TIMER | LP_IRQ_PMU);
}

static inline void lp_hal_debug_enable(bool enable) {
  LP_PERI->cpu.val = enable ? 0 : LP_CPU_DEBUG_UNAVAILABLE;
}

static inline bool lp_hal_uart_wakeup_pending(void) {
  // C6 LP_UART_INT_RAW.WAKEUP, independent of the UART IRQ enable.
  return (*(volatile const uint32_t *)0x600b1404u & (1u << 19)) != 0;
}

static inline bool lp_hal_etm_wakeup_pending(void) {
  LpAonLpcoreReg status = {.val = LP_AON->lpcore.val};
  return status.bits.lpcore_etm_wakeup_flag;
}

static inline void lp_hal_clear_etm_wakeup(void) {
  LP_AON->lpcore.val =
      (LP_AON->lpcore.val & LP_CORE_DISABLE) | LP_CORE_ETM_WAKE_CLEAR;
}

// Select low-speed LP SRAM access for LP execution and HP sleep.
// Preserve the SRAM timing fields while issuing the mux update.
static inline void lp_hal_select_lp_sram_clock(void) {
  LP_AON->lpbus.val =
      (LP_AON->lpbus.val & (LP_MEM_WPULSE | LP_MEM_WA | LP_MEM_RA)) |
      LP_MEM_MUX_UPDATE;
}

static inline bool lp_hal_lp_sram_clock_ready(void) {
  LpAonLpbusReg bus = {.val = LP_AON->lpbus.val};
  return !bus.bits.fast_mem_mux_sel_status;
}

// LP mtvec uses vectored mode with a 256-byte aligned base.
static inline uintptr_t lp_hal_set_vector_table(uintptr_t address) {
  uintptr_t previous;
  uintptr_t mask = ~(uintptr_t)(LP_VECTOR_ALIGNMENT - 1u);
  uintptr_t vectored = (address & mask) | 1u;
  asm volatile("csrrw %0, mtvec, %1"
               : "=r"(previous)
               : "r"(vectored)
               : "memory");
  return previous & mask;
}
