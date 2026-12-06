#include "collections.h"

void dll_new(DoubleLinkedListNode *head) {
  if (head) {
    head->next = head;
    head->prev = head;
  }
}

static void dll_insert_before(DoubleLinkedListNode *next,
                              DoubleLinkedListNode *new_node) {
  new_node->prev = next->prev;
  new_node->next = next;
  next->prev->next = new_node;
  next->prev = new_node;
}

void dll_push(DoubleLinkedListNode *head, DoubleLinkedListNode *new_node) {
  if (!head || !new_node || new_node->next || new_node->prev) {
    return;
  }

  dll_insert_before(head, new_node);
}

void dll_push_sorted(DoubleLinkedListNode *head, DoubleLinkedListNode *new_node,
                     DOUBLE_LINKED_LIST_CMP_FN_TYPE) {
  if (!head || !new_node || !cmp || new_node->next || new_node->prev) {
    return;
  }

  DoubleLinkedListNode *next = head->next;
  while (next != head && cmp(next, new_node) <= 0) {
    next = next->next;
  }

  dll_insert_before(next, new_node);
}

void dll_remove(DoubleLinkedListNode *node) {
  if (!node || !node->next || !node->prev) {
    return;
  }

  node->prev->next = node->next;
  node->next->prev = node->prev;
  node->next = NULL;
  node->prev = NULL;
}

DoubleLinkedListNode *dll_peek(const DoubleLinkedListNode *head) {
  return dll_is_empty(head) ? NULL : head->next;
}

DoubleLinkedListNode *dll_pop(DoubleLinkedListNode *head) {
  DoubleLinkedListNode *node = dll_peek(head);
  dll_remove(node);
  return node;
}

size_t dll_size(const DoubleLinkedListNode *head) {
  if (!head) {
    return 0;
  }

  size_t size = 0;
  for (const DoubleLinkedListNode *node = head->next; node != head;
       node = node->next) {
    ++size;
  }
  return size;
}

bool dll_is_empty(const DoubleLinkedListNode *head) {
  return !head || head->next == head;
}
