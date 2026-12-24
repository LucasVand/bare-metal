
#include "heap.h"
#include "alloc.h"
#include "collections.h"
#include "mem.h"
#include <stddef.h>
#include <stdint.h>

void min_heap_new(MinHeap *heap, void *backing, size_t backing_size,
                  size_t element_size, int (*cmp)(const void *, const void *)) {
  if (!heap || !element_size || !cmp || !backing ||
      backing_size < element_size) {
    return;
  }

  heap->backing = backing;
  heap->backing_size = backing_size;
  heap->element_size = element_size;
  heap->cmp = cmp;
  heap->size = 0;
  heap->a = NULL;
}

void min_heap_new_dynamic(MinHeap *heap, size_t element_size,
                          int (*cmp)(const void *, const void *)) {
  min_heap_new_dynamic_allocator(heap, element_size, cmp, &HEAP_ALLOCATOR);
}
void min_heap_new_dynamic_allocator(MinHeap *heap, size_t element_size,
                                    int (*cmp)(const void *, const void *),
                                    const Allocator *a) {
  if (!a || !heap || !element_size || !cmp) {
    return;
  }
  heap->element_size = element_size;
  heap->cmp = cmp;
  heap->size = 0;
  heap->a = a;
  heap->backing = NULL;
  heap->backing_size = 0;
}

void min_heap_destroy(MinHeap *heap) {
  if (!heap) {
    return;
  }
  if (heap->a && heap->backing) {
    heap->a->free(heap->a->ctx, heap->backing);
  }
  *heap = (MinHeap){0};
}

size_t min_heap_size(const MinHeap *heap) { return heap->size; }
size_t min_heap_element_size(const MinHeap *heap) { return heap->element_size; }
size_t min_heap_capacity(const MinHeap *heap) {
  if (heap->backing_size == 0) {
    return 0;
  }
  return (heap->backing_size / heap->element_size) - 1;
}
static inline bool is_dynamic(const MinHeap *heap) { return heap->a; }
static inline bool is_ptr_in_backing(const MinHeap *heap, const void *ptr) {
  return ptr >= heap->backing && ptr < heap->backing + heap->backing_size;
}

static inline void *min_heap_get(const MinHeap *heap, size_t idx) {
  uintptr_t ptr = (uintptr_t)heap->backing;
  ptr += heap->element_size * idx;
  return (void *)ptr;
}
static inline void min_heap_set(MinHeap *heap, size_t idx,
                                const void *element) {
  void *ptr = min_heap_get(heap, idx);
  memcpy(ptr, element, heap->element_size);
}

static inline void min_heap_swap(MinHeap *heap, void *a, void *b) {
  memcpy(heap->backing, a, heap->element_size);
  memcpy(a, b, heap->element_size);
  memcpy(b, heap->backing, heap->element_size);
}
static void min_heap_sift_up(MinHeap *heap, size_t idx) {
  while (idx > 1) {
    size_t parent = idx >> 1;
    void *idx_ptr = min_heap_get(heap, idx);
    void *parent_ptr = min_heap_get(heap, parent);

    if (heap->cmp(idx_ptr, parent_ptr) < 0) {
      min_heap_swap(heap, idx_ptr, parent_ptr);
      idx = parent;
    } else {
      break;
    }
  }
}
static void min_heap_sift_down(MinHeap *heap, size_t idx) {
  while ((idx << 1) <= heap->size) {
    size_t smallest = idx;
    size_t left = idx << 1;
    size_t right = left | 1;

    if (heap->cmp(min_heap_get(heap, left), min_heap_get(heap, smallest)) < 0) {
      smallest = left;
    }
    if (right <= heap->size && heap->cmp(min_heap_get(heap, right),
                                         min_heap_get(heap, smallest)) < 0) {
      smallest = right;
    }

    if (smallest != idx) {
      min_heap_swap(heap, min_heap_get(heap, idx),
                    min_heap_get(heap, smallest));
      idx = smallest;
    } else {
      break;
    }
  }
}
bool min_heap_reserve(MinHeap *heap, size_t capacity) {
  if (capacity <= min_heap_capacity(heap)) {
    return true;
  }
  // Slot zero is scratch space for swaps.
  if (!is_dynamic(heap) || capacity >= SIZE_MAX / heap->element_size) {
    return false;
  }
  size_t new_backing_size = (capacity + 1) * heap->element_size;

  void *new_allocation = heap->a->alloc(heap->a->ctx, new_backing_size);
  if (!new_allocation) {
    return false;
  }
  if (heap->backing) {
    memcpy(new_allocation, heap->backing, heap->backing_size);
    heap->a->free(heap->a->ctx, heap->backing);
  }
  heap->backing_size = new_backing_size;
  heap->backing = new_allocation;
  return true;
}

bool min_heap_push(MinHeap *heap, const void *element) {
  int offset = -1;
  if (is_ptr_in_backing(heap, element)) {
    offset = element - heap->backing;
  }
  size_t capacity = min_heap_capacity(heap);
  if (heap->size >= capacity) {
    if (capacity > SIZE_MAX / 2 ||
        !min_heap_reserve(heap, capacity == 0 ? 4 : capacity * 2)) {
      return false;
    }
  }
  heap->size += 1;
  if (offset != -1) {
    element = heap->backing + offset;
  }
  min_heap_set(heap, heap->size, element);
  min_heap_sift_up(heap, heap->size);
  return true;
}

bool min_heap_pop(MinHeap *heap, void *out) {
  if (heap->size == 0) {
    return false;
  }

  memcpy(out, min_heap_get(heap, 1), heap->element_size);
  if (heap->size > 1) {
    min_heap_set(heap, 1, min_heap_get(heap, heap->size));
  }
  heap->size -= 1;
  if (heap->size > 1) {
    min_heap_sift_down(heap, 1);
  }
  return true;
}

bool min_heap_peek(const MinHeap *heap, void *out) {
  if (heap->size == 0) {
    return false;
  }

  memcpy(out, min_heap_get(heap, 1), heap->element_size);
  return true;
}
