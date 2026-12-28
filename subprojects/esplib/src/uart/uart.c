

#include "cores/hp_hal.h"
#include "gpio/gpio_hal.h"
#include "uart/uart_hal.h"
#include <stdint.h>

volatile uint32_t *uart_reg(uint32_t base, uint32_t offset) {
  return (volatile uint32_t *)(base + offset);
}

static void uart_update(void) {
  UART0->reg_update.val = 1;
  while (UART0->reg_update.val & 1u) {
  }
}

void uart0_init(void) {
  HP_PCR->uart0_conf.bits.uart0_clk_en = 1;
  HP_PCR->uart0_conf.bits.uart0_rst_en = 0;
  HP_PCR->uart0_pd_ctrl.bits.uart0_mem_force_pu = 1;
  HP_PCR->uart0_pd_ctrl.bits.uart0_mem_force_pd = 0;

  HpPcrUart0SclkConfReg sclk = {.val = HP_PCR->uart0_sclk_conf.val};
  sclk.bits.uart0_sclk_div_a = 0;
  sclk.bits.uart0_sclk_div_b = 0;
  sclk.bits.uart0_sclk_div_num = 0;
  sclk.bits.uart0_sclk_sel = 3; // 40 MHz crystal
  sclk.bits.uart0_sclk_en = 1;
  HP_PCR->uart0_sclk_conf.val = sclk.val;

  // 40 MHz / 115200 with four fractional bits: 347 + 3/16.
  UartClkdivReg divisor = {.val = 0};
  divisor.bits.clkdiv = 347;
  divisor.bits.clkdiv_frag = 3;
  UART0->clkdiv.val = divisor.val;
  UART0->clk_conf.bits.tx_sclk_en = 1;
  UART0->clk_conf.bits.rx_sclk_en = 1;

  UartConf0Reg conf0 = {.val = UART0->conf0.val};
  conf0.bits.parity_en = 0;
  conf0.bits.bit_num = 3;
  conf0.bits.stop_bit_num = 1;
  conf0.bits.mem_clk_en = 1;
  conf0.bits.rxfifo_rst = 1;
  conf0.bits.txfifo_rst = 1;
  UART0->conf0.val = conf0.val;
  uart_update();

  conf0.bits.rxfifo_rst = 0;
  conf0.bits.txfifo_rst = 0;
  UART0->conf0.val = conf0.val;
  uart_update();

  GpioHalPadConfig tx = {
      .function = 0,
      .active = {.input_enable = false,
                 .pull = GPIO_PULL_NONE,
                 .drive = GPIO_DRIVE_20MA},
      .sleep = {.enable = false,
                .output_enable = false,
                .pad = {.input_enable = false,
                        .pull = GPIO_PULL_NONE,
                        .drive = GPIO_DRIVE_20MA}},
  };
  GpioHalPadConfig rx = {
      .function = 0,
      .active = {.input_enable = true,
                 .pull = GPIO_PULL_UP,
                 .drive = GPIO_DRIVE_20MA},
      .sleep = {.enable = false,
                .output_enable = false,
                .pad = {.input_enable = false,
                        .pull = GPIO_PULL_NONE,
                        .drive = GPIO_DRIVE_20MA}},
  };
  gpio_hal_iomux_configure(16, tx, false);
  gpio_hal_iomux_configure(17, rx, false);
}
