/**
 * @file gpio.h
 * @brief Configure and control digital GPIO from the ESP32-C6 HP core.
 *
 * Use GPIO_MASK_n for GPIO n. Combine masks with bitwise OR to select
 * multiple pins. Check which pins are exposed on
 * your board and which are already used by flash, USB or other peripherals.
 *
 * @code{.c}
 * #include "gpio.h"
 *
 * bool setup_outputs(void) {
 *   const GpioConfig outputs = {
 *       .pin_mask = GPIO_MASK_6 | GPIO_MASK_7,
 *       .mode = GPIO_MODE_OUTPUT,
 *       .drive = GPIO_DRIVE_10MA,
 *       .initial_level = false,
 *   };
 *   if (!gpio_configure(&outputs)) return false;
 *   return gpio_set_level(GPIO_MASK_7, true); // GPIO6 stays low.
 * }
 * @endcode
 *
 * Configuration and interrupt routing take O(k) time for k pins. Other calls
 * take O(1) time. Coordinate access if multiple callers control the same pin.
 */
#pragma once

#include "gpio/gpio_hal.h"
#include "gpio/gpio_pin_mask.h"

/**
 * @brief Select the input buffer and output driver for each configured pin.
 *
 * Enable input to sample the pad or detect interrupts. Push-pull outputs
 * drive both levels. Open-drain outputs drive low or release the line.
 * Use a pull-up on an open-drain line so it goes high when released.
 */
typedef enum {
  /** Disable input and output. The configured pulls still apply. */
  GPIO_MODE_DISABLED = 0,
  /** Sample the pad with the output driver disabled. */
  GPIO_MODE_INPUT = 1,
  /** Drive high or low with the input buffer disabled. */
  GPIO_MODE_OUTPUT = 2,
  /** Drive high or low and sample the actual pad level. */
  GPIO_MODE_INPUT_OUTPUT = 3,
  /** Drive low or release the line with the input buffer disabled. */
  GPIO_MODE_OUTPUT_OPEN_DRAIN = 6,
  /** Drive low or release the line and sample its level on a shared bus. */
  GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN = 7,
} GpioMode;

/**
 * @brief Settings applied uniformly to every pin in pin_mask.
 *
 * Zero-initialized fields select disabled IO, no pulls, approximately 5 mA
 * drive, no interrupts, a low initial latch value and no input filter.
 * Supply a nonzero mask. Use separate calls for pins with different settings.
 */
typedef struct {
  /** Combine GpioPinMask values with bitwise OR to select pins. */
  GpioPinMask pin_mask;
  /** Input, output and open-drain behavior. */
  GpioMode mode;
  /** Internal pull resistors. Use GPIO_PULL_NONE for external bias alone. */
  GpioPull pull;
  /** Nominal output drive strength. Has no effect while output is disabled. */
  GpioDrive drive;
  /**
   * Edge or level to detect. A trigger other than GPIO_INTERRUPT_DISABLED
   * also enables the regular CPU route. Choose a mode with input enabled.
   */
  GpioInterrupt interrupt;
  /**
   * Output latch value loaded before enabling the driver. True drives high
   * in push-pull mode or releases an open-drain line. Ignored without output.
   */
  bool initial_level;
  /** Enable the fixed IO MUX input filter to suppress short pulses. */
  bool input_filter;
} GpioConfig;

/**
 * @brief Configure selected pads for software-controlled digital GPIO.
 *
 * Replaces previous output routing, pad settings, input synchronization,
 * light-sleep wake and pin interrupt configuration. Outputs are disabled
 * during configuration. Pending interrupts on selected pins are cleared
 * before the requested trigger is enabled.
 *
 * @warning Selecting GPIO0 through GPIO7 transfers the selected pads from
 * LP to digital control. Selecting either GPIO12 or GPIO13 releases both
 * USB Serial/JTAG pads and can disconnect the console or debugger.
 *
 * @param config Settings used only during this call.
 * @return True on success. A null pointer, empty mask, bit 31 or invalid
 *         enum value returns false before any register is written.
 */
bool gpio_configure(const GpioConfig *config);

/**
 * @brief Write selected output latches without changing the pin mode.
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @param high True requests high or open-drain release. False requests low.
 * @return True for a valid mask even if the output driver is disabled.
 */
bool gpio_set_level(GpioPinMask pin_mask, bool high);

/**
 * @brief Sample the pad level with the input buffer enabled.
 *
 * An open-drain line can read low after release if another device holds it
 * low. The function does not check whether the input buffer is enabled.
 *
 * @param pin_mask Exactly one GPIO_MASK_n bit.
 * @param[out] high Receives true for high or false for low. Unchanged on
 *                  failure.
 * @return True on a successful read, false for an invalid mask or null output.
 */
bool gpio_get_level(GpioPinMask pin_mask, bool *high);

/**
 * @brief Invert each selected output latch, including on output-only pins.
 *
 * The toggle uses the previous latch value even if the pad reads a different
 * level. On open drain it alternates between driving low and releasing.
 *
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @return True for a valid mask even if the output driver is disabled.
 */
bool gpio_toggle_level(GpioPinMask pin_mask);

/**
 * @brief Enable or mask regular CPU interrupt routes for selected pins.
 *
 * The configured trigger and pending status are preserved. Select a trigger
 * with gpio_configure() first. For callbacks, register INTERRUPT_SOURCE_GPIO
 * once with irq_register() from interrupt.h for all pins sharing this route.
 *
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @param enable True enables delivery and false masks it.
 * @return False for an invalid mask. True does not imply a handler is installed.
 */
bool gpio_interrupt_enable(GpioPinMask pin_mask, bool enable);

/**
 * @brief Snapshot the GPIO interrupts routed to the CPU without clearing them.
 *
 * In the interrupt acknowledgement callback, save the pending bits needed
 * by the worker before clearing them. Multiple events on one pin can share
 * a single pending bit.
 *
 * @return Pin mask with bit n set for each pending GPIO n, or zero if none.
 */
GpioPinMask gpio_interrupt_pending(void);

/**
 * @brief Acknowledge selected GPIO interrupts without changing their routes.
 *
 * A level interrupt can reassert while the pin remains at the active level.
 *
 * @param pin_mask Set bit n to clear GPIO n. Other flags are preserved.
 *                 Bit 31 is ignored. A zero mask clears nothing.
 */
void gpio_interrupt_clear(GpioPinMask pin_mask);

/**
 * @brief Configure selected GPIOs with no pulls, filter or interrupts.
 *
 * Uses nominal 20 mA drive. Push-pull outputs start low and open-drain
 * outputs start released. The pad ownership and USB effects described by
 * gpio_configure() also apply here.
 *
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @param mode Input and output behavior for the pin.
 * @return True on success, false for an invalid mask or mode.
 */
static inline bool gpio_pin_mode(GpioPinMask pin_mask, GpioMode mode) {
  const GpioConfig config = {
      .pin_mask = pin_mask,
      .mode = mode,
      .drive = GPIO_DRIVE_20MA,
      .initial_level = mode == GPIO_MODE_OUTPUT_OPEN_DRAIN ||
                       mode == GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN,
  };
  return gpio_configure(&config);
}

/**
 * @brief Write selected output latches without changing the pin mode.
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @param high True drives high or releases an open-drain line. False drives low.
 * @return True for a valid mask, even if the output driver is disabled.
 */
static inline bool gpio_write(GpioPinMask pin_mask, bool high) {
  return gpio_set_level(pin_mask, high);
}

/**
 * @brief Sample a digital pin configured with its input buffer enabled.
 * @param pin_mask Exactly one GPIO_MASK_n bit.
 * @return True for high. A low level or invalid mask returns false.
 *         Use gpio_get_level() to distinguish these cases.
 */
static inline bool gpio_read(GpioPinMask pin_mask) {
  bool high;
  return gpio_get_level(pin_mask, &high) && high;
}
