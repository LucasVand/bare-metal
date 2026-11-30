
#include "collections.h"
#include "unity.h"
#include <stdint.h>
#include <stdlib.h>

void test_queue() {
  uint32_t backing[10];
  Queue q;

  TEST_ASSERT_TRUE(queue_new(&q, backing, sizeof(backing), sizeof(backing[0])));

  TEST_ASSERT_EQUAL(0, queue_size(&q));
  TEST_ASSERT_EQUAL(10, queue_capacity(&q));
  TEST_ASSERT_TRUE(queue_reserve(&q, 10));
  TEST_ASSERT_FALSE(queue_reserve(&q, 11));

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

  queue_destroy(&q);
  TEST_ASSERT_EQUAL_UINT32(100, backing[0]);
  TEST_ASSERT_EQUAL_size_t(0, queue_size(&q));
  TEST_ASSERT_EQUAL_size_t(0, queue_capacity(&q));
}

static Queue dynamic_queue;

void tearDown(void) { queue_destroy(&dynamic_queue); }

static void assert_queue_pop(uint32_t expected) {
  uint32_t out;
  TEST_ASSERT_TRUE(queue_pop(&dynamic_queue, &out));
  TEST_ASSERT_EQUAL_UINT32(expected, out);
}

void test_queue_dynamic_grows_after_wraparound(void) {
  TEST_ASSERT_TRUE(queue_new_dynamic(&dynamic_queue, sizeof(uint32_t)));
  TEST_ASSERT_EQUAL_size_t(0, queue_capacity(&dynamic_queue));
  TEST_ASSERT_TRUE(queue_push(&dynamic_queue, &(uint32_t){0}));
  size_t capacity = queue_capacity(&dynamic_queue);
  TEST_ASSERT_TRUE(capacity > 1);
  for (uint32_t value = 1; value < capacity; ++value) {
    TEST_ASSERT_TRUE(queue_push(&dynamic_queue, &value));
  }
  assert_queue_pop(0);
  TEST_ASSERT_TRUE(queue_push(&dynamic_queue, &(uint32_t){(uint32_t)capacity}));

  uint32_t *oldest = (uint32_t *)dynamic_queue.backing + dynamic_queue.tail;
  TEST_ASSERT_TRUE(queue_push(&dynamic_queue, oldest));
  TEST_ASSERT_TRUE(queue_capacity(&dynamic_queue) > capacity);
  TEST_ASSERT_EQUAL_size_t(capacity + 1, queue_size(&dynamic_queue));
  for (uint32_t value = 1; value <= capacity; ++value) {
    assert_queue_pop(value);
  }
  assert_queue_pop(1);
  TEST_ASSERT_FALSE(queue_pop(&dynamic_queue, &(uint32_t){0}));
}

typedef struct {
  bool reject;
  size_t frees;
} TestQueueAllocator;

static TestQueueAllocator test_allocator_state;

static void *test_queue_alloc(void *ctx, size_t size) {
  TestQueueAllocator *state = ctx;
  return state->reject ? NULL : malloc(size);
}

static bool test_queue_free(void *ctx, void *ptr) {
  TestQueueAllocator *state = ctx;
  ++state->frees;
  free(ptr);
  return true;
}

void test_queue_reserve_failure_preserves_fifo_order(void) {
  static const Allocator allocator = {
      .ctx = &test_allocator_state,
      .alloc = test_queue_alloc,
      .free = test_queue_free,
  };
  test_allocator_state = (TestQueueAllocator){.reject = true};
  TEST_ASSERT_TRUE(queue_new_dynamic_allocator(&dynamic_queue, sizeof(uint32_t),
                                              &allocator));
  TEST_ASSERT_FALSE(queue_push(&dynamic_queue, &(uint32_t){0}));
  TEST_ASSERT_EQUAL_size_t(0, queue_capacity(&dynamic_queue));
  TEST_ASSERT_EQUAL_size_t(0, queue_size(&dynamic_queue));

  test_allocator_state.reject = false;
  TEST_ASSERT_TRUE(queue_reserve(&dynamic_queue, 4));
  for (uint32_t value = 0; value < 4; ++value) {
    TEST_ASSERT_TRUE(queue_push(&dynamic_queue, &value));
  }
  assert_queue_pop(0);
  assert_queue_pop(1);
  TEST_ASSERT_TRUE(queue_push(&dynamic_queue, &(uint32_t){4}));
  TEST_ASSERT_TRUE(queue_push(&dynamic_queue, &(uint32_t){5}));

  test_allocator_state.reject = true;
  TEST_ASSERT_FALSE(queue_push(&dynamic_queue, &(uint32_t){6}));
  TEST_ASSERT_EQUAL_size_t(4, queue_size(&dynamic_queue));
  assert_queue_pop(2);
  TEST_ASSERT_TRUE(queue_reserve(&dynamic_queue, 3));
  TEST_ASSERT_FALSE(queue_reserve(&dynamic_queue, 8));
  TEST_ASSERT_EQUAL_size_t(4, queue_capacity(&dynamic_queue));
  TEST_ASSERT_EQUAL_size_t(3, queue_size(&dynamic_queue));
  TEST_ASSERT_EQUAL_size_t(0, test_allocator_state.frees);

  test_allocator_state.reject = false;
  TEST_ASSERT_FALSE(queue_reserve(&dynamic_queue, SIZE_MAX));
  TEST_ASSERT_TRUE(queue_reserve(&dynamic_queue, 8));
  TEST_ASSERT_EQUAL_size_t(1, test_allocator_state.frees);
  assert_queue_pop(3);
  assert_queue_pop(4);
  assert_queue_pop(5);
  TEST_ASSERT_EQUAL_size_t(0, queue_size(&dynamic_queue));
  queue_destroy(&dynamic_queue);
  TEST_ASSERT_EQUAL_size_t(2, test_allocator_state.frees);
  queue_destroy(&dynamic_queue);
  TEST_ASSERT_EQUAL_size_t(2, test_allocator_state.frees);
}

void test_queue_reserves_odd_byte_counts_with_fit_first(void) {
  _Alignas(FitFirstAllocation) unsigned char backing[128];
  FitFirstAllocator heap;
  TEST_ASSERT_TRUE(ff_new(&heap, backing, sizeof(backing)));
  Allocator allocator = ff_to_allocator(&heap);
  Queue queue;
  TEST_ASSERT_TRUE(queue_new_dynamic_allocator(&queue, sizeof(uint8_t),
                                              &allocator));

  TEST_ASSERT_TRUE(queue_reserve(&queue, 3));
  TEST_ASSERT_TRUE(queue_push(&queue, &(uint8_t){11}));
  TEST_ASSERT_TRUE(queue_reserve(&queue, 7));
  TEST_ASSERT_EQUAL_size_t(0, (uintptr_t)queue.backing %
                                  _Alignof(FitFirstAllocation));
  uint8_t out;
  TEST_ASSERT_TRUE(queue_pop(&queue, &out));
  TEST_ASSERT_EQUAL_UINT8(11, out);
  queue_destroy(&queue);
}
