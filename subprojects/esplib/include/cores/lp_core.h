/**
 * @file lp_core.h
 * @brief Control the LP core and inspect its power state.
 *
 * HP loads and starts LP firmware. Both cores can request LP sleep or
 * stop LP. Release shared locks before suspending or stopping the core.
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
 * Keep declarations and layout identical in both firmware builds. The owner
 * must initialize the object explicitly and synchronize concurrent access.
 * The object survives an LP stop and restart from HP.
 */
#define LPSHARED __attribute__((section(".lp_shared"), used, aligned(4)))

/**
 * @brief Snapshot of LP power state. Fields can change during a transition.
 * Enabled sources describe what can wake LP. The cause describes the
 * last recorded wake event.
 */
typedef struct {
  bool sleep_pending; /**< Sleep or stop requested. */
  bool sleeping; /**< Suspended with tasks retained. */
  bool stalled; /**< Hardware reports a stalled LP core. */
  bool waiting_for_interrupt; /**< Waiting for an interrupt, possibly idle. */
  uint16_t wakeup_sources; /**< Enabled LP_WAKE_* flags. */
  LpWakeCause wakeup_cause; /**< Last recorded wake flags. */
} LpCoreStatus;

/**
 * @brief Read LP power and wake information in O(1) time. HP only.
 * @return Current snapshot. A pending request can still be cancelled.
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
 *         starting, failed to boot, or the image could not be loaded.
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
 *         Use lp_core_is_running() to check readiness separately.
 */
bool lp_core_start(void);

/**
 * @brief Suspend LP while retaining its tasks and heap.
 *
 * On LP, wait for a power management wake event. HP can wake LP with
 * lp_core_start(). LP task deadlines alone cannot wake a suspended core.
 *
 * @return On LP, true after wake. On HP, true if sleep was requested for
 *         the next LP scheduler switch or LP is already asleep. Returns
 *         false on HP if LP is neither ready nor asleep.
 */
bool lp_core_sleep(void);

/**
 * @brief Stop LP and discard its execution state.
 *
 * From HP, request shutdown at the next LP scheduler switch and return
 * without waiting. A sleeping LP wakes to shut down. LP tasks can still
 * run until the switch. Calling lp_core_start() can cancel a pending stop.
 *
 * From LP, stop immediately and never return. After shutdown, the next
 * start discards queued LP commands and boots fresh firmware. LP heap
 * pointers and task handles expire on stop. LPSHARED objects survive.
 */
#ifdef ESPLIB_LP_CORE
_Noreturn void lp_core_stop(void);
#else
void lp_core_stop(void);
#endif
