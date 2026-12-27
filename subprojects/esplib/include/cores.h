/**
 * @file cores.h
 * @brief Shared placement macros for the HP and LP cores.
 *
 * These attributes keep declarations and layout identical in both firmware
 * builds. Objects placed by these macros are not initialized by the firmware
 * image; the owner must initialize them explicitly and synchronize concurrent
 * access.
 */
#pragma once

/**
 * @brief Mark a non-static function definition for LP execution.
 *
 * Use the same definition in both builds. From HP, pass the function to
 * task_create_lp(). Calling the LP function directly from HP is unsafe.
 */
#ifdef ESPLIB_LP_CORE
#define LPRAM __attribute__((section(".lp_exports"), used, noinline))
#else
#define LPRAM __attribute__((section(".lp_discard"), weak, noinline))
#endif

/**
 * @brief Place a shared object in LP RAM with at least four-byte alignment.
 *
 * The owner must initialize the object explicitly and synchronize concurrent
 * access. The object survives an LP stop and restart from HP. LP SRAM does not
 * support atomic instructions from both cores; use volatile loads/stores with
 * fences for cross-core access.
 */
#define LPSHARED __attribute__((section(".lp_shared"), used, aligned(4)))

/**
 * @brief Place a shared object in HP RAM with at least four-byte alignment.
 *
 * The owner must initialize the object explicitly and synchronize concurrent
 * access. HP SRAM supports atomic instructions from both cores. HP SRAM may be
 * unavailable while HP power is removed during deep sleep.
 */
#define HPSHARED __attribute__((section(".hp_shared"), used, aligned(4)))
