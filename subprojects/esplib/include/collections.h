#pragma once

#include "alloc.h"
#include <stdbool.h>
#include <stddef.h>

// Binary heap whose root is the minimum under cmp.
typedef struct {
  void *backing;
  size_t backing_size;

  size_t element_size;
  size_t size;

  int (*cmp)(const void *, const void *);

  const Allocator *a;
} MinHeap;

void min_heap_new(MinHeap *heap, void *backing, size_t backing_size,
                  size_t element_size, int (*cmp)(const void *, const void *));
void min_heap_new_dynamic(MinHeap *heap, size_t element_size,
                          int (*cmp)(const void *, const void *));
void min_heap_new_dynamic_allocator(MinHeap *heap, size_t element_size,
                                    int (*cmp)(const void *, const void *),
                                    const Allocator *a);

bool min_heap_reserve(MinHeap *heap, size_t capacity);

void min_heap_destroy(MinHeap *heap);

size_t min_heap_size(const MinHeap *heap);
size_t min_heap_element_size(const MinHeap *heap);
size_t min_heap_capacity(const MinHeap *heap);

bool min_heap_push(MinHeap *heap, const void *element);

bool min_heap_pop(MinHeap *heap, void *out);

bool min_heap_peek(const MinHeap *heap, void *out);

// Queue
typedef struct {
  void *backing;
  size_t backing_size;
  size_t element_size;
  size_t size;
  size_t head;
  size_t tail;
  const Allocator *a;
} Queue;

bool queue_new(Queue *queue, void *backing, size_t backing_size,
               size_t element_size);
bool queue_new_dynamic(Queue *queue, size_t element_size);
bool queue_new_dynamic_allocator(Queue *queue, size_t element_size,
                                 const Allocator *a);

bool queue_reserve(Queue *queue, size_t capacity);
void queue_destroy(Queue *queue);

size_t queue_size(Queue *queue);
size_t queue_capacity(Queue *queue);

bool queue_push(Queue *queue, void *element);

bool queue_pop(Queue *queue, void *out);

// Vector

typedef struct {
  void *backing;
  size_t backing_size;

  size_t element_size;
  size_t size;

  const Allocator *a;
} Vector;

void vector_new(Vector *v, void *backing, size_t backing_size,
                size_t element_size);
void vector_new_dynamic(Vector *v, size_t element_size);
void vector_new_dynamic_allocator(Vector *v, size_t element_size,
                                  const Allocator *a);

bool vector_push(Vector *v, const void *e);
bool vector_pop(Vector *v, void *out);
bool vector_insert(Vector *v, size_t idx, const void *e);
bool vector_remove(Vector *v, size_t idx, void *out);

void vector_clear(Vector *v);
void vector_reserve(Vector *v, size_t elements);

void vector_destroy(Vector *v);

size_t vector_capacity(const Vector *v);
size_t vector_size(const Vector *v);
bool vector_empty(const Vector *v);
bool vector_full(const Vector *v);

void *vector_index(const Vector *v, size_t idx);

// Linked List
typedef struct LinkedListNode_s {
  struct LinkedListNode_s *next;
} LinkedListNode;

#define LINKED_LIST_CMP_FN_TYPE                                                \
  int (*cmp)(const LinkedListNode *a, const LinkedListNode *b)

#define LINKED_LIST_LINK_TO_CONTAINER(ptr, type, member)                       \
  ((type *)((char *)(ptr) - offsetof(type, member)))

// Append a detached node to the tail.
void ll_push(LinkedListNode **head, LinkedListNode *new_node);
// Insert by comparator, after any existing nodes that compare equal.
void ll_push_sorted(LinkedListNode **head, LinkedListNode *new_node,
                    LINKED_LIST_CMP_FN_TYPE);
void ll_remove(LinkedListNode **head, LinkedListNode *to_remove);

LinkedListNode *ll_peek(LinkedListNode **head);
LinkedListNode *ll_pop(LinkedListNode **head);
size_t ll_size(LinkedListNode **head);
bool ll_is_empty(LinkedListNode **head);

// Double Linked List
typedef struct DoubleLinkedListNode_s {
  struct DoubleLinkedListNode_s *next;
  struct DoubleLinkedListNode_s *prev;
} DoubleLinkedListNode;

#define DOUBLE_LINKED_LIST_CMP_FN_TYPE                                         \
  int (*cmp)(const DoubleLinkedListNode *a, const DoubleLinkedListNode *b)

#define DOUBLE_LINKED_LIST_TO_CONTAINER LINKED_LIST_LINK_TO_CONTAINER

void dll_new(DoubleLinkedListNode *head);

// Append a detached node to the tail. Both node links must be NULL.
void dll_push(DoubleLinkedListNode *head, DoubleLinkedListNode *new_node);
// Insert a detached node by comparator, after any nodes that compare equal.
void dll_push_sorted(DoubleLinkedListNode *head, DoubleLinkedListNode *new_node,
                     DOUBLE_LINKED_LIST_CMP_FN_TYPE);
void dll_remove(DoubleLinkedListNode *node);

DoubleLinkedListNode *dll_peek(const DoubleLinkedListNode *head);
DoubleLinkedListNode *dll_pop(DoubleLinkedListNode *head);
size_t dll_size(const DoubleLinkedListNode *head);
bool dll_is_empty(const DoubleLinkedListNode *head);

// Define dll_<Operation>_<Type>_<Member> for a node-returning operation like
// peek or pop. Type is a typedef and Member is an embedded
// DoubleLinkedListNode.
#define DLL_DEFINE_NODE_OPERATION(Operation, Type, Member)                     \
  static inline Type *dll_##Operation##_##Type##_##Member(                     \
      DoubleLinkedListNode *head) {                                            \
    DoubleLinkedListNode *node = dll_##Operation(head);                        \
    return node ? DOUBLE_LINKED_LIST_TO_CONTAINER(node, Type, Member) : NULL;  \
  }
