#include "alloc.h"
#include "unity.h"
#include <stdint.h>

void test_ff_alloc() {
  uint8_t backing[100];

  FitFirstAllocator alloc;
  ff_new(&alloc, backing, 100);

  void *ptr = ff_alloc(&alloc, 10);
  void *ptr2 = ff_alloc(&alloc, 10);
  TEST_ASSERT_NOT_NULL(ptr);
  TEST_ASSERT_NOT_NULL(ptr2);

  void *ptr3 = ff_alloc(&alloc, 90);
  TEST_ASSERT_NULL(ptr3);

  ff_free(&alloc, ptr);
  ff_free(&alloc, ptr2);

  void *ptr4 = ff_alloc(&alloc, 100 - sizeof(FitFirstAllocation) * 2);
  TEST_ASSERT_NOT_NULL(ptr4);
}
