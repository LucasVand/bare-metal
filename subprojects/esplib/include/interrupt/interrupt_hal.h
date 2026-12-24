/**
 * @file interrupt_hal.h
 * @brief HP peripheral routing and local RISC-V interrupt controls.
 *
 * The matrix maps a source number to a CPU line. Lines 1, 2, 5, 6 and 8
 * through 31 accept external interrupts. Lines 0, 3, 4 and 7 belong to local
 * software and timer interrupts. The scheduler reserves line 1. Numeric checks
 * alone do not exclude reserved sources or local lines.
 *
 * Mask delivery locally before changing a route. Install the trap table, clear
 * stale events at the device, choose a trigger and priority, route the source
 * and enable the line before restoring interrupt state. Shared lines require
 * checking each source. Acknowledge level sources at the peripheral.
 *
 * PLIC_MX describes the register view used by this HAL. Its offsets differ
 * from the INTPRI bank in hp_hal.h. The machine CSR helpers always affect the
 * executing core. All operations take constant time.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** Base address of the HP peripheral interrupt matrix. */
#define INTMTX_BASE 0x60010000u
/**
 * Machine interrupt controller base used by the HAL. The separate INTPRI
 * layout cannot be substituted here.
 */
#define PLIC_MX_BASE 0x20001000u

/**
 * Number of matrix slots including reserved positions. Valid indices span 0
 * through 76.
 */
#define INTMTX_SOURCE_COUNT 77u
/** Width of the CPU line bitmaps, including local interrupt positions. */
#define INTERRUPT_LINE_COUNT 32u
/** Write zero to a matrix mapping to disconnect the peripheral. */
#define INTERRUPT_LINE_DISABLED 0u
/** Highest external priority. Valid priorities start at 1. */
#define INTERRUPT_PRIORITY_MAX 15u
/**
 * Required byte alignment of the vector base. Vectored interrupts enter at
 * base plus four times the interrupt number.
 */
#define INTERRUPT_VECTOR_ALIGNMENT 256u

/**
 * Byte offset of the routing word for source 0 through 76. Bits 4 through 0
 * select the line.
 */
#define INTMTX_SOURCE_MAP_REG(source) (0x000u + 4u * (source))
/**
 * Byte offset for status word 0, 1 or 2. For source s, use word s / 32 and bit
 * s modulo 32.
 */
#define INTMTX_STATUS_REG(word) (0x134u + 4u * (word))
/**
 * HAL clock gate offset. The gate behavior at this location is unspecified.
 */
#define INTMTX_CLOCK_GATE_REG 0x140u
/** Byte offset of the matrix revision word. */
#define INTMTX_DATE_REG 0x7FCu

/**
 * Offset of the line enable bitmap. Set bit n to unmask line n in the
 * controller.
 */
#define PLIC_MX_ENABLE_REG 0x000u
/** Offset of the trigger bitmap. Clear selects level and set selects edge. */
#define PLIC_MX_TYPE_REG 0x004u
/**
 * Offset of the edge acknowledgement word. Pulse the selected bit high then
 * low.
 */
#define PLIC_MX_CLEAR_REG 0x008u
/** Offset of the read-only pending line bitmap. */
#define PLIC_MX_PENDING_REG 0x00Cu
/**
 * Byte offset of the four-bit priority for a line index from 0 through 31.
 * Local lines have fixed priorities.
 */
#define PLIC_MX_PRIORITY_REG(line) (0x010u + 4u * (line))
/** Byte offset of the minimum priority admitted for external interrupts. */
#define PLIC_MX_THRESHOLD_REG 0x090u

/**
 * HP matrix source indices. Reserved positions retain numeric continuity. LP
 * workers reuse selected names to identify devices on their shared vector.
 */
typedef enum {
  /** Reserved matrix slot 0. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_WIFI_MAC = 0,
  /** Reserved matrix slot 1. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_WIFI_MAC_NMI,
  /** Reserved matrix slot 2. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_WIFI_PWR,
  /** Reserved matrix slot 3. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_WIFI_BB,
  /** Reserved matrix slot 4. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_BT_MAC,
  /** Reserved matrix slot 5. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_BT_BB,
  /** Reserved matrix slot 6. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_BT_BB_NMI,
  /** Reserved matrix slot 7. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_LP_TIMER,
  /** Reserved matrix slot 8. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_COEX,
  /** Reserved matrix slot 9. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_BLE_TIMER,
  /** Reserved matrix slot 10. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_BLE_SEC,
  /** Reserved matrix slot 11. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_I2C_MASTER,
  /** Reserved matrix slot 12. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_ZB_MAC,
  /** Power management unit. Matrix source 13, status word 0 bit 13. */
  INTERRUPT_SOURCE_PMU = 13,
  /** eFuse controller. Matrix source 14, status word 0 bit 14. */
  INTERRUPT_SOURCE_EFUSE,
  /** RTC timer in the LP domain. Matrix source 15, status word 0 bit 15. */
  INTERRUPT_SOURCE_LP_RTC_TIMER,
  /** LP UART. Matrix source 16, status word 0 bit 16. */
  INTERRUPT_SOURCE_LP_UART,
  /** LP I2C. Matrix source 17, status word 0 bit 17. */
  INTERRUPT_SOURCE_LP_I2C,
  /** LP watchdog. Matrix source 18, status word 0 bit 18. */
  INTERRUPT_SOURCE_LP_WDT,
  /** LP peripheral bus timeout. Matrix source 19, status word 0 bit 19. */
  INTERRUPT_SOURCE_LP_PERI_TIMEOUT,
  /**
   * LP access permission monitor master 0. Matrix source 20, status word 0 bit
   * 20.
   */
  INTERRUPT_SOURCE_LP_APM_M0,
  /**
   * LP access permission monitor master 1. Matrix source 21, status word 0 bit
   * 21.
   */
  INTERRUPT_SOURCE_LP_APM_M1,
  /**
   * CPU software interrupt input 0. Matrix source 22, status word 0 bit 22.
   */
  INTERRUPT_SOURCE_FROM_CPU0 = 22,
  /**
   * CPU software interrupt input 1. Matrix source 23, status word 0 bit 23.
   */
  INTERRUPT_SOURCE_FROM_CPU1,
  /**
   * CPU software interrupt input 2. Matrix source 24, status word 0 bit 24.
   */
  INTERRUPT_SOURCE_FROM_CPU2,
  /**
   * CPU software interrupt input 3. Matrix source 25, status word 0 bit 25.
   */
  INTERRUPT_SOURCE_FROM_CPU3,
  /** Debug assistant. Matrix source 26, status word 0 bit 26. */
  INTERRUPT_SOURCE_ASSIST_DEBUG,
  /** Processor trace. Matrix source 27, status word 0 bit 27. */
  INTERRUPT_SOURCE_TRACE,
  /** Reserved matrix slot 28. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_CACHE,
  /** CPU peripheral bus timeout. Matrix source 29, status word 0 bit 29. */
  INTERRUPT_SOURCE_CPU_PERI_TIMEOUT,
  /** Regular digital GPIO. Matrix source 30, status word 0 bit 30. */
  INTERRUPT_SOURCE_GPIO = 30,
  /** Reserved matrix slot 31. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_GPIO_NMI,
  /** Reserved matrix slot 32. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_PAU,
  /** HP peripheral bus timeout. Matrix source 33, status word 1 bit 1. */
  INTERRUPT_SOURCE_HP_PERI_TIMEOUT,
  /** Reserved matrix slot 34. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_MODEM_PERI_TIMEOUT,
  /**
   * HP access permission monitor master 0. Matrix source 35, status word 1 bit
   * 3.
   */
  INTERRUPT_SOURCE_HP_APM_M0,
  /**
   * HP access permission monitor master 1. Matrix source 36, status word 1 bit
   * 4.
   */
  INTERRUPT_SOURCE_HP_APM_M1,
  /**
   * HP access permission monitor master 2. Matrix source 37, status word 1 bit
   * 5.
   */
  INTERRUPT_SOURCE_HP_APM_M2,
  /**
   * HP access permission monitor master 3. Matrix source 38, status word 1 bit
   * 6.
   */
  INTERRUPT_SOURCE_HP_APM_M3,
  /** LP access permission monitor 0. Matrix source 39, status word 1 bit 7. */
  INTERRUPT_SOURCE_LP_APM0,
  /** Memory SPI. Matrix source 40, status word 1 bit 8. */
  INTERRUPT_SOURCE_MSPI = 40,
  /** I2S. Matrix source 41, status word 1 bit 9. */
  INTERRUPT_SOURCE_I2S0,
  /** UART host controller. Matrix source 42, status word 1 bit 10. */
  INTERRUPT_SOURCE_UHCI0,
  /** UART0. Matrix source 43, status word 1 bit 11. */
  INTERRUPT_SOURCE_UART0 = 43,
  /** UART1. Matrix source 44, status word 1 bit 12. */
  INTERRUPT_SOURCE_UART1,
  /** LED PWM. Matrix source 45, status word 1 bit 13. */
  INTERRUPT_SOURCE_LEDC,
  /** TWAI0. Matrix source 46, status word 1 bit 14. */
  INTERRUPT_SOURCE_TWAI0,
  /** TWAI1. Matrix source 47, status word 1 bit 15. */
  INTERRUPT_SOURCE_TWAI1,
  /** USB Serial/JTAG. Matrix source 48, status word 1 bit 16. */
  INTERRUPT_SOURCE_USB_SERIAL_JTAG,
  /** Remote control peripheral. Matrix source 49, status word 1 bit 17. */
  INTERRUPT_SOURCE_RMT,
  /** I2C controller 0. Matrix source 50, status word 1 bit 18. */
  INTERRUPT_SOURCE_I2C_EXT0,
  /** Timer group 0 timer 0. Matrix source 51, status word 1 bit 19. */
  INTERRUPT_SOURCE_TG0_T0 = 51,
  /** Reserved matrix slot 52. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_TG0_T1,
  /** Timer group 0 watchdog. Matrix source 53, status word 1 bit 21. */
  INTERRUPT_SOURCE_TG0_WDT,
  /** Timer group 1 timer 0. Matrix source 54, status word 1 bit 22. */
  INTERRUPT_SOURCE_TG1_T0,
  /** Reserved matrix slot 55. No supported peripheral route is defined. */
  INTERRUPT_SOURCE_TG1_T1,
  /** Timer group 1 watchdog. Matrix source 56, status word 1 bit 24. */
  INTERRUPT_SOURCE_TG1_WDT,
  /**
   * System timer target 0. Matrix source 57, status word 1 bit 25. Reserved by
   * the HP scheduler.
   */
  INTERRUPT_SOURCE_SYSTIMER_TARGET0 = 57,
  /** System timer target 1. Matrix source 58, status word 1 bit 26. */
  INTERRUPT_SOURCE_SYSTIMER_TARGET1,
  /** System timer target 2. Matrix source 59, status word 1 bit 27. */
  INTERRUPT_SOURCE_SYSTIMER_TARGET2,
  /** APB ADC. Matrix source 60, status word 1 bit 28. */
  INTERRUPT_SOURCE_APB_ADC = 60,
  /** Motor control PWM. Matrix source 61, status word 1 bit 29. */
  INTERRUPT_SOURCE_MCPWM0,
  /** Pulse counter. Matrix source 62, status word 1 bit 30. */
  INTERRUPT_SOURCE_PCNT,
  /** Parallel IO. Matrix source 63, status word 1 bit 31. */
  INTERRUPT_SOURCE_PARL_IO,
  /** SLC0. Matrix source 64, status word 2 bit 0. */
  INTERRUPT_SOURCE_SLC0,
  /** SLC1. Matrix source 65, status word 2 bit 1. */
  INTERRUPT_SOURCE_SLC1,
  /** GDMA receive channel 0. Matrix source 66, status word 2 bit 2. */
  INTERRUPT_SOURCE_DMA_IN_CH0,
  /** GDMA receive channel 1. Matrix source 67, status word 2 bit 3. */
  INTERRUPT_SOURCE_DMA_IN_CH1,
  /** GDMA receive channel 2. Matrix source 68, status word 2 bit 4. */
  INTERRUPT_SOURCE_DMA_IN_CH2,
  /** GDMA transmit channel 0. Matrix source 69, status word 2 bit 5. */
  INTERRUPT_SOURCE_DMA_OUT_CH0,
  /** GDMA transmit channel 1. Matrix source 70, status word 2 bit 6. */
  INTERRUPT_SOURCE_DMA_OUT_CH1,
  /** GDMA transmit channel 2. Matrix source 71, status word 2 bit 7. */
  INTERRUPT_SOURCE_DMA_OUT_CH2,
  /** General-purpose SPI2. Matrix source 72, status word 2 bit 8. */
  INTERRUPT_SOURCE_GPSPI2,
  /** AES accelerator. Matrix source 73, status word 2 bit 9. */
  INTERRUPT_SOURCE_AES,
  /** SHA accelerator. Matrix source 74, status word 2 bit 10. */
  INTERRUPT_SOURCE_SHA,
  /** RSA accelerator. Matrix source 75, status word 2 bit 11. */
  INTERRUPT_SOURCE_RSA,
  /** ECC accelerator. Matrix source 76, status word 2 bit 12. */
  INTERRUPT_SOURCE_ECC,
} interrupt_source_t;

/** Controller trigger type for one external CPU line. */
typedef enum {
  /** Active while the source is asserted. Clear the peripheral condition. */
  INTERRUPT_LEVEL = 0,
  /**
   * Latch the transition. Pulse the controller clear bit after claiming the
   * interrupt.
   */
  INTERRUPT_EDGE = 1,
} interrupt_trigger_t;

/** HP peripheral matrix layout. Array indices are source numbers. */
typedef struct {
  /**
   * Bits 4 through 0 give the destination. Multiple sources may share a line.
   * Zero disconnects one source.
   */
  uint32_t source_map[INTMTX_SOURCE_COUNT];
  /**
   * Active-low source snapshots. A cleared bit indicates a triggered source
   * and a set bit indicates no trigger. Only bits 0 through 12 are valid in
   * word 2.
   */
  const uint32_t status[3];
  /**
   * Layout slot for register clock control. No gate encoding is specified
   * here.
   */
  uint32_t clock_gate;
  /** Address gap. Leave untouched. */
  uint32_t reserved[(INTMTX_DATE_REG - INTMTX_CLOCK_GATE_REG) / 4u - 1u];
  /** Matrix hardware revision field. */
  uint32_t date;
} interrupt_matrix_t;

/**
 * CPU line controls used for the machine interrupt path. Array indices are
 * line numbers.
 */
typedef struct {
  /**
   * One enable bit per line. Delivery also requires the appropriate CSR masks.
   */
  uint32_t enable;
  /** Per-line trigger bitmap. Zero selects level and one selects edge. */
  uint32_t type;
  /** Pulse a bit from 0 to 1 and back to 0 to clear a latched edge. */
  uint32_t clear;
  /** A set bit indicates a pending line. Pending state can outlast masking. */
  const uint32_t pending;
  /** Low four bits give the priority from 1 through 15, highest first. */
  uint32_t priority[INTERRUPT_LINE_COUNT];
  /** Low eight bits give the minimum eligible priority. Equality passes. */
  uint32_t threshold;
} interrupt_plic_mx_t;

_Static_assert(INTMTX_SOURCE_MAP_REG(INTERRUPT_SOURCE_SYSTIMER_TARGET0) ==
                   0x0E4u,
               "SYSTIMER TARGET0 route offset");
_Static_assert(INTERRUPT_SOURCE_ECC + 1 == INTMTX_SOURCE_COUNT,
               "INTMTX source count");
_Static_assert(offsetof(interrupt_matrix_t, status) == INTMTX_STATUS_REG(0),
               "INTMTX status offset");
_Static_assert(offsetof(interrupt_matrix_t, clock_gate) ==
                   INTMTX_CLOCK_GATE_REG,
               "INTMTX clock gate offset");
_Static_assert(offsetof(interrupt_matrix_t, date) == INTMTX_DATE_REG,
               "INTMTX date offset");
_Static_assert(offsetof(interrupt_plic_mx_t, enable) == PLIC_MX_ENABLE_REG,
               "PLIC enable offset");
_Static_assert(offsetof(interrupt_plic_mx_t, type) == PLIC_MX_TYPE_REG,
               "PLIC trigger type offset");
_Static_assert(offsetof(interrupt_plic_mx_t, clear) == PLIC_MX_CLEAR_REG,
               "PLIC edge clear offset");
_Static_assert(offsetof(interrupt_plic_mx_t, pending) == PLIC_MX_PENDING_REG,
               "PLIC pending offset");
_Static_assert(offsetof(interrupt_plic_mx_t, priority) ==
                   PLIC_MX_PRIORITY_REG(0),
               "PLIC priority offset");
_Static_assert(offsetof(interrupt_plic_mx_t, threshold) ==
                   PLIC_MX_THRESHOLD_REG,
               "PLIC threshold offset");

/** Volatile matrix view. Serialize routing changes with interrupt handling. */
#define INTMTX ((volatile interrupt_matrix_t *)(uintptr_t)INTMTX_BASE)
/** Volatile controller view used by the machine-mode line helpers. */
#define PLIC_MX ((volatile interrupt_plic_mx_t *)(uintptr_t)PLIC_MX_BASE)

/**
 * @brief Check the numeric line range only.
 * @param line CPU line index.
 * @return True for 1 through 31. This includes core-local positions 3, 4 and
 * 7.
 */
static inline bool interrupt_line_valid(uint32_t line) {
  return line > INTERRUPT_LINE_DISABLED && line < INTERRUPT_LINE_COUNT;
}

/**
 * @brief Replace one source mapping without enabling the line.
 * @param source Peripheral matrix index.
 * @param line External destination or INTERRUPT_LINE_DISABLED to disconnect.
 * @return False for an out-of-range index. Reserved entries are not rejected.
 */
static inline bool interrupt_matrix_route(uint32_t source, uint32_t line) {
  if (source >= INTMTX_SOURCE_COUNT || line >= INTERRUPT_LINE_COUNT) {
    return false;
  }
  INTMTX->source_map[source] = line;
  return true;
}

/**
 * @brief Read the destination of one source.
 * @param source Peripheral matrix index.
 * @return CPU line, or zero for a disconnected or out-of-range source.
 */
static inline uint32_t interrupt_matrix_get_route(uint32_t source) {
  if (source >= INTMTX_SOURCE_COUNT) return INTERRUPT_LINE_DISABLED;
  return INTMTX->source_map[source] & 0x1Fu;
}

/**
 * @brief Set trigger and priority without changing the line enable.
 * @param line External CPU line.
 * @param trigger Level or edge detection.
 * @param priority 1 through 15, larger values win.
 * @return False for a numeric range error or unknown trigger.
 */
static inline bool interrupt_line_configure(uint32_t line,
                                            interrupt_trigger_t trigger,
                                            uint32_t priority) {
  if (!interrupt_line_valid(line) || priority == 0 ||
      priority > INTERRUPT_PRIORITY_MAX) {
    return false;
  }

  uint32_t mask = 1u << line;
  if (trigger == INTERRUPT_LEVEL) {
    PLIC_MX->type &= ~mask;
  } else if (trigger == INTERRUPT_EDGE) {
    PLIC_MX->type |= mask;
  } else {
    return false;
  }
  PLIC_MX->priority[line] = priority;
  return true;
}

/**
 * @brief Filter external interrupts by priority. Local interrupts bypass this
 * control.
 * @param threshold Minimum admitted priority. Zero admits all enabled
 *     priorities. Values above 15 block all external priorities.
 */
static inline void interrupt_set_threshold(uint8_t threshold) {
  PLIC_MX->threshold = threshold;
}

/**
 * @brief Select machine handling, enable the controller bit and unmask the
 * line in mie. Global delivery is unchanged.
 * @param line External line. Zero and out-of-range values are ignored.
 */
static inline void interrupt_line_enable(uint32_t line) {
  if (!interrupt_line_valid(line)) return;
  uint32_t mask = 1u << line;
  __asm__ volatile("csrc mideleg, %0" :: "r"(mask) : "memory");
  PLIC_MX->enable |= mask;
  __asm__ volatile("csrs mie, %0" :: "r"(mask) : "memory");
}

/**
 * @brief Mask a machine line in mie and the controller. Existing routing and
 * peripheral status remain intact.
 * @param line External line. Zero and out-of-range values are ignored.
 */
static inline void interrupt_line_disable(uint32_t line) {
  if (!interrupt_line_valid(line)) return;
  uint32_t mask = 1u << line;
  __asm__ volatile("csrc mie, %0" :: "r"(mask) : "memory");
  PLIC_MX->enable &= ~mask;
}

/**
 * @brief Read the controller enable without inspecting global or CSR masks.
 * @param line CPU line index.
 * @return True for a numerically valid line with its enable bit set.
 */
static inline bool interrupt_line_enabled(uint32_t line) {
  return interrupt_line_valid(line) && (PLIC_MX->enable & (1u << line)) != 0;
}

/**
 * @brief Inspect the CPU pending bitmap without acknowledging the source.
 * @param line CPU line index.
 * @return True for a numerically valid line with a pending event.
 */
static inline bool interrupt_line_pending(uint32_t line) {
  return interrupt_line_valid(line) && (PLIC_MX->pending & (1u << line)) != 0;
}

/**
 * @brief Pulse the edge latch clear bit. Clear the device separately if
 * required.
 * @param line Edge-triggered line. Zero and out-of-range values are ignored.
 */
static inline void interrupt_line_ack_edge(uint32_t line) {
  if (!interrupt_line_valid(line)) return;
  uint32_t mask = 1u << line;
  PLIC_MX->clear |= mask;
  PLIC_MX->clear &= ~mask;
}

/**
 * @brief Install a machine vector table in vectored mode. Synchronous traps
 * enter at the base.
 * @param table Non-null executable table aligned to 256 bytes.
 * @return False if null or misaligned. On failure mtvec is unchanged.
 */
static inline bool interrupt_set_vector_table(const void *table) {
  uintptr_t base = (uintptr_t)table;
  if (base == 0 || (base & (INTERRUPT_VECTOR_ALIGNMENT - 1u)) != 0) {
    return false;
  }
  __asm__ volatile("csrw mtvec, %0" :: "r"(base | 1u) : "memory");
  return true;
}

/**
 * @brief Order earlier memory and device accesses, then set mstatus.MIE on
 * this core. Individual masks still apply.
 */
static inline void interrupt_global_enable(void) {
  __asm__ volatile("fence iorw, iorw\n\tcsrsi mstatus, 8" ::: "memory");
}

/**
 * @brief Clear mstatus.MIE locally. Other cores and peripheral status are
 * unaffected.
 */
static inline void interrupt_global_disable(void) {
  __asm__ volatile("csrci mstatus, 8" ::: "memory");
}

/**
 * @brief Atomically save and clear mstatus.MIE on this core.
 * @return Previous global enable bit. Restore each nested call in reverse
 * order.
 */
static inline bool interrupt_global_save_disable(void) {
  uint32_t status;
  __asm__ volatile("csrrci %0, mstatus, 8" : "=r"(status) :: "memory");
  return (status & (1u << 3)) != 0;
}

/**
 * @brief Restore the saved local interrupt state.
 * @param was_enabled Value from interrupt_global_save_disable(). False keeps
 *     interrupts masked.
 */
static inline void interrupt_global_restore(bool was_enabled) {
  if (was_enabled) {
    interrupt_global_enable();
  } else {
    interrupt_global_disable();
  }
}
