#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * ESP32-C6 HP CPU interrupts
 *
 * INTMTX routes a peripheral source to a CPU interrupt line (TRM §10.3).
 * The machine-mode PLIC controls the line's trigger type, priority and enable
 * bit (ESP-IDF esp32c6 plic_reg.h). The mie CSR unmasks individual lines and
 * mstatus.MIE enables interrupt delivery globally.
 *
 * Mask global interrupts while changing routes and CPU-line registers. Install
 * the trap vector table and set up the peripheral before enabling delivery.
 * Acknowledge level interrupts at the peripheral, e.g. in SYSTIMER_INT_CLR.
 */

#define INTMTX_BASE 0x60010000u
#define PLIC_MX_BASE 0x20001000u

#define INTMTX_SOURCE_COUNT 77u
#define INTERRUPT_LINE_COUNT 32u
#define INTERRUPT_LINE_DISABLED 0u
#define INTERRUPT_PRIORITY_MAX 15u
#define INTERRUPT_VECTOR_ALIGNMENT 256u

/** Register offsets relative to INTMTX_BASE. */
#define INTMTX_SOURCE_MAP_REG(source) (0x000u + 4u * (source))
#define INTMTX_STATUS_REG(word) (0x134u + 4u * (word))
#define INTMTX_CLOCK_GATE_REG 0x140u
#define INTMTX_DATE_REG 0x7FCu

/** Register offsets relative to PLIC_MX_BASE. */
#define PLIC_MX_ENABLE_REG 0x000u
#define PLIC_MX_TYPE_REG 0x004u
#define PLIC_MX_CLEAR_REG 0x008u
#define PLIC_MX_PENDING_REG 0x00Cu
#define PLIC_MX_PRIORITY_REG(line) (0x010u + 4u * (line))
#define PLIC_MX_THRESHOLD_REG 0x090u

/** Peripheral source IDs select matrix registers and status bits. */
typedef enum {
  INTERRUPT_SOURCE_WIFI_MAC = 0,
  INTERRUPT_SOURCE_WIFI_MAC_NMI,
  INTERRUPT_SOURCE_WIFI_PWR,
  INTERRUPT_SOURCE_WIFI_BB,
  INTERRUPT_SOURCE_BT_MAC,
  INTERRUPT_SOURCE_BT_BB,
  INTERRUPT_SOURCE_BT_BB_NMI,
  INTERRUPT_SOURCE_LP_TIMER,
  INTERRUPT_SOURCE_COEX,
  INTERRUPT_SOURCE_BLE_TIMER,
  INTERRUPT_SOURCE_BLE_SEC,
  INTERRUPT_SOURCE_I2C_MASTER,
  INTERRUPT_SOURCE_ZB_MAC,
  INTERRUPT_SOURCE_PMU = 13,
  INTERRUPT_SOURCE_EFUSE,
  INTERRUPT_SOURCE_LP_RTC_TIMER,
  INTERRUPT_SOURCE_LP_UART,
  INTERRUPT_SOURCE_LP_I2C,
  INTERRUPT_SOURCE_LP_WDT,
  INTERRUPT_SOURCE_LP_PERI_TIMEOUT,
  INTERRUPT_SOURCE_LP_APM_M0,
  INTERRUPT_SOURCE_LP_APM_M1,
  INTERRUPT_SOURCE_FROM_CPU0 = 22,
  INTERRUPT_SOURCE_FROM_CPU1,
  INTERRUPT_SOURCE_FROM_CPU2,
  INTERRUPT_SOURCE_FROM_CPU3,
  INTERRUPT_SOURCE_ASSIST_DEBUG,
  INTERRUPT_SOURCE_TRACE,
  INTERRUPT_SOURCE_CACHE,
  INTERRUPT_SOURCE_CPU_PERI_TIMEOUT,
  INTERRUPT_SOURCE_GPIO = 30,
  INTERRUPT_SOURCE_GPIO_NMI,
  INTERRUPT_SOURCE_PAU,
  INTERRUPT_SOURCE_HP_PERI_TIMEOUT,
  INTERRUPT_SOURCE_MODEM_PERI_TIMEOUT,
  INTERRUPT_SOURCE_HP_APM_M0,
  INTERRUPT_SOURCE_HP_APM_M1,
  INTERRUPT_SOURCE_HP_APM_M2,
  INTERRUPT_SOURCE_HP_APM_M3,
  INTERRUPT_SOURCE_LP_APM0,
  INTERRUPT_SOURCE_MSPI = 40,
  INTERRUPT_SOURCE_I2S0,
  INTERRUPT_SOURCE_UHCI0,
  INTERRUPT_SOURCE_UART0 = 43,
  INTERRUPT_SOURCE_UART1,
  INTERRUPT_SOURCE_LEDC,
  INTERRUPT_SOURCE_TWAI0,
  INTERRUPT_SOURCE_TWAI1,
  INTERRUPT_SOURCE_USB_SERIAL_JTAG,
  INTERRUPT_SOURCE_RMT,
  INTERRUPT_SOURCE_I2C_EXT0,
  INTERRUPT_SOURCE_TG0_T0 = 51,
  INTERRUPT_SOURCE_TG0_T1,  /* Matrix slot reserved in TRM Table 10.3-1 */
  INTERRUPT_SOURCE_TG0_WDT,
  INTERRUPT_SOURCE_TG1_T0,
  INTERRUPT_SOURCE_TG1_T1,  /* Matrix slot reserved in TRM Table 10.3-1 */
  INTERRUPT_SOURCE_TG1_WDT,
  INTERRUPT_SOURCE_SYSTIMER_TARGET0 = 57,
  INTERRUPT_SOURCE_SYSTIMER_TARGET1,
  INTERRUPT_SOURCE_SYSTIMER_TARGET2,
  INTERRUPT_SOURCE_APB_ADC = 60,
  INTERRUPT_SOURCE_MCPWM0,
  INTERRUPT_SOURCE_PCNT,
  INTERRUPT_SOURCE_PARL_IO,
  INTERRUPT_SOURCE_SLC0,
  INTERRUPT_SOURCE_SLC1,
  INTERRUPT_SOURCE_DMA_IN_CH0,
  INTERRUPT_SOURCE_DMA_IN_CH1,
  INTERRUPT_SOURCE_DMA_IN_CH2,
  INTERRUPT_SOURCE_DMA_OUT_CH0,
  INTERRUPT_SOURCE_DMA_OUT_CH1,
  INTERRUPT_SOURCE_DMA_OUT_CH2,
  INTERRUPT_SOURCE_GPSPI2,
  INTERRUPT_SOURCE_AES,
  INTERRUPT_SOURCE_SHA,
  INTERRUPT_SOURCE_RSA,
  INTERRUPT_SOURCE_ECC,
} interrupt_source_t;

typedef enum {
  INTERRUPT_LEVEL = 0,
  INTERRUPT_EDGE = 1,
} interrupt_trigger_t;

typedef struct {
  uint32_t source_map[INTMTX_SOURCE_COUNT];  /* Bits [4:0] select a CPU line */
  const uint32_t status[3];                 /* Raw peripheral status words */
  uint32_t clock_gate;                      /* Register clock enable, bit 0 */
  uint32_t reserved[(INTMTX_DATE_REG - INTMTX_CLOCK_GATE_REG) / 4u - 1u];
  uint32_t date;
} interrupt_matrix_t;

typedef struct {
  uint32_t enable;                          /* One bit per machine line */
  uint32_t type;                            /* 0 = level, 1 = edge */
  uint32_t clear;                           /* Set then clear bit to ack edge */
  const uint32_t pending;
  uint32_t priority[INTERRUPT_LINE_COUNT];   /* Bits [3:0] */
  uint32_t threshold;                       /* Bits [7:0] */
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

#define INTMTX ((volatile interrupt_matrix_t *)(uintptr_t)INTMTX_BASE)
#define PLIC_MX ((volatile interrupt_plic_mx_t *)(uintptr_t)PLIC_MX_BASE)

/** Line 0 is the matrix's disconnect value. */
static inline bool interrupt_line_valid(uint32_t line) {
  return line > INTERRUPT_LINE_DISABLED && line < INTERRUPT_LINE_COUNT;
}

/** Route a peripheral source, or pass INTERRUPT_LINE_DISABLED to unroute it. */
static inline bool interrupt_matrix_route(uint32_t source, uint32_t line) {
  if (source >= INTMTX_SOURCE_COUNT || line >= INTERRUPT_LINE_COUNT) {
    return false;
  }
  INTMTX->source_map[source] = line;
  return true;
}

/** Return the mapped CPU line, or 0 if unrouted or outside the matrix. */
static inline uint32_t interrupt_matrix_get_route(uint32_t source) {
  if (source >= INTMTX_SOURCE_COUNT) return INTERRUPT_LINE_DISABLED;
  return INTMTX->source_map[source] & 0x1Fu;
}

/** Configure the trigger and priority of a machine-mode PLIC line. */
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

/** Priorities below the threshold are masked. */
static inline void interrupt_set_threshold(uint8_t threshold) {
  PLIC_MX->threshold = threshold;
}

static inline void interrupt_line_enable(uint32_t line) {
  if (!interrupt_line_valid(line)) return;
  uint32_t mask = 1u << line;
  __asm__ volatile("csrc mideleg, %0" :: "r"(mask) : "memory");
  PLIC_MX->enable |= mask;
  __asm__ volatile("csrs mie, %0" :: "r"(mask) : "memory");
}

static inline void interrupt_line_disable(uint32_t line) {
  if (!interrupt_line_valid(line)) return;
  uint32_t mask = 1u << line;
  __asm__ volatile("csrc mie, %0" :: "r"(mask) : "memory");
  PLIC_MX->enable &= ~mask;
}

/** Read the PLIC enable bit for this line. */
static inline bool interrupt_line_enabled(uint32_t line) {
  return interrupt_line_valid(line) && (PLIC_MX->enable & (1u << line)) != 0;
}

static inline bool interrupt_line_pending(uint32_t line) {
  return interrupt_line_valid(line) && (PLIC_MX->pending & (1u << line)) != 0;
}

/** Acknowledge a claimed edge interrupt by pulsing its clear bit. */
static inline void interrupt_line_ack_edge(uint32_t line) {
  if (!interrupt_line_valid(line)) return;
  uint32_t mask = 1u << line;
  PLIC_MX->clear |= mask;
  PLIC_MX->clear &= ~mask;
}

/** Install a 256-byte-aligned machine-mode trap vector table. */
static inline bool interrupt_set_vector_table(const void *table) {
  uintptr_t base = (uintptr_t)table;
  if (base == 0 || (base & (INTERRUPT_VECTOR_ALIGNMENT - 1u)) != 0) {
    return false;
  }
  __asm__ volatile("csrw mtvec, %0" :: "r"(base | 1u) : "memory");
  return true;
}

static inline void interrupt_global_enable(void) {
  __asm__ volatile("fence iorw, iorw\n\tcsrsi mstatus, 8" ::: "memory");
}

static inline void interrupt_global_disable(void) {
  __asm__ volatile("csrci mstatus, 8" ::: "memory");
}

/** Mask global interrupts and return the previous mstatus.MIE bit. */
static inline bool interrupt_global_save_disable(void) {
  uint32_t status;
  __asm__ volatile("csrrci %0, mstatus, 8" : "=r"(status) :: "memory");
  return (status & (1u << 3)) != 0;
}

static inline void interrupt_global_restore(bool was_enabled) {
  if (was_enabled) {
    interrupt_global_enable();
  } else {
    interrupt_global_disable();
  }
}
