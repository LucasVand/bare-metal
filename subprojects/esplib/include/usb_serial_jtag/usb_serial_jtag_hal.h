/**
 * @file usb_serial_jtag_hal.h
 * @brief ESP32-C6 USB Serial/JTAG controller register map.
 *
 * The controller exposes a USB full-speed CDC-ACM serial port and JTAG
 * interface. This header maps its 32-bit registers as unions with raw `val`
 * and named `bits` views; it does not implement USB enumeration or a console
 * driver. Register layout is byte-addressed from USB_SERIAL_JTAG_BASE.
 *
 * Before accessing the controller, enable the clock and release reset through
 * `HP_PCR->usb_device_conf`: set `bits.usb_device_clk_en` and clear
 * `bits.usb_device_rst_en`. For CDC-ACM output, wait for
 * `ep1_conf.bits.serial_in_ep_data_free`, write up to 64 bytes through `ep1`,
 * then write `USB_SERIAL_JTAG_WR_DONE` to `ep1_conf.val`. The IN FIFO stays
 * unavailable until the host consumes the packet. For input, wait for
 * `ep1_conf.bits.serial_out_ep_data_avail`, read the byte count from
 * `out_ep1_st.bits.rec_data_cnt`, then read that many bytes through `ep1`.
 *
 * CDC line coding is control-line metadata and does not set a UART baud-rate
 * generator. Host RTS/DTR combinations have boot side effects: RTS=0,DTR=0
 * clears the download-mode request; RTS=0,DTR=1 sets it; RTS=1,DTR=0 resets
 * the chip; RTS=1,DTR=1 does nothing. `usb_uart_chip_rst_dis` disables hardware
 * chip-reset recognition. Use `val` for raw register transactions and `bits`
 * to inspect or update ordinary configuration fields. For write-one strobes,
 * write the requested bit directly through `val`; do not read-modify-write.
 *
 * In field comments, RO means read-only, R/W means read/write, and WT means a
 * write-one strobe. Reserved fields have no supported programming contract.
 */
#pragma once

#include "cores/hp_hal.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** Base address of the ESP32-C6 USB Serial/JTAG controller register bank. */
#define USB_SERIAL_JTAG_BASE UINT32_C(0x6000f000)
/** Volatile typed view of the USB Serial/JTAG controller. */
#define USB_SERIAL_JTAG ((volatile UsbSerialJtag *)USB_SERIAL_JTAG_BASE)
/** Maximum CDC-ACM packet and serial FIFO size in bytes. */
#define USB_SERIAL_JTAG_PACKET_SIZE 64u
/** Write-one strobe used to submit pending CDC-ACM IN FIFO bytes. */
#define USB_SERIAL_JTAG_WR_DONE (UINT32_C(1) << 0)

/** CDC-ACM serial FIFO at offset 0x00 (R/W); reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Read one received byte or write one byte to the TX FIFO. */
    uint32_t rdwr_byte : 8;
    uint32_t reserved_8 : 24;
  } bits;
} UsbSerialJtagEp1Reg;

/** CDC-ACM FIFO status and submit strobe at offset 0x04; reset value 0x2. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Write one to submit the pending IN packet; WT. */
    uint32_t wr_done : 1;
    /** [1] One while the CDC-ACM IN FIFO can accept bytes; RO. */
    uint32_t serial_in_ep_data_free : 1;
    /** [2] One while CDC-ACM OUT data is available to read; RO. */
    uint32_t serial_out_ep_data_avail : 1;
    uint32_t reserved_3 : 29;
  } bits;
} UsbSerialJtagEp1ConfReg;

/**
 * Interrupt bit layout shared by raw, masked-status, enable, and clear
 * registers.
 */
typedef union {
  uint32_t val;
  struct {
    /** [0] Host flush request for JTAG IN endpoint 2. */
    uint32_t jtag_in_flush : 1;
    /** [1] USB start-of-frame packet received. */
    uint32_t sof : 1;
    /** [2] Host packet received on the CDC-ACM serial OUT endpoint. */
    uint32_t serial_out_recv_pkt : 1;
    /** [3] CDC-ACM serial IN packet consumed; IN FIFO can accept data. */
    uint32_t serial_in_empty : 1;
    /** [4] USB packet identifier validation error. */
    uint32_t pid_err : 1;
    /** [5] USB CRC5 validation error. */
    uint32_t crc5_err : 1;
    /** [6] USB CRC16 validation error. */
    uint32_t crc16_err : 1;
    /** [7] USB bit-stuffing error. */
    uint32_t stuff_err : 1;
    /** [8] Host IN token received for CDC-ACM endpoint 1. */
    uint32_t in_token_rec_in_ep1 : 1;
    /** [9] USB bus reset detected. */
    uint32_t usb_bus_reset : 1;
    /** [10] Zero-length packet received on CDC-ACM serial OUT endpoint 1. */
    uint32_t out_ep1_zero_payload : 1;
    /** [11] Zero-length packet received on JTAG OUT endpoint 2. */
    uint32_t out_ep2_zero_payload : 1;
    /** [12] Host changed the CDC-ACM RTS line state. */
    uint32_t rts_chg : 1;
    /** [13] Host changed the CDC-ACM DTR line state. */
    uint32_t dtr_chg : 1;
    /** [14] Host requested the device's CDC-ACM line coding. */
    uint32_t get_line_code : 1;
    /** [15] Host supplied new CDC-ACM line coding. */
    uint32_t set_line_code : 1;
    uint32_t reserved_16 : 16;
  } bits;
} UsbSerialJtagIntReg;

/**
 * Raw interrupt latches at offset 0x08. Reset value 0x00000008 has the serial
 * IN empty flag set and all other flags clear. Hardware sets event bits and
 * software acknowledges them through INT_CLR.
 */
typedef UsbSerialJtagIntReg UsbSerialJtagIntRawReg;
/** Enabled interrupt status at offset 0x0c (RO); reset value 0. */
typedef UsbSerialJtagIntReg UsbSerialJtagIntStReg;
/** Interrupt enables at offset 0x10 (R/W); reset value 0. */
typedef UsbSerialJtagIntReg UsbSerialJtagIntEnaReg;
/** Write-one-to-clear interrupt bits at offset 0x14 (WT). */
typedef UsbSerialJtagIntReg UsbSerialJtagIntClrReg;

/** USB_SERIAL_JTAG_CONF0_REG at 0x18 (R/W). Reset value 0x00004200. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Select internal PHY when 0 or external PHY when 1. */
    uint32_t phy_sel : 1;
    /** [1] Enable software control of D+/D- pin exchange. */
    uint32_t exchg_pins_override : 1;
    /** [2] Exchange D+ and D- when the override is enabled. */
    uint32_t exchg_pins : 1;
    /**
     * [4:3] Single-ended high input threshold: 0=1.76 V, 1=1.84 V,
     * 2=1.92 V, 3=2.00 V.
     */
    uint32_t vrefh : 2;
    /**
     * [6:5] Single-ended low input threshold: 0=0.80 V, 1=0.88 V,
     * 2=0.96 V, 3=1.04 V.
     */
    uint32_t vrefl : 2;
    /** [7] Enable software control of USB input thresholds. */
    uint32_t vref_override : 1;
    /** [8] Enable software control of USB D+/D- pulls. */
    uint32_t pad_pull_override : 1;
    /** [9] Enable D+ pull-up while PAD_PULL_OVERRIDE is set. */
    uint32_t dp_pullup : 1;
    /** [10] Enable D+ pull-down while PAD_PULL_OVERRIDE is set. */
    uint32_t dp_pulldown : 1;
    /** [11] Enable D- pull-up while PAD_PULL_OVERRIDE is set. */
    uint32_t dm_pullup : 1;
    /** [12] Enable D- pull-down while PAD_PULL_OVERRIDE is set. */
    uint32_t dm_pulldown : 1;
    /** [13] Pull-up strength: 0=2.2 kOhm, 1=1.1 kOhm. */
    uint32_t pullup_value : 1;
    /** [14] Enable the USB pad function. */
    uint32_t usb_pad_enable : 1;
    /** [15] Disconnect USB-JTAG from CPU debug port and route through GPIO
     * matrix. */
    uint32_t usb_jtag_bridge_en : 1;
    uint32_t reserved_16 : 16;
  } bits;
} UsbSerialJtagConf0Reg;

/** USB_SERIAL_JTAG_TEST_REG at 0x1c (mixed R/W and RO). Reset value 0x30. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Enable USB pad test mode. Keep clear during normal operation. */
    uint32_t test_enable : 1;
    /** [1] Enable D+/D- output drive in test mode. */
    uint32_t test_usb_oe : 1;
    /** [2] D+ output value in test mode. */
    uint32_t test_tx_dp : 1;
    /** [3] D- output value in test mode. */
    uint32_t test_tx_dm : 1;
    /** [4] Differential receive indication: 0 D- above D+, 1 D+ above D-. RO.
     */
    uint32_t test_rx_rcv : 1;
    /** [5] D+ sampled value in test mode. RO. */
    uint32_t test_rx_dp : 1;
    /** [6] D- sampled value in test mode. RO. */
    uint32_t test_rx_dm : 1;
    uint32_t reserved_7 : 25;
  } bits;
} UsbSerialJtagTestReg;

/** USB_SERIAL_JTAG_JFIFO_ST_REG at 0x20 (mixed R/W and RO). Reset 0x44. */
typedef union {
  uint32_t val;
  struct {
    /** [1:0] Number of entries in the JTAG IN FIFO. RO. */
    uint32_t in_fifo_cnt : 2;
    /** [2] JTAG IN FIFO empty status. RO. */
    uint32_t in_fifo_empty : 1;
    /** [3] JTAG IN FIFO full status. RO. */
    uint32_t in_fifo_full : 1;
    /** [5:4] Number of entries in the JTAG OUT FIFO. RO. */
    uint32_t out_fifo_cnt : 2;
    /** [6] JTAG OUT FIFO empty status. RO. */
    uint32_t out_fifo_empty : 1;
    /** [7] JTAG OUT FIFO full status. RO. */
    uint32_t out_fifo_full : 1;
    /** [8] Write one to reset JTAG IN FIFO. */
    uint32_t in_fifo_reset : 1;
    /** [9] Write one to reset JTAG OUT FIFO. */
    uint32_t out_fifo_reset : 1;
    uint32_t reserved_10 : 22;
  } bits;
} UsbSerialJtagJfifoStReg;

/** USB start-of-frame number at offset 0x24. RO. */
typedef union {
  uint32_t val;
  struct {
    /** [10:0] Most recently received USB frame number. */
    uint32_t sof_frame_index : 11;
    uint32_t reserved_11 : 21;
  } bits;
} UsbSerialJtagFrameNumReg;

/**
 * Common read-only endpoint status fields. IN endpoint state resets to 1; OUT
 * endpoint state resets to 0. Buffer addresses reset to zero.
 */
typedef union {
  uint32_t val;
  struct {
    /** [1:0] Hardware endpoint state code; no state-code enum is defined here.
     */
    uint32_t state : 2;
    /** [8:2] Endpoint buffer write address in bytes. RO. */
    uint32_t wr_addr : 7;
    /** [15:9] Endpoint buffer read address in bytes. RO. */
    uint32_t rd_addr : 7;
    uint32_t reserved_16 : 16;
  } bits;
} UsbSerialJtagEndpointStReg;

/** Control endpoint IN status at offset 0x28. RO. */
typedef UsbSerialJtagEndpointStReg UsbSerialJtagInEp0StReg;
/** CDC-ACM data endpoint IN status at offset 0x2c. RO. */
typedef UsbSerialJtagEndpointStReg UsbSerialJtagInEp1StReg;
/** CDC-ACM interrupt endpoint IN status at offset 0x30. RO. */
typedef UsbSerialJtagEndpointStReg UsbSerialJtagInEp2StReg;
/** JTAG endpoint IN status at offset 0x34. RO. */
typedef UsbSerialJtagEndpointStReg UsbSerialJtagInEp3StReg;
/** Control endpoint OUT status at offset 0x38. RO. */
typedef UsbSerialJtagEndpointStReg UsbSerialJtagOutEp0StReg;
/** JTAG endpoint OUT status at offset 0x40. RO. */
typedef UsbSerialJtagEndpointStReg UsbSerialJtagOutEp2StReg;

/** CDC-ACM data endpoint OUT status at offset 0x3c. RO. */
typedef union {
  uint32_t val;
  struct {
    /** [1:0] Hardware endpoint state code; no state-code enum is defined here.
     */
    uint32_t state : 2;
    /** [8:2] Endpoint buffer write address in bytes. RO. */
    uint32_t wr_addr : 7;
    /** [15:9] Endpoint buffer read address in bytes. RO. */
    uint32_t rd_addr : 7;
    /** [22:16] Byte count in the received CDC-ACM OUT packet. RO. */
    uint32_t rec_data_cnt : 7;
    uint32_t reserved_23 : 9;
  } bits;
} UsbSerialJtagOutEp1StReg;

/** USB_SERIAL_JTAG_MISC_CONF_REG at 0x44 (R/W). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Force the controller register clock on. */
    uint32_t clk_en : 1;
    uint32_t reserved_1 : 31;
  } bits;
} UsbSerialJtagMiscConfReg;

/** USB_SERIAL_JTAG_MEM_CONF_REG at 0x48 (R/W). Reset value 0x2. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Power down USB memory. Keep clear while the controller is in use. */
    uint32_t usb_mem_pd : 1;
    /** [1] Force the USB memory clock on. */
    uint32_t usb_mem_clk_en : 1;
    uint32_t reserved_2 : 30;
  } bits;
} UsbSerialJtagMemConfReg;

/** USB_SERIAL_JTAG_CHIP_RST_REG at 0x4c (mixed RO and R/W). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Host CDC-ACM RTS line state. RO. */
    uint32_t rts : 1;
    /** [1] Host CDC-ACM DTR line state. RO. */
    uint32_t dtr : 1;
    /** [2] Set to disable hardware chip reset from USB serial line control. */
    uint32_t usb_uart_chip_rst_dis : 1;
    uint32_t reserved_3 : 29;
  } bits;
} UsbSerialJtagChipRstReg;

/** Host SET_LINE_CODING rate register at 0x50 (RO). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Host-requested data rate in bits per second. */
    uint32_t dw_dte_rate : 32;
  } bits;
} UsbSerialJtagSetLineCodeW0Reg;

/** Host SET_LINE_CODING framing register at 0x54 (RO). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Stop-bit format: 0=one, 1=one-and-a-half, 2=two. */
    uint32_t bchar_format : 8;
    /** [15:8] Parity: 0=none, 1=odd, 2=even, 3=mark, 4=space. */
    uint32_t bparity_type : 8;
    /** [23:16] Number of data bits per character. */
    uint32_t bdata_bits : 8;
    uint32_t reserved_24 : 8;
  } bits;
} UsbSerialJtagSetLineCodeW1Reg;

/** Software GET_LINE_CODING rate register at 0x58 (R/W). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Data rate returned to the host in bits per second. */
    uint32_t dw_dte_rate : 32;
  } bits;
} UsbSerialJtagGetLineCodeW0Reg;

/** Software GET_LINE_CODING framing register at 0x5c (R/W). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Number of data bits per character returned to the host. */
    uint32_t bdata_bits : 8;
    /** [15:8] Parity: 0=none, 1=odd, 2=even, 3=mark, 4=space. */
    uint32_t bparity_type : 8;
    /** [23:16] Stop-bit format: 0=one, 1=one-and-a-half, 2=two. */
    uint32_t bchar_format : 8;
    uint32_t reserved_24 : 8;
  } bits;
} UsbSerialJtagGetLineCodeW1Reg;

/** USB_SERIAL_JTAG_CONFIG_UPDATE_REG at 0x60 (WT). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Write one to copy staged APB values to the USB 48 MHz domain. */
    uint32_t config_update : 1;
    uint32_t reserved_1 : 31;
  } bits;
} UsbSerialJtagConfigUpdateReg;

/** USB_SERIAL_JTAG_SER_AFIFO_CONFIG_REG at 0x64 (mixed R/W and RO). Reset 0x10.
 */
typedef union {
  uint32_t val;
  struct {
    /** [0] Reset CDC-ACM IN FIFO write clock domain. */
    uint32_t serial_in_afifo_reset_wr : 1;
    /** [1] Reset CDC-ACM IN FIFO read clock domain. */
    uint32_t serial_in_afifo_reset_rd : 1;
    /** [2] Reset CDC-ACM OUT FIFO write clock domain. */
    uint32_t serial_out_afifo_reset_wr : 1;
    /** [3] Reset CDC-ACM OUT FIFO read clock domain. */
    uint32_t serial_out_afifo_reset_rd : 1;
    /** [4] CDC-ACM OUT FIFO empty in the read clock domain. RO. */
    uint32_t serial_out_afifo_rempty : 1;
    /** [5] CDC-ACM IN FIFO full in the write clock domain. RO. */
    uint32_t serial_in_afifo_wfull : 1;
    uint32_t reserved_6 : 26;
  } bits;
} UsbSerialJtagSerAfifoConfigReg;

/** USB_SERIAL_JTAG_BUS_RESET_ST_REG at 0x68 (RO). Reset value 1. */
typedef union {
  uint32_t val;
  struct {
    /** [0] One when the USB bus reset is released; zero while reset is active.
     */
    uint32_t usb_bus_reset_st : 1;
    uint32_t reserved_1 : 31;
  } bits;
} UsbSerialJtagBusResetStReg;

/** USB_SERIAL_JTAG_DATE_REG at 0x80 (R/W). Reset value 0x02109220. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] Controller revision value. */
    uint32_t date : 32;
  } bits;
} UsbSerialJtagDateReg;

/**
 * USB Serial/JTAG controller register bank. `const` members are read-only;
 * members with mixed status and control bits remain writable as a whole word.
 */
typedef struct {
  UsbSerialJtagEp1Reg ep1;                              // 0x00
  UsbSerialJtagEp1ConfReg ep1_conf;                     // 0x04
  UsbSerialJtagIntRawReg int_raw;                       // 0x08
  const UsbSerialJtagIntStReg int_st;                   // 0x0c
  UsbSerialJtagIntEnaReg int_ena;                       // 0x10
  UsbSerialJtagIntClrReg int_clr;                       // 0x14
  UsbSerialJtagConf0Reg conf0;                          // 0x18
  UsbSerialJtagTestReg test;                            // 0x1c
  UsbSerialJtagJfifoStReg jfifo_st;                     // 0x20
  const UsbSerialJtagFrameNumReg fram_num;              // 0x24
  const UsbSerialJtagInEp0StReg in_ep0_st;              // 0x28
  const UsbSerialJtagInEp1StReg in_ep1_st;              // 0x2c
  const UsbSerialJtagInEp2StReg in_ep2_st;              // 0x30
  const UsbSerialJtagInEp3StReg in_ep3_st;              // 0x34
  const UsbSerialJtagOutEp0StReg out_ep0_st;            // 0x38
  const UsbSerialJtagOutEp1StReg out_ep1_st;            // 0x3c
  const UsbSerialJtagOutEp2StReg out_ep2_st;            // 0x40
  UsbSerialJtagMiscConfReg misc_conf;                   // 0x44
  UsbSerialJtagMemConfReg mem_conf;                     // 0x48
  UsbSerialJtagChipRstReg chip_rst;                     // 0x4c
  const UsbSerialJtagSetLineCodeW0Reg set_line_code_w0; // 0x50
  const UsbSerialJtagSetLineCodeW1Reg set_line_code_w1; // 0x54
  UsbSerialJtagGetLineCodeW0Reg get_line_code_w0;       // 0x58
  UsbSerialJtagGetLineCodeW1Reg get_line_code_w1;       // 0x5c
  UsbSerialJtagConfigUpdateReg config_update;           // 0x60
  UsbSerialJtagSerAfifoConfigReg ser_afifo_config;      // 0x64
  const UsbSerialJtagBusResetStReg bus_reset_st;        // 0x68
  uint32_t reserved_6c[5];                              // 0x6c..0x7c
  UsbSerialJtagDateReg date;                            // 0x80
} UsbSerialJtag;

_Static_assert(offsetof(UsbSerialJtag, date) == 0x80,
               "USB Serial/JTAG date register offset");
_Static_assert(sizeof(UsbSerialJtag) == 0x84,
               "USB Serial/JTAG register bank size");

/**
 * @brief Gate or ungate the USB Serial/JTAG controller bus clock.
 * @param enable True enables the APB clock. False gates it off.
 */
static inline void usb_serial_jtag_enable_clock(bool enable) {
  HP_PCR->usb_device_conf.bits.usb_device_clk_en = enable;
}

/**
 * @brief Return whether the USB Serial/JTAG bus clock is enabled.
 * @return True when the APB clock gate is open.
 */
static inline bool usb_serial_jtag_clock_enabled(void) {
  return HP_PCR->usb_device_conf.bits.usb_device_clk_en != 0;
}

/**
 * @brief Assert and release the USB Serial/JTAG controller reset.
 *
 * The clock gate must be enabled before calling this function. Register
 * contents return to reset values and any active USB connection is lost.
 */
static inline void usb_serial_jtag_reset(void) {
  HP_PCR->usb_device_conf.bits.usb_device_rst_en = 1;
  HP_PCR->usb_device_conf.bits.usb_device_rst_en = 0;
}

/**
 * @brief Power and clock the USB Serial/JTAG memory block.
 * @param enable True removes power-down and enables its clock.
 */
static inline void usb_serial_jtag_set_memory_enabled(bool enable) {
  UsbSerialJtagMemConfReg mem = {.val = USB_SERIAL_JTAG->mem_conf.val};
  mem.bits.usb_mem_pd = !enable;
  mem.bits.usb_mem_clk_en = enable;
  USB_SERIAL_JTAG->mem_conf.val = mem.val;
}

/**
 * @brief Configure the default internal USB PHY and enable the USB pads.
 *
 * Selects the internal PHY and enables both USB PHY pads without changing
 * other CONF0 fields.
 */
static inline void usb_serial_jtag_phy_set_defaults(void) {
  UsbSerialJtagConf0Reg conf = {.val = USB_SERIAL_JTAG->conf0.val};
  conf.bits.phy_sel = 0;
  conf.bits.usb_pad_enable = 1;
  USB_SERIAL_JTAG->conf0.val = conf.val;
}

/**
 * @brief Enable or disable the USB PHY pads.
 * @param enable True enables both USB pads.
 */
static inline void usb_serial_jtag_phy_enable_pads(bool enable) {
  UsbSerialJtagConf0Reg conf = {.val = USB_SERIAL_JTAG->conf0.val};
  conf.bits.usb_pad_enable = enable;
  USB_SERIAL_JTAG->conf0.val = conf.val;
}

/**
 * @brief Enable or disable swapping D+ and D- through CONF0.
 * @param enable True swaps the USB pins.
 */
static inline void usb_serial_jtag_phy_set_pin_exchange(bool enable) {
  UsbSerialJtagConf0Reg conf = {.val = USB_SERIAL_JTAG->conf0.val};
  conf.bits.exchg_pins_override = 1;
  conf.bits.exchg_pins = enable;
  USB_SERIAL_JTAG->conf0.val = conf.val;
}

/**
 * @brief Read the raw interrupt latch without clearing it.
 * @return Bit mask using UsbSerialJtagIntReg bit positions.
 */
static inline uint32_t usb_serial_jtag_interrupt_raw(void) {
  return USB_SERIAL_JTAG->int_raw.val;
}

/**
 * @brief Read the enabled interrupt status without clearing it.
 * @return Bit mask using UsbSerialJtagIntReg bit positions.
 */
static inline uint32_t usb_serial_jtag_interrupt_status(void) {
  return USB_SERIAL_JTAG->int_st.val;
}

/**
 * @brief Read the interrupt enable mask.
 * @return Bit mask using UsbSerialJtagIntReg bit positions.
 */
static inline uint32_t usb_serial_jtag_interrupt_enabled(void) {
  return USB_SERIAL_JTAG->int_ena.val;
}

/**
 * @brief Enable selected USB Serial/JTAG interrupt sources.
 * @param mask Bit mask using UsbSerialJtagIntReg bit positions.
 */
static inline void usb_serial_jtag_interrupt_enable(uint32_t mask) {
  UsbSerialJtagIntEnaReg enabled = {.val = USB_SERIAL_JTAG->int_ena.val};
  enabled.val |= mask;
  USB_SERIAL_JTAG->int_ena.val = enabled.val;
}

/**
 * @brief Disable selected USB Serial/JTAG interrupt sources.
 * @param mask Bit mask using UsbSerialJtagIntReg bit positions.
 */
static inline void usb_serial_jtag_interrupt_disable(uint32_t mask) {
  UsbSerialJtagIntEnaReg enabled = {.val = USB_SERIAL_JTAG->int_ena.val};
  enabled.val &= ~mask;
  USB_SERIAL_JTAG->int_ena.val = enabled.val;
}

/**
 * @brief Acknowledge selected latched USB Serial/JTAG interrupt events.
 * @param mask Write-one-to-clear bit mask using UsbSerialJtagIntReg bit
 *     positions.
 */
static inline void usb_serial_jtag_interrupt_clear(uint32_t mask) {
  USB_SERIAL_JTAG->int_clr.val = mask;
}

/**
 * @brief Return whether the CDC-ACM IN FIFO can accept a byte.
 * @return True when the IN FIFO has room.
 */
static inline bool usb_serial_jtag_tx_ready(void) {
  return USB_SERIAL_JTAG->ep1_conf.bits.serial_in_ep_data_free != 0;
}

/**
 * @brief Return whether CDC-ACM OUT data is available.
 * @return True when at least one received byte is waiting.
 */
static inline bool usb_serial_jtag_rx_ready(void) {
  return USB_SERIAL_JTAG->ep1_conf.bits.serial_out_ep_data_avail != 0;
}

/**
 * @brief Read the current CDC-ACM OUT packet length.
 * @return Number of bytes available in the current OUT packet, 0 through 64.
 */
static inline uint8_t usb_serial_jtag_rx_count(void) {
  return (uint8_t)USB_SERIAL_JTAG->out_ep1_st.bits.rec_data_cnt;
}

/**
 * @brief Submit the bytes currently staged in the CDC-ACM IN FIFO.
 *
 * Writes the WR_DONE strobe directly. A full 64-byte packet may still need a
 * zero-length packet after the host consumes it so the host releases it.
 */
static inline void usb_serial_jtag_tx_submit(void) {
  USB_SERIAL_JTAG->ep1_conf.val = USB_SERIAL_JTAG_WR_DONE;
}

/**
 * @brief Apply staged APB configuration fields to the USB 48 MHz domain.
 *
 * Writes the CONFIG_UPDATE strobe. Use after changing fields that require
 * synchronization into the USB clock domain.
 */
static inline void usb_serial_jtag_config_update(void) {
  USB_SERIAL_JTAG->config_update.val = 1;
}

/**
 * @brief Initialize the USB Serial/JTAG controller for normal use.
 *
 * Enables the bus clock, selects the internal PHY and enables the USB pads.
 * Like the ESP-IDF driver, it does not reset the controller or modify memory
 * power, because the reset defaults already enable the controller memory and
 * resetting after boot loses the existing USB enumeration while the host keeps
 * using the old device address. Interrupt enables and peripheral interrupt
 * routing are left unchanged.
 */
static inline void usb_serial_jtag_init(void) {
  usb_serial_jtag_enable_clock(true);
  usb_serial_jtag_phy_set_defaults();
}
