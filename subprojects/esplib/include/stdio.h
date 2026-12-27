
#pragma once

#include <stddef.h>

int printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

size_t printfs(size_t (*write_fn)(const char *data, size_t len),
               const char *fmt, ...) __attribute__((format(printf, 2, 3)));

size_t usb_serial_console_write(const char *data, size_t len);
size_t usb_serial_console_read(void *data, size_t len);
void usb_serial_console_flush(void);

#define PRINTLN(fmt, ...) printf(fmt "\r\n" __VA_OPT__(, ) __VA_ARGS__)
