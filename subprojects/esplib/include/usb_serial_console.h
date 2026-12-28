/**
 * @file usb_serial_console.h
 * @brief Queued output and input API for the USB Serial/JTAG CDC-ACM port.
 *
 * Output is queued in a fixed ring buffer. If the queue fills, the oldest
 * queued bytes are discarded so newer diagnostics are retained. Printing never
 * waits for the USB host. Bytes remain queued until the host asserts DTR and
 * usb_serial_console_flush() submits them. Output then drains through a
 * lightweight USB serial-in empty interrupt: the first packet is submitted
 * directly by usb_serial_console_flush(), and the ISR submits subsequent
 * packets as the host consumes each previous packet.
 *
 * Input is read directly from the USB Serial/JTAG OUT FIFO and never waits for
 * a new USB packet.
 *
 * Queue operations mask local interrupts around shared ring state so they are
 * safe against ISR preemption. Do not call usb_serial_console_flush_blocking()
 * from interrupt context. Other console calls remain single-core operations
 * and should not be used from unrelated interrupt handlers.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Queue bytes for console output without submitting them.
 *
 * Queues bytes for a later usb_serial_console_flush() call. If the queue fills,
 * the oldest queued bytes are discarded so the newest bytes are retained. This
 * function masks local interrupts around the shared ring and never waits for
 * the USB host.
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
 * @brief Submit queued output and arm interrupt-driven draining.
 *
 * When the host asserts DTR, this attempts to submit one queued packet through
 * usb_serial_write_packet(). If bytes remain, it enables the USB serial-in
 * empty interrupt so the ISR sends the next packet as the host consumes each
 * previous packet. When the host is not connected, bytes stay in the software
 * ring and the hardware FIFO is left untouched. Call this periodically from
 * task context so output queued before the host opens the port is eventually
 * submitted.
 *
 * This function masks local interrupts around the shared queue state and
 * never waits for the host.
 */
void usb_serial_console_flush(void);

/**
 * @brief Submit queued output and wait until the console queue is empty.
 *
 * Calls usb_serial_console_flush(), then delays the calling task by 10 ms until
 * usb_serial_console_empty() becomes true. Completion means queued bytes were
 * accepted for transmission by the USB controller, not that the host
 * application received them.
 *
 * @warning Must be called from task context after the scheduler starts. Never
 *          returns if the host disconnects, keeps DTR clear, or stops
 *          consuming USB IN packets while bytes remain queued.
 */
void usb_serial_console_flush_blocking(void);

/**
 * @brief Count bytes currently queued for console output.
 *
 * Masks local interrupts while reading the shared ring.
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
 * Masks local interrupts while reading the shared ring.
 *
 * @return true when no queued bytes are waiting to be submitted.
 */
bool usb_serial_console_empty(void);

/**
 * @brief Check whether the console output queue is full.
 *
 * A full queue still accepts writes by discarding its oldest queued bytes.
 * Masks local interrupts while reading the shared ring.
 *
 * @return true when usb_serial_console_size() equals
 *         usb_serial_console_capacity().
 */
bool usb_serial_console_full(void);

/**
 * @brief Discard all queued console output in O(1) time.
 *
 * Masks local interrupts while clearing the shared ring. Does not recall
 * output already accepted for transmission.
 */
void usb_serial_console_clear(void);
