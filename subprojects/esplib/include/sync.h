/**
 * @file sync.h
 * @brief Coordinate tasks, interrupt callbacks and short cross-core operations.
 *
 * Only SpinLock supports sharing between cores. Keep each Semaphore, Mutex
 * and EventGroup on the core that uses it. Initialize objects before use and
 * keep them at stable addresses until all users and waiters have finished.
 * Never copy or reinitialize a live synchronization object.
 *
 * @par Timeouts
 * Use zero to poll, TASK_WAIT_FOREVER to wait indefinitely, or a relative
 * duration in local scheduler ticks. HP uses SYSTIMER ticks and LP uses RTC
 * timer ticks. A timeout makes the task eligible to run. Higher-priority
 * work can delay its return. Only wait from task context.
 *
 * @par Time complexity
 * Bounds exclude time spent waiting and running other tasks. W counts tasks
 * waiting on the object, T counts tasks with scheduled timeouts or delays,
 * and R counts ready tasks before a wake. Initialization takes O(1).
 */
#pragma once

#include "collections.h"
#include "task.h"
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Non-recursive lock for short operations on shared data.
 *
 * On ESP32-C6, place a cross-core lock in HP SRAM accessible to both cores.
 * Keep that memory powered while either core can use it. Local interrupts
 * remain masked while acquiring and holding the lock. Never sleep, yield,
 * wait for another task or acquire the same lock twice while holding it.
 *
 * Try-lock and unlock take O(1). Blocking acquisition has no time bound.
 *
 * @code{.c}
 * #include "sync.h"
 *
 * // Initialize the shared lock once with spinlock_new() before either user runs.
 * bool try_increment(SpinLock *lock, unsigned *count) {
 *   if (!spinlock_try_lock(lock)) return false;
 *   ++*count;
 *   spinlock_unlock(lock);
 *   return true;
 * }
 * @endcode
 */
typedef struct {
  _Atomic uint32_t locked;
  bool interrupts_were_enabled;
} SpinLock;

/**
 * @brief Initialize an unlocked spinlock.
 * @param[out] lock Storage for the lock.
 */
void spinlock_new(SpinLock *lock);

/**
 * @brief Wait actively until the calling core acquires the lock.
 * @param[in,out] lock Initialized lock. Release it on the acquiring core.
 * @warning Contention delays local interrupts for the entire wait.
 */
void spinlock_lock(SpinLock *lock);

/**
 * @brief Attempt acquisition once without waiting.
 * @param[in,out] lock Initialized lock.
 * @return true with the lock held, or false with the previous interrupt
 *         state restored.
 */
bool spinlock_try_lock(SpinLock *lock);

/**
 * @brief Release the lock and restore the previous local interrupt state.
 * @param[in,out] lock Lock held by the caller. Release nested locks in
 *        reverse acquisition order.
 */
void spinlock_unlock(SpinLock *lock);

/**
 * @brief Single-core counting semaphore for permits or event notifications.
 *
 * Start at zero to signal work from a producer. Use a maximum of one to
 * combine repeated signals into a single pending notification. Any caller
 * on the same core may give a permit. No ownership is tracked.
 *
 * Immediate takes and gives take O(1). Blocking takes cost O(W) plus O(T)
 * for a finite deadline. Giving to a waiting task costs O(1 + R).
 *
 * @code{.c}
 * #include "sync.h"
 *
 * bool semaphore_example(void) {
 *   Semaphore ready;
 *   sem_new(&ready, 0, 1);
 *   if (!sem_give(&ready)) return false;
 *   if (!sem_take_timeout(&ready, TASK_WAIT_FOREVER)) return false;
 *   return !sem_take_try(&ready);
 * }
 * @endcode
 */
typedef struct {
  uint32_t counter;
  uint32_t max;
  DoubleLinkedListNode waiting_queue;
} Semaphore;

/**
 * @brief Initialize the available permit count and its upper bound.
 * @param[out] sem Storage for the semaphore.
 * @param inital_value Initially available permits, capped at max_value.
 * @param max_value Maximum permits that can accumulate. Zero allows only
 *        direct handoff to a waiting task.
 */
void sem_new(Semaphore *sem, uint32_t inital_value, uint32_t max_value);

/**
 * @brief Consume one permit, waiting up to the specified timeout.
 * @param[in,out] sem Initialized semaphore.
 * @param timeout_ticks Relative ticks, zero to poll or TASK_WAIT_FOREVER.
 * @return true if a permit was acquired, false if the wait expired.
 */
bool sem_take_timeout(Semaphore *sem, uint64_t timeout_ticks);

/**
 * @brief Wait indefinitely for one permit and consume it.
 * @param[in,out] sem Initialized semaphore.
 * @return true once a permit is acquired.
 */
bool sem_take(Semaphore *sem);

/**
 * @brief Attempt to consume one permit without waiting.
 * @param[in,out] sem Initialized semaphore.
 * @return true if acquired, false if no permit was available.
 */
bool sem_take_try(Semaphore *sem);

/**
 * @brief Give one permit to the highest-priority waiter or make it available.
 * @param[in,out] sem Initialized semaphore on the calling core.
 * @return true if delivered or stored, false if the count was already full
 *         and no task was waiting.
 * @note May be called from a local interrupt callback. It never blocks.
 */
bool sem_give(Semaphore *sem);

/**
 * @brief Single-core recursive mutex for exclusive access by tasks.
 *
 * The owner may acquire the mutex repeatedly. Each acquisition needs a
 * matching release. Release all acquisitions before exiting or cancelling
 * the owner. Only the owner may release the mutex.
 *
 * Immediate acquisition, queries and uncontended release take O(1).
 * Waiting costs O(W) plus O(T) for a finite deadline. Transferring ownership
 * to a waiter costs O(1 + R).
 *
 * @code{.c}
 * #include "sync.h"
 *
 * bool mutex_example(void) {
 *   unsigned count = 0;
 *   Mutex lock;
 *   mutex_new(&lock, &count);
 *   void *data = NULL;
 *   if (!mutex_take(&lock, &data)) return false;
 *   ++*(unsigned *)data;
 *   return mutex_release(&lock) && count == 1;
 * }
 * @endcode
 */
typedef struct {
  TaskHandle held;
  size_t held_count;
  void *data;
  DoubleLinkedListNode waiting_queue;
} Mutex;

/**
 * @brief Initialize an unlocked recursive mutex.
 * @param[out] mut Storage for the mutex.
 * @param data Optional caller-owned object associated with the mutex.
 *        Keep it alive while the mutex is in use.
 */
void mutex_new(Mutex *mut, void *data);

/**
 * @brief Acquire the mutex, waiting indefinitely if another task owns it.
 * @param[in,out] mut Initialized mutex.
 * @param[out] out Receives the associated data pointer on success. Failure
 *        leaves it unchanged. Pass NULL to ignore the data.
 * @return true when the calling task owns the mutex.
 * @see mutex_take_timeout
 */
bool mutex_take(Mutex *mut, void **out);

/**
 * @brief Attempt to acquire the mutex without waiting.
 * @param[in,out] mut Initialized mutex.
 * @param[out] out Receives the associated data pointer on success. Failure
 *        leaves it unchanged. Pass NULL to ignore the data.
 * @return true if acquired, including recursive acquisition by the owner.
 *         Returns false if another task owns the mutex.
 */
bool mutex_take_try(Mutex *mut, void **out);

/**
 * @brief Acquire the mutex with a limited or indefinite wait.
 * @param[in,out] mut Initialized mutex.
 * @param[out] out Receives the associated data pointer on success. Failure
 *        leaves it unchanged. Pass NULL to ignore the data.
 * @param timeout Relative scheduler ticks, zero to poll or TASK_WAIT_FOREVER.
 * @return true if acquired, false if the wait expired.
 */
bool mutex_take_timeout(Mutex *mut, void **out, uint64_t timeout);

/**
 * @brief Release one acquisition held by the current task.
 *
 * The final release transfers ownership to the highest-priority waiter,
 * or unlocks the mutex if no task is waiting.
 *
 * @param[in,out] mut Initialized mutex.
 * @return true on release, false if the caller does not own the mutex.
 */
bool mutex_release(Mutex *mut);

/**
 * @brief Check whether any task owns the mutex.
 * @param[in] mut Initialized mutex.
 * @return A snapshot of the lock state. Use mutex_take_try() to claim it.
 */
bool mutex_is_locked(const Mutex *mut);

/**
 * @brief Query the current owner without acquiring the mutex.
 * @param[in] mut Initialized mutex.
 * @return Owner's task handle, or TASK_HANDLE_INVALID if unlocked.
 */
TaskHandle mutex_get_owner(const Mutex *mut);

/**
 * @brief Mask of 32 independent flags. Combine flags with bitwise OR.
 */
typedef uint32_t EventBits;

/**
 * @brief Single-core event flags for waiting on one or more conditions.
 *
 * Bits remain set until cleared. Repeated sets of the same bit do not count
 * occurrences. All tasks eligible for a single update observe the same bits
 * before any requested clearing takes effect.
 *
 * Reading, clearing and immediate waits take O(1). A blocking wait adds O(T)
 * for a finite deadline. Setting bits checks W waiters and may wake several
 * tasks. For K matches the worst-case cost is O(1 + W + K * (R + K)).
 *
 * @code{.c}
 * #include "sync.h"
 *
 * bool events_example(void) {
 *   enum { DATA_READY = 1u, LINK_UP = 2u };
 *   EventGroup events;
 *   event_group_new(&events, LINK_UP);
 *   event_group_set(&events, DATA_READY);
 *   EventBits both = DATA_READY | LINK_UP;
 *   if (event_group_wait_all_try(&events, both, false) != both) return false;
 *   // Consume DATA_READY while keeping LINK_UP set.
 *   return event_group_wait_any_try(&events, DATA_READY, true) == DATA_READY
 *       && event_group_get(&events) == LINK_UP;
 * }
 * @endcode
 */
typedef struct {
  EventBits bits;
  DoubleLinkedListNode waiting_queue;
} EventGroup;

/**
 * @brief Initialize a group with the given flags.
 * @param[out] group Storage for the group.
 * @param initial_bits Flags initially set. Zero starts with no conditions met.
 */
void event_group_new(EventGroup *group, EventBits initial_bits);

/**
 * @brief Set flags and wake every task whose condition is satisfied.
 * @param[in,out] group Initialized event group.
 * @param mask Flags to set. Unselected flags retain their previous values
 *        unless consumed by a matching waiter.
 */
void event_group_set(EventGroup *group, EventBits mask);

/**
 * @brief Clear selected flags without affecting other flags.
 * @param[in,out] group Initialized event group.
 * @param mask Flags to clear.
 */
void event_group_clear(EventGroup *group, EventBits mask);

/**
 * @brief Read the current flags without consuming them.
 * @param[in] group Initialized event group.
 * @return Snapshot of all set bits, or zero if none are set.
 */
EventBits event_group_get(const EventGroup *group);

/**
 * @brief Wait indefinitely until every selected flag is set.
 * @param[in,out] group Initialized event group.
 * @param mask Flags to test. A zero mask returns immediately.
 * @param clear_on_exit If true, consume only the returned bits on success.
 * @return The entire mask before clearing, or zero for an empty mask.
 */
EventBits event_group_wait_all(EventGroup *group, EventBits mask,
                               bool clear_on_exit);

/**
 * @brief Check once whether every selected flag is set.
 * @param[in,out] group Initialized event group.
 * @param mask Flags to test. A zero mask returns immediately.
 * @param clear_on_exit If true, consume only the returned bits on success.
 * @return The entire mask before clearing, or zero for an empty mask
 *         or an unmet condition. A failed check leaves flags unchanged.
 */
EventBits event_group_wait_all_try(EventGroup *group, EventBits mask,
                                   bool clear_on_exit);

/**
 * @brief Wait up to the timeout until every selected flag is set.
 * @param[in,out] group Initialized event group.
 * @param mask Flags to test. A zero mask returns immediately.
 * @param clear_on_exit If true, consume only the returned bits on success.
 * @param timeout_ticks Relative ticks, zero to poll or TASK_WAIT_FOREVER.
 * @return The entire mask before clearing, or zero for an empty mask
 *         or timeout. A timeout leaves flags unchanged.
 */
EventBits event_group_wait_all_timeout(EventGroup *group, EventBits mask,
                                       bool clear_on_exit,
                                       uint64_t timeout_ticks);

/**
 * @brief Wait indefinitely until at least one selected flag is set.
 * @param[in,out] group Initialized event group.
 * @param mask Flags to test. A zero mask returns immediately.
 * @param clear_on_exit If true, consume only the returned bits on success.
 * @return All matching bits before clearing, or zero for an empty mask.
 */
EventBits event_group_wait_any(EventGroup *group, EventBits mask,
                               bool clear_on_exit);

/**
 * @brief Check once whether at least one selected flag is set.
 * @param[in,out] group Initialized event group.
 * @param mask Flags to test. A zero mask returns immediately.
 * @param clear_on_exit If true, consume only the returned bits on success.
 * @return All matching bits before clearing, or zero for an empty mask
 *         or an unmet condition. A failed check leaves flags unchanged.
 */
EventBits event_group_wait_any_try(EventGroup *group, EventBits mask,
                                   bool clear_on_exit);

/**
 * @brief Wait up to the timeout until at least one selected flag is set.
 * @param[in,out] group Initialized event group.
 * @param mask Flags to test. A zero mask returns immediately.
 * @param clear_on_exit If true, consume only the returned bits on success.
 * @param timeout_ticks Relative ticks, zero to poll or TASK_WAIT_FOREVER.
 * @return All matching bits before clearing, or zero for an empty mask
 *         or timeout. A timeout leaves flags unchanged.
 */
EventBits event_group_wait_any_timeout(EventGroup *group, EventBits mask,
                                       bool clear_on_exit,
                                       uint64_t timeout_ticks);
