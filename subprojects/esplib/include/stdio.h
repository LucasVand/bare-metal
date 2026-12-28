/**
 * @file stdio.h
 * @brief Formatted output to the USB Serial/JTAG console.
 *
 * printf() and PRINTLN() write formatted bytes to the queued USB Serial/JTAG
 * console. Printing never waits for the USB host. If the host is disconnected
 * or not reading, queued output can eventually be overwritten by newer output.
 * The supporting console API is declared in usb_serial_console.h.
 *
 * printf() formats one complete message, queues it, and attempts one
 * nonblocking output submission. sprintf() writes a complete message into a
 * caller-supplied buffer instead. printfs() formats through a caller-supplied
 * callback. The supported format directives are %c, %s, %d, %i, %u, %x, %X,
 * %p and %%. The '-', '0', '+', ' ' and '#' flags are accepted; only '-' and
 * '0' affect output. Field width, precision, and h, hh, l, ll and z length
 * modifiers are accepted. Unsupported conversion characters produce no
 * output.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Format text to the USB Serial/JTAG console.
 *
 * Formats the complete message, queues it, and attempts one nonblocking
 * submission through usb_serial_console_flush(). The call does not wait for
 * the USB host. Queued output may be retained, overwritten by newer output, or
 * not yet received by the host when this returns.
 *
 * @param fmt Format string interpreted as described in the file comment.
 * @return Total number of formatted characters, or 0 if fmt is null. This is
 *         not a count of characters received by the USB host.
 */
int printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/**
 * @brief Format text into a caller-supplied buffer.
 *
 * Writes the formatted bytes followed by a terminating null byte to str. No
 * bounds checking is performed, so the caller must provide enough space for
 * the complete formatted output and the terminator.
 *
 * @param str Destination buffer. If null, returns 0 without formatting or
 *     writing anything.
 * @param fmt Format string interpreted as described in the file comment. If
 *     null, returns 0 without writing to str.
 * @return Number of characters written, excluding the terminating null byte,
 *         or 0 when str or fmt is null.
 */
int sprintf(char *str, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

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
 * @brief Format text to the USB Serial/JTAG console followed by CRLF.
 *
 * Equivalent to calling printf() with fmt followed by "\r\n". The behavior
 * and return value of printf() apply.
 *
 * @param fmt Format string interpreted as described in the file comment.
 * @return Total number of formatted characters, or 0 if fmt is null.
 */
#define PRINTLN(fmt, ...) printf(fmt "\r\n" __VA_OPT__(, ) __VA_ARGS__)

/**
 * @brief Format text to the USB Serial/JTAG console.
 *
 * Equivalent to calling printf() with fmt. The behavior
 * and return value of printf() apply.
 *
 * @param fmt Format string interpreted as described in the file comment.
 * @return Total number of formatted characters, or 0 if fmt is null.
 */
#define PRINT(fmt, ...) printf(fmt __VA_OPT__(, ) __VA_ARGS__)
