/**
 * @file lp_core.h
 * @brief Control the LP core and inspect its power state.
 *
 * HP loads and starts LP firmware. Both cores can request LP sleep or
 * stop LP. Release shared locks before suspending or stopping the core.
 * HP controller state and the epoch-tagged LP acknowledgement live in LP RAM,
 * so they survive HP deep sleep while the LP domain remains powered.
 *
 * Optionally define LPRAM void lp_main(void *arg) in an application source
 * file to run at LP startup. It receives NULL. If omitted or once it returns,
 * the LP scheduler continues accepting tasks from HP.
 *
 * @code{.c}
 * #include "cores/lp_core.h"
 * #include "task.h"
 *
 * LPRAM void sample_once(void *arg) {
 *   (void)arg;
 *   // Read the sensor on LP.
 * }
 *
 * // Call from HP.
 * TaskHandle request_sample(void) {
 *   if (!lp_core_start()) return TASK_HANDLE_INVALID;
 *   return task_create_lp(sample_once, NULL, 1);
 * }
 * @endcode
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief LP wake flags. Multiple sources can be recorded together.
 * Test individual flags with bitwise AND. LP_WAKE_NONE means no recorded
 * event, including initial power-on.
 */
typedef enum {
  LP_WAKE_NONE = 0,
  LP_WAKE_HP = 1u << 0,
  LP_WAKE_UART = 1u << 1,
  LP_WAKE_GPIO = 1u << 2,
  LP_WAKE_ETM = 1u << 3,
  LP_WAKE_TIMER = 1u << 4,
} LpWakeCause;

/**
 * @brief Snapshot of LP power state. Fields can change during a transition.
 * Enabled sources describe what can wake LP. The cause describes the
 * last recorded wake event.
 */
typedef struct {
  bool sleep_pending;         /**< Sleep or stop requested. */
  bool sleeping;              /**< Suspended with tasks retained. */
  bool stalled;               /**< Hardware reports a stalled LP core. */
  bool waiting_for_interrupt; /**< Waiting for an interrupt, possibly idle. */
  uint16_t wakeup_sources;    /**< Enabled LP_WAKE_* flags. */
  LpWakeCause wakeup_cause;   /**< Last recorded wake flags. */
} LpCoreStatus;

/**
 * @brief Read LP power and wake information in O(1) time. HP only.
 * @return Current snapshot. A pending request can still be cancelled. After
 *         an HP deep-sleep wake the lifecycle state is restored from retained
 *         LP RAM when valid; stale acknowledgements from another boot attempt
 *         are ignored by epoch.
 */
LpCoreStatus lp_core_get_status(void);

/**
 * @brief Check LP scheduler readiness from HP in O(1) time.
 * @return true if LP reported ready and is not stalled. An idle scheduler
 *         counts as running. This check cannot detect a hung task.
 */
bool lp_core_is_running(void);

/**
 * @brief Read the retained LP wake flags from either core in O(1) time.
 * @return Combined LP_WAKE_* flags or LP_WAKE_NONE. Reading preserves them.
 */
LpWakeCause lp_core_get_wakeup_cause(void);

/**
 * @brief Prepare LP firmware from HP without starting it. HP only.
 *
 * Preserves a loaded, running or sleeping image. Loading a fresh image
 * takes time proportional to its size. lp_core_start() initializes it
 * automatically when needed.
 *
 * @return true if prepared, running or asleep. Returns false if LP is busy
 *         starting, failed to boot, or the image could not be loaded. After
 *         an HP deep-sleep wake the retained state is reused when valid;
 *         otherwise LP is treated as uninitialized and prepared fresh.
 */
bool lp_core_init(void);

/**
 * @brief Boot or resume LP from HP. HP only.
 *
 * Cancels a pending sleep or stop request. If needed, prepares the firmware
 * synchronously with lp_core_init(). Sends one boot or wake signal and
 * returns without waiting for LP acknowledgement or retrying.
 *
 * @return true if signalled, already starting or ready. Returns false
 *         if initialization fails or LP previously reported a boot failure.
 *         Use lp_core_is_running() to check readiness separately. A fresh
 *         boot receives a new epoch; resuming from sleep keeps the current
 *         epoch so the retained LP acknowledgement remains valid.
 */
bool lp_core_start(void);

/**
 * @brief Suspend LP while retaining its tasks and heap.
 *
 * On HP, this call does not suspend LP immediately. If LP is ready, it records
 * a pending sleep request and returns true without waiting for LP to
 * acknowledge or enter sleep. LP checks the request at its next scheduler
 * switch. If LP is already sleeping, it returns
 * true; if LP is neither ready nor sleeping, it returns false.
 *
 * On LP, this call suspends LP immediately in the calling context and blocks
 * until a power management wake event arrives or a pending stop request is
 * handled. HP can wake LP with lp_core_start(). LP task deadlines alone cannot
 * wake a suspended core.
 *
 * @return On LP, true after wake; it does not return while asleep. On HP, true
 *         if the sleep request was recorded or LP is already asleep; false if
 *         LP is neither ready nor asleep.
 */
bool lp_core_sleep(void);

/**
 * @brief Stop LP and discard its execution state.
 *
 * From HP, for a live LP in starting, ready or sleeping state, this call
 * records a stop request and returns immediately without waiting for LP to
 * acknowledge it. LP tasks can run until LP's next scheduler switch. LP then
 * stops itself and publishes the stop. A pending stop cannot be cancelled. If
 * LP is uninitialized, loaded, failed or already stopping, HP force-stops and
 * resets it synchronously, which blocks briefly while the PMU stops the core,
 * then returns.
 *
 * From LP, this call stops the core immediately in the calling context and
 * never returns. The core publishes the stop and enters its stopped sleep
 * loop; HP observes the stop on a later state refresh.
 *
 * After shutdown, the next start discards queued LP commands and boots fresh
 * firmware. LP heap pointers and task handles expire on stop. LPSHARED objects
 * survive.
 */
#ifdef ESPLIB_LP_CORE
_Noreturn void lp_core_stop(void);
#else
void lp_core_stop(void);
#endif
