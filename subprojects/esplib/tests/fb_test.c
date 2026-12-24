

#include "alloc.h"
#include "unity.h"
#include <stdint.h>
#include <stdio.h>
void test_fixed_block_allocator() {
  _Alignas(FixedBlockAllocation) uint8_t backing[101] = {0xA5};
  const size_t alignment = _Alignof(FixedBlockAllocation);
  const size_t stride = (10 + alignment - 1) / alignment * alignment;
  const size_t expected = (sizeof(backing) - alignment) / stride;

  FixedBlockAllocator fb;
  size_t cap = fb_new(&fb, backing + 1, sizeof(backing) - 1, 10);
  TEST_ASSERT_EQUAL_size_t(expected, cap);
  TEST_ASSERT_EQUAL_HEX8(0xA5, backing[0]);

  TEST_ASSERT_EQUAL_size_t(expected, fb_capacity(&fb));
  TEST_ASSERT_EQUAL(0, fb_size(&fb));

  void *al = NULL;
  for (size_t i = 0; i < cap; i++) {
    al = fb_alloc(&fb);
    TEST_ASSERT_EQUAL_PTR(backing + alignment + i * stride, al);
  }

  uint32_t *n = fb_alloc(&fb);
  TEST_ASSERT_NULL(n);

  TEST_ASSERT_TRUE(fb_free(&fb, al));
  TEST_ASSERT_EQUAL_PTR(al, fb_alloc(&fb));
}

void test_fixed_block_allocator_leaves_trailing_bytes_unused(void) {
  _Alignas(FixedBlockAllocation) uint8_t backing[17] = {[16] = 0xA5};
  FixedBlockAllocator fb;

  TEST_ASSERT_EQUAL_size_t(1, fb_new(&fb, backing, sizeof(backing), 16));
  TEST_ASSERT_EQUAL_size_t(1, fb_capacity(&fb));
  TEST_ASSERT_EQUAL_PTR(backing, fb_alloc(&fb));
  TEST_ASSERT_NULL(fb_alloc(&fb));
  TEST_ASSERT_EQUAL_HEX8(0xA5, backing[16]);
}

void test_fixed_block_allocator_with_no_complete_blocks(void) {
  _Alignas(FixedBlockAllocation) uint8_t backing[15] = {0xA5};
  FixedBlockAllocator fb;

  TEST_ASSERT_EQUAL_size_t(0, fb_new(&fb, backing, sizeof(backing), 16));
  TEST_ASSERT_EQUAL_size_t(0, fb_capacity(&fb));
  TEST_ASSERT_NULL(fb_alloc(&fb));
  TEST_ASSERT_EQUAL_HEX8(0xA5, backing[0]);

  TEST_ASSERT_EQUAL_size_t(0, fb_new(&fb, backing, 0, 16));
  TEST_ASSERT_EQUAL_size_t(0, fb_capacity(&fb));
  TEST_ASSERT_NULL(fb_alloc(&fb));
}
