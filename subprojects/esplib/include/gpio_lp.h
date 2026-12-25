/**
 * @file gpio_lp.h
 * @brief Configure and control LP GPIO0 through GPIO7 from the LP core.
 *
 * This API uses the low-power IO MUX and LP IO block, not the HP/digital GPIO
 * block or GPIO matrix. It accepts only GPIO_MASK_0 through GPIO_MASK_7.
 * Configure LP ownership with gpio_lp_configure() before using an LP pad.
 *
 * Coordinate ownership of GPIO0 through GPIO7 with the HP core. Pins used by
 * LP peripherals or retained through deep sleep have separate ownership rules.
 */
#pragma once

#include "gpio/gpio_config.h"

/**
 * @brief Configure selected pads for software-controlled LP GPIO.
 *
 * Selects LP IO MUX ownership and LP function 0, programs LP pad electrical
 * settings, disables output while changing routing, and applies the requested
 * LP interrupt trigger. Pins 8 through 30 and bit 31 are rejected.
 *
 * @param config Settings used only during this call.
 * @return True on success, false for a null pointer, empty mask, unsupported
 *         pin or invalid setting.
 */
bool gpio_lp_configure(const GpioConfig *config);

/**
 * @brief Write selected LP output latches without changing the pin mode.
 * @param pin_mask One or more GPIO_MASK_0 through GPIO_MASK_7 bits.
 * @param high True requests high or open-drain release. False requests low.
 * @return True for a valid mask even if the output driver is disabled.
 */
bool gpio_lp_set_level(GpioPinMask pin_mask, bool high);

/**
 * @brief Sample the LP pad level with the input buffer enabled.
 * @param pin_mask Exactly one GPIO_MASK_0 through GPIO_MASK_7 bit.
 * @param[out] high Receives true for high or false for low. Unchanged on
 *                  failure.
 * @return True on a successful read, false for an invalid mask or null output.
 */
bool gpio_lp_get_level(GpioPinMask pin_mask, bool *high);

/**
 * @brief Invert each selected LP output latch.
 * @param pin_mask One or more GPIO_MASK_0 through GPIO_MASK_7 bits.
 * @return True for a valid mask even if the output driver is disabled.
 */
bool gpio_lp_toggle_level(GpioPinMask pin_mask);

/**
 * @brief Enable or disable LP GPIO wake and interrupt detection.
 *
 * The trigger selected by gpio_lp_configure() is retained. Register
 * INTERRUPT_SOURCE_GPIO with irq_register() before enabling detection.
 *
 * @param pin_mask One or more GPIO_MASK_0 through GPIO_MASK_7 bits.
 * @param enable True enables wake/detection and false disables wake/detection.
 * @return False for an invalid mask. True does not imply a handler is installed.
 */
bool gpio_lp_interrupt_enable(GpioPinMask pin_mask, bool enable);

/**
 * @brief Snapshot LP IO interrupt status without clearing it.
 * @return Pin mask with bit n set for each pending LP GPIO n, or zero if none.
 */
GpioPinMask gpio_lp_interrupt_pending(void);

/**
 * @brief Acknowledge selected LP GPIO interrupts without changing their trigger.
 * @param pin_mask Set bit n to clear LP GPIO n. Other LP pins are preserved.
 *                 Pins 8 through 31 are ignored. A zero mask clears nothing.
 */
void gpio_lp_interrupt_clear(GpioPinMask pin_mask);

/**
 * @brief Configure selected LP GPIOs with no pulls or interrupts.
 *
 * Uses nominal 20 mA drive. Push-pull outputs start low and open-drain
 * outputs start released. LP IO has no digital fixed input-filter field.
 *
 * @param pin_mask One or more GPIO_MASK_0 through GPIO_MASK_7 bits.
 * @param mode Input and output behavior for the pin.
 * @return True on success, false for an invalid mask or mode.
 */
static inline bool gpio_lp_pin_mode(GpioPinMask pin_mask, GpioMode mode) {
  const GpioConfig config = {
      .pin_mask = pin_mask,
      .mode = mode,
      .drive = GPIO_DRIVE_20MA,
      .initial_level = mode == GPIO_MODE_OUTPUT_OPEN_DRAIN ||
                       mode == GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN,
  };
  return gpio_lp_configure(&config);
}

/**
 * @brief Write selected LP output latches without changing the pin mode.
 * @param pin_mask One or more GPIO_MASK_0 through GPIO_MASK_7 bits.
 * @param high True drives high or releases an open-drain line. False drives low.
 * @return True for a valid mask, even if the output driver is disabled.
 */
static inline bool gpio_lp_write(GpioPinMask pin_mask, bool high) {
  return gpio_lp_set_level(pin_mask, high);
}

/**
 * @brief Sample an LP pin configured with its input buffer enabled.
 * @param pin_mask Exactly one GPIO_MASK_0 through GPIO_MASK_7 bit.
 * @return True for high. A low level or invalid mask returns false.
 *         Use gpio_lp_get_level() to distinguish these cases.
 */
static inline bool gpio_lp_read(GpioPinMask pin_mask) {
  bool high;
  return gpio_lp_get_level(pin_mask, &high) && high;
}
