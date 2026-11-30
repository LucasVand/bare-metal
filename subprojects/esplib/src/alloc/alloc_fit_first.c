
#include "alloc.h"
#include <stddef.h>
#include <stdint.h>

inline static bool can_fit_exact(FitFirstAllocation *allocation, size_t size,
                                 size_t padding) {
  return allocation->size >= size &&
         allocation->size - size <= sizeof(FitFirstAllocation) + padding;
}
inline static bool can_fit(FitFirstAllocation *allocation, size_t size,
                           size_t padding) {
  return allocation->size >= size &&
         allocation->size - size > sizeof(FitFirstAllocation) + padding;
}
inline static size_t split_allocation_size(FitFirstAllocation *allocation,
                                           size_t size) {
  return allocation->size - size - sizeof(FitFirstAllocation);
}
inline static void *allocation_data(FitFirstAllocation *allocation) {
  return (void *)((uintptr_t)allocation) + sizeof(FitFirstAllocation);
}
inline static FitFirstAllocation *data_allocation(void *ptr) {
  return (FitFirstAllocation *)((uintptr_t)ptr - sizeof(FitFirstAllocation));
}
inline static uintptr_t allocation_data_end(FitFirstAllocation *allocation) {
  return (uintptr_t)allocation_data(allocation) + allocation->size;
}
inline static size_t merged_allocation_size(FitFirstAllocation *allocation,
                                            FitFirstAllocation *to_merge) {
  return allocation->size + to_merge->size + sizeof(FitFirstAllocation);
}

static void insert_merge_allocation(FitFirstAllocation *allocation,
                                    FitFirstAllocation *freed) {

  FitFirstAllocation *cur;
  if (allocation_data_end(allocation) == (uintptr_t)freed) {
    allocation->size = merged_allocation_size(allocation, freed);
    cur = allocation;
  } else {
    freed->next = allocation->next;
    allocation->next = freed;
    cur = freed;
  }

  FitFirstAllocation *next = cur->next;
  if (!next) {
    return;
  }
  if (allocation_data_end(cur) == (uintptr_t)next) {
    cur->size = merged_allocation_size(cur, next);
    cur->next = next->next;
    return;
  }
}

static FitFirstAllocation *split_allocation(FitFirstAllocation *allocation,
                                            FitFirstAllocation *prev,
                                            size_t size) {
  FitFirstAllocation *new_alloc = allocation_data(allocation) + size;

  new_alloc->size = split_allocation_size(allocation, size);

  allocation->size = size;

  FitFirstAllocation *next = allocation->next;

  if (prev) {
    prev->next = new_alloc;
  }
  new_alloc->next = next;

  return new_alloc;
}

bool ff_new(FitFirstAllocator *allocator, void *backing, size_t backing_size) {
  if (!allocator || !backing || !backing_size ||
      backing_size < sizeof(FitFirstAllocation)) {
    return false;
  }
  allocator->size = backing_size;
  allocator->backing = backing;

  uintptr_t raw_ptr = (uintptr_t)backing;

  FitFirstAllocation *head = (FitFirstAllocation *)raw_ptr;

  head->next = NULL;
  head->size = backing_size - sizeof(FitFirstAllocation);

  allocator->head = head;

  return true;
}

void *ff_alloc(FitFirstAllocator *allocator, size_t size) {
  if (!allocator || allocator->head == NULL || size == 0 ||
      size >= allocator->size) {
    return NULL;
  }

  // A split places the next block's header after the allocated bytes.
  size_t alignment = _Alignof(FitFirstAllocation);
  size_t padding = (alignment - size % alignment) % alignment;
  FitFirstAllocation *cur = allocator->head;
  if (can_fit_exact(cur, size, padding)) {
    allocator->head = cur->next;
    cur->next = NULL;
    return allocation_data(cur);
  }

  if (can_fit(cur, size, padding)) {
    FitFirstAllocation *new_alloc = split_allocation(cur, NULL, size + padding);
    allocator->head = new_alloc;
    cur->next = NULL;
    return allocation_data(cur);
  }

  FitFirstAllocation *prev = cur;
  cur = cur->next;
  while (cur != NULL) {
    if (can_fit_exact(cur, size, padding)) {
      prev->next = cur->next;
      cur->next = NULL;
      return allocation_data(cur);
    }
    if (can_fit(cur, size, padding)) {
      split_allocation(cur, prev, size + padding);
      cur->next = NULL;
      return allocation_data(cur);
    }

    prev = cur;
    cur = cur->next;
  }
  return NULL;
}
bool ff_free(FitFirstAllocator *allocator, void *ptr) {
  uintptr_t raw_ptr = (uintptr_t)ptr;
  if (!allocator || !ptr ||
      raw_ptr < (uintptr_t)allocator->backing + sizeof(FitFirstAllocation) ||
      raw_ptr >= (uintptr_t)allocator->backing + allocator->size) {
    return false;
  }
  FitFirstAllocation *freed = data_allocation(ptr);
  uintptr_t raw_freed = (uintptr_t)freed;
  if (!allocator->head) {
    allocator->head = freed;
    allocator->head->next = NULL;
    return true;
  }

  FitFirstAllocation *cur = allocator->head;

  if (raw_freed < (uintptr_t)cur) {
    // insert it so that it can be merged in the function
    freed->next = cur->next;
    insert_merge_allocation(freed, cur);
    allocator->head = freed;
    return true;
  }

  FitFirstAllocation *prev = cur;
  cur = cur->next;
  while (cur != NULL && raw_freed > (uintptr_t)cur) {
    prev = cur;
    cur = cur->next;
  }
  insert_merge_allocation(prev, freed);

  return true;
}
DEFINE_TO_ALLOCATOR(ff, FitFirstAllocator, ff_alloc, ff_free)
