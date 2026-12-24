/**
 * @file gpio_config.h
 * @brief Shared digital and LP GPIO configuration types.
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
