/**
 * @file uart_hal.h
 * @brief ESP32-C6 HP UART0 and UART1 register offsets.
 *
 * Each controller has separate 128-byte transmit and receive FIFOs. Configure
 * the APB and function clocks and route the pads first. Access registers as
 * aligned 32-bit words. Offsets are relative to the selected controller base.
 * The helpers return pointers and do not validate addresses or wait for
 * hardware.
 *
 * Before editing synchronized registers, wait until UART_REG_UPDATE_REG bit 0
 * reads zero. Configure the fields marked SYNC, then write 1 to that bit and
 * wait for hardware to clear it before relying on the new settings. One bit
 * time is the reciprocal of the configured baud rate.
 *
 * RO means read only. R/W means read and write. WT fields act when written
 * with 1. Use direct masks for interrupt acknowledgement. Leave reserved bits
 * alone. Serialize shared configuration writes and give each FIFO a single
 * owner or protect access.
 */
#pragma once

#include <stdint.h>

/** First HP UART register bank. Add one of the byte offsets below. */
#define UART0_BASE 0x60000000
/** Second HP UART register bank. Uses the same offsets as UART0. */
#define UART1_BASE 0x60001000

/**
 * Form a volatile register pointer from a controller base and byte offset.
 * Dereference once per transaction. Reading UART_FIFO_REG consumes data.
 */
#define UART_REG(base, offset) ((volatile unsigned int *)((base) + (offset)))

/**
 * @brief Resolve a UART register without accessing the device.
 * @param base UART0_BASE or UART1_BASE.
 * @param offset Aligned byte offset within the chosen bank.
 * @return Volatile word pointer. No bounds or access checks are performed.
 */
volatile uint32_t *uart_reg(uint32_t base, uint32_t offset);

/**
 * @brief Offset 0x00. Read the low byte to remove one received byte. Write a
 * byte to bits 7 through 0 to enqueue it for transmission. Check the RX count
 * or available TX capacity first. Bits 31 through 8 are reserved.
 */
#define UART_FIFO_REG 0x00

/**
 * @brief Offset 0x04. Unmasked event flags. Hardware sets flags even when
 * delivery is disabled. Acknowledge with UART_INT_CLR_REG. The same bit
 * positions apply to INT_ST, INT_ENA and INT_CLR. The reset values below apply
 * to raw status only.
 * - [0] RXFIFO_FULL_INT — RX FIFO byte count exceeds RXFIFO_FULL_THRHD. Reset
 *     value 0.
 * - [1] TXFIFO_EMPTY_INT — TX FIFO byte count is below TXFIFO_EMPTY_THRHD. Use
 *     this to refill the FIFO. Reset value 1.
 * - [2] PARITY_ERR_INT — Parity error detected in received data. Reset value
 *     0.
 * - [3] FRM_ERR_INT — Frame format error detected by receiver. Reset value 0.
 * - [4] RXFIFO_OVF_INT — Receiver got more data than the FIFO can store. Reset
 *     value 0.
 * - [5] DSR_CHG_INT — Edge detected on the DSRn input. Reset value 0.
 * - [6] CTS_CHG_INT — Edge detected on the CTSn input. Reset value 0.
 * - [7] BRK_DET_INT — Break detected (line low for a full NULL char after stop
 *     bits). Reset value 0.
 * - [8] RXFIFO_TOUT_INT — After at least one byte arrived, the bus remained
 *     idle for RX_TOUT_THRHD bit times. Reset value 0.
 * - [9] SW_XON_INT — XON char received (SW_FLOW_CON_EN=1). Reset value 0.
 * - [10] SW_XOFF_INT — XOFF char received (SW_FLOW_CON_EN=1). Reset value 0.
 * - [11] GLITCH_DET_INT — The receiver detected a glitch in the middle of the
 *     start bit. Reset value 0.
 * - [12] TX_BRK_DONE_INT — Transmitter finished the NULL chars sent after TX
 *     data. Reset value 0.
 * - [13] TX_BRK_IDLE_DONE_INT — The required idle interval elapsed after the
 *     final data bit. Reset value 0.
 * - [14] TX_DONE_INT — All data in the TX FIFO has been sent. Reset value 0.
 * - [15] RS485_PARITY_ERR_INT — Parity error in RS-485 mode. Reset value 0.
 * - [16] RS485_FRM_ERR_INT — Frame error in RS-485 mode. Reset value 0.
 * - [17] RS485_CLASH_INT — TX/RX collision detected in RS-485 mode. Reset
 *     value 0.
 * - [18] AT_CMD_CHAR_DET_INT — The required command character sequence and
 *     timing matched. Reset value 0.
 * - [19] WAKEUP_INT — UART wake occurred. Reset value 0.
 * - [31:20] Reserved.
 */
#define UART_INT_RAW_REG 0x04

/**
 * @brief Offset 0x08. RO. Each bit 0 through 19 equals the raw event AND its
 * enable. Use the UART_INT_RAW_REG event list. Bits 31 through 20 are
 * reserved.
 */
#define UART_INT_ST_REG 0x08

/**
 * @brief Offset 0x0C. R/W. Set each bit 0 through 19 to forward its raw event
 * to masked status. Clear to mask without acknowledging it. All enables reset
 * to zero. Bits 31 through 20 are reserved.
 */
#define UART_INT_ENA_REG 0x0C

/**
 * @brief Offset 0x10. WT. Write 1 per serviced event in bits 0 through 19
 * using the UART_INT_RAW_REG positions. Zeros preserve other pending events.
 * Bits 31 through 20 are reserved.
 */
#define UART_INT_CLR_REG 0x10

/**
 * @brief Offset 0x14. R/W, SYNC. Baud rate equals UART function clock
 * frequency divided by (CLKDIV + CLKDIV_FRAG / 16). Account for any upstream
 * PCR division first.
 * - [11:0] UART_CLKDIV — Integer part of the baud divisor. Reset value 0x2b6.
 * - [19:12] Reserved.
 * - [23:20] UART_CLKDIV_FRAG — Fractional divider in sixteenths. Reset value
 *     0x0.
 * - [31:24] Reserved.
 */
#define UART_CLKDIV_SYNC_REG 0x14

/**
 * @brief Offset 0x18. R/W. Reject short RX pulses before decoding frames.
 * - [7:0] UART_GLITCH_FILT — Reject pulses shorter than this number of UART
 *     core clock cycles. Reset value 0x8.
 * - [8] UART_GLITCH_FILT_EN — Enable the RX signal filter. Reset value 0.
 * - [31:9] Reserved.
 */
#define UART_RX_FILT_REG 0x18

/**
 * @brief Offset 0x1C. RO. Snapshot of FIFO occupancy in bytes and internal
 * line levels. A zero TX count alone does not confirm that the last stop bit
 * has left the pin.
 * - [31] UART_TXD — Level of the internal TxD signal. Reset value 1.
 * - [30] UART_RTSN — Level of the internal RTS (rtsn_out) signal. Reset value
 *     1.
 * - [29] UART_DTRN — Level of the internal DTR (dtrn_out) signal. Reset value
 *     1.
 * - [28:24] Reserved.
 * - [23:16] UART_TXFIFO_CNT — Number of valid data bytes in the TX FIFO. Reset
 *     value 0.
 * - [15] UART_RXD — Level of the internal RxD signal. Reset value 1.
 * - [14] UART_CTSN — Level of the internal CTS (ctsn_in) signal. Reset value
 *     1.
 * - [13] UART_DSRN — Level of the internal DSR (dsrn_in) signal. Reset value
 *     0.
 * - [12:8] Reserved.
 * - [7:0] UART_RXFIFO_CNT — Number of valid data bytes in the RX FIFO. Reset
 *     value 0.
 */
#define UART_STATUS_REG 0x1C

/**
 * @brief Offset 0x20. R/W, SYNC. Configure framing, line inversion, loopback,
 * IrDA and FIFO resets. For 8N1 use data code 3, parity disabled and stop code
 * 1.
 * - [0] UART_PARITY — Zero selects even parity and one selects odd parity.
 *     Reset value 0.
 * - [1] UART_PARITY_EN — Enable parity generation/checking. Reset value 0.
 * - [3:2] UART_BIT_NUM — Codes 0 through 3 select 5, 6, 7 or 8 data bits
 *     respectively. Reset value 3.
 * - [5:4] UART_STOP_BIT_NUM — Codes 1, 2 and 3 select 1, 1.5 and 2 stop bits.
 *     Zero is invalid. Reset value 1.
 * - [6] UART_TXD_BRK — Send NULL chars (break) after TX data completes. Reset
 *     value 0.
 * - [7] UART_IRDA_DPLX — Enable IrDA loopback mode. Reset value 0.
 * - [8] UART_IRDA_TX_EN — Enable the IrDA transmitter. Reset value 0.
 * - [9] UART_IRDA_WCTL — One copies bit 10 into bit 11 of the IrDA
 *     transmitter. Zero forces bit 11 low. Reset value 0.
 * - [10] UART_IRDA_TX_INV — Invert the IrDA transmitter level. Reset value 0.
 * - [11] UART_IRDA_RX_INV — Invert the IrDA receiver level. Reset value 0.
 * - [12] UART_LOOPBACK — Loop TXD, RTS and DTR back to RXD, CTS and DSR
 *     respectively. Reset value 0.
 * - [13] UART_TX_FLOW_EN — Enable transmitter flow control. Reset value 0.
 * - [14] UART_IRDA_EN — Enable the IrDA protocol. Reset value 0.
 * - [15] UART_RXD_INV — Invert the RxD signal level. Reset value 0.
 * - [16] UART_TXD_INV — Invert the TxD signal level. Reset value 0.
 * - [17] UART_DIS_RX_DAT_OVF — Set to disable receive overflow detection.
 *     Clear to detect overruns. Reset value 0.
 * - [18] UART_ERR_WR_MASK — Set to discard received data with errors. Clear to
 *     store it in the RX FIFO. Reset value 0.
 * - [19] UART_AUTOBAUD_EN — Enable baud rate detection. Reset value 0.
 * - [20] UART_MEM_CLK_EN — Enable clock gating for UART memory. Reset value 1.
 * - [21] UART_SW_RTS — Software RTS state. One permits transmission. Automatic
 *     receive flow control can override this output. Reset value 0.
 * - [22] UART_RXFIFO_RST — One resets the receive FIFO. Clear for normal
 *     reception. Reset value 0.
 * - [23] UART_TXFIFO_RST — One resets the transmit FIFO. Clear for normal
 *     transmission. Reset value 0.
 * - [31:24] Reserved.
 */
#define UART_CONF0_SYNC_REG 0x20

/**
 * @brief Offset 0x24. R/W. FIFO event thresholds in bytes, modem signal
 * polarity and register clock control.
 * - [7:0] UART_RXFIFO_FULL_THRHD — RX count above this number of bytes raises
 *     RXFIFO_FULL_INT. Reset value 0x60.
 * - [15:8] UART_TXFIFO_EMPTY_THRHD — TX count below this number of bytes
 *     raises TXFIFO_EMPTY_INT. Reset value 0x60.
 * - [16] UART_CTS_INV — Invert the CTS signal level. Reset value 0.
 * - [17] UART_DSR_INV — Invert the DSR signal level. Reset value 0.
 * - [18] UART_RTS_INV — Invert the RTS signal level. Reset value 0.
 * - [19] UART_DTR_INV — Invert the DTR signal level. Reset value 0.
 * - [20] UART_SW_DTR — Software DTR state. One indicates data ready for
 *     transmission. Reset value 0.
 * - [21] UART_CLK_EN — One forces the register clock on. Zero enables it only
 *     during register writes. Reset value 0.
 * - [31:22] Reserved.
 */
#define UART_CONF1_REG 0x24

/**
 * @brief Offset 0x2C. R/W, SYNC. Automatic RTS protects receive capacity.
 * Configure CTS transmit flow control separately in CONF0.
 * - [7:0] UART_RX_FLOW_THRHD — With automatic RTS enabled, raise the RTS
 *     output when RX occupancy exceeds this byte count. Reset value 0x0.
 * - [8] UART_RX_FLOW_EN — One selects automatic receive flow control. Zero
 *     selects the software RTS value. Reset value 0.
 * - [31:9] Reserved.
 */
#define UART_HWFC_CONF_SYNC_REG 0x2C

/**
 * @brief Offset 0x30. R/W. Wake pattern bytes 1 through 4. Byte 0 is in
 * UART_SLEEP_CONF1_REG.
 * - [7:0] UART_WK_CHAR1 — Wakeup character 1. Reset value 0x0.
 * - [15:8] UART_WK_CHAR2 — Wakeup character 2. Reset value 0x0.
 * - [23:16] UART_WK_CHAR3 — Wakeup character 3. Reset value 0x0.
 * - [31:24] UART_WK_CHAR4 — Wakeup character 4. Reset value 0x0.
 */
#define UART_SLEEP_CONF0_REG 0x30

/**
 * @brief Offset 0x34. R/W. First wake pattern byte. Configure the remaining
 * bytes in UART_SLEEP_CONF0_REG.
 * - [7:0] UART_WK_CHAR0 — Wakeup character 0. Reset value 0x0.
 * - [31:8] Reserved.
 */
#define UART_SLEEP_CONF1_REG 0x34

/**
 * @brief Offset 0x38. R/W. Select how receive activity wakes light sleep. Also
 * enable the corresponding UART wake source in the power manager. In mode 3,
 * for sequence lengths 1 through 5 use masks 0x0F, 0x07, 0x03, 0x01 and 0
 * respectively. Match the last N bytes in increasing index order, ending with
 * CHAR4.
 * - [9:0] UART_ACTIVE_THRESHOLD — Mode 0 wakes on at least this many rising
 *     edges plus three. The core clocks may be off. Reset value 0xf0.
 * - [17:10] UART_RX_WAKE_UP_THRHD — Mode 1 wakes when RX FIFO occupancy
 *     exceeds this byte count. The UART core must remain clocked. Reset value
 *     1.
 * - [20:18] UART_WK_CHAR_NUM — Number of characters in the mode 3 pattern,
 *     from 1 to 5. Reset value 0x5.
 * - [25:21] UART_WK_CHAR_MASK — A set bit skips the corresponding pattern
 *     byte. A cleared bit includes it. Reset value 0x0.
 * - [27:26] UART_WK_MODE_SEL — Zero counts rising edges, 1 monitors the
 *     receive count, 2 detects a start bit and 3 matches a character sequence.
 *     Reset value 0.
 * - [31:28] Reserved.
 */
#define UART_SLEEP_CONF2_REG 0x38

/**
 * @brief Offset 0x3C. R/W, SYNC. Software flow control and explicit XON or
 * XOFF transmission.
 * - [7:0] UART_XON_CHAR — XON flow-control char. Reset value 0x11.
 * - [15:8] UART_XOFF_CHAR — XOFF flow-control char. Reset value 0x13.
 * - [16] UART_XON_XOFF_STILL_SEND — Permit sending XON or XOFF even when
 *     transmission is disabled. Reset value 0.
 * - [17] UART_SW_FLOW_CON_EN — Enable software flow control. Reset value 0.
 * - [18] UART_XONOFF_DEL — Strip flow-control chars out of received data.
 *     Reset value 0.
 * - [19] UART_FORCE_XON — Let the transmitter continue. Reset value 0.
 * - [20] UART_FORCE_XOFF — Stop the transmitter. Reset value 0.
 * - [21] UART_SEND_XON — Send XON after the current byte. Hardware clears the
 *     request. Reset value 0.
 * - [22] UART_SEND_XOFF — Send XOFF after the current byte. Hardware clears
 *     the request. Reset value 0.
 * - [31:23] Reserved.
 */
#define UART_SWFC_CONF0_SYNC_REG 0x3C

/**
 * @brief Offset 0x40. R/W. Automatic flow control thresholds in received
 * bytes. Use a lower resume threshold than the stop threshold.
 * - [7:0] UART_XON_THRESHOLD — Send XON when the receive count falls below
 *     this value. Reset value 0x0.
 * - [15:8] UART_XOFF_THRESHOLD — Send XOFF when the receive count exceeds this
 *     value. Reset value 0xe0.
 * - [31:16] Reserved.
 */
#define UART_SWFC_CONF1_REG 0x40

/**
 * @brief Offset 0x44. R/W, SYNC. Configure the break after a transmission.
 * - [7:0] UART_TX_BRK_NUM — Number of NULL chars sent after TX data when
 *     TXD_BRK=1. Reset value 0xa.
 * - [31:8] Reserved.
 */
#define UART_TXBRK_CONF_SYNC_REG 0x44

/**
 * @brief Offset 0x48. R/W, SYNC. Frame boundaries and inter-transfer idle
 * periods in bit times.
 * - [9:0] UART_RX_IDLE_THRHD — Signal frame end when reception of a byte takes
 *     longer than this interval. Reset value 0x100.
 * - [19:10] UART_TX_IDLE_NUM — Minimum idle time between transfers. Reaching
 *     it after the last data bit raises TX_BRK_IDLE_DONE_INT. Reset value
 *     0x100.
 * - [31:20] Reserved.
 */
#define UART_IDLE_CONF_SYNC_REG 0x48

/**
 * @brief Offset 0x4C. R/W, SYNC. Configure the UART side of an external RS-485
 * transceiver.
 * - [0] UART_RS485_EN — Select RS-485 mode. Reset value 0.
 * - [1] UART_DL0_EN — Add a 1-bit turnaround delay before the start bit. Reset
 *     value 0.
 * - [2] UART_DL1_EN — Add a 1-bit turnaround delay after the stop bit. Reset
 *     value 0.
 * - [3] UART_RS485TX_RX_EN — Keep the receiver active during transmission for
 *     bus monitoring. Reset value 0.
 * - [4] UART_RS485RXBY_TX_EN — One allows transmission while the receiver is
 *     busy. Zero prevents it. Reset value 0.
 * - [5] UART_RS485_RX_DLY_NUM — Internal receive data delay in bit times.
 *     Reset value 0.
 * - [9:6] UART_RS485_TX_DLY_NUM — Internal transmit data delay in bit times.
 *     Reset value 0.
 * - [31:10] Reserved.
 */
#define UART_RS485_CONF_SYNC_REG 0x4C

/**
 * @brief Offset 0x50. R/W, SYNC. Qualify the beginning of an AT command
 * sequence.
 * - [15:0] UART_PRE_IDLE_NUM — Require at least this many idle bit times
 *     before the first command byte. Reset value 0x901.
 * - [31:16] Reserved.
 */
#define UART_AT_CMD_PRECNT_SYNC_REG 0x50

/**
 * @brief Offset 0x54. R/W, SYNC. Qualify the end of an AT command sequence.
 * - [15:0] UART_POST_IDLE_NUM — Require at least this many bit times between
 *     the last command byte and subsequent non-command data. Reset value
 *     0x901.
 * - [31:16] Reserved.
 */
#define UART_AT_CMD_POSTCNT_SYNC_REG 0x54

/**
 * @brief Offset 0x58. R/W, SYNC. Limit the interval between command
 * characters.
 * - [15:0] UART_RX_GAP_TOUT — Consecutive command bytes must be separated by
 *     less than this number of bit times. Reset value 11.
 * - [31:16] Reserved.
 */
#define UART_AT_CMD_GAPTOUT_SYNC_REG 0x58

/**
 * @brief Offset 0x5C. R/W, SYNC. Configure the repeated command character. The
 * default matches three plus signs when all idle and gap timing conditions
 * hold.
 * - [7:0] UART_AT_CMD_CHAR — Command byte to match. The default is the ASCII
 *     plus sign. Reset value 0x2b.
 * - [15:8] UART_CHAR_NUM — Minimum number of consecutive matches required for
 *     AT_CMD_CHAR_DET_INT. Reset value 0x3.
 * - [31:16] Reserved.
 */
#define UART_AT_CMD_CHAR_SYNC_REG 0x5C

/**
 * @brief Offset 0x64. R/W, SYNC. Idle timeout after reception of at least one
 * byte.
 * - [0] UART_RX_TOUT_EN — Enable the receive-timeout function. Reset value 0.
 * - [1] Reserved.
 * - [11:2] UART_RX_TOUT_THRHD — Number of idle bit times that cause a receive
 *     timeout. Reset value 0xa.
 * - [31:12] Reserved.
 */
#define UART_TOUT_CONF_SYNC_REG 0x64

/**
 * @brief Offset 0x68. RO. TX FIFO storage offsets. Read UART_STATUS_REG for
 * occupancy.
 * - [7:0] UART_TX_SRAM_WADDR — Offset address to write the TX FIFO. Reset
 *     value 0x0.
 * - [8] Reserved.
 * - [16:9] UART_TX_SRAM_RADDR — Offset address to read the TX FIFO. Reset
 *     value 0x0.
 * - [31:17] Reserved.
 */
#define UART_MEM_TX_STATUS_REG 0x68

/**
 * @brief Offset 0x6C. RO. RX FIFO storage offsets. Read UART_STATUS_REG for
 * occupancy.
 * - [7:0] UART_RX_SRAM_RADDR — Offset address to read the RX FIFO. Reset value
 *     0x80.
 * - [8] Reserved.
 * - [16:9] UART_RX_SRAM_WADDR — Offset address to write the RX FIFO. Reset
 *     value 0x80.
 * - [31:17] Reserved.
 */
#define UART_MEM_RX_STATUS_REG 0x6C

/**
 * @brief Offset 0x70. RO. Internal state machine codes. No complete numerical
 * state mapping is specified. Use TX_DONE for transmit completion.
 * - [3:0] UART_ST_URX_OUT — Receive state code. Reset value 0.
 * - [7:4] UART_ST_UTX_OUT — Transmit state code. Reset value 0.
 * - [31:8] Reserved.
 */
#define UART_FSM_STATUS_REG 0x70

/**
 * @brief Offset 0x74. RO. Baud detection from rising edges. For weak falling
 * edges estimate baud as twice the input clock frequency divided by
 * (POSEDGE_MIN_CNT + 1).
 * - [11:0] UART_POSEDGE_MIN_CNT — Minimum pulse width between two rising
 *     edges. Reset value 0xfff.
 * - [31:12] Reserved.
 */
#define UART_POSPULSE_REG 0x74

/**
 * @brief Offset 0x78. RO. Baud detection from falling edges. For weak rising
 * edges estimate baud as twice the input clock frequency divided by
 * (NEGEDGE_MIN_CNT + 1).
 * - [11:0] UART_NEGEDGE_MIN_CNT — Minimum pulse width between two falling
 *     edges. Reset value 0xfff.
 * - [31:12] Reserved.
 */
#define UART_NEGPULSE_REG 0x78

/**
 * @brief Offset 0x7C. RO. Low interval for estimating baud. Enable AUTOBAUD_EN
 * and collect transitions before sampling.
 * - [11:0] UART_LOWPULSE_MIN_CNT — Minimum low interval in APB clock cycles.
 *     Reset value 0xfff.
 * - [31:12] Reserved.
 */
#define UART_LOWPULSE_REG 0x7C

/**
 * @brief Offset 0x80. RO. For one-bit pulses estimate baud as twice the
 * measurement clock frequency divided by (LOWPULSE_MIN_CNT + HIGHPULSE_MIN_CNT
 * + 2).
 * - [11:0] UART_HIGHPULSE_MIN_CNT — High pulse measurement in APB clock cycles
 *     used with LOWPULSE_MIN_CNT for baud detection. Reset value 0xfff.
 * - [31:12] Reserved.
 */
#define UART_HIGHPULSE_REG 0x80

/**
 * @brief Offset 0x84. RO. Monitor the number of transitions captured during
 * baud detection.
 * - [9:0] UART_RXD_EDGE_CNT — Count of RxD edge changes. Reset value 0x0.
 * - [31:10] Reserved.
 */
#define UART_RXD_CNT_REG 0x84

/**
 * @brief Offset 0x88. R/W. Independent transmit and receive clock gates and
 * core reset controls.
 * - [23:0] Reserved.
 * - [24] UART_TX_SCLK_EN — Enable the UART TX core clock. Reset value 1.
 * - [25] UART_RX_SCLK_EN — Enable the UART RX core clock. Reset value 1.
 * - [26] UART_TX_RST_CORE — Write 1 then 0 to reset the UART TX core. Reset
 *     value 0.
 * - [27] UART_RX_RST_CORE — Write 1 then 0 to reset the UART RX core. Reset
 *     value 0.
 * - [31:28] Reserved.
 */
#define UART_CLK_CONF_REG 0x88

/**
 * @brief Offset 0x8C. R/W. Bits 31 through 0 contain the UART revision
 * identifier. Reset value 0x2201260.
 */
#define UART_DATE_REG 0x8C

/**
 * @brief Offset 0x90. RO. Full and empty indications at the APB asynchronous
 * FIFO boundary.
 * - [0] UART_TX_AFIFO_FULL — APB TX async FIFO full. Reset value 0.
 * - [1] UART_TX_AFIFO_EMPTY — APB TX async FIFO empty. Reset value 1.
 * - [2] UART_RX_AFIFO_FULL — APB RX async FIFO full. Reset value 0.
 * - [3] UART_RX_AFIFO_EMPTY — APB RX async FIFO empty. Reset value 1.
 * - [31:4] Reserved.
 */
#define UART_AFIFO_STATUS_REG 0x90

/**
 * @brief Offset 0x98. Synchronize all staged SYNC writes with the UART core
 * clock. Wait for completion before issuing another update.
 * - [0] UART_REG_UPDATE — Write 1 to apply pending values. Hardware clears
 *     this bit when synchronization finishes. Reset value 0.
 * - [31:1] Reserved.
 */
#define UART_REG_UPDATE_REG 0x98

/**
 * @brief Offset 0x9C. R/W. Bits 31 through 0 hold a configurable UART
 * identifier. Reset value 0x500. Select the hardware instance by base address.
 */
#define UART_ID_REG 0x9C
