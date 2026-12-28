#include "usb_serial.h"
#include "simulator.h"
#include "usb_serial_jtag/usb_serial_jtag_hal.h"
#include <stdbool.h>

bool usb_serial_host_connected(void) {
  if (is_simulator()) {
    return true;
  }
  return USB_SERIAL_JTAG->chip_rst.bits.dtr != 0;
}

static bool usb_serial_tx_fifo_free(void) {
  if (USB_SERIAL_JTAG->ep1_conf.bits.serial_in_ep_data_free) {
    return true;
  }

  // A chip reset can leave the IN FIFO marked busy while EP1 is idle with no
  // queued bytes (state 1, write address 0). Submitting an empty write once
  // clears that stale busy state; it must not be done while a real packet is
  // pending, because that packet still needs the host to consume it.
  if (USB_SERIAL_JTAG->in_ep1_st.bits.state == 1u &&
      USB_SERIAL_JTAG->in_ep1_st.bits.wr_addr == 0u) {
    USB_SERIAL_JTAG->ep1_conf.val = USB_SERIAL_JTAG_WR_DONE;
    return USB_SERIAL_JTAG->ep1_conf.bits.serial_in_ep_data_free != 0u;
  }
  return false;
}

size_t usb_serial_write_packet(const void *data, size_t size) {
  if (!data || size == 0 || !usb_serial_host_connected() ||
      !usb_serial_tx_fifo_free()) {
    return 0;
  }

  const uint8_t *bytes = data;
  size_t packet_size = size;
  if (packet_size > USB_SERIAL_JTAG_PACKET_SIZE) {
    packet_size = USB_SERIAL_JTAG_PACKET_SIZE;
  }

  for (size_t i = 0; i < packet_size; ++i) {
    USB_SERIAL_JTAG->ep1.val = bytes[i];
  }
  if (packet_size < USB_SERIAL_JTAG_PACKET_SIZE) {
    USB_SERIAL_JTAG->ep1_conf.val = USB_SERIAL_JTAG_WR_DONE;
  }
  return packet_size;
}

size_t usb_serial_write(const void *data, size_t size) {
  if (!data || size == 0 || !usb_serial_host_connected()) {
    return 0;
  }

  const uint8_t *bytes = data;
  size_t count = 0;
  while (count < size && usb_serial_tx_fifo_free()) {
    size_t packet_size = size - count;
    if (packet_size > USB_SERIAL_JTAG_PACKET_SIZE) {
      packet_size = USB_SERIAL_JTAG_PACKET_SIZE;
    }

    for (size_t i = 0; i < packet_size; ++i) {
      USB_SERIAL_JTAG->ep1.val = bytes[count + i];
    }
    count += packet_size;
    if (packet_size < USB_SERIAL_JTAG_PACKET_SIZE) {
      USB_SERIAL_JTAG->ep1_conf.val = USB_SERIAL_JTAG_WR_DONE;
    }
  }
  return count;
}

size_t usb_serial_write_cstr(const char *str) {
  if (!str) {
    return 0;
  }

  size_t length = 0;
  while (str[length] != '\0') {
    ++length;
  }
  return usb_serial_write(str, length);
}

size_t usb_serial_read(void *data, size_t size) {
  if (!data || size == 0 || !usb_serial_host_connected()) {
    return 0;
  }

  uint8_t *bytes = data;
  size_t count = 0;
  while (count < size &&
         USB_SERIAL_JTAG->ep1_conf.bits.serial_out_ep_data_avail) {
    bytes[count++] = (uint8_t)USB_SERIAL_JTAG->ep1.val;
  }
  return count;
}

size_t usb_serial_read_until(void *data, size_t size, uint8_t separator) {
  if (!data || size == 0 || !usb_serial_host_connected()) {
    return 0;
  }

  uint8_t *bytes = data;
  size_t count = 0;
  while (count < size &&
         USB_SERIAL_JTAG->ep1_conf.bits.serial_out_ep_data_avail) {
    uint8_t byte = (uint8_t)USB_SERIAL_JTAG->ep1.val;
    bytes[count++] = byte;
    if (byte == separator) {
      break;
    }
  }
  return count;
}

size_t usb_serial_read_cstr(char *str, size_t size) {
  return usb_serial_read_until(str, size, '\0');
}
