# ESP32-C6 Interrupt Lines and GPIO Pin Map

This document maps the HP and LP interrupt resources and the GPIO pads exposed by
the project headers. Physical header numbering depends on the module or board;
the GPIO numbers below are the chip pad indices used by the APIs.

## HP CPU interrupt lines

The HP CPU has 32 interrupt IDs, 0 through 31. IDs 0, 3, 4 and 7 are core-local
interrupts and cannot be connected to the interrupt matrix. The remaining 28
IDs can receive routed peripheral interrupt sources.

Through `irq_register()` or `irq_register_isr()`, do not select a line that is
already enabled or routed by another registration. The scheduler permanently
owns line 1.

| Line | Type            | Availability         | Notes                                                           |
| ---: | --------------- | -------------------- | --------------------------------------------------------------- |
|    0 | Core-local      | Reserved             | User-mode software interrupt (CLINT), fixed local priority 1    |
|    1 | External matrix | Reserved by firmware | Scheduler wakeup line: `SYSTIMER_TARGET0`, level, priority 5    |
|    2 | External matrix | Usable               |                                                                 |
|    3 | Core-local      | Reserved             | Machine-mode software interrupt (CLINT), fixed local priority 3 |
|    4 | Core-local      | Reserved             | User-mode timer interrupt (CLINT), fixed local priority 0       |
|    5 | External matrix | Usable               |                                                                 |
|    6 | External matrix | Usable               |                                                                 |
|    7 | Core-local      | Reserved             | Machine-mode timer interrupt (CLINT), fixed local priority 2    |
|    8 | External matrix | Usable               |                                                                 |
|    9 | External matrix | Usable               |                                                                 |
|   10 | External matrix | Usable               |                                                                 |
|   11 | External matrix | Usable               |                                                                 |
|   12 | External matrix | Usable               |                                                                 |
|   13 | External matrix | Usable               |                                                                 |
|   14 | External matrix | Usable               |                                                                 |
|   15 | External matrix | Usable               |                                                                 |
|   16 | External matrix | Usable               |                                                                 |
|   17 | External matrix | Usable               |                                                                 |
|   18 | External matrix | Usable               |                                                                 |
|   19 | External matrix | Usable               |                                                                 |
|   20 | External matrix | Usable               |                                                                 |
|   21 | External matrix | Usable               |                                                                 |
|   22 | External matrix | Usable               |                                                                 |
|   23 | External matrix | Usable               |                                                                 |
|   24 | External matrix | Usable               |                                                                 |
|   25 | External matrix | Usable               |                                                                 |
|   26 | External matrix | Usable               |                                                                 |
|   27 | External matrix | Usable               |                                                                 |
|   28 | External matrix | Usable               |                                                                 |
|   29 | External matrix | Usable               |                                                                 |
|   30 | External matrix | Usable               |                                                                 |
|   31 | External matrix | Usable               |                                                                 |

### HP line properties

- Each external line has a configurable level or edge trigger.
- Priorities range from 1 (lowest) to 15 (highest). Equal priorities are
  resolved by the lower line number first.
- The default priority threshold is 0, which admits every enabled line.
- `irq_hal_slot()` accepts numeric lines 2 through 31, including 3, 4 and 7, but
  those three are core-local and cannot carry an external source. Use only the
  usable lines listed above.
- Multiple peripheral sources may physically share a line, but the project API
  reserves one line per registered source. Shared-line handling would need
  manual routing and acknowledgement of every source on that line.
- For a level-triggered route, clear the peripheral condition inside the ISR or
  acknowledgement callback. For an edge-triggered line, the HAL clears the CPU
  edge latch after the callback returns; the peripheral event latch must still
  be acknowledged separately.

## HP peripheral interrupt sources

Source numbers 0 through 76 are interrupt-matrix inputs. A source marked
"Reserved" has no supported route in the project headers or is owned by the
firmware itself. Sources marked "Usable" still require the peripheral's own
interrupt enable and event acknowledgement.

| Source | Enum name                             | Status               | Peripheral / use                                            |
| -----: | ------------------------------------- | -------------------- | ----------------------------------------------------------- |
|      0 | `INTERRUPT_SOURCE_WIFI_MAC`           | Reserved             | No supported route defined                                  |
|      1 | `INTERRUPT_SOURCE_WIFI_MAC_NMI`       | Reserved             | No supported route defined                                  |
|      2 | `INTERRUPT_SOURCE_WIFI_PWR`           | Reserved             | No supported route defined                                  |
|      3 | `INTERRUPT_SOURCE_WIFI_BB`            | Reserved             | No supported route defined                                  |
|      4 | `INTERRUPT_SOURCE_BT_MAC`             | Reserved             | No supported route defined                                  |
|      5 | `INTERRUPT_SOURCE_BT_BB`              | Reserved             | No supported route defined                                  |
|      6 | `INTERRUPT_SOURCE_BT_BB_NMI`          | Reserved             | No supported route defined                                  |
|      7 | `INTERRUPT_SOURCE_LP_TIMER`           | Reserved             | No supported route defined                                  |
|      8 | `INTERRUPT_SOURCE_COEX`               | Reserved             | No supported route defined                                  |
|      9 | `INTERRUPT_SOURCE_BLE_TIMER`          | Reserved             | No supported route defined                                  |
|     10 | `INTERRUPT_SOURCE_BLE_SEC`            | Reserved             | No supported route defined                                  |
|     11 | `INTERRUPT_SOURCE_I2C_MASTER`         | Reserved             | No supported route defined                                  |
|     12 | `INTERRUPT_SOURCE_ZB_MAC`             | Reserved             | No supported route defined                                  |
|     13 | `INTERRUPT_SOURCE_PMU`                | Usable               | Power management unit                                       |
|     14 | `INTERRUPT_SOURCE_EFUSE`              | Usable               | eFuse controller                                            |
|     15 | `INTERRUPT_SOURCE_LP_RTC_TIMER`       | Usable               | RTC timer in the LP domain                                  |
|     16 | `INTERRUPT_SOURCE_LP_UART`            | Usable               | LP UART                                                     |
|     17 | `INTERRUPT_SOURCE_LP_I2C`             | Usable               | LP I2C                                                      |
|     18 | `INTERRUPT_SOURCE_LP_WDT`             | Usable               | LP watchdog                                                 |
|     19 | `INTERRUPT_SOURCE_LP_PERI_TIMEOUT`    | Usable               | LP peripheral bus timeout                                   |
|     20 | `INTERRUPT_SOURCE_LP_APM_M0`          | Usable               | LP access permission monitor master 0                       |
|     21 | `INTERRUPT_SOURCE_LP_APM_M1`          | Usable               | LP access permission monitor master 1                       |
|     22 | `INTERRUPT_SOURCE_FROM_CPU0`          | Usable               | CPU software interrupt input 0                              |
|     23 | `INTERRUPT_SOURCE_FROM_CPU1`          | Usable               | CPU software interrupt input 1                              |
|     24 | `INTERRUPT_SOURCE_FROM_CPU2`          | Usable               | CPU software interrupt input 2                              |
|     25 | `INTERRUPT_SOURCE_FROM_CPU3`          | Usable               | CPU software interrupt input 3                              |
|     26 | `INTERRUPT_SOURCE_ASSIST_DEBUG`       | Usable               | Debug assistant                                             |
|     27 | `INTERRUPT_SOURCE_TRACE`              | Usable               | Processor trace                                             |
|     28 | `INTERRUPT_SOURCE_CACHE`              | Reserved             | No supported route defined                                  |
|     29 | `INTERRUPT_SOURCE_CPU_PERI_TIMEOUT`   | Usable               | CPU peripheral bus timeout                                  |
|     30 | `INTERRUPT_SOURCE_GPIO`               | Usable               | Shared regular digital GPIO interrupt, GPIO0 through GPIO30 |
|     31 | `INTERRUPT_SOURCE_GPIO_NMI`           | Reserved             | No supported route defined                                  |
|     32 | `INTERRUPT_SOURCE_PAU`                | Reserved             | No supported route defined                                  |
|     33 | `INTERRUPT_SOURCE_HP_PERI_TIMEOUT`    | Usable               | HP peripheral bus timeout                                   |
|     34 | `INTERRUPT_SOURCE_MODEM_PERI_TIMEOUT` | Reserved             | No supported route defined                                  |
|     35 | `INTERRUPT_SOURCE_HP_APM_M0`          | Usable               | HP access permission monitor master 0                       |
|     36 | `INTERRUPT_SOURCE_HP_APM_M1`          | Usable               | HP access permission monitor master 1                       |
|     37 | `INTERRUPT_SOURCE_HP_APM_M2`          | Usable               | HP access permission monitor master 2                       |
|     38 | `INTERRUPT_SOURCE_HP_APM_M3`          | Usable               | HP access permission monitor master 3                       |
|     39 | `INTERRUPT_SOURCE_LP_APM0`            | Usable               | LP access permission monitor 0                              |
|     40 | `INTERRUPT_SOURCE_MSPI`               | Usable               | Memory SPI                                                  |
|     41 | `INTERRUPT_SOURCE_I2S0`               | Usable               | I2S                                                         |
|     42 | `INTERRUPT_SOURCE_UHCI0`              | Usable               | UART host controller                                        |
|     43 | `INTERRUPT_SOURCE_UART0`              | Usable               | UART0                                                       |
|     44 | `INTERRUPT_SOURCE_UART1`              | Usable               | UART1                                                       |
|     45 | `INTERRUPT_SOURCE_LEDC`               | Usable               | LED PWM controller                                          |
|     46 | `INTERRUPT_SOURCE_TWAI0`              | Usable               | TWAI0                                                       |
|     47 | `INTERRUPT_SOURCE_TWAI1`              | Usable               | TWAI1                                                       |
|     48 | `INTERRUPT_SOURCE_USB_SERIAL_JTAG`    | Usable               | USB Serial/JTAG controller                                  |
|     49 | `INTERRUPT_SOURCE_RMT`                | Usable               | Remote control peripheral                                   |
|     50 | `INTERRUPT_SOURCE_I2C_EXT0`           | Usable               | I2C controller 0                                            |
|     51 | `INTERRUPT_SOURCE_TG0_T0`             | Usable               | Timer group 0 timer 0                                       |
|     52 | `INTERRUPT_SOURCE_TG0_T1`             | Reserved             | No supported route defined                                  |
|     53 | `INTERRUPT_SOURCE_TG0_WDT`            | Usable               | Timer group 0 watchdog                                      |
|     54 | `INTERRUPT_SOURCE_TG1_T0`             | Usable               | Timer group 1 timer 0                                       |
|     55 | `INTERRUPT_SOURCE_TG1_T1`             | Reserved             | No supported route defined                                  |
|     56 | `INTERRUPT_SOURCE_TG1_WDT`            | Usable               | Timer group 1 watchdog                                      |
|     57 | `INTERRUPT_SOURCE_SYSTIMER_TARGET0`   | Reserved by firmware | HP scheduler wakeup timer                                   |
|     58 | `INTERRUPT_SOURCE_SYSTIMER_TARGET1`   | Usable               | System timer target 1                                       |
|     59 | `INTERRUPT_SOURCE_SYSTIMER_TARGET2`   | Usable               | System timer target 2                                       |
|     60 | `INTERRUPT_SOURCE_APB_ADC`            | Usable               | APB ADC                                                     |
|     61 | `INTERRUPT_SOURCE_MCPWM0`             | Usable               | Motor control PWM 0                                         |
|     62 | `INTERRUPT_SOURCE_PCNT`               | Usable               | Pulse counter                                               |
|     63 | `INTERRUPT_SOURCE_PARL_IO`            | Usable               | Parallel IO                                                 |
|     64 | `INTERRUPT_SOURCE_SLC0`               | Usable               | SLC0                                                        |
|     65 | `INTERRUPT_SOURCE_SLC1`               | Usable               | SLC1                                                        |
|     66 | `INTERRUPT_SOURCE_DMA_IN_CH0`         | Usable               | GDMA receive channel 0                                      |
|     67 | `INTERRUPT_SOURCE_DMA_IN_CH1`         | Usable               | GDMA receive channel 1                                      |
|     68 | `INTERRUPT_SOURCE_DMA_IN_CH2`         | Usable               | GDMA receive channel 2                                      |
|     69 | `INTERRUPT_SOURCE_DMA_OUT_CH0`        | Usable               | GDMA transmit channel 0                                     |
|     70 | `INTERRUPT_SOURCE_DMA_OUT_CH1`        | Usable               | GDMA transmit channel 1                                     |
|     71 | `INTERRUPT_SOURCE_DMA_OUT_CH2`        | Usable               | GDMA transmit channel 2                                     |
|     72 | `INTERRUPT_SOURCE_GPSPI2`             | Usable               | General-purpose SPI2                                        |
|     73 | `INTERRUPT_SOURCE_AES`                | Usable               | AES accelerator                                             |
|     74 | `INTERRUPT_SOURCE_SHA`                | Usable               | SHA accelerator                                             |
|     75 | `INTERRUPT_SOURCE_RSA`                | Usable               | RSA accelerator                                             |
|     76 | `INTERRUPT_SOURCE_ECC`                | Usable               | ECC accelerator                                             |

## LP core interrupt resources

The LP core has a vectored trap table with 32 slots. All LP peripherals share
one external interrupt ID, `LP_EXTERNAL_IRQ = 30`.

| LP vector slot | Use                                           | Availability                         |
| -------------: | --------------------------------------------- | ------------------------------------ |
|              0 | Synchronous exception / ECALL scheduler entry | Reserved by scheduler                |
|           1-29 | Unexpected interrupt vector                   | Fault / unused                       |
|             30 | Shared external peripheral interrupt          | Active; drivers ack their own source |
|             31 | Unexpected interrupt vector                   | Fault / unused                       |

LP interrupt sources within the shared external vector are selected by the
`LPPERI_INTERRUPT_SOURCE` bitmap:

| LP source bit | Mask           | Source                    | Availability             |
| ------------: | -------------- | ------------------------- | ------------------------ |
|             0 | `LP_IRQ_GPIO`  | LP GPIO0 through LP GPIO7 | Usable                   |
|             1 | `LP_IRQ_I2C`   | LP I2C                    | Usable                   |
|             2 | `LP_IRQ_UART`  | LP UART                   | Usable                   |
|             3 | `LP_IRQ_TIMER` | LP RTC timer              | Reserved by LP scheduler |
|             4 | -              | Not assigned              | Reserved                 |
|             5 | `LP_IRQ_PMU`   | LP PMU interrupt          | Usable                   |

On LP, `irq_register()` and `irq_register_isr()` accept only level-triggered
sources `INTERRUPT_SOURCE_GPIO`, `INTERRUPT_SOURCE_LP_I2C`,
`INTERRUPT_SOURCE_LP_UART` and `INTERRUPT_SOURCE_PMU`. The `line` and
`irq_priority` fields are ignored because every source shares vector 30. The
peripheral interrupt must be enabled and cleared in its own registers.

## Digital GPIO pad map

### IO MUX function codes

- **Function 0**: direct peripheral signal, or GPIO on pads with no direct
  peripheral assignment.
- **Function 1**: GPIO matrix selection on every pad. The `gpio.h` API uses
  this function for software GPIO and matrix-routed peripherals.
- **Function 2**: FSPI signal on the pads listed below.
- **Function 3**: not assigned on any pad.

A peripheral can also be routed through the GPIO matrix using Function 1 and
the input/output signal selectors in `gpio_signals.h`.

### Pad table

Reset state codes:

- `0`: input disabled (`IE = 0`)
- `1`: input enabled (`IE = 1`)
- `2`: input enabled with pull-down
- `3`: input enabled with pull-up
- `4`: output enabled with pull-up
- `1*`: input enabled; pull-up follows the JTAG pad-disable eFuse setting

| GPIO | Pad name   | LP GPIO | Func 0     | Func 1 | Func 2  | Reset | Drive | Notes                                                    |
| ---: | ---------- | ------: | ---------- | ------ | ------- | ----- | ----- | -------------------------------------------------------- |
|    0 | XTAL_32K_P |     LP0 | GPIO0      | GPIO0  | -       | 0     | 20 mA | VDDPST1/analog; `XTAL_32K_P`; `ADC1_CH0`; LP UART `dtrn` |
|    1 | XTAL_32K_N |     LP1 | GPIO1      | GPIO1  | -       | 0     | 20 mA | VDDPST1/analog; `XTAL_32K_N`; `ADC1_CH1`; LP UART `dsrn` |
|    2 | GPIO2      |     LP2 | GPIO2      | GPIO2  | FSPIQ   | 1     | 20 mA | VDDPST1/analog; `ADC1_CH2`; LP UART `rtsn`               |
|    3 | GPIO3      |     LP3 | GPIO3      | GPIO3  | -       | 1     | 20 mA | VDDPST1/analog; `ADC1_CH3`; LP UART `ctsn`               |
|    4 | MTMS       |     LP4 | MTMS       | GPIO4  | FSPIHD  | 1     | 20 mA | VDDPST1/analog; `ADC1_CH4`; JTAG; strap; LP UART RX      |
|    5 | MTDI       |     LP5 | MTDI       | GPIO5  | FSPIWP  | 1     | 20 mA | VDDPST1/analog; `ADC1_CH5`; JTAG; strap; LP UART TX      |
|    6 | MTCK       |     LP6 | MTCK       | GPIO6  | FSPICLK | 1*    | 20 mA | VDDPST1/analog; `ADC1_CH6`; JTAG; LP I2C SDA             |
|    7 | MTDO       |     LP7 | MTDO       | GPIO7  | FSPID   | 1     | 20 mA | VDDPST1/analog; JTAG; LP I2C SCL                         |
|    8 | GPIO8      |       - | GPIO8      | GPIO8  | -       | 1     | 20 mA | Boot-mode strap                                          |
|    9 | GPIO9      |       - | GPIO9      | GPIO9  | -       | 3     | 20 mA | Boot-mode strap; pull-up at reset                        |
|   10 | GPIO10     |       - | GPIO10     | GPIO10 | -       | 1     | 20 mA | S1; unavailable on in-package-flash variants             |
|   11 | GPIO11     |       - | GPIO11     | GPIO11 | -       | 1     | 20 mA | S1; unavailable on in-package-flash variants             |
|   12 | GPIO12     |       - | GPIO12     | GPIO12 | -       | 1     | 40 mA | USB D-; configuring releases USB pads                    |
|   13 | GPIO13     |       - | GPIO13     | GPIO13 | -       | 3     | 40 mA | USB D+; configuring releases USB pads; pull-up at reset  |
|   14 | GPIO14     |       - | GPIO14     | GPIO14 | -       | 1     | 20 mA | S0; cannot be used on variants without in-package flash  |
|   15 | GPIO15     |       - | GPIO15     | GPIO15 | -       | 1     | 20 mA | Strap                                                    |
|   16 | U0TXD      |       - | U0TXD      | GPIO16 | FSPICS0 | 4     | 20 mA | UART0 TX; used by `uart0_init()` and `printf()`          |
|   17 | U0RXD      |       - | U0RXD      | GPIO17 | FSPICS1 | 3     | 20 mA | UART0 RX; pull-up at reset                               |
|   18 | SDIO_CMD   |       - | SDIO_CMD   | GPIO18 | FSPICS2 | 3     | 20 mA | SDIO command; pull-up at reset                           |
|   19 | SDIO_CLK   |       - | SDIO_CLK   | GPIO19 | FSPICS3 | 3     | 20 mA | SDIO clock; pull-up at reset                             |
|   20 | SDIO_DATA0 |       - | SDIO_DATA0 | GPIO20 | FSPICS4 | 3     | 20 mA | SDIO data 0; pull-up at reset                            |
|   21 | SDIO_DATA1 |       - | SDIO_DATA1 | GPIO21 | FSPICS5 | 3     | 20 mA | SDIO data 1; pull-up at reset                            |
|   22 | SDIO_DATA2 |       - | SDIO_DATA2 | GPIO22 | -       | 3     | 20 mA | SDIO data 2; pull-up at reset                            |
|   23 | SDIO_DATA3 |       - | SDIO_DATA3 | GPIO23 | -       | 3     | 20 mA | SDIO data 3; pull-up at reset                            |
|   24 | SPICS0     |       - | SPICS0     | GPIO24 | -       | 3     | 20 mA | S1/S2; flash/SPI pad; pull-up at reset                   |
|   25 | SPIQ       |       - | SPIQ       | GPIO25 | -       | 3     | 20 mA | S1/S2; flash/SPI pad; pull-up at reset                   |
|   26 | SPIWP      |       - | SPIWP      | GPIO26 | -       | 3     | 20 mA | S1/S2; flash/SPI pad; pull-up at reset                   |
|   27 | VDD_SPI    |       - | GPIO27     | GPIO27 | -       | 0     | 20 mA | S1/S2; VDD_SPI pad; input disabled at reset              |
|   28 | SPIHD      |       - | SPIHD      | GPIO28 | -       | 3     | 20 mA | S1/S2; flash/SPI pad; pull-up at reset                   |
|   29 | SPICLK     |       - | SPICLK     | GPIO29 | -       | 3     | 20 mA | S1/S2; flash/SPI pad; pull-up at reset                   |
|   30 | SPID       |       - | SPID       | GPIO30 | -       | 3     | 20 mA | S1/S2; flash/SPI pad; pull-up at reset                   |

### Flash-variant pin restrictions

The `S0`, `S1` and `S2` notes describe package options with in-package flash:

- **S0** (GPIO14): cannot be used on variants without in-package flash.
- **S1** (GPIO10, GPIO11, GPIO24, GPIO25, GPIO26, GPIO27, GPIO28, GPIO29,
  GPIO30): cannot be used on variants with in-package flash.
- **S2** (GPIO24, GPIO25, GPIO26, GPIO27, GPIO28, GPIO29, GPIO30): on variants
  with in-package flash, only Function 0 is available because these pads connect
  to the internal flash.

For an in-package-flash variant, the available pads are GPIO0 through GPIO9
and GPIO12 through GPIO23. Check the module variant before assigning the other
pads.

### LP pin functions

GPIO0 through GPIO7 are accessible from the LP core through `gpio_lp.h`. LP
function 0 always selects LP GPIO. LP function 1 selects:

| GPIO | LP function 1 |
| ---: | ------------- |
|    0 | LP UART DTR   |
|    1 | LP UART DSR   |
|    2 | LP UART RTS   |
|    3 | LP UART CTS   |
|    4 | LP UART RX    |
|    5 | LP UART TX    |
|    6 | LP I2C SDA    |
|    7 | LP I2C SCL    |

GPIO0 through GPIO6 also expose `ADC1_CH0` through `ADC1_CH6` as analog function

1. GPIO0 and GPIO1 expose `XTAL_32K_P` and `XTAL_32K_N` as analog function 0.
   GPIO12 and GPIO13 expose USB D- and D+ respectively.

### GPIO interrupts and deep-sleep wake

- The regular digital GPIO block presents all configured pins through the
  single shared `INTERRUPT_SOURCE_GPIO` (matrix source 30). Configure each pin's
  trigger with `gpio_configure()`, register the shared source once, then enable
  the pin's CPU route with `gpio_interrupt_enable()` if it was masked. Clear the
  latched pin status in the handler with `gpio_interrupt_clear()`.
- GPIO0 through GPIO7 are the LP GPIOs and the only GPIOs that can wake the chip
  from deep sleep.
- GPIO12 and GPIO13 are the USB Serial/JTAG pads. Selecting them with
  `gpio_configure()` disables the USB pad function and can disconnect the USB
  console or debugger.
- GPIO4, GPIO5, GPIO8, GPIO9 and GPIO15 are sampled as straps during reset.
  External circuitry that forces these pins can change boot, download or JTAG
  behavior.
