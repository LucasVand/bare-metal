#include "cores.h"
#include "lp_core_int.h"

// Shared between HP and LP so both linkers place it at the same LP RAM
// address. The block is NOLOAD and initialized by HP during cold boot.
LPSHARED LpControlBlock __lp_control;
