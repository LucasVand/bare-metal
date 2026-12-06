#pragma once

#include "interrupt.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * ===========================================================================
 * System Timer (SYSTIMER) registers — ESP32-C6 TRM v1.2, Chapter 13 (p. 494)
 *
 *   Two 52-bit counters UNIT0/UNIT1                     TRM 13.4.1 (p. 495)
 *   Three 52-bit comparators COMP0-2                    TRM 13.4.2 (p. 496)
 *     target mode (one-shot t) / period mode (repeating d-t)
 *   Three level-type alarm interrupts SYSTIMER_TARGETx_INT   TRM 13.4.5
 *   Synchronization between the APB and counter domains      TRM 13.4.4
 *   Programming procedures (read count, one-shot, periodic)   TRM 13.5
 *   Register map                                             TRM 13.6/13.7
 *   Clock/reset — outside this block, in PCR (0x6009_6000)    TRM 13.3, Ch. 8
 *   Interrupt routing — outside this block, in INTMTX (0x6001_0000)  Ch. 10
 *
 * Time base — CNT_CLK averages fXTAL_CLK/2.5 = 16 MHz when XTAL_CLK is the
 * source, so the counter advances 1/16 us per tick (TRM 13.3). The 52-bit
 * counter wraps after ~8.9 years; a 26-bit alarm period lasts at most
 * 67,108,863 ticks = 4.19 s. SI conversion: 1 us = 16 ticks, 1 ms = 16,000
 * ticks (see systimer_us_to_ticks() and friends below).
 *
 * Access — every fielded register is a union: `.bits` addresses single
 * fields, `.val` accesses the raw word:
 *     SYSTIMER->conf.bits.unit0_work_en = 1;   // one field, RMW on the word
 *     SYSTIMER->int_clr.val = 1u << 0;         // whole word, single write
 * Plain 32-bit registers (load values, lo halves, triggers) are bare
 * uint32_t:
 *     SYSTIMER->target[0].lo = 0x12345678u;
 *
 * RMW warning — a `.bits.field = x` assignment compiles to read-modify-write.
 * Never use it on:
 *   - write-trigger registers: unit_op (update), unit_load_trig, comp_load,
 *     int_clr — the read either reads as 0 or has no meaning
 * Write those with `.val` instead, e.g. SYSTIMER->int_clr.val = 1u << 0;
 *
 * Two clock domains (TRM 13.4.4) — registers are clocked by APB_CLK, the
 * counters/comparators by the 16 MHz CNT_CLK. Configuration fields that cross
 * into CNT_CLK must be committed by writing 1 to a synchronization trigger:
 *   - UNITn_LOAD_LO/HI and TARGETx_LO/HI/TARGETx_PERIOD -> set COMPx_LOAD
 *     (alarms) or UNITn_LOAD (counter preload)
 *   - reading a counter: write UNITn_UPDATE, poll UNITn_VALUE_VALID, then
 *     read UNITn_VALUE_LO/HI (see systimer_unit_read())
 *
 * Layout safety — the static assertions at the bottom of this file pin every
 * struct to the TRM 13.6 register summary at compile time; a layout mistake
 * fails the build.
 * ===========================================================================
 */

/**
 * Peripheral base addresses — TRM Table 5.3-2 (p. 175)
 *   The SYSTIMER is a single instance, unlike the two TIMG blocks.
 *   SYSTIMER_PCR_BASE and SYSTIMER_INTMTX_BASE are only used here for the
 *   clock/reset and interrupt-routing helpers; the full PCR/INTMTX maps live
 *   in Chapter 8 and Chapter 10.
 */
#define SYSTIMER_BASE 0x6000A000
#define SYSTIMER_PCR_BASE 0x60096000
#define SYSTIMER_INTMTX_BASE 0x60010000

/**
 * ===========================================================================
 * Register offsets — relative to SYSTIMER_BASE (TRM 13.6, p. 501)
 * ===========================================================================
 */

/** Clock/enable configuration (TRM 13.1) */
#define SYSTIMER_CONF_REG 0x0000

/** UNITn operation: update trigger + value-valid flag (TRM 13.2/13.8) */
#define SYSTIMER_UNIT0_OP_REG 0x0004
#define SYSTIMER_UNIT1_OP_REG 0x0008

/** UNITn preload, high 20 / low 32 bits (TRM 13.3-13.6, 13.9-13.12) */
#define SYSTIMER_UNIT0_LOAD_HI_REG 0x000C
#define SYSTIMER_UNIT0_LOAD_LO_REG 0x0010
#define SYSTIMER_UNIT1_LOAD_HI_REG 0x0014
#define SYSTIMER_UNIT1_LOAD_LO_REG 0x0018

/** COMPx alarm value, high 20 / low 32 bits (TRM 13.14/13.15, 13.18-13.23) */
#define SYSTIMER_TARGET0_HI_REG 0x001C
#define SYSTIMER_TARGET0_LO_REG 0x0020
#define SYSTIMER_TARGET1_HI_REG 0x0024
#define SYSTIMER_TARGET1_LO_REG 0x0028
#define SYSTIMER_TARGET2_HI_REG 0x002C
#define SYSTIMER_TARGET2_LO_REG 0x0030

/** COMPx mode/period configuration (TRM 13.16, 13.20, 13.24) */
#define SYSTIMER_TARGET0_CONF_REG 0x0034
#define SYSTIMER_TARGET1_CONF_REG 0x0038
#define SYSTIMER_TARGET2_CONF_REG 0x003C

/** UNITn latched count value, high 20 / low 32 bits
 * (TRM 13.5/13.6, 13.11/13.12) */
#define SYSTIMER_UNIT0_VALUE_HI_REG 0x0040
#define SYSTIMER_UNIT0_VALUE_LO_REG 0x0044
#define SYSTIMER_UNIT1_VALUE_HI_REG 0x0048
#define SYSTIMER_UNIT1_VALUE_LO_REG 0x004C

/** COMPx synchronization trigger (WT) (TRM 13.17, 13.21, 13.25) */
#define SYSTIMER_COMP0_LOAD_REG 0x0050
#define SYSTIMER_COMP1_LOAD_REG 0x0054
#define SYSTIMER_COMP2_LOAD_REG 0x0058

/** UNITn preload trigger (WT) (TRM 13.7, 13.13) */
#define SYSTIMER_UNIT0_LOAD_REG 0x005C
#define SYSTIMER_UNIT1_LOAD_REG 0x0060

/** Interrupt registers (TRM 13.26-13.29) */
#define SYSTIMER_INT_ENA_REG 0x0064
#define SYSTIMER_INT_RAW_REG 0x0068
#define SYSTIMER_INT_CLR_REG 0x006C
#define SYSTIMER_INT_ST_REG 0x0070

/** COMPx actual (post-synchronization) alarm value (TRM 13.30-13.35) */
#define SYSTIMER_REAL_TARGET0_LO_REG 0x0074
#define SYSTIMER_REAL_TARGET0_HI_REG 0x0078
#define SYSTIMER_REAL_TARGET1_LO_REG 0x007C
#define SYSTIMER_REAL_TARGET1_HI_REG 0x0080
#define SYSTIMER_REAL_TARGET2_LO_REG 0x0084
#define SYSTIMER_REAL_TARGET2_HI_REG 0x0088

/** Version register (TRM 13.36, reset 0x0220_1073) */
#define SYSTIMER_DATE_REG 0x00FC

/**
 * Indexed variants — same registers, for raw-address users
 *   n: unit 0-1 for SYSTIMER_UNITn_*, comparator 0-2 for SYSTIMER_TARGETx_*
 */
#define SYSTIMER_UNITn_OP_REG(n) (0x0004 + 0x04 * (n))
#define SYSTIMER_UNITn_LOAD_HI_REG(n) (0x000C + 0x08 * (n))
#define SYSTIMER_UNITn_LOAD_LO_REG(n) (0x0010 + 0x08 * (n))
#define SYSTIMER_TARGETx_HI_REG(n) (0x001C + 0x08 * (n))
#define SYSTIMER_TARGETx_LO_REG(n) (0x0020 + 0x08 * (n))
#define SYSTIMER_TARGETx_CONF_REG(n) (0x0034 + 0x04 * (n))
#define SYSTIMER_UNITn_VALUE_HI_REG(n) (0x0040 + 0x08 * (n))
#define SYSTIMER_UNITn_VALUE_LO_REG(n) (0x0044 + 0x08 * (n))
#define SYSTIMER_COMPx_LOAD_REG(n) (0x0050 + 0x04 * (n))
#define SYSTIMER_UNITn_LOAD_REG(n) (0x005C + 0x04 * (n))
#define SYSTIMER_REAL_TARGETx_LO_REG(n) (0x0074 + 0x08 * (n))
#define SYSTIMER_REAL_TARGETx_HI_REG(n) (0x0078 + 0x08 * (n))

/**
 * ===========================================================================
 * PCR clock/reset registers — relative to SYSTIMER_PCR_BASE (TRM 13.3)
 *   PCR_SYSTIMER_CONF_REG (0x0054)        APB clock + module reset (TRM 8.20)
 *   PCR_SYSTIMER_FUNC_CLK_CONF (0x0058)   CNT_CLK source + enable  (TRM 8.21)
 *   Access as a raw word: SYSTIMER_PCR_REG(SYSTIMER_PCR_CONF_REG)
 * ===========================================================================
 */
#define SYSTIMER_PCR_CONF_REG 0x0054
#define SYSTIMER_PCR_FUNC_CLK_CONF_REG 0x0058
#define SYSTIMER_PCR_REG(offset) \
  ((volatile uint32_t *)(SYSTIMER_PCR_BASE + (offset)))

/** PCR_SYSTIMER_FUNC_CLK_SEL — TRM 8.21: which clock feeds the 16 MHz
 *  CNT_CLK divider (default 0 = XTAL_CLK, 1 = RC_FAST_CLK) */
#define SYSTIMER_CLK_SEL_XTAL 0
#define SYSTIMER_CLK_SEL_RCFAST 1

/**
 * Interrupt routing — INTMTX_CORE0_SYSTIMER_TARGETx_INTR_MAP_REG
 * (TRM 10.39-10.41, p. 392): write the CPU interrupt number this alarm
 * should be routed to (0 = unrouted). The C6 also has INTMTX for CORE1
 * downstream of these three signals.
 */
#define SYSTIMER_TARGET_INTR_MAP_REG(x) (0x00E4 + 0x04 * (x))

/**
 * ===========================================================================
 * Counts, masks, tick conversion
 * ===========================================================================
 */

/** Number of 52-bit counters / 52-bit comparators */
#define SYSTIMER_UNITS 2
#define SYSTIMER_TARGETS 3

/** Average CNT_CLK frequency — TRM 13.3: fXTAL_CLK/2.5 with XTAL as source */
#define SYSTIMER_CNT_CLK_HZ 16000000u
/** Ticks per microsecond / millisecond (1 tick = 1/16 us) */
#define SYSTIMER_TICKS_PER_US 16u
#define SYSTIMER_TICKS_PER_MS 16000u

/** Maximum alarm period in period mode: the field is 26 bits (TRM 13.16) */
#define SYSTIMER_PERIOD_MAX 0x03FFFFFFu

/** Interrupt bits — same positions in INT_ENA / INT_RAW / INT_CLR / INT_ST
 *  (TRM 13.26-13.29) */
#define SYSTIMER_INT_TARGET0 (1u << 0)
#define SYSTIMER_INT_TARGET1 (1u << 1)
#define SYSTIMER_INT_TARGET2 (1u << 2)
#define SYSTIMER_INT_ALL 0x7u

/** Build a 52-bit value from its high 20 and low 32 halves */
#define SYSTIMER_VALUE(hi, lo) \
  (((uint64_t)((hi) & 0xFFFFFu) << 32) | (uint64_t)(uint32_t)(lo))

static inline uint64_t systimer_us_to_ticks(uint64_t us) {
  return us * SYSTIMER_TICKS_PER_US;
}

static inline uint64_t systimer_ticks_to_us(uint64_t ticks) {
  return ticks / SYSTIMER_TICKS_PER_US;
}

static inline uint64_t systimer_ms_to_ticks(uint64_t ms) {
  return ms * SYSTIMER_TICKS_PER_MS;
}

static inline uint64_t systimer_ticks_to_ms(uint64_t ticks) {
  return ticks / SYSTIMER_TICKS_PER_MS;
}

/**
 * ===========================================================================
 * Register types
 * ===========================================================================
 */

/**
 * SYSTIMER_CONF_REG (0x0000) — TRM 13.1, clock and enable configuration (R/W)
 *   Reset: 0x4600_0000 (UNIT0 counting, UNIT1 stall bits set, register clock
 *                      gated, all comparators off, ETM events off)
 *   Fields are plain R/W — RMW via .bits is safe here.
 */
typedef union {
  struct {
    uint32_t reserved_0 : 1; /** [0] */
    /** [1] allow COMPx alarm pulses to raise the ETM event
     *  SYSTIMER_EVT_CNT_CMPx (TRM 13.4.3) */
    uint32_t etm_en : 1;
    uint32_t reserved_2 : 20; /** [21:2] */
    /** [22] enable COMP2 (starts comparing) */
    uint32_t target2_work_en : 1;
    /** [23] enable COMP1 */
    uint32_t target1_work_en : 1;
    /** [24] enable COMP0 */
    uint32_t target0_work_en : 1;
    /** [25] stall UNIT1 while CORE1 is stalled */
    uint32_t unit1_core1_stall_en : 1;
    /** [26] stall UNIT1 while CORE0 is stalled (reset 1) */
    uint32_t unit1_core0_stall_en : 1;
    /** [27] stall UNIT0 while CORE1 is stalled */
    uint32_t unit0_core1_stall_en : 1;
    /** [28] stall UNIT0 while CORE0 is stalled */
    uint32_t unit0_core0_stall_en : 1;
    /** [29] enable counter UNIT1 */
    uint32_t unit1_work_en : 1;
    /** [30] enable counter UNIT0 (reset 1) */
    uint32_t unit0_work_en : 1;
    /** [31] register clock gating (reset 0): 0 = clock the registers only
     *  while they are accessed, 1 = keep the register clock always on */
    uint32_t clk_en : 1;
  } bits;
  uint32_t val;
} systimer_conf_t;

/**
 * SYSTIMER_UNITn_OP_REG (0x0004 / 0x0008) — TRM 13.2 / 13.8 (access varies)
 *   Reset: 0x00000000
 *   update is write-trigger (WT) — write .val = 1u << 30, never .bits (RMW).
 *   value_valid is set by hardware once the counter value has been latched
 *   into UNITn_VALUE_LO/HI and reads back until the next update event.
 */
typedef union {
  struct {
    uint32_t reserved_0 : 29; /** [28:0] */
    /** [29] counter value latched into VALUE_LO/HI and readable (RO/SS) */
    uint32_t value_valid : 1;
    /** [30] write 1 to latch the live counter into VALUE_LO/HI (WT) */
    uint32_t update : 1;
    uint32_t reserved_31 : 1;
  } bits;
  uint32_t val;
} systimer_unit_op_t;

/**
 * High half of a 52-bit register — LOAD_HI / VALUE_HI / TARGET_HI /
 * REAL_TARGET_HI (TRM 13.3, 13.5, 13.14, 13.31, ...): [19:0] value,
 * [31:20] reserved. Reset: 0x00000000.
 */
typedef union {
  struct {
    /** [19:0] high 20 bits of the 52-bit value */
    uint32_t value : 20;
    uint32_t reserved_20 : 12;
  } bits;
  uint32_t val;
} systimer_hi_t;

/**
 * 52-bit register pair in HI-then-LO order — UNITn_LOAD (0x000C/0x0010),
 * TARGETx (0x001C/0x0020) and UNITn_VALUE (0x0040/0x0044).
 */
typedef struct {
  systimer_hi_t hi; /* high 20 bits */
  uint32_t lo;      /* low 32 bits */
} systimer_hi_lo_t;

/**
 * 52-bit register pair in LO-then-HI order — REAL_TARGETx (0x0074/0x0078).
 */
typedef struct {
  uint32_t lo;      /* low 32 bits */
  systimer_hi_t hi; /* high 20 bits */
} systimer_lo_hi_t;

/**
 * SYSTIMER_TARGETx_CONF_REG (0x0034 + 0x04*x) — TRM 13.16, 13.20, 13.24
 * alarm mode configuration (R/W). Reset: 0x00000000
 * (target mode, comparing against UNIT0, period 0).
 * Fields are plain R/W — RMW via .bits is safe here.
 */
typedef union {
  struct {
    /** [25:0] alarm period dt in ticks, period mode only (reset 0).
     *  Max SYSTIMER_PERIOD_MAX = 4.19 s at 16 MHz. */
    uint32_t period : 26;
    uint32_t reserved_26 : 4; /** [29:26] */
    /** [30] alarm mode (reset 0): 0 = target mode (one-shot alarm at t),
     *  1 = period mode (alarm at start + n*dt) */
    uint32_t period_mode : 1;
    /** [31] counter to compare against (reset 0): 0 = UNIT0, 1 = UNIT1 */
    uint32_t timer_unit_sel : 1;
  } bits;
  uint32_t val;
} systimer_target_conf_t;

/**
 * SYSTIMER_INT_{ENA,RAW,CLR,ST}_REG (0x0064/0x0068/0x006C/0x0070)
 * — TRM 13.26-13.29. Same three bits in all four registers; access differs:
 * int_ena R/W, int_raw R/WTC/SS, int_clr WT (write 1 to clear — use .val),
 * int_st RO. Reset: 0x00000000.
 */
typedef union {
  struct {
    /** COMP0 alarm interrupt SYSTIMER_TARGET0_INT */
    uint32_t target0 : 1;
    /** COMP1 alarm interrupt SYSTIMER_TARGET1_INT */
    uint32_t target1 : 1;
    /** COMP2 alarm interrupt SYSTIMER_TARGET2_INT */
    uint32_t target2 : 1;
    uint32_t reserved_3 : 29;
  } bits;
  uint32_t val;
} systimer_int_t;

/**
 * ===========================================================================
 * Device map
 * ===========================================================================
 */

/**
 * SYSTIMER register block — 0x0000-0x00FF at SYSTIMER_BASE (TRM 13.6).
 *   volatile applies to the whole block: every access through this pointer
 *   is a volatile (uncached) access, as required for MMIO.
 */
typedef volatile struct {
  /** 0x0000 SYSTIMER_CONF_REG — TRM 13.1, clock and enable configuration */
  systimer_conf_t conf;
  /** 0x0004/0x0008 SYSTIMER_UNITn_OP_REG — TRM 13.2/13.8: update trigger
   *  (bit 30, WT) and value-valid flag (bit 29) */
  systimer_unit_op_t unit_op[2];

  /** 0x000C-0x001B SYSTIMER_UNITn_LOAD_{HI,LO}_REG — TRM 13.3/13.4,
   *  13.9/13.10: preload value; commit it with unit_load_trig[] */
  systimer_hi_lo_t unit_load[2];

  /** 0x001C-0x0033 SYSTIMER_TARGETx_{HI,LO}_REG — TRM 13.14/13.15,
   *  13.18/13.19, 13.22/13.23: alarm value for target mode; commit with
   *  comp_load[] */
  systimer_hi_lo_t target[3];

  /** 0x0034-0x003F SYSTIMER_TARGETx_CONF_REG — TRM 13.16, 13.20, 13.24: alarm
   *  mode, source counter and 26-bit period; commit the period with
   *  comp_load[] */
  systimer_target_conf_t target_conf[3];

  /** 0x0040-0x004F SYSTIMER_UNITn_VALUE_{HI,LO}_REG — TRM 13.5/13.6,
   *  13.11/13.12: latched count value (RO); refresh via unit_op[].update */
  systimer_hi_lo_t unit_value[2];

  /** 0x0050/0x0054/0x0058 SYSTIMER_COMPx_LOAD_REG — TRM 13.17, 13.21, 13.25
   *  (WT): write 1 to latch TARGETx/TARGETx_CONF into COMPx */
  uint32_t comp_load[3];

  /** 0x005C/0x0060 SYSTIMER_UNITn_LOAD_REG — TRM 13.7, 13.13 (WT): write 1 to
   *  load unit_load[] into the counter immediately */
  uint32_t unit_load_trig[2];

  /** 0x0064 SYSTIMER_INT_ENA_REG — TRM 13.26, interrupt enable (R/W) */
  systimer_int_t int_ena;
  /** 0x0068 SYSTIMER_INT_RAW_REG — TRM 13.27, raw interrupt status */
  systimer_int_t int_raw;
  /** 0x006C SYSTIMER_INT_CLR_REG — TRM 13.28, interrupt clear (WT, write 1 to
   *  clear): SYSTIMER->int_clr.val = 1u << 0; */
  systimer_int_t int_clr;
  /** 0x0070 SYSTIMER_INT_ST_REG — TRM 13.29, masked status (RO) */
  systimer_int_t int_st;

  /** 0x0074-0x008B SYSTIMER_REAL_TARGETx_{LO,HI}_REG — TRM 13.30-13.35 (RO):
   *  the alarm value actually loaded into COMPx */
  systimer_lo_hi_t real_target[3];

  /** 0x008C-0x00FB reserved */
  uint32_t reserved_8c[28];

  /** 0x00FC SYSTIMER_DATE_REG — TRM 13.36, version register
   *  (reset 0x0220_1073) */
  uint32_t date;
} systimer_dev_t;

/* Layout guards — pinned to the TRM 13.6 register summary */
_Static_assert(sizeof(systimer_hi_t) == 4, "hi-half register must be 4 bytes");
_Static_assert(sizeof(systimer_hi_lo_t) == 8, "HI/LO pair must be 8 bytes");
_Static_assert(sizeof(systimer_lo_hi_t) == 8, "LO/HI pair must be 8 bytes");
_Static_assert(sizeof(systimer_dev_t) == 0x100,
               "SYSTIMER map must span 0x0000-0x00FF");
_Static_assert(offsetof(systimer_dev_t, unit_op) == 0x0004,
               "UNITn_OP at 0x0004");
_Static_assert(offsetof(systimer_dev_t, unit_load) == 0x000C,
               "UNITn_LOAD at 0x000C");
_Static_assert(offsetof(systimer_dev_t, target) == 0x001C,
               "TARGETx at 0x001C");
_Static_assert(offsetof(systimer_dev_t, target_conf) == 0x0034,
               "TARGETx_CONF at 0x0034");
_Static_assert(offsetof(systimer_dev_t, unit_value) == 0x0040,
               "UNITn_VALUE at 0x0040");
_Static_assert(offsetof(systimer_dev_t, comp_load) == 0x0050,
               "COMPx_LOAD at 0x0050");
_Static_assert(offsetof(systimer_dev_t, unit_load_trig) == 0x005C,
               "UNITn_LOAD trigger at 0x005C");
_Static_assert(offsetof(systimer_dev_t, int_ena) == 0x0064,
               "INT_ENA at 0x0064");
_Static_assert(offsetof(systimer_dev_t, int_raw) == 0x0068,
               "INT_RAW at 0x0068");
_Static_assert(offsetof(systimer_dev_t, int_clr) == 0x006C,
               "INT_CLR at 0x006C");
_Static_assert(offsetof(systimer_dev_t, int_st) == 0x0070,
               "INT_ST at 0x0070");
_Static_assert(offsetof(systimer_dev_t, real_target) == 0x0074,
               "REAL_TARGETx at 0x0074");
_Static_assert(offsetof(systimer_dev_t, date) == 0x00FC, "DATE at 0x00FC");

/* The indexed offset macros must agree with the struct layout */
_Static_assert(SYSTIMER_UNITn_OP_REG(1) == 0x0008, "UNIT1_OP at 0x0008");
_Static_assert(SYSTIMER_UNITn_LOAD_LO_REG(1) == 0x0018,
               "UNIT1_LOAD_LO at 0x0018");
_Static_assert(SYSTIMER_TARGETx_HI_REG(2) == 0x002C, "TARGET2_HI at 0x002C");
_Static_assert(SYSTIMER_TARGETx_CONF_REG(2) == 0x003C,
               "TARGET2_CONF at 0x003C");
_Static_assert(SYSTIMER_COMPx_LOAD_REG(2) == 0x0058, "COMP2_LOAD at 0x0058");
_Static_assert(SYSTIMER_REAL_TARGETx_HI_REG(2) == 0x0088,
               "REAL_TARGET2_HI at 0x0088");

/**
 * Peripheral instance
 */
#define SYSTIMER ((systimer_dev_t *)SYSTIMER_BASE)

/**
 * ===========================================================================
 * Clock and reset helpers — TRM 13.3, PCR registers 8.20/8.21
 *   Two enable gates live outside the register block:
 *   - PCR_SYSTIMER_CONF_REG: SYSTIMER_CLK_EN (APB clock for register access)
 *     and SYSTIMER_RST_EN (module reset)
 *   - PCR_SYSTIMER_FUNC_CLK_CONF_REG: SYSTIMER_FUNC_CLK_EN and _SEL, the
 *     counter clock source (0: XTAL_CLK, 1: RC_FAST_CLK)
 *   Both registers hold only these two fields, so plain word writes are used
 *   (no RMW, nothing else to preserve).
 * ===========================================================================
 */

/** Enable the APB and function clocks and leave reset. `func_clk_sel` is
 *  SYSTIMER_CLK_SEL_XTAL (default 16 MHz counter clock) or
 *  SYSTIMER_CLK_SEL_RCFAST. Call before touching any other register. */
static inline void systimer_clk_enable(uint32_t func_clk_sel) {
  *SYSTIMER_PCR_REG(SYSTIMER_PCR_CONF_REG) = 1u << 0; /* CLK_EN=1, RST_EN=0 */
  *SYSTIMER_PCR_REG(SYSTIMER_PCR_FUNC_CLK_CONF_REG) =
      (1u << 22) | ((func_clk_sel & 1u) << 20); /* FUNC_CLK_EN=1, SEL */
}

/** Gate both clocks again (register access will stall afterwards). */
static inline void systimer_clk_disable(void) {
  *SYSTIMER_PCR_REG(SYSTIMER_PCR_FUNC_CLK_CONF_REG) = 0;
  *SYSTIMER_PCR_REG(SYSTIMER_PCR_CONF_REG) = 0;
}

/** Pulse the module reset (PCR_SYSTIMER_RST_EN) — every register returns to
 *  its reset value, the counters restart at their reset value. */
static inline void systimer_reset(void) {
  *SYSTIMER_PCR_REG(SYSTIMER_PCR_CONF_REG) = 1u << 1; /* assert reset */
  *SYSTIMER_PCR_REG(SYSTIMER_PCR_CONF_REG) = 0;       /* release */
}

/** Keep the register clock running instead of gating it during idle
 *  (SYSTIMER_CONF_REG bit 31). Marginally faster register access. */
static inline void systimer_reg_clk_always_on(void) {
  SYSTIMER->conf.bits.clk_en = 1;
}

/**
 * ===========================================================================
 * Counter helpers — UNIT0/UNIT1 (TRM 13.4.1, 13.5.1)
 * ===========================================================================
 */

/** Start/stop counting on UNITn. While stopped the count value is frozen. */
static inline void systimer_unit_enable(uint32_t unit) {
  if (unit >= SYSTIMER_UNITS) return;
  SYSTIMER->conf.val |= 1u << (30u - unit); /* unit0 = bit30, unit1 = bit29 */
}

static inline void systimer_unit_disable(uint32_t unit) {
  if (unit >= SYSTIMER_UNITS) return;
  SYSTIMER->conf.val &= ~(1u << (30u - unit));
}

/** Freeze UNITn while the CPU is stalled (on-chip debugging) and let it
 *  resume afterwards — TRM 13.4.1, Table 13.4-1.
 *  `core`: 0 = CORE0 stall, 1 = CORE1 stall. */
static inline void systimer_unit_stall_on_cpu_stall(uint32_t unit,
                                                    uint32_t core, int enable) {
  if (unit >= SYSTIMER_UNITS || core > 1) return;
  uint32_t bit = 1u << (28u - 2u * unit - core);
  if (enable) {
    SYSTIMER->conf.val |= bit;
  } else {
    SYSTIMER->conf.val &= ~bit;
  }
}

/** Preload UNITn with `value` (52-bit) and take it over immediately:
 *  write UNITn_LOAD_LO/HI, then set the UNITn_LOAD trigger (TRM 13.4.1,
 *  13.5.4). The counter continues counting up from the new value. */
static inline void systimer_unit_load(uint32_t unit, uint64_t value) {
  if (unit >= SYSTIMER_UNITS) return;
  SYSTIMER->unit_load[unit].lo = (uint32_t)value;
  SYSTIMER->unit_load[unit].hi.val = (uint32_t)((value >> 32) & 0xFFFFFu);
  SYSTIMER->unit_load_trig[unit] = 1u; /* WT — plain write, no RMW */
}

/** Read the current 52-bit count of UNITn (TRM 13.5.1): latch it with
 *  UNITn_UPDATE, wait until UNITn_VALUE_VALID, then read both halves.
 *  Mask interrupts while latching and reading the shared snapshot.
 *  Requires UNITn enabled (work_en) and the clocks enabled — the valid flag
 *  is raised by the APB/CNT_CLK synchronization, so this call can otherwise
 *  spin forever. */
static inline uint64_t systimer_unit_read(uint32_t unit) {
  if (unit >= SYSTIMER_UNITS) return 0;

  bool enabled = interrupt_global_save_disable();
  SYSTIMER->unit_op[unit].val = 1u << 30; /* UPDATE (WT) */
  while (!(SYSTIMER->unit_op[unit].val & (1u << 29))) {
    /* VALUE_VALID — synchronization to the APB domain finished */
  }
  uint32_t hi = SYSTIMER->unit_value[unit].hi.val;
  uint32_t lo = SYSTIMER->unit_value[unit].lo;
  interrupt_global_restore(enabled);

  return SYSTIMER_VALUE(hi, lo);
}

/** Current 52-bit time in ticks (16 MHz), read from UNIT0 — the counter a
 *  scheduler tick normally runs on. */
static inline uint64_t systimer_now(void) { return systimer_unit_read(0); }

/** Current time as microseconds / milliseconds since the counter was loaded */
static inline uint64_t systimer_now_us(void) {
  return systimer_ticks_to_us(systimer_now());
}

static inline uint64_t systimer_now_ms(void) {
  return systimer_ticks_to_ms(systimer_now());
}

/**
 * ===========================================================================
 * Comparator (alarm) helpers — COMP0/COMP1/COMP2 (TRM 13.4.2, 13.5.2/13.5.3)
 *
 * Target mode (one-shot): alarm value t, fires once when the count reaches t,
 * or immediately when t is already in the past by less than 2^51-1 ticks.
 * Period mode (repeating): period dt, fires at start + n*dt.
 * ===========================================================================
 */

/** Pick the counter COMPx compares against: 0 = UNIT0, 1 = UNIT1 (TRM 13.5.2
 *  step 1). Safe to RMW — the field is plain R/W. */
static inline void systimer_target_select_unit(uint32_t x, uint32_t unit) {
  if (x >= SYSTIMER_TARGETS || unit >= SYSTIMER_UNITS) return;
  SYSTIMER->target_conf[x].bits.timer_unit_sel = unit & 1u;
}

/** Select the alarm mode: 0 = target (one-shot), 1 = period (TRM 13.5.2 step
 *  3 / 13.5.3 step 4 — clear then set to switch into period mode). */
static inline void systimer_target_set_period_mode(uint32_t x,
                                                   int period_mode) {
  if (x >= SYSTIMER_TARGETS) return;
  if (period_mode) {
    /* TRM 13.5.3 step 4: clear and then set the mode bit to (re)arm it */
    SYSTIMER->target_conf[x].bits.period_mode = 0;
    SYSTIMER->target_conf[x].bits.period_mode = 1;
  } else {
    SYSTIMER->target_conf[x].bits.period_mode = 0;
  }
}

/** Load the target-mode alarm value `value` (52-bit) into COMPx: write
 *  TARGETx_LO/HI, then set the COMPx_LOAD trigger (TRM 13.5.2 steps 4-5). */
static inline void systimer_target_set_alarm(uint32_t x, uint64_t value) {
  if (x >= SYSTIMER_TARGETS) return;
  SYSTIMER->target[x].lo = (uint32_t)value;
  SYSTIMER->target[x].hi.val = (uint32_t)((value >> 32) & 0xFFFFFu);
  SYSTIMER->comp_load[x] = 1u; /* WT — plain write, no RMW */
}

/** Load the period-mode alarm period `ticks` (26-bit) into COMPx: write
 *  TARGETx_PERIOD, then set COMPx_LOAD (TRM 13.5.3 steps 2-3).
 *  Values wider than 26 bits are masked — at 16 MHz that is
 *  SYSTIMER_PERIOD_MAX ticks = 4.19 s per period. */
static inline void systimer_target_set_period(uint32_t x, uint32_t ticks) {
  if (x >= SYSTIMER_TARGETS) return;
  SYSTIMER->target_conf[x].bits.period = ticks & SYSTIMER_PERIOD_MAX;
  SYSTIMER->comp_load[x] = 1u; /* WT — plain write, no RMW */
}

/** Start/stop COMPx comparing (SYSTIMER_CONF_REG TARGETx_WORK_EN, TRM 13.5.2
 *  step 6). The alarm value/period must already be loaded. */
static inline void systimer_target_enable(uint32_t x) {
  if (x >= SYSTIMER_TARGETS) return;
  SYSTIMER->conf.val |= 1u << (24u - x); /* target0 = bit24, 1 = 23, 2 = 22 */
}

static inline void systimer_target_disable(uint32_t x) {
  if (x >= SYSTIMER_TARGETS) return;
  SYSTIMER->conf.val &= ~(1u << (24u - x));
}

/** Read the comparator's TARGETx_WORK_EN bit. */
static inline bool systimer_target_enabled(uint32_t x) {
  return x < SYSTIMER_TARGETS && (SYSTIMER->conf.val & (1u << (24u - x))) != 0;
}

/** The alarm value actually loaded into COMPx (52-bit, RO) — read it to
 *  check what the hardware will fire on (TRM 13.4.2). */
static inline uint64_t systimer_target_real(uint32_t x) {
  if (x >= SYSTIMER_TARGETS) return 0;
  return SYSTIMER_VALUE(SYSTIMER->real_target[x].hi.val,
                        SYSTIMER->real_target[x].lo);
}

/** One-shot alarm on COMPx at absolute tick `alarm_at` of `unit`
 *  (TRM 13.5.2 sequence). Interrupt: systimer_int_enable(SYSTIMER_INT_TARGETx).
 *  If `alarm_at` is already in the past the alarm fires immediately. */
static inline void systimer_target_oneshot(uint32_t x, uint32_t unit,
                                           uint64_t alarm_at) {
  if (x >= SYSTIMER_TARGETS || unit >= SYSTIMER_UNITS) return;
  systimer_target_select_unit(x, unit);
  systimer_target_set_period_mode(x, 0); /* target mode */
  systimer_target_set_alarm(x, alarm_at);
  systimer_target_enable(x);
}

/** One-shot alarm `ticks` from now: reads the current count of `unit` first. */
static inline void systimer_target_oneshot_in(uint32_t x, uint32_t unit,
                                              uint64_t ticks) {
  if (x >= SYSTIMER_TARGETS || unit >= SYSTIMER_UNITS) return;
  systimer_target_oneshot(x, unit, systimer_unit_read(unit) + ticks);
}

/** Repeating alarm every `period_ticks` on COMPx, counted from `unit`
 *  (TRM 13.5.3 sequence): load the period, sync it, switch the mode, run. */
static inline void systimer_target_periodic(uint32_t x, uint32_t unit,
                                            uint32_t period_ticks) {
  if (x >= SYSTIMER_TARGETS || unit >= SYSTIMER_UNITS) return;
  systimer_target_select_unit(x, unit);
  systimer_target_set_period(x, period_ticks); /* steps 2-3 */
  systimer_target_set_period_mode(x, 1);       /* step 4 */
  systimer_target_enable(x);                   /* step 5 */
}

/**
 * ===========================================================================
 * Interrupt helpers — SYSTIMER_TARGETx_INT (TRM 13.4.5, 13.26-13.29)
 *   Masks are SYSTIMER_INT_TARGET0/1/2 or a bitwise-or of them.
 *   Route the signal to a CPU interrupt through the interrupt matrix first
 *   (SYSTIMER_TARGET_INTR_MAP_REG above).
 * ===========================================================================
 */

static inline void systimer_int_enable(uint32_t mask) {
  SYSTIMER->int_ena.val |= mask & SYSTIMER_INT_ALL; /* R/W — RMW is fine */
}

static inline void systimer_int_disable(uint32_t mask) {
  SYSTIMER->int_ena.val &= ~(mask & SYSTIMER_INT_ALL);
}

/** Clear pending alarm interrupt(s) — write-trigger register, so a plain
 *  word write of the mask (no `.bits` RMW). */
static inline void systimer_int_clear(uint32_t mask) {
  SYSTIMER->int_clr.val = mask & SYSTIMER_INT_ALL;
}

/** Raw (unmasked) alarm interrupt status */
static inline uint32_t systimer_int_raw(void) {
  return SYSTIMER->int_raw.val & SYSTIMER_INT_ALL;
}

/** Masked alarm interrupt status = raw AND enable (read this in the ISR) */
static inline uint32_t systimer_int_status(void) {
  return SYSTIMER->int_st.val & SYSTIMER_INT_ALL;
}

/**
 * ===========================================================================
 * Bring-up
 * ===========================================================================
 */

/** Full start-up: clocks on, module out of reset, register clock ungated,
 *  UNIT0 counting from 0, all comparators off. COMPx is left disabled until
 *  systimer_target_oneshot()/systimer_target_periodic() arms it. */
static inline void systimer_init(void) {
  systimer_reset(); /* all registers back to their reset values */
  systimer_clk_enable(SYSTIMER_CLK_SEL_XTAL);
  systimer_reg_clk_always_on();
  systimer_unit_enable(0);
  systimer_unit_load(0, 0);
}
