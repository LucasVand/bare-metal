#pragma once

#include "gpio/gpio_hal.h"

typedef enum {
  GPIO_MODE_DISABLED = 0,
  GPIO_MODE_INPUT = 1,
  GPIO_MODE_OUTPUT = 2,
  GPIO_MODE_INPUT_OUTPUT = 3,
  GPIO_MODE_OUTPUT_OPEN_DRAIN = 6,
  GPIO_MODE_INPUT_OUTPUT_OPEN_DRAIN = 7,
} GpioMode;

typedef struct {
  uint32_t pin_mask; // One bit per GPIO, for example 1u << 7.
  GpioMode mode;
  GpioPull pull;
  GpioDrive drive;
  GpioInterrupt interrupt;
  bool initial_level;
  bool input_filter; // Enable the IO MUX's fixed-width input filter.
} GpioConfig;

// Configure ordinary digital GPIO. A zero mask or invalid field returns false
// before any registers are written. Use pins exposed and free on your board.
// This selects software GPIO and preloads each output before enabling it.
// Configuring GPIO12 or GPIO13 releases both pads from USB Serial/JTAG.
bool gpio_configure(const GpioConfig *config);

bool gpio_set_level(unsigned pin, bool high);
// Reads the pad; choose an input or input/output mode to enable its receiver.
bool gpio_get_level(unsigned pin, bool *high);
// Flips the software output latch, including for output-only pins.
bool gpio_toggle_level(unsigned pin);

// Connect INTERRUPT_SOURCE_GPIO to a CPU line with irq_register() if using
// callbacks. Its ack callback can snapshot and clear the pending GPIO mask.
// A level interrupt can reassert as long as the pin remains at that level.
bool gpio_interrupt_enable(unsigned pin, bool enable);
uint32_t gpio_interrupt_pending(void);
void gpio_interrupt_clear(uint32_t pin_mask);
