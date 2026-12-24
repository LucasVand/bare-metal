/**
 * @file gpio_regs.h
 * @brief ESP32-C6 digital GPIO, pad routing and low-power IO registers.
 *
 * Addresses are byte addresses. Use GPIO_MMIO for aligned 32-bit accesses. Pin
 * bitmaps assign bit n to GPIO n. Digital GPIO supports 0 through 30 and LP IO
 * supports 0 through 7. Write-one SET and CLEAR aliases affect only selected
 * bits. Use a direct mask write without reading an alias first.
 *
 * Pin interrupt codes are 0 disabled, 1 rising, 2 falling, 3 either edge, 4
 * low level and 5 high level. Level sources can assert again while the active
 * level persists.
 */
#pragma once

#include "cores/hp_hal.h"
#include <stdint.h>

/** Digital GPIO data, interrupt and signal matrix register base. */
#define GPIO_BASE 0x60091000u
/** Digital pad function and electrical configuration register base. */
#define IO_MUX_BASE 0x60090000u
/**
 * Sigma-delta, programmable glitch filter and event task matrix register base.
 */
#define GPIO_EXT_BASE (GPIO_BASE + 0x0f00u)
/** Low-power GPIO and pad control register base for GPIO0 through GPIO7. */
#define LP_IO_BASE 0x600b2000u

/**
 * Digital output latch bitmap. Reading returns the programmed level even with
 * the driver disabled.
 */
#define GPIO_OUT (GPIO_BASE + 0x004u)
/**
 * Write a 1 per pin to set its output latch bit. Zeros preserve other pins.
 */
#define GPIO_OUT_SET (GPIO_BASE + 0x008u)
/**
 * Write a 1 per pin to clear its output latch bit. Zeros preserve other pins.
 */
#define GPIO_OUT_CLEAR (GPIO_BASE + 0x00cu)
/**
 * Digital output driver enable bitmap. One enables the corresponding driver
 * when software controls output enable.
 */
#define GPIO_ENABLE (GPIO_BASE + 0x020u)
/**
 * Write a 1 per pin to set its output driver enable bit. Zeros preserve other
 * pins.
 */
#define GPIO_ENABLE_SET (GPIO_BASE + 0x024u)
/**
 * Write a 1 per pin to clear its output driver enable bit. Zeros preserve
 * other pins.
 */
#define GPIO_ENABLE_CLEAR (GPIO_BASE + 0x028u)
/**
 * Read the sampled strap levels. Bits 2 through 6 correspond to GPIO8, GPIO9,
 * GPIO15, GPIO4 and GPIO5 in that order. These are boot samples.
 */
#define GPIO_STRAP (GPIO_BASE + 0x038u)
/**
 * Read sampled pin levels. A set bit is high. Enable the input buffer and
 * select the correct pad owner first.
 */
#define GPIO_IN (GPIO_BASE + 0x03cu)
/**
 * Digital latched interrupt status bitmap. Read before acknowledging with the
 * clear alias.
 */
#define GPIO_STATUS (GPIO_BASE + 0x044u)
/**
 * Write a 1 per pin to set its latched interrupt status bit. Zeros preserve
 * other pins.
 */
#define GPIO_STATUS_SET (GPIO_BASE + 0x048u)
/**
 * Write a 1 per pin to clear its latched interrupt status bit. Zeros preserve
 * other pins.
 */
#define GPIO_STATUS_CLEAR (GPIO_BASE + 0x04cu)
/** Read the pin bitmap presented to the regular CPU interrupt route. */
#define GPIO_CPU_INT (GPIO_BASE + 0x05cu)
/**
 * Per-pin control word. Configure synchronization, drive mode, wake, interrupt
 * type and destinations for pin 0 through 30.
 */
#define GPIO_PIN(pin) (GPIO_BASE + 0x074u + 4u * (pin))
/**
 * Read the interrupt source bitmap before latching. Use the status register
 * for events awaiting acknowledgement.
 */
#define GPIO_STATUS_NEXT (GPIO_BASE + 0x14cu)
/**
 * Input signal 0 through 127. Bits 5 through 0 select a GPIO, constant high
 * (0x38) or constant low (0x3C). Select the matrix path with bit 7.
 */
#define GPIO_MATRIX_IN(signal) (GPIO_BASE + 0x154u + 4u * (signal))
/**
 * Output selector for pin 0 through 30. Bits 7 through 0 select peripheral
 * signal 0 through 127 or the software GPIO output latch (128).
 */
#define GPIO_MATRIX_OUT(pin) (GPIO_BASE + 0x554u + 4u * (pin))
/** Bit 0 set keeps the GPIO clock free running. Clear it to allow gating. */
#define GPIO_CLOCK_GATE (GPIO_BASE + 0x62cu)
/** GPIO revision field in bits 27 through 0. */
#define GPIO_DATE (GPIO_BASE + 0x6fcu)

/**
 * Position of the second sampling stage. Codes 0, 1 and 2 or 3 mean bypass,
 * falling edge and rising edge of the IO MUX clock.
 */
#define GPIO_PIN_SYNC2_SHIFT 0u
/** One selects open drain. Zero selects normal push-pull operation. */
#define GPIO_PIN_OPEN_DRAIN (1u << 2)
/**
 * Position of the first sampling stage. Use 0 for bypass, 1 for falling and 2
 * or 3 for rising IO MUX clock edges.
 */
#define GPIO_PIN_SYNC1_SHIFT 3u
/** Position of the three-bit interrupt trigger code. */
#define GPIO_PIN_INT_SHIFT 7u
/** Select the trigger code without changing the wake or routing bits. */
#define GPIO_PIN_INT_MASK (7u << GPIO_PIN_INT_SHIFT)
/**
 * Allow this pin to wake the CPU from light sleep. Deep sleep requires LP IO.
 */
#define GPIO_PIN_WAKEUP (1u << 10)
/**
 * Position of the two independent CPU route enables. Bit 13 selects the
 * regular interrupt and bit 14 the non-maskable route.
 */
#define GPIO_PIN_ROUTE_SHIFT 13u
/** Enable delivery to the regular GPIO interrupt source. */
#define GPIO_PIN_CPU_INT (1u << GPIO_PIN_ROUTE_SHIFT)
/** Select both CPU route bits while preserving the trigger. */
#define GPIO_PIN_ROUTE_MASK (3u << GPIO_PIN_ROUTE_SHIFT)
/**
 * Select the two synchronizers, open-drain mode and light-sleep wake enable.
 */
#define GPIO_PIN_CONFIG_MASK (0x1fu | GPIO_PIN_WAKEUP)

/** Invert the selected signal before the peripheral samples it. */
#define GPIO_MATRIX_IN_INVERT (1u << 6)
/** One uses the matrix selector. Zero uses the direct IO MUX input. */
#define GPIO_MATRIX_IN_ENABLE (1u << 7)
/** Invert output data independently of the output enable signal. */
#define GPIO_MATRIX_OUT_INVERT (1u << 8)
/**
 * One uses the GPIO_ENABLE bit for this pin. Zero takes the enable from the
 * peripheral.
 */
#define GPIO_MATRIX_OUT_ENABLE_FROM_GPIO (1u << 9)
/** Invert output enable after choosing the software or peripheral source. */
#define GPIO_MATRIX_OUT_INVERT_ENABLE (1u << 10)

/**
 * Three five-bit clock output selectors at shifts 0, 5 and 10 for CLK_OUT1
 * through CLK_OUT3.
 */
#define IO_MUX_PIN_CTRL (IO_MUX_BASE + 0x000u)
/**
 * Electrical controls and alternate function for digital pad 0 through 30.
 * Configure the input buffer before reading the pin.
 */
#define IO_MUX_PAD(pin) (IO_MUX_BASE + 0x004u + 4u * (pin))
/** IO MUX revision in bits 27 through 0. */
#define IO_MUX_DATE (IO_MUX_BASE + 0x0fcu)
/** Unshifted five-bit clock selection. Zero selects I2S clock output. */
#define IO_MUX_CLOCK_OUT_MASK 0x1fu

/** Enable the output driver in the sleep configuration. */
#define GPIO_PAD_SLEEP_OUTPUT (1u << 0)
/**
 * Use the sleep settings during light sleep. Clear to keep the active
 * settings.
 */
#define GPIO_PAD_SLEEP_SELECT (1u << 1)
/**
 * Shift the five-bit pull, input and drive group into bits 6 through 2 for
 * sleep.
 */
#define GPIO_PAD_SLEEP_SHIFT 2u
/**
 * Shift the five-bit pull, input and drive group into bits 11 through 7 for
 * normal operation.
 */
#define GPIO_PAD_ACTIVE_SHIFT 7u
/**
 * Relative bit enabling the internal pull-down resistor. Shift by the active
 * or sleep group position.
 */
#define GPIO_PAD_PULL_DOWN (1u << 0)
/**
 * Relative bit enabling the internal pull-up resistor. Shift by the active or
 * sleep group position.
 */
#define GPIO_PAD_PULL_UP (1u << 1)
/**
 * Relative input buffer enable. Shift by the active or sleep group position.
 */
#define GPIO_PAD_INPUT (1u << 2)
/**
 * Relative position of the two-bit drive code. Codes 0 through 3 select
 * approximately 5, 10, 20 and 40 mA.
 */
#define GPIO_PAD_DRIVE_SHIFT 3u
/**
 * Start of the pad function code. Digital function 1 routes GPIO matrix
 * signals. LP function 0 selects LP GPIO. Other functions depend on the pin.
 */
#define GPIO_PAD_FUNCTION_SHIFT 12u
/** Digital input filter enable. This field is absent from LP pads. */
#define GPIO_PAD_FILTER (1u << 15)

/**
 * Sigma-delta channel 0 through 3. Bits 7 through 0 hold signed duty d. The
 * average high fraction is (d + 128) / 256.
 */
#define GPIO_EXT_SDM(channel) (GPIO_EXT_BASE + 4u * (channel))
/** Shared clock control for the four sigma-delta channels. */
#define GPIO_EXT_SDM_MISC (GPIO_EXT_BASE + 0x024u)
/**
 * Position of the eight-bit IO MUX clock prescaler. One divided clock period
 * is one modulator output cycle.
 */
#define GPIO_EXT_SDM_PRESCALE_SHIFT 8u
/** Supply the modulator clock to the sigma-delta channels. */
#define GPIO_EXT_SDM_CLOCK_ENABLE (1u << 30)
/**
 * Programmable filter channel 0 through 7. Select distinct inputs. The output
 * changes after threshold + 1 mismatching samples in a window of width + 1 IO
 * MUX cycles.
 */
#define GPIO_EXT_FILTER(channel) (GPIO_EXT_BASE + 0x030u + 4u * (channel))
/** Enable this channel's input filtering. */
#define GPIO_EXT_FILTER_ENABLE (1u << 0)
/** Start of the six-bit GPIO input number. Use 0 through 30. */
#define GPIO_EXT_FILTER_PIN_SHIFT 1u
/** Start of the six-bit sample threshold. Program at most the window width. */
#define GPIO_EXT_FILTER_THRESHOLD_SHIFT 7u
/**
 * Start of the six-bit window code. Values 0 through 62 cover 1 through 63
 * cycles. Code 63 is reserved.
 */
#define GPIO_EXT_FILTER_WIDTH_SHIFT 13u
/**
 * Event channel 0 through 7. The low pin selector routes a GPIO to rising,
 * falling and either-edge event sources.
 */
#define GPIO_EXT_ETM_EVENT(channel) (GPIO_EXT_BASE + 0x060u + 4u * (channel))
/** Enable event generation on the selected channel. */
#define GPIO_EXT_ETM_EVENT_ENABLE (1u << 7)
/**
 * Each word packs four consecutive pin assignments into byte lanes. Use the
 * field shift to select the pin.
 */
#define GPIO_EXT_ETM_TASK(pin) (GPIO_EXT_BASE + 0x0a0u + 4u * ((pin) / 4u))
/** Bit position of this pin's assignment within its four-pin word. */
#define GPIO_EXT_ETM_TASK_FIELD_SHIFT(pin) (8u * ((pin) % 4u))
/** Relative position of the three-bit channel number in one pin assignment. */
#define GPIO_EXT_ETM_TASK_SELECT_SHIFT 1u
/** Set this relative bit to allow channel tasks to change the pin output. */
#define GPIO_EXT_ETM_TASK_ENABLE 1u
/** Unshifted mask for one enable bit and three channel bits. */
#define GPIO_EXT_ETM_TASK_FIELD_MASK 0xfu
/** GPIO extension revision in bits 27 through 0. */
#define GPIO_EXT_DATE (GPIO_EXT_BASE + 0x0fcu)

/**
 * LP output latch bitmap. Reading returns the programmed level even with the
 * driver disabled.
 */
#define LP_IO_OUT (LP_IO_BASE + 0x000u)
/**
 * Write a 1 per pin to set its output latch bit. Zeros preserve other pins.
 */
#define LP_IO_OUT_SET (LP_IO_BASE + 0x004u)
/**
 * Write a 1 per pin to clear its output latch bit. Zeros preserve other pins.
 */
#define LP_IO_OUT_CLEAR (LP_IO_BASE + 0x008u)
/**
 * LP output driver enable bitmap. One enables the corresponding driver when
 * software controls output enable.
 */
#define LP_IO_ENABLE (LP_IO_BASE + 0x00cu)
/**
 * Write a 1 per pin to set its output driver enable bit. Zeros preserve other
 * pins.
 */
#define LP_IO_ENABLE_SET (LP_IO_BASE + 0x010u)
/**
 * Write a 1 per pin to clear its output driver enable bit. Zeros preserve
 * other pins.
 */
#define LP_IO_ENABLE_CLEAR (LP_IO_BASE + 0x014u)
/**
 * LP latched interrupt status bitmap. Read before acknowledging with the clear
 * alias.
 */
#define LP_IO_STATUS (LP_IO_BASE + 0x018u)
/**
 * Write a 1 per pin to set its latched interrupt status bit. Zeros preserve
 * other pins.
 */
#define LP_IO_STATUS_SET (LP_IO_BASE + 0x01cu)
/**
 * Write a 1 per pin to clear its latched interrupt status bit. Zeros preserve
 * other pins.
 */
#define LP_IO_STATUS_CLEAR (LP_IO_BASE + 0x020u)
/**
 * Read sampled pin levels. A set bit is high. Enable the input buffer and
 * select the correct pad owner first.
 */
#define LP_IO_IN (LP_IO_BASE + 0x024u)
/**
 * LP pin control for pins 0 through 7. Preserve the interrupt mode when
 * pulsing the edge wake clear bit.
 */
#define LP_IO_PIN(pin) (LP_IO_BASE + 0x028u + 4u * (pin))
/**
 * LP pad register for pins 0 through 7. Select LP ownership separately in
 * LP_AON_GPIO_MUX.
 */
#define LP_IO_PAD(pin) (LP_IO_BASE + 0x048u + 4u * (pin))
/**
 * Read the interrupt source bitmap before latching. Use the status register
 * for events awaiting acknowledgement.
 */
#define LP_IO_STATUS_NEXT (LP_IO_BASE + 0x068u)
/** LP IO revision in bits 30 through 0. */
#define LP_IO_DATE (LP_IO_BASE + 0x3fcu)
/** One selects open drain and zero selects normal output. */
#define LP_IO_PIN_OPEN_DRAIN (1u << 2)
/**
 * Write 1 to clear this pin's latched edge wake event. Preserve the other
 * configuration bits.
 */
#define LP_IO_PIN_EDGE_WAKE_CLEAR (1u << 3)
/**
 * Position of the three-bit LP trigger code, using the same six choices as
 * digital GPIO.
 */
#define LP_IO_PIN_INT_SHIFT 7u
/**
 * Enable this pin as an LP wake source. Configure power management wake
 * routing separately.
 */
#define LP_IO_PIN_WAKEUP (1u << 10)

/**
 * Select the low 28 revision bits of the digital GPIO, extension or IO MUX
 * register.
 */
#define GPIO_DATE_MASK 0x0fffffffu
/** Select the low 31 LP IO revision bits. */
#define LP_IO_DATE_MASK 0x7fffffffu

/**
 * IO MUX APB clock and reset register. Bit 0 enables access and bit 1 asserts
 * reset.
 */
#define PCR_IOMUX_CONF ((uintptr_t)&HP_PCR->iomux_conf)
/** Enable the IO MUX register clock before changing pad settings. */
#define PCR_IOMUX_REGISTER_CLOCK_ENABLE (1u << 0)
/**
 * IO MUX function clock selection and gate. This clock drives input
 * synchronization and filtering.
 */
#define PCR_IOMUX_CLOCK_CONF ((uintptr_t)&HP_PCR->iomux_clk_conf)
/**
 * Shift the two-bit source code here. 0 selects no clock, 1 the 80 MHz PLL
 * output, 2 fast RC and 3 the crystal.
 */
#define PCR_IOMUX_CLOCK_SOURCE_SHIFT 20u
/** Pass the selected clock to the IO MUX. */
#define PCR_IOMUX_FUNCTION_CLOCK_ENABLE (1u << 22)
/** LP peripheral clock word. Preserve unrelated peripheral controls. */
#define LP_PERI_CLOCK_ENABLE 0x600b2800u
/**
 * Bit used by the HAL for LP IO clock control. The hardware gate polarity is
 * unspecified.
 */
#define LP_PERI_IO_CLOCK_ENABLE (1u << 27)
/**
 * Bit n selects LP ownership when set and digital IO MUX when clear for pins 0
 * through 7.
 */
#define LP_AON_GPIO_MUX 0x600b1028u
/**
 * Bit n holds pad n at its current configuration until released. Group holds
 * are independent.
 */
#define LP_AON_GPIO_HOLD 0x600b102cu
/** USB Serial/JTAG pad configuration. GPIO12 and GPIO13 share the USB pins. */
#define USB_SERIAL_JTAG_CONF0 0x6000f018u
/**
 * One lets software set D+ and D- pulls. Zero delegates pull control to USB
 * hardware.
 */
#define USB_PAD_PULL_OVERRIDE (1u << 8)
/** Enable D+ pull-up during software override. */
#define USB_DP_PULLUP (1u << 9)
/**
 * Enable USB pad operation. Reassigning the pads can disconnect USB
 * Serial/JTAG.
 */
#define USB_PAD_ENABLE (1u << 14)

/**
 * Volatile 32-bit register at an aligned byte address. The caller supplies the
 * correct access direction and serializes shared updates.
 */
#define GPIO_MMIO(address) (*(volatile uint32_t *)(uintptr_t)(address))
