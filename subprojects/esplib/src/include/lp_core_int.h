#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Retained LP SRAM. A remote request must never overwrite a concurrent
// acknowledgement, shutdown or boot failure from LP.
extern volatile uint32_t __lp_sleep_request;
extern volatile uint32_t __lp_stop_request;
extern volatile uint32_t __lp_boot_status;
// Tagged values distinguish the handshake from uninitialized retained memory.
enum {
  LP_BOOT_LOADED = 0x4c500001,
  LP_BOOT_PENDING,
  LP_BOOT_READY,
  LP_BOOT_FAILED,
  LP_BOOT_STOPPED,
  LP_BOOT_SLEEPING,
};

// Copy a flat binary linked with lp_linker.ld into LP SRAM while stopped.
// Reject null, empty or oversized images before writing shared or stack memory.
bool lp_core_load_binary(const uint8_t *image, size_t size_bytes);
