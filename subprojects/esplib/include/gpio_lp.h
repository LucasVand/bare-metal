/**
 * @file gpio_lp.h
 * @brief Configure and control the digital GPIO block from the ESP32-C6 LP core.
 *
 * This API uses the main digital GPIO and IO MUX blocks. GPIO0 through GPIO7
 * are transferred from LP IO to digital GPIO when configured. Coordinate pin
 * ownership with HP and check board wiring before using a pin.
 */
#pragma once

#include "gpio/gpio_config.h"

/**
 * @brief Configure selected pads for software-controlled digital GPIO on LP.
 *
 * Uses the same configuration and validation rules as gpio_configure().
 *
 * @param config Settings used only during this call.
 * @return True on success, false for a null pointer, empty mask, unsupported
 *         pin or invalid setting.
 */
bool gpio_lp_configure(const GpioConfig *config);

/**
 * @brief Write selected output latches without changing the pin mode.
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @param high True requests high or open-drain release. False requests low.
 * @return True for a valid mask even if the output driver is disabled.
 */
bool gpio_lp_set_level(GpioPinMask pin_mask, bool high);

/**
 * @brief Sample the pad level with the input buffer enabled.
 * @param pin_mask Exactly one GPIO_MASK_n bit.
 * @param[out] high Receives true for high or false for low. Unchanged on
 *                  failure.
 * @return True on a successful read, false for an invalid mask or null output.
 */
bool gpio_lp_get_level(GpioPinMask pin_mask, bool *high);

/**
 * @brief Invert each selected output latch.
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @return True for a valid mask even if the output driver is disabled.
 */
bool gpio_lp_toggle_level(GpioPinMask pin_mask);

/**
 * @brief Enable or mask regular GPIO interrupt routes on the LP core.
 *
 * The configured trigger and pending status are preserved. Register an LP GPIO
 * worker with irq_register() before enabling interrupts.
 *
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @param enable True enables delivery and false masks it.
 * @return False for an invalid mask. True does not imply a handler is installed.
 */
bool gpio_lp_interrupt_enable(GpioPinMask pin_mask, bool enable);

/**
 * @brief Snapshot GPIO interrupts routed to the LP core without clearing them.
 * @return Pin mask with bit n set for each pending GPIO n, or zero if none.
 */
GpioPinMask gpio_lp_interrupt_pending(void);

/**
 * @brief Acknowledge selected GPIO interrupts without changing their routes.
 * @param pin_mask Set bit n to clear GPIO n. Other flags are preserved.
 *                 Bit 31 is ignored. A zero mask clears nothing.
 */
void gpio_lp_interrupt_clear(GpioPinMask pin_mask);

/**
 * @brief Configure selected GPIOs with no pulls, filter or interrupts.
 *
 * Uses nominal 20 mA drive. Push-pull outputs start low and open-drain
 * outputs start released.
 *
 * @param pin_mask One or more GPIO_MASK_n bits.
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
 * @brief Write selected output latches without changing the pin mode.
 * @param pin_mask One or more GPIO_MASK_n bits.
 * @param high True drives high or releases an open-drain line. False drives low.
 * @return True for a valid mask, even if the output driver is disabled.
 */
static inline bool gpio_lp_write(GpioPinMask pin_mask, bool high) {
  return gpio_lp_set_level(pin_mask, high);
}

/**
 * @brief Sample a digital pin configured with its input buffer enabled.
 * @param pin_mask Exactly one GPIO_MASK_n bit.
 * @return True for high. A low level or invalid mask returns false.
 *         Use gpio_lp_get_level() to distinguish these cases.
 */
static inline bool gpio_lp_read(GpioPinMask pin_mask) {
  bool high;
  return gpio_lp_get_level(pin_mask, &high) && high;
}
