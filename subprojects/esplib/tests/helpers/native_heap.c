#include "alloc.h"
#include <stdlib.h>

static void *native_heap_alloc(void *ctx, size_t size) {
  (void)ctx;
  return malloc(size);
}

static bool native_heap_free(void *ctx, void *ptr) {
  (void)ctx;
  free(ptr);
  return true;
}

const Allocator HEAP_ALLOCATOR = {
    .alloc = native_heap_alloc,
    .free = native_heap_free,
};
