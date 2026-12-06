
#include "alloc.h"
#include "interrupt.h"
#include "sync.h"
#include <stddef.h>
#include <stdint.h>
extern uint8_t __heap_start[];
extern uint8_t __heap_end[];

FitFirstAllocator heap;
SpinLock heap_spinlock;

void heap_start() {
  size_t size = (uintptr_t)__heap_end - (uintptr_t)__heap_start;
  ff_new(&heap, __heap_start, size);
  spinlock_new(&heap_spinlock);
}

void *heap_int_alloc(void *heap, size_t size) {
  spinlock_lock(&heap_spinlock);

  void *p = ff_alloc(heap, size);

  spinlock_unlock(&heap_spinlock);
  return p;
}

bool heap_int_free(void *heap, void *ptr) {
  spinlock_lock(&heap_spinlock);

  bool r = ff_free(heap, ptr);

  spinlock_unlock(&heap_spinlock);
  return r;
}
void *heap_alloc(size_t size) { return heap_int_alloc(&heap, size); }
bool heap_free(void *ptr) { return heap_int_free(&heap, ptr); }

const Allocator HEAP_ALLOCATOR = {
    .ctx = &heap,
    .alloc = heap_int_alloc,
    .free = heap_int_free,
};
