#include "collections.h"

void ll_push(LinkedListNode **head, LinkedListNode *new_node) {
  if (!head || !new_node) {
    return;
  }

  while (*head) {
    if (*head == new_node) {
      return;
    }
    head = &(*head)->next;
  }

  new_node->next = NULL;
  *head = new_node;
}

void ll_push_sorted(LinkedListNode **head, LinkedListNode *new_node,
                    LINKED_LIST_CMP_FN_TYPE) {
  if (!head || !new_node || !cmp) {
    return;
  }

  while (*head && cmp(*head, new_node) <= 0) {
    head = &(*head)->next;
  }

  new_node->next = *head;
  *head = new_node;
}

void ll_remove(LinkedListNode **head, LinkedListNode *to_remove) {
  if (!head || !to_remove) {
    return;
  }

  while (*head && *head != to_remove) {
    head = &(*head)->next;
  }
  if (*head) {
    *head = to_remove->next;
    to_remove->next = NULL;
  }
}

LinkedListNode *ll_peek(LinkedListNode **head) { return head ? *head : NULL; }

LinkedListNode *ll_pop(LinkedListNode **head) {
  LinkedListNode *node = ll_peek(head);
  if (!node) {
    return NULL;
  }

  *head = node->next;
  node->next = NULL;
  return node;
}

size_t ll_size(LinkedListNode **head) {
  size_t size = 0;
  for (LinkedListNode *node = head ? *head : NULL; node; node = node->next) {
    ++size;
  }
  return size;
}

bool ll_is_empty(LinkedListNode **head) { return !head || !*head; }
