#include "alloc.h"
#include "unity.h"
#include <stdint.h>

void test_arena_aligns_allocations_and_reuses_storage_on_reset(void) {
  enum { ALIGNMENT = _Alignof(max_align_t) };
  _Alignas(max_align_t) unsigned char backing[3 * ALIGNMENT];
  ArenaAllocator arena;
  TEST_ASSERT_TRUE(arena_new(&arena, backing + 1, sizeof(backing) - 1));

  Allocator allocator = arena_to_allocator(&arena);
  unsigned char *first = allocator.alloc(allocator.ctx, 1);
  TEST_ASSERT_EQUAL_PTR(backing + ALIGNMENT, first);
  *first = 42;
  TEST_ASSERT_FALSE(allocator.free(allocator.ctx, first));

  unsigned char *second = arena_alloc(&arena, 1);
  TEST_ASSERT_EQUAL_PTR(backing + 2 * ALIGNMENT, second);
  *second = 11;
  TEST_ASSERT_EQUAL_UINT8(42, *first);

  arena_reset(&arena);
  TEST_ASSERT_EQUAL_PTR(first, arena_alloc(&arena, 1));
  TEST_ASSERT_TRUE(arena_destroy(&arena));
  TEST_ASSERT_EQUAL_UINT8(42, backing[ALIGNMENT]);
  TEST_ASSERT_NULL(arena_alloc(&arena, 1));
}

void test_arena_failed_allocation_leaves_remaining_space_available(void) {
  enum { ALIGNMENT = _Alignof(max_align_t) };
  _Alignas(max_align_t) unsigned char backing[2 * ALIGNMENT];
  ArenaAllocator arena;
  TEST_ASSERT_FALSE(arena_new(&arena, backing, 0));
  TEST_ASSERT_TRUE(arena_new(&arena, backing, sizeof(backing)));
  TEST_ASSERT_NULL(arena_alloc(&arena, 0));
  TEST_ASSERT_EQUAL_PTR(backing, arena_alloc(&arena, 1));

  TEST_ASSERT_NULL(arena_alloc(&arena, SIZE_MAX));
  TEST_ASSERT_NULL(arena_alloc(&arena, ALIGNMENT + 1));
  TEST_ASSERT_EQUAL_PTR(backing + ALIGNMENT, arena_alloc(&arena, ALIGNMENT));
  TEST_ASSERT_NULL(arena_alloc(&arena, 1));
}

void test_arena_heap_backing_has_fixed_capacity(void) {
  ArenaAllocator arena = {0};
  TEST_ASSERT_FALSE(arena_new_dynamic(&arena, SIZE_MAX));
  TEST_ASSERT_TRUE(arena_new_dynamic(&arena, 23));
  void *first = arena_alloc(&arena, 23);
  TEST_ASSERT_NOT_NULL(first);
  TEST_ASSERT_EQUAL_size_t(0, (uintptr_t)first % _Alignof(max_align_t));
  TEST_ASSERT_NULL(arena_alloc(&arena, 1));

  arena_reset(&arena);
  TEST_ASSERT_EQUAL_PTR(first, arena_alloc(&arena, 23));
  TEST_ASSERT_TRUE(arena_destroy(&arena));
  TEST_ASSERT_NULL(arena_alloc(&arena, 1));
  TEST_ASSERT_TRUE(arena_destroy(&arena));
}

typedef struct {
  _Alignas(max_align_t) unsigned char buffer[3 * _Alignof(max_align_t)];
  bool reject_allocation;
  bool reject_release;
  bool released;
} TestArenaAllocator;

static void *test_arena_alloc(void *ctx, size_t size) {
  TestArenaAllocator *allocator = ctx;
  if (allocator->reject_allocation || size > sizeof(allocator->buffer) - 1) {
    return NULL;
  }
  return allocator->buffer + 1;
}

static bool test_arena_free(void *ctx, void *ptr) {
  TestArenaAllocator *allocator = ctx;
  if (allocator->reject_release || ptr != allocator->buffer + 1) {
    return false;
  }
  allocator->released = true;
  return true;
}

void test_arena_releases_original_heap_pointer_and_can_retry(void) {
  TestArenaAllocator state = {.reject_allocation = true, .reject_release = true};
  const Allocator allocator = {
      .ctx = &state,
      .alloc = test_arena_alloc,
      .free = test_arena_free,
  };
  const size_t capacity = 2 * _Alignof(max_align_t);
  ArenaAllocator arena = {0};
  TEST_ASSERT_FALSE(arena_new_dynamic_allocator(&arena, capacity, &allocator));
  TEST_ASSERT_NULL(arena_alloc(&arena, 1));

  state.reject_allocation = false;
  TEST_ASSERT_TRUE(arena_new_dynamic_allocator(&arena, capacity, &allocator));
  void *first = arena_alloc(&arena, capacity);
  TEST_ASSERT_EQUAL_PTR(state.buffer + _Alignof(max_align_t), first);
  TEST_ASSERT_FALSE(arena_destroy(&arena));
  TEST_ASSERT_FALSE(state.released);
  TEST_ASSERT_NULL(arena_alloc(&arena, 1));

  arena_reset(&arena);
  TEST_ASSERT_EQUAL_PTR(first, arena_alloc(&arena, capacity));
  state.reject_release = false;
  TEST_ASSERT_TRUE(arena_destroy(&arena));
  TEST_ASSERT_TRUE(state.released);
}
