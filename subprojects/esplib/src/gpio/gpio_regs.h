#pragma once

#include <stdint.h>

// ESP32-C6 TRM v1.2, Table 5.3-2 and section 7.16.
#define GPIO_BASE 0x60091000u
#define IO_MUX_BASE 0x60090000u
#define GPIO_EXT_BASE (GPIO_BASE + 0x0f00u)
#define LP_IO_BASE 0x600b2000u

#define GPIO_OUT (GPIO_BASE + 0x004u)
#define GPIO_OUT_SET (GPIO_BASE + 0x008u)
#define GPIO_OUT_CLEAR (GPIO_BASE + 0x00cu)
#define GPIO_ENABLE (GPIO_BASE + 0x020u)
#define GPIO_ENABLE_SET (GPIO_BASE + 0x024u)
#define GPIO_ENABLE_CLEAR (GPIO_BASE + 0x028u)
#define GPIO_STRAP (GPIO_BASE + 0x038u)
#define GPIO_IN (GPIO_BASE + 0x03cu)
#define GPIO_STATUS (GPIO_BASE + 0x044u)
#define GPIO_STATUS_SET (GPIO_BASE + 0x048u)
#define GPIO_STATUS_CLEAR (GPIO_BASE + 0x04cu)
#define GPIO_CPU_INT (GPIO_BASE + 0x05cu)
#define GPIO_PIN(pin) (GPIO_BASE + 0x074u + 4u * (pin))
#define GPIO_STATUS_NEXT (GPIO_BASE + 0x14cu)
#define GPIO_MATRIX_IN(signal) (GPIO_BASE + 0x154u + 4u * (signal))
#define GPIO_MATRIX_OUT(pin) (GPIO_BASE + 0x554u + 4u * (pin))
#define GPIO_CLOCK_GATE (GPIO_BASE + 0x62cu)
#define GPIO_DATE (GPIO_BASE + 0x6fcu)

#define GPIO_PIN_SYNC2_SHIFT 0u
#define GPIO_PIN_OPEN_DRAIN (1u << 2)
#define GPIO_PIN_SYNC1_SHIFT 3u
#define GPIO_PIN_INT_SHIFT 7u
#define GPIO_PIN_INT_MASK (7u << GPIO_PIN_INT_SHIFT)
#define GPIO_PIN_WAKEUP (1u << 10)
#define GPIO_PIN_ROUTE_SHIFT 13u
#define GPIO_PIN_CPU_INT (1u << GPIO_PIN_ROUTE_SHIFT)
#define GPIO_PIN_ROUTE_MASK (3u << GPIO_PIN_ROUTE_SHIFT)
#define GPIO_PIN_CONFIG_MASK (0x1fu | GPIO_PIN_WAKEUP)

#define GPIO_MATRIX_IN_INVERT (1u << 6)
#define GPIO_MATRIX_IN_ENABLE (1u << 7)
#define GPIO_MATRIX_OUT_INVERT (1u << 8)
#define GPIO_MATRIX_OUT_ENABLE_FROM_GPIO (1u << 9)
#define GPIO_MATRIX_OUT_INVERT_ENABLE (1u << 10)

#define IO_MUX_PIN_CTRL (IO_MUX_BASE + 0x000u)
#define IO_MUX_PAD(pin) (IO_MUX_BASE + 0x004u + 4u * (pin))
#define IO_MUX_DATE (IO_MUX_BASE + 0x0fcu)
#define IO_MUX_CLOCK_OUT_MASK 0x1fu

// HP and LP pad registers share this field layout, except for HP's filter bit.
#define GPIO_PAD_SLEEP_OUTPUT (1u << 0)
#define GPIO_PAD_SLEEP_SELECT (1u << 1)
#define GPIO_PAD_SLEEP_SHIFT 2u
#define GPIO_PAD_ACTIVE_SHIFT 7u
#define GPIO_PAD_PULL_DOWN (1u << 0)
#define GPIO_PAD_PULL_UP (1u << 1)
#define GPIO_PAD_INPUT (1u << 2)
#define GPIO_PAD_DRIVE_SHIFT 3u
#define GPIO_PAD_FUNCTION_SHIFT 12u
#define GPIO_PAD_FILTER (1u << 15)

#define GPIO_EXT_SDM(channel) (GPIO_EXT_BASE + 4u * (channel))
#define GPIO_EXT_SDM_MISC (GPIO_EXT_BASE + 0x024u)
#define GPIO_EXT_SDM_PRESCALE_SHIFT 8u
#define GPIO_EXT_SDM_CLOCK_ENABLE (1u << 30)
#define GPIO_EXT_FILTER(channel) (GPIO_EXT_BASE + 0x030u + 4u * (channel))
#define GPIO_EXT_FILTER_ENABLE (1u << 0)
#define GPIO_EXT_FILTER_PIN_SHIFT 1u
#define GPIO_EXT_FILTER_THRESHOLD_SHIFT 7u
#define GPIO_EXT_FILTER_WIDTH_SHIFT 13u
#define GPIO_EXT_ETM_EVENT(channel) (GPIO_EXT_BASE + 0x060u + 4u * (channel))
#define GPIO_EXT_ETM_EVENT_ENABLE (1u << 7)
#define GPIO_EXT_ETM_TASK(pin) (GPIO_EXT_BASE + 0x0a0u + 4u * ((pin) / 4u))
#define GPIO_EXT_ETM_TASK_FIELD_SHIFT(pin) (8u * ((pin) % 4u))
#define GPIO_EXT_ETM_TASK_SELECT_SHIFT 1u
#define GPIO_EXT_ETM_TASK_ENABLE 1u
#define GPIO_EXT_ETM_TASK_FIELD_MASK 0xfu
#define GPIO_EXT_DATE (GPIO_EXT_BASE + 0x0fcu)

#define LP_IO_OUT (LP_IO_BASE + 0x000u)
#define LP_IO_OUT_SET (LP_IO_BASE + 0x004u)
#define LP_IO_OUT_CLEAR (LP_IO_BASE + 0x008u)
#define LP_IO_ENABLE (LP_IO_BASE + 0x00cu)
#define LP_IO_ENABLE_SET (LP_IO_BASE + 0x010u)
#define LP_IO_ENABLE_CLEAR (LP_IO_BASE + 0x014u)
#define LP_IO_STATUS (LP_IO_BASE + 0x018u)
#define LP_IO_STATUS_SET (LP_IO_BASE + 0x01cu)
#define LP_IO_STATUS_CLEAR (LP_IO_BASE + 0x020u)
#define LP_IO_IN (LP_IO_BASE + 0x024u)
#define LP_IO_PIN(pin) (LP_IO_BASE + 0x028u + 4u * (pin))
#define LP_IO_PAD(pin) (LP_IO_BASE + 0x048u + 4u * (pin))
#define LP_IO_STATUS_NEXT (LP_IO_BASE + 0x068u)
#define LP_IO_DATE (LP_IO_BASE + 0x3fcu)
#define LP_IO_PIN_OPEN_DRAIN (1u << 2)
#define LP_IO_PIN_EDGE_WAKE_CLEAR (1u << 3)
#define LP_IO_PIN_INT_SHIFT 7u
#define LP_IO_PIN_WAKEUP (1u << 10)

#define GPIO_DATE_MASK 0x0fffffffu
#define LP_IO_DATE_MASK 0x7fffffffu

// Clock, pad ownership and hold controls live outside the GPIO blocks.
#define PCR_IOMUX_CONF 0x600960e8u
#define PCR_IOMUX_REGISTER_CLOCK_ENABLE (1u << 0)
#define PCR_IOMUX_CLOCK_CONF 0x600960ecu
#define PCR_IOMUX_CLOCK_SOURCE_SHIFT 20u
#define PCR_IOMUX_FUNCTION_CLOCK_ENABLE (1u << 22)
#define LP_PERI_CLOCK_ENABLE 0x600b2800u
#define LP_PERI_IO_CLOCK_ENABLE (1u << 27)
#define LP_AON_GPIO_MUX 0x600b1028u
#define LP_AON_GPIO_HOLD 0x600b102cu
#define PMU_PAD_HOLD_ALL 0x600b00e4u
#define PMU_LP_PAD_HOLD_SET (1u << 28)
#define PMU_LP_PAD_HOLD_CLEAR (1u << 29)
#define PMU_HP_PAD_HOLD_SET (1u << 30)
#define PMU_HP_PAD_HOLD_CLEAR (1u << 31)
#define USB_SERIAL_JTAG_CONF0 0x6000f018u
#define USB_PAD_PULL_OVERRIDE (1u << 8)
#define USB_DP_PULLUP (1u << 9)
#define USB_PAD_ENABLE (1u << 14)

#define GPIO_MMIO(address) (*(volatile uint32_t *)(uintptr_t)(address))
