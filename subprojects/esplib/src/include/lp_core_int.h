#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Copy a flat binary linked with lp_linker.ld into LP SRAM while stopped.
// Reject null, empty or oversized images before writing shared or stack memory.
bool lp_core_load_binary(const uint8_t *image, size_t size_bytes);
