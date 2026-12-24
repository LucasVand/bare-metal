#include "heap.h"
#include "alloc.h"
#include "collections.h"
#include "mem.h"
#include <stddef.h>
#include <stdint.h>

static bool vector_grow(Vector *v, size_t new_capacity) {
  if (new_capacity == 0) {
    new_capacity = 2;
  }
  size_t new_size = new_capacity * v->element_size;
  void *new_allocation = v->a->alloc(v->a->ctx, new_size);
  if (new_allocation == NULL) {
    return false;
  }

  memcpy(new_allocation, v->backing, v->backing_size);

  if (v->backing) {
    v->a->free(v->a->ctx, v->backing);
  }

  v->backing = new_allocation;
  v->backing_size = new_size;
  return true;
}
static inline bool vector_dynamic(Vector *v) { return v->a != NULL; }
static void *vector_index_unchecked(const Vector *v, size_t idx) {
  return (void *)((uintptr_t)v->backing + idx * v->element_size);
}

void vector_new(Vector *v, void *backing, size_t backing_size,
                size_t element_size) {
  if (!v || !backing || !backing_size || !element_size ||
      backing_size < element_size) {
    return;
  }
  v->backing = backing;
  v->backing_size = backing_size;
  v->element_size = element_size;
  v->size = 0;
  v->a = NULL;
}
void vector_new_dynamic(Vector *v, size_t element_size) {
  vector_new_dynamic_allocator(v, element_size, &HEAP_ALLOCATOR);
}
void vector_new_dynamic_allocator(Vector *v, size_t element_size,
                                  const Allocator *a) {
  if (!v || !element_size || !a) {
    return;
  }
  v->element_size = element_size;
  v->backing_size = 0;
  v->backing = NULL;
  v->a = a;
  v->size = 0;
}

bool vector_push(Vector *v, const void *e) {
  if (!v || !e) {
    return false;
  }
  size_t e_index = -1;
  if (e >= v->backing && e < v->backing + v->backing_size) {
    e_index = ((uintptr_t)e - (uintptr_t)v->backing) / v->element_size;
  }
  if (vector_dynamic(v) && vector_full(v)) {
    vector_grow(v, vector_capacity(v) * 2);
  }
  if (vector_full(v)) {
    return false;
  }

  void *ptr = vector_index_unchecked(v, v->size);
  if (e_index != -1) {
    memcpy(ptr, vector_index_unchecked(v, e_index), v->element_size);
  } else {
    memcpy(ptr, e, v->element_size);
  }
  v->size += 1;

  return true;
}

bool vector_pop(Vector *v, void *out) {
  if (!v || vector_empty(v) || !out) {
    return false;
  }
  void *ptr = vector_index(v, v->size - 1);
  memcpy(out, ptr, v->element_size);
  v->size -= 1;
  return true;
}
bool vector_insert(Vector *v, size_t idx, const void *e) {
  if (!v || !e || idx > v->size) {
    return false;
  }
  size_t e_index = -1;
  // e is in the vector we need to remember it as an index
  if (e >= v->backing && e < v->backing + v->backing_size) {
    e_index = ((uintptr_t)e - (uintptr_t)v->backing) / v->element_size;
    // e is going to be shifted over
    if (e_index >= idx) {
      e_index += 1;
    }
  }
  if (vector_dynamic(v) && vector_full(v)) {
    vector_grow(v, vector_capacity(v) * 2);
  }
  if (vector_full(v)) {
    return false;
  }

  void *ptr = vector_index_unchecked(v, idx);
  void *new_place = (void *)((uintptr_t)ptr + v->element_size);
  size_t move_size = (v->size - idx) * v->element_size;
  memmove(new_place, ptr, move_size);

  if (e_index != -1) {
    memcpy(ptr, vector_index_unchecked(v, e_index), v->element_size);
  } else {
    memcpy(ptr, e, v->element_size);
  }

  v->size += 1;

  return true;
}
bool vector_remove(Vector *v, size_t idx, void *out) {
  if (!v || !out || idx >= v->size) {
    return false;
  }
  void *ptr = vector_index_unchecked(v, idx + 1);
  void *new_place = vector_index_unchecked(v, idx);
  memcpy(out, new_place, v->element_size);

  size_t move_size = (v->size - idx - 1) * v->element_size;

  memmove(new_place, ptr, move_size);
  v->size -= 1;

  return true;
}

void vector_clear(Vector *v) { v->size = 0; }
void vector_reserve(Vector *v, size_t elements) {
  if (elements <= vector_capacity(v)) {
    return;
  }
  if (vector_dynamic(v)) {
    vector_grow(v, elements);
  }
}

void vector_destroy(Vector *v) {
  if (vector_dynamic(v)) {
    v->a->free(v->a->ctx, v->backing);
  }
}

size_t vector_capacity(const Vector *v) {
  return v->backing_size / v->element_size;
}
size_t vector_size(const Vector *v) { return v->size; }
bool vector_empty(const Vector *v) { return v->size == 0; }
bool vector_full(const Vector *v) { return v->size == vector_capacity(v); }

void *vector_index(const Vector *v, size_t idx) {
  if (idx >= v->size) {
    return NULL;
  }
  return vector_index_unchecked(v, idx);
}
