#include "alloc.h"
#include <stddef.h>
#include <stdint.h>

static size_t alignment_padding(size_t value, size_t alignment) {
  size_t mask = alignment - 1;
  return (alignment - (value & mask)) & mask;
}

static size_t aligned_header_size(size_t alignment) {
  size_t size = sizeof(FitFirstAllocation);
  return size + alignment_padding(size, alignment);
}

static unsigned char *allocation_data(FitFirstAllocation *block,
                                      size_t header_size) {
  return (unsigned char *)block + header_size;
}

bool ff_new(FitFirstAllocator *allocator, void *backing, size_t backing_size) {
  return ff_new_aligned(allocator, backing, backing_size, 8);
}

bool ff_new_aligned(FitFirstAllocator *allocator, void *backing,
                    size_t backing_size, size_t alignment) {
  if (!allocator || !backing || alignment < _Alignof(FitFirstAllocation) ||
      (alignment & (alignment - 1)) != 0) {
    return false;
  }

  size_t padding = alignment_padding((uintptr_t)backing, alignment);
  if (padding > backing_size) {
    return false;
  }

  // Trim both ends so every block spans a whole number of alignment units.
  size_t size = (backing_size - padding) & ~(alignment - 1);
  size_t header_size = aligned_header_size(alignment);
  if (size < header_size || size - header_size < alignment) {
    return false;
  }

  FitFirstAllocation *head =
      (FitFirstAllocation *)((unsigned char *)backing + padding);
  *head = (FitFirstAllocation){.size = size - header_size};
  *allocator = (FitFirstAllocator){
      .size = size,
      .head = head,
      .backing = head,
      .alignment = alignment,
  };
  return true;
}

void *ff_alloc(FitFirstAllocator *allocator, size_t size) {
  if (!allocator || !allocator->head || size == 0 || size >= allocator->size) {
    return NULL;
  }

  // The arena size is a multiple of alignment, so rounding up stays in range.
  size += alignment_padding(size, allocator->alignment);
  size_t header_size = aligned_header_size(allocator->alignment);

  for (FitFirstAllocation **link = &allocator->head; *link;
       link = &(*link)->next) {
    FitFirstAllocation *block = *link;
    if (block->size < size) {
      continue;
    }

    unsigned char *data = allocation_data(block, header_size);
    size_t remaining = block->size - size;
    FitFirstAllocation *next = block->next;
    // A remainder larger than the header has at least one payload unit.
    if (remaining > header_size) {
      FitFirstAllocation *tail = (FitFirstAllocation *)(data + size);
      *tail = (FitFirstAllocation){
          .next = next,
          .size = remaining - header_size,
      };
      block->size = size;
      next = tail;
    }

    *link = next;
    block->next = NULL;
    return data;
  }
  return NULL;
}

static void merge_next(FitFirstAllocation *block, size_t header_size) {
  FitFirstAllocation *next = block->next;
  if (next && allocation_data(block, header_size) + block->size ==
                  (unsigned char *)next) {
    block->size += header_size + next->size;
    block->next = next->next;
  }
}

bool ff_free(FitFirstAllocator *allocator, void *ptr) {
  if (!allocator || !allocator->backing || !ptr) {
    return false;
  }

  size_t header_size = aligned_header_size(allocator->alignment);
  uintptr_t address = (uintptr_t)ptr;
  uintptr_t start = (uintptr_t)allocator->backing;
  if (address < start || address - start < header_size ||
      address - start >= allocator->size || address % allocator->alignment) {
    return false;
  }

  FitFirstAllocation *freed =
      (FitFirstAllocation *)((unsigned char *)ptr - header_size);
  FitFirstAllocation *previous = NULL;
  FitFirstAllocation **link = &allocator->head;
  while (*link && (uintptr_t)*link < (uintptr_t)freed) {
    previous = *link;
    link = &previous->next;
  }

  freed->next = *link;
  *link = freed;
  merge_next(freed, header_size);
  if (previous) {
    merge_next(previous, header_size);
  }
  return true;
}

DEFINE_TO_ALLOCATOR(ff, FitFirstAllocator, ff_alloc, ff_free)
