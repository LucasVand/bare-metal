#pragma once

#include <stdbool.h>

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

typedef enum { LP_OFF, LP_LOADED, LP_STARTING, LP_RUNNING } LpCoreStatus;

// HP-side startup state. LP_RUNNING means the LP scheduler acknowledged
// startup, including when it is idle. This is not a hardware liveness check.
LpCoreStatus lp_core_get_status(void);
bool lp_core_is_running(void);

bool lp_core_init(void);

bool lp_core_start(void);
