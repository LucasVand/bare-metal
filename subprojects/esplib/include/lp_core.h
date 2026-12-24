#pragma once

#include <stdbool.h>

// HP CPU initialization sequence. Each step returns true on success.

// Prepare the LP core and leave it stopped without clearing shared SRAM.
bool lp_core_init(void);

// Start the loaded firmware at lp_start after shared data is ready.
bool lp_core_start(void);
