
#include <stdbool.h>
#include <stddef.h>

// Binary heap whose root is the minimum under cmp.
typedef struct {
  void *backing;
  size_t backing_size;

  size_t element_size;
  size_t capacity;
  size_t size;

  int (*cmp)(const void *, const void *);
} MinHeap;

void min_heap_new(MinHeap *heap, void *backing, size_t backing_size,
                  size_t element_size, int (*cmp)(const void *, const void *));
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
} Queue;

bool queue_new(Queue *queue, void *backing, size_t backing_size,
               size_t element_size);
size_t queue_size(Queue *queue);
size_t queue_capacity(Queue *queue);

bool queue_push(Queue *queue, void *element);

bool queue_pop(Queue *queue, void *out);
