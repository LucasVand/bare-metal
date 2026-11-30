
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
