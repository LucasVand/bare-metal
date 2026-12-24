#pragma once

#include <stdbool.h>
#include <stddef.h>

// Allocator abstraction
typedef struct {
  void *ctx;

  void *(*alloc)(void *ctx, size_t size);
  bool (*free)(void *ctx, void *ptr);
} Allocator;

// Each firmware image owns its heap. Its linker script selects HP or LP SRAM.
// Only free allocations in the image that created them.
extern const Allocator HEAP_ALLOCATOR;

bool heap_start(void);
void *heap_alloc(size_t size);
bool heap_free(void *ptr);
