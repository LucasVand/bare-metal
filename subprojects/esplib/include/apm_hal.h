/**
 * @file apm_hal.h
 * @brief ESP32-C6 access permission controller controls for LP core access.
 *
 * At reset, the HP CPU runs in TEE mode and the LP CPU runs in REE2 mode.
 * The APM permission filters are enabled by default and reject REE accesses,
 * so the LP CPU cannot fetch instructions from LP SRAM or reach LP
 * peripherals until the filters are disabled or configured to allow REE2.
 * Call apm_hal_disable_filters() from HP before starting the LP core when the
 * application does not use APM region isolation.
 */
#pragma once

#include <stdint.h>

/**
 * APM function-control register at offset 0xC4 in the HP APM, LP APM0 and LP
 * APM banks. Each implemented low bit enables filtering for one access path.
 */
typedef union {
  uint32_t val;
  struct {
    /** [3:0] Filter enable for access paths M0 through M3. */
    uint32_t path_enable : 4;
    uint32_t reserved_4 : 28;
  } bits;
} ApmFuncCtrlReg;

/** HP APM bank base. */
#define APM_HP_BASE 0x60099000u
/** LP APM0 bank base. */
#define APM_LP0_BASE 0x60099800u
/** LP APM bank base. */
#define APM_LP_BASE 0x600b3800u
/** Function-control register offset within each APM bank. */
#define APM_FUNC_CTRL_OFFSET 0xc4u

/** HP APM function-control register; paths M0 through M3. */
#define APM_HP_FUNC_CTRL ((volatile ApmFuncCtrlReg *)(APM_HP_BASE + APM_FUNC_CTRL_OFFSET))
/** LP APM0 function-control register; path M0. */
#define APM_LP0_FUNC_CTRL ((volatile ApmFuncCtrlReg *)(APM_LP0_BASE + APM_FUNC_CTRL_OFFSET))
/** LP APM function-control register; paths M0 and M1. */
#define APM_LP_FUNC_CTRL ((volatile ApmFuncCtrlReg *)(APM_LP_BASE + APM_FUNC_CTRL_OFFSET))

/**
 * @brief Disable all HP and LP APM permission filters in constant time.
 *
 * Writes zero to the HP APM, LP APM0 and LP APM function-control registers.
 * HP must call this before starting the LP core so REE2 instruction fetches
 * and peripheral accesses are permitted. Do not call after another subsystem
 * has programmed APM regions for isolation, because this removes that
 * protection.
 */
static inline void apm_hal_disable_filters(void) {
  APM_HP_FUNC_CTRL->val = 0;
  APM_LP0_FUNC_CTRL->val = 0;
  APM_LP_FUNC_CTRL->val = 0;
}
