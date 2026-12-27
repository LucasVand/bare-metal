/**
 * @file hp_core.h
 * @brief Control the HP core and inspect its power state.
 *
 * Both cores can use this API. Release shared locks before sleeping or
 * stopping HP. The LP software trigger is always enabled as an HP wake source
 * while HP sleeps, so LP can wake HP after its own wake event resumes it.
 * If LP is the only wake source, it must call hp_core_start() before HP
 * requests sleep. HP task deadlines alone cannot wake the processor.
 *
 * @code{.c}
 * #include "cores/hp_core.h"
 *
 * bool woke_from_lp(void) {
 *   return (hp_core_get_wakeup_cause() & HP_WAKE_LP) != 0;
 * }
 * @endcode
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief HP wake flags. Multiple sources can be recorded together.
 * Test individual flags with bitwise AND. HP_WAKE_NONE means no recorded
 * event, including initial power-on.
 */
typedef enum {
  HP_WAKE_NONE = 0,
  HP_WAKE_GPIO = 1u << 2,
  HP_WAKE_BEACON = 1u << 3,
  HP_WAKE_TIMER = 1u << 4,
  HP_WAKE_WIFI = 1u << 5,
  HP_WAKE_UART0 = 1u << 6,
  HP_WAKE_UART1 = 1u << 7,
  HP_WAKE_SDIO = 1u << 8,
  HP_WAKE_BLUETOOTH = 1u << 10,
  HP_WAKE_LP = 1u << 11,
} HpWakeCause;

/**
 * @brief Snapshot of HP power state. Fields can change during a transition.
 * Enabled sources describe what can wake HP. The cause describes the
 * last recorded wake event.
 */
typedef struct {
  uint32_t wakeup_sources;  /**< Enabled HP_WAKE_* flags. */
  HpWakeCause wakeup_cause; /**< Last recorded wake flags. */
  uint32_t reject_cause;    /**< Raw power management sleep rejection flags. */
  bool sleep_pending;       /**< Sleep requested but not yet entered. */
  bool sleeping;            /**< Unavailable during sleep or transition. */
  bool deep_sleep;          /**< HP is entering or in deep sleep. */
} HpCoreStatus;

/**
 * @brief Read HP power and wake information in O(1) time.
 * @return Current snapshot. A pending request can still be cancelled.
 */
HpCoreStatus hp_core_get_status(void);

/**
 * @brief Check HP availability in O(1) time.
 * @return true while HP is marked awake, even with a pending sleep request.
 *         Returns false during sleep, including entry and exit transitions.
 */
bool hp_core_is_running(void);

/**
 * @brief Read the retained HP wake flags from either core in O(1) time.
 * @return Combined HP_WAKE_* flags or HP_WAKE_NONE. Reading preserves them.
 */
HpWakeCause hp_core_get_wakeup_cause(void);

/**
 * @brief Suspend HP while retaining its tasks and heap.
 *
 * On HP, this call enters light sleep immediately. It blocks until a wake event
 * or sleep rejection, so no HP task runs while it is waiting; it returns true
 * after wake or false if retention is unsafe or sleep is rejected.
 *
 * On LP, this call does not suspend HP immediately. It records a pending
 * request and returns without waiting for HP to sleep. HP enters light sleep
 * at its next scheduler switch. A new request from LP before that switch
 * replaces the pending mode.
 *
 * @return On HP, true after wake or false if retention is unsafe or sleep is
 *         rejected. On LP, true if the request was recorded or HP is already
 *         in light sleep; false if HP is in deep sleep or another mode.
 *         Acceptance does not guarantee HP will enter sleep.
 */
bool hp_core_sleep(void);

/**
 * @brief Power down HP until a deep-sleep wake restarts the firmware.
 *
 * On HP, this call enters deep sleep immediately. It blocks while requesting
 * sleep. Successful deep sleep powers down HP SRAM and CPU, so the call never
 * returns through the normal path: on wake the firmware restarts from reset
 * and runs its boot path. It returns false only if sleep cannot be entered or
 * is rejected before power-down.
 *
 * On LP, this call does not stop HP immediately. It records a pending
 * deep-sleep request and returns without waiting for HP to enter sleep. HP
 * enters deep sleep at its next scheduler switch. A new request from LP before
 * that switch replaces the pending mode. HP wakes through the normal reset
 * path. LP tasks must stop using pointers into HP SRAM, including task
 * arguments, before HP powers down.
 *
 * @return On HP, only failure returns, with false. On LP, true requests deep
 *         sleep or indicates HP is already in deep sleep; false if HP is in
 *         light sleep.
 */
bool hp_core_stop(void);

/**
 * @brief Cancel a pending HP sleep request and wake HP if necessary.
 *
 * Both cores cancel any pending HP sleep request. From LP, if HP reports
 * asleep, send one wake signal and return immediately without waiting
 * for acknowledgement or retrying.
 *
 * @return true if the signal was issued or HP was already awake. Call
 *         hp_core_is_running() separately to check HP's wake state.
 */
bool hp_core_start(void);
