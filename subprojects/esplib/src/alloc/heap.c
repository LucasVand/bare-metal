
#include "alloc.h"
#include "interrupt.h"
#include <stddef.h>
#include <stdint.h>
extern uint8_t __heap_start[];
extern uint8_t __heap_end[];

FitFirstAllocator heap;

void heap_start() {
  size_t size = (uintptr_t)__heap_end - (uintptr_t)__heap_start;
  ff_new(&heap, __heap_start, size);
}

static void *heap_int_alloc(void *allocator, size_t size) {
  bool enabled = interrupt_global_save_disable();
  void *p = ff_alloc(allocator, size);
  interrupt_global_restore(enabled);
  return p;
}

static bool heap_int_free(void *allocator, void *ptr) {
  bool enabled = interrupt_global_save_disable();
  bool freed = ff_free(allocator, ptr);
  interrupt_global_restore(enabled);
  return freed;
}
void *heap_alloc(size_t size) { return heap_int_alloc(&heap, size); }
bool heap_free(void *ptr) { return heap_int_free(&heap, ptr); }

const Allocator HEAP_ALLOCATOR = {
    .ctx = &heap,
    .alloc = heap_int_alloc,
    .free = heap_int_free,
};
