/**
 * @file lp_hal.h
 * @brief ESP32-C6 LP core register banks and local operations.
 *
 * CSR numbers address the executing core. Use CSR instructions with constant
 * indices in the stated range. Memory-mapped banks use byte offsets. Read a
 * volatile register once into its register type and inspect the local bits
 * view. Use val for a deliberate whole-word write. Avoid replaying trigger and
 * clear bits from a read. Serialize register changes with other users.
 *
 * Bank members use the field definitions in lp_regs.h. Unspecified and
 * reserved locations have no supported programming contract. All helpers do
 * constant work.
 */
#pragma once

#include "lp_regs.h"

#include "pmu_hal.h"
#include <stddef.h>
#include <stdint.h>

/** Start of the 16 KiB LP SRAM range. */
#define LP_SRAM_BASE 0x50000000u
/**
 * LP SRAM capacity in bytes shared by instructions, data, retained objects,
 * heap and stacks.
 */
#define LP_SRAM_SIZE 0x4000u
/**
 * Byte offset of the LP reset entry from LP_SRAM_BASE, giving address
 * 0x50000080.
 */
#define LP_RESET_OFFSET 0x80u
/**
 * Shared interrupt number 30. Inspect all pending peripheral sources on entry.
 */
#define LP_EXTERNAL_IRQ 30u
/** Minimum byte alignment for the LP machine vector table. */
#define LP_VECTOR_ALIGNMENT 256u

/** Read-only hart ID. LP returns 1. */
#define LP_CSR_MHARTID 0xf14
/**
 * Machine trap state. Bit 3 is the global machine interrupt enable. Entry
 * saves it in bit 7 and clears bit 3. MRET restores it. Bits 12 through 11
 * hold the previous privilege mode.
 */
#define LP_CSR_MSTATUS 0x300
/**
 * Read the instruction set. Bits 31 through 30 encode RV32 as 1. Bits 0
 * through 25 identify supported extensions A through Z in order.
 */
#define LP_CSR_MISA 0x301
/**
 * Set bit 30 for the shared peripheral interrupt. Enable mstatus.MIE and the
 * requesting device as well.
 */
#define LP_CSR_MIE 0x304
/**
 * Machine trap vector. Bits 31 through 8 give a 256-byte-aligned base. Mode 1
 * vectors interrupts to base plus four times the cause code. Synchronous traps
 * enter at the base.
 */
#define LP_CSR_MTVEC 0x305
/**
 * LP performance counter control. Bit 0 selects cycles, bit 2 retired
 * instructions and bits 3 through 12 their matching events. The field
 * descriptions assign 1 to counting and 0 to stopped. Verify polarity on the
 * target before relying on it.
 */
#define LP_CSR_MCOUNTINHIBIT 0x320
/**
 * Machine software scratch word. Trap handlers can exchange it with a general
 * register without first accessing memory.
 */
#define LP_CSR_MSCRATCH 0x340
/**
 * Saved machine return PC. Interrupts save the resume address and synchronous
 * traps save the trapping instruction address. MRET uses this value.
 */
#define LP_CSR_MEPC 0x341
/**
 * Machine trap cause. Bit 31 indicates an interrupt when set or an exception
 * when clear. Bits 4 through 0 give the line or exception code.
 */
#define LP_CSR_MCAUSE 0x342
/**
 * Interpret with mcause. Code 1 gives the faulting instruction address, 2 the
 * instruction opcode, 5 the load address and 7 the store address. Other causes
 * have no guaranteed value.
 */
#define LP_CSR_MTVAL 0x343
/**
 * Bit 30 indicates the shared external interrupt. Read
 * lp_hal_interrupt_sources() to identify all active devices.
 */
#define LP_CSR_MIP 0x344
/**
 * Select which trigger TDATA1 and TDATA2 access. Use indices 0 through 1 on
 * LP.
 */
#define LP_CSR_TSELECT 0x7a0
/**
 * Selected trigger control. Match triggers use type 2. Configure the match
 * condition, access type and action before enabling a breakpoint or
 * watchpoint.
 */
#define LP_CSR_TDATA1 0x7a1
/**
 * Address match data for the trigger selected by TSELECT. Interpret with its
 * TDATA1 match configuration.
 */
#define LP_CSR_TDATA2 0x7a2
/**
 * Debug-mode control and status. Inspect the reason for entry and previous
 * privilege here. Used to configure single stepping and breakpoint behavior.
 * Debug mode only.
 */
#define LP_CSR_DCSR 0x7b0
/**
 * Debug resume program counter. Debug return resumes execution at this
 * address. Debug mode only.
 */
#define LP_CSR_DPC 0x7b1
/** First scratch word for the debug handler. Debug mode only. */
#define LP_CSR_DSCRATCH0 0x7b2
/** Second scratch word for the debug handler. Debug mode only. */
#define LP_CSR_DSCRATCH1 0x7b3
/** Low 32 bits of the 64-bit LP clock cycle count. */
#define LP_CSR_MCYCLE 0xb00
/** Low 32 bits of the 64-bit retired instruction count. */
#define LP_CSR_MINSTRET 0xb02
/**
 * High 32 bits of the LP cycle count. Read high, low and high again and retry
 * if the high halves differ.
 */
#define LP_CSR_MCYCLEH 0xb80
/**
 * Upper 32 bits of the retired instruction count. Retry a split read if this
 * half changes.
 */
#define LP_CSR_MINSTRETH 0xb82
/**
 * Low word of LP event counter n. Indices 3 and 4 count memory and fetch wait
 * cycles. 5 and 6 count reads and writes, twice for an unaligned access. 7
 * counts unconditional jumps, 8 branches, 9 taken branches and 10 compressed
 * instructions. 11 and 12 count multiply and divide wait cycles.
 */
#define LP_CSR_MHPMCOUNTER(n) (0xb00 + (n))
/**
 * Upper part of LP event counter n from 3 through 12. Only eight high bits
 * contribute to each 40-bit count.
 */
#define LP_CSR_MHPMCOUNTERH(n) (0xb80 + (n))

/** Low-power peripheral registers. All LP device interrupts share line 30. */
typedef struct {
  /**
   * LP peripheral clock bitmap. Only the external I2C clock has a specified
   * control sequence here.
   */
  LpPeriClkEnReg clk_en;                        // 0x00
  /**
   * LP peripheral reset layout. Reset sequences at this offset are
   * unspecified.
   */
  LpPeriResetEnReg reset_en;                    // 0x04 CPU and bus reset are WT
  /**
   * Random number generator output word. A read samples 32 bits. Entropy
   * depends on the active entropy source and sampling rate.
   */
  const uint32_t rng_data;                      // 0x08
  /** LP CPU JTAG availability. Bit 31 set prevents attachment. */
  LpPeriCpuReg cpu;                             // 0x0c
  /**
   * Layout warning. This overlay uses bits 14 through 31 while the defined
   * timeout controls occupy bits 0 through 17.
   */
  LpPeriBusTimeoutReg bus_timeout;              // 0x10
  /** Address of the LP peripheral access that timed out. */
  const uint32_t bus_timeout_addr;              // 0x14
  /** Faulting master and permission bits. Save before clearing the timeout. */
  const LpPeriBusTimeoutUidReg bus_timeout_uid; // 0x18
  /** LP UART wake and memory controls. Avoid replaying clear triggers. */
  LpPeriMemCtrlReg mem_ctrl;                    // 0x1c
  /** Pending LP GPIO, I2C, UART, RTC timer and PMU source bits. */
  const LpPeriInterruptSourceReg interrupt_source; // 0x20
  /** Address gap. Leave untouched. */
  uint32_t reserved[246];
  /** Register bank revision word. */
  LpPeriDateReg date; // 0x3fc
} LpPeri;

/** LP peripheral register base. */
#define LP_PERI_BASE 0x600b2800u
/** Volatile LP peripheral controls and interrupt sources. */
#define LP_PERI ((volatile LpPeri *)LP_PERI_BASE)
/** LP bus reset trigger position. The reset sequence is unspecified. */
#define LP_PERI_BUS_RESET (1u << 23)
/**
 * Clock bit assigned to the random generator by this layout. Gate polarity is
 * unspecified.
 */
#define LP_PERI_RNG_CLOCK (1u << 24)
/**
 * OTP debug position in the LP clock and reset words. Programming behavior is
 * unspecified.
 */
#define LP_PERI_OTP_DEBUG (1u << 25)
/**
 * LP UART position in the clock and reset words. Programming behavior is
 * unspecified.
 */
#define LP_PERI_UART (1u << 26)
/**
 * LP IO position in the clock and reset words. Programming behavior is
 * unspecified.
 */
#define LP_PERI_IO (1u << 27)
/**
 * Set this bit in the LP clock word to enable the external I2C serial clock.
 */
#define LP_PERI_EXT_I2C (1u << 28)
/**
 * Analog I2C position in the clock and reset words. Programming behavior is
 * unspecified.
 */
#define LP_PERI_ANA_I2C (1u << 29)
/**
 * eFuse position in the clock and reset words. Programming behavior is
 * unspecified.
 */
#define LP_PERI_EFUSE (1u << 30)
/**
 * LP CPU position in the clock and reset words. No reset sequence is specified
 * here.
 */
#define LP_PERI_CPU (1u << 31)
/** Set to prevent LP JTAG connections and clear to allow them. */
#define LP_CPU_DEBUG_UNAVAILABLE (1u << 31)
/**
 * Layout warning. This mask selects bits 29 through 14. The timeout threshold
 * is defined at bits 15 through 0. Verify before use.
 */
#define LP_BUS_TIMEOUT_THRESHOLD (0xffffu << 14)
/**
 * Layout warning. This trigger targets bit 30 while the defined clear bit is
 * 16.
 */
#define LP_BUS_TIMEOUT_CLEAR (1u << 30)
/**
 * Layout warning. This mask targets bit 31 while the defined protection enable
 * is bit 17.
 */
#define LP_BUS_TIMEOUT_ENABLE (1u << 31)
/**
 * Low five bits identify the bus master. Bits 6 and 5 record its permissions.
 */
#define LP_BUS_TIMEOUT_UID_MASK 0x7fu
/**
 * UART wake clear position used by this layout. Its independent
 * acknowledgement sequence is unspecified.
 */
#define LP_UART_WAKE_CLEAR (1u << 0)
/**
 * LP UART wake flag position. For interrupt status use
 * lp_hal_uart_wakeup_pending().
 */
#define LP_UART_WAKE_FLAG (1u << 1)
/**
 * Enable LP UART pulse detection for wake. Set the PMU wake mask separately.
 */
#define LP_UART_WAKE_ENABLE (1u << 29)
/** LP UART memory force-down position. Power sequencing is unspecified. */
#define LP_UART_MEM_FORCE_DOWN (1u << 30)
/** LP UART memory force-up position. Power sequencing is unspecified. */
#define LP_UART_MEM_FORCE_UP (1u << 31)

/** LP IO interrupt. Inspect the pin status bitmap. */
#define LP_IRQ_GPIO (1u << 0)
/** LP I2C interrupt. Service the pending I2C events. */
#define LP_IRQ_I2C (1u << 1)
/** LP UART interrupt. Inspect UART status for the individual events. */
#define LP_IRQ_UART (1u << 2)
/** LP RTC timer interrupt used by the scheduler. */
#define LP_IRQ_TIMER (1u << 3)
/** LP power management interrupt. Inspect PMU_LP_INT_STATUS for the events. */
#define LP_IRQ_PMU (1u << 5)

/**
 * Always-on state, GPIO ownership and LP SRAM access. CPUCORE0 controls the HP
 * CPU.
 */
typedef struct {
  /**
   * Ten retained 32-bit words. Firmware uses store[9] for boot state and wake
   * snapshots. Coordinate use of each word across both CPUs.
   */
  uint32_t store[10];                    // 0x00..0x24
  /** Set bit n to give LP control of GPIO n for pins 0 through 7. */
  LpAonGpioMuxReg gpio_mux;              // 0x28
  /**
   * Word 0 holds individual digital pads by pin number. Word 1 has no
   * specified pin mapping.
   */
  uint32_t gpio_hold[2];                 // 0x2c..0x30
  /** Force download boot or request an HP system reset. */
  LpAonSysCfgReg sys_cfg;                // 0x34
  /** HP CPU reset and startup vector selection. */
  LpAonCpucore0CfgReg cpucore0_cfg;      // 0x38
  /** IO MUX reset override. Reset coverage is unspecified. */
  LpAonIoMuxReg io_mux;                  // 0x3c
  /** External wake controls with unspecified pin and level encoding. */
  LpAonExtWakeupCntlReg ext_wakeup_cntl; // 0x40
  /** USB reset override. Reset coverage is unspecified. */
  LpAonUsbReg usb;                       // 0x44
  /** Select the LP SRAM clock, issue the update and observe completion. */
  LpAonLpbusReg lpbus;                   // 0x48
  /** SDIO active timing word with unspecified units. */
  LpAonSdioActiveReg sdio_active;        // 0x4c
  /**
   * LP wake and disable layout. Preserve unrelated fields when acknowledging a
   * flag.
   */
  LpAonLpcoreReg lpcore;                 // 0x50
  /** SAR power detector trim. No physical scale is specified. */
  LpAonSarCctReg sar_cct;                // 0x54
  /** Address gap. Leave untouched. */
  uint32_t reserved[233];
  /** Register bank revision word. */
  LpAonDateReg date; // 0x3fc
} LpAon;

/** Always-on register bank base. */
#define LP_AON_BASE 0x600b1000u
/** Volatile retained state, pin ownership and LP SRAM clock controls. */
#define LP_AON ((volatile LpAon *)LP_AON_BASE)
/** External wake status positions. Pin encoding is unspecified. */
#define LP_AON_EXT_WAKE_STATUS 0xffu
/** Wake clear trigger position. The set of affected flags is unspecified. */
#define LP_AON_EXT_WAKE_CLEAR (1u << 14)
/** External wake selection field. Source encoding is unspecified. */
#define LP_AON_EXT_WAKE_SELECT (0xffu << 15)
/** External wake level field. Polarity encoding is unspecified. */
#define LP_AON_EXT_WAKE_LEVEL (0xffu << 23)
/**
 * External wake filter field. Pulse width and filtering behavior are
 * unspecified.
 */
#define LP_AON_EXT_WAKE_FILTER (1u << 31)
/** LP SRAM write pulse trim. Preserve the board value. */
#define LP_MEM_WPULSE (7u << 16)
/** LP SRAM write adjustment. Preserve the board value. */
#define LP_MEM_WA (7u << 19)
/** LP SRAM read adjustment. Preserve the board value. */
#define LP_MEM_RA (3u << 22)
/** Reserved status bit. Use LP_MEM_MUX_STATUS to check completion. */
#define LP_MEM_MUX_IDLE (1u << 28)
/**
 * Zero indicates the SRAM access mode switch completed. One indicates it has
 * not completed.
 */
#define LP_MEM_MUX_STATUS (1u << 29)
/** Write 1 to apply the selected LP SRAM clock mode. */
#define LP_MEM_MUX_UPDATE (1u << 30)
/**
 * Set for the HP CPU clock or clear for the LP CPU clock. Issue the update
 * after choosing the source.
 */
#define LP_MEM_MUX_FAST (1u << 31)
/**
 * ETM acknowledgement position used by lp_hal_clear_etm_wakeup(). No
 * independent hardware sequence is specified.
 */
#define LP_CORE_ETM_WAKE_CLEAR (1u << 0)
/**
 * ETM wake indicator sampled by lp_hal_etm_wakeup_pending(). Its lifetime is
 * unspecified.
 */
#define LP_CORE_ETM_WAKE_FLAG (1u << 1)
/**
 * LP disable position. No supported shutdown sequence is defined by this bit.
 */
#define LP_CORE_DISABLE (1u << 31)

/**
 * Clock sources, gates, reset history and timing controls for the low-power
 * domain.
 */
typedef struct {
  /** LP slow and fast clock source selection. */
  LpClkRstClkConfReg clk_conf;       // 0x00
  /** Independent gates from LP clocks to output pads. */
  LpClkRstClkPoEnReg clk_po_en;      // 0x04
  /** Force the LP fast clock gate open or restore automatic control. */
  LpClkRstClkEnReg clk_en;           // 0x08
  /**
   * Reset the always-on eFuse logic, RTC timer, watchdogs or analog
   * peripherals.
   */
  LpClkRstRstEnReg rst_en;           // 0x0c
  /** Latched reset code and clear trigger. Read the cause before clearing. */
  LpClkRstResetCauseReg reset_cause; // 0x10 status and WT controls
  /**
   * RTC watchdog CPU reset pulse and stall timing in LP_DYN_FAST_CLK cycles.
   */
  LpClkRstCpuResetReg cpu_reset;     // 0x14
  /** Fast RC oscillator frequency trim. Larger codes raise the frequency. */
  LpClkRstFoscCntlReg fosc_cntl;     // 0x18
  /** Oscillator trim with unspecified frequency scaling. */
  LpClkRstRc32kCntlReg rc32k_cntl;   // 0x1c
  /** Select which LP clock branches can reach the HP domain. */
  LpClkRstClkToHpReg clk_to_hp;      // 0x20
  /** Select automatic LP memory clock gating or force the gate open. */
  LpClkRstLpmemForceReg lpmem_force; // 0x24
  /** Select LP UART and I2C clocks independently. */
  LpClkRstLpperiReg lpperi;          // 0x28
  /** Board-dependent 32 kHz crystal oscillator trims. */
  LpClkRstXtal32kReg xtal32k;        // 0x2c
  /** Address gap. Leave untouched. */
  uint32_t reserved[243];
  /** Register bank revision word. */
  LpClkRstDateReg date; // 0x3fc
} LpClkRst;

/** LP clock and reset controller base. */
#define LP_CLKRST_BASE 0x600b0400u
/** Volatile LP clock, reset and oscillator controls. */
#define LP_CLKRST ((volatile LpClkRst *)LP_CLKRST_BASE)
/**
 * LP slow clock selector. 0 selects slow RC, 1 the 32 kHz crystal, 2 external
 * slow clock and 3 is invalid.
 */
#define LP_CLK_SLOW_SEL 3u
/** Clear for fast RC and set for the crystal divided by two. */
#define LP_CLK_FAST_SEL (1u << 2)
/** Reserved field. No peripheral divider encoding is specified. */
#define LP_CLK_PERI_DIV (0xffu << 3)
/**
 * Set to pass the dynamic slow clock to the pad output gate. Clear to block
 * it.
 */
#define LP_CLK_AON_SLOW (1u << 0)
/**
 * Set to pass the dynamic fast clock to the pad output gate. Clear to block
 * it.
 */
#define LP_CLK_AON_FAST (1u << 1)
/**
 * Set to pass the external slow clock to the pad output gate. Clear to block
 * it.
 */
#define LP_CLK_SOSC (1u << 2)
/** Set to pass the fast RC clock to the pad output gate. Clear to block it. */
#define LP_CLK_FOSC (1u << 3)
/** Reserved bit. Use LP_CLK_XTAL32K for the crystal output. */
#define LP_CLK_OSC32K (1u << 4)
/**
 * Set to pass the 32 kHz crystal clock to the pad output gate. Clear to block
 * it.
 */
#define LP_CLK_XTAL32K (1u << 5)
/** Set to pass the eFuse clock to the pad output gate. Clear to block it. */
#define LP_CLK_EFUSE (1u << 6)
/** Set to pass the LP slow clock to the pad output gate. Clear to block it. */
#define LP_CLK_SLOW (1u << 7)
/** Set to pass the LP fast clock to the pad output gate. Clear to block it. */
#define LP_CLK_FAST (1u << 8)
/**
 * Set to pass the random number generator clock to the pad output gate. Clear
 * to block it.
 */
#define LP_CLK_RNG (1u << 9)
/** Set to pass the LP bus clock to the pad output gate. Clear to block it. */
#define LP_CLK_BUS (1u << 10)
/** Set to force the fast gate open. Clear for automatic gating. */
#define LP_CLK_FAST_ORI_GATE (1u << 31)
/** Reset the always-on eFuse logic with 1. */
#define LP_RST_EFUSE (1u << 28)
/** Reset the shared RTC timer with 1. Coordinate with both cores first. */
#define LP_RST_TIMER (1u << 29)
/** Reset the RTC watchdog and super watchdog with 1. */
#define LP_RST_WDT (1u << 30)
/** Reset analog peripherals including the brownout controller with 1. */
#define LP_RST_ANALOG (1u << 31)
/**
 * Low five bits select the last reset code. Decode with LpClkRstResetCauseReg.
 */
#define LP_RESET_CAUSE_MASK 0x1fu
/** Reserved bit. Use the reset cause code instead. */
#define LP_CORE0_RESET_FLAG (1u << 5)
/** Write 1 to clear the reset cause after reading it. */
#define LP_CORE0_RESET_CAUSE_CLEAR (1u << 29)
/** Reserved. No flag set action is defined. */
#define LP_CORE0_RESET_FLAG_SET (1u << 30)
/** Reserved. No flag clear action is defined. */
#define LP_CORE0_RESET_FLAG_CLEAR (1u << 31)
/**
 * Bits 24 through 22 give the CPU reset pulse width in LP_DYN_FAST_CLK cycles.
 */
#define LP_RTC_WDT_RESET_LENGTH (7u << 22)
/** Allow the RTC watchdog to reset the CPU on timeout. */
#define LP_RTC_WDT_RESET_ENABLE (1u << 25)
/**
 * Bits 30 through 26 give the number of LP_DYN_FAST_CLK cycles from stall to
 * reset.
 */
#define LP_CPU_STALL_WAIT (0x1fu << 26)
/** Stall the CPU before a software or RTC watchdog CPU reset. */
#define LP_CPU_STALL_ENABLE (1u << 31)
/** Force the LP memory clock on. Clear for automatic gating. */
#define LP_MEM_CLOCK_FORCE_ON (1u << 31)
/**
 * LP I2C clock source. Zero selects LP_FAST_CLK and one selects half the
 * crystal frequency.
 */
#define LP_I2C_CLK_SEL (1u << 30)
/**
 * LP UART clock source. Zero selects LP_FAST_CLK and one selects half the
 * crystal frequency.
 */
#define LP_UART_CLK_SEL (1u << 31)

_Static_assert(offsetof(LpPeri, cpu) == 0xc, "LP CPU control");
_Static_assert(offsetof(LpPeri, interrupt_source) == 0x20, "LP IRQ sources");
_Static_assert(offsetof(LpAon, lpbus) == 0x48, "LP SRAM clock");
_Static_assert(offsetof(LpAon, lpcore) == 0x50, "LP core control");
_Static_assert(offsetof(LpClkRst, reset_cause) == 0x10, "Reset status");
_Static_assert(sizeof(LpPeri) == 0x400 && sizeof(LpAon) == 0x400 &&
                   sizeof(LpClkRst) == 0x400,
               "LP register bank sizes");

/**
 * @brief Sample the shared peripheral interrupt bitmap without clearing
 * events.
 * @return Combined LP_IRQ_* flags. Process every set bit and acknowledge at
 * the device.
 */
static inline uint32_t lp_hal_interrupt_sources(void) {
  return LP_PERI->interrupt_source.val &
         (LP_IRQ_GPIO | LP_IRQ_I2C | LP_IRQ_UART | LP_IRQ_TIMER | LP_IRQ_PMU);
}

/**
 * @brief Set LP CPU availability to JTAG.
 * @param enable True permits attachment. False makes the LP CPU unavailable.
 */
static inline void lp_hal_debug_enable(bool enable) {
  LP_PERI->cpu.val = enable ? 0 : LP_CPU_DEBUG_UNAVAILABLE;
}

/**
 * @brief Read LP UART raw wake status independently of its interrupt mask.
 * @return True if raw bit 19 is set. Reading leaves it unchanged.
 */
static inline bool lp_hal_uart_wakeup_pending(void) {
  // C6 LP_UART_INT_RAW.WAKEUP, independent of the UART IRQ enable.
  return (*(volatile const uint32_t *)0x600b1404u & (1u << 19)) != 0;
}

/**
 * @brief Sample the LP always-on ETM flag without clearing it.
 * @return True when bit 1 is set. Its hardware lifetime is unspecified.
 */
static inline bool lp_hal_etm_wakeup_pending(void) {
  LpAonLpcoreReg status = {.val = LP_AON->lpcore.val};
  return status.bits.lpcore_etm_wakeup_flag;
}

/**
 * @brief Pulse the LP ETM clear position while preserving the core disable
 * bit. This layout has no specified acknowledgement timing.
 */
static inline void lp_hal_clear_etm_wakeup(void) {
  LP_AON->lpcore.val =
      (LP_AON->lpcore.val & LP_CORE_DISABLE) | LP_CORE_ETM_WAKE_CLEAR;
}

/**
 * @brief Request LP-clocked SRAM for LP execution. Preserve memory trims.
 * Check lp_hal_lp_sram_clock_ready() before relying on the new clock.
 */
static inline void lp_hal_select_lp_sram_clock(void) {
  LP_AON->lpbus.val =
      (LP_AON->lpbus.val & (LP_MEM_WPULSE | LP_MEM_WA | LP_MEM_RA)) |
      LP_MEM_MUX_UPDATE;
}

/**
 * @brief Sample the LP SRAM clock transition status.
 * @return True when the switch is complete. This flag alone does not identify
 * the selected clock.
 */
static inline bool lp_hal_lp_sram_clock_ready(void) {
  LpAonLpbusReg bus = {.val = LP_AON->lpbus.val};
  return !bus.bits.fast_mem_mux_sel_status;
}

/**
 * @brief Install a machine trap table on the executing LP core. Shared
 * interrupt 30 enters at base plus 120 bytes.
 * @param address Executable address. Low eight bits are discarded. Supply a
 *     256-byte-aligned base.
 * @return Previous aligned vector base without its mode bits.
 */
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
