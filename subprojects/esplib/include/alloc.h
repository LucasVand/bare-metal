#pragma once

// Fixed size block allocator

#include <stdbool.h>
#include <stddef.h>

typedef struct {
  union {
    void *next;
    void *buf;
  };
} FixedBlockAllocation;

typedef struct {
  FixedBlockAllocation *free_list;
  size_t block_size;
  void *buf;
  size_t buf_size;
  size_t size;
} FixedBlockAllocator;

size_t fb_new(FixedBlockAllocator *allocator, void *backing,
              size_t backing_size, size_t block_size);

void *fb_alloc(FixedBlockAllocator *allocator);
void fb_free(FixedBlockAllocator *allocator, void *allocation);
size_t fb_size(FixedBlockAllocator *allocator);
size_t fb_capacity(FixedBlockAllocator *allocator);

// Fit first allocator

typedef struct FitFirstAllocation {
  struct FitFirstAllocation *next;
  size_t size;
} FitFirstAllocation;

typedef struct {
  size_t size;
  FitFirstAllocation *head;
  void *backing;
} FitFirstAllocator;

bool ff_new(FitFirstAllocator *allocator, void *backing, size_t backing_size);

bool ff_free(FitFirstAllocator *allocator, void *ptr);
void *ff_alloc(FitFirstAllocator *allocator, size_t size);

// Global heap
void heap_start();

void *heap_alloc(size_t size);

bool heap_free(void *ptr);
