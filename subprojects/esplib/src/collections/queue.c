

#include "collections.h"
#include "mem.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static void *queue_idx_to_ptr(Queue *queue, size_t idx) {
  return (void *)((uintptr_t)queue->backing + idx * queue->element_size);
}

bool queue_new(Queue *queue, void *backing, size_t backing_size,
               size_t element_size) {
  if (!queue | !backing | backing_size == 0 | element_size == 0 |
      backing_size < element_size) {
    return false;
  }

  queue->element_size = element_size;
  queue->backing_size = backing_size;
  queue->backing = backing;
  queue->head = 0;
  queue->tail = 0;
  queue->size = 0;

  return true;
}
size_t queue_capacity(Queue *queue) {
  if (!queue) {
    return 0;
  }
  return queue->backing_size / queue->element_size;
}

size_t queue_size(Queue *queue) {
  if (!queue) {
    return 0;
  }
  return queue->size;
}

bool queue_push(Queue *queue, void *element) {
  if (!queue | !element | queue->size == queue_capacity(queue)) {
    return false;
  }

  void *head_ptr = queue_idx_to_ptr(queue, queue->head);
  memcpy(head_ptr, element, queue->element_size);

  queue->head = (queue->head + 1) % queue_capacity(queue);
  queue->size += 1;

  return true;
}

bool queue_pop(Queue *queue, void *out) {
  if (!queue || queue->size == 0) {
    return false;
  }

  void *ptr = queue_idx_to_ptr(queue, queue->tail);
  queue->tail = (queue->tail + 1) % queue_capacity(queue);
  queue->size -= 1;

  memcpy(out, ptr, queue->element_size);
  return true;
}
