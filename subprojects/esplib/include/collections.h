/**
 * @file collections.h
 * @brief Priority queues, FIFO queues, indexed sequences and intrusive lists.
 *
 * MinHeap, Queue and Vector copy fixed-size values. Copying a pointer leaves
 * ownership of its target with the caller. Supply a writable output buffer
 * large enough for one element, separate from the collection's storage.
 * Sizes and capacities count elements. Buffer lengths and element sizes use
 * bytes. Use sizeof(T) and suitably aligned storage for elements of type T.
 *
 * Fixed collections borrow their buffers. Dynamic collections start with zero
 * capacity and allocate on demand. Keep a custom Allocator and its context
 * alive until destruction. Its callbacks must honor the full requested size
 * and support releasing old buffers. Destroy a dynamic collection before
 * reinitializing it. Never copy a live owning collection by value.
 *
 * Unless documented otherwise, pass initialized, non-null collection pointers.
 * Synchronize shared access externally. See @ref alloc.h and @ref sync.h.
 *
 * Time bounds assume fixed-size elements and constant-time comparisons.
 * N is the element count and C is the current capacity. Add allocator costs
 * when a dynamic collection grows or releases storage. Creating and destroying
 * a collection otherwise take O(1) time.
 */
#pragma once

#include "alloc.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Priority queue that returns the minimum element under a comparator.
 *
 * Use a heap when the next item depends on priority rather than arrival time.
 * The comparator receives pointers to two elements and returns a negative
 * value if the first precedes the second, zero for a tie, or a positive value
 * otherwise. Equal priorities have no guaranteed removal order. Keep the
 * ordering consistent while elements are queued.
 *
 * Peek takes O(1). Push and pop take O(log N) unless a push grows the buffer.
 * For a fixed heap holding N elements, provide space for N + 1 elements.
 *
 * @code{.c}
 * #include "collections.h"
 *
 * static int compare_ints(const void *a, const void *b) {
 *   int x = *(const int *)a, y = *(const int *)b;
 *   return (x > y) - (x < y);
 * }
 *
 * bool heap_example(void) {
 *   int storage[3], later = 20, earlier = 5, next;
 *   MinHeap heap;
 *   min_heap_new(&heap, storage, sizeof storage, sizeof(int), compare_ints);
 *   return min_heap_push(&heap, &later) && min_heap_push(&heap, &earlier)
 *       && min_heap_pop(&heap, &next) && next == earlier;
 * }
 * @endcode
 */
typedef struct {
  void *backing;
  size_t backing_size;

  size_t element_size;
  size_t size;

  int (*cmp)(const void *, const void *);

  const Allocator *a;
} MinHeap;

/**
 * @brief Initialize a fixed-capacity heap.
 *
 * Capacity is floor(backing_size / element_size) minus one. A buffer of
 * one element has zero capacity. Invalid arguments leave the heap unchanged.
 *
 * @param heap Destination for the empty heap.
 * @param backing Caller-owned writable buffer.
 * @param backing_size Buffer length in bytes, at least element_size.
 * @param element_size Nonzero number of bytes per element.
 * @param cmp Non-null ordering function as described by MinHeap.
 */
void min_heap_new(MinHeap *heap, void *backing, size_t backing_size,
                  size_t element_size, int (*cmp)(const void *, const void *));

/**
 * @brief Initialize an empty heap using HEAP_ALLOCATOR.
 * @param heap Destination for the empty heap.
 * @param element_size Nonzero number of bytes per element.
 * @param cmp Non-null ordering function as described by MinHeap.
 */
void min_heap_new_dynamic(MinHeap *heap, size_t element_size,
                          int (*cmp)(const void *, const void *));

/**
 * @brief Initialize a growable heap with a custom allocator.
 * @param heap Destination for the empty heap.
 * @param element_size Nonzero number of bytes per element.
 * @param cmp Non-null ordering function as described by MinHeap.
 * @param a Borrowed allocator with working alloc and free callbacks.
 */
void min_heap_new_dynamic_allocator(MinHeap *heap, size_t element_size,
                                    int (*cmp)(const void *, const void *),
                                    const Allocator *a);

/**
 * @brief Request room for at least capacity elements without changing size.
 *
 * Takes O(1) if capacity suffices and O(C) when growing. Failure leaves
 * the existing heap intact.
 *
 * @param heap Initialized heap.
 * @param capacity Desired total element count, including current entries.
 * @return true if sufficient capacity is available. Returns false if a fixed
 *         heap would need to grow, the size overflows or allocation fails.
 */
bool min_heap_reserve(MinHeap *heap, size_t capacity);

/**
 * @brief Release dynamic storage and clear the heap state.
 * @param heap Heap to destroy, or NULL. Caller-owned storage is never freed.
 */
void min_heap_destroy(MinHeap *heap);

/**
 * @brief Count stored elements in O(1) time.
 * @param heap Initialized heap.
 * @return Number of elements currently stored.
 */
size_t min_heap_size(const MinHeap *heap);

/**
 * @brief Get the byte size of one element in O(1) time.
 * @param heap Initialized heap.
 * @return Size of one element in bytes.
 */
size_t min_heap_element_size(const MinHeap *heap);

/**
 * @brief Get the usable element capacity in O(1) time.
 * @param heap Initialized heap.
 * @return Total elements that fit without growth.
 */
size_t min_heap_capacity(const MinHeap *heap);

/**
 * @brief Copy a value into the heap in O(log N) time, or O(N) on growth.
 * @param heap Initialized heap.
 * @param element Pointer to one readable value.
 * @return true on insertion, or false if full and unable to grow.
 */
bool min_heap_push(MinHeap *heap, const void *element);

/**
 * @brief Remove and copy the minimum value in O(log N) time.
 * @param heap Initialized heap.
 * @param out Destination for one element.
 * @return true on success, or false for an empty heap with out unchanged.
 */
bool min_heap_pop(MinHeap *heap, void *out);

/**
 * @brief Copy the minimum value in O(1) time.
 *
 * The heap remains unchanged.
 *
 * @param heap Initialized heap.
 * @param out Destination for one element.
 * @return true on success, or false for an empty heap with out unchanged.
 */
bool min_heap_peek(const MinHeap *heap, void *out);

/**
 * @brief First-in, first-out queue for passing values in arrival order.
 *
 * Push and pop never wait for space or data. A fixed queue rejects a push
 * when full. A dynamic queue can grow. Pop takes O(1), and push takes O(1)
 * amortized with O(N) worst-case time on growth.
 *
 * @code{.c}
 * #include "collections.h"
 *
 * bool queue_example(void) {
 *   Queue queue;
 *   int storage[2], first = 10, second = 20, received;
 *   if (!queue_new(&queue, storage, sizeof storage, sizeof(int))) return false;
 *   return queue_push(&queue, &first) && queue_push(&queue, &second)
 *       && queue_pop(&queue, &received) && received == first;
 * }
 * @endcode
 */
typedef struct {
  void *backing;
  size_t backing_size;
  size_t element_size;
  size_t size;
  size_t head;
  size_t tail;
  const Allocator *a;
} Queue;

/**
 * @brief Initialize a fixed queue with one slot per complete element.
 * @param queue Destination for the empty queue.
 * @param backing Caller-owned writable buffer.
 * @param backing_size Buffer length in bytes, at least element_size.
 * @param element_size Nonzero number of bytes per element.
 * @return false for null pointers, zero element size or insufficient space.
 *         Otherwise returns true.
 */
bool queue_new(Queue *queue, void *backing, size_t backing_size,
               size_t element_size);

/**
 * @brief Initialize an empty queue using HEAP_ALLOCATOR.
 * @param queue Destination for the empty queue.
 * @param element_size Nonzero number of bytes per element.
 * @return true on success, or false for a null queue or zero element size.
 */
bool queue_new_dynamic(Queue *queue, size_t element_size);

/**
 * @brief Initialize a growable queue with a custom allocator.
 * @param queue Destination for the empty queue.
 * @param element_size Nonzero number of bytes per element.
 * @param a Borrowed allocator with working alloc and free callbacks.
 * @return false for a null queue, zero element size, missing allocator or
 *         missing callback. Otherwise returns true.
 */
bool queue_new_dynamic_allocator(Queue *queue, size_t element_size,
                                 const Allocator *a);

/**
 * @brief Request capacity without changing the size or FIFO order.
 *
 * Takes O(1) without growth and O(N) with growth. Failure preserves all
 * entries.
 *
 * @param queue Initialized queue.
 * @param capacity Desired total number of elements.
 * @return true if capacity suffices after the call. Returns false for NULL,
 *         insufficient fixed capacity, overflow or allocation failure.
 */
bool queue_reserve(Queue *queue, size_t capacity);

/**
 * @brief Release dynamic storage and clear the queue state.
 * @param queue Queue to destroy, or NULL. Caller-owned storage is never freed.
 */
void queue_destroy(Queue *queue);

/**
 * @brief Count queued elements in O(1) time.
 * @param queue Initialized queue.
 * @return Current element count, or zero for NULL.
 */
size_t queue_size(Queue *queue);

/**
 * @brief Get the queue capacity in O(1) time.
 * @param queue Initialized queue.
 * @return Number of elements that fit without growth, or zero for NULL.
 */
size_t queue_capacity(Queue *queue);

/**
 * @brief Append a copy of one value to the queue.
 * @param queue Initialized queue.
 * @param element Pointer to the value to copy. The caller may reuse it
 * afterward.
 * @return true on success, or false for null arguments or a full queue that
 *         cannot grow. Existing entries are preserved.
 */
bool queue_push(Queue *queue, void *element);

/**
 * @brief Remove the oldest value in O(1) time.
 * @param queue Initialized queue.
 * @param out Destination for the removed value.
 * @return true on success. Null arguments or an empty queue return false
 *         without writing to out.
 */
bool queue_pop(Queue *queue, void *out);

/**
 * @brief Fixed-capacity ring buffer with FIFO ordering.
 *
 * A ring buffer borrows its backing storage and never grows. Push appends at
 * the head and pop removes from the tail. When the buffer is full, push fails
 * unless overwrite is requested, in which case the oldest value is replaced.
 *
 * Use a ring buffer when a fixed amount of storage must absorb bursts without
 * allocation. Sizes and capacities count elements.
 *
 * @code{.c}
 * #include "collections.h"
 *
 * bool ring_buffer_example(void) {
 *   RingBuffer buffer;
 *   int storage[4], value = 10, received;
 *   if (!ring_buffer_new(&buffer, storage, sizeof storage, sizeof(int))) {
 *     return false;
 *   }
 *   return ring_buffer_push(&buffer, &value)
 *       && ring_buffer_pop(&buffer, &received) && received == value;
 * }
 * @endcode
 */
typedef struct {
  void *backing;
  size_t backing_size;

  size_t element_size;
  size_t size;
  size_t head;
  size_t tail;
} RingBuffer;

/**
 * @brief Initialize a fixed ring buffer with one slot per complete element.
 *
 * The buffer is borrowed and is not owned by this collection thus it must live
 * at least at long as the ring buffer. Invalid arguments leave the destination
 * unchanged.
 *
 * @param rb Destination for the empty ring buffer.
 * @param backing Caller-owned writable buffer.
 * @param backing_size Buffer length in bytes, at least element_size.
 * @param element_size Nonzero number of bytes per element.
 * @return true on success, or false for null pointers, zero element size or
 *         insufficient space.
 */
bool ring_buffer_new(RingBuffer *rb, void *backing, size_t backing_size,
                     size_t element_size);

/**
 * @brief Discard all values in O(1) time.
 * @param rb Initialized ring buffer, or NULL.
 */
void ring_buffer_clear(RingBuffer *rb);

/**
 * @brief Count stored elements in O(1) time.
 * @param rb Initialized ring buffer.
 * @return Current element count, or zero for NULL.
 */
size_t ring_buffer_size(const RingBuffer *rb);

/**
 * @brief Get the ring buffer capacity in O(1) time.
 * @param rb Initialized ring buffer.
 * @return Number of elements that fit, or zero for NULL.
 */
size_t ring_buffer_capacity(const RingBuffer *rb);

/**
 * @brief Check whether the ring buffer is empty in O(1) time.
 * @param rb Initialized ring buffer.
 * @return true when there are no elements.
 */
bool ring_buffer_empty(const RingBuffer *rb);

/**
 * @brief Check whether the next append requires overwriting in O(1) time.
 * @param rb Initialized ring buffer.
 * @return true when size equals capacity.
 */
bool ring_buffer_full(const RingBuffer *rb);

/**
 * @brief Append a copy when space is available.
 * @param rb Initialized ring buffer.
 * @param element Pointer to one value. The caller may reuse it afterward.
 * @return true on success, or false for null arguments, an invalid buffer or a
 *         full ring buffer. Existing values are preserved.
 */
bool ring_buffer_push(RingBuffer *rb, const void *element);

/**
 * @brief Append a copy, replacing the oldest value if necessary.
 * @param rb Initialized ring buffer.
 * @param element Pointer to one value. The caller may reuse it afterward.
 * @return true on success, or false for null arguments or an invalid buffer.
 */
bool ring_buffer_overwrite(RingBuffer *rb, const void *element);

/**
 * @brief Remove the oldest value in O(1) time, optionally discarding it.
 * @param rb Initialized ring buffer.
 * @param out Destination for one element. May be NULL to discard the value
 *     without copying it.
 * @return true on success, or false for a null ring buffer or an empty buffer.
 */
bool ring_buffer_pop(RingBuffer *rb, void *out);

/**
 * @brief Copy the oldest value without removing it in O(1) time.
 * @param rb Initialized ring buffer.
 * @param out Destination for one element.
 * @return true on success, or false for null arguments or an empty buffer.
 */
bool ring_buffer_peek(const RingBuffer *rb, void *out);

/**
 * @brief Copy bytes into a byte-sized ring buffer without overwriting.
 * @param rb Initialized ring buffer with element_size 1.
 * @param data Source bytes. May be NULL when len is zero.
 * @param len Number of bytes to copy.
 * @return Number of bytes actually stored. Returns zero for invalid arguments,
 *         a non-byte element size, or a full buffer.
 */
size_t ring_buffer_byte_write(RingBuffer *rb, const void *data, size_t len);

/**
 * @brief Copy bytes into a byte-sized ring buffer, overwriting oldest bytes.
 * @param rb Initialized ring buffer with element_size 1.
 * @param data Source bytes. May be NULL when len is zero.
 * @param len Number of bytes to copy.
 * @return len on success, or zero for invalid arguments or a non-byte element
 *         size. All requested bytes are retained in the final buffer contents.
 */
size_t ring_buffer_byte_overwrite(RingBuffer *rb, const void *data, size_t len);

/**
 * @brief Remove bytes from a byte-sized ring buffer, optionally discarding
 *     them.
 * @param rb Initialized ring buffer with element_size 1.
 * @param data Destination bytes. May be NULL to discard up to len bytes
 *     without copying them. May also be NULL when len is zero.
 * @param len Maximum number of bytes to remove; must be a multiple of the
 *     buffer element size.
 * @return Number of bytes actually removed, which may be less than len when
 *     the buffer is partially full. Returns zero for invalid arguments or an
 *     empty buffer.
 */
size_t ring_buffer_byte_read(RingBuffer *rb, void *data, size_t len);

/**
 * @brief Copy bytes from the oldest position without removing them.
 * @param rb Initialized ring buffer.
 * @param data Destination bytes. May be NULL when len is zero.
 * @param len Number of bytes to peek; must be a multiple of element_size.
 * @return Number of bytes copied, which may be less than len when the buffer
 *         is partially full. Returns zero for invalid arguments or an empty
 *         buffer.
 */
size_t ring_buffer_byte_peek(const RingBuffer *rb, void *data, size_t len);

/**
 * @brief Ordered sequence with zero-based indexing and contiguous storage.
 *
 * Indexing and removing the last element take O(1). Appending takes O(1)
 * amortized and O(N) on growth. Inserting or removing at the front takes O(N).
 * Reserve space before taking pointers that must survive later appends.
 *
 * @warning Keep capacity times element size representable in size_t, including
 * automatic capacity doubling. Vector growth does not check for overflow.
 *
 * @code{.c}
 * #include "collections.h"
 *
 * bool vector_example(void) {
 *   Vector values;
 *   vector_new_dynamic(&values, sizeof(int));
 *   vector_reserve(&values, 2);
 *   int a = 10, b = 20;
 *   bool ok = vector_push(&values, &a) && vector_insert(&values, 0, &b);
 *   int *first = vector_index(&values, 0);
 *   ok = ok && first && *first == b;
 *   vector_destroy(&values);
 *   return ok;
 * }
 * @endcode
 */
typedef struct {
  void *backing;
  size_t backing_size;

  size_t element_size;
  size_t size;

  const Allocator *a;
} Vector;

/**
 * @brief Initialize a fixed vector with one slot per complete element.
 *
 * Invalid arguments leave the destination unchanged.
 *
 * @param v Destination for the empty vector.
 * @param backing Caller-owned writable buffer.
 * @param backing_size Buffer length in bytes, at least element_size.
 * @param element_size Nonzero number of bytes per element.
 */
void vector_new(Vector *v, void *backing, size_t backing_size,
                size_t element_size);

/**
 * @brief Initialize an empty vector using HEAP_ALLOCATOR.
 * @param v Destination for the empty vector.
 * @param element_size Nonzero number of bytes per element.
 */
void vector_new_dynamic(Vector *v, size_t element_size);

/**
 * @brief Initialize a growable vector with a custom allocator.
 *
 * The free callback must accept NULL when destroying a vector that
 * has never allocated storage.
 *
 * @param v Destination for the empty vector.
 * @param element_size Nonzero number of bytes per element.
 * @param a Borrowed allocator with working alloc and free callbacks.
 */
void vector_new_dynamic_allocator(Vector *v, size_t element_size,
                                  const Allocator *a);

/**
 * @brief Append a copy of one value.
 * @param v Initialized vector.
 * @param e Pointer to one value, which may be an existing vector element.
 * @return true on success, or false for null arguments or insufficient capacity
 *         when growth is unavailable or fails.
 */
bool vector_push(Vector *v, const void *e);

/**
 * @brief Remove the last value in O(1) time.
 * @param v Initialized vector.
 * @param out Destination for the removed value.
 * @return true on success, or false for null arguments or an empty vector.
 */
bool vector_pop(Vector *v, void *out);

/**
 * @brief Insert a copy before idx, preserving the order of existing values.
 *
 * Takes O(1 + N - idx) without growth and O(N) with growth.
 *
 * @param v Initialized vector.
 * @param idx Position from zero through vector_size(v) inclusive. The end
 * appends.
 * @param e Pointer to one value, which may be an existing vector element.
 * @return false for null arguments, an invalid position or insufficient
 * capacity. Otherwise returns true.
 */
bool vector_insert(Vector *v, size_t idx, const void *e);

/**
 * @brief Remove a value and preserve the order of the remaining values.
 *
 * Takes O(N - idx) time. Capacity stays unchanged.
 *
 * @param v Initialized vector.
 * @param idx Position less than vector_size(v).
 * @param out Destination for the removed value.
 * @return true on success, or false for null arguments or an invalid index.
 */
bool vector_remove(Vector *v, size_t idx, void *out);

/**
 * @brief Discard all values in O(1) time while retaining capacity.
 * @param v Initialized vector.
 */
void vector_clear(Vector *v);

/**
 * @brief Request space for a total element count without changing size.
 *
 * Check vector_capacity() afterward. A fixed vector or a failed allocation
 * leaves capacity unchanged. Takes O(1) without growth and O(C) with growth.
 *
 * @param v Initialized vector.
 * @param elements Desired total capacity in elements.
 */
void vector_reserve(Vector *v, size_t elements);

/**
 * @brief Release the backing allocation of a dynamic vector.
 *
 * Call once. Reinitialize before using the vector again, including before
 * calling vector_destroy() again.
 *
 * @param v Initialized vector. Caller-provided storage remains caller-owned.
 */
void vector_destroy(Vector *v);

/**
 * @brief Get the vector capacity in O(1) time.
 * @param v Initialized vector.
 * @return Number of elements that fit without growth.
 */
size_t vector_capacity(const Vector *v);

/**
 * @brief Count stored elements in O(1) time.
 * @param v Initialized vector.
 * @return Current number of elements.
 */
size_t vector_size(const Vector *v);

/**
 * @brief Check whether the vector is empty in O(1) time.
 * @param v Initialized vector.
 * @return true when there are no elements.
 */
bool vector_empty(const Vector *v);

/**
 * @brief Check whether the next append requires more capacity in O(1) time.
 * @param v Initialized vector.
 * @return true when size equals capacity, including when both are zero.
 *         A dynamic vector can still grow on its next insertion.
 */
bool vector_full(const Vector *v);

/**
 * @brief Borrow a pointer to a stored value in O(1) time.
 *
 * Growth, clearing and destruction invalidate all element pointers. After
 * inserting or removing, reacquire pointers at and after the affected index.
 *
 * @param v Initialized vector.
 * @param idx Zero-based element index.
 * @return Pointer to the element, or NULL if idx is outside the current size.
 */
void *vector_index(const Vector *v, size_t idx);

/**
 * @brief Embed this node in an object to put it on a singly linked list.
 *
 * Initialize a LinkedListNode pointer to NULL and pass its address to ll_*.
 * The caller owns each object and must keep it at a stable address until
 * detached. Use a separate node for each simultaneous list membership.
 * Peeking and popping take O(1). Appending, sorted insertion, removal by
 * pointer and counting take O(N) in the worst case.
 *
 * @code{.c}
 * #include "collections.h"
 *
 * bool list_example(void) {
 *   typedef struct { int id; LinkedListNode link; } Job;
 *   Job job = {.id = 7};
 *   LinkedListNode *head = NULL;
 *   ll_push(&head, &job.link);
 *   LinkedListNode *node = ll_pop(&head);
 *   return node && LINKED_LIST_LINK_TO_CONTAINER(node, Job, link) == &job;
 * }
 * @endcode
 */
typedef struct LinkedListNode_s {
  struct LinkedListNode_s *next;
} LinkedListNode;

/**
 * @brief Declare a comparator parameter named cmp for sorted insertion.
 *
 * Return a negative value when a precedes b, zero for equal priority, or
 * a positive value when a follows b. Keep ordering keys stable while linked.
 */
#define LINKED_LIST_CMP_FN_TYPE                                                \
  int (*cmp)(const LinkedListNode *a, const LinkedListNode *b)

/**
 * @brief Recover the object that owns an embedded node in O(1) time.
 * @param ptr Non-null pointer to the specified member of a live object.
 * @param type Type of the enclosing object.
 * @param member Name of the embedded node field.
 * @return Pointer to the enclosing object. Check an empty peek or pop before
 * use.
 */
#define LINKED_LIST_LINK_TO_CONTAINER(ptr, type, member)                       \
  ((type *)((char *)(ptr) - offsetof(type, member)))

/**
 * @brief Append a node in O(N) time.
 *
 * Null arguments or a node already in this list are ignored.
 *
 * @param head Address of the list head pointer. An empty list has *head ==
 * NULL.
 * @param new_node Detached node to append.
 */
void ll_push(LinkedListNode **head, LinkedListNode *new_node);

/**
 * @brief Insert after all equal keys in O(N) worst-case time.
 *
 * The list must already be sorted with this comparator. Null arguments
 * are ignored. Reinserting a linked node can corrupt the list.
 *
 * @param head Address of the list head pointer. An empty list has *head ==
 * NULL.
 * @param new_node Detached node to insert.
 * @param cmp Comparator used to order the existing list.
 */
void ll_push_sorted(LinkedListNode **head, LinkedListNode *new_node,
                    LINKED_LIST_CMP_FN_TYPE);

/**
 * @brief Detach a member by pointer identity in O(N) worst-case time.
 *
 * Null arguments and absent nodes leave the list unchanged.
 *
 * @param head Address of the list head pointer. An empty list has *head ==
 * NULL.
 * @param to_remove Node to detach. Its next pointer becomes NULL on success.
 */
void ll_remove(LinkedListNode **head, LinkedListNode *to_remove);

/**
 * @brief Borrow the first node without removing it in O(1) time.
 * @param head Address of the list head pointer. An empty list has *head ==
 * NULL.
 * @return First node, or NULL for an empty list or null head.
 */
LinkedListNode *ll_peek(LinkedListNode **head);

/**
 * @brief Detach the first node in O(1) time.
 * @param head Address of the list head pointer. An empty list has *head ==
 * NULL.
 * @return Detached node ready for reuse, or NULL for an empty list or null
 * head.
 */
LinkedListNode *ll_pop(LinkedListNode **head);

/**
 * @brief Count all members in O(N) time.
 * @param head Address of the list head pointer. An empty list has *head ==
 * NULL.
 * @return Number of members, or zero for a null head.
 */
size_t ll_size(LinkedListNode **head);

/**
 * @brief Check for an empty list in O(1) time.
 * @param head Address of the list head pointer. An empty list has *head ==
 * NULL.
 * @return true for an empty list or null head.
 */
bool ll_is_empty(LinkedListNode **head);

/**
 * @brief Embed this node for constant-time removal of a known list member.
 *
 * Initialize a dedicated head with dll_new(). Keep the head and all linked
 * objects at stable addresses. The head represents the list and must never
 * be passed to dll_remove(). Zero-initialize each embedded node before use.
 * The caller owns all objects. Detach nodes before reusing or releasing them.
 *
 * Appending, peeking, popping and removing a known node take O(1).
 * Sorted insertion and counting take O(N) in the worst case.
 *
 * @code{.c}
 * #include "collections.h"
 *
 * typedef struct { int id; DoubleLinkedListNode link; } Request;
 * DLL_DEFINE_NODE_OPERATION(pop, Request, link)
 *
 * bool double_list_example(void) {
 *   DoubleLinkedListNode head;
 *   dll_new(&head);
 *   Request request = {.id = 7};
 *   dll_push(&head, &request.link);
 *   Request *next = dll_pop_Request_link(&head);
 *   return next == &request && dll_is_empty(&head);
 * }
 * @endcode
 */
typedef struct DoubleLinkedListNode_s {
  struct DoubleLinkedListNode_s *next;
  struct DoubleLinkedListNode_s *prev;
} DoubleLinkedListNode;

/**
 * @brief Declare a comparator parameter named cmp for sorted insertion.
 *
 * Return a negative value when a precedes b, zero for equal priority, or
 * a positive value when a follows b. Keep ordering keys stable while linked.
 */
#define DOUBLE_LINKED_LIST_CMP_FN_TYPE                                         \
  int (*cmp)(const DoubleLinkedListNode *a, const DoubleLinkedListNode *b)

/**
 * @brief Recover the owner of an embedded doubly linked node.
 * @see LINKED_LIST_LINK_TO_CONTAINER for arguments and pointer requirements.
 */
#define DOUBLE_LINKED_LIST_TO_CONTAINER LINKED_LIST_LINK_TO_CONTAINER

/**
 * @brief Initialize an empty doubly linked list in O(1) time.
 *
 * Detach all existing members before reinitializing a head.
 *
 * @param head Dedicated head object, or NULL to do nothing.
 */
void dll_new(DoubleLinkedListNode *head);

/**
 * @brief Append a node in O(1) time.
 *
 * Null arguments or a node with either link set are ignored.
 *
 * @param head Dedicated head initialized by dll_new().
 * @param new_node Detached node to append.
 */
void dll_push(DoubleLinkedListNode *head, DoubleLinkedListNode *new_node);

/**
 * @brief Insert after all equal keys in O(N) worst-case time.
 *
 * The list must already be sorted with this comparator. Null arguments
 * are ignored. Both links of new_node must be NULL.
 *
 * @param head Dedicated head initialized by dll_new().
 * @param new_node Detached node to insert.
 * @param cmp Comparator used to order the existing list.
 */
void dll_push_sorted(DoubleLinkedListNode *head, DoubleLinkedListNode *new_node,
                     DOUBLE_LINKED_LIST_CMP_FN_TYPE);

/**
 * @brief Detach a known member in O(1) time and clear both links.
 *
 * Never pass the list head. The enclosing object remains caller-owned.
 *
 * @param node Member to remove. NULL and detached nodes are ignored.
 */
void dll_remove(DoubleLinkedListNode *node);

/**
 * @brief Borrow the first node without removing it in O(1) time.
 * @param head Dedicated head initialized by dll_new().
 * @return First node, or NULL for an empty list or null head.
 */
DoubleLinkedListNode *dll_peek(const DoubleLinkedListNode *head);

/**
 * @brief Detach the first node in O(1) time.
 * @param head Dedicated head initialized by dll_new().
 * @return Detached node ready for reuse, or NULL for an empty list or null
 * head.
 */
DoubleLinkedListNode *dll_pop(DoubleLinkedListNode *head);

/**
 * @brief Count all members in O(N) time.
 * @param head Dedicated head initialized by dll_new().
 * @return Number of members, or zero for a null head.
 */
size_t dll_size(const DoubleLinkedListNode *head);

/**
 * @brief Check for an empty list in O(1) time.
 * @param head Dedicated head initialized by dll_new().
 * @return true for an empty list or null head.
 */
bool dll_is_empty(const DoubleLinkedListNode *head);

/**
 * @brief Define a typed peek or pop function at file scope.
 *
 * The generated dll_Operation_Type_Member(head) accepts a list head and
 * returns a pointer to the enclosing object or NULL when empty. Both
 * operations take O(1). See DoubleLinkedListNode for a complete example.
 *
 * @param Operation Use peek to keep the member linked or pop to detach it.
 * @param Type Typedef name of the enclosing object.
 * @param Member Name of its embedded DoubleLinkedListNode field.
 */
#define DLL_DEFINE_NODE_OPERATION(Operation, Type, Member)                     \
  static inline Type *dll_##Operation##_##Type##_##Member(                     \
      DoubleLinkedListNode *head) {                                            \
    DoubleLinkedListNode *node = dll_##Operation(head);                        \
    return node ? DOUBLE_LINKED_LIST_TO_CONTAINER(node, Type, Member) : NULL;  \
  }
