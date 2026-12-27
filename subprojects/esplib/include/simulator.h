/**
 * @file simulator.h
 * @brief Detect whether the firmware is running on an emulated ESP32-C6.
 *
 * The factory MAC address is stored in eFuse block 1 and copied into the
 * eFuse read registers during boot. Reading those registers does not modify
 * eFuse or require an eFuse read command.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Check whether the factory eFuse MAC matches the simulator value.
 *
 * Reads EFUSE_RD_MAC_SPI_SYS_0 at 0x600B0844 and bits 15 through 0 of
 * EFUSE_RD_MAC_SPI_SYS_1 at 0x600B0848, then compares the six-byte factory
 * MAC against 01:00:00:C4:0A:24.
 *
 * @return true when the factory MAC matches the simulator address, otherwise
 *         false.
 */
static inline bool is_simulator(void) {
  const volatile uint32_t *mac_lo =
      (const volatile uint32_t *)(uintptr_t)0x600B0844u;
  const volatile uint32_t *mac_hi =
      (const volatile uint32_t *)(uintptr_t)0x600B0848u;

  uint32_t low = *mac_lo;
  uint32_t high = *mac_hi & 0xFFFFu;

  uint64_t first = low & 0xFFu;
  uint64_t second = (low >> 8) & 0xFFu;
  uint64_t third = (low >> 16) & 0xFFu;
  uint64_t fourth = (low >> 24) & 0xFFu;
  uint64_t fifth = high & 0xFFu;
  uint64_t sixth = (high >> 8) & 0xFFu;

  uint64_t mac = (first << 40) | (second << 32) | (third << 24) |
                 (fourth << 16) | (fifth << 8) | sixth;
  return mac == 0x010000C40A24ull;
}