/**
 * @file gpio_signals.h
 * @brief ESP32-C6 GPIO matrix connections between pads and peripherals.
 *
 * A GPIO number identifies a physical pad. A signal ID identifies one end
 * of a connection inside the chip. Direction is relative to the peripheral.
 * Input and output IDs are independent, even when their numbers match.
 * For example, input 6 feeds UART0 RX and output 6 carries UART0 TX.
 * Neither connection requires GPIO6.
 *
 * The following example connects UART0 to GPIO17 and GPIO16 through the
 * matrix. First select GPIO_IOMUX_FUNCTION_GPIO on both pads and enable
 * the GPIO17 input buffer. Configure the UART separately.
 *
 * @code{.c}
 * #include "gpio/gpio_hal.h"
 *
 * bool route_uart0(void) {
 *   return gpio_hal_route_input(GPIO_MATRIX_IN_U0RXD_IN, 17, false, true)
 *       && gpio_hal_route_output(16, GPIO_MATRIX_OUT_U0TXD_OUT,
 *                                false, false, false);
 * }
 * @endcode
 */
#pragma once

/**
 * @brief Peripheral inputs that receive a signal from the GPIO matrix.
 *
 * Pass the destination as the first argument to gpio_hal_route_input().
 * Its source can be a GPIO number, GPIO_MATRIX_INPUT_HIGH or
 * GPIO_MATRIX_INPUT_LOW. Routing the same input again replaces its source.
 * One pin can supply multiple peripheral inputs.
 *
 * Each value indexes an input selector. Use the named values directly.
 * Gaps have no assigned input here.
 */
typedef enum {
  /** External ADC conversion start. */
  GPIO_MATRIX_IN_EXT_ADC_START = 0,
  /** UART0 receive data. */
  GPIO_MATRIX_IN_U0RXD_IN = 6,
  /** UART0 clear to send. */
  GPIO_MATRIX_IN_U0CTS_IN = 7,
  /** UART0 data set ready. */
  GPIO_MATRIX_IN_U0DSR_IN = 8,
  /** UART1 receive data. */
  GPIO_MATRIX_IN_U1RXD_IN = 9,
  /** UART1 clear to send. */
  GPIO_MATRIX_IN_U1CTS_IN = 10,
  /** UART1 data set ready. */
  GPIO_MATRIX_IN_U1DSR_IN = 11,
  /** I2S master clock input. */
  GPIO_MATRIX_IN_I2S_MCLK_IN = 12,
  /** I2S transmit bit clock input. */
  GPIO_MATRIX_IN_I2SO_BCK_IN = 13,
  /** I2S transmit word select input. */
  GPIO_MATRIX_IN_I2SO_WS_IN = 14,
  /** I2S receive data input. */
  GPIO_MATRIX_IN_I2SI_SD_IN = 15,
  /** I2S receive bit clock input. */
  GPIO_MATRIX_IN_I2SI_BCK_IN = 16,
  /** I2S receive word select input. */
  GPIO_MATRIX_IN_I2SI_WS_IN = 17,
  /** JTAG test data output into the USB bridge. */
  GPIO_MATRIX_IN_USB_JTAG_TDO_BRIDGE = 19,
  /** Dedicated CPU GPIO input bit 0. */
  GPIO_MATRIX_IN_CPU_GPIO_IN0 = 28,
  /** Dedicated CPU GPIO input bit 1. */
  GPIO_MATRIX_IN_CPU_GPIO_IN1 = 29,
  /** Dedicated CPU GPIO input bit 2. */
  GPIO_MATRIX_IN_CPU_GPIO_IN2 = 30,
  /** Dedicated CPU GPIO input bit 3. */
  GPIO_MATRIX_IN_CPU_GPIO_IN3 = 31,
  /** Dedicated CPU GPIO input bit 4. */
  GPIO_MATRIX_IN_CPU_GPIO_IN4 = 32,
  /** Dedicated CPU GPIO input bit 5. */
  GPIO_MATRIX_IN_CPU_GPIO_IN5 = 33,
  /** Dedicated CPU GPIO input bit 6. */
  GPIO_MATRIX_IN_CPU_GPIO_IN6 = 34,
  /** Dedicated CPU GPIO input bit 7. */
  GPIO_MATRIX_IN_CPU_GPIO_IN7 = 35,
  /** I2C0 clock input. */
  GPIO_MATRIX_IN_I2CEXT0_SCL_IN = 45,
  /** I2C0 data input. */
  GPIO_MATRIX_IN_I2CEXT0_SDA_IN = 46,
  /** Parallel IO receive data bit 0. */
  GPIO_MATRIX_IN_PARL_RX_DATA0 = 47,
  /** Parallel IO receive data bit 1. */
  GPIO_MATRIX_IN_PARL_RX_DATA1 = 48,
  /** Parallel IO receive data bit 2. */
  GPIO_MATRIX_IN_PARL_RX_DATA2 = 49,
  /** Parallel IO receive data bit 3. */
  GPIO_MATRIX_IN_PARL_RX_DATA3 = 50,
  /** Parallel IO receive data bit 4. */
  GPIO_MATRIX_IN_PARL_RX_DATA4 = 51,
  /** Parallel IO receive data bit 5. */
  GPIO_MATRIX_IN_PARL_RX_DATA5 = 52,
  /** Parallel IO receive data bit 6. */
  GPIO_MATRIX_IN_PARL_RX_DATA6 = 53,
  /** Parallel IO receive data bit 7. */
  GPIO_MATRIX_IN_PARL_RX_DATA7 = 54,
  /** Parallel IO receive data bit 8. */
  GPIO_MATRIX_IN_PARL_RX_DATA8 = 55,
  /** Parallel IO receive data bit 9. */
  GPIO_MATRIX_IN_PARL_RX_DATA9 = 56,
  /** Parallel IO receive data bit 10. */
  GPIO_MATRIX_IN_PARL_RX_DATA10 = 57,
  /** Parallel IO receive data bit 11. */
  GPIO_MATRIX_IN_PARL_RX_DATA11 = 58,
  /** Parallel IO receive data bit 12. */
  GPIO_MATRIX_IN_PARL_RX_DATA12 = 59,
  /** Parallel IO receive data bit 13. */
  GPIO_MATRIX_IN_PARL_RX_DATA13 = 60,
  /** Parallel IO receive data bit 14. */
  GPIO_MATRIX_IN_PARL_RX_DATA14 = 61,
  /** Parallel IO receive data bit 15. */
  GPIO_MATRIX_IN_PARL_RX_DATA15 = 62,
  /** FSPI clock input. */
  GPIO_MATRIX_IN_FSPICLK_IN = 63,
  /** FSPI Q input. */
  GPIO_MATRIX_IN_FSPIQ_IN = 64,
  /** FSPI D input. */
  GPIO_MATRIX_IN_FSPID_IN = 65,
  /** FSPI hold input. */
  GPIO_MATRIX_IN_FSPIHD_IN = 66,
  /** FSPI write protect input. */
  GPIO_MATRIX_IN_FSPIWP_IN = 67,
  /** FSPI chip select 0 input. */
  GPIO_MATRIX_IN_FSPICS0_IN = 68,
  /** Parallel IO receive clock. */
  GPIO_MATRIX_IN_PARL_RX_CLK_IN = 69,
  /** External parallel IO transmit clock. */
  GPIO_MATRIX_IN_PARL_TX_CLK_IN = 70,
  /** RMT receive channel 0. */
  GPIO_MATRIX_IN_RMT_SIG_IN0 = 71,
  /** RMT receive channel 1. */
  GPIO_MATRIX_IN_RMT_SIG_IN1 = 72,
  /** TWAI0 receive data. */
  GPIO_MATRIX_IN_TWAI0_RX = 73,
  /** TWAI1 receive data. */
  GPIO_MATRIX_IN_TWAI1_RX = 77,
  /** Motor PWM synchronization input 0. */
  GPIO_MATRIX_IN_PWM0_SYNC0_IN = 87,
  /** Motor PWM synchronization input 1. */
  GPIO_MATRIX_IN_PWM0_SYNC1_IN = 88,
  /** Motor PWM synchronization input 2. */
  GPIO_MATRIX_IN_PWM0_SYNC2_IN = 89,
  /** Motor PWM fault input 0. */
  GPIO_MATRIX_IN_PWM0_F0_IN = 90,
  /** Motor PWM fault input 1. */
  GPIO_MATRIX_IN_PWM0_F1_IN = 91,
  /** Motor PWM fault input 2. */
  GPIO_MATRIX_IN_PWM0_F2_IN = 92,
  /** Motor PWM capture input 0. */
  GPIO_MATRIX_IN_PWM0_CAP0_IN = 93,
  /** Motor PWM capture input 1. */
  GPIO_MATRIX_IN_PWM0_CAP1_IN = 94,
  /** Motor PWM capture input 2. */
  GPIO_MATRIX_IN_PWM0_CAP2_IN = 95,
  /** Generic matrix input 97. No peripheral assignment is specified. */
  GPIO_MATRIX_IN_SIG_IN_FUNC_97 = 97,
  /** Generic matrix input 98. No peripheral assignment is specified. */
  GPIO_MATRIX_IN_SIG_IN_FUNC_98 = 98,
  /** Generic matrix input 99. No peripheral assignment is specified. */
  GPIO_MATRIX_IN_SIG_IN_FUNC_99 = 99,
  /** Generic matrix input 100. No peripheral assignment is specified. */
  GPIO_MATRIX_IN_SIG_IN_FUNC_100 = 100,
  /** Pulse counter unit 0, channel 0 pulse input. */
  GPIO_MATRIX_IN_PCNT_SIG_CH0_IN0 = 101,
  /** Pulse counter unit 0, channel 1 pulse input. */
  GPIO_MATRIX_IN_PCNT_SIG_CH1_IN0 = 102,
  /** Pulse counter unit 0, channel 0 control input. */
  GPIO_MATRIX_IN_PCNT_CTRL_CH0_IN0 = 103,
  /** Pulse counter unit 0, channel 1 control input. */
  GPIO_MATRIX_IN_PCNT_CTRL_CH1_IN0 = 104,
  /** Pulse counter unit 1, channel 0 pulse input. */
  GPIO_MATRIX_IN_PCNT_SIG_CH0_IN1 = 105,
  /** Pulse counter unit 1, channel 1 pulse input. */
  GPIO_MATRIX_IN_PCNT_SIG_CH1_IN1 = 106,
  /** Pulse counter unit 1, channel 0 control input. */
  GPIO_MATRIX_IN_PCNT_CTRL_CH0_IN1 = 107,
  /** Pulse counter unit 1, channel 1 control input. */
  GPIO_MATRIX_IN_PCNT_CTRL_CH1_IN1 = 108,
  /** Pulse counter unit 2, channel 0 pulse input. */
  GPIO_MATRIX_IN_PCNT_SIG_CH0_IN2 = 109,
  /** Pulse counter unit 2, channel 1 pulse input. */
  GPIO_MATRIX_IN_PCNT_SIG_CH1_IN2 = 110,
  /** Pulse counter unit 2, channel 0 control input. */
  GPIO_MATRIX_IN_PCNT_CTRL_CH0_IN2 = 111,
  /** Pulse counter unit 2, channel 1 control input. */
  GPIO_MATRIX_IN_PCNT_CTRL_CH1_IN2 = 112,
  /** Pulse counter unit 3, channel 0 pulse input. */
  GPIO_MATRIX_IN_PCNT_SIG_CH0_IN3 = 113,
  /** Pulse counter unit 3, channel 1 pulse input. */
  GPIO_MATRIX_IN_PCNT_SIG_CH1_IN3 = 114,
  /** Pulse counter unit 3, channel 0 control input. */
  GPIO_MATRIX_IN_PCNT_CTRL_CH0_IN3 = 115,
  /** Pulse counter unit 3, channel 1 control input. */
  GPIO_MATRIX_IN_PCNT_CTRL_CH1_IN3 = 116,
  /** Memory SPI Q input. */
  GPIO_MATRIX_IN_SPIQ_IN = 121,
  /** Memory SPI D input. */
  GPIO_MATRIX_IN_SPID_IN = 122,
  /** Memory SPI hold input. */
  GPIO_MATRIX_IN_SPIHD_IN = 123,
  /** Memory SPI write protect input. */
  GPIO_MATRIX_IN_SPIWP_IN = 124,
} GpioMatrixInputSignal;

/**
 * @brief Signal sources that can drive a GPIO pad through the matrix.
 *
 * Pass the destination pin first and this signal second to
 * gpio_hal_route_output(). Each pin selects one source. Multiple pins can
 * select the same output. GPIO_MATRIX_OUT_SOFTWARE selects the pin's own
 * GPIO output latch. Choose software_enable separately to control whether
 * the GPIO enable bitmap or peripheral controls the driver.
 *
 * For a bidirectional line such as I2C SDA, route the input and output
 * independently to the same pad. Enable the input buffer and configure
 * open-drain drive and a pull-up.
 */
typedef enum {
  /** LED PWM channel 0. */
  GPIO_MATRIX_OUT_LEDC_LS_SIG_OUT0 = 0,
  /** LED PWM channel 1. */
  GPIO_MATRIX_OUT_LEDC_LS_SIG_OUT1 = 1,
  /** LED PWM channel 2. */
  GPIO_MATRIX_OUT_LEDC_LS_SIG_OUT2 = 2,
  /** LED PWM channel 3. */
  GPIO_MATRIX_OUT_LEDC_LS_SIG_OUT3 = 3,
  /** LED PWM channel 4. */
  GPIO_MATRIX_OUT_LEDC_LS_SIG_OUT4 = 4,
  /** LED PWM channel 5. */
  GPIO_MATRIX_OUT_LEDC_LS_SIG_OUT5 = 5,
  /** UART0 transmit data. */
  GPIO_MATRIX_OUT_U0TXD_OUT = 6,
  /** UART0 request to send. */
  GPIO_MATRIX_OUT_U0RTS_OUT = 7,
  /** UART0 data terminal ready. */
  GPIO_MATRIX_OUT_U0DTR_OUT = 8,
  /** UART1 transmit data. */
  GPIO_MATRIX_OUT_U1TXD_OUT = 9,
  /** UART1 request to send. */
  GPIO_MATRIX_OUT_U1RTS_OUT = 10,
  /** UART1 data terminal ready. */
  GPIO_MATRIX_OUT_U1DTR_OUT = 11,
  /** I2S master clock output. */
  GPIO_MATRIX_OUT_I2S_MCLK_OUT = 12,
  /** I2S transmit bit clock output. */
  GPIO_MATRIX_OUT_I2SO_BCK_OUT = 13,
  /** I2S transmit word select output. */
  GPIO_MATRIX_OUT_I2SO_WS_OUT = 14,
  /** I2S transmit data output. */
  GPIO_MATRIX_OUT_I2SO_SD_OUT = 15,
  /** I2S receive bit clock output. */
  GPIO_MATRIX_OUT_I2SI_BCK_OUT = 16,
  /** I2S receive word select output. */
  GPIO_MATRIX_OUT_I2SI_WS_OUT = 17,
  /** I2S secondary transmit data. */
  GPIO_MATRIX_OUT_I2SO_SD1_OUT = 18,
  /** USB JTAG test reset. */
  GPIO_MATRIX_OUT_USB_JTAG_TRST = 19,
  /** Dedicated CPU GPIO output bit 0. */
  GPIO_MATRIX_OUT_CPU_GPIO_OUT0 = 28,
  /** Dedicated CPU GPIO output bit 1. */
  GPIO_MATRIX_OUT_CPU_GPIO_OUT1 = 29,
  /** Dedicated CPU GPIO output bit 2. */
  GPIO_MATRIX_OUT_CPU_GPIO_OUT2 = 30,
  /** Dedicated CPU GPIO output bit 3. */
  GPIO_MATRIX_OUT_CPU_GPIO_OUT3 = 31,
  /** Dedicated CPU GPIO output bit 4. */
  GPIO_MATRIX_OUT_CPU_GPIO_OUT4 = 32,
  /** Dedicated CPU GPIO output bit 5. */
  GPIO_MATRIX_OUT_CPU_GPIO_OUT5 = 33,
  /** Dedicated CPU GPIO output bit 6. */
  GPIO_MATRIX_OUT_CPU_GPIO_OUT6 = 34,
  /** Dedicated CPU GPIO output bit 7. */
  GPIO_MATRIX_OUT_CPU_GPIO_OUT7 = 35,
  /** I2C0 clock output. */
  GPIO_MATRIX_OUT_I2CEXT0_SCL_OUT = 45,
  /** I2C0 data output. */
  GPIO_MATRIX_OUT_I2CEXT0_SDA_OUT = 46,
  /** Parallel IO transmit data bit 0. */
  GPIO_MATRIX_OUT_PARL_TX_DATA0 = 47,
  /** Parallel IO transmit data bit 1. */
  GPIO_MATRIX_OUT_PARL_TX_DATA1 = 48,
  /** Parallel IO transmit data bit 2. */
  GPIO_MATRIX_OUT_PARL_TX_DATA2 = 49,
  /** Parallel IO transmit data bit 3. */
  GPIO_MATRIX_OUT_PARL_TX_DATA3 = 50,
  /** Parallel IO transmit data bit 4. */
  GPIO_MATRIX_OUT_PARL_TX_DATA4 = 51,
  /** Parallel IO transmit data bit 5. */
  GPIO_MATRIX_OUT_PARL_TX_DATA5 = 52,
  /** Parallel IO transmit data bit 6. */
  GPIO_MATRIX_OUT_PARL_TX_DATA6 = 53,
  /** Parallel IO transmit data bit 7. */
  GPIO_MATRIX_OUT_PARL_TX_DATA7 = 54,
  /** Parallel IO transmit data bit 8. */
  GPIO_MATRIX_OUT_PARL_TX_DATA8 = 55,
  /** Parallel IO transmit data bit 9. */
  GPIO_MATRIX_OUT_PARL_TX_DATA9 = 56,
  /** Parallel IO transmit data bit 10. */
  GPIO_MATRIX_OUT_PARL_TX_DATA10 = 57,
  /** Parallel IO transmit data bit 11. */
  GPIO_MATRIX_OUT_PARL_TX_DATA11 = 58,
  /** Parallel IO transmit data bit 12. */
  GPIO_MATRIX_OUT_PARL_TX_DATA12 = 59,
  /** Parallel IO transmit data bit 13. */
  GPIO_MATRIX_OUT_PARL_TX_DATA13 = 60,
  /** Parallel IO transmit data bit 14. */
  GPIO_MATRIX_OUT_PARL_TX_DATA14 = 61,
  /** Parallel IO transmit data bit 15. */
  GPIO_MATRIX_OUT_PARL_TX_DATA15 = 62,
  /** FSPI clock output. */
  GPIO_MATRIX_OUT_FSPICLK_OUT_MUX = 63,
  /** FSPI Q output. */
  GPIO_MATRIX_OUT_FSPIQ_OUT = 64,
  /** FSPI D output. */
  GPIO_MATRIX_OUT_FSPID_OUT = 65,
  /** FSPI hold output. */
  GPIO_MATRIX_OUT_FSPIHD_OUT = 66,
  /** FSPI write protect output. */
  GPIO_MATRIX_OUT_FSPIWP_OUT = 67,
  /** FSPI chip select 0 output. */
  GPIO_MATRIX_OUT_FSPICS0_OUT = 68,
  /** Parallel IO transmit clock. */
  GPIO_MATRIX_OUT_PARL_TX_CLK_OUT = 70,
  /** RMT transmit channel 0. */
  GPIO_MATRIX_OUT_RMT_SIG_OUT0 = 71,
  /** RMT transmit channel 1. */
  GPIO_MATRIX_OUT_RMT_SIG_OUT1 = 72,
  /** TWAI0 transmit data. */
  GPIO_MATRIX_OUT_TWAI0_TX = 73,
  /** TWAI0 bus-off indication. */
  GPIO_MATRIX_OUT_TWAI0_BUS_OFF_ON = 74,
  /** TWAI0 clock output. */
  GPIO_MATRIX_OUT_TWAI0_CLKOUT = 75,
  /** TWAI0 transceiver standby control. */
  GPIO_MATRIX_OUT_TWAI0_STANDBY = 76,
  /** TWAI1 transmit data. */
  GPIO_MATRIX_OUT_TWAI1_TX = 77,
  /** TWAI1 bus-off indication. */
  GPIO_MATRIX_OUT_TWAI1_BUS_OFF_ON = 78,
  /** TWAI1 clock output. */
  GPIO_MATRIX_OUT_TWAI1_CLKOUT = 79,
  /** TWAI1 transceiver standby control. */
  GPIO_MATRIX_OUT_TWAI1_STANDBY = 80,
  /** GPIO sigma-delta modulator 0. */
  GPIO_MATRIX_OUT_GPIO_SD0_OUT = 83,
  /** GPIO sigma-delta modulator 1. */
  GPIO_MATRIX_OUT_GPIO_SD1_OUT = 84,
  /** GPIO sigma-delta modulator 2. */
  GPIO_MATRIX_OUT_GPIO_SD2_OUT = 85,
  /** GPIO sigma-delta modulator 3. */
  GPIO_MATRIX_OUT_GPIO_SD3_OUT = 86,
  /** Motor PWM operator 0 output A. */
  GPIO_MATRIX_OUT_PWM0_OUT0A = 87,
  /** Motor PWM operator 0 output B. */
  GPIO_MATRIX_OUT_PWM0_OUT0B = 88,
  /** Motor PWM operator 1 output A. */
  GPIO_MATRIX_OUT_PWM0_OUT1A = 89,
  /** Motor PWM operator 1 output B. */
  GPIO_MATRIX_OUT_PWM0_OUT1B = 90,
  /** Motor PWM operator 2 output A. */
  GPIO_MATRIX_OUT_PWM0_OUT2A = 91,
  /** Motor PWM operator 2 output B. */
  GPIO_MATRIX_OUT_PWM0_OUT2B = 92,
  /** Generic matrix output 97. No peripheral assignment is specified. */
  GPIO_MATRIX_OUT_SIG_IN_FUNC97 = 97,
  /** Generic matrix output 98. No peripheral assignment is specified. */
  GPIO_MATRIX_OUT_SIG_IN_FUNC98 = 98,
  /** Generic matrix output 99. No peripheral assignment is specified. */
  GPIO_MATRIX_OUT_SIG_IN_FUNC99 = 99,
  /** Generic matrix output 100. No peripheral assignment is specified. */
  GPIO_MATRIX_OUT_SIG_IN_FUNC100 = 100,
  /** FSPI chip select 1. */
  GPIO_MATRIX_OUT_FSPICS1_OUT = 101,
  /** FSPI chip select 2. */
  GPIO_MATRIX_OUT_FSPICS2_OUT = 102,
  /** FSPI chip select 3. */
  GPIO_MATRIX_OUT_FSPICS3_OUT = 103,
  /** FSPI chip select 4. */
  GPIO_MATRIX_OUT_FSPICS4_OUT = 104,
  /** FSPI chip select 5. */
  GPIO_MATRIX_OUT_FSPICS5_OUT = 105,
  /** Memory SPI clock. */
  GPIO_MATRIX_OUT_SPICLK_OUT_MUX = 114,
  /** Memory SPI chip select 0. */
  GPIO_MATRIX_OUT_SPICS0_OUT = 115,
  /** Memory SPI chip select 1. */
  GPIO_MATRIX_OUT_SPICS1_OUT = 116,
  /** Memory SPI Q output. */
  GPIO_MATRIX_OUT_SPIQ_OUT = 121,
  /** Memory SPI D output. */
  GPIO_MATRIX_OUT_SPID_OUT = 122,
  /** Memory SPI hold output. */
  GPIO_MATRIX_OUT_SPIHD_OUT = 123,
  /** Memory SPI write protect output. */
  GPIO_MATRIX_OUT_SPIWP_OUT = 124,
  /** Clock output 1 selected by gpio_hal_iomux_clock_output(). */
  GPIO_MATRIX_OUT_CLK_OUT_OUT1 = 125,
  /** Clock output 2 selected by gpio_hal_iomux_clock_output(). */
  GPIO_MATRIX_OUT_CLK_OUT_OUT2 = 126,
  /** Clock output 3 selected by gpio_hal_iomux_clock_output(). */
  GPIO_MATRIX_OUT_CLK_OUT_OUT3 = 127,
  /** Software GPIO output latch controlled by gpio_hal_write(). */
  GPIO_MATRIX_OUT_SOFTWARE = 128,
} GpioMatrixOutputSignal;
