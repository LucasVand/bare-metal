#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Retained LP SRAM. Use only aligned loads/stores and fences, never AMOs.
extern volatile uint32_t __lp_sleep_request;
extern volatile uint32_t __lp_stop_request;

// Explicit one-way acknowledgement from LP to HP. HP clears this before each
// boot/wake request and only trusts it while its own controller state expects
// that acknowledgement, so stale retained contents are ignored across resets.
extern volatile uint32_t __lp_boot_ack;
enum {
  LP_ACK_NONE = 0,
  LP_ACK_READY,
  LP_ACK_FAILED,
  LP_ACK_SLEEPING,
  LP_ACK_STOPPED,
};

// Copy a flat binary linked with lp_linker.ld into LP SRAM while stopped.
// Reject null, empty or oversized images before writing shared or stack memory.
bool lp_core_load_binary(const uint8_t *image, size_t size_bytes);
