#include "collections.h"
#include "unity.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void test_ring_buffer(void) {
  uint32_t backing[10];
  RingBuffer rb;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing), sizeof(backing[0])));

  TEST_ASSERT_EQUAL(0, ring_buffer_size(&rb));
  TEST_ASSERT_EQUAL(10, ring_buffer_capacity(&rb));
  TEST_ASSERT_TRUE(ring_buffer_empty(&rb));
  TEST_ASSERT_FALSE(ring_buffer_full(&rb));

  uint32_t number = 100;
  ring_buffer_push(&rb, &number);
  TEST_ASSERT_EQUAL(1, ring_buffer_size(&rb));
  number = 80;
  ring_buffer_push(&rb, &number);
  number = 50;
  ring_buffer_push(&rb, &number);
  TEST_ASSERT_EQUAL(3, ring_buffer_size(&rb));

  uint32_t out;
  ring_buffer_pop(&rb, &out);
  TEST_ASSERT_EQUAL(100, out);
  ring_buffer_pop(&rb, &out);
  TEST_ASSERT_EQUAL(80, out);
  TEST_ASSERT_EQUAL(1, ring_buffer_size(&rb));

  ring_buffer_clear(&rb);
  TEST_ASSERT_EQUAL(0, ring_buffer_size(&rb));
  TEST_ASSERT_TRUE(ring_buffer_empty(&rb));
}

void test_ring_buffer_wraparound(void) {
  uint32_t backing[4];
  RingBuffer rb;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing), sizeof(uint32_t)));

  for (uint32_t value = 0; value < 4; ++value) {
    TEST_ASSERT_TRUE(ring_buffer_push(&rb, &value));
  }
  TEST_ASSERT_TRUE(ring_buffer_full(&rb));
  TEST_ASSERT_FALSE(ring_buffer_push(&rb, &(uint32_t){99}));

  uint32_t out;
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(0, out);
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(1, out);

  uint32_t value = 4;
  TEST_ASSERT_TRUE(ring_buffer_push(&rb, &value));
  value = 5;
  TEST_ASSERT_TRUE(ring_buffer_push(&rb, &value));

  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(2, out);
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(3, out);
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(4, out);
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(5, out);
  TEST_ASSERT_TRUE(ring_buffer_empty(&rb));
}

void test_ring_buffer_overwrite(void) {
  uint32_t backing[3];
  RingBuffer rb;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing), sizeof(uint32_t)));

  for (uint32_t value = 0; value < 3; ++value) {
    TEST_ASSERT_TRUE(ring_buffer_push(&rb, &value));
  }

  uint32_t value = 3;
  TEST_ASSERT_TRUE(ring_buffer_overwrite(&rb, &value));
  TEST_ASSERT_EQUAL(3, ring_buffer_size(&rb));

  uint32_t out;
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(1, out);
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(2, out);
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(3, out);
}

void test_ring_buffer_peek(void) {
  uint32_t backing[4];
  RingBuffer rb;
  uint32_t out;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing), sizeof(uint32_t)));
  TEST_ASSERT_FALSE(ring_buffer_peek(&rb, &out));

  uint32_t value = 42;
  TEST_ASSERT_TRUE(ring_buffer_push(&rb, &value));
  TEST_ASSERT_TRUE(ring_buffer_peek(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(42, out);
  TEST_ASSERT_EQUAL(1, ring_buffer_size(&rb));
}

void test_ring_buffer_bytes(void) {
  uint8_t backing[8];
  RingBuffer rb;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing), 1));

  const uint8_t input[] = {1, 2, 3, 4, 5, 6, 7, 8};
  TEST_ASSERT_EQUAL(8, ring_buffer_byte_write(&rb, input, sizeof(input)));
  TEST_ASSERT_TRUE(ring_buffer_full(&rb));
  TEST_ASSERT_EQUAL(0, ring_buffer_byte_write(&rb, &(uint8_t){9}, 1));

  const uint8_t more[] = {9, 10, 11, 12};
  TEST_ASSERT_EQUAL(4, ring_buffer_byte_overwrite(&rb, more, sizeof(more)));
  TEST_ASSERT_EQUAL(8, ring_buffer_size(&rb));

  uint8_t out[8];
  TEST_ASSERT_EQUAL(8, ring_buffer_byte_read(&rb, out, sizeof(out)));
  TEST_ASSERT_EQUAL_UINT8(5, out[0]);
  TEST_ASSERT_EQUAL_UINT8(6, out[1]);
  TEST_ASSERT_EQUAL_UINT8(7, out[2]);
  TEST_ASSERT_EQUAL_UINT8(8, out[3]);
  TEST_ASSERT_EQUAL_UINT8(9, out[4]);
  TEST_ASSERT_EQUAL_UINT8(10, out[5]);
  TEST_ASSERT_EQUAL_UINT8(11, out[6]);
  TEST_ASSERT_EQUAL_UINT8(12, out[7]);
  TEST_ASSERT_TRUE(ring_buffer_empty(&rb));
}

void test_ring_buffer_pop_discard(void) {
  uint32_t backing[2];
  RingBuffer rb;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing),
                                   sizeof(backing[0])));
  TEST_ASSERT_FALSE(ring_buffer_pop(&rb, NULL));

  uint32_t first = 11;
  uint32_t second = 22;
  TEST_ASSERT_TRUE(ring_buffer_push(&rb, &first));
  TEST_ASSERT_TRUE(ring_buffer_push(&rb, &second));

  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, NULL));
  TEST_ASSERT_EQUAL(1, ring_buffer_size(&rb));

  uint32_t out = 0;
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_UINT32(22, out);
  TEST_ASSERT_TRUE(ring_buffer_empty(&rb));
}

void test_ring_buffer_byte_discard(void) {
  uint8_t backing[4];
  RingBuffer rb;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing), 1));
  const uint8_t input[] = {1, 2, 3, 4};
  TEST_ASSERT_EQUAL(4, ring_buffer_byte_write(&rb, input, sizeof(input)));

  TEST_ASSERT_EQUAL(2, ring_buffer_byte_read(&rb, NULL, 2));
  TEST_ASSERT_EQUAL(2, ring_buffer_size(&rb));

  uint8_t out[2];
  TEST_ASSERT_EQUAL(2, ring_buffer_byte_read(&rb, out, sizeof(out)));
  TEST_ASSERT_EQUAL_UINT8(3, out[0]);
  TEST_ASSERT_EQUAL_UINT8(4, out[1]);
  TEST_ASSERT_TRUE(ring_buffer_empty(&rb));

  TEST_ASSERT_EQUAL(4, ring_buffer_byte_write(&rb, input, sizeof(input)));
  TEST_ASSERT_EQUAL(4, ring_buffer_byte_read(&rb, NULL, 4));
  TEST_ASSERT_TRUE(ring_buffer_empty(&rb));
  TEST_ASSERT_EQUAL(0, ring_buffer_byte_read(&rb, NULL, 1));
}

void test_ring_buffer_byte_partial(void) {
  uint32_t backing[4];
  RingBuffer rb;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing), sizeof(uint32_t)));
  TEST_ASSERT_EQUAL(0, ring_buffer_byte_write(&rb, &(uint32_t){7}, 2));
  TEST_ASSERT_EQUAL(0, ring_buffer_byte_read(&rb, &(uint32_t){0}, 2));
  TEST_ASSERT_TRUE(ring_buffer_byte_write(&rb, &(uint32_t){7}, sizeof(uint32_t)));
  TEST_ASSERT_EQUAL(sizeof(uint32_t),
                    ring_buffer_byte_read(&rb, &(uint32_t){0}, sizeof(uint32_t)));
}

void test_ring_buffer_different_types(void) {
  typedef struct { int x; int y; } Point;
  Point backing[3];
  RingBuffer rb;

  TEST_ASSERT_TRUE(ring_buffer_new(&rb, backing, sizeof(backing), sizeof(Point)));

  Point p1 = {.x = 1, .y = 2};
  Point p2 = {.x = 3, .y = 4};
  TEST_ASSERT_TRUE(ring_buffer_push(&rb, &p1));
  TEST_ASSERT_TRUE(ring_buffer_push(&rb, &p2));

  Point out;
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_INT(1, out.x);
  TEST_ASSERT_EQUAL_INT(2, out.y);
  TEST_ASSERT_TRUE(ring_buffer_pop(&rb, &out));
  TEST_ASSERT_EQUAL_INT(3, out.x);
  TEST_ASSERT_EQUAL_INT(4, out.y);
}