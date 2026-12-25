#include "uart.h"
#include "uart/uart_hal.h"

#include <stddef.h>
#include <stdint.h>

uint8_t uart_rx_fifo_count(uint32_t uart) {
  return (uint8_t)uart_controller(uart)->status.bits.rxfifo_cnt;
}

uint8_t uart_rx_byte(uint32_t uart) {
  while (uart_rx_fifo_count(uart) == 0) {
  }

  return (uint8_t)uart_controller(uart)->fifo.val;
}

size_t uart_rx(void *data, size_t size, uint32_t uart) {
  uint8_t *data_b = data;
  for (int i = 0; i < size; i++) {
    data_b[i] = uart_rx_byte(uart);
  }

  return size;
}

size_t uart_rx_cstr(char *str, size_t size, uint32_t uart) {
  size_t count = 0;
  char c;
  while (count + 1 < size) {
    c = uart_rx_byte(uart);
    if (c == '\n') {
      break;
    }

    str[count] = c;
    count++;
  }
  str[count] = '\0';
  return count;
}
