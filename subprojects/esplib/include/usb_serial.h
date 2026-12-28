/**
 * @file usb_serial.h
 * @brief CDC-ACM serial transfers through the USB Serial/JTAG controller.
 *
 * These functions use the ESP32-C6 USB Serial/JTAG controller's CDC-ACM byte
 * FIFOs. The controller must be clocked, out of reset, and connected to an
 * enumerated USB host. One caller at a time must own each direction's FIFO.
 *
 * Transfers are packetized into units of at most 64 bytes. A full 64-byte IN
 * FIFO write flushes automatically; a shorter packet is submitted by writing
 * WR_DONE. The IN FIFO remains busy until the host consumes the submitted
 * packet. Writes therefore return a short count instead of waiting when the
 * FIFO is busy, including when the host disconnects or stops reading. Reads
 * consume only bytes already in the OUT FIFO and never wait for a new packet.
 *
 * Transfers are gated on the host CDC-ACM DTR line (`chip_rst.bits.dtr`).
 * While DTR is clear, indicating no open host port, writes and reads return
 * zero without touching either FIFO so queued console bytes stay available.
 *
 * CDC line coding is control-line metadata and does not set a UART baud rate.
 * Host RTS/DTR sequences may reset the chip or select download-mode boot.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Check whether a USB host has opened the CDC-ACM port.
 *
 * Reports the host CDC-ACM DTR line state from `chip_rst.bits.dtr`. Reads
 * and writes return zero without touching their FIFOs while this returns
 * false.
 *
 * @return true when the host has asserted DTR, otherwise false.
 */
bool usb_serial_host_connected(void);

/**
 * @brief Write arbitrary-sized data to the CDC-ACM serial port.
 *
 * Splits data into packets of at most 64 bytes and submits packets while the IN
 * FIFO can accept them. Full 64-byte packets flush when their last byte is
 * written; a partial packet is submitted with the WR_DONE strobe. The function
 * stops before a packet that cannot be accepted and returns the number of bytes
 * already queued. It does not wait for the host to consume a pending packet, so
 * a disconnected or stalled host cannot block the call. If the host DTR line is
 * clear, the call returns zero without writing to the FIFO.
 *
 * @param data Source bytes. May be null only when size is zero.
 * @param size Number of bytes to write.
 * @return Number of bytes queued, from zero through size. A value smaller than
 *         size, including zero, leaves the remaining suffix unwritten; the
 *         caller may retry it after the host consumes queued data. This reports
 *         acceptance by the controller, not receipt by the USB host.
 */
size_t usb_serial_write(const void *data, size_t size);

/**
 * @brief Write at most one CDC-ACM packet to the serial port.
 *
 * Writes up to 64 bytes, or fewer if the requested size is smaller. The call
 * stops after that one packet and does not attempt to submit additional
 * packets. It does not wait for the IN FIFO to become available.
 *
 * The packet submission rules match usb_serial_write(): a short packet is
 * submitted with WR_DONE, while a full 64-byte packet relies on hardware
 * automatic flushing and may require another packet or a zero-length packet
 * to complete the host transfer. The call returns zero when DTR is clear, the
 * arguments are invalid, or the IN FIFO is busy.
 *
 * @param data Source bytes. May be null only when size is zero.
 * @param size Number of bytes offered, from 1 through any size; at most 64
 *     bytes are consumed.
 * @return Number of bytes accepted by the IN FIFO, from zero through the
 *     smaller of size and 64. Zero means no bytes were queued.
 */
size_t usb_serial_write_packet(const void *data, size_t size);

/**
 * @brief Write a NUL-terminated string to the CDC-ACM serial port.
 *
 * The terminating NUL byte is not transmitted. Packetization, FIFO handling,
 * and short-write behavior match usb_serial_write(). On a short return, retry
 * from the returned byte offset into the string.
 *
 * @param str NUL-terminated source string. Must not be null.
 * @return Number of bytes queued before the terminating NUL, from zero through
 *         strlen(str). A value smaller than strlen(str) leaves the remaining
 *         suffix unqueued.
 */
size_t usb_serial_write_cstr(const char *str);

/**
 * @brief Read currently available CDC-ACM bytes up to a size limit.
 *
 * Copies bytes from the OUT FIFO until size bytes have been copied or no more
 * bytes are currently available. It does not wait for another USB packet. If
 * the host DTR line is clear, the call returns zero without reading the FIFO.
 *
 * @param data Destination buffer. May be null only when size is zero.
 * @param size Maximum number of bytes to copy.
 * @return Number of bytes copied, from zero through size. A value smaller than
 *         size means no more bytes were currently available.
 */
size_t usb_serial_read(void *data, size_t size);

/**
 * @brief Read available CDC-ACM bytes up to a separator byte or size limit.
 *
 * Copies bytes from the OUT FIFO until the separator byte is copied, size bytes
 * have been copied, or no more bytes are currently available. When encountered,
 * the separator is stored in data and included in the returned count. It does
 * not wait for another USB packet. If the host DTR line is clear, the call
 * returns zero without reading the FIFO.
 *
 * Pass '\0' as separator to receive a NUL-terminated C string. The copied NUL
 * terminator is part of the destination buffer and counts toward the returned
 * length, so size must include room for it. If the separator was not copied,
 * a return smaller than size means no more bytes were currently available,
 * while a return equal to size means the destination buffer filled first.
 *
 * @param data Destination buffer. May be null only when size is zero.
 * @param size Maximum number of bytes to copy, including a copied separator.
 * @param separator Byte that ends the transfer, or '\0' for a C string.
 * @return Number of bytes copied, from zero through size, including the
 *         separator when one was copied.
 */
size_t usb_serial_read_until(void *data, size_t size, uint8_t separator);

/**
 * @brief Read a NUL-terminated C string from available CDC-ACM bytes.
 *
 * Convenience wrapper equivalent to calling
 * `usb_serial_read_until(str, size, '\0')`. The NUL terminator is stored in
 * the destination and included in the returned count when encountered. If the
 * NUL is not reached before the buffer fills or available data ends, the
 * destination is not guaranteed to be NUL-terminated.
 *
 * @param str Destination buffer. May be null only when size is zero.
 * @param size Maximum number of bytes to copy, including the NUL terminator.
 * @return Number of bytes copied, from zero through size, including the NUL
 *         terminator when it was copied.
 */
size_t usb_serial_read_cstr(char *str, size_t size);
