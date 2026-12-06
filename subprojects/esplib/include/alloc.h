#pragma once

#include <stdbool.h>
#include <stddef.h>

// Allocator abstraction
typedef struct {
  void *ctx;

  void *(*alloc)(void *ctx, size_t size);
  bool (*free)(void *ctx, void *ptr);
} Allocator;

extern const Allocator HEAP_ALLOCATOR;

#define DEFINE_TO_ALLOCATOR(Name, Type, Alloc, Free)                           \
  static inline void *Name##_alloc_wrapper(void *ctx, size_t size) {           \
    return Alloc((Type *)ctx, size);                                           \
  }                                                                            \
                                                                               \
  static inline bool Name##_free_wrapper(void *ctx, void *ptr) {               \
    return Free((Type *)ctx, ptr);                                             \
  }                                                                            \
                                                                               \
  Allocator Name##_to_allocator(Type *ctx) {                                   \
    return (Allocator){.ctx = ctx,                                             \
                       .alloc = Name##_alloc_wrapper,                          \
                       .free = Name##_free_wrapper};                           \
  }

// Fixed size block allocator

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
bool fb_free(FixedBlockAllocator *allocator, void *allocation);
size_t fb_size(FixedBlockAllocator *allocator);
size_t fb_capacity(FixedBlockAllocator *allocator);
Allocator fb_to_allocator(FixedBlockAllocator *allocator);

// Fit first allocator

typedef struct FitFirstAllocation {
  struct FitFirstAllocation *next;
  size_t size;
} FitFirstAllocation;

typedef struct {
  size_t size;
  FitFirstAllocation *head;
  void *backing;
  size_t alignment;
} FitFirstAllocator;

bool ff_new(FitFirstAllocator *allocator, void *backing, size_t backing_size);

bool ff_new_aligned(FitFirstAllocator *allocator, void *backing,
                    size_t backing_size, size_t alignment);

bool ff_free(FitFirstAllocator *allocator, void *ptr);
void *ff_alloc(FitFirstAllocator *allocator, size_t size);
Allocator ff_to_allocator(FitFirstAllocator *allocator);

// Fixed-capacity arena. Reset invalidates every allocation in the arena.
typedef struct {
  unsigned char *backing;
  size_t capacity;
  size_t used;
  void *allocation;
  const Allocator *allocator;
} ArenaAllocator;

bool arena_new(ArenaAllocator *arena, void *backing, size_t backing_size);

bool arena_new_dynamic(ArenaAllocator *arena, size_t capacity);
bool arena_new_dynamic_allocator(ArenaAllocator *arena, size_t capacity,
                                 const Allocator *allocator);

void *arena_alloc(ArenaAllocator *arena, size_t size);
void arena_reset(ArenaAllocator *arena);
bool arena_destroy(ArenaAllocator *arena);

Allocator arena_to_allocator(ArenaAllocator *arena);

// Global heap
void heap_start();

void *heap_alloc(size_t size);

bool heap_free(void *ptr);
