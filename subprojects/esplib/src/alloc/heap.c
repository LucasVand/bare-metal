#include "alloc.h"
#include "critical.h"
#include "heap.h"
#include "heap_int.h"
#include <stddef.h>
#include <stdint.h>
extern uint8_t __heap_start[];
extern uint8_t __heap_end[];

static FitFirstAllocator heap;

bool heap_start(void) {
  size_t size = (uintptr_t)__heap_end - (uintptr_t)__heap_start;
  return ff_new(&heap, __heap_start, size);
}

static void *heap_int_alloc(void *allocator, size_t size) {
  void *p;
  CRITICAL_SECTION_START();
  p = ff_alloc(allocator, size);
  CRITICAL_SECTION_END();
  return p;
}

static bool heap_int_free(void *allocator, void *ptr) {
  bool freed;
  CRITICAL_SECTION_START();
  freed = ff_free(allocator, ptr);
  CRITICAL_SECTION_END();
  return freed;
}
void *heap_alloc(size_t size) { return heap_int_alloc(&heap, size); }
bool heap_free(void *ptr) { return heap_int_free(&heap, ptr); }

const Allocator HEAP_ALLOCATOR = {
    .ctx = &heap,
    .alloc = heap_int_alloc,
    .free = heap_int_free,
};
