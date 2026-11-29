
#include "collections.h"
#include "mem.h"
#include <stdint.h>

void min_heap_new(MinHeap *heap, void *backing, size_t backing_size,
                  size_t element_size, int (*cmp)(const void *, const void *)) {
  heap->backing = backing;
  heap->backing_size = backing_size;
  heap->element_size = element_size;
  heap->cmp = cmp;
  heap->capacity = (backing_size / element_size) - 1;
  heap->size = 0;
}

size_t min_heap_size(const MinHeap *heap) { return heap->size; }
size_t min_heap_element_size(const MinHeap *heap) { return heap->element_size; }
size_t min_heap_capacity(const MinHeap *heap) { return heap->capacity; }

static inline void *min_heap_get(const MinHeap *heap, size_t idx) {
  uintptr_t ptr = (uintptr_t)heap->backing;
  ptr += heap->element_size * idx;
  return (void *)ptr;
}
static inline void min_heap_set(MinHeap *heap, size_t idx, const void *element) {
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
    if (right <= heap->size &&
        heap->cmp(min_heap_get(heap, right), min_heap_get(heap, smallest)) <
            0) {
      smallest = right;
    }

    if (smallest != idx) {
      min_heap_swap(heap, min_heap_get(heap, idx), min_heap_get(heap, smallest));
      idx = smallest;
    } else {
      break;
    }
  }
}

bool min_heap_push(MinHeap *heap, const void *element) {
  if (heap->size >= heap->capacity) {
    return false;
  }
  heap->size += 1;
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
