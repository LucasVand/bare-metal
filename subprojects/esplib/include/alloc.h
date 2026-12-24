/**
 * @file alloc.h
 * @brief Fixed-block pools, first-fit allocation, and fixed-capacity arenas.
 *
 * Use a fixed-block for equal-sized objects, first-fit for variable-sized
 * objects with independent lifetimes, and an arena for objects released
 * together.
 *
 * Keep each allocator and its backing storage alive for as long as
 * any allocation or Allocator view refers to them. Do not copy live allocator
 * state or overlap it with its backing buffer. The concrete allocators provide
 * no locking. Use @ref sync.h to serialize access to a shared instance.
 * Sizes are in bytes unless a function explicitly counts blocks.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief A non-owning interface for requesting and releasing memory.
 *
 * Pass an Allocator to code that should work with different storage policies.
 * Copying the interface shares the same allocator. Keep its context and
 * backing storage alive until all clients have finished using them. If a
 * client saves a pointer to the interface, keep that interface alive too.
 *
 * Choose an allocator that meets the client's size, alignment and release
 * requirements. A fixed-block pool always returns one block, even when the
 * request exceeds its size. An arena releases allocations together on reset.
 *
 * @par Time complexity
 * Calling a callback adds O(1) overhead. The selected allocator determines
 * the total cost of allocation and release.
 *
 * @code{.c}
 * #include "alloc.h"
 *
 * bool buffer_example(void) {
 *   unsigned char storage[256];
 *   FitFirstAllocator pool;
 *   if (!ff_new(&pool, storage, sizeof storage)) return false;
 *
 *   Allocator a = ff_to_allocator(&pool);
 *   unsigned char *buffer = a.alloc(a.ctx, 64);
 *   if (!buffer) return false;
 *   buffer[0] = 42;
 *   return a.free(a.ctx, buffer);
 * }
 * @endcode
 *
 * @see fb_to_allocator(), ff_to_allocator(), arena_to_allocator()
 */
typedef struct {
  /** Opaque context. Pass this value unchanged to both callbacks. */
  void *ctx;

  /**
   * @brief Request uninitialized storage.
   * @param ctx Context from this interface.
   * @param size Requested byte count. For a pool, stay within one block.
   * @return A pointer with the allocator's alignment, or NULL on failure.
   */
  void *(*alloc)(void *ctx, size_t size);

  /**
   * @brief Release a single allocation when supported.
   * @param ctx Context from the interface that issued the allocation.
   * @param ptr Exact pointer to a live allocation from that allocator.
   * @return true if released. The pointer is then invalid. Returns false
   *         if release fails or is unsupported, as with arena_to_allocator().
   */
  bool (*free)(void *ctx, void *ptr);
} Allocator;

/**
 * @brief Define an adapter from a typed allocator to the Allocator interface.
 *
 * Invoke once at file scope in a C source file to define Name_to_allocator().
 * The returned view borrows the supplied context.
 *
 * @param Name Prefix for the generated function names.
 * @param Type Concrete allocator type, without the pointer suffix.
 * @param Alloc Callback accepting (Type *, size_t) and returning void *.
 * @param Free Callback accepting (Type *, void *) and returning bool.
 */
#define DEFINE_TO_ALLOCATOR(Name, Type, Alloc, Free)                           \
  static inline void *Name##_alloc_wrapper(void *ctx, size_t size) {           \
    return Alloc((Type *)ctx, size);                                           \
  }                                                                            \
                                                                               \
  static inline bool Name##_free_wrapper(void *ctx, void *ptr) {               \
    return Free((Type *)ctx, ptr);                                             \
  }                                                                            \
                                                                               \
  Allocator Name##_to_allocator(Type *ctx) {                                   \
    return (Allocator){.ctx = ctx,                                             \
                       .alloc = Name##_alloc_wrapper,                          \
                       .free = Name##_free_wrapper};                           \
  }

typedef struct {
  union {
    void *next;
    void *buf;
  };
} FixedBlockAllocation;

/**
 * @brief Pool of equal-sized blocks.
 *
 * Use this pool when all requests fit one block and predictable allocation
 * time matters. A pool of N blocks supports N simultaneous allocations.
 * Free individual blocks in any order with fb_free().
 *
 * Will align backing to the minimum alignment requirements (C6 - 8 bytes). Each
 * block is aligned to _Alignof(FixedBlockAllocation). Leading padding
 * and rounding the block size up to this alignment can reduce capacity.
 * For stricter alignment, align the buffer and use a block size that is a
 * multiple of the required alignment.

 *
 * @par Time complexity
 * Initialization takes O(N). Allocation, release, size and capacity queries
 * each take O(1) always.
 *
 * @code{.c}
 * #include "alloc.h"
 *
 * bool packet_pool_example(void) {
 *   unsigned char storage[4][32];
 *   FixedBlockAllocator pool;
 *   if (fb_new(&pool, storage, sizeof storage, sizeof storage[0]) != 4)
 *     return false;
 *
 *   unsigned char *packet = fb_alloc(&pool);
 *   if (!packet) return false;
 *   packet[0] = 0x42;
 *   // Returning the packet makes its slot available immediately.
 *   return fb_free(&pool, packet) && fb_size(&pool) == 0;
 * }
 * @endcode
 */
typedef struct {
  FixedBlockAllocation *free_list;
  size_t block_size;
  void *buf;
  size_t buf_size;
  size_t size;
} FixedBlockAllocator;

/**
 * @brief Create a new fixed block allocator or clear an old one
 *
 * @param[out] allocator state to initialize with zero live blocks.
 * @param[in,out] backing Writable storage, which may be unaligned.
 * @param backing_size Total length of the buffer.
 * @param block_size Requested bytes per block, at least
 * sizeof(FixedBlockAllocation).
 * @return Number of complete blocks after alignment, or zero for null
 *         arguments, invalid block size, rounding overflow or insufficient
 * space.
 */
size_t fb_new(FixedBlockAllocator *allocator, void *backing,
              size_t backing_size, size_t block_size);

/**
 * @brief Allocate one block in O(1) time.
 *
 * @param[in,out] allocator state.
 * @return An uninitialized block of the configured size, or NULL if
 *         allocator is NULL or all blocks are in use.
 * @see fb_free
 */
void *fb_alloc(FixedBlockAllocator *allocator);

/**
 * @brief Release one block in O(1) time.
 *
 * @param[in,out] allocator that issued the block.
 * @param allocation Exact pointer returned by fb_alloc(), still live.
 * @return true on release, or false if either argument is NULL.
 * @warning Do not reuse a released pointer. Double frees and pointers to
 *          other storage or to the middle of a block can corrupt the pool.
 */
bool fb_free(FixedBlockAllocator *allocator, void *allocation);

/**
 * @brief Live block count which is currently allocated.
 * @param[in] allocator state.
 * @return Live block count. Each successful allocation increments this count
 *         and each valid free decrements it.
 */
size_t fb_size(FixedBlockAllocator *allocator);

/**
 * @brief Get the total number of blocks in a pool.
 * @param[in] allocator state.
 * @return Total block count, including blocks in use. Subtract fb_size() to
 *         find the number of blocks immediately available.
 */
size_t fb_capacity(FixedBlockAllocator *allocator);

/**
 * @brief Expose a fixed-block through the generic Allocator callbacks.
 * @param[in] allocator state that must outlive the returned view.
 * @return A non-owning view that delegates to fb_alloc() and fb_free().
 * @warning The allocation callback ignores the requested size, even for zero
 *          or oversized requests. Only use this view with clients whose largest
 *          request fits in one block.
 */
Allocator fb_to_allocator(FixedBlockAllocator *allocator);

typedef struct FitFirstAllocation {
  struct FitFirstAllocation *next;
  size_t size;
} FitFirstAllocation;

/**
 * @brief Variable-size allocator for objects with independent lifetimes.
 *
 * Use this allocator when requests vary in size and objects need to be
 * freed independently. Each pointer remains valid until released with
 * ff_free(). A request requires enough contiguous space, so fragmentation
 * can cause an allocation to fail even when total free space is sufficient.
 *
 * @par Time complexity
 * Initialization takes O(1). Allocation and release each take O(F) time
 * in the worst case, where F is the number of free regions.
 *
 * @code{.c}
 * #include "alloc.h"
 *
 * bool first_fit_example(void) {
 *   _Alignas(8) unsigned char storage[256];
 *   FitFirstAllocator pool;
 *   if (!ff_new(&pool, storage, sizeof storage)) return false;
 *
 *   void *small = ff_alloc(&pool, 32);
 *   void *large = ff_alloc(&pool, 96);
 *   if (!small || !large) return false;
 *   if (!ff_free(&pool, small) || !ff_free(&pool, large)) return false;
 *
 *   // Reuse the same storage for a larger request.
 *   void *combined = ff_alloc(&pool, 200);
 *   return combined && ff_free(&pool, combined);
 * }
 * @endcode
 */
typedef struct {
  size_t size;
  FitFirstAllocation *head;
  void *backing;
  size_t alignment;
} FitFirstAllocator;

/**
 * @brief Initialize a first-fit allocator with 8-byte alignment.
 *
 * Equivalent to ff_new_aligned(allocator, backing, backing_size, 8).
 *
 * @param[out] allocator State to initialize on success.
 * @param[in,out] backing Caller-owned writable buffer.
 * @param backing_size Total length of the buffer.
 * @return true on success, or false for invalid arguments or insufficient
 *         usable space.
 */
bool ff_new(FitFirstAllocator *allocator, void *backing, size_t backing_size);

/**
 * @brief Create a first-fit allocator with a specified payload alignment.
 *
 * The buffer may be unaligned. Allow extra space for alignment and
 * allocator overhead when choosing the buffer size.
 *
 * @param[out] allocator State to initialize. Unchanged on failure.
 * @param[in,out] backing Caller-owned writable buffer.
 * @param backing_size Total length of the buffer.
 * @param alignment Power of two at least _Alignof(FitFirstAllocation).
 * @return true on success, or false for null pointers, invalid alignment,
 *         or insufficient usable space.
 */
bool ff_new_aligned(FitFirstAllocator *allocator, void *backing,
                    size_t backing_size, size_t alignment);

/**
 * @brief Release a live allocation for reuse.
 *
 * @param[in,out] allocator First-fit allocator that issued the allocation.
 * @param ptr Exact live pointer returned by ff_alloc().
 * @return true on release, or false for null arguments, missing backing
 *         storage, an out-of-range address, or a misaligned pointer.
 * @warning Range and alignment checks cannot establish ownership. A double
 *          free or an aligned pointer into a live allocation can corrupt the
 *          allocator.
 */
bool ff_free(FitFirstAllocator *allocator, void *ptr);

/**
 * @brief Allocate a contiguous region with the configured alignment.
 *
 * @param[in,out] allocator Initialized first-fit allocator.
 * @param size Number of usable bytes requested.
 * @return An aligned, uninitialized region of at least size bytes, or NULL
 *         for a null allocator, zero size, or no sufficiently large contiguous
 *         block. Fragmentation can prevent allocation despite enough total
 *         free space.
 * @see ff_free
 */
void *ff_alloc(FitFirstAllocator *allocator, size_t size);

/**
 * @brief Expose first-fit allocation through the Allocator interface.
 * @param[in] allocator Initialized allocator that must outlive the view.
 * @return A non-owning view with the same alignment, allocation, and release
 *         behavior as ff_alloc() and ff_free().
 */
Allocator ff_to_allocator(FitFirstAllocator *allocator);

/**
 * @brief Fixed-capacity storage for objects that share a lifetime.
 *
 * Use an arena for temporary objects that can all be released together.
 * Individual allocations cannot be freed. Call arena_reset() to reuse the
 * full capacity. The caller owns the backing buffer throughout its lifetime.
 *
 * @par Time complexity
 * Initialization, allocation and reset each take O(1).
 *
 * @code{.c}
 * #include "alloc.h"
 *
 * bool arena_example(void) {
 *   unsigned char storage[128];
 *   ArenaAllocator arena;
 *   if (!arena_new(&arena, storage, sizeof storage)) return false;
 *
 *   // Each iteration uses temporary storage for a single message.
 *   for (int i = 0; i < 10; ++i) {
 *     char *header = arena_alloc(&arena, 12);
 *     char *body = arena_alloc(&arena, 64);
 *     if (!header || !body) return false;
 *     // Process the message before releasing both buffers together.
 *     arena_reset(&arena);
 *   }
 *   return true;
 * }
 * @endcode
 */
typedef struct {
  unsigned char *backing;
  size_t capacity;
  size_t used;
} ArenaAllocator;

/**
 * @brief Initialize an empty arena over caller-owned storage.
 *
 * Align the buffer to max_align_t to use its full capacity. An unaligned
 * buffer loses some capacity to padding. The arena never grows.
 *
 * @param[out] arena State to initialize.
 * @param[in,out] backing Writable buffer that must outlive the arena.
 * @param backing_size Total length of the buffer.
 * @return true if at least one usable byte remains after alignment. Returns
 *         false for null arguments or insufficient space, leaving state
 *         unchanged.
 */
bool arena_new(ArenaAllocator *arena, void *backing, size_t backing_size);

/**
 * @brief Allocate max_align_t-aligned storage in O(1) time.
 *
 * Padding between allocations counts against capacity. Pointers remain
 * valid until reset or the end of the backing buffer’s lifetime.
 *
 * @param[in,out] arena Initialized arena.
 * @param size Nonzero requested payload size.
 * @return Aligned, uninitialized storage, or NULL for a null arena, missing
 *         backing, zero size, or insufficient remaining space. Failure leaves
 *         the remaining capacity unchanged.
 */
void *arena_alloc(ArenaAllocator *arena, size_t size);

/**
 * @brief Release all arena allocations in O(1) time.
 *
 * All previous pointers become invalid. The full capacity is available
 * for reuse. Reset does not clear the contents of the buffer.
 *
 * @param[in,out] arena Arena to reset. NULL is ignored.
 */
void arena_reset(ArenaAllocator *arena);

/**
 * @brief Expose an arena through the Allocator interface.
 * @param[in] arena Initialized arena that must outlive the returned view.
 * @return A non-owning view whose alloc callback uses arena_alloc(). Its
 *         free callback always returns false and never reclaims space.
 * @note Use only with clients that tolerate bulk release. Call arena_reset()
 *       when all clients have finished using the memory.
 */
Allocator arena_to_allocator(ArenaAllocator *arena);
