#include "usb_serial_console.h"
#include "collections.h"
#include "critical.h"
#include "interrupt.h"
#include "interrupt/interrupt_hal.h"
#include "stdio.h"
#include "systimer.h"
#include "task.h"
#include "usb_serial.h"
#include "usb_serial_console_int.h"
#include "usb_serial_jtag/usb_serial_jtag_hal.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define USB_CONSOLE_TX_RING_SIZE 4096
#define USB_CONSOLE_RX_RING_SIZE 4096
#define USB_CONSOLE_TX_PACKET_SIZE (USB_SERIAL_JTAG_PACKET_SIZE - 1u)

static uint8_t usb_serial_console_tx_ring_storage[USB_CONSOLE_TX_RING_SIZE];
static RingBuffer usb_serial_console_tx_ring = {
    .backing = usb_serial_console_tx_ring_storage,
    .backing_size = sizeof(usb_serial_console_tx_ring_storage),
    .element_size = 1,
};

static uint8_t usb_serial_console_rx_ring_storage[USB_CONSOLE_RX_RING_SIZE];
static RingBuffer usb_serial_console_rx_ring = {
    .backing = usb_serial_console_rx_ring_storage,
    .backing_size = sizeof(usb_serial_console_rx_ring_storage),
    .element_size = 1,
};

static void usb_serial_console_tx_irq_set(bool enabled) {
  UsbSerialJtagIntEnaReg in = (UsbSerialJtagIntEnaReg){
      .bits.serial_in_empty = 1,
  };
  if (enabled) {
    usb_serial_jtag_interrupt_enable(in.val);
  } else {
    usb_serial_jtag_interrupt_disable(in.val);
  }
}

static void usb_serial_console_rx_irq_set(bool enabled) {
  UsbSerialJtagIntEnaReg in = (UsbSerialJtagIntEnaReg){
      .bits.serial_out_recv_pkt = 1,
  };
  if (enabled) {
    usb_serial_jtag_interrupt_enable(in.val);
  } else {
    usb_serial_jtag_interrupt_disable(in.val);
  }
}

static void usb_serial_console_host_irq_set(bool enabled) {
  UsbSerialJtagIntEnaReg in = {
      .bits.rts_chg = 1,
      .bits.dtr_chg = 1,
      .bits.usb_bus_reset = 1,
  };
  if (enabled) {
    usb_serial_jtag_interrupt_enable(in.val);
  } else {
    usb_serial_jtag_interrupt_disable(in.val);
  }
}

static void usb_serial_console_sof_irq_set(bool enabled) {
  UsbSerialJtagIntEnaReg in = {
      .bits.sof = 1,
  };
  if (enabled) {
    usb_serial_jtag_interrupt_enable(in.val);
  } else {
    usb_serial_jtag_interrupt_disable(in.val);
  }
}

static void usb_serial_console_isr(void *arg);
static bool usb_serial_console_ready;
static bool usb_serial_console_host_delay;
static uint64_t usb_serial_console_host_ready_at;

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
  usb_serial_console_rx_irq_set(true);
  usb_serial_console_host_irq_set(true);
  usb_serial_console_flush();
  return registered;
}

static char tx_isr_buffer[64];
static bool usb_serial_console_tx_transfer(void) {
  if (!usb_serial_console_ready || !usb_serial_host_connected()) {
    return 0;
  }

  size_t bytes = ring_buffer_byte_peek(&usb_serial_console_tx_ring,
                                       tx_isr_buffer,
                                       USB_CONSOLE_TX_PACKET_SIZE);

  size_t queued = usb_serial_write_packet(tx_isr_buffer, bytes);
  ring_buffer_byte_read(&usb_serial_console_tx_ring, NULL, queued);
  return queued;
}

static void usb_serial_console_rx_drain(void) {
  uint8_t rx_buffer[USB_SERIAL_JTAG_PACKET_SIZE];
  for (;;) {
    size_t bytes = usb_serial_read(rx_buffer, sizeof(rx_buffer));
    if (bytes == 0) {
      return;
    }
    ring_buffer_byte_write(&usb_serial_console_rx_ring, rx_buffer, bytes);
  }
}

static void usb_serial_console_isr(void *arg) {
  UsbSerialJtagIntReg pending = {
      .val = usb_serial_jtag_interrupt_status(),
  };

  if (pending.bits.serial_out_recv_pkt) {
    UsbSerialJtagIntReg clear = {
        .bits.serial_out_recv_pkt = 1,
    };
    usb_serial_jtag_interrupt_clear(clear.val);
    usb_serial_console_rx_drain();
  }

  UsbSerialJtagIntReg host_mask = {
      .bits.rts_chg = 1,
      .bits.dtr_chg = 1,
      .bits.usb_bus_reset = 1,
  };
  UsbSerialJtagIntReg host_events = {
      .val = pending.val & host_mask.val,
  };
  if (host_events.val) {
    usb_serial_jtag_interrupt_clear(host_events.val);
    if (usb_serial_host_connected()) {
      // Wait briefly after the host changes lines before submitting output.
      // Terminals commonly configure and flush the port just after opening,
      // which would discard packets submitted during that setup window.
      usb_serial_console_host_ready_at =
          systimer_now() + systimer_ms_to_ticks(50);
      usb_serial_console_host_delay = true;
      usb_serial_console_sof_irq_set(true);
    } else {
      usb_serial_console_host_delay = false;
      usb_serial_console_sof_irq_set(false);
      usb_serial_console_tx_irq_set(false);
    }
  }

  if (pending.bits.sof) {
    UsbSerialJtagIntReg clear = {
        .bits.sof = 1,
    };
    usb_serial_jtag_interrupt_clear(clear.val);
    if (usb_serial_console_host_delay &&
        systimer_now() >= usb_serial_console_host_ready_at) {
      usb_serial_console_host_delay = false;
      usb_serial_console_sof_irq_set(false);
      if (usb_serial_host_connected()) {
        usb_serial_console_tx_transfer();
        usb_serial_console_tx_irq_set(
            !ring_buffer_empty(&usb_serial_console_tx_ring));
      }
    }
  }

  if (pending.bits.serial_in_empty) {
    UsbSerialJtagIntReg clear = {
        .bits.serial_in_empty = 1,
    };
    usb_serial_jtag_interrupt_clear(clear.val);

    usb_serial_console_tx_transfer();

    if (ring_buffer_empty(&usb_serial_console_tx_ring) ||
        !usb_serial_host_connected()) {
      usb_serial_console_tx_irq_set(false);
    }
  }
}

void usb_serial_console_flush(void) {
  CRITICAL_SECTION_START();

  if (!usb_serial_console_ready) {
    CRITICAL_SECTION_END();
    return;
  }

  usb_serial_console_tx_transfer();
  if (usb_serial_console_tx_empty()) {
    usb_serial_console_tx_irq_set(false);
  } else if (usb_serial_host_connected()) {
    usb_serial_console_tx_irq_set(true);
  }

  CRITICAL_SECTION_END();
}

void usb_serial_console_flush_blocking(void) {
  usb_serial_console_flush();
  while (!usb_serial_console_tx_empty()) {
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
      ring_buffer_byte_overwrite(&usb_serial_console_tx_ring, data, len));
}

size_t usb_serial_console_read(void *data, size_t len) {
  if (!data || len == 0) {
    return 0;
  }
  return CRITICAL_FUNCTION(
      ring_buffer_byte_read(&usb_serial_console_rx_ring, data, len));
}

size_t usb_serial_console_tx_size(void) {
  return CRITICAL_FUNCTION(ring_buffer_size(&usb_serial_console_tx_ring));
}

size_t usb_serial_console_tx_capacity(void) {
  return CRITICAL_FUNCTION(ring_buffer_capacity(&usb_serial_console_tx_ring));
}

bool usb_serial_console_tx_empty(void) {
  return CRITICAL_FUNCTION(ring_buffer_empty(&usb_serial_console_tx_ring));
}

bool usb_serial_console_tx_full(void) {
  return CRITICAL_FUNCTION(ring_buffer_full(&usb_serial_console_tx_ring));
}

void usb_serial_console_tx_clear(void) {
  CRITICAL_SECTION_RUN(ring_buffer_clear(&usb_serial_console_tx_ring));
}

size_t usb_serial_console_rx_size(void) {
  return CRITICAL_FUNCTION(ring_buffer_size(&usb_serial_console_rx_ring));
}

size_t usb_serial_console_rx_capacity(void) {
  return CRITICAL_FUNCTION(ring_buffer_capacity(&usb_serial_console_rx_ring));
}

bool usb_serial_console_rx_empty(void) {
  return CRITICAL_FUNCTION(ring_buffer_empty(&usb_serial_console_rx_ring));
}

bool usb_serial_console_rx_full(void) {
  return CRITICAL_FUNCTION(ring_buffer_full(&usb_serial_console_rx_ring));
}

void usb_serial_console_rx_clear(void) {
  CRITICAL_SECTION_RUN(ring_buffer_clear(&usb_serial_console_rx_ring));
}
