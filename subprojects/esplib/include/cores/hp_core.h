#pragma once

#include <stdbool.h>
#include <stdint.h>

// Wake causes are bit flags. Multiple sources can be pending together.
// NONE means no recorded wake event, including initial power-on.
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

typedef struct {
  uint32_t wakeup_sources;
  HpWakeCause wakeup_cause;
  uint32_t reject_cause;
  bool sleep_pending;
  bool sleeping;
  bool deep_sleep;
} HpCoreStatus;

// PMU readings plus the retained sleep handshake. "sleeping" includes
// entry and exit while HP is unavailable to the application.
HpCoreStatus hp_core_get_status(void);
bool hp_core_is_running(void);

// Returns only HP_WAKE_* flags. Test individual sources with &.
HpWakeCause hp_core_get_wakeup_cause(void);

// HP: enter retained light sleep and return true after wake, false if rejected
// or no wake source is available. LP: request sleep at the next HP scheduler
// switch. A successful request is asynchronous. Release shared locks first.
// If LP is the only wake source, it must call hp_core_start() before it stops.
// HP task deadlines alone do not wake the chip.
bool hp_core_sleep(void);

// Deep sleep powers down HP. Wake boots through ROM and recreates the heap,
// scheduler and queues. On HP only failure returns. On LP true means queued.
// Pointers into HP SRAM become invalid, including arguments of LP tasks.
bool hp_core_stop(void);

// LP: cancel pending sleep or wake HP and wait for its acknowledgement.
// HP: cancel a pending request. Already active is a successful no-op.
bool hp_core_start(void);
