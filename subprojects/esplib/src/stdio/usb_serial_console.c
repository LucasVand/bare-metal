#include "collections.h"
#include "stdio.h"
#include "usb_serial.h"
#include "usb_serial_jtag/usb_serial_jtag_hal.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define USB_CONSOLE_RING_SIZE 4096

static uint8_t usb_serial_console_ring_storage[USB_CONSOLE_RING_SIZE];
static RingBuffer usb_serial_console_ring = {
    .backing = usb_serial_console_ring_storage,
    .backing_size = sizeof(usb_serial_console_ring_storage),
    .element_size = 1,
};

// Keep every CDC-ACM packet below the 64-byte endpoint maximum. A full
// 64-byte packet leaves the USB transfer open until another packet or a
// zero-length packet arrives, so the host can withhold already-sent data.
#define USB_CONSOLE_PACKET_SIZE (USB_SERIAL_JTAG_PACKET_SIZE - 1u)

void usb_serial_console_flush(void) {
  uint8_t buffer[USB_CONSOLE_PACKET_SIZE];

  for (;;) {
    size_t count =
        ring_buffer_byte_peek(&usb_serial_console_ring, buffer, sizeof(buffer));
    if (count == 0) {
      break;
    }

    size_t sent = usb_serial_write(buffer, count);
    if (sent == 0) {
      break;
    }

    /* Discard only the bytes that USB accepted. */
    ring_buffer_byte_read(&usb_serial_console_ring, buffer, sent);
  }
}

void usb_serial_console_flush_blocking(void) {
  while (!usb_serial_console_empty()) {
    usb_serial_console_flush();
  }
}

size_t usb_serial_console_write(const char *data, size_t len) {
  if (len == 0) {
    return 0;
  }

  /* Retain the newest bytes when the host is not ready. Older queued bytes are
     overwritten rather than stalling the caller. Bytes stay queued until
     usb_serial_console_flush() submits them. */
  return ring_buffer_byte_overwrite(&usb_serial_console_ring, data, len);
}

size_t usb_serial_console_read(void *data, size_t len) {
  return usb_serial_read(data, len);
}

size_t usb_serial_console_size(void) {
  return ring_buffer_size(&usb_serial_console_ring);
}

size_t usb_serial_console_capacity(void) {
  return ring_buffer_capacity(&usb_serial_console_ring);
}

bool usb_serial_console_empty(void) {
  return ring_buffer_empty(&usb_serial_console_ring);
}

bool usb_serial_console_full(void) {
  return ring_buffer_full(&usb_serial_console_ring);
}

void usb_serial_console_clear(void) {
  ring_buffer_clear(&usb_serial_console_ring);
}
