#include "gpio/gpio_hal.h"
#include "gpio_regs.h"
#include "pmu_hal.h"
#include "interrupt/interrupt_hal.h"

enum {
  GPIO_MATRIX_SIGNAL_COUNT = 128,
  GPIO_FILTER_CHANNELS = 8,
  GPIO_ETM_CHANNELS = 8,
  GPIO_SDM_CHANNELS = 4,
};

static void update_bits(uintptr_t address, uint32_t mask, uint32_t value) {
  bool enabled = interrupt_global_save_disable();
  uint32_t old = GPIO_MMIO(address);
  GPIO_MMIO(address) = (old & ~mask) | (value & mask);
  interrupt_global_restore(enabled);
}

static void enable_bits(uintptr_t address, uint32_t mask, bool enable) {
  update_bits(address, mask, enable ? mask : 0);
}

uint32_t gpio_hal_read_inputs(void) {
  return GPIO_MMIO(GPIO_IN) & GPIO_HAL_PIN_MASK;
}

uint32_t gpio_hal_read_output_latch(void) {
  return GPIO_MMIO(GPIO_OUT) & GPIO_HAL_PIN_MASK;
}

uint32_t gpio_hal_read_output_enable(void) {
  return GPIO_MMIO(GPIO_ENABLE) & GPIO_HAL_PIN_MASK;
}

void gpio_hal_write(uint32_t pins, bool high) {
  GPIO_MMIO(high ? GPIO_OUT_SET : GPIO_OUT_CLEAR) = pins & GPIO_HAL_PIN_MASK;
}

void gpio_hal_output_enable(uint32_t pins, bool enable) {
  GPIO_MMIO(enable ? GPIO_ENABLE_SET : GPIO_ENABLE_CLEAR) =
      pins & GPIO_HAL_PIN_MASK;
}

uint32_t gpio_hal_read_straps(void) {
  return GPIO_MMIO(GPIO_STRAP) &
         (GPIO_STRAP_GPIO8 | GPIO_STRAP_GPIO9 | GPIO_STRAP_GPIO15 |
          GPIO_STRAP_GPIO4 | GPIO_STRAP_GPIO5);
}

bool gpio_hal_configure_pin(unsigned pin, GpioHalPinConfig config) {
  if (pin >= GPIO_HAL_PIN_COUNT ||
      (unsigned)config.sync_first > GPIO_SYNC_RISING ||
      (unsigned)config.sync_second > GPIO_SYNC_RISING) {
    return false;
  }
  uint32_t value = ((uint32_t)config.sync_first << GPIO_PIN_SYNC1_SHIFT) |
                   ((uint32_t)config.sync_second << GPIO_PIN_SYNC2_SHIFT) |
                   (config.open_drain ? GPIO_PIN_OPEN_DRAIN : 0) |
                   (config.light_sleep_wakeup ? GPIO_PIN_WAKEUP : 0);
  update_bits(GPIO_PIN(pin), GPIO_PIN_CONFIG_MASK, value);
  return true;
}

bool gpio_hal_configure_interrupt(unsigned pin, GpioInterrupt type,
                                  GpioIrqRoute route) {
  if (pin >= GPIO_HAL_PIN_COUNT || (unsigned)type > GPIO_INTERRUPT_HIGH ||
      (unsigned)route > GPIO_IRQ_ROUTE_BOTH) {
    return false;
  }
  uint32_t value = ((uint32_t)type << GPIO_PIN_INT_SHIFT) |
                   ((uint32_t)route << GPIO_PIN_ROUTE_SHIFT);
  update_bits(GPIO_PIN(pin), GPIO_PIN_INT_MASK | GPIO_PIN_ROUTE_MASK, value);
  return true;
}

bool gpio_hal_cpu_interrupt_enable(unsigned pin, bool enable) {
  if (pin >= GPIO_HAL_PIN_COUNT) {
    return false;
  }
  enable_bits(GPIO_PIN(pin), GPIO_PIN_CPU_INT, enable);
  return true;
}

uint32_t gpio_hal_interrupt_status(void) {
  return GPIO_MMIO(GPIO_STATUS) & GPIO_HAL_PIN_MASK;
}

uint32_t gpio_hal_cpu_interrupt_status(void) {
  return GPIO_MMIO(GPIO_CPU_INT) & GPIO_HAL_PIN_MASK;
}

uint32_t gpio_hal_interrupt_source(void) {
  return GPIO_MMIO(GPIO_STATUS_NEXT) & GPIO_HAL_PIN_MASK;
}

void gpio_hal_interrupt_set(uint32_t pins) {
  GPIO_MMIO(GPIO_STATUS_SET) = pins & GPIO_HAL_PIN_MASK;
}

void gpio_hal_interrupt_clear(uint32_t pins) {
  GPIO_MMIO(GPIO_STATUS_CLEAR) = pins & GPIO_HAL_PIN_MASK;
}

bool gpio_hal_route_input(GpioMatrixInputSignal signal, unsigned source,
                          bool invert, bool via_matrix) {
  if ((unsigned)signal >= GPIO_MATRIX_SIGNAL_COUNT) {
    return false;
  }
  uint32_t value = 0;
  if (via_matrix) {
    if (source >= GPIO_HAL_PIN_COUNT && source != GPIO_MATRIX_INPUT_HIGH &&
        source != GPIO_MATRIX_INPUT_LOW) {
      return false;
    }
    value =
        source | (invert ? GPIO_MATRIX_IN_INVERT : 0) | GPIO_MATRIX_IN_ENABLE;
  }
  GPIO_MMIO(GPIO_MATRIX_IN(signal)) = value;
  return true;
}

bool gpio_hal_route_output(unsigned pin, GpioMatrixOutputSignal signal,
                           bool invert, bool software_enable,
                           bool invert_enable) {
  if (pin >= GPIO_HAL_PIN_COUNT ||
      (unsigned)signal > GPIO_MATRIX_OUT_SOFTWARE) {
    return false;
  }
  GPIO_MMIO(GPIO_MATRIX_OUT(pin)) =
      (uint32_t)signal | (invert ? GPIO_MATRIX_OUT_INVERT : 0) |
      (software_enable ? GPIO_MATRIX_OUT_ENABLE_FROM_GPIO : 0) |
      (invert_enable ? GPIO_MATRIX_OUT_INVERT_ENABLE : 0);
  return true;
}

static bool pad_state_valid(GpioHalPadState state) {
  return (unsigned)state.pull <= GPIO_PULL_BOTH &&
         (unsigned)state.drive <= GPIO_DRIVE_40MA;
}

static uint32_t pad_state_bits(GpioHalPadState state) {
  return ((uint32_t)state.drive << GPIO_PAD_DRIVE_SHIFT) |
         (state.input_enable ? GPIO_PAD_INPUT : 0) |
         ((state.pull & GPIO_PULL_UP) ? GPIO_PAD_PULL_UP : 0) |
         ((state.pull & GPIO_PULL_DOWN) ? GPIO_PAD_PULL_DOWN : 0);
}

static uint32_t pad_config_bits(GpioHalPadConfig config) {
  return ((uint32_t)config.function << GPIO_PAD_FUNCTION_SHIFT) |
         (pad_state_bits(config.active) << GPIO_PAD_ACTIVE_SHIFT) |
         (pad_state_bits(config.sleep.pad) << GPIO_PAD_SLEEP_SHIFT) |
         (config.sleep.enable ? GPIO_PAD_SLEEP_SELECT : 0) |
         (config.sleep.output_enable ? GPIO_PAD_SLEEP_OUTPUT : 0);
}

bool gpio_hal_iomux_configure(unsigned pin, GpioHalPadConfig config,
                              bool filter) {
  if (pin >= GPIO_HAL_PIN_COUNT || config.function > 3 ||
      !pad_state_valid(config.active) || !pad_state_valid(config.sleep.pad)) {
    return false;
  }
  GPIO_MMIO(IO_MUX_PAD(pin)) =
      pad_config_bits(config) | (filter ? GPIO_PAD_FILTER : 0);
  return true;
}

bool gpio_hal_iomux_clock_output(unsigned output, unsigned selection) {
  if (output < 1 || output > 3 || selection > IO_MUX_CLOCK_OUT_MASK) {
    return false;
  }
  unsigned shift = 5u * (output - 1u);
  update_bits(IO_MUX_PIN_CTRL, IO_MUX_CLOCK_OUT_MASK << shift,
              selection << shift);
  return true;
}

bool gpio_hal_iomux_function_clock(GpioIomuxClock source, bool enable) {
  if ((unsigned)source > GPIO_IOMUX_CLOCK_XTAL) {
    return false;
  }
  update_bits(PCR_IOMUX_CLOCK_CONF,
              (3u << PCR_IOMUX_CLOCK_SOURCE_SHIFT) |
                  PCR_IOMUX_FUNCTION_CLOCK_ENABLE,
              ((uint32_t)source << PCR_IOMUX_CLOCK_SOURCE_SHIFT) |
                  (enable ? PCR_IOMUX_FUNCTION_CLOCK_ENABLE : 0));
  return true;
}

void gpio_hal_iomux_register_clock_enable(bool enable) {
  enable_bits(PCR_IOMUX_CONF, PCR_IOMUX_REGISTER_CLOCK_ENABLE, enable);
}

void gpio_hal_matrix_clock_enable(bool enable) {
  enable_bits(GPIO_CLOCK_GATE, 1u, enable);
}

void gpio_hal_usb_pad_enable(bool enable) {
  enable_bits(USB_SERIAL_JTAG_CONF0, USB_PAD_ENABLE, enable);
}

void gpio_hal_usb_pullup(bool override, bool enable) {
  update_bits(USB_SERIAL_JTAG_CONF0, USB_PAD_PULL_OVERRIDE | USB_DP_PULLUP,
              (override ? USB_PAD_PULL_OVERRIDE : 0) |
                  (enable ? USB_DP_PULLUP : 0));
}

bool gpio_hal_glitch_filter_configure(unsigned channel, unsigned pin,
                                      unsigned width, unsigned threshold,
                                      bool enable) {
  if (channel >= GPIO_FILTER_CHANNELS || pin >= GPIO_HAL_PIN_COUNT ||
      width > 62 || threshold > width) {
    return false;
  }
  GPIO_MMIO(GPIO_EXT_FILTER(channel)) =
      (width << GPIO_EXT_FILTER_WIDTH_SHIFT) |
      (threshold << GPIO_EXT_FILTER_THRESHOLD_SHIFT) |
      (pin << GPIO_EXT_FILTER_PIN_SHIFT) |
      (enable ? GPIO_EXT_FILTER_ENABLE : 0);
  return true;
}

bool gpio_hal_sdm_configure(unsigned channel, int8_t duty, uint8_t prescale) {
  if (channel >= GPIO_SDM_CHANNELS) {
    return false;
  }
  GPIO_MMIO(GPIO_EXT_SDM(channel)) =
      ((uint32_t)prescale << GPIO_EXT_SDM_PRESCALE_SHIFT) | (uint8_t)duty;
  return true;
}

void gpio_hal_sdm_clock_enable(bool enable) {
  enable_bits(GPIO_EXT_SDM_MISC, GPIO_EXT_SDM_CLOCK_ENABLE, enable);
}

bool gpio_hal_etm_event_configure(unsigned channel, unsigned pin, bool enable) {
  if (channel >= GPIO_ETM_CHANNELS || pin >= GPIO_HAL_PIN_COUNT) {
    return false;
  }
  GPIO_MMIO(GPIO_EXT_ETM_EVENT(channel)) =
      pin | (enable ? GPIO_EXT_ETM_EVENT_ENABLE : 0);
  return true;
}

bool gpio_hal_etm_task_configure(unsigned pin, unsigned channel, bool enable) {
  if (pin >= GPIO_HAL_PIN_COUNT || channel >= GPIO_ETM_CHANNELS) {
    return false;
  }
  unsigned shift = GPIO_EXT_ETM_TASK_FIELD_SHIFT(pin);
  uint32_t value = (channel << GPIO_EXT_ETM_TASK_SELECT_SHIFT) |
                   (enable ? GPIO_EXT_ETM_TASK_ENABLE : 0);
  update_bits(GPIO_EXT_ETM_TASK(pin), GPIO_EXT_ETM_TASK_FIELD_MASK << shift,
              value << shift);
  return true;
}

unsigned gpio_hal_etm_event_id(unsigned channel, GpioInterrupt edge) {
  if (channel >= GPIO_ETM_CHANNELS || edge < GPIO_INTERRUPT_RISING ||
      edge > GPIO_INTERRUPT_ANY_EDGE) {
    return 0;
  }
  return channel + 1u + GPIO_ETM_CHANNELS * (edge - GPIO_INTERRUPT_RISING);
}

unsigned gpio_hal_etm_task_id(unsigned channel, GpioEtmTask task) {
  if (channel >= GPIO_ETM_CHANNELS || (unsigned)task > GPIO_ETM_TASK_TOGGLE) {
    return 0;
  }
  return channel + 1u + GPIO_ETM_CHANNELS * task;
}

void gpio_hal_lp_clock_enable(bool enable) {
  enable_bits(LP_PERI_CLOCK_ENABLE, LP_PERI_IO_CLOCK_ENABLE, enable);
}

void gpio_hal_lp_select(uint32_t pins, bool lp) {
  enable_bits(LP_AON_GPIO_MUX, pins & GPIO_HAL_LP_PIN_MASK, lp);
}

bool gpio_hal_lp_iomux_configure(unsigned pin, GpioHalPadConfig config) {
  if (pin >= GPIO_HAL_LP_PIN_COUNT || config.function > 1 ||
      !pad_state_valid(config.active) || !pad_state_valid(config.sleep.pad)) {
    return false;
  }
  GPIO_MMIO(LP_IO_PAD(pin)) = pad_config_bits(config);
  return true;
}

bool gpio_hal_lp_configure_pin(unsigned pin, GpioHalLpPinConfig config) {
  if (pin >= GPIO_HAL_LP_PIN_COUNT ||
      (unsigned)config.interrupt > GPIO_INTERRUPT_HIGH) {
    return false;
  }
  GPIO_MMIO(LP_IO_PIN(pin)) =
      ((uint32_t)config.interrupt << LP_IO_PIN_INT_SHIFT) |
      (config.open_drain ? LP_IO_PIN_OPEN_DRAIN : 0) |
      (config.wakeup ? LP_IO_PIN_WAKEUP : 0);
  return true;
}

bool gpio_hal_lp_interrupt_enable(unsigned pin, bool enable) {
  if (pin >= GPIO_HAL_LP_PIN_COUNT) {
    return false;
  }
  enable_bits(LP_IO_PIN(pin), LP_IO_PIN_WAKEUP, enable);
  return true;
}

bool gpio_hal_lp_edge_wakeup_clear(unsigned pin) {
  if (pin >= GPIO_HAL_LP_PIN_COUNT) {
    return false;
  }
  // The clear strobe shares a register with read/write pin configuration.
  enable_bits(LP_IO_PIN(pin), LP_IO_PIN_EDGE_WAKE_CLEAR, true);
  return true;
}

uint32_t gpio_hal_lp_read_inputs(void) {
  return GPIO_MMIO(LP_IO_IN) & GPIO_HAL_LP_PIN_MASK;
}

uint32_t gpio_hal_lp_read_output_latch(void) {
  return GPIO_MMIO(LP_IO_OUT) & GPIO_HAL_LP_PIN_MASK;
}

uint32_t gpio_hal_lp_read_output_enable(void) {
  return GPIO_MMIO(LP_IO_ENABLE) & GPIO_HAL_LP_PIN_MASK;
}

void gpio_hal_lp_write(uint32_t pins, bool high) {
  GPIO_MMIO(high ? LP_IO_OUT_SET : LP_IO_OUT_CLEAR) =
      pins & GPIO_HAL_LP_PIN_MASK;
}

void gpio_hal_lp_output_enable(uint32_t pins, bool enable) {
  GPIO_MMIO(enable ? LP_IO_ENABLE_SET : LP_IO_ENABLE_CLEAR) =
      pins & GPIO_HAL_LP_PIN_MASK;
}

uint32_t gpio_hal_lp_interrupt_status(void) {
  return GPIO_MMIO(LP_IO_STATUS) & GPIO_HAL_LP_PIN_MASK;
}

uint32_t gpio_hal_lp_interrupt_source(void) {
  return GPIO_MMIO(LP_IO_STATUS_NEXT) & GPIO_HAL_LP_PIN_MASK;
}

void gpio_hal_lp_interrupt_set(uint32_t pins) {
  GPIO_MMIO(LP_IO_STATUS_SET) = pins & GPIO_HAL_LP_PIN_MASK;
}

void gpio_hal_lp_interrupt_clear(uint32_t pins) {
  GPIO_MMIO(LP_IO_STATUS_CLEAR) = pins & GPIO_HAL_LP_PIN_MASK;
}

bool gpio_hal_pad_hold(unsigned pin, bool hold) {
  if (pin >= GPIO_HAL_PIN_COUNT) {
    return false;
  }
  enable_bits(LP_AON_GPIO_HOLD, 1u << pin, hold);
  return true;
}

void gpio_hal_pad_hold_all(bool lp, bool hold) {
  pmu_hal_pad_hold_all(lp, hold);
}

static const uintptr_t date_registers[] = {
    [GPIO_HAL_BLOCK_MATRIX] = GPIO_DATE,
    [GPIO_HAL_BLOCK_IOMUX] = IO_MUX_DATE,
    [GPIO_HAL_BLOCK_EXTENSION] = GPIO_EXT_DATE,
    [GPIO_HAL_BLOCK_LP_IO] = LP_IO_DATE,
};

bool gpio_hal_read_date(GpioHalBlock block, uint32_t *date) {
  if ((unsigned)block >= sizeof(date_registers) / sizeof(date_registers[0]) ||
      !date) {
    return false;
  }
  uint32_t mask =
      block == GPIO_HAL_BLOCK_LP_IO ? LP_IO_DATE_MASK : GPIO_DATE_MASK;
  *date = GPIO_MMIO(date_registers[block]) & mask;
  return true;
}

bool gpio_hal_write_date(GpioHalBlock block, uint32_t date) {
  uint32_t mask =
      block == GPIO_HAL_BLOCK_LP_IO ? LP_IO_DATE_MASK : GPIO_DATE_MASK;
  if ((unsigned)block >= sizeof(date_registers) / sizeof(date_registers[0]) ||
      date > mask) {
    return false;
  }
  GPIO_MMIO(date_registers[block]) = date;
  return true;
}
