#pragma once

#include "alloc.h"
#include <stdbool.h>
#include <stddef.h>

// Each firmware image owns its heap. Its linker script selects HP or LP SRAM.
// Only free allocations in the image that created them.
extern const Allocator HEAP_ALLOCATOR;

bool heap_start(void);
void *heap_alloc(size_t size);
bool heap_free(void *ptr);
