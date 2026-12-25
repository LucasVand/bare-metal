/**
 * @file gpio_hal.h
 * @brief ESP32-C6 GPIO and pad control.
 *
 * Each pin mask uses bit n for GPIO n. Digital operations accept pins 0
 * through 30 and LP operations accept 0 through 7. Higher mask bits are
 * ignored. Check package availability and board connections separately.
 * Configuration calls validate numeric ranges only and leave registers
 * unchanged on failure. Calls take constant time. Serialize changes to shared
 * registers across cores.
 *
 * For software output, select the digital pad and GPIO_IOMUX_FUNCTION_GPIO,
 * route GPIO_MATRIX_OUT_SOFTWARE with software_enable set, write the desired
 * latch value and then enable its driver. For input, enable the pad input
 * buffer before sampling. A held pad retains its previous state until all
 * applicable holds are released.
 */
#pragma once

#include "gpio/gpio_signals.h"
#include <stdbool.h>
#include <stdint.h>

/** Number of digital GPIO indices. The largest valid index is 30. */
#define GPIO_HAL_PIN_COUNT 31u
/** Select all 31 digital GPIO bits. */
#define GPIO_HAL_PIN_MASK UINT32_C(0x7fffffff)
/** Number of pads that can switch to LP control. */
#define GPIO_HAL_LP_PIN_COUNT 8u
/** Select GPIO0 through GPIO7 for LP operations. */
#define GPIO_HAL_LP_PIN_MASK UINT32_C(0xff)

/** Pad driver strength code. Nominal currents describe drive settings. */
typedef enum {
  /** Approximately 5 mA nominal drive strength. */
  GPIO_DRIVE_5MA = 0,
  /** Approximately 10 mA nominal drive strength. */
  GPIO_DRIVE_10MA,
  /** Approximately 20 mA nominal drive strength. */
  GPIO_DRIVE_20MA,
  /** Approximately 40 mA nominal drive strength. */
  GPIO_DRIVE_40MA,
} GpioDrive;

/** Internal bias resistors. The two flags can be combined. */
typedef enum {
  /** Disconnect both internal resistors. */
  GPIO_PULL_NONE = 0,
  /** Bias the pin high. */
  GPIO_PULL_UP = 1,
  /** Bias the pin low. */
  GPIO_PULL_DOWN = 2,
  /** Enable both internal resistors. */
  GPIO_PULL_BOTH = GPIO_PULL_UP | GPIO_PULL_DOWN,
} GpioPull;

/**
 * Edge or level condition. A level can remain asserted after acknowledgement.
 */
typedef enum {
  /** Disable detection. */
  GPIO_INTERRUPT_DISABLED = 0,
  /** Detect a low-to-high transition. */
  GPIO_INTERRUPT_RISING,
  /** Detect a high-to-low transition. */
  GPIO_INTERRUPT_FALLING,
  /** Detect either transition. */
  GPIO_INTERRUPT_ANY_EDGE,
  /** Assert while the pin is low. */
  GPIO_INTERRUPT_LOW,
  /** Assert while the pin is high. */
  GPIO_INTERRUPT_HIGH,
} GpioInterrupt;

/** Input sampling relative to the IO MUX clock. */
typedef enum {
  /** Bypass this sampling stage. */
  GPIO_SYNC_DISABLED = 0,
  /** Sample on falling edges. */
  GPIO_SYNC_FALLING,
  /** Sample on rising edges. */
  GPIO_SYNC_RISING,
} GpioSync;

/** Independent destination bits for digital GPIO interrupts. */
typedef enum {
  /** Disable both CPU routes. */
  GPIO_IRQ_ROUTE_NONE = 0,
  /** Enable regular GPIO interrupt delivery. */
  GPIO_IRQ_ROUTE_CPU = 1,
  /** Set the non-maskable route bit. Its matrix slot is reserved on C6. */
  GPIO_IRQ_ROUTE_NMI = 2,
  /** Set both route bits. The non-maskable matrix slot is reserved. */
  GPIO_IRQ_ROUTE_BOTH = GPIO_IRQ_ROUTE_CPU | GPIO_IRQ_ROUTE_NMI,
} GpioIrqRoute;

/** Electrical settings shared by active and light-sleep configurations. */
typedef struct {
  /** Enable the input buffer for sampling the pad. */
  bool input_enable;
  /** Internal pull resistors. Select GPIO_PULL_NONE for external bias only. */
  GpioPull pull;
  /** Output driver strength. */
  GpioDrive drive;
} GpioHalPadState;

/**
 * Alternate pad state for light sleep. Configure power management pad
 * selection too.
 */
typedef struct {
  /** Apply the alternate state during light sleep. */
  bool enable;
  /** Allow output drive during light sleep. */
  bool output_enable;
  /** Sleep input, pull and drive settings. */
  GpioHalPadState pad;
} GpioHalSleepConfig;

/**
 * Select the signal function and both electrical states. Both states must have
 * valid drive and pull settings even if the sleep override is disabled.
 *
 * Digital function 1 selects the matrix on every available pin. For direct
 * connections use these pin assignments.
 * - Function 0 on GPIO4 through GPIO7 selects MTMS, MTDI, MTCK and MTDO
 *     respectively. GPIO16 and GPIO17 select UART0 TX and RX.
 * - Function 0 on GPIO18 through GPIO23 selects SDIO command, clock and data
 *     lines 0 through 3. GPIO24, 25, 26, 28, 29 and 30 select SPI CS0, Q, WP,
 *     HD, CLK and D. Check flash wiring before using those pins.
 * - Function 2 on GPIO2, 4, 5, 6 and 7 selects FSPI Q, HD, WP, CLK and D.
 *     GPIO16 through GPIO21 select FSPI CS0 through CS5. No function 3
 *     assignment is specified.
 * - LP function 0 selects LP GPIO. LP function 1 on GPIO0 through GPIO5
 *     selects LP UART DTR, DSR, RTS, CTS, RX and TX. GPIO6 and GPIO7 select LP
 *     I2C SDA and SCL.
 * - GPIO0 through GPIO6 also support ADC1 channels 0 through 6. GPIO0 and
 *     GPIO1 share the 32 kHz crystal pins. Disable digital drive, input and
 *     pulls for analog operation.
 */
typedef struct {
  /**
   * Digital function 0 through 3 or LP function 0 or 1. The pin determines
   * which peripheral occupies each alternate function.
   */
  unsigned function;
  /** Settings during normal operation. */
  GpioHalPadState active;
  /** Alternate settings while asleep. */
  GpioHalSleepConfig sleep;
} GpioHalPadConfig;

/**
 * Digital output driver and input timing. Interrupt routing is configured
 * separately.
 */
typedef struct {
  /**
   * True drives low and releases high. Supply a pull-up for a defined high
   * level. False uses push-pull drive.
   */
  bool open_drain;
  /** First IO MUX input sampling stage. */
  GpioSync sync_first;
  /** Second IO MUX input sampling stage. */
  GpioSync sync_second;
  /** Allow the pin interrupt condition to wake light sleep. */
  bool light_sleep_wakeup;
} GpioHalPinConfig;

/** LP IO wake and interrupt settings for one of the eight LP pads. */
typedef struct {
  /**
   * True drives low and releases high. Supply a pull-up for a defined high
   * level. False uses push-pull drive.
   */
  bool open_drain;
  /** Trigger condition for the LP pin. */
  GpioInterrupt interrupt;
  /**
   * Enable pin wake detection. Enable the corresponding PMU source and retain
   * the pad domain separately.
   */
  bool wakeup;
} GpioHalLpPinConfig;

/** Source for IO MUX timing. The register access clock is separate. */
typedef enum {
  /** Disconnect the clock source. */
  GPIO_IOMUX_CLOCK_NONE = 0,
  /** Use the 80 MHz PLL output. */
  GPIO_IOMUX_CLOCK_PLL_80MHZ,
  /** Use the internal fast RC oscillator. */
  GPIO_IOMUX_CLOCK_RC_FAST,
  /** Use the crystal clock. */
  GPIO_IOMUX_CLOCK_XTAL,
} GpioIomuxClock;

/**
 * Select the revision field for gpio_hal_read_date() and
 * gpio_hal_write_date().
 */
typedef enum {
  /** Digital GPIO and signal routing. */
  GPIO_HAL_BLOCK_MATRIX,
  /** Digital pad functions. */
  GPIO_HAL_BLOCK_IOMUX,
  /** Sigma-delta, filters and ETM. */
  GPIO_HAL_BLOCK_EXTENSION,
  /** Low-power GPIO and pad functions. */
  GPIO_HAL_BLOCK_LP_IO,
} GpioHalBlock;

/** Pad function codes, fixed matrix inputs and boot strap masks. */
enum {
  /** Select digital GPIO matrix operation. */
  GPIO_IOMUX_FUNCTION_GPIO = 1,
  /** Select LP GPIO operation. */
  GPIO_LP_IOMUX_FUNCTION_GPIO = 0,
  /** Select the corresponding I2S clock output. */
  GPIO_IOMUX_CLOCK_OUT_I2S = 0,
  /** Constant high matrix input before inversion. */
  GPIO_MATRIX_INPUT_HIGH = 0x38,
  /** Constant low matrix input before inversion. */
  GPIO_MATRIX_INPUT_LOW = 0x3c,
  /** Bit 2 holds GPIO8 sampled at reset. */
  GPIO_STRAP_GPIO8 = 1u << 2,
  /** Bit 3 holds GPIO9 sampled at reset. */
  GPIO_STRAP_GPIO9 = 1u << 3,
  /** Bit 4 holds GPIO15 sampled at reset. */
  GPIO_STRAP_GPIO15 = 1u << 4,
  /** Bit 5 holds GPIO4 sampled at reset. */
  GPIO_STRAP_GPIO4 = 1u << 5,
  /** Bit 6 holds GPIO5 sampled at reset. */
  GPIO_STRAP_GPIO5 = 1u << 6,
};

/**
 * @brief Sample the digital pad inputs.
 * @return Bitmap of high levels on inputs with their buffers enabled.
 */
uint32_t gpio_hal_read_inputs(void);

/**
 * @brief Read the digital output latch independently of pad routing.
 * @return Bitmap of programmed high values, including disabled outputs.
 */
uint32_t gpio_hal_read_output_latch(void);

/**
 * @brief Read the digital driver enable register.
 * @return Bitmap of enabled outputs. A peripheral may control the actual
 * driver.
 */
uint32_t gpio_hal_read_output_enable(void);

/**
 * @brief Change selected digital output latch bits in one mask write.
 * @param pins Pins 0 through 30 as a bitmask.
 * @param high True sets all selected bits, false clears them.
 */
void gpio_hal_write(uint32_t pins, bool high);

/**
 * @brief Change selected digital output drivers without changing their
 * latches.
 * @param pins Pins 0 through 30 as a bitmask.
 * @param enable True enables and false disables the selected drivers.
 */
void gpio_hal_output_enable(uint32_t pins, bool enable);

/**
 * @brief Read boot strap samples without sampling live GPIO levels.
 * @return GPIO_STRAP_GPIO* flags for pins 8, 9, 15, 4 and 5.
 */
uint32_t gpio_hal_read_straps(void);

/**
 * @brief Set drive mode, sampling and light-sleep wake while preserving
 * interrupt configuration.
 * @param pin Digital pin number.
 * @param config Pin settings for both sampling stages.
 * @return False for an invalid pin or sampling code.
 */
bool gpio_hal_configure_pin(unsigned pin, GpioHalPinConfig config);

/**
 * @brief Set trigger and delivery for a digital pin. Configure the CPU route
 * separately.
 * @param pin Digital pin number.
 * @param type Condition to detect.
 * @param route Destination bits.
 * @return False for an invalid pin, trigger or route.
 */
bool gpio_hal_configure_interrupt(unsigned pin, GpioInterrupt type,
                                  GpioIrqRoute route);

/**
 * @brief Change only the regular CPU route bit, preserving trigger and NMI
 * settings.
 * @param pin Digital pin number.
 * @param enable True enables delivery.
 * @return False for an invalid pin.
 */
bool gpio_hal_cpu_interrupt_enable(unsigned pin, bool enable);

/**
 * @brief Read latched digital pin events without clearing them.
 * @return One set bit per pending pin.
 */
uint32_t gpio_hal_interrupt_status(void);

/**
 * @brief Read the regular CPU GPIO interrupt bitmap.
 * @return Pins presented to the CPU after routing.
 */
uint32_t gpio_hal_cpu_interrupt_status(void);

/**
 * @brief Read the digital interrupt source signals.
 * @return Current source bitmap before status latching.
 */
uint32_t gpio_hal_interrupt_source(void);

/**
 * @brief Set selected digital interrupt status bits by software.
 * @param pins Pin mask. Zero bits leave existing flags unchanged.
 */
void gpio_hal_interrupt_set(uint32_t pins);

/**
 * @brief Acknowledge selected digital pin events. A level trigger can reassert
 * immediately.
 * @param pins Mask of flags to clear. Other pins are unaffected.
 */
void gpio_hal_interrupt_clear(uint32_t pins);

/**
 * @brief Select a peripheral input path. Configure the pad separately.
 * @param signal Matrix input index 0 through 127.
 * @param source Digital pin or GPIO_MATRIX_INPUT_HIGH or
 *     GPIO_MATRIX_INPUT_LOW.
 * @param invert Invert the selected matrix signal.
 * @param via_matrix False selects direct IO MUX input and ignores source and
 *     invert.
 * @return False for an invalid signal or selected matrix source.
 */
bool gpio_hal_route_input(GpioMatrixInputSignal signal, unsigned source,
                          bool invert, bool via_matrix);

/**
 * @brief Connect a pin to an output signal. Select the GPIO matrix function on
 * the pad separately.
 * @param pin Digital pin number.
 * @param signal Peripheral output 0 through 127 or GPIO_MATRIX_OUT_SOFTWARE.
 * @param invert Invert output data.
 * @param software_enable True takes driver enable from the GPIO bitmap, false
 *     from the peripheral.
 * @param invert_enable Invert the selected enable signal.
 * @return False for an invalid pin or signal.
 */
bool gpio_hal_route_output(unsigned pin, GpioMatrixOutputSignal signal,
                           bool invert, bool software_enable,
                           bool invert_enable);

/**
 * @brief Program the digital pad and its fixed input filter.
 * @param pin Digital pin number.
 * @param config Function 0 through 3 and both pad states.
 * @param filter Enable the fixed input filter independently of the eight
 *     programmable filters.
 * @return False for an invalid pin, function, pull or drive code.
 */
bool gpio_hal_iomux_configure(unsigned pin, GpioHalPadConfig config,
                              bool filter);

/**
 * @brief Select a clock signal for an output. Route that signal to a pad
 * separately.
 * @param output Clock output 1, 2 or 3.
 * @param selection Five-bit selector. Use GPIO_IOMUX_CLOCK_OUT_I2S for I2S.
 * @return False for an invalid output or a value above 31.
 */
bool gpio_hal_iomux_clock_output(unsigned output, unsigned selection);

/**
 * @brief Configure IO MUX timing for synchronization and filtering.
 * @param source Input clock selection.
 * @param enable True opens the gate. Select a running source too.
 * @return False for an invalid source.
 */
bool gpio_hal_iomux_function_clock(GpioIomuxClock source, bool enable);

/**
 * @brief Control APB access to IO MUX registers.
 * @param enable True supplies the register clock.
 */
void gpio_hal_iomux_register_clock_enable(bool enable);

/**
 * @brief Select free-running digital GPIO clock operation.
 * @param enable True keeps the clock running. False permits gating.
 */
void gpio_hal_matrix_clock_enable(bool enable);

/**
 * @brief Switch the USB function on GPIO12 and GPIO13. Disabling it may
 * disconnect the console or debugger.
 * @param enable True assigns the pads to USB.
 */
void gpio_hal_usb_pad_enable(bool enable);

/**
 * @brief Configure software control of the USB pulls and the D+ pull-up.
 * @param override True overrides hardware control of both USB pins.
 * @param enable D+ pull-up state during override.
 */
void gpio_hal_usb_pullup(bool override, bool enable);

/**
 * @brief Set a programmable input filter. Assign each active channel a
 * distinct pin.
 * @param channel Channel 0 through 7.
 * @param pin Digital pin number.
 * @param width Window code 0 through 62, giving width + 1 IO MUX cycles.
 * @param threshold Output changes after threshold + 1 mismatches in that
 *     window. Use 0 through width.
 * @param enable True activates filtering.
 * @return False for invalid channel, pin or timing.
 */
bool gpio_hal_glitch_filter_configure(unsigned channel, unsigned pin,
                                      unsigned width, unsigned threshold,
                                      bool enable);

/**
 * @brief Configure sigma-delta modulation. Enable its clock and route the
 * output separately.
 * @param channel Channel 0 through 3.
 * @param duty Signed code. Average high fraction is (duty + 128) / 256.
 * @param prescale Eight-bit IO MUX clock divider code.
 * @return False for an invalid channel.
 */
bool gpio_hal_sdm_configure(unsigned channel, int8_t duty, uint8_t prescale);

/**
 * @brief Gate the clock shared by all four modulators.
 * @param enable True enables the modulator clock.
 */
void gpio_hal_sdm_clock_enable(bool enable);

/**
 * @brief Select a pin for an event task matrix channel. Route its event ID
 * separately.
 * @param channel Channel 0 through 7.
 * @param pin Digital pin number.
 * @param enable True enables event generation.
 * @return False for an invalid channel or pin.
 */
bool gpio_hal_etm_event_configure(unsigned channel, unsigned pin, bool enable);

/**
 * @brief Assign a channel's output actions to a pin. Disable the assignment
 * before changing software output or routing.
 * @param pin Digital pin number.
 * @param channel Channel 0 through 7.
 * @param enable True enables hardware actions.
 * @return False for an invalid channel or pin.
 */
bool gpio_hal_etm_task_configure(unsigned pin, unsigned channel, bool enable);

/**
 * @brief Resolve a GPIO edge to a system ETM event number.
 * @param channel Channel 0 through 7.
 * @param edge Rising, falling or either edge.
 * @return IDs 1 through 8, 9 through 16 or 17 through 24 respectively. Zero
 * indicates invalid arguments.
 */
unsigned gpio_hal_etm_event_id(unsigned channel, GpioInterrupt edge);

/** GPIO action performed on a routed event task matrix trigger. */
typedef enum {
  /** Drive the assigned output high. */
  GPIO_ETM_TASK_SET = 0,
  /** Drive the assigned output low. */
  GPIO_ETM_TASK_CLEAR,
  /** Invert the assigned output. */
  GPIO_ETM_TASK_TOGGLE,
} GpioEtmTask;

/**
 * @brief Resolve an output operation to a system ETM task number.
 * @param channel Channel 0 through 7.
 * @param task Set, clear or toggle.
 * @return IDs 1 through 8, 9 through 16 or 17 through 24 respectively. Zero
 * indicates invalid arguments.
 */
unsigned gpio_hal_etm_task_id(unsigned channel, GpioEtmTask task);

/**
 * @brief Control the LP IO clock before accessing LP pins.
 * @param enable True sets the LP IO clock bit. False clears it.
 */
void gpio_hal_lp_clock_enable(bool enable);

/**
 * @brief Change pad ownership. For analog use disable the digital input,
 * output and both pulls as well.
 * @param pins Mask of GPIO0 through GPIO7.
 * @param lp True selects LP IO MUX, false selects digital IO MUX.
 */
void gpio_hal_lp_select(uint32_t pins, bool lp);

/**
 * @brief Program an LP pad after selecting LP ownership.
 * @param pin Pin 0 through 7.
 * @param config LP function 0 or 1 and both pad states.
 * @return False for invalid pin, function, pull or drive code.
 */
bool gpio_hal_lp_iomux_configure(unsigned pin, GpioHalPadConfig config);

/**
 * @brief Set LP drive mode, interrupt and wake condition.
 * @param pin Pin 0 through 7.
 * @param config LP pin configuration.
 * @return False for invalid pin or trigger.
 */
bool gpio_hal_lp_configure_pin(unsigned pin, GpioHalLpPinConfig config);

/**
 * @brief Change only the wake-enable bit for an LP pin.
 * @param pin Pin 0 through 7.
 * @param enable True enables wake/detection. False disables it.
 * @return False for an invalid LP pin.
 */
bool gpio_hal_lp_interrupt_enable(unsigned pin, bool enable);

/**
 * @brief Acknowledge a latched edge wake event while retaining pin
 * configuration.
 * @param pin Pin 0 through 7.
 * @return False for an invalid LP pin.
 */
bool gpio_hal_lp_edge_wakeup_clear(unsigned pin);

/**
 * @brief Sample the LP pad inputs.
 * @return Bitmap of high levels on inputs with their buffers enabled.
 */
uint32_t gpio_hal_lp_read_inputs(void);

/**
 * @brief Read the LP output latch independently of pad routing.
 * @return Bitmap of programmed high values, including disabled outputs.
 */
uint32_t gpio_hal_lp_read_output_latch(void);

/**
 * @brief Read the LP driver enable register.
 * @return Bitmap of enabled outputs. A peripheral may control the actual
 * driver.
 */
uint32_t gpio_hal_lp_read_output_enable(void);

/**
 * @brief Change selected LP output latch bits in one mask write.
 * @param pins Pins 0 through 7 as a bitmask.
 * @param high True sets all selected bits, false clears them.
 */
void gpio_hal_lp_write(uint32_t pins, bool high);

/**
 * @brief Change selected LP output drivers without changing their latches.
 * @param pins Pins 0 through 7 as a bitmask.
 * @param enable True enables and false disables the selected drivers.
 */
void gpio_hal_lp_output_enable(uint32_t pins, bool enable);

/**
 * @brief Read latched LP pin events without clearing them.
 * @return One set bit per pending pin.
 */
uint32_t gpio_hal_lp_interrupt_status(void);

/**
 * @brief Read the LP interrupt source signals.
 * @return Current source bitmap before status latching.
 */
uint32_t gpio_hal_lp_interrupt_source(void);

/**
 * @brief Set selected LP interrupt status bits by software.
 * @param pins Pin mask. Zero bits leave existing flags unchanged.
 */
void gpio_hal_lp_interrupt_set(uint32_t pins);

/**
 * @brief Acknowledge selected LP pin events. A level trigger can reassert
 * immediately.
 * @param pins Mask of flags to clear. Other pins are unaffected.
 */
void gpio_hal_lp_interrupt_clear(uint32_t pins);

/**
 * @brief Latch or release one pad's configuration. A group hold can keep it
 * latched independently.
 * @param pin Digital pin number.
 * @param hold True holds the current state. False releases the individual
 *     hold.
 * @return False for an invalid pin.
 */
bool gpio_hal_pad_hold(unsigned pin, bool hold);

/**
 * @brief Apply or release the independent power management group hold.
 * @param lp True selects LP pads, false selects digital pads.
 * @param hold True holds the group, false releases it.
 */
void gpio_hal_pad_hold_all(bool lp, bool hold);

/**
 * @brief Read a hardware revision field.
 * @param block Register bank.
 * @param date Writable result pointer. Unchanged on failure.
 * @return False for an invalid block or null pointer.
 */
bool gpio_hal_read_date(GpioHalBlock block, uint32_t *date);

/**
 * @brief Replace the writable revision field.
 * @param block Register bank.
 * @param date Unsigned 31-bit value for LP IO or 28-bit value otherwise.
 * @return False for an invalid block or a value that exceeds the field.
 */
bool gpio_hal_write_date(GpioHalBlock block, uint32_t date);
