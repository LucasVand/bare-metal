
#include "alloc.h"
#include <stddef.h>
#include <stdint.h>
extern uint8_t __heap_start[];
extern uint8_t __heap_end[];

FitFirstAllocator heap;

void heap_start() {
  size_t size = (uintptr_t)__heap_end - (uintptr_t)__heap_start;
  ff_new(&heap, __heap_start, size);
}

void *heap_alloc(size_t size) { return ff_alloc(&heap, size); }

bool heap_free(void *ptr) { return ff_free(&heap, ptr); }
