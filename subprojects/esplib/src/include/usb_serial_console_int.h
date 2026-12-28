/**
 * @file usb_serial_console_int.h
 * @brief Internal startup hook for the USB Serial/JTAG console.
 *
 * This header is private to the library. Application code uses the public
 * console API in usb_serial_console.h and does not call these functions.
 */
#pragma once

#include <stdbool.h>

/**
 * @brief Register the USB Serial/JTAG console serial-in-empty ISR.
 *
 * Installs the lightweight console ISR directly in interrupt context on CPU
 * line 2 with interrupt priority 1 for INTERRUPT_SOURCE_USB_SERIAL_JTAG. The
 * HP startup path calls this once after the interrupt vector table is ready.
 * The peripheral interrupt itself remains masked until
 * usb_serial_console_flush() arms it.
 *
 * @return true when the ISR was registered. Returns false if the source or
 *         line is already occupied or registration fails.
 */
bool usb_serial_console_start(void);
