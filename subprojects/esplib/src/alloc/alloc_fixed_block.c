#include "alloc.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

size_t fb_size(FixedBlockAllocator *allocator) { return allocator->size; }
size_t fb_capacity(FixedBlockAllocator *allocator) {
  return allocator->buf_size / allocator->block_size;
}

size_t fb_new(FixedBlockAllocator *allocator, void *buf, size_t buf_size,
              size_t block_size) {
  if (!allocator || !buf || block_size < sizeof(FixedBlockAllocation)) {
    return 0;
  }
  size_t count = buf_size / block_size;
  uint8_t *backing = buf;
  FixedBlockAllocation *head = NULL;
  for (size_t i = count; i > 0; --i) {
    FixedBlockAllocation *block =
        (FixedBlockAllocation *)(backing + (i - 1) * block_size);
    block->next = head;
    head = block;
  }

  *allocator = (FixedBlockAllocator){
      .free_list = head,
      .block_size = block_size,
      .buf = buf,
      .buf_size = buf_size,
  };
  return count;
}

void *fb_alloc(FixedBlockAllocator *allocator) {
  if (!allocator || !allocator->free_list) {
    return NULL;
  }
  FixedBlockAllocation *a = allocator->free_list;
  allocator->free_list = allocator->free_list->next;
  allocator->size += 1;
  return a;
}

bool fb_free(FixedBlockAllocator *allocator, void *allocation) {
  if (!allocator || !allocation) {
    return false;
  }

  FixedBlockAllocation *a = allocation;
  a->next = allocator->free_list;

  allocator->free_list = a;
  allocator->size -= 1;
  return true;
}
void *fb_alloc_wrapper_helper(FixedBlockAllocator *allocator, size_t __size) {
  return fb_alloc(allocator);
}

DEFINE_TO_ALLOCATOR(fb, FixedBlockAllocator, fb_alloc_wrapper_helper, fb_free)
