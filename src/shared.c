#include "shared.h"
#include "cores/lp_core.h"

// Both images link this definition at the same address in LP SRAM.
LPSHARED volatile uint32_t lp_change;
