#pragma once

#include <stdbool.h>

/**
 * @brief Initialize the local heap in O(1) time.
 *
 * Firmware startup calls this automatically before application tasks run.
 * @warning Calling it again invalidates all live allocations, including
 *          task stacks. Application code should leave initialization to startup.
 * @return true on success, or false if the linker-provided memory region
 *         cannot accommodate a usable allocation.
 */
bool heap_start(void);
