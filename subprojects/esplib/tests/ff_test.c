#include "alloc.h"
#include "unity.h"
#include <stdint.h>

void test_ff_alloc(void) {
  _Alignas(8) uint8_t backing[96];
  size_t header_size = (sizeof(FitFirstAllocation) + 7) & ~(size_t)7;

  FitFirstAllocator alloc;
  TEST_ASSERT_TRUE(ff_new(&alloc, backing, sizeof(backing)));

  void *ptr = ff_alloc(&alloc, 1);
  void *ptr2 = ff_alloc(&alloc, 10);
  TEST_ASSERT_EQUAL_PTR(backing + header_size, ptr);
  TEST_ASSERT_EQUAL_PTR(backing + 2 * header_size + 8, ptr2);

  void *ptr3 = ff_alloc(&alloc, 90);
  TEST_ASSERT_NULL(ptr3);

  ff_free(&alloc, ptr);
  ff_free(&alloc, ptr2);

  TEST_ASSERT_EQUAL_PTR(backing + header_size,
                        ff_alloc(&alloc, sizeof(backing) - header_size));
}

void test_ff_rounds_payloads_and_coalesces_aligned_blocks(void) {
  _Alignas(16) uint8_t backing[128];
  FitFirstAllocator alloc;
  TEST_ASSERT_TRUE(ff_new_aligned(&alloc, backing, sizeof(backing), 16));

  void *first = ff_alloc(&alloc, 1);
  void *middle = ff_alloc(&alloc, 17);
  void *last = ff_alloc(&alloc, 1);
  TEST_ASSERT_EQUAL_PTR(backing + 16, first);
  TEST_ASSERT_EQUAL_PTR(backing + 48, middle);
  TEST_ASSERT_EQUAL_PTR(backing + 96, last);
  TEST_ASSERT_NULL(ff_alloc(&alloc, 1));

  TEST_ASSERT_TRUE(ff_free(&alloc, first));
  TEST_ASSERT_TRUE(ff_free(&alloc, last));
  TEST_ASSERT_TRUE(ff_free(&alloc, middle));
  TEST_ASSERT_EQUAL_PTR(first, ff_alloc(&alloc, sizeof(backing) - 16));
}

void test_ff_trims_unaligned_backing_and_pads_the_header(void) {
  _Alignas(32) uint8_t backing[128];
  FitFirstAllocator alloc;

  TEST_ASSERT_TRUE(ff_new_aligned(&alloc, backing + 1, sizeof(backing) - 2, 32));
  void *block = ff_alloc(&alloc, 1);
  TEST_ASSERT_EQUAL_PTR(backing + 64, block);
  TEST_ASSERT_NULL(ff_alloc(&alloc, 1));

  TEST_ASSERT_TRUE(ff_free(&alloc, block));
  TEST_ASSERT_NULL(ff_alloc(&alloc, 33));
  TEST_ASSERT_EQUAL_PTR(block, ff_alloc(&alloc, 32));
}

void test_ff_rejects_invalid_alignment_and_oversized_requests(void) {
  _Alignas(16) uint8_t backing[64];
  FitFirstAllocator alloc;

  TEST_ASSERT_FALSE(ff_new_aligned(&alloc, backing, sizeof(backing), 0));
  TEST_ASSERT_FALSE(ff_new_aligned(&alloc, backing, sizeof(backing), 3));
  TEST_ASSERT_FALSE(ff_new_aligned(&alloc, backing, 31, 16));
  TEST_ASSERT_TRUE(ff_new_aligned(&alloc, backing, sizeof(backing), 16));
  TEST_ASSERT_NULL(ff_alloc(&alloc, SIZE_MAX));
  TEST_ASSERT_EQUAL_PTR(backing + 16, ff_alloc(&alloc, 1));
}
