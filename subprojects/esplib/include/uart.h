
#pragma once

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Initialize UART0 for 115200 8N1 output on its default pads.
 *
 * Enables the UART0 bus and function clocks, selects the 40 MHz crystal as
 * the UART0 clock source, programs the baud divider for 115200 baud, resets
 * both FIFOs and routes U0TXD and U0RXD to GPIO16 and GPIO17 through IO MUX
 * function 0. Call before using UART0 directly.
 */
void uart0_init(void);

size_t uart_tx(const void *data, size_t size, uint32_t uart);
void uart_tx_byte(uint8_t byte, uint32_t uart);

size_t uart_tx_cstr(const char *str, uint32_t uart);

uint8_t uart_tx_fifo_count(uint32_t uart);

uint8_t uart_rx_fifo_count(uint32_t uart);
uint8_t uart_rx_byte(uint32_t uart);
size_t uart_rx(void *data, size_t size, uint32_t uart);
size_t uart_rx_cstr(char *str, size_t size, uint32_t uart);
