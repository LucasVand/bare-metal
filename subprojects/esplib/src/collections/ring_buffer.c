#include "collections.h"
#include "mem.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool ring_buffer_new(RingBuffer *rb, void *backing, size_t backing_size,
                     size_t element_size) {
  if (!rb || !backing || !element_size || backing_size < element_size) {
    return false;
  }

  *rb = (RingBuffer){.backing = backing,
                     .backing_size = backing_size,
                     .element_size = element_size};
  return true;
}

void ring_buffer_clear(RingBuffer *rb) {
  if (!rb) {
    return;
  }
  rb->size = 0;
  rb->head = 0;
  rb->tail = 0;
}

size_t ring_buffer_size(const RingBuffer *rb) {
  if (!rb) {
    return 0;
  }
  return rb->size;
}

size_t ring_buffer_capacity(const RingBuffer *rb) {
  if (!rb || !rb->element_size) {
    return 0;
  }
  return rb->backing_size / rb->element_size;
}

bool ring_buffer_empty(const RingBuffer *rb) { return !rb || rb->size == 0; }

bool ring_buffer_full(const RingBuffer *rb) {
  if (!rb || !rb->element_size) {
    return false;
  }
  return rb->size == ring_buffer_capacity(rb);
}

bool ring_buffer_push(RingBuffer *rb, const void *element) {
  return ring_buffer_byte_write(rb, element, rb->element_size) ==
         rb->element_size;
}

bool ring_buffer_overwrite(RingBuffer *rb, const void *element) {
  return ring_buffer_byte_overwrite(rb, element, rb->element_size) ==
         rb->element_size;
}

bool ring_buffer_pop(RingBuffer *rb, void *out) {
  if (!rb) {
    return false;
  }
  return ring_buffer_byte_read(rb, out, rb->element_size) == rb->element_size;
}

bool ring_buffer_peek(const RingBuffer *rb, void *out) {
  if (!rb || !out || rb->size == 0) {
    return false;
  }

  const void *tail_ptr =
      (const void *)((uintptr_t)rb->backing + rb->tail * rb->element_size);
  memmove(out, tail_ptr, rb->element_size);
  return true;
}

size_t ring_buffer_byte_write(RingBuffer *rb, const void *data, size_t len) {
  if (!rb || !rb->element_size || (len != 0 && !data)) {
    return 0;
  }
  if (len % rb->element_size != 0) {
    return 0;
  }

  size_t capacity = ring_buffer_capacity(rb);
  size_t elements = len / rb->element_size;
  if (elements == 0) {
    return 0;
  }

  size_t space = capacity - rb->size;
  if (elements > space) {
    elements = space;
  }
  size_t bytes = elements * rb->element_size;
  if (bytes == 0) {
    return 0;
  }

  size_t first_bytes = (capacity - rb->head) * rb->element_size;
  if (first_bytes > bytes) {
    first_bytes = bytes;
  }
  memmove((uint8_t *)rb->backing + rb->head * rb->element_size, data,
          first_bytes);
  if (bytes > first_bytes) {
    memmove(rb->backing, (const uint8_t *)data + first_bytes,
            bytes - first_bytes);
  }

  rb->head = (rb->head + elements) % capacity;
  rb->size += elements;
  return bytes;
}

size_t ring_buffer_byte_overwrite(RingBuffer *rb, const void *data,
                                  size_t len) {
  if (!rb || !rb->element_size || (len != 0 && !data)) {
    return 0;
  }
  if (len % rb->element_size != 0) {
    return 0;
  }

  size_t capacity = ring_buffer_capacity(rb);
  if (capacity == 0) {
    return 0;
  }

  size_t elements = len / rb->element_size;
  if (elements == 0) {
    return 0;
  }

  if (elements >= capacity) {
    const uint8_t *source =
        (const uint8_t *)data + (elements - capacity) * rb->element_size;
    memmove(rb->backing, source, capacity * rb->element_size);
    rb->head = 0;
    rb->tail = 0;
    rb->size = capacity;
    return len;
  }

  size_t space = capacity - rb->size;
  if (elements > space) {
    size_t drop = elements - space;
    rb->tail = (rb->tail + drop) % capacity;
    rb->size -= drop;
  }

  size_t bytes = elements * rb->element_size;
  size_t first_bytes = (capacity - rb->head) * rb->element_size;
  if (first_bytes > bytes) {
    first_bytes = bytes;
  }
  memmove((uint8_t *)rb->backing + rb->head * rb->element_size, data,
          first_bytes);
  if (bytes > first_bytes) {
    memmove(rb->backing, (const uint8_t *)data + first_bytes,
            bytes - first_bytes);
  }

  rb->head = (rb->head + elements) % capacity;
  rb->size += elements;
  if (rb->size > capacity) {
    rb->size = capacity;
  }
  return len;
}

size_t ring_buffer_byte_read(RingBuffer *rb, void *data, size_t len) {
  if (!rb || !rb->element_size) {
    return 0;
  }
  if (len % rb->element_size != 0) {
    return 0;
  }

  size_t capacity = ring_buffer_capacity(rb);
  size_t elements = len / rb->element_size;
  if (elements == 0) {
    return 0;
  }
  if (elements > rb->size) {
    elements = rb->size;
  }

  size_t bytes = elements * rb->element_size;
  if (bytes == 0) {
    return 0;
  }

  if (data) {
    size_t first_bytes = (capacity - rb->tail) * rb->element_size;
    if (first_bytes > bytes) {
      first_bytes = bytes;
    }
    memmove(data, (const uint8_t *)rb->backing + rb->tail * rb->element_size,
            first_bytes);
    if (bytes > first_bytes) {
      memmove((uint8_t *)data + first_bytes, rb->backing, bytes - first_bytes);
    }
  }

  rb->tail = (rb->tail + elements) % capacity;
  rb->size -= elements;
  return bytes;
}

size_t ring_buffer_byte_peek(const RingBuffer *rb, void *data, size_t len) {
  if (!rb || !rb->element_size || (len != 0 && !data)) {
    return 0;
  }
  if (len % rb->element_size != 0) {
    return 0;
  }

  size_t capacity = ring_buffer_capacity(rb);
  size_t elements = len / rb->element_size;
  if (elements == 0) {
    return 0;
  }
  if (elements > rb->size) {
    elements = rb->size;
  }

  size_t bytes = elements * rb->element_size;
  if (bytes == 0) {
    return 0;
  }

  size_t first_bytes = (capacity - rb->tail) * rb->element_size;
  if (first_bytes > bytes) {
    first_bytes = bytes;
  }
  memmove(data,
          (const uint8_t *)rb->backing + rb->tail * rb->element_size,
          first_bytes);
  if (bytes > first_bytes) {
    memmove((uint8_t *)data + first_bytes, rb->backing,
            bytes - first_bytes);
  }

  return bytes;
}
