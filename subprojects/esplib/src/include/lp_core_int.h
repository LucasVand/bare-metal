#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** Retained control block magic: ASCII "LPCT". */
#define LP_CONTROL_MAGIC 0x4c504354u
/** Layout version of LpControlBlock. */
#define LP_CONTROL_VERSION 1u
/** Low 24 bits of the epoch field stored in the ack word. */
#define LP_CONTROL_EPOCH_MASK 0x00ffffffu
/** Low byte of the ack word holds the acknowledgement code. */
#define LP_CONTROL_ACK_MASK 0xffu
/** Bit position of the epoch in the packed acknowledgement word. */
#define LP_CONTROL_ACK_SHIFT 8u

/**
 * Retained LP control state in LP SRAM (LPSHARED).
 *
 * HP owns magic, version, epoch and state. LP reads epoch and writes only
 * lp_ack. Aligned 32-bit volatile accesses with fences are used instead of
 * atomics because LP SRAM does not support cross-core AMOs.
 */
typedef struct {
  volatile uint32_t magic;
  volatile uint32_t version;
  volatile uint32_t epoch;
  volatile uint32_t state;
  volatile uint32_t lp_ack;
} LpControlBlock;

extern LpControlBlock __lp_control;

// Retained LP SRAM control words outside the copied image and BSS. Use only
// aligned loads/stores and fences, never AMOs.
extern volatile uint32_t __lp_sleep_request;
extern volatile uint32_t __lp_stop_request;

// Explicit one-way acknowledgement from LP to HP. The word packs the boot
// epoch in bits 31:8 and the acknowledgement code in bits 7:0. HP ignores an
// acknowledgement whose epoch does not match the current controller epoch, so
// stale retained values are rejected across resets and power cycles.
enum {
  LP_ACK_NONE = 0,
  LP_ACK_READY,
  LP_ACK_FAILED,
  LP_ACK_SLEEPING,
  LP_ACK_STOPPED,
};

static inline uint32_t lp_control_epoch(void) {
  return __lp_control.epoch & LP_CONTROL_EPOCH_MASK;
}

static inline void lp_control_set_ack(uint32_t ack) {
  uint32_t word = (lp_control_epoch() << LP_CONTROL_ACK_SHIFT) |
                  (ack & LP_CONTROL_ACK_MASK);
  __lp_control.lp_ack = word;
  asm volatile("fence iorw, iorw" ::: "memory");
}

static inline bool lp_control_ack_epoch_matches(void) {
  uint32_t word = __lp_control.lp_ack;
  asm volatile("fence iorw, iorw" ::: "memory");
  return ((word >> LP_CONTROL_ACK_SHIFT) & LP_CONTROL_EPOCH_MASK) ==
         lp_control_epoch();
}

static inline uint32_t lp_control_get_ack(void) {
  uint32_t word = __lp_control.lp_ack;
  asm volatile("fence iorw, iorw" ::: "memory");
  if (((word >> LP_CONTROL_ACK_SHIFT) & LP_CONTROL_EPOCH_MASK) !=
      lp_control_epoch()) {
    return LP_ACK_NONE;
  }
  return word & LP_CONTROL_ACK_MASK;
}

/**
 * Initialize the retained control block on cold reset or restore it after an
 * HP deep-sleep wake. HP calls this once during early boot.
 */
void lp_core_restore_boot_state(void);

// Copy a flat binary linked with lp_linker.ld into LP SRAM while stopped.
// Reject null, empty or oversized images before writing shared or stack memory.
bool lp_core_load_binary(const uint8_t *image, size_t size_bytes);
