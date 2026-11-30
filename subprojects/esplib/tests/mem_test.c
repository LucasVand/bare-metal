#include "mem.h"
#include "unity.h"
#include <stdint.h>

void test_memset_fills_only_the_requested_bytes(void) {
  uint8_t buffer[] = {0x11, 0, 0, 0, 0x22};
  const uint8_t expected[] = {0x11, 0xAB, 0xAB, 0xAB, 0x22};

  TEST_ASSERT_EQUAL_PTR(buffer + 1, memset(buffer + 1, 0x1AB, 3));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, buffer, sizeof(buffer));
}

void test_memset_with_zero_count_leaves_buffer_unchanged(void) {
  uint8_t buffer[] = {0x11, 0x22, 0x33};
  const uint8_t expected[] = {0x11, 0x22, 0x33};

  TEST_ASSERT_EQUAL_PTR(buffer + 1, memset(buffer + 1, 0, 0));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, buffer, sizeof(buffer));
}

void test_memcpy_copies_binary_data_between_separate_buffers(void) {
  const uint8_t source[] = {0x11, 0, 0x80, 0xFF, 0x22};
  uint8_t destination[] = {0x33, 1, 2, 3, 0x44};
  const uint8_t expected[] = {0x33, 0, 0x80, 0xFF, 0x44};

  TEST_ASSERT_EQUAL_PTR(destination + 1, memcpy(destination + 1, source + 1, 3));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, destination, sizeof(destination));
}

void test_memcpy_with_zero_count_leaves_destination_unchanged(void) {
  const uint8_t source[] = {1, 2, 3};
  uint8_t destination[] = {4, 5, 6};
  const uint8_t expected[] = {4, 5, 6};

  TEST_ASSERT_EQUAL_PTR(destination, memcpy(destination, source, 0));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, destination, sizeof(destination));
}

void test_memmove_handles_overlap_with_destination_after_source(void) {
  uint8_t buffer[] = {1, 2, 3, 4, 5, 6};
  const uint8_t expected[] = {1, 1, 2, 3, 4, 6};

  TEST_ASSERT_EQUAL_PTR(buffer + 1, memmove(buffer + 1, buffer, 4));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, buffer, sizeof(buffer));
}

void test_memmove_handles_overlap_with_destination_before_source(void) {
  uint8_t buffer[] = {1, 2, 3, 4, 5, 6};
  const uint8_t expected[] = {2, 3, 4, 5, 5, 6};

  TEST_ASSERT_EQUAL_PTR(buffer, memmove(buffer, buffer + 1, 4));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, buffer, sizeof(buffer));
}

void test_memmove_copies_between_separate_buffers(void) {
  const uint8_t source[] = {0, 0x80, 0xFF};
  uint8_t destination[] = {1, 2, 3, 0x11};
  const uint8_t expected[] = {0, 0x80, 0xFF, 0x11};

  TEST_ASSERT_EQUAL_PTR(destination, memmove(destination, source, sizeof(source)));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, destination, sizeof(destination));
}

void test_memmove_handles_identical_pointers_and_zero_count(void) {
  uint8_t buffer[] = {1, 2, 3, 4};
  const uint8_t expected[] = {1, 2, 3, 4};

  TEST_ASSERT_EQUAL_PTR(buffer, memmove(buffer, buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, buffer, sizeof(buffer));
  TEST_ASSERT_EQUAL_PTR(buffer + 1, memmove(buffer + 1, buffer, 0));
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, buffer, sizeof(buffer));
}

void test_memcmp_returns_zero_for_equal_buffers(void) {
  const uint8_t lhs[] = {0xAB, 0, 0xFF};
  const uint8_t rhs[] = {0xAB, 0, 0xFF};

  TEST_ASSERT_EQUAL_INT(0, memcmp(lhs, rhs, sizeof(lhs)));
}

void test_memcmp_orders_by_the_first_different_unsigned_byte(void) {
  const uint8_t lower[] = {0, 0x7F, 0xFF};
  const uint8_t higher[] = {0, 0x80, 0};

  TEST_ASSERT_TRUE(memcmp(lower, higher, sizeof(lower)) < 0);
  TEST_ASSERT_TRUE(memcmp(higher, lower, sizeof(higher)) > 0);
}

void test_memcmp_compares_only_the_requested_bytes(void) {
  const uint8_t lhs[] = {1, 2, 3};
  const uint8_t rhs[] = {1, 2, 4};

  TEST_ASSERT_EQUAL_INT(0, memcmp(lhs, rhs, 2));
  TEST_ASSERT_EQUAL_INT(0, memcmp(lhs + 2, rhs + 2, 0));
}
