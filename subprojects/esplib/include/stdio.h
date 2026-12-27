/**
 * @file stdio.h
 * @brief Formatted output and the USB Serial/JTAG console API.
 *
 * printf() formats into the USB Serial/JTAG console transmit ring and submits
 * queued bytes once after formatting. Console writes never wait for the USB
 * host: unsent bytes remain in a fixed 4 KiB ring, and new bytes overwrite the
 * oldest queued bytes when the ring is full. Bytes move to the USB controller
 * only while the host asserts CDC-ACM DTR and the IN FIFO can accept a packet,
 * so a host that is disconnected or not consuming packets can cause output to
 * be overwritten before it is sent.
 *
 * printfs() formats into a caller-supplied callback instead. It formats
 * without dynamic allocation and may invoke the callback several times for
 * one call, with chunks of up to 32 bytes. The callback's return value is
 * ignored.
 *
 * Supported format directives are %c, %s, %d, %i, %u, %x, %X, %p and %%.
 * The '-', '0', '+', ' ' and '#' flags are parsed; only '-' and '0' change
 * the output. Field width, precision, and h, hh, l, ll and z length modifiers
 * are accepted. Unsupported conversion characters produce no output. The
 * console functions are not thread-safe or interrupt-safe; serialize access
 * across execution contexts.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Format text to the USB Serial/JTAG console and flush it once.
 *
 * Formats using the supported printf directives, queues the output with
 * usb_serial_console_write(), then calls usb_serial_console_flush() once.
 * Queueing uses the shared 4 KiB console ring and follows its overwrite and
 * DTR-gating rules. This function never waits for the USB host and does not
 * retry queued bytes beyond the single trailing flush.
 *
 * @param fmt Non-null format string interpreted as described in the file
 *            comment.
 * @return Total number of formatted characters, or 0 if fmt is null. This is
 *         not a count of bytes accepted by the USB host; some or all queued
 *         bytes may remain unsent.
 */
int printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/**
 * @brief Format text through a caller-supplied write callback.
 *
 * Formats without dynamic allocation and invokes write_fn once for each
 * formatted chunk, with up to 32 bytes per call. The callback's return value
 * is ignored. A null write_fn or fmt returns 0 without calling write_fn.
 *
 * @param write_fn Non-null callback that receives formatted bytes. It must
 *                 accept any byte count from 1 through 32.
 * @param fmt Format string interpreted as described in the file comment.
 * @return Total number of formatted characters, or 0 if write_fn or fmt is
 *         null.
 */
size_t printfs(size_t (*write_fn)(const char *data, size_t len),
               const char *fmt, ...) __attribute__((format(printf, 2, 3)));

/**
 * @brief Append bytes to the console transmit ring without submitting them.
 *
 * Stores bytes in the fixed 4 KiB console ring. If appending len bytes would
 * exceed capacity, the oldest queued bytes are discarded so the newest bytes
 * are retained. This function never touches the USB FIFO and never waits for
 * the USB host; call usb_serial_console_flush() to submit queued bytes. Access
 * must be serialized with other console callers.
 *
 * @param data Source bytes. May be null only when len is zero.
 * @param len Number of bytes to append.
 * @return len for valid arguments, or 0 when len is zero or data is null with
 *         len nonzero.
 */
size_t usb_serial_console_write(const char *data, size_t len);

/**
 * @brief Read available bytes from the USB Serial/JTAG console input FIFO.
 *
 * Copies bytes that are already available from the USB OUT FIFO, up to len
 * bytes. It never waits for a new USB packet. Reads are gated on host DTR:
 * when DTR is clear, or when data is null with len nonzero, the call does not
 * access the FIFO and returns 0.
 *
 * @param data Destination buffer. May be null only when len is zero.
 * @param len Maximum number of bytes to copy.
 * @return Number of bytes copied, from zero through len. A value smaller than
 *         len means no more bytes were currently available.
 */
size_t usb_serial_console_read(void *data, size_t len);

/**
 * @brief Submit queued console bytes without waiting for the USB host.
 *
 * Repeatedly peeks up to 63 bytes from the console ring and passes them to
 * usb_serial_write(), discarding only the bytes accepted by the USB
 * controller. Each packet is kept below the 64-byte endpoint maximum so it is
 * submitted as a short packet that ends the USB transfer immediately; a full
 * 64-byte packet would leave the host waiting for another packet or a
 * zero-length packet. Stops when the ring is empty, the host DTR line is
 * clear, or the IN FIFO cannot accept more data. Unsent bytes remain queued
 * for a later call. This function never blocks; call it again after the host
 * consumes a pending packet or asserts DTR. Access must be serialized with
 * other console callers.
 */
void usb_serial_console_flush(void);

/**
 * @brief Block until the console transmit ring is empty.
 *
 * Repeatedly calls usb_serial_console_flush() while
 * usb_serial_console_empty() is false. This waits until every queued byte has
 * been accepted by the USB controller, not necessarily received by the USB
 * host: the final submitted packet may still be pending in the controller's
 * IN FIFO. It busy-waits and never yields or sleeps.
 *
 * @warning If host DTR is clear, the host stops consuming packets, or no USB
 *          host is attached while queued bytes remain, this function never
 *          returns. Access must be serialized with other console callers.
 */
void usb_serial_console_flush_blocking(void);

/**
 * @brief Count bytes currently queued in the console transmit ring.
 *
 * @return Number of queued bytes, from zero through
 *         usb_serial_console_capacity().
 */
size_t usb_serial_console_size(void);

/**
 * @brief Get the console transmit ring capacity in bytes.
 *
 * @return Fixed ring capacity, currently 4096 bytes.
 */
size_t usb_serial_console_capacity(void);

/**
 * @brief Check whether the console transmit ring holds no bytes.
 *
 * @return true when no queued bytes are waiting to be submitted.
 */
bool usb_serial_console_empty(void);

/**
 * @brief Check whether the console transmit ring is full.
 *
 * A full ring still accepts writes by discarding its oldest queued bytes.
 *
 * @return true when usb_serial_console_size() equals
 *         usb_serial_console_capacity().
 */
bool usb_serial_console_full(void);

/**
 * @brief Discard all queued console transmit bytes in O(1) time.
 *
 * Does not touch the USB controller or an already submitted packet. Access
 * must be serialized with other console callers.
 */
void usb_serial_console_clear(void);

/**
 * @brief Format text to the USB Serial/JTAG console followed by CRLF.
 *
 * Equivalent to calling printf() with fmt followed by "\r\n". The value and
 * restrictions of printf() apply, including one trailing console flush.
 *
 * @param fmt Non-null format string interpreted as described in the file
 *            comment.
 * @return Total number of formatted characters, or 0 if fmt is null.
 */
#define PRINTLN(fmt, ...) printf(fmt "\r\n" __VA_OPT__(, ) __VA_ARGS__)
