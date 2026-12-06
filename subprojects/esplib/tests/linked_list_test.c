#include "collections.h"
#include "unity.h"

typedef struct {
  int key;
  LinkedListNode link;
} Entry;

typedef struct {
  int key;
  DoubleLinkedListNode link;
  DoubleLinkedListNode other_link;
} DoubleEntry;

DLL_DEFINE_NODE_OPERATION(peek, DoubleEntry, link)
DLL_DEFINE_NODE_OPERATION(pop, DoubleEntry, link)
DLL_DEFINE_NODE_OPERATION(pop, DoubleEntry, other_link)

static int compare_entries(const LinkedListNode *a, const LinkedListNode *b) {
  int left = LINKED_LIST_LINK_TO_CONTAINER(a, Entry, link)->key;
  int right = LINKED_LIST_LINK_TO_CONTAINER(b, Entry, link)->key;
  return (left > right) - (left < right);
}

static int compare_double_entries(const DoubleLinkedListNode *a,
                                  const DoubleLinkedListNode *b) {
  int left = DOUBLE_LINKED_LIST_TO_CONTAINER(a, DoubleEntry, link)->key;
  int right = DOUBLE_LINKED_LIST_TO_CONTAINER(b, DoubleEntry, link)->key;
  return (left > right) - (left < right);
}

static int compare_other_links(const DoubleLinkedListNode *a,
                               const DoubleLinkedListNode *b) {
  int left = DOUBLE_LINKED_LIST_TO_CONTAINER(a, DoubleEntry, other_link)->key;
  int right = DOUBLE_LINKED_LIST_TO_CONTAINER(b, DoubleEntry, other_link)->key;
  return (left > right) - (left < right);
}

void test_dll_typed_operations_return_container_or_null(void) {
  DoubleLinkedListNode head, other_head;
  dll_new(&head);
  dll_new(&other_head);
  TEST_ASSERT_NULL(dll_peek_DoubleEntry_link(&head));
  TEST_ASSERT_NULL(dll_pop_DoubleEntry_link(&head));

  DoubleEntry entry = {.key = 42};
  dll_push_sorted(&head, &entry.link, compare_double_entries);
  dll_push_sorted(&other_head, &entry.other_link, compare_other_links);
  TEST_ASSERT_EQUAL_PTR(&entry, dll_peek_DoubleEntry_link(&head));
  TEST_ASSERT_EQUAL_PTR(&entry, dll_pop_DoubleEntry_link(&head));
  TEST_ASSERT_NULL(dll_peek_DoubleEntry_link(&head));

  TEST_ASSERT_EQUAL_PTR(&entry, dll_pop_DoubleEntry_other_link(&other_head));
  TEST_ASSERT_TRUE(dll_is_empty(&other_head));
}

void test_ll_push_appends_in_insertion_order(void) {
  Entry first = {.key = 3}, second = {.key = 1}, third = {.key = 2};
  LinkedListNode *head = NULL;

  ll_push(&head, &first.link);
  ll_push(&head, &second.link);
  ll_push(&head, &third.link);
  ll_push(&head, &third.link);

  TEST_ASSERT_EQUAL_PTR(&first.link, ll_pop(&head));
  TEST_ASSERT_EQUAL_PTR(&second.link, ll_pop(&head));
  TEST_ASSERT_EQUAL_PTR(&third.link, ll_pop(&head));
  TEST_ASSERT_TRUE(ll_is_empty(&head));
}

void test_ll_pop_preserves_sorted_order_and_fifo_ties(void) {
  Entry entries[] = {
      {.key = 3}, {.key = 1}, {.key = 2}, {.key = 2}, {.key = 4}};
  const size_t order[] = {1, 2, 3, 0, 4};
  LinkedListNode *head = NULL;
  TEST_ASSERT_TRUE(ll_is_empty(&head));
  TEST_ASSERT_EQUAL_size_t(0, ll_size(&head));
  TEST_ASSERT_NULL(ll_peek(&head));
  TEST_ASSERT_NULL(ll_pop(&head));

  for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); ++i) {
    ll_push_sorted(&head, &entries[i].link, compare_entries);
  }
  TEST_ASSERT_FALSE(ll_is_empty(&head));
  TEST_ASSERT_EQUAL_size_t(5, ll_size(&head));

  for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) {
    LinkedListNode *expected = &entries[order[i]].link;
    TEST_ASSERT_EQUAL_PTR(expected, ll_peek(&head));
    TEST_ASSERT_EQUAL_PTR(expected, ll_pop(&head));
    TEST_ASSERT_NULL(expected->next);
  }
  TEST_ASSERT_TRUE(ll_is_empty(&head));
  TEST_ASSERT_NULL(ll_pop(&head));
}

void test_ll_remove_unlinks_head_middle_and_tail(void) {
  Entry first = {.key = 1}, second = {.key = 2};
  Entry third = {.key = 3}, last = {.key = 4}, absent = {.key = 5};
  LinkedListNode *head = NULL;
  ll_push_sorted(&head, &first.link, compare_entries);
  ll_push_sorted(&head, &second.link, compare_entries);
  ll_push_sorted(&head, &third.link, compare_entries);
  ll_push_sorted(&head, &last.link, compare_entries);

  ll_remove(&head, &absent.link);
  TEST_ASSERT_EQUAL_size_t(4, ll_size(&head));
  ll_remove(&head, &second.link);
  TEST_ASSERT_EQUAL_PTR(&third.link, first.link.next);
  TEST_ASSERT_NULL(second.link.next);
  ll_remove(&head, &last.link);
  TEST_ASSERT_NULL(third.link.next);
  ll_remove(&head, &first.link);
  TEST_ASSERT_EQUAL_PTR(&third.link, head);
  TEST_ASSERT_NULL(first.link.next);
  TEST_ASSERT_EQUAL_size_t(1, ll_size(&head));
  ll_remove(&head, &third.link);
  TEST_ASSERT_TRUE(ll_is_empty(&head));
}

void test_dll_push_appends_in_insertion_order(void) {
  DoubleEntry first = {.key = 3}, second = {.key = 1}, third = {.key = 2};
  DoubleLinkedListNode head;
  dll_new(&head);

  dll_push(&head, &first.link);
  dll_push(&head, &second.link);
  dll_push(&head, &third.link);
  dll_push(&head, &third.link);

  TEST_ASSERT_EQUAL_PTR(&third.link, head.prev);
  TEST_ASSERT_EQUAL_PTR(&first.link, dll_pop(&head));
  TEST_ASSERT_EQUAL_PTR(&second.link, dll_pop(&head));
  TEST_ASSERT_EQUAL_PTR(&third.link, dll_pop(&head));
  TEST_ASSERT_TRUE(dll_is_empty(&head));
  TEST_ASSERT_EQUAL_PTR(&head, head.prev);
}

void test_dll_pop_preserves_sorted_order_and_fifo_ties(void) {
  DoubleEntry entries[] = {
      {.key = 3}, {.key = 1}, {.key = 2}, {.key = 2}, {.key = 4}};
  const size_t order[] = {1, 2, 3, 0, 4};
  DoubleLinkedListNode head;
  dll_new(&head);
  TEST_ASSERT_EQUAL_PTR(&head, head.next);
  TEST_ASSERT_EQUAL_PTR(&head, head.prev);
  TEST_ASSERT_TRUE(dll_is_empty(&head));
  TEST_ASSERT_EQUAL_size_t(0, dll_size(&head));
  TEST_ASSERT_NULL(dll_peek(&head));
  TEST_ASSERT_NULL(dll_pop(&head));

  for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); ++i) {
    dll_push_sorted(&head, &entries[i].link, compare_double_entries);
  }
  TEST_ASSERT_FALSE(dll_is_empty(&head));
  TEST_ASSERT_EQUAL_size_t(5, dll_size(&head));

  DoubleLinkedListNode *node = head.next;
  DoubleLinkedListNode *prev = &head;
  for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) {
    TEST_ASSERT_EQUAL_PTR(&entries[order[i]].link, node);
    TEST_ASSERT_EQUAL_PTR(prev, node->prev);
    prev = node;
    node = node->next;
  }
  TEST_ASSERT_EQUAL_PTR(&head, node);
  TEST_ASSERT_EQUAL_PTR(prev, head.prev);

  for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) {
    DoubleLinkedListNode *expected = &entries[order[i]].link;
    TEST_ASSERT_EQUAL_PTR(expected, dll_peek(&head));
    TEST_ASSERT_EQUAL_PTR(&head, expected->prev);
    TEST_ASSERT_EQUAL_PTR(expected, dll_pop(&head));
    TEST_ASSERT_NULL(expected->prev);
    TEST_ASSERT_NULL(expected->next);
  }
  TEST_ASSERT_TRUE(dll_is_empty(&head));
  TEST_ASSERT_EQUAL_PTR(&head, head.next);
  TEST_ASSERT_EQUAL_PTR(&head, head.prev);
  TEST_ASSERT_NULL(dll_pop(&head));
}

void test_dll_remove_unlinks_head_middle_and_tail(void) {
  DoubleEntry first = {.key = 1}, second = {.key = 2};
  DoubleEntry third = {.key = 3}, last = {.key = 4};
  DoubleLinkedListNode head;
  dll_new(&head);
  dll_push_sorted(&head, &first.link, compare_double_entries);
  dll_push_sorted(&head, &second.link, compare_double_entries);
  dll_push_sorted(&head, &third.link, compare_double_entries);
  dll_push_sorted(&head, &last.link, compare_double_entries);

  dll_push_sorted(&head, &second.link, compare_double_entries);
  TEST_ASSERT_EQUAL_size_t(4, dll_size(&head));

  dll_remove(&second.link);
  dll_remove(&second.link);
  TEST_ASSERT_EQUAL_PTR(&third.link, first.link.next);
  TEST_ASSERT_EQUAL_PTR(&first.link, third.link.prev);
  TEST_ASSERT_NULL(second.link.prev);
  TEST_ASSERT_NULL(second.link.next);
  dll_remove(&last.link);
  TEST_ASSERT_EQUAL_PTR(&head, third.link.next);
  TEST_ASSERT_EQUAL_PTR(&third.link, head.prev);
  TEST_ASSERT_NULL(last.link.prev);
  TEST_ASSERT_EQUAL_size_t(2, dll_size(&head));
  dll_remove(&first.link);
  TEST_ASSERT_EQUAL_PTR(&third.link, head.next);
  TEST_ASSERT_EQUAL_PTR(&head, third.link.prev);
  TEST_ASSERT_NULL(first.link.prev);
  TEST_ASSERT_NULL(first.link.next);
  dll_remove(&third.link);
  TEST_ASSERT_TRUE(dll_is_empty(&head));
  TEST_ASSERT_EQUAL_PTR(&head, head.prev);
}
