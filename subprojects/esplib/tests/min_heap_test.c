
#include "collections.h"
#include "unity.h"
#include <stdint.h>
#include <stdlib.h>

int cmp(const void *a, const void *b) {
  return *(uint32_t *)a > *(uint32_t *)b ? -1 : 0;
}

void test_min_heap(void) {
  uint32_t backing[10];
  MinHeap heap;
  min_heap_new(&heap, backing, sizeof(backing), sizeof(uint32_t), cmp);

  TEST_ASSERT_EQUAL(0, min_heap_size(&heap));
  TEST_ASSERT_EQUAL(9, min_heap_capacity(&heap));

  TEST_ASSERT_TRUE(min_heap_push(&heap, &(int){68}));
  TEST_ASSERT_TRUE(min_heap_push(&heap, &(int){20}));
  TEST_ASSERT_TRUE(min_heap_push(&heap, &(int){42}));
  TEST_ASSERT_TRUE(min_heap_push(&heap, &(int){100}));

  TEST_ASSERT_EQUAL(4, min_heap_size(&heap));

  int out;
  min_heap_peek(&heap, &out);
  TEST_ASSERT_EQUAL(100, out);

  min_heap_pop(&heap, &out);
  TEST_ASSERT_EQUAL(100, out);

  min_heap_pop(&heap, &out);
  TEST_ASSERT_EQUAL(68, out);

  min_heap_pop(&heap, &out);
  TEST_ASSERT_EQUAL(42, out);

  min_heap_pop(&heap, &out);
  TEST_ASSERT_EQUAL(20, out);

  TEST_ASSERT_FALSE(min_heap_pop(&heap, &out));
}

static MinHeap dynamic_heap;

void tearDown(void) { min_heap_destroy(&dynamic_heap); }

static int compare_ints(const void *a, const void *b) {
  int left = *(const int *)a;
  int right = *(const int *)b;
  return (left > right) - (left < right);
}

void test_min_heap_dynamic_allocates_on_first_push(void) {
  min_heap_new_dynamic(&dynamic_heap, sizeof(int), compare_ints);
  TEST_ASSERT_EQUAL_size_t(0, min_heap_size(&dynamic_heap));
  TEST_ASSERT_EQUAL_size_t(0, min_heap_capacity(&dynamic_heap));

  int out;
  TEST_ASSERT_FALSE(min_heap_peek(&dynamic_heap, &out));
  TEST_ASSERT_FALSE(min_heap_pop(&dynamic_heap, &out));
  TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &(int){42}));
  TEST_ASSERT_EQUAL_size_t(1, min_heap_size(&dynamic_heap));
  TEST_ASSERT_TRUE(min_heap_capacity(&dynamic_heap) >= 1);
  TEST_ASSERT_TRUE(min_heap_peek(&dynamic_heap, &out));
  TEST_ASSERT_EQUAL_INT(42, out);
  TEST_ASSERT_TRUE(min_heap_pop(&dynamic_heap, &out));
  TEST_ASSERT_EQUAL_INT(42, out);
  TEST_ASSERT_FALSE(min_heap_pop(&dynamic_heap, &out));
}

void test_min_heap_dynamic_grows_and_pops_in_sorted_order(void) {
  min_heap_new_dynamic(&dynamic_heap, sizeof(int), compare_ints);
  TEST_ASSERT_EQUAL_size_t(0, min_heap_capacity(&dynamic_heap));
  TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &(int){0}));
  size_t capacity = min_heap_capacity(&dynamic_heap);
  TEST_ASSERT_TRUE(capacity >= 1);

  for (size_t i = capacity; i > 0; --i) {
    int value = (int)i;
    TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &value));
  }

  TEST_ASSERT_TRUE(min_heap_capacity(&dynamic_heap) > capacity);
  TEST_ASSERT_EQUAL_size_t(capacity + 1, min_heap_size(&dynamic_heap));
  int out;
  for (size_t i = 0; i <= capacity; ++i) {
    TEST_ASSERT_TRUE(min_heap_pop(&dynamic_heap, &out));
    TEST_ASSERT_EQUAL_INT((int)i, out);
  }
  TEST_ASSERT_FALSE(min_heap_pop(&dynamic_heap, &out));
}

void test_min_heap_dynamic_pushes_existing_element_when_full(void) {
  min_heap_new_dynamic(&dynamic_heap, sizeof(int), compare_ints);
  TEST_ASSERT_TRUE(min_heap_reserve(&dynamic_heap, 1));
  TEST_ASSERT_EQUAL_size_t(1, min_heap_capacity(&dynamic_heap));
  TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &(int){7}));

  const int *root = (const int *)dynamic_heap.backing + 1;
  TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, root));

  TEST_ASSERT_EQUAL_size_t(2, min_heap_size(&dynamic_heap));
  TEST_ASSERT_TRUE(min_heap_capacity(&dynamic_heap) >= 2);
  int out;
  for (size_t i = 0; i < 2; ++i) {
    TEST_ASSERT_TRUE(min_heap_pop(&dynamic_heap, &out));
    TEST_ASSERT_EQUAL_INT(7, out);
  }
  TEST_ASSERT_FALSE(min_heap_pop(&dynamic_heap, &out));
}

static bool reject_allocations;
static size_t freed_allocations;

static void *test_heap_alloc(void *ctx, size_t size) {
  return *(const bool *)ctx ? NULL : malloc(size);
}

static bool test_heap_free(void *ctx, void *ptr) {
  (void)ctx;
  ++freed_allocations;
  free(ptr);
  return true;
}

static const Allocator test_heap_allocator = {
    .ctx = &reject_allocations,
    .alloc = test_heap_alloc,
    .free = test_heap_free,
};

void test_min_heap_dynamic_reserve_and_destroy(void) {
  reject_allocations = false;
  freed_allocations = 0;
  min_heap_new_dynamic_allocator(&dynamic_heap, sizeof(int), compare_ints,
                                 &test_heap_allocator);
  TEST_ASSERT_TRUE(min_heap_reserve(&dynamic_heap, 0));
  TEST_ASSERT_EQUAL_size_t(0, min_heap_capacity(&dynamic_heap));
  TEST_ASSERT_TRUE(min_heap_reserve(&dynamic_heap, 2));
  TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &(int){20}));
  TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &(int){10}));

  TEST_ASSERT_TRUE(min_heap_reserve(&dynamic_heap, 8));
  size_t capacity = min_heap_capacity(&dynamic_heap);
  TEST_ASSERT_TRUE(capacity >= 8);
  TEST_ASSERT_EQUAL_size_t(2, min_heap_size(&dynamic_heap));
  TEST_ASSERT_EQUAL_size_t(1, freed_allocations);

  reject_allocations = true;
  TEST_ASSERT_TRUE(min_heap_reserve(&dynamic_heap, 4));
  TEST_ASSERT_FALSE(min_heap_reserve(&dynamic_heap, capacity + 1));
  reject_allocations = false;
  TEST_ASSERT_FALSE(min_heap_reserve(&dynamic_heap, SIZE_MAX / sizeof(int)));
  TEST_ASSERT_FALSE(min_heap_reserve(&dynamic_heap, SIZE_MAX));
  TEST_ASSERT_EQUAL_size_t(capacity, min_heap_capacity(&dynamic_heap));

  int out;
  TEST_ASSERT_TRUE(min_heap_pop(&dynamic_heap, &out));
  TEST_ASSERT_EQUAL_INT(10, out);
  TEST_ASSERT_TRUE(min_heap_pop(&dynamic_heap, &out));
  TEST_ASSERT_EQUAL_INT(20, out);

  min_heap_destroy(&dynamic_heap);
  TEST_ASSERT_EQUAL_size_t(2, freed_allocations);
  TEST_ASSERT_EQUAL_size_t(0, min_heap_capacity(&dynamic_heap));
  min_heap_destroy(&dynamic_heap);
  TEST_ASSERT_EQUAL_size_t(2, freed_allocations);
}

void test_min_heap_fixed_reserve_and_destroy(void) {
  int backing[3];
  MinHeap heap;
  min_heap_new(&heap, backing, sizeof(backing), sizeof(int), compare_ints);
  TEST_ASSERT_TRUE(min_heap_reserve(&heap, 2));
  TEST_ASSERT_FALSE(min_heap_reserve(&heap, 3));
  TEST_ASSERT_EQUAL_size_t(2, min_heap_capacity(&heap));
  TEST_ASSERT_TRUE(min_heap_push(&heap, &(int){10}));

  min_heap_destroy(&heap);
  TEST_ASSERT_EQUAL_INT(10, backing[1]);
  TEST_ASSERT_EQUAL_size_t(0, min_heap_size(&heap));
  TEST_ASSERT_EQUAL_size_t(0, min_heap_capacity(&heap));
}

void test_min_heap_dynamic_allocation_failure_preserves_state(void) {
  min_heap_new_dynamic_allocator(&dynamic_heap, sizeof(int), compare_ints,
                                 &test_heap_allocator);
  TEST_ASSERT_EQUAL_size_t(0, min_heap_capacity(&dynamic_heap));

  reject_allocations = true;
  TEST_ASSERT_FALSE(min_heap_push(&dynamic_heap, &(int){10}));
  TEST_ASSERT_EQUAL_size_t(0, min_heap_size(&dynamic_heap));
  TEST_ASSERT_EQUAL_size_t(0, min_heap_capacity(&dynamic_heap));

  reject_allocations = false;
  TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &(int){10}));
  size_t capacity = min_heap_capacity(&dynamic_heap);
  TEST_ASSERT_TRUE(capacity >= 1);
  for (size_t i = 1; i < capacity; ++i) {
    TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &(int){20}));
  }
  void *backing = dynamic_heap.backing;

  reject_allocations = true;
  TEST_ASSERT_FALSE(min_heap_push(&dynamic_heap, &(int){5}));
  TEST_ASSERT_EQUAL_PTR(backing, dynamic_heap.backing);
  TEST_ASSERT_EQUAL_size_t(capacity, min_heap_size(&dynamic_heap));
  TEST_ASSERT_EQUAL_size_t(capacity, min_heap_capacity(&dynamic_heap));

  reject_allocations = false;
  TEST_ASSERT_TRUE(min_heap_push(&dynamic_heap, &(int){5}));
  TEST_ASSERT_EQUAL_size_t(capacity + 1, min_heap_size(&dynamic_heap));
  int out;
  TEST_ASSERT_TRUE(min_heap_pop(&dynamic_heap, &out));
  TEST_ASSERT_EQUAL_INT(5, out);
  TEST_ASSERT_TRUE(min_heap_pop(&dynamic_heap, &out));
  TEST_ASSERT_EQUAL_INT(10, out);
  for (size_t i = 1; i < capacity; ++i) {
    TEST_ASSERT_TRUE(min_heap_pop(&dynamic_heap, &out));
    TEST_ASSERT_EQUAL_INT(20, out);
  }
  TEST_ASSERT_FALSE(min_heap_pop(&dynamic_heap, &out));
}
