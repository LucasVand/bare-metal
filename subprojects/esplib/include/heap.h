/**
 * @file heap.h
 * @brief Allocate and release memory on the calling core.
 *
 * HP and LP have separate heaps. Free each allocation on the core that
 * created it. If another task uses the buffer, wait until it has finished
 * before freeing it. A core restart invalidates its heap allocations.
 *
 * Allocation and release temporarily mask local interrupts. Both take
 * O(F) time in the worst case, where F is the number of free regions.
 * For predictable timing, allocate buffers before entering a time-critical
 * section or use a @ref FixedBlockAllocator.
 *
 * @code{.c}
 * #include "heap.h"
 *
 * bool buffer_example(void) {
 *   unsigned char *buffer = heap_alloc(128);
 *   if (!buffer) return false;
 *
 *   buffer[0] = 0x42;
 *   // Finish using the buffer before releasing it.
 *   return heap_free(buffer);
 * }
 * @endcode
 */
#pragma once

#include "alloc.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief The local heap exposed through the @ref Allocator interface.
 *
 * Pass &HEAP_ALLOCATOR to functions that accept a const Allocator pointer.
 * The callbacks use the same heap as heap_alloc() and heap_free(), so
 * allocations can be released through either interface on the same core.
 */
extern const Allocator HEAP_ALLOCATOR;

/**
 * @brief Request a contiguous buffer from the local heap.
 *
 * @param size Number of usable bytes requested.
 * @return An 8-byte-aligned pointer to at least size uninitialized bytes,
 *         or NULL if size is zero or no sufficiently large region is available.
 *         Fragmentation can cause failure even with enough total free space.
 * @see heap_free()
 */
void *heap_alloc(size_t size);

/**
 * @brief Release a live allocation for reuse by the local heap.
 *
 * @param ptr Exact pointer returned by heap_alloc() or the local
 *            HEAP_ALLOCATOR allocation callback.
 * @return true on release, or false for NULL, an uninitialized heap,
 *         an out-of-range address or a misaligned pointer.
 * @warning A double free or an interior pointer can corrupt the heap.
 *          The return value cannot establish ownership.
 */
bool heap_free(void *ptr);
