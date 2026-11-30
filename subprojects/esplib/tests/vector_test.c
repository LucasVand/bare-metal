#include "collections.h"
#include "unity.h"
#include <stdlib.h>

static void assert_element(const Vector *vector, size_t index, int expected) {
  const int *actual = vector_index(vector, index);
  TEST_ASSERT_NOT_NULL(actual);
  TEST_ASSERT_EQUAL_INT(expected, *actual);
}

void test_vector_fixed_push_pop_and_index(void) {
  int backing[3];
  Vector vector;
  vector_new(&vector, backing, sizeof(backing), sizeof(backing[0]));

  TEST_ASSERT_EQUAL_UINT(3, vector_capacity(&vector));
  TEST_ASSERT_TRUE(vector_empty(&vector));
  TEST_ASSERT_NULL(vector_index(&vector, 0));

  int out = -1;
  TEST_ASSERT_FALSE(vector_pop(&vector, &out));
  TEST_ASSERT_EQUAL_INT(-1, out);
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){10}));
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){20}));
  assert_element(&vector, 0, 10);
  assert_element(&vector, 1, 20);
  TEST_ASSERT_NULL(vector_index(&vector, 2));

  TEST_ASSERT_TRUE(vector_pop(&vector, &out));
  TEST_ASSERT_EQUAL_INT(20, out);
  TEST_ASSERT_EQUAL_UINT(1, vector_size(&vector));
  TEST_ASSERT_TRUE(vector_pop(&vector, &out));
  TEST_ASSERT_EQUAL_INT(10, out);
  TEST_ASSERT_TRUE(vector_empty(&vector));
}

void test_vector_fixed_capacity_rejects_push_insert_and_reserve(void) {
  int backing[2];
  Vector vector;
  vector_new(&vector, backing, sizeof(backing), sizeof(backing[0]));

  TEST_ASSERT_TRUE(vector_push(&vector, &(int){11}));
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){22}));
  TEST_ASSERT_TRUE(vector_full(&vector));
  TEST_ASSERT_FALSE(vector_push(&vector, &(int){33}));
  TEST_ASSERT_FALSE(vector_insert(&vector, 1, &(int){44}));
  vector_reserve(&vector, 4);

  TEST_ASSERT_EQUAL_UINT(2, vector_capacity(&vector));
  TEST_ASSERT_EQUAL_UINT(2, vector_size(&vector));
  assert_element(&vector, 0, 11);
  assert_element(&vector, 1, 22);
}

void test_vector_inserts_at_front_middle_and_end(void) {
  int backing[4];
  Vector vector;
  vector_new(&vector, backing, sizeof(backing), sizeof(backing[0]));

  TEST_ASSERT_TRUE(vector_insert(&vector, 0, &(int){20}));
  TEST_ASSERT_TRUE(vector_insert(&vector, 0, &(int){10}));
  TEST_ASSERT_FALSE(vector_insert(&vector, 3, &(int){99}));
  TEST_ASSERT_TRUE(vector_insert(&vector, 1, &(int){15}));
  TEST_ASSERT_TRUE(vector_insert(&vector, vector_size(&vector), &(int){30}));

  TEST_ASSERT_EQUAL_UINT(4, vector_size(&vector));
  assert_element(&vector, 0, 10);
  assert_element(&vector, 1, 15);
  assert_element(&vector, 2, 20);
  assert_element(&vector, 3, 30);
}

void test_vector_inserts_existing_element(void) {
  int backing[4];
  Vector vector;
  vector_new(&vector, backing, sizeof(backing), sizeof(backing[0]));
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){9}));
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){8}));
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){7}));

  TEST_ASSERT_TRUE(vector_insert(&vector, 0, vector_index(&vector, 1)));

  const int expected[] = {8, 9, 8, 7};
  TEST_ASSERT_EQUAL_UINT(4, vector_size(&vector));
  TEST_ASSERT_EQUAL_INT_ARRAY(expected, backing, 4);
}

void test_vector_removes_from_middle_end_and_front(void) {
  int backing[4];
  Vector vector;
  vector_new(&vector, backing, sizeof(backing), sizeof(backing[0]));
  for (int value = 1; value <= 4; ++value) {
    TEST_ASSERT_TRUE(vector_push(&vector, &value));
  }

  int out = -1;
  TEST_ASSERT_FALSE(vector_remove(&vector, vector_size(&vector), &out));
  TEST_ASSERT_EQUAL_INT(-1, out);
  TEST_ASSERT_TRUE(vector_remove(&vector, 1, &out));
  TEST_ASSERT_EQUAL_INT(2, out);
  TEST_ASSERT_EQUAL_UINT(3, vector_size(&vector));
  assert_element(&vector, 0, 1);
  assert_element(&vector, 1, 3);
  assert_element(&vector, 2, 4);

  TEST_ASSERT_TRUE(vector_remove(&vector, 2, &out));
  TEST_ASSERT_EQUAL_INT(4, out);
  TEST_ASSERT_TRUE(vector_remove(&vector, 0, &out));
  TEST_ASSERT_EQUAL_INT(1, out);
  TEST_ASSERT_EQUAL_UINT(1, vector_size(&vector));
  assert_element(&vector, 0, 3);
}

void test_vector_clear_keeps_fixed_storage_available(void) {
  int backing[1];
  Vector vector;
  vector_new(&vector, backing, sizeof(backing), sizeof(backing[0]));
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){10}));

  vector_clear(&vector);

  TEST_ASSERT_EQUAL_UINT(1, vector_capacity(&vector));
  TEST_ASSERT_TRUE(vector_empty(&vector));
  TEST_ASSERT_NULL(vector_index(&vector, 0));
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){20}));
  assert_element(&vector, 0, 20);
  vector_destroy(&vector);
}

void test_vector_dynamic_push_grows_and_preserves_elements(void) {
  Vector vector;
  vector_new_dynamic(&vector, sizeof(int));
  TEST_ASSERT_TRUE(vector_empty(&vector));
  TEST_ASSERT_EQUAL_UINT(0, vector_capacity(&vector));

  for (int value = 0; value < 24; ++value) {
    TEST_ASSERT_TRUE(vector_push(&vector, &value));
  }

  TEST_ASSERT_EQUAL_UINT(24, vector_size(&vector));
  TEST_ASSERT_TRUE(vector_capacity(&vector) >= vector_size(&vector));
  for (size_t index = 0; index < vector_size(&vector); ++index) {
    assert_element(&vector, index, (int)index);
  }
  vector_destroy(&vector);
}

typedef struct {
  int blocks[2][32];
  size_t used;
} GrowthAllocator;

static void *growth_alloc(void *ctx, size_t size) {
  GrowthAllocator *state = ctx;
  if (state->used == sizeof(state->blocks) / sizeof(state->blocks[0]) ||
      size > sizeof(state->blocks[0])) {
    return NULL;
  }
  return state->blocks[state->used++];
}

static bool growth_free(void *ctx, void *block) {
  (void)ctx;
  if (block != NULL) {
    // Make a stale read visible while keeping the test's storage valid.
    *(int *)block = -1;
  }
  return true;
}

void test_vector_pushes_existing_element_when_full(void) {
  GrowthAllocator state = {0};
  const Allocator allocator = {
      .ctx = &state,
      .alloc = growth_alloc,
      .free = growth_free,
  };
  Vector vector;
  vector_new_dynamic_allocator(&vector, sizeof(int), &allocator);

  TEST_ASSERT_TRUE(vector_push(&vector, &(int){9}));
  size_t capacity = vector_capacity(&vector);
  for (size_t index = 1; index < capacity; ++index) {
    TEST_ASSERT_TRUE(vector_push(&vector, &(int){8}));
  }
  TEST_ASSERT_TRUE(vector_full(&vector));

  TEST_ASSERT_TRUE(vector_push(&vector, vector_index(&vector, 0)));

  TEST_ASSERT_TRUE(vector_capacity(&vector) > capacity);
  TEST_ASSERT_EQUAL_UINT(capacity + 1, vector_size(&vector));
  assert_element(&vector, 0, 9);
  assert_element(&vector, capacity, 9);
  vector_destroy(&vector);
}

void test_vector_dynamic_insert_and_reserve_preserve_order(void) {
  Vector vector;
  vector_new_dynamic(&vector, sizeof(int));
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){0}));
  size_t capacity = vector_capacity(&vector);
  for (size_t index = 1; index < capacity; ++index) {
    int value = (int)index;
    TEST_ASSERT_TRUE(vector_push(&vector, &value));
  }
  TEST_ASSERT_TRUE(vector_full(&vector));

  TEST_ASSERT_TRUE(vector_insert(&vector, 0, &(int){-1}));
  TEST_ASSERT_TRUE(vector_capacity(&vector) > capacity);
  size_t requested = vector_capacity(&vector) + 1;
  vector_reserve(&vector, requested);

  TEST_ASSERT_TRUE(vector_capacity(&vector) >= requested);
  TEST_ASSERT_EQUAL_UINT(capacity + 1, vector_size(&vector));
  assert_element(&vector, 0, -1);
  for (size_t index = 0; index < capacity; ++index) {
    assert_element(&vector, index + 1, (int)index);
  }
  vector_destroy(&vector);
}

typedef struct {
  bool fail;
  size_t allocations;
  size_t frees;
} TestAllocator;

static void *test_allocator_alloc(void *ctx, size_t size) {
  TestAllocator *state = ctx;
  if (state->fail) {
    return NULL;
  }
  void *block = malloc(size);
  if (block != NULL) {
    ++state->allocations;
  }
  return block;
}

static bool test_allocator_free(void *ctx, void *block) {
  TestAllocator *state = ctx;
  ++state->frees;
  free(block);
  return true;
}

void test_vector_failed_growth_preserves_state_and_can_be_retried(void) {
  TestAllocator state = {.fail = true};
  const Allocator allocator = {
      .ctx = &state,
      .alloc = test_allocator_alloc,
      .free = test_allocator_free,
  };
  Vector vector;
  vector_new_dynamic_allocator(&vector, sizeof(int), &allocator);

  TEST_ASSERT_FALSE(vector_push(&vector, &(int){1}));
  TEST_ASSERT_TRUE(vector_empty(&vector));
  TEST_ASSERT_EQUAL_UINT(0, vector_capacity(&vector));

  state.fail = false;
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){1}));
  size_t capacity = vector_capacity(&vector);
  for (size_t index = 1; index < capacity; ++index) {
    TEST_ASSERT_TRUE(vector_push(&vector, &(int){2}));
  }

  state.fail = true;
  TEST_ASSERT_FALSE(vector_push(&vector, &(int){3}));
  TEST_ASSERT_FALSE(vector_insert(&vector, 0, &(int){4}));
  vector_reserve(&vector, capacity + 1);
  TEST_ASSERT_EQUAL_UINT(capacity, vector_size(&vector));
  TEST_ASSERT_EQUAL_UINT(capacity, vector_capacity(&vector));
  TEST_ASSERT_EQUAL_UINT(0, state.frees);
  assert_element(&vector, 0, 1);
  for (size_t index = 1; index < capacity; ++index) {
    assert_element(&vector, index, 2);
  }

  state.fail = false;
  TEST_ASSERT_TRUE(vector_push(&vector, &(int){3}));
  assert_element(&vector, capacity, 3);
  TEST_ASSERT_EQUAL_UINT(2, state.allocations);
  TEST_ASSERT_EQUAL_UINT(1, state.frees);
  vector_destroy(&vector);
  TEST_ASSERT_EQUAL_UINT(2, state.frees);
}
