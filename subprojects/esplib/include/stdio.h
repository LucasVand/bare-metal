/**
 * @file stdio.h
 * @brief Formatted output and the USB Serial/JTAG console API.
 *
 * Output is queued for the USB Serial/JTAG console. Printing never waits for
 * the USB host; if the host is disconnected or not reading, queued output can
 * eventually be overwritten by newer output. Output submission is disabled
 * until the host completes a newline handshake. The simulator treats the host
 * as always ready.
 *
 * printf() formats one complete message, queues it, and attempts one output
 * submission. printfs() formats through a caller-supplied callback instead.
 * The supported format directives are %c, %s, %d, %i, %u, %x, %X, %p and %%.
 * The '-', '0', '+', ' ' and '#' flags are accepted; only '-' and '0' affect
 * output. Field width, precision, and h, hh, l, ll and z length modifiers are
 * accepted. Unsupported conversion characters produce no output.
 *
 * The console functions are not thread-safe or interrupt-safe; serialize
 * access across execution contexts.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Format text to the USB Serial/JTAG console.
 *
 * Formats the complete message, queues it, and attempts one nonblocking
 * submission. The call does not wait for the USB host. Queued output may be
 * retained, overwritten by newer output, or not yet received by the host when
 * this returns. See usb_serial_console_flush() for submission behavior.
 *
 * @param fmt Format string interpreted as described in the file comment.
 * @return Total number of formatted characters, or 0 if fmt is null. This is
 *         not a count of characters received by the USB host.
 */
int printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/**
 * @brief Format text through a caller-supplied write callback.
 *
 * The callback may be called multiple times per invocation; each call
 * receives a contiguous portion of the formatted output. The callback's return
 * value is ignored. A null write_fn or fmt returns 0 without calling write_fn.
 *
 * @param write_fn Non-null callback that receives formatted bytes.
 * @param fmt Format string interpreted as described in the file comment.
 * @return Total number of formatted characters, or 0 if write_fn or fmt is
 *         null.
 */
size_t printfs(size_t (*write_fn)(const char *data, size_t len),
               const char *fmt, ...) __attribute__((format(printf, 2, 3)));

/**
 * @brief Queue bytes for console output without submitting them.
 *
 * Queues bytes for a later usb_serial_console_flush() call. If the queue fills,
 * the oldest queued bytes are discarded so the newest bytes are retained. This
 * function never waits for the USB host.
 *
 * @param data Source bytes. May be null only when len is zero.
 * @param len Number of bytes to append.
 * @return len for valid arguments, or 0 when len is zero or data is null with
 *         len nonzero.
 */
size_t usb_serial_console_write(const char *data, size_t len);

/**
 * @brief Read currently available console input.
 *
 * Copies bytes already received from the USB host, up to len bytes. It never
 * waits for new input. When no host is connected, or the host has not asserted
 * its connection state, the call returns 0 without reading.
 *
 * @param data Destination buffer. May be null only when len is zero.
 * @param len Maximum number of bytes to copy.
 * @return Number of bytes copied, from zero through len. A value smaller than
 *         len means no more bytes were currently available.
 */
size_t usb_serial_console_read(void *data, size_t len);

/**
 * @brief Check whether the host handshake is complete.
 *
 * @return true when console output submission is enabled, either because the
 *         host handshake completed or because the simulator treats the host as
 *         ready.
 */
bool usb_serial_console_host_ready(void);

/**
 * @brief Wait for the host newline handshake.
 *
 * Blocks until a newline is received from the host, then enables console
 * output submission. Input bytes received before the newline are consumed.
 * Returns immediately on the simulator. This function does not submit queued
 * output itself. It blocks forever if no host sends the handshake newline.
 */
void usb_serial_console_wait_host(void);

/**
 * @brief Attempt the host handshake and submit queued console output.
 *
 * Before the handshake completes, this polls available console input for a
 * newline. If the newline is not available, it returns immediately without
 * submitting output and leaves queued bytes unchanged. Once the handshake is
 * complete, it submits as much queued output as the host connection accepts
 * without waiting, leaving any unsent bytes queued for a later call.
 *
 * This function never blocks. Call it again after the host sends the
 * handshake, becomes ready to receive data, or consumes previously submitted
 * output.
 */
void usb_serial_console_flush(void);

/**
 * @brief Wait for the handshake, then block until queued output is submitted.
 *
 * First waits for the host newline handshake. Then repeatedly calls
 * usb_serial_console_flush() until no queued bytes remain. Completion means
 * the queued bytes were accepted for transmission, not that the host
 * application has received them. It busy-waits and does not yield or sleep.
 *
 * @warning Never returns if no host sends the handshake newline, if the host
 *          disconnects, or if the host stops receiving output while bytes
 *          remain queued.
 */
void usb_serial_console_flush_blocking(void);

/**
 * @brief Count bytes currently queued for console output.
 *
 * @return Number of queued bytes, from zero through
 *         usb_serial_console_capacity().
 */
size_t usb_serial_console_size(void);

/**
 * @brief Get the maximum number of queued console output bytes.
 *
 * @return Queue capacity in bytes.
 */
size_t usb_serial_console_capacity(void);

/**
 * @brief Check whether no console output bytes are queued.
 *
 * @return true when no queued bytes are waiting to be submitted.
 */
bool usb_serial_console_empty(void);

/**
 * @brief Check whether the console output queue is full.
 *
 * A full queue still accepts writes by discarding its oldest queued bytes.
 *
 * @return true when usb_serial_console_size() equals
 *         usb_serial_console_capacity().
 */
bool usb_serial_console_full(void);

/**
 * @brief Discard all queued console output in O(1) time.
 *
 * Does not recall output already accepted for transmission. Serialize access
 * with other console callers.
 */
void usb_serial_console_clear(void);

/**
 * @brief Format text to the USB Serial/JTAG console followed by CRLF.
 *
 * Equivalent to calling printf() with fmt followed by "\r\n". The behavior
 * and return value of printf() apply.
 *
 * @param fmt Format string interpreted as described in the file comment.
 * @return Total number of formatted characters, or 0 if fmt is null.
 */
#define PRINTLN(fmt, ...) printf(fmt "\r\n" __VA_OPT__(, ) __VA_ARGS__)
