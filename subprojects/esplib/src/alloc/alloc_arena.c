#include "alloc.h"
#include <stdint.h>

static size_t arena_alignment_padding(const void *ptr) {
  const size_t alignment = _Alignof(max_align_t);
  return (alignment - (uintptr_t)ptr % alignment) % alignment;
}

bool arena_new(ArenaAllocator *arena, void *backing, size_t backing_size) {
  if (!arena || !backing) {
    return false;
  }
  size_t padding = arena_alignment_padding(backing);
  if (backing_size <= padding) {
    return false;
  }

  *arena = (ArenaAllocator){.backing = (unsigned char *)backing + padding,
                            .capacity = backing_size - padding};
  return true;
}

void *arena_alloc(ArenaAllocator *arena, size_t size) {
  if (!arena || !arena->backing || !size) {
    return NULL;
  }

  unsigned char *next = arena->backing + arena->used;
  size_t padding = arena_alignment_padding(next);
  size_t remaining = arena->capacity - arena->used;
  if (padding > remaining || size > remaining - padding) {
    return NULL;
  }

  arena->used += padding + size;
  return next + padding;
}

void arena_reset(ArenaAllocator *arena) {
  if (arena) {
    arena->used = 0;
  }
}

static bool arena_free(ArenaAllocator *arena, void *ptr) {
  (void)arena;
  (void)ptr;
  return false;
}

DEFINE_TO_ALLOCATOR(arena, ArenaAllocator, arena_alloc, arena_free)
