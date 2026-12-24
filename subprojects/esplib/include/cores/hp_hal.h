/**
 * @file hp_hal.h
 * @brief ESP32-C6 HP core register banks and local operations.
 *
 * CSR numbers address the executing core. Use CSR instructions with constant
 * indices in the stated range. Memory-mapped banks use byte offsets. Read a
 * volatile register once into its register type and inspect the local bits
 * view. Use val for a deliberate whole-word write. Avoid replaying trigger and
 * clear bits from a read. Serialize register changes with other users.
 *
 * Bank members use the field definitions in hp_regs.h. Unspecified and
 * reserved locations have no supported programming contract. All helpers do
 * constant work except the split timer read, which retries across rollover.
 */
#pragma once

#include "hp_regs.h"

#include "interrupt/interrupt_hal.h"
#include "pmu_hal.h"
#include <stddef.h>
#include <stdint.h>

/** First byte of HP internal SRAM. */
#define HP_SRAM_BASE 0x40800000u
/**
 * Size of the HP SRAM address range in bytes (512 KiB). Firmware, static
 * storage and stacks share this space.
 */
#define HP_SRAM_SIZE 0x80000u
/** Read-only CPU vendor ID, 0x612. */
#define HP_CSR_MVENDORID 0xf11
/** Read-only architecture ID, 0x80000002. */
#define HP_CSR_MARCHID 0xf12
/** Read-only implementation ID, 2. */
#define HP_CSR_MIMPID 0xf13
/** Read-only hart ID. HP returns 0. */
#define HP_CSR_MHARTID 0xf14
/**
 * Machine trap state. Bit 3 is the global machine interrupt enable. Entry
 * saves it in bit 7 and clears bit 3. MRET restores it. Bits 12 through 11
 * hold the previous privilege mode.
 */
#define HP_CSR_MSTATUS 0x300
/**
 * Read the instruction set. Bits 31 through 30 encode RV32 as 1. Bits 0
 * through 25 identify supported extensions A through Z in order.
 */
#define HP_CSR_MISA 0x301
/**
 * Interrupt delegation bitmap. A set bit routes the matching interrupt to user
 * mode. Clear it for machine handling. Exceptions remain in machine mode.
 */
#define HP_CSR_MIDELEG 0x303
/**
 * Machine line enables. Bits 3 and 7 enable local machine software and timer
 * interrupts. External interrupts also need controller and global enables.
 */
#define HP_CSR_MIE 0x304
/**
 * Machine trap vector. Bits 31 through 8 give a 256-byte-aligned base. Mode 1
 * vectors interrupts to base plus four times the cause code. Synchronous traps
 * enter at the base.
 */
#define HP_CSR_MTVEC 0x305
/**
 * Machine software scratch word. Trap handlers can exchange it with a general
 * register without first accessing memory.
 */
#define HP_CSR_MSCRATCH 0x340
/**
 * Saved machine return PC. Interrupts save the resume address and synchronous
 * traps save the trapping instruction address. MRET uses this value.
 */
#define HP_CSR_MEPC 0x341
/**
 * Machine trap cause. Bit 31 indicates an interrupt when set or an exception
 * when clear. Bits 4 through 0 give the line or exception code.
 */
#define HP_CSR_MCAUSE 0x342
/**
 * Interpret with mcause. Code 1 gives the faulting instruction address, 2 the
 * instruction opcode, 5 the load address and 7 the store address. Other causes
 * have no guaranteed value.
 */
#define HP_CSR_MTVAL 0x343
/**
 * Machine pending bits by interrupt ID. Bits 3 and 7 indicate local software
 * and timer requests.
 */
#define HP_CSR_MIP 0x344
/**
 * User interrupt state. Bit 0 enables delivery and bit 4 saves its previous
 * value on entry. URET restores the saved enable.
 */
#define HP_CSR_USTATUS 0x000
/**
 * Per-line user interrupt enable. Delivery also requires delegation and global
 * user interrupt enable.
 */
#define HP_CSR_UIE 0x004
/**
 * User interrupt vector base aligned to 256 bytes. Vectored delivery uses the
 * base plus four times the interrupt ID.
 */
#define HP_CSR_UTVEC 0x005
/** User trap handler scratch word. */
#define HP_CSR_USCRATCH 0x040
/** Saved return PC for the most recent user interrupt. URET resumes here. */
#define HP_CSR_UEPC 0x041
/**
 * User trap cause. Bit 31 indicates interrupt entry and the low five bits
 * identify the interrupt. Exceptions cannot be delegated to user mode.
 */
#define HP_CSR_UCAUSE 0x042
/**
 * User interrupt pending bitmap. Bit 0 is software, bit 4 timer and other
 * relevant bits indicate delegated external lines.
 */
#define HP_CSR_UIP 0x044
/**
 * Protection configuration word n from 0 through 3. Each byte describes entry
 * 4n plus its byte index. Bits 0, 1 and 2 grant read, write and execute. Bits
 * 4 through 3 select addressing mode. Bit 7 locks the entry.
 */
#define HP_CSR_PMPCFG(n) (0x3a0 + (n))   // 0..3
/**
 * Protection address register for entry n from 0 through 15. Interpret the
 * address with the corresponding PMPCFG byte and its address matching mode.
 */
#define HP_CSR_PMPADDR(n) (0x3b0 + (n))  // 0..15
/**
 * Attribute word n from 0 through 15. Bits 31 through 30 select address
 * matching, 29 locks the pair until core reset, 27 through 24 carry
 * attributes, 4 through 2 permit read, write and execute respectively, and 0
 * selects region type.
 */
#define HP_CSR_PMA_CFG(n) (0xbc0 + (n))  // 0..15
/**
 * Address of physical memory attribute region n from 0 through 15. Pair with
 * PMA_CFG at the same index. A locked pair rejects updates until core reset.
 */
#define HP_CSR_PMA_ADDR(n) (0xbd0 + (n)) // 0..15
/**
 * Select which trigger TDATA1 and TDATA2 access. Use indices 0 through 3 on
 * HP.
 */
#define HP_CSR_TSELECT 0x7a0
/**
 * Selected trigger control. Match triggers use type 2. Configure the match
 * condition, access type and action before enabling a breakpoint or
 * watchpoint.
 */
#define HP_CSR_TDATA1 0x7a1
/**
 * Address match data for the trigger selected by TSELECT. Interpret with its
 * TDATA1 match configuration.
 */
#define HP_CSR_TDATA2 0x7a2
/**
 * Machine trigger enable at bit 0. Trap entry saves it at bit 7 and clears it
 * to prevent nested breakpoint exceptions. MRET restores it.
 */
#define HP_CSR_TCONTROL 0x7a5
/**
 * Debug-mode control and status. Inspect the reason for entry and previous
 * privilege here. Used to configure single stepping and breakpoint behavior.
 * Debug mode only.
 */
#define HP_CSR_DCSR 0x7b0
/**
 * Debug resume program counter. Debug return resumes execution at this
 * address. Debug mode only.
 */
#define HP_CSR_DPC 0x7b1
/** First scratch word for the debug handler. Debug mode only. */
#define HP_CSR_DSCRATCH0 0x7b2
/** Second scratch word for the debug handler. Debug mode only. */
#define HP_CSR_DSCRATCH1 0x7b3
/**
 * Performance event mask. Bits 0 through 10 select cycles outside WFI,
 * instructions, load hazards, jump hazards, idle cycles, loads, stores,
 * unconditional jumps, branches, taken branches and compressed instructions.
 * Simultaneous selected events increment the count once.
 */
#define HP_CSR_MPCER 0x7e0
/**
 * Bit 0 enables counting. At maximum count bit 1 selects saturation (1) or
 * wraparound (0).
 */
#define HP_CSR_MPCMR 0x7e1
/**
 * Machine performance count for events selected by MPCER. Clear before a new
 * measurement interval.
 */
#define HP_CSR_MPCCR 0x7e2
/**
 * Output enable for the eight dedicated CPU GPIO signals. Bit n controls
 * signal n. Select the physical pad through the GPIO matrix.
 */
#define HP_CSR_CPU_GPIO_OEN 0x803
/**
 * Read the eight CPU input signals in bits 7 through 0 after GPIO matrix
 * routing.
 */
#define HP_CSR_CPU_GPIO_IN 0x804
/**
 * Write the eight CPU output values in bits 7 through 0. These indices
 * identify matrix signals, independent of pad numbers.
 */
#define HP_CSR_CPU_GPIO_OUT 0x805

/** Base used by the HAL for its user-mode line controller view. */
#define HP_PLIC_UX_BASE 0x20001400u
/**
 * Volatile user-mode controller view sharing the machine layout. Use only for
 * delegated lines.
 */
#define HP_PLIC_UX ((volatile interrupt_plic_mx_t *)HP_PLIC_UX_BASE)
/**
 * Machine controller configuration word used by this layout. No field encoding
 * is specified.
 */
#define HP_PLIC_MX_CONF (*(volatile uint32_t *)(PLIC_MX_BASE + 0x3fcu))
/**
 * User controller configuration word used by this layout. No field encoding is
 * specified.
 */
#define HP_PLIC_UX_CONF (*(volatile uint32_t *)(HP_PLIC_UX_BASE + 0x3fcu))

/**
 * HP interrupt priority bank. Use the hardware line number as the bitmap
 * index. External lines are 1, 2, 5, 6 and 8 through 31.
 */
typedef struct {
  /** Bit n enables external line n. Core-local positions are reserved. */
  uint32_t enable;
  /** Bit n selects edge (1) or level (0) for external line n. */
  uint32_t type;
  /**
   * Bit n indicates a pending CPU interrupt. Inspect peripheral status to
   * identify sources sharing the line.
   */
  const uint32_t pending;
  /** Per-line priority. Values 1 through 15 run from lowest to highest. */
  HpIntPriPriorityReg priority[32];
  /** Minimum admitted external priority. An equal priority passes. */
  HpIntPriThresholdReg threshold;
  /**
   * Software interrupt inputs 0 through 3 correspond to matrix sources 22
   * through 25.
   */
  HpIntPriFromCpuReg from_cpu[4];
  /** Register bank revision word. */
  HpDateReg date;
  /** Register clock gate. Use the bit definitions for this bank. */
  HpClockGateReg clock_gate;
  /**
   * Pulse bit n high then low to clear a latched edge. Clear level conditions
   * at the peripheral.
   */
  uint32_t clear;
  /**
   * Reserved implementation controls. No supported configuration sequence is
   * defined.
   */
  HpRndEcoReg rnd_eco;
  /** Low implementation-specific word with no defined application use. */
  uint32_t rnd_eco_low;
  /** Address gap. Leave untouched. */
  uint32_t reserved[210];
  /** High implementation-specific word with no defined application use. */
  uint32_t rnd_eco_high;
} HpIntPri;

/** HP interrupt priority register bank base. */
#define HP_INTPRI_BASE 0x600c5000u
/**
 * Volatile priority controller view. Its clear and priority offsets differ
 * from PLIC_MX.
 */
#define HP_INTPRI ((volatile HpIntPri *)HP_INTPRI_BASE)

/**
 * Machine software interrupt and timer. The 64-bit counter and comparator span
 * two 32-bit registers each. The scheduler uses a separate system timer.
 */
typedef struct {
  /**
   * Software interrupt pending state. Write 1 to request service and 0 to
   * clear.
   */
  HpClintSipReg sip;
  /**
   * Timer interrupt enable, pending and counter overflow state. Machine mode
   * also controls the shared counter.
   */
  HpClintMTimectlReg timectl;
  /**
   * Low 32 bits of the shared count. Check the high half for rollover when
   * sampling.
   */
  uint32_t time_low;
  /** Upper 32 bits of the shared count. */
  uint32_t time_high;
  /**
   * Low half of this mode's timer deadline. Set to all ones before writing the
   * high half and then the final low half.
   */
  uint32_t compare_low;
  /** High half of the absolute timer compare value in shared counter ticks. */
  uint32_t compare_high;
} HpClintM;

/**
 * User software interrupt and timer. User time reads the same machine counter.
 * Compare and pending state belong to the user interrupt.
 */
typedef struct {
  /**
   * Software interrupt pending state. Write 1 to request service and 0 to
   * clear.
   */
  HpClintSipReg sip;
  /**
   * Timer interrupt enable, pending and counter overflow state. Machine mode
   * also controls the shared counter.
   */
  HpClintUTimectlReg timectl;
  /**
   * Low 32 bits of the shared count. Check the high half for rollover when
   * sampling.
   */
  const uint32_t time_low;
  /** Upper 32 bits of the shared count. */
  const uint32_t time_high;
  /**
   * Low half of this mode's timer deadline. Set to all ones before writing the
   * high half and then the final low half.
   */
  uint32_t compare_low;
  /** High half of the absolute timer compare value in shared counter ticks. */
  uint32_t compare_high;
} HpClintU;

/** Base of the HP machine local interrupt bank. */
#define HP_CLINT_M_BASE 0x20001800u
/** Base of the HP user local interrupt bank. */
#define HP_CLINT_U_BASE 0x20001c00u
/**
 * Machine timer and software interrupt view. Machine mode controls the shared
 * counter.
 */
#define HP_CLINT_M ((volatile HpClintM *)HP_CLINT_M_BASE)
/**
 * User timer and software interrupt view. Only machine mode can write the
 * shared count.
 */
#define HP_CLINT_U ((volatile HpClintU *)HP_CLINT_U_BASE)
/** Set in machine timer control to run the shared 64-bit counter. */
#define HP_CLINT_COUNTER_ENABLE (1u << 0)
/**
 * Enable comparison interrupts in the selected mode. Enable the matching CPU
 * interrupt too.
 */
#define HP_CLINT_IRQ_ENABLE (1u << 1)
/**
 * Set when the corresponding enabled timer interrupt is pending. Update its
 * compare value or disable it to deassert.
 */
#define HP_CLINT_IRQ_PENDING (1u << 2)
/** Set on counter wrap. Clear after processing the wrap. */
#define HP_CLINT_OVERFLOW (1u << 3)
/** Reserved bits 5 through 4. No sampling encoding is defined. */
#define HP_CLINT_SAMPLING_MODE (3u << 4)

/** HP system controls, protection and bus timeout diagnostics. */
typedef struct {
  /**
   * MSPI encryption and decryption permissions for SPI boot and download boot.
   */
  HpSystemExternalDeviceEncryptDecryptControlReg
      external_device_encrypt_decrypt_control;                 // 0x000
  /** Memory allocation fields. No supported allocation map is specified. */
  HpSystemSramUsageConfReg sram_usage_conf;                    // 0x004
  /**
   * Select the eFuse or software protection level against differential power
   * analysis.
   */
  HpSystemSecDpaConfReg sec_dpa_conf;                          // 0x008
  /** CPU peripheral timeout cycle threshold, acknowledgement and enable. */
  HpSystemCpuPeriTimeoutConfReg cpu_peri_timeout_conf;         // 0x00c WT
  /** CPU peripheral timeout address of the timed-out access. */
  const uint32_t cpu_peri_timeout_addr;                        // 0x010
  /** CPU peripheral timeout master ID and permission snapshot. */
  const HpSystemCpuPeriTimeoutUidReg cpu_peri_timeout_uid;     // 0x014
  /** HP peripheral timeout cycle threshold, acknowledgement and enable. */
  HpSystemHpPeriTimeoutConfReg hp_peri_timeout_conf;           // 0x018 WT
  /** HP peripheral timeout address of the timed-out access. */
  const uint32_t hp_peri_timeout_addr;                         // 0x01c
  /** HP peripheral timeout master ID and permission snapshot. */
  const HpSystemHpPeriTimeoutUidReg hp_peri_timeout_uid;       // 0x020
  /** Modem timeout layout. The field encoding is unspecified. */
  HpSystemModemPeriTimeoutConfReg modem_peri_timeout_conf;     // 0x024 WT
  /** Modem timeout layout. The field encoding is unspecified. */
  const uint32_t modem_peri_timeout_addr;                      // 0x028
  /** Modem timeout layout. The field encoding is unspecified. */
  const HpSystemModemPeriTimeoutUidReg modem_peri_timeout_uid; // 0x02c
  /** SDIO control fields with unspecified programming behavior. */
  HpSystemSdioCtrlReg sdio_ctrl;                               // 0x030
  /** Retention override. The affected domains are unspecified. */
  HpSystemRetentionConfReg retention_conf;                     // 0x034
  /** ROM table protection. Lock behavior is unspecified. */
  HpSystemRomTableLockReg rom_table_lock;                      // 0x038
  /** ROM table word. No application encoding is specified. */
  uint32_t rom_table;                                          // 0x03c
  /** Coordinate debug run and stall behavior across HP and LP. */
  HpSystemCoreDebugRunstallConfReg core_debug_runstall_conf;   // 0x040
  /** Memory timing trims. Preserve the existing values. */
  HpSystemMemTestConfReg mem_test_conf;                        // 0x044
  /** Address gap. Leave untouched. */
  uint32_t reserved0[230];
  /**
   * Reserved implementation controls. No supported configuration sequence is
   * defined.
   */
  HpRndEcoReg rnd_eco;   // 0x3e0
  /** Low implementation-specific word with no defined application use. */
  uint32_t rnd_eco_low;  // 0x3e4
  /** High implementation-specific word with no defined application use. */
  uint32_t rnd_eco_high; // 0x3e8
  /** Address gap. Leave untouched. */
  uint32_t reserved1[3];
  /** Register clock gate. Use the bit definitions for this bank. */
  HpClockGateReg clock_gate; // 0x3f8
  /** Register bank revision word. */
  HpDateReg date;            // 0x3fc
} HpSystem;

/** HP system control bank base. */
#define HP_SYSTEM_BASE 0x60095000u
/** Volatile system controls and bus diagnostics. */
#define HP_SYSTEM ((volatile HpSystem *)HP_SYSTEM_BASE)

/**
 * Peripheral clocks, resets and power. Supply the peripheral bus clock and
 * release reset before accessing its registers. A function clock may need
 * separate selection and enable.
 */
typedef struct {
  /** UART0 clock gate and reset. */
  HpPcrUart0ConfReg uart0_conf;                               // 0x000
  /** UART0 function clock source, divider and gate. */
  HpPcrUart0SclkConfReg uart0_sclk_conf;                      // 0x004
  /** UART0 internal memory power overrides. */
  HpPcrUart0PdCtrlReg uart0_pd_ctrl;                          // 0x008
  /** UART1 clock gate and reset. */
  HpPcrUart1ConfReg uart1_conf;                               // 0x00c
  /** UART1 function clock source, divider and gate. */
  HpPcrUart1SclkConfReg uart1_sclk_conf;                      // 0x010
  /** UART1 internal memory power overrides. */
  HpPcrUart1PdCtrlReg uart1_pd_ctrl;                          // 0x014
  /** Memory SPI controls. The clock and reset encodings are unspecified. */
  HpPcrMspiConfReg mspi_conf;                                 // 0x018
  /** Memory SPI controls. The clock and reset encodings are unspecified. */
  HpPcrMspiClkConfReg mspi_clk_conf;                          // 0x01c
  /** I2C clock gate and reset. */
  HpPcrI2cConfReg i2c_conf;                                   // 0x020
  /** I2C function clock source, divider and gate. */
  HpPcrI2cSclkConfReg i2c_sclk_conf;                          // 0x024
  /** UART host controller clock and reset. */
  HpPcrUhciConfReg uhci_conf;                                 // 0x028
  /** Remote control clock gate and reset. */
  HpPcrRmtConfReg rmt_conf;                                   // 0x02c
  /** Remote control function clock source, divider and gate. */
  HpPcrRmtSclkConfReg rmt_sclk_conf;                          // 0x030
  /** LED PWM clock gate and reset. */
  HpPcrLedcConfReg ledc_conf;                                 // 0x034
  /** LED PWM function clock source and gate. */
  HpPcrLedcSclkConfReg ledc_sclk_conf;                        // 0x038
  /** Timer group 0 clock gate and reset. */
  HpPcrTimergroup0ConfReg timergroup0_conf;                   // 0x03c
  /** Timer group 0 timer source and gate. */
  HpPcrTimergroup0TimerClkConfReg timergroup0_timer_clk_conf; // 0x040
  /** Timer group 0 watchdog source and gate. */
  HpPcrTimergroup0WdtClkConfReg timergroup0_wdt_clk_conf;     // 0x044
  /** Timer group 1 clock gate and reset. */
  HpPcrTimergroup1ConfReg timergroup1_conf;                   // 0x048
  /** Timer group 1 timer source and gate. */
  HpPcrTimergroup1TimerClkConfReg timergroup1_timer_clk_conf; // 0x04c
  /** Timer group 1 watchdog source and gate. */
  HpPcrTimergroup1WdtClkConfReg timergroup1_wdt_clk_conf;     // 0x050
  /** System timer clock gate and reset. */
  HpPcrSystimerConfReg systimer_conf;                         // 0x054
  /** System timer function clock source and gate. */
  HpPcrSystimerFuncClkConfReg systimer_func_clk_conf;         // 0x058
  /** TWAI0 clock gate and reset. */
  HpPcrTwai0ConfReg twai0_conf;                               // 0x05c
  /** TWAI0 function clock source and gate. */
  HpPcrTwai0FuncClkConfReg twai0_func_clk_conf;               // 0x060
  /** TWAI1 clock gate and reset. */
  HpPcrTwai1ConfReg twai1_conf;                               // 0x064
  /** TWAI1 function clock source and gate. */
  HpPcrTwai1FuncClkConfReg twai1_func_clk_conf;               // 0x068
  /** I2S clock gate and reset. */
  HpPcrI2sConfReg i2s_conf;                                   // 0x06c
  /** I2S transmit clock source, integer divider and enable. */
  HpPcrI2sTxClkmConfReg i2s_tx_clkm_conf;                     // 0x070
  /** I2S transmit fractional divider coefficients. */
  HpPcrI2sTxClkmDivConfReg i2s_tx_clkm_div_conf;              // 0x074
  /**
   * I2S receive clock source, integer divider, enable and master clock
   * selection.
   */
  HpPcrI2sRxClkmConfReg i2s_rx_clkm_conf;                     // 0x078
  /** I2S receive fractional divider coefficients. */
  HpPcrI2sRxClkmDivConfReg i2s_rx_clkm_div_conf;              // 0x07c
  /** SAR ADC clock gate and reset. */
  HpPcrSaradcConfReg saradc_conf;                             // 0x080
  /** SAR ADC function clock source, divider and gate. */
  HpPcrSaradcClkmConfReg saradc_clkm_conf;                    // 0x084
  /** Temperature sensor clock selection, enable and reset. */
  HpPcrTsensClkConfReg tsens_clk_conf;                        // 0x088
  /** USB Serial/JTAG clock and reset. */
  HpPcrUsbDeviceConfReg usb_device_conf;                      // 0x08c
  /** Interrupt matrix clock and reset. */
  HpPcrIntmtxConfReg intmtx_conf;                             // 0x090
  /** Pulse counter clock and reset. */
  HpPcrPcntConfReg pcnt_conf;                                 // 0x094
  /** Event task matrix clock and reset. */
  HpPcrEtmConfReg etm_conf;                                   // 0x098
  /** Motor control PWM clock gate and reset. */
  HpPcrPwmConfReg pwm_conf;                                   // 0x09c
  /** Motor control PWM function clock source and gate. */
  HpPcrPwmClkConfReg pwm_clk_conf;                            // 0x0a0
  /** Parallel IO bus clock and register reset. */
  HpPcrParlIoConfReg parl_io_conf;                            // 0x0a4
  /** Parallel IO receive clock, divider and receiver reset. */
  HpPcrParlClkRxConfReg parl_clk_rx_conf;                     // 0x0a8
  /** Parallel IO transmit clock, divider and transmitter reset. */
  HpPcrParlClkTxConfReg parl_clk_tx_conf;                     // 0x0ac
  /** SDIO slave clock and reset. */
  HpPcrSdioSlaveConfReg sdio_slave_conf;                      // 0x0b0
  /** PVT monitor controls. The clock and reset encodings are unspecified. */
  HpPcrPvtMonitorConfReg pvt_monitor_conf;                    // 0x0b4
  /** PVT monitor controls. The clock and reset encodings are unspecified. */
  HpPcrPvtMonitorFuncClkConfReg pvt_monitor_func_clk_conf;    // 0x0b8
  /** General DMA controller clock and reset. */
  HpPcrGdmaConfReg gdma_conf;                                 // 0x0bc
  /** SPI2 clock gate and reset. */
  HpPcrSpi2ConfReg spi2_conf;                                 // 0x0c0
  /** SPI2 function clock selection and gate. */
  HpPcrSpi2ClkmConfReg spi2_clkm_conf;                        // 0x0c4
  /** AES accelerator clock and reset. */
  HpPcrAesConfReg aes_conf;                                   // 0x0c8
  /** SHA accelerator clock and reset. */
  HpPcrShaConfReg sha_conf;                                   // 0x0cc
  /** RSA clock gate and reset. */
  HpPcrRsaConfReg rsa_conf;                                   // 0x0d0
  /** RSA internal memory power overrides. */
  HpPcrRsaPdCtrlReg rsa_pd_ctrl;                              // 0x0d4
  /** ECC clock gate and reset. */
  HpPcrEccConfReg ecc_conf;                                   // 0x0d8
  /** ECC internal memory power overrides. */
  HpPcrEccPdCtrlReg ecc_pd_ctrl;                              // 0x0dc
  /** RSA digital signature peripheral clock and reset. */
  HpPcrDsConfReg ds_conf;                                     // 0x0e0
  /** HMAC accelerator clock and reset. */
  HpPcrHmacConfReg hmac_conf;                                 // 0x0e4
  /** IO MUX clock gate and reset. */
  HpPcrIomuxConfReg iomux_conf;                               // 0x0e8
  /** IO MUX function clock source and gate. */
  HpPcrIomuxClkConfReg iomux_clk_conf;                        // 0x0ec
  /** Memory monitor clock and reset. */
  HpPcrMemMonitorConfReg mem_monitor_conf;                    // 0x0f0
  /** Register DMA controls. No clock or reset sequence is specified. */
  HpPcrRegdmaConfReg regdma_conf;                             // 0x0f4
  /** Retention override. The affected domains are unspecified. */
  HpPcrRetentionConfReg retention_conf;                       // 0x0f8
  /** Trace module clock and reset. */
  HpPcrTraceConfReg trace_conf;                               // 0x0fc
  /** Debug assistant clock and reset. */
  HpPcrAssistConfReg assist_conf;                             // 0x100
  /** Cache clock and reset. */
  HpPcrCacheConfReg cache_conf;                               // 0x104
  /** Modem APB clock gate and modem subsystem reset. */
  HpPcrModemApbConfReg modem_apb_conf;                        // 0x108
  /** Reset controls for CPU and HP bus timeout monitors. */
  HpPcrTimeoutConfReg timeout_conf;                           // 0x10c
  /** Root clock selection, fixed source dividers and crystal frequency. */
  HpPcrSysclkConfReg sysclk_conf;                             // 0x110
  /** Wait-mode clock override and entry delay. */
  HpPcrCpuWaitiConfReg cpu_waiti_conf;                        // 0x114
  /** CPU high-speed and low-speed divisors and 120 MHz override. */
  HpPcrCpuFreqConfReg cpu_freq_conf;                          // 0x118
  /**
   * AHB dividers. Keep AHB at or below 40 MHz and CPU at an integer multiple
   * of AHB.
   */
  HpPcrAhbFreqConfReg ahb_freq_conf;                          // 0x11c
  /**
   * APB divisor and optional frequency reduction between peripheral accesses.
   */
  HpPcrApbFreqConfReg apb_freq_conf;                          // 0x120
  /** Fast RC and system PLL source frequencies in MHz. */
  const HpPcrSysclkFreqQuery0Reg sysclk_freq_query_0;         // 0x124
  /** Individual gates for the divided PLL branches. */
  HpPcrPllDivClkEnReg pll_div_clk_en;                         // 0x128
  /** Clock output selection layout. No output routing codes are specified. */
  HpPcrCtrlClkOutEnReg ctrl_clk_out_en;                       // 0x12c
  /** Fast RC clock divider for calibration. */
  HpPcrCtrlTickConfReg ctrl_tick_conf;                        // 0x130
  /** Shared 32 kHz source for modem and timer groups. */
  HpPcrCtrl32kConfReg ctrl_32k_conf;                          // 0x134
  /** SRAM and ROM power overrides and forced clocks. */
  HpPcrSramPowerConfReg sram_power_conf;                      // 0x138
  /** Address gap. Leave untouched. */
  uint32_t reserved0[941];
  /**
   * Select reset coverage for the system bus and access permission controls.
   */
  HpPcrResetEventBypassReg reset_event_bypass; // 0xff0
  /**
   * Implementation-specific debug word. No device configuration is specified.
   */
  uint32_t fpga_debug;                         // 0xff4
  /** Register clock gate. Use the bit definitions for this bank. */
  HpClockGateReg clock_gate;                   // 0xff8
  /** Register bank revision word. */
  HpDateReg date;                              // 0xffc
} HpPcr;

/** HP peripheral clock and reset register base. */
#define HP_PCR_BASE 0x60096000u
/** Volatile clock, reset and memory power controls. */
#define HP_PCR ((volatile HpPcr *)HP_PCR_BASE)

/**
 * HP bus and stack monitoring. Program bounds before enabling detection.
 * Enable interrupt delivery separately and read captured state before
 * acknowledgement.
 */
typedef struct {
  /** Enable detection for selected regions, access types and stack bounds. */
  HpAssistDebugIntrEnaReg intr_ena;       // 0x000
  /** Events captured before applying the interrupt delivery mask. */
  const HpAssistDebugIntrRawReg intr_raw; // 0x004
  /** Enable interrupt delivery independently of event detection. */
  HpAssistDebugIntrRlsReg intr_rls;       // 0x008
  /** Write one per event to acknowledge it. Leave unrelated bits zero. */
  HpAssistDebugIntrClrReg intr_clr;       // 0x00c WT
  /** Lower address bound for data bus region 0. */
  uint32_t area_dram0_0_min;              // 0x010
  /** Upper address bound for data bus region 0. */
  uint32_t area_dram0_0_max;              // 0x014
  /** Lower address bound for data bus region 1. */
  uint32_t area_dram0_1_min;              // 0x018
  /** Upper address bound for data bus region 1. */
  uint32_t area_dram0_1_max;              // 0x01c
  /** Lower address bound for peripheral bus region 0. */
  uint32_t area_pif_0_min;                // 0x020
  /** Upper address bound for peripheral bus region 0. */
  uint32_t area_pif_0_max;                // 0x024
  /** Lower address bound for peripheral bus region 1. */
  uint32_t area_pif_1_min;                // 0x028
  /** Upper address bound for peripheral bus region 1. */
  uint32_t area_pif_1_max;                // 0x02c
  /** Program counter captured on a monitored bus access. */
  const uint32_t area_pc;                 // 0x030
  /** Stack pointer captured on a monitored bus access. */
  const uint32_t area_sp;                 // 0x034
  /** Lower monitored stack pointer bound. */
  uint32_t sp_min;                        // 0x038
  /** Upper monitored stack pointer bound. */
  uint32_t sp_max;                        // 0x03c
  /** Program counter at the stack pointer violation. */
  const uint32_t sp_pc;                   // 0x040
  /** Enable CPU program counter output and continuous recording. */
  HpAssistDebugRcdEnReg rcd_en;           // 0x044
  /** Saved HP program counter at reset when recording was enabled. */
  const uint32_t rcd_pdebugpc;            // 0x048
  /** Captured HP stack pointer. */
  const uint32_t rcd_pdebugsp;            // 0x04c
  /**
   * Exception monitoring layout. No capture format is specified for this word.
   */
  const HpAssistDebugIram0ExceptionMonitor0Reg
      iram0_exception_monitor_0; // 0x050
  /**
   * Exception monitoring layout. No capture format is specified for this word.
   */
  const HpAssistDebugIram0ExceptionMonitor1Reg
      iram0_exception_monitor_1; // 0x054
  /**
   * Exception monitoring layout. No capture format is specified for this word.
   */
  const HpAssistDebugDram0ExceptionMonitor0Reg
      dram0_exception_monitor_0;            // 0x058
  /**
   * Exception monitoring layout. No capture format is specified for this word.
   */
  const uint32_t dram0_exception_monitor_1; // 0x05c
  /**
   * Exception monitoring layout. No capture format is specified for this word.
   */
  const HpAssistDebugDram0ExceptionMonitor2Reg
      dram0_exception_monitor_2;            // 0x060
  /**
   * Exception monitoring layout. No capture format is specified for this word.
   */
  const uint32_t dram0_exception_monitor_3; // 0x064
  /**
   * Exception monitoring layout. No capture format is specified for this word.
   */
  HpAssistDebugIram0Dram0ExceptionMonitor0Reg
      iram0_dram0_exception_monitor_0; // 0x068
  /**
   * Exception monitoring layout. No capture format is specified for this word.
   */
  HpAssistDebugIram0Dram0ExceptionMonitor1Reg
      iram0_dram0_exception_monitor_1;        // 0x06c
  /** Program counter of the last instruction before the exception. */
  const uint32_t lastpc_before_exception;     // 0x070
  /** Independent CPU debug mode and debug module activity flags. */
  const HpAssistDebugDebugModeReg debug_mode; // 0x074
  /** Register clock gate. Use the bit definitions for this bank. */
  HpClockGateReg clock_gate;                  // 0x078
  /** Address gap. Leave untouched. */
  uint32_t reserved0[224];
  /** Register bank revision word. */
  HpAssistDebugDateReg date; // 0x3fc
} HpAssistDebug;

/** HP debug assistant register base. */
#define HP_ASSIST_DEBUG_BASE 0x600c2000u
/** Volatile access, stack and program counter monitoring registers. */
#define HP_ASSIST_DEBUG ((volatile HpAssistDebug *)HP_ASSIST_DEBUG_BASE)

/** Low 16 bits give the timeout in cycles of the monitored bus clock. */
#define HP_TIMEOUT_THRESHOLD 0xffffu
/**
 * Write 1 after recording the timed-out master. Clearing the interrupt clears
 * the requester record.
 */
#define HP_TIMEOUT_CLEAR (1u << 16)
/**
 * Set bit 17 to enable timeout protection for CPU or HP peripheral accesses.
 */
#define HP_TIMEOUT_ENABLE (1u << 17)
/**
 * Capture master ID from bits 4 through 0 and permissions from bits 6 and 5.
 */
#define HP_TIMEOUT_UID_MASK 0x7fu
/** Retention override position. Affected state is unspecified. */
#define HP_RETENTION_DISABLE (1u << 0)
/** Enable coordinated run and stall behavior for HP and LP debugging. */
#define HP_DEBUG_RUNSTALL_ENABLE (1u << 0)
/** SRAM allocation field. No allocation codes are specified. */
#define HP_SRAM_USAGE (0xfu << 8)
/** MAC capture allocation bit. No storage mapping is specified. */
#define HP_SRAM_MAC_DUMP (1u << 16)

/**
 * Shift right 16 after masking. 0 selects crystal, 1 PLL, 2 fast RC and 3 is
 * reserved.
 */
#define HP_CLK_SOURCE_MASK (3u << 16)
/** Shift right 24 to get the crystal frequency in MHz. */
#define HP_XTAL_MHZ_MASK (0x7fu << 24)
/** Set to force the CPU wait clock on. Clear to release the override. */
#define HP_CPU_WAIT_FORCE_ON (1u << 3)
/** Bits 7 through 4 set the delay in cycles on entering wait mode. */
#define HP_CPU_WAIT_DELAY (0xfu << 4)
/**
 * Low-speed CPU or AHB divider code. Divide the root clock by one plus this
 * field.
 */
#define HP_CLK_LS_DIV_MASK 0xffu
/**
 * High-speed CPU or AHB divider code in bits 15 through 8. Divide by the
 * extracted code plus one.
 */
#define HP_CLK_HS_DIV_MASK (0xffu << 8)
/**
 * Force 120 MHz on the PLL path only when the CPU high-speed divider code is
 * zero.
 */
#define HP_CPU_FORCE_120MHZ (1u << 16)
/** Set bits to force corresponding SRAM blocks on. */
#define HP_SRAM_FORCE_UP 0xfu
/** Shift the SRAM block mask left by four to force power down. */
#define HP_SRAM_FORCE_DOWN (0xfu << 4)
/** Shift the SRAM block mask left by eight to bypass normal clock gating. */
#define HP_SRAM_CLOCK_FORCE_ON (0xfu << 8)
/** Enable the system timer APB register clock. */
#define HP_SYSTIMER_CLK_EN (1u << 0)
/** Set to assert system timer reset. Clear to release reset. */
#define HP_SYSTIMER_RESET (1u << 1)
/**
 * Clear for crystal and set for fast RC. Changing the source affects timer
 * conversions.
 */
#define HP_SYSTIMER_FUNC_CLK_SEL (1u << 20)
/** Open the system timer function clock gate. */
#define HP_SYSTIMER_FUNC_CLK_EN (1u << 22)
/** Set when HP is executing in debug mode. */
#define HP_DEBUG_MODE (1u << 0)
/**
 * Set while the HP debug module is active, independently of CPU halt state.
 */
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

/**
 * @brief Read the crystal frequency from the root clock register.
 * @return Crystal frequency in MHz before any divider.
 */
static inline uint32_t hp_hal_xtal_mhz(void) {
  HpPcrSysclkConfReg clock = {.val = HP_PCR->sysclk_conf.val};
  return clock.bits.clk_xtal_freq;
}

/**
 * @brief Sample the debug module active flag.
 * @return True when the module is active. Use the debug mode bit to check CPU
 * state.
 */
static inline bool hp_hal_debug_active(void) {
  HpAssistDebugDebugModeReg status = {.val = HP_ASSIST_DEBUG->debug_mode.val};
  return status.bits.debug_module_active;
}

/**
 * @brief Read the shared 64-bit local timer using a rollover-safe split read.
 * @return Raw CLINT count. This is independent of the scheduler's SYSTIMER
 * ticks.
 */
static inline uint64_t hp_hal_mtime(void) {
  uint32_t high, low;
  do {
    high = HP_CLINT_M->time_high;
    low = HP_CLINT_M->time_low;
  } while (high != HP_CLINT_M->time_high);
  return ((uint64_t)high << 32) | low;
}

/**
 * @brief Replace the machine timer comparison without a transient match
 * between word writes. Serialize competing writers.
 * @param deadline Absolute deadline in hp_hal_mtime() ticks. Enable counting
 *     and interrupt delivery separately.
 */
static inline void hp_hal_set_mtimecmp(uint64_t deadline) {
  HP_CLINT_M->compare_low = UINT32_MAX;
  HP_CLINT_M->compare_high = (uint32_t)(deadline >> 32);
  HP_CLINT_M->compare_low = (uint32_t)deadline;
}

/**
 * @brief Install a machine trap table on the executing HP core in vectored
 * mode.
 * @param address Executable address. Low eight bits are discarded, so pass a
 *     256-byte-aligned table.
 * @return Previous aligned base without its mode bits.
 */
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
