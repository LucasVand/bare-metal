#pragma once

#include <stdbool.h>
#include <stdint.h>

// Wake causes are bit flags. Multiple sources can be pending together.
// NONE means no recorded wake event, including initial power-on.
typedef enum {
  LP_WAKE_NONE = 0,
  LP_WAKE_HP = 1u << 0,
  LP_WAKE_UART = 1u << 1,
  LP_WAKE_GPIO = 1u << 2,
  LP_WAKE_ETM = 1u << 3,
  LP_WAKE_TIMER = 1u << 4,
} LpWakeCause;

// Mark a non-static function definition for LP execution. The HP link
// replaces its weak copy with the address exported by the LP firmware.
// Pass that address to task_create_lp(), never call it directly from HP.
#ifdef ESPLIB_LP_CORE
#define LPRAM __attribute__((section(".lp_exports"), used, noinline))
#else
#define LPRAM __attribute__((section(".lp_discard"), weak, noinline))
#endif

// Use the same shared declarations and layout in both firmware builds.
// NOLOAD storage must be initialized explicitly by its owner.
#define LPSHARED __attribute__((section(".lp_shared"), used, aligned(4)))

// wakeup_sources is the enabled mask. wakeup_cause is the last snapshot.
typedef struct {
  bool sleep_pending;
  bool sleeping;
  bool stalled;
  bool waiting_for_interrupt;
  uint16_t wakeup_sources;
  LpWakeCause wakeup_cause;
} LpCoreStatus;

LpCoreStatus lp_core_get_status(void);

// Requires the retained scheduler acknowledgement and no hardware stall.
// An idle scheduler counts as running. This cannot detect a hung task.
bool lp_core_is_running(void);

// Returns only LP_WAKE_* flags. Test individual sources with &.
LpWakeCause lp_core_get_wakeup_cause(void);

bool lp_core_init(void);

// Resume a suspended LP core or load and boot it after a stop.
bool lp_core_start(void);

// LP: suspend the whole core until a PMU wake, retaining tasks and heap.
// HP: request light sleep at the next LP scheduler switch. lp_core_start()
// wakes it. The LP scheduler timer alone does not wake a suspended core.
bool lp_core_sleep(void);

// Stop the entire LP core. Returns on HP, never returns on LP.
// Release shared locks first. LPSHARED survives a fresh init/start from HP.
#ifdef ESPLIB_LP_CORE
_Noreturn void lp_core_stop(void);
#else
void lp_core_stop(void);
#endif
