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
  TEST_ASSERT_EQUAL_UINT8(42, backing[ALIGNMENT]);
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
