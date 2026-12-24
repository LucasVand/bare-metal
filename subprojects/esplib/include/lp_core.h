#pragma once

#include <stdbool.h>

// Use the same shared declarations and layout in both firmware builds.
// NOLOAD storage must be initialized explicitly by its owner.
#define LPSHARED __attribute__((section(".lp_shared"), used, aligned(4)))

// HP CPU initialization sequence. Each step returns true on success.

// Prepare the LP core and leave it stopped without clearing shared SRAM.
bool lp_core_init(void);

// Start the loaded firmware at lp_start after shared data is ready.
bool lp_core_start(void);
