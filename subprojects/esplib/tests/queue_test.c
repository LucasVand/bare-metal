
#include "collections.h"
#include "unity.h"
#include <stdint.h>

void test_queue() {
  uint32_t backing[10];
  Queue q;

  queue_new(&q, backing, sizeof(backing), 4);

  TEST_ASSERT_EQUAL(0, queue_size(&q));
  TEST_ASSERT_EQUAL(10, queue_capacity(&q));

  uint32_t number = 100;
  queue_push(&q, &number);
  TEST_ASSERT_EQUAL(1, queue_size(&q));
  number = 80;
  queue_push(&q, &number);
  number = 50;
  queue_push(&q, &number);
  number = 10;
  queue_push(&q, &number);
  number = 5;
  queue_push(&q, &number);
  TEST_ASSERT_EQUAL(5, queue_size(&q));
  queue_push(&q, &number);
  queue_push(&q, &number);
  queue_push(&q, &number);
  queue_push(&q, &number);
  queue_push(&q, &number);
  TEST_ASSERT_FALSE(queue_push(&q, &number));

  uint32_t out;
  queue_pop(&q, &out);
  TEST_ASSERT_EQUAL(100, out);
  queue_pop(&q, &out);
  TEST_ASSERT_EQUAL(80, out);
  queue_pop(&q, &out);
  TEST_ASSERT_EQUAL(50, out);
}
