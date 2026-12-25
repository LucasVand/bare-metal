/**
 * @file uart_hal.h
 * @brief ESP32-C6 HP UART0 and UART1 register definitions.
 *
 * UART0 and UART1 have the same 0xA0-byte register layout and separate
 * 128-byte transmit and receive FIFOs. Enable the peripheral and function
 * clocks, release reset, and route the pads before using either controller.
 * Each register is an aligned 32-bit word. Use the `val` member for a whole
 * register access and the `bits` member for named fields. FIFO reads consume
 * received bytes; FIFO writes enqueue transmit bytes.
 *
 * Registers marked SYNC stage configuration in the APB clock domain. Wait for
 * `reg_update.bits.update` to clear, change the staged fields, set the update
 * bit, then wait for hardware to clear it before relying on the new settings.
 * Use `val` for FIFO accesses and write-one or self-clearing controls; a
 * bitfield assignment may read the register before writing it. Keep reserved
 * fields unchanged. Serialize shared register changes and give each FIFO a
 * single owner or protect access.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

/** First HP UART register bank. */
#define UART0_BASE UINT32_C(0x60000000)
/** Second HP UART register bank. */
#define UART1_BASE UINT32_C(0x60001000)

/**
 * UART_INT_RAW_REG (0x04), UART_INT_ST_REG (0x08), UART_INT_ENA_REG (0x0c)
 * and UART_INT_CLR_REG (0x10) share these bit positions. Raw status resets to
 * 0x00000002; masked status and enables reset to zero. INT_CLR is
 * write-one-to-clear.
 */
typedef union {
  uint32_t val;
  struct {
    /** [0] RX FIFO count is above its configured full threshold. */
    uint32_t rxfifo_full : 1;
    /** [1] TX FIFO count is below its configured empty threshold. */
    uint32_t txfifo_empty : 1;
    /** [2] Parity error detected in received data. */
    uint32_t parity_err : 1;
    /** [3] Frame-format error detected in received data. */
    uint32_t frm_err : 1;
    /** [4] A received byte was lost because the RX FIFO was full. */
    uint32_t rxfifo_ovf : 1;
    /** [5] DSR input changed state. */
    uint32_t dsr_chg : 1;
    /** [6] CTS input changed state. */
    uint32_t cts_chg : 1;
    /** [7] RX remained low for a full character after a stop bit. */
    uint32_t brk_det : 1;
    /** [8] RX idle timeout elapsed after at least one byte arrived. */
    uint32_t rxfifo_tout : 1;
    /** [9] XON character received while software flow control is enabled. */
    uint32_t sw_xon : 1;
    /** [10] XOFF character received while software flow control is enabled. */
    uint32_t sw_xoff : 1;
    /** [11] Glitch detected while receiving a start bit. */
    uint32_t glitch_det : 1;
    /** [12] Transmitter finished sending the configured break characters. */
    uint32_t tx_brk_done : 1;
    /** [13] Configured post-transmit idle interval elapsed. */
    uint32_t tx_brk_idle_done : 1;
    /** [14] All bytes and the final stop bit have left the transmitter. */
    uint32_t tx_done : 1;
    /** [15] Parity error detected in RS-485 mode. */
    uint32_t rs485_parity_err : 1;
    /** [16] Frame error detected in RS-485 mode. */
    uint32_t rs485_frm_err : 1;
    /** [17] TX/RX collision detected in RS-485 mode. */
    uint32_t rs485_clash : 1;
    /** [18] Configured repeated AT command character sequence detected. */
    uint32_t at_cmd_char_det : 1;
    /** [19] UART receive activity triggered the configured wake condition. */
    uint32_t wakeup : 1;
    uint32_t reserved_20 : 12;
  } bits;
} UartIntReg;

/** UART_FIFO_REG at offset 0x00 (R/W). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Read one received byte or write one byte to the TX FIFO. */
    uint32_t rdwr_byte : 8;
    uint32_t reserved_8 : 24;
  } bits;
} UartFifoReg;

/**
 * UART_CLKDIV_SYNC_REG at offset 0x14 (R/W, synchronized). Reset value 0x2b6
 * with fractional divisor zero.
 */
typedef union {
  uint32_t val;
  struct {
    /** [11:0] Integer baud divisor; reset value 0x2b6. */
    uint32_t clkdiv : 12;
    uint32_t reserved_12 : 8;
    /** [23:20] Fractional divisor in sixteenths; reset value 0. */
    uint32_t clkdiv_frag : 4;
    uint32_t reserved_24 : 8;
  } bits;
} UartClkdivReg;

/** UART_RX_FILT_REG at offset 0x18 (R/W). Reset value 0x00000008. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Reject RX pulses shorter than this many UART clock cycles. */
    uint32_t glitch_filt : 8;
    /** [8] Enable the RX glitch filter; reset value 0. */
    uint32_t glitch_filt_en : 1;
    uint32_t reserved_9 : 23;
  } bits;
} UartRxFiltReg;

/** UART_STATUS_REG at offset 0x1c (RO). Reset value 0xe000c000. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Number of received bytes waiting in the RX FIFO. */
    uint32_t rxfifo_cnt : 8;
    uint32_t reserved_8 : 5;
    /** [13] Sampled internal DSR input level. */
    uint32_t dsrn : 1;
    /** [14] Sampled internal CTS input level. */
    uint32_t ctsn : 1;
    /** [15] Sampled internal RXD input level. */
    uint32_t rxd : 1;
    /** [23:16] Number of bytes waiting in the TX FIFO. */
    uint32_t txfifo_cnt : 8;
    uint32_t reserved_24 : 5;
    /** [29] Internal DTR output level. */
    uint32_t dtrn : 1;
    /** [30] Internal RTS output level. */
    uint32_t rtsn : 1;
    /** [31] Internal TXD output level. */
    uint32_t txd : 1;
  } bits;
} UartStatusReg;

/**
 * UART_CONF0_SYNC_REG at offset 0x20 (R/W, synchronized). Reset value
 * 0x0010001c selects 8 data bits, one stop bit, and enabled UART memory clock;
 * other controls are clear.
 */
typedef union {
  uint32_t val;
  struct {
    /** [0] Parity value: 0 even, 1 odd; used when parity is enabled. */
    uint32_t parity : 1;
    /** [1] Enable parity generation and checking; reset value 0. */
    uint32_t parity_en : 1;
    /** [3:2] Data bits: 0=5, 1=6, 2=7, 3=8; reset value 3. */
    uint32_t bit_num : 2;
    /** [5:4] Stop bits: 1=1, 2=1.5, 3=2; zero is invalid. */
    uint32_t stop_bit_num : 2;
    /** [6] Send break characters after queued TX data. */
    uint32_t txd_brk : 1;
    /** [7] Enable IrDA half-duplex operation. */
    uint32_t irda_dplx : 1;
    /** [8] Enable the IrDA transmitter. */
    uint32_t irda_tx_en : 1;
    /** [9] Select the IrDA transmitter pulse-width control behavior. */
    uint32_t irda_wctl : 1;
    /** [10] Invert the IrDA TX signal. */
    uint32_t irda_tx_inv : 1;
    /** [11] Invert the IrDA RX signal. */
    uint32_t irda_rx_inv : 1;
    /** [12] Loop TXD/RTS/DTR signals back to RXD/CTS/DSR. */
    uint32_t loopback : 1;
    /** [13] Enable CTS-based transmit flow control. */
    uint32_t tx_flow_en : 1;
    /** [14] Enable IrDA protocol operation. */
    uint32_t irda_en : 1;
    /** [15] Invert RXD before frame decoding. */
    uint32_t rxd_inv : 1;
    /** [16] Invert TXD output. */
    uint32_t txd_inv : 1;
    /** [17] Disable RX data overflow detection. */
    uint32_t dis_rx_dat_ovf : 1;
    /** [18] Discard received bytes that have parity or frame errors. */
    uint32_t err_wr_mask : 1;
    /** [19] Enable automatic baud-rate measurement. */
    uint32_t autobaud_en : 1;
    /** [20] Enable UART memory clock gating; reset value 1. */
    uint32_t mem_clk_en : 1;
    /** [21] Software RTS state; automatic RX flow control can override it. */
    uint32_t sw_rts : 1;
    /** [22] Write one to reset the RX FIFO; clear for normal reception. */
    uint32_t rxfifo_rst : 1;
    /** [23] Write one to reset the TX FIFO; clear for normal transmission. */
    uint32_t txfifo_rst : 1;
    uint32_t reserved_24 : 8;
  } bits;
} UartConf0Reg;

/**
 * UART_CONF1_REG at offset 0x24 (R/W). Reset value 0x00006060 sets RX/TX
 * thresholds to 0x60; polarity, software DTR, and clock override reset to zero.
 */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] RX FIFO count above which RXFIFO_FULL_INT is raised. */
    uint32_t rxfifo_full_thrhd : 8;
    /** [15:8] TX FIFO count below which TXFIFO_EMPTY_INT is raised. */
    uint32_t txfifo_empty_thrhd : 8;
    /** [16] Invert CTS input. */
    uint32_t cts_inv : 1;
    /** [17] Invert DSR input. */
    uint32_t dsr_inv : 1;
    /** [18] Invert RTS output. */
    uint32_t rts_inv : 1;
    /** [19] Invert DTR output. */
    uint32_t dtr_inv : 1;
    /** [20] Software DTR output state. */
    uint32_t sw_dtr : 1;
    /** [21] Force the register clock on; zero allows write-only clocking. */
    uint32_t clk_en : 1;
    uint32_t reserved_22 : 10;
  } bits;
} UartConf1Reg;

/** UART_HWFC_CONF_SYNC_REG at offset 0x2c (R/W, synchronized). Reset value 0.
 */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] RX occupancy threshold that raises RTS. */
    uint32_t rx_flow_thrhd : 8;
    /** [8] Enable automatic RTS control; zero selects software RTS. */
    uint32_t rx_flow_en : 1;
    uint32_t reserved_9 : 23;
  } bits;
} UartHwfcConfReg;

/** UART_SLEEP_CONF0_REG at offset 0x30 (R/W). All wake bytes reset to zero. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Wake pattern byte 1. */
    uint32_t wk_char1 : 8;
    /** [15:8] Wake pattern byte 2. */
    uint32_t wk_char2 : 8;
    /** [23:16] Wake pattern byte 3. */
    uint32_t wk_char3 : 8;
    /** [31:24] Wake pattern byte 4. */
    uint32_t wk_char4 : 8;
  } bits;
} UartSleepConf0Reg;

/** UART_SLEEP_CONF1_REG at offset 0x34 (R/W). Wake byte 0 resets to zero. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Wake pattern byte 0. */
    uint32_t wk_char0 : 8;
    uint32_t reserved_8 : 24;
  } bits;
} UartSleepConf1Reg;

/** UART_SLEEP_CONF2_REG at offset 0x38 (R/W). Reset value 0x001404f0. */
typedef union {
  uint32_t val;
  struct {
    /** [9:0] Mode 0 edge threshold; wake occurs at this count plus three. */
    uint32_t active_threshold : 10;
    /** [17:10] Mode 1 RX FIFO occupancy threshold. */
    uint32_t rx_wake_up_thrhd : 8;
    /** [20:18] Mode 3 wake pattern length, from one through five bytes. */
    uint32_t wk_char_num : 3;
    /** [25:21] One skips the matching wake pattern byte. */
    uint32_t wk_char_mask : 5;
    /** [27:26] 0 edges, 1 RX FIFO threshold, 2 start bit, 3 byte sequence. */
    uint32_t wk_mode_sel : 2;
    uint32_t reserved_28 : 4;
  } bits;
} UartSleepConf2Reg;

/** UART_SWFC_CONF0_SYNC_REG at 0x3c (R/W, synchronized). Reset value 0x1311. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Transmitted XON character; reset value 0x11. */
    uint32_t xon_char : 8;
    /** [15:8] Transmitted XOFF character; reset value 0x13. */
    uint32_t xoff_char : 8;
    /** [16] Permit XON/XOFF output while TX is flow-controlled. */
    uint32_t xon_xoff_still_send : 1;
    /** [17] Enable software XON/XOFF flow control. */
    uint32_t sw_flow_con_en : 1;
    /** [18] Remove XON/XOFF bytes from the RX FIFO. */
    uint32_t xonoff_del : 1;
    /** [19] Force the transmitter to resume. */
    uint32_t force_xon : 1;
    /** [20] Force the transmitter to pause. */
    uint32_t force_xoff : 1;
    /** [21] Send XON after the current byte; hardware clears this request. */
    uint32_t send_xon : 1;
    /** [22] Send XOFF after the current byte; hardware clears this request. */
    uint32_t send_xoff : 1;
    uint32_t reserved_23 : 9;
  } bits;
} UartSwfcConf0Reg;

/** UART_SWFC_CONF1_REG at offset 0x40 (R/W). Reset value 0x0000e000. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Send XON when RX occupancy drops below this count. */
    uint32_t xon_threshold : 8;
    /** [15:8] Send XOFF when RX occupancy rises above this count. */
    uint32_t xoff_threshold : 8;
    uint32_t reserved_16 : 16;
  } bits;
} UartSwfcConf1Reg;

/** UART_TXBRK_CONF_SYNC_REG at 0x44 (R/W, synchronized). Reset value 0x0a. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Number of NULL characters emitted when TXD_BRK is enabled. */
    uint32_t tx_brk_num : 8;
    uint32_t reserved_8 : 24;
  } bits;
} UartTxbrkConfReg;

/** UART_IDLE_CONF_SYNC_REG at 0x48 (R/W, synchronized). Reset value 0x00040100.
 */
typedef union {
  uint32_t val;
  struct {
    /** [9:0] RX idle bit times that terminate a received frame. */
    uint32_t rx_idle_thrhd : 10;
    /** [19:10] Minimum TX idle bit times between transfers. */
    uint32_t tx_idle_num : 10;
    uint32_t reserved_20 : 12;
  } bits;
} UartIdleConfReg;

/** UART_RS485_CONF_SYNC_REG at 0x4c (R/W, synchronized). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Enable RS-485 mode. */
    uint32_t rs485_en : 1;
    /** [1] Delay TX start by one bit time. */
    uint32_t dl0_en : 1;
    /** [2] Delay TX end by one bit time. */
    uint32_t dl1_en : 1;
    /** [3] Keep RX active during TX for bus monitoring. */
    uint32_t rs485tx_rx_en : 1;
    /** [4] Permit TX while RX is active. */
    uint32_t rs485rxby_tx_en : 1;
    /** [5] RX data delay in bit times. */
    uint32_t rs485_rx_dly_num : 1;
    /** [9:6] TX data delay in bit times. */
    uint32_t rs485_tx_dly_num : 4;
    uint32_t reserved_10 : 22;
  } bits;
} UartRs485ConfReg;

/** UART_AT_CMD_PRECNT_SYNC_REG at 0x50 (R/W, synchronized). Reset value 0x0901.
 */
typedef union {
  uint32_t val;
  struct {
    /** [15:0] Required idle bit times before the first AT command byte. */
    uint32_t pre_idle_num : 16;
    uint32_t reserved_16 : 16;
  } bits;
} UartAtCmdPrecntReg;

/** UART_AT_CMD_POSTCNT_SYNC_REG at 0x54 (R/W, synchronized). Reset value
 * 0x0901. */
typedef union {
  uint32_t val;
  struct {
    /** [15:0] Idle bit times required after an AT command sequence. */
    uint32_t post_idle_num : 16;
    uint32_t reserved_16 : 16;
  } bits;
} UartAtCmdPostcntReg;

/** UART_AT_CMD_GAPTOUT_SYNC_REG at 0x58 (R/W, synchronized). Reset value 11. */
typedef union {
  uint32_t val;
  struct {
    /** [15:0] Maximum bit-time gap between consecutive command characters. */
    uint32_t rx_gap_tout : 16;
    uint32_t reserved_16 : 16;
  } bits;
} UartAtCmdGapToutReg;

/** UART_AT_CMD_CHAR_SYNC_REG at 0x5c (R/W, synchronized). Reset value
 * 0x0000032b. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] Command character to detect; reset value is ASCII '+'. */
    uint32_t at_cmd_char : 8;
    /** [15:8] Consecutive matches required to raise AT_CMD_CHAR_DET_INT. */
    uint32_t char_num : 8;
    uint32_t reserved_16 : 16;
  } bits;
} UartAtCmdCharReg;

/** UART_TOUT_CONF_SYNC_REG at 0x64 (R/W, synchronized). Reset value 0x0028. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Enable RX timeout detection. */
    uint32_t rx_tout_en : 1;
    uint32_t reserved_1 : 1;
    /** [11:2] Idle bit times before RXFIFO_TOUT_INT is raised. */
    uint32_t rx_tout_thrhd : 10;
    uint32_t reserved_12 : 20;
  } bits;
} UartToutConfReg;

/** UART_MEM_TX_STATUS_REG at 0x68 (RO). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] TX FIFO SRAM write offset. */
    uint32_t tx_sram_waddr : 8;
    uint32_t reserved_8 : 1;
    /** [16:9] TX FIFO SRAM read offset. */
    uint32_t tx_sram_raddr : 8;
    uint32_t reserved_17 : 15;
  } bits;
} UartMemTxStatusReg;

/** UART_MEM_RX_STATUS_REG at 0x6c (RO). Reset value 0x00010080. */
typedef union {
  uint32_t val;
  struct {
    /** [7:0] RX FIFO SRAM read offset. */
    uint32_t rx_sram_raddr : 8;
    uint32_t reserved_8 : 1;
    /** [16:9] RX FIFO SRAM write offset. */
    uint32_t rx_sram_waddr : 8;
    uint32_t reserved_17 : 15;
  } bits;
} UartMemRxStatusReg;

/** UART_FSM_STATUS_REG at 0x70 (RO). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [3:0] RX state code; numeric state mapping is not defined here. */
    uint32_t st_urx_out : 4;
    /** [7:4] TX state code; use TX_DONE_INT to detect completed TX. */
    uint32_t st_utx_out : 4;
    uint32_t reserved_8 : 24;
  } bits;
} UartFsmStatusReg;

/** UART_POSPULSE_REG at 0x74 (RO). Reset value 0x00000fff. */
typedef union {
  uint32_t val;
  struct {
    /** [11:0] Minimum rising-edge pulse interval in UART clock cycles. */
    uint32_t posedge_min_cnt : 12;
    uint32_t reserved_12 : 20;
  } bits;
} UartPospulseReg;

/** UART_NEGPULSE_REG at 0x78 (RO). Reset value 0x00000fff. */
typedef union {
  uint32_t val;
  struct {
    /** [11:0] Minimum falling-edge pulse interval in UART clock cycles. */
    uint32_t negedge_min_cnt : 12;
    uint32_t reserved_12 : 20;
  } bits;
} UartNegpulseReg;

/** UART_LOWPULSE_REG at 0x7c (RO). Reset value 0x00000fff. */
typedef union {
  uint32_t val;
  struct {
    /** [11:0] Measured low interval in APB clock cycles. */
    uint32_t lowpulse_min_cnt : 12;
    uint32_t reserved_12 : 20;
  } bits;
} UartLowpulseReg;

/** UART_HIGHPULSE_REG at 0x80 (RO). Reset value 0x00000fff. */
typedef union {
  uint32_t val;
  struct {
    /** [11:0] Measured high interval in APB clock cycles. */
    uint32_t highpulse_min_cnt : 12;
    uint32_t reserved_12 : 20;
  } bits;
} UartHighpulseReg;

/** UART_RXD_CNT_REG at 0x84 (RO). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [9:0] Number of RXD edge transitions observed. */
    uint32_t rxd_edge_cnt : 10;
    uint32_t reserved_10 : 22;
  } bits;
} UartRxdCntReg;

/** UART_CLK_CONF_REG at 0x88 (R/W). Reset value 0x03000000. */
typedef union {
  uint32_t val;
  struct {
    uint32_t reserved_0 : 24;
    /** [24] Enable the TX core clock; reset value 1. */
    uint32_t tx_sclk_en : 1;
    /** [25] Enable the RX core clock; reset value 1. */
    uint32_t rx_sclk_en : 1;
    /** [26] Pulse high then low to reset the TX core. */
    uint32_t tx_rst_core : 1;
    /** [27] Pulse high then low to reset the RX core. */
    uint32_t rx_rst_core : 1;
    uint32_t reserved_28 : 4;
  } bits;
} UartClkConfReg;

/** UART_DATE_REG at 0x8c (R/W). Reset value 0x02201260. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] UART revision value; reset value 0x02201260. */
    uint32_t date : 32;
  } bits;
} UartDateReg;

/** UART_AFIFO_STATUS_REG at 0x90 (RO). Reset value 0x0000000a. */
typedef union {
  uint32_t val;
  struct {
    /** [0] TX async FIFO full. */
    uint32_t tx_afifo_full : 1;
    /** [1] TX async FIFO empty; reset value 1. */
    uint32_t tx_afifo_empty : 1;
    /** [2] RX async FIFO full. */
    uint32_t rx_afifo_full : 1;
    /** [3] RX async FIFO empty; reset value 1. */
    uint32_t rx_afifo_empty : 1;
    uint32_t reserved_4 : 28;
  } bits;
} UartAfifoStatusReg;

/** UART_REG_UPDATE_REG at 0x98 (WT). Reset value 0. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Write one to apply staged SYNC fields; hardware clears on
     * completion. */
    uint32_t update : 1;
    uint32_t reserved_1 : 31;
  } bits;
} UartRegUpdateReg;

/** UART_ID_REG at 0x9c (R/W). Reset value 0x00000500. */
typedef union {
  uint32_t val;
  struct {
    /** [31:0] UART identifier value; reset value 0x500. */
    uint32_t id : 32;
  } bits;
} UartIdReg;

/**
 * Memory map shared by UART0 and UART1. Reserved words preserve the hardware
 * offsets. `const` members are read-only status registers.
 */
typedef struct {
  UartFifoReg fifo;                       // 0x00 R/W
  UartIntReg int_raw;                     // 0x04 raw status, reset 0x2
  const UartIntReg int_st;                // 0x08 RO, reset 0
  UartIntReg int_ena;                     // 0x0c R/W, reset 0
  UartIntReg int_clr;                     // 0x10 WT, write one to clear
  UartClkdivReg clkdiv;                   // 0x14
  UartRxFiltReg rx_filt;                  // 0x18
  const UartStatusReg status;             // 0x1c
  UartConf0Reg conf0;                     // 0x20
  UartConf1Reg conf1;                     // 0x24
  uint32_t reserved_28;                   // 0x28
  UartHwfcConfReg hwfc_conf;              // 0x2c
  UartSleepConf0Reg sleep_conf0;          // 0x30
  UartSleepConf1Reg sleep_conf1;          // 0x34
  UartSleepConf2Reg sleep_conf2;          // 0x38
  UartSwfcConf0Reg swfc_conf0;            // 0x3c
  UartSwfcConf1Reg swfc_conf1;            // 0x40
  UartTxbrkConfReg txbrk_conf;            // 0x44
  UartIdleConfReg idle_conf;              // 0x48
  UartRs485ConfReg rs485_conf;            // 0x4c
  UartAtCmdPrecntReg at_cmd_precnt;       // 0x50
  UartAtCmdPostcntReg at_cmd_postcnt;     // 0x54
  UartAtCmdGapToutReg at_cmd_gaptout;     // 0x58
  UartAtCmdCharReg at_cmd_char;           // 0x5c
  uint32_t reserved_60;                   // 0x60
  UartToutConfReg tout_conf;              // 0x64
  const UartMemTxStatusReg mem_tx_status; // 0x68
  const UartMemRxStatusReg mem_rx_status; // 0x6c
  const UartFsmStatusReg fsm_status;      // 0x70
  const UartPospulseReg pospulse;         // 0x74
  const UartNegpulseReg negpulse;         // 0x78
  const UartLowpulseReg lowpulse;         // 0x7c
  const UartHighpulseReg highpulse;       // 0x80
  const UartRxdCntReg rxd_cnt;            // 0x84
  UartClkConfReg clk_conf;                // 0x88
  UartDateReg date;                       // 0x8c
  const UartAfifoStatusReg afifo_status;  // 0x90
  uint32_t reserved_94;                   // 0x94
  UartRegUpdateReg reg_update;            // 0x98
  UartIdReg id;                           // 0x9c
} UartRegisters;

/** Typed UART0 register-bank pointer. */
#define UART0 ((volatile UartRegisters *)(uintptr_t)UART0_BASE)
/** Typed UART1 register-bank pointer. */
#define UART1 ((volatile UartRegisters *)(uintptr_t)UART1_BASE)

/** Resolve UART0 or UART1 base to its typed register bank. */
static inline volatile UartRegisters *uart_controller(uint32_t base) {
  return (volatile UartRegisters *)(uintptr_t)base;
}

/** Resolve a raw UART register byte offset. Retained for low-level callers. */
volatile uint32_t *uart_reg(uint32_t base, uint32_t offset);
/** Form a volatile pointer from a UART base and a byte offset. */
#define UART_REG(base, offset)                                                 \
  ((volatile uint32_t *)(uintptr_t)((base) + (offset)))

/** Byte offsets retained for callers using uart_reg(); typed code uses
 * UartRegisters. */
#define UART_FIFO_REG 0x00u
#define UART_INT_RAW_REG 0x04u
#define UART_INT_ST_REG 0x08u
#define UART_INT_ENA_REG 0x0cu
#define UART_INT_CLR_REG 0x10u
#define UART_CLKDIV_SYNC_REG 0x14u
#define UART_RX_FILT_REG 0x18u
#define UART_STATUS_REG 0x1cu
#define UART_CONF0_SYNC_REG 0x20u
#define UART_CONF1_REG 0x24u
#define UART_HWFC_CONF_SYNC_REG 0x2cu
#define UART_SLEEP_CONF0_REG 0x30u
#define UART_SLEEP_CONF1_REG 0x34u
#define UART_SLEEP_CONF2_REG 0x38u
#define UART_SWFC_CONF0_SYNC_REG 0x3cu
#define UART_SWFC_CONF1_REG 0x40u
#define UART_TXBRK_CONF_SYNC_REG 0x44u
#define UART_IDLE_CONF_SYNC_REG 0x48u
#define UART_RS485_CONF_SYNC_REG 0x4cu
#define UART_AT_CMD_PRECNT_SYNC_REG 0x50u
#define UART_AT_CMD_POSTCNT_SYNC_REG 0x54u
#define UART_AT_CMD_GAPTOUT_SYNC_REG 0x58u
#define UART_AT_CMD_CHAR_SYNC_REG 0x5cu
#define UART_TOUT_CONF_SYNC_REG 0x64u
#define UART_MEM_TX_STATUS_REG 0x68u
#define UART_MEM_RX_STATUS_REG 0x6cu
#define UART_FSM_STATUS_REG 0x70u
#define UART_POSPULSE_REG 0x74u
#define UART_NEGPULSE_REG 0x78u
#define UART_LOWPULSE_REG 0x7cu
#define UART_HIGHPULSE_REG 0x80u
#define UART_RXD_CNT_REG 0x84u
#define UART_CLK_CONF_REG 0x88u
#define UART_DATE_REG 0x8cu
#define UART_AFIFO_STATUS_REG 0x90u
#define UART_REG_UPDATE_REG 0x98u
#define UART_ID_REG 0x9cu

_Static_assert(offsetof(UartRegisters, status) == UART_STATUS_REG,
               "UART status register offset");
_Static_assert(offsetof(UartRegisters, reg_update) == UART_REG_UPDATE_REG,
               "UART update register offset");
_Static_assert(sizeof(UartRegisters) == 0xa0u, "UART register bank size");
