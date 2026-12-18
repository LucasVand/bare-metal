#pragma once

#include "gpio/gpio_signals.h"
#include <stdbool.h>
#include <stdint.h>

// ESP32-C6 TRM v1.2, chapter 7. Pin numbers address the silicon registers.
// The caller selects pins available on its package and board.
#define GPIO_HAL_PIN_COUNT 31u
#define GPIO_HAL_PIN_MASK UINT32_C(0x7fffffff)
#define GPIO_HAL_LP_PIN_COUNT 8u
#define GPIO_HAL_LP_PIN_MASK UINT32_C(0xff)

typedef enum {
  GPIO_DRIVE_5MA = 0,
  GPIO_DRIVE_10MA,
  GPIO_DRIVE_20MA,
  GPIO_DRIVE_40MA,
} GpioDrive;

typedef enum {
  GPIO_PULL_NONE = 0,
  GPIO_PULL_UP = 1,
  GPIO_PULL_DOWN = 2,
  GPIO_PULL_BOTH = GPIO_PULL_UP | GPIO_PULL_DOWN,
} GpioPull;

typedef enum {
  GPIO_INTERRUPT_DISABLED = 0,
  GPIO_INTERRUPT_RISING,
  GPIO_INTERRUPT_FALLING,
  GPIO_INTERRUPT_ANY_EDGE,
  GPIO_INTERRUPT_LOW,
  GPIO_INTERRUPT_HIGH,
} GpioInterrupt;

typedef enum {
  GPIO_SYNC_DISABLED = 0,
  GPIO_SYNC_FALLING,
  GPIO_SYNC_RISING,
} GpioSync;

typedef enum {
  GPIO_IRQ_ROUTE_NONE = 0,
  GPIO_IRQ_ROUTE_CPU = 1,
  GPIO_IRQ_ROUTE_NMI = 2,
  GPIO_IRQ_ROUTE_BOTH = GPIO_IRQ_ROUTE_CPU | GPIO_IRQ_ROUTE_NMI,
} GpioIrqRoute;

typedef struct {
  bool input_enable;
  GpioPull pull;
  GpioDrive drive;
} GpioHalPadState;

typedef struct {
  bool enable; // Apply this state in Light-sleep.
  bool output_enable;
  GpioHalPadState pad;
} GpioHalSleepConfig;

typedef struct {
  // HP function 1 selects GPIO matrix. See TRM Table 7.12-1 for direct
  // functions. LP function 0 selects LP GPIO. See Table 7.13-1 for LP
  // peripherals.
  unsigned function;
  GpioHalPadState active;
  GpioHalSleepConfig sleep;
} GpioHalPadConfig;

typedef struct {
  bool open_drain;
  GpioSync sync_first;
  GpioSync sync_second;
  bool light_sleep_wakeup;
} GpioHalPinConfig;

typedef struct {
  bool open_drain;
  GpioInterrupt interrupt;
  bool wakeup;
} GpioHalLpPinConfig;

typedef enum {
  GPIO_IOMUX_CLOCK_NONE = 0,
  GPIO_IOMUX_CLOCK_PLL_80MHZ,
  GPIO_IOMUX_CLOCK_RC_FAST,
  GPIO_IOMUX_CLOCK_XTAL,
} GpioIomuxClock;

typedef enum {
  GPIO_HAL_BLOCK_MATRIX,
  GPIO_HAL_BLOCK_IOMUX,
  GPIO_HAL_BLOCK_EXTENSION,
  GPIO_HAL_BLOCK_LP_IO,
} GpioHalBlock;

enum {
  GPIO_IOMUX_FUNCTION_GPIO = 1,
  GPIO_LP_IOMUX_FUNCTION_GPIO = 0,
  GPIO_IOMUX_CLOCK_OUT_I2S = 0,
  GPIO_MATRIX_INPUT_HIGH = 0x38,
  GPIO_MATRIX_INPUT_LOW = 0x3c,
  GPIO_STRAP_GPIO8 = 1u << 2,
  GPIO_STRAP_GPIO9 = 1u << 3,
  GPIO_STRAP_GPIO15 = 1u << 4,
  GPIO_STRAP_GPIO4 = 1u << 5,
  GPIO_STRAP_GPIO5 = 1u << 6,
};

// Digital GPIO. Mask writes use the hardware's write-one aliases.
uint32_t gpio_hal_read_inputs(void);
uint32_t gpio_hal_read_output_latch(void);
uint32_t gpio_hal_read_output_enable(void);
void gpio_hal_write(uint32_t pins, bool high);
void gpio_hal_output_enable(uint32_t pins, bool enable);
uint32_t gpio_hal_read_straps(void);

bool gpio_hal_configure_pin(unsigned pin, GpioHalPinConfig config);
bool gpio_hal_configure_interrupt(unsigned pin, GpioInterrupt type,
                                  GpioIrqRoute route);
bool gpio_hal_cpu_interrupt_enable(unsigned pin, bool enable);
uint32_t gpio_hal_interrupt_status(void);
uint32_t gpio_hal_cpu_interrupt_status(void);
uint32_t gpio_hal_interrupt_source(void);
void gpio_hal_interrupt_set(uint32_t pins);
void gpio_hal_interrupt_clear(uint32_t pins);

// For matrix input, source is a GPIO number or GPIO_MATRIX_INPUT_HIGH/LOW.
// Set via_matrix to false to use the direct IO MUX path for that input signal.
bool gpio_hal_route_input(GpioMatrixInputSignal signal, unsigned source,
                          bool invert, bool via_matrix);
bool gpio_hal_route_output(unsigned pin, GpioMatrixOutputSignal signal,
                           bool invert, bool software_enable,
                           bool invert_enable);

bool gpio_hal_iomux_configure(unsigned pin, GpioHalPadConfig config,
                              bool filter);
// Select the source field for CLK_OUT 1, 2, or 3.
bool gpio_hal_iomux_clock_output(unsigned output, unsigned selection);
bool gpio_hal_iomux_function_clock(GpioIomuxClock source, bool enable);
void gpio_hal_iomux_register_clock_enable(bool enable);
void gpio_hal_matrix_clock_enable(bool enable);

// GPIO12 and GPIO13 share the USB Serial/JTAG pad function.
void gpio_hal_usb_pad_enable(bool enable);
void gpio_hal_usb_pullup(bool override, bool enable);

// Glitch filter channels 0-7. Times are in IO MUX clock cycles.
// Width 63 is reserved. Assign each channel a different input pin.
bool gpio_hal_glitch_filter_configure(unsigned channel, unsigned pin,
                                      unsigned width, unsigned threshold,
                                      bool enable);
// SDM channels 0-3. Signed duty spans -128 (0%) through 0 (~50%) to 127
// (~100%).
bool gpio_hal_sdm_configure(unsigned channel, int8_t duty, uint8_t prescale);
void gpio_hal_sdm_clock_enable(bool enable);

// GPIO ETM channels 0-7. Connect their event/task IDs through the SoC ETM.
// Release the ETM task from a pad before changing its software output or route.
bool gpio_hal_etm_event_configure(unsigned channel, unsigned pin, bool enable);
bool gpio_hal_etm_task_configure(unsigned pin, unsigned channel, bool enable);
// SoC ETM event IDs for rising/falling/any edge; 0 means invalid.
unsigned gpio_hal_etm_event_id(unsigned channel, GpioInterrupt edge);

typedef enum {
  GPIO_ETM_TASK_SET = 0,
  GPIO_ETM_TASK_CLEAR,
  GPIO_ETM_TASK_TOGGLE,
} GpioEtmTask;

// SoC ETM task ID; 0 means invalid.
unsigned gpio_hal_etm_task_id(unsigned channel, GpioEtmTask task);

// LP IO MUX and GPIO0-7. Enable the LP IO clock before use if it was gated.
// Routing a pad to LP IO also makes it available to its analog peripherals.
// Analog use additionally needs a floating pad (input, pulls and output off).
// Deep-sleep wake also requires the PMU wake-source and power-domain setup.
void gpio_hal_lp_clock_enable(bool enable);
void gpio_hal_lp_select(uint32_t pins, bool lp);
bool gpio_hal_lp_iomux_configure(unsigned pin, GpioHalPadConfig config);
bool gpio_hal_lp_configure_pin(unsigned pin, GpioHalLpPinConfig config);
bool gpio_hal_lp_edge_wakeup_clear(unsigned pin);
uint32_t gpio_hal_lp_read_inputs(void);
uint32_t gpio_hal_lp_read_output_latch(void);
uint32_t gpio_hal_lp_read_output_enable(void);
void gpio_hal_lp_write(uint32_t pins, bool high);
void gpio_hal_lp_output_enable(uint32_t pins, bool enable);
uint32_t gpio_hal_lp_interrupt_status(void);
uint32_t gpio_hal_lp_interrupt_source(void);
void gpio_hal_lp_interrupt_set(uint32_t pins);
void gpio_hal_lp_interrupt_clear(uint32_t pins);

// Individual pad hold and the independent PMU hold for either pad group.
bool gpio_hal_pad_hold(unsigned pin, bool hold);
void gpio_hal_pad_hold_all(bool lp, bool hold);

// Access the DATE fields (28 bits, except LP IO which has 31 bits).
bool gpio_hal_read_date(GpioHalBlock block, uint32_t *date);
bool gpio_hal_write_date(GpioHalBlock block, uint32_t date);
