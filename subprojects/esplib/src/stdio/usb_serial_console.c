#include "usb_serial_console.h"
#include "collections.h"
#include "critical.h"
#include "interrupt.h"
#include "interrupt/interrupt_hal.h"
#include "stdio.h"
#include "task.h"
#include "usb_serial.h"
#include "usb_serial_console_int.h"
#include "usb_serial_jtag/usb_serial_jtag_hal.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define USB_CONSOLE_RING_SIZE 4096
#define USB_CONSOLE_PACKET_SIZE (USB_SERIAL_JTAG_PACKET_SIZE - 1u)

static uint8_t usb_serial_console_ring_storage[USB_CONSOLE_RING_SIZE];
static RingBuffer usb_serial_console_ring = {
    .backing = usb_serial_console_ring_storage,
    .backing_size = sizeof(usb_serial_console_ring_storage),
    .element_size = 1,
};

static void usb_serial_console_isr_set(bool enabled) {
  UsbSerialJtagIntEnaReg in = (UsbSerialJtagIntEnaReg){
      .bits.serial_in_empty = 1,
  };
  if (enabled) {
    usb_serial_jtag_interrupt_enable(in.val);
  } else {
    usb_serial_jtag_interrupt_disable(in.val);
  }
}
static void usb_serial_console_isr(void *arg);
static bool usb_serial_console_ready;

bool usb_serial_console_start(void) {
  usb_serial_jtag_init();
  bool registered = irq_register_isr(
      &(IRQConfigIsr){.isr = usb_serial_console_isr,
                      .trigger = INTERRUPT_LEVEL,
                      .source = INTERRUPT_SOURCE_USB_SERIAL_JTAG,
                      .irq_priority = 1,
                      .line = 2,
                      .arg = NULL});
  usb_serial_console_ready = true;
  usb_serial_console_flush();
  return registered;
}

static char isr_buffer[64];
static bool usb_serial_console_transfer() {
  if (!usb_serial_console_ready || !usb_serial_host_connected()) {
    return 0;
  }

  size_t bytes = ring_buffer_byte_peek(&usb_serial_console_ring, isr_buffer,
                                       USB_CONSOLE_PACKET_SIZE);

  size_t queued = usb_serial_write_packet(isr_buffer, bytes);
  ring_buffer_byte_read(&usb_serial_console_ring, NULL, queued);
  return queued;
}

static void usb_serial_console_isr(void *arg) {
  UsbSerialJtagIntReg in = (UsbSerialJtagIntReg){
      .bits.serial_in_empty = 1,
  };
  usb_serial_jtag_interrupt_clear(in.val);

  usb_serial_console_transfer();

  if (ring_buffer_empty(&usb_serial_console_ring) ||
      !usb_serial_host_connected()) {
    usb_serial_console_isr_set(false);
  }
}

void usb_serial_console_flush(void) {
  CRITICAL_SECTION_START();

  if (!usb_serial_console_ready) {
    CRITICAL_SECTION_END();
    return;
  }

  usb_serial_console_transfer();
  if (usb_serial_console_empty()) {
    usb_serial_console_isr_set(false);
  } else if (usb_serial_host_connected()) {
    usb_serial_console_isr_set(true);
  }

  CRITICAL_SECTION_END();
}

void usb_serial_console_flush_blocking(void) {
  usb_serial_console_flush();
  while (!usb_serial_console_empty()) {
    task_delay_ms(10);
  }
}

size_t usb_serial_console_write(const char *data, size_t len) {
  if (len == 0) {
    return 0;
  }

  /* Retain the newest bytes when the host is not ready. Older queued bytes are
     overwritten rather than stalling the caller. Bytes stay queued until
     usb_serial_console_flush() submits them. */
  return CRITICAL_FUNCTION(
      ring_buffer_byte_overwrite(&usb_serial_console_ring, data, len));
}

size_t usb_serial_console_read(void *data, size_t len) {
  return CRITICAL_FUNCTION(usb_serial_read(data, len));
}

size_t usb_serial_console_size(void) {
  return CRITICAL_FUNCTION(ring_buffer_size(&usb_serial_console_ring));
}

size_t usb_serial_console_capacity(void) {
  return CRITICAL_FUNCTION(ring_buffer_capacity(&usb_serial_console_ring));
}

bool usb_serial_console_empty(void) {
  return CRITICAL_FUNCTION(ring_buffer_empty(&usb_serial_console_ring));
}

bool usb_serial_console_full(void) {
  return CRITICAL_FUNCTION(ring_buffer_full(&usb_serial_console_ring));
}

void usb_serial_console_clear(void) {
  CRITICAL_SECTION_RUN(ring_buffer_clear(&usb_serial_console_ring));
}
