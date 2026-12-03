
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

void *heap_alloc(size_t size) {
  bool enabled = interrupt_global_save_disable();
  void *p = ff_alloc(&heap, size);
  interrupt_global_restore(enabled);
  return p;
}

bool heap_free(void *ptr) {
  bool enabled = interrupt_global_save_disable();
  bool r = ff_free(&heap, ptr);
  interrupt_global_restore(enabled);
  return r;
}

static void *heap_alloc_caster(void *heap, size_t size) {
  return ff_alloc(heap, size);
}
static bool heap_free_caster(void *heap, void *ptr) {
  return ff_free(heap, ptr);
}

const Allocator HEAP_ALLOCATOR = {
    .ctx = &heap,
    .alloc = heap_alloc_caster,
    .free = heap_free_caster,
};
