

#include "heap.h"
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
  if (!queue || !backing || !element_size || backing_size < element_size) {
    return false;
  }

  *queue = (Queue){.backing = backing,
                   .backing_size = backing_size,
                   .element_size = element_size};
  return true;
}

bool queue_new_dynamic(Queue *queue, size_t element_size) {
  return queue_new_dynamic_allocator(queue, element_size, &HEAP_ALLOCATOR);
}

bool queue_new_dynamic_allocator(Queue *queue, size_t element_size,
                                 const Allocator *a) {
  if (!queue || !element_size || !a || !a->alloc || !a->free) {
    return false;
  }

  *queue = (Queue){.element_size = element_size, .a = a};
  return true;
}

void queue_destroy(Queue *queue) {
  if (!queue) {
    return;
  }
  if (queue->a && queue->backing) {
    queue->a->free(queue->a->ctx, queue->backing);
  }
  *queue = (Queue){0};
}

size_t queue_capacity(Queue *queue) {
  if (!queue || !queue->element_size) {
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

static bool queue_grow(Queue *queue, size_t capacity, const void *element) {
  if (!queue->a || capacity > SIZE_MAX / queue->element_size) {
    return false;
  }
  size_t element_size = queue->element_size;
  size_t backing_size = capacity * element_size;
  unsigned char *backing = queue->a->alloc(queue->a->ctx, backing_size);
  if (!backing) {
    return false;
  }

  size_t size = queue->size;
  if (size) {
    // Copy from the tail to the end of the old buffer, then from index zero.
    size_t first_count = queue_capacity(queue) - queue->tail;
    if (first_count > size) {
      first_count = size;
    }
    size_t first_bytes = first_count * element_size;
    memcpy(backing, queue_idx_to_ptr(queue, queue->tail), first_bytes);
    memcpy(backing + first_bytes, queue->backing,
           (size - first_count) * element_size);
  }

  if (element) {
    // The pushed element can point into the old buffer.
    memcpy(backing + size * element_size, element, element_size);
    ++size;
  }
  if (queue->backing) {
    queue->a->free(queue->a->ctx, queue->backing);
  }
  queue->backing = backing;
  queue->backing_size = backing_size;
  queue->size = size;
  queue->tail = 0;
  queue->head = size == capacity ? 0 : size;
  return true;
}

bool queue_reserve(Queue *queue, size_t capacity) {
  return queue && (capacity <= queue_capacity(queue) ||
                   queue_grow(queue, capacity, NULL));
}

bool queue_push(Queue *queue, void *element) {
  if (!queue || !element) {
    return false;
  }
  size_t capacity = queue_capacity(queue);
  if (queue->size == capacity) {
    if (!queue->a) {
      return false;
    }
    size_t remaining = SIZE_MAX / queue->element_size - capacity;
    size_t increment = capacity == 0 ? 4 : capacity;
    if (increment > remaining) {
      increment = remaining;
    }
    return increment != 0 && queue_grow(queue, capacity + increment, element);
  }

  void *head_ptr = queue_idx_to_ptr(queue, queue->head);
  memcpy(head_ptr, element, queue->element_size);

  queue->head = (queue->head + 1) % capacity;
  queue->size += 1;

  return true;
}

bool queue_pop(Queue *queue, void *out) {
  if (!queue || !out || queue->size == 0) {
    return false;
  }

  void *ptr = queue_idx_to_ptr(queue, queue->tail);
  queue->tail = (queue->tail + 1) % queue_capacity(queue);
  queue->size -= 1;

  memcpy(out, ptr, queue->element_size);
  return true;
}
