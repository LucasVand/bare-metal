/**
 * @file task.h
 * @brief Create tasks, exchange notifications and control when tasks run.
 *
 * Each core schedules its own tasks. Higher numeric priorities run first.
 * A task that yields goes behind ready tasks of equal priority. A delay or
 * timeout makes a task eligible to run when its deadline passes. Busy or
 * higher-priority tasks can postpone execution.
 *
 * Costs below exclude time spent blocked, allocation, lock contention and
 * other work during a context switch. N counts local tasks, R counts ready
 * tasks and T counts tasks waiting on a deadline.
 *
 * @code{.c}
 * #include "task.h"
 *
 * static void worker(void *arg) {
 *   (void)arg;
 *   uint32_t flags;
 *   if (task_notify_wait(&flags) && (flags & 1u)) {
 *     // Process the request, then return to finish the task.
 *   }
 * }
 *
 * bool start_worker(void) {
 *   TaskHandle id = task_create(worker, NULL, 2);
 *   return id != TASK_HANDLE_INVALID && task_notify_or(id, 1u);
 * }
 * @endcode
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** Wait indefinitely in synchronization and task notification timeout APIs. */
#define TASK_WAIT_FOREVER UINT64_MAX

/**
 * @brief Identifier for one task within a firmware boot.
 *
 * Keep the full handle when referring to a task. The numeric ID alone can
 * repeat across creators. A nonzero handle does not guarantee a live task.
 */
typedef uint32_t TaskHandle;

/** No task or a failed creation request. */
#define TASK_HANDLE_INVALID UINT32_C(0)

/** Set for tasks that run on LP, clear for HP. */
#define TASK_HANDLE_TARGET_LP (UINT32_C(1) << 31)

/** Set for requests made by LP, clear for HP. */
#define TASK_HANDLE_CREATOR_LP (UINT32_C(1) << 30)

/** Select the low 30 bits holding the increasing ID per creator. */
#define TASK_HANDLE_ID_MASK (TASK_HANDLE_CREATOR_LP - 1u)

/** @brief Core identified by a task handle. */
typedef enum {
  TASK_CORE_INVALID = -1,
  TASK_CORE_HP = 0,
  TASK_CORE_LP = 1
} TaskCore;

/**
 * @brief Check the handle format in O(1) time on either core.
 * @param handle Local or remote task handle.
 * @return true if the ID is nonzero. Queued and expired handles can pass
 *         this check. Use task_is_valid() to check local task lifetime.
 */
static inline bool task_handle_is_valid(TaskHandle handle) {
  return (handle & TASK_HANDLE_ID_MASK) != 0;
}

/**
 * @brief Decode the requested execution core in O(1) time.
 * @param handle Local or remote task handle, including queued requests.
 * @return Target core, or TASK_CORE_INVALID if the ID is zero.
 */
static inline TaskCore task_get_target(TaskHandle handle) {
  if (!task_handle_is_valid(handle)) {
    return TASK_CORE_INVALID;
  }
  return (handle & TASK_HANDLE_TARGET_LP) ? TASK_CORE_LP : TASK_CORE_HP;
}

/**
 * @brief Decode the core that requested creation in O(1) time.
 * @param handle Local or remote task handle, including queued requests.
 * @return Creator core, or TASK_CORE_INVALID if the ID is zero.
 */
static inline TaskCore task_get_creator(TaskHandle handle) {
  if (!task_handle_is_valid(handle)) {
    return TASK_CORE_INVALID;
  }
  return (handle & TASK_HANDLE_CREATOR_LP) ? TASK_CORE_LP : TASK_CORE_HP;
}

/**
 * @brief Check whether a task is live on the calling core in O(N) time.
 * @param handle Task handle to look up on its target core.
 * @return true for a running, ready or waiting local task. Remote, queued,
 *         cancelled and unknown tasks return false. The task may finish
 *         immediately after this check.
 */
bool task_is_valid(TaskHandle handle);

/** @brief Scheduling state of a task. */
typedef enum {
  READY = 1, /**< Running or eligible to run. */
  CANCELLED = 0, /**< Cancelled and awaiting cleanup. */
  WAITING = 2, /**< Blocked until a wake condition or deadline. */
  __IDLE_TASK = 3 /**< Reserved for the scheduler idle task. */
} task_status_t;

/**
 * @brief Create a ready task on the calling core.
 *
 * Allocates the task control block and stack from the calling core's heap.
 * Creation time is nondeterministic because allocation depends on heap
 * state. Adding the task to the ready queue takes O(R) time.
 *
 * @param entry Function to run. Returning from it ends the task.
 * @param args Pointer passed directly to entry, or NULL. Keep the object
 *        alive until the task finishes using it.
 * @param priority Scheduling priority. Larger values run first.
 * @return Task handle, or TASK_HANDLE_INVALID if entry is NULL, allocation
 *         fails or the creator has exhausted its IDs.
 */
TaskHandle task_create(void (*entry)(void *), void *args, size_t priority);

/**
 * @brief Request a task on the HP core.
 *
 * On HP, this behaves like task_create(). From the other core, a successful
 * O(1) enqueue reserves a handle. The HP scheduler then allocates the
 * task control block and stack from the HP heap when it processes the
 * request. Creation time is nondeterministic, and allocation can fail
 * without notifying the caller.
 *
 * @param entry Function linked for execution on HP.
 * @param args Optional pointer passed without copying. Keep the object
 *        alive and accessible to HP until the task finishes using it.
 * @param priority Scheduling priority on HP. Larger values run first.
 * @return Handle for the local task or queued request. Returns
 *         TASK_HANDLE_INVALID on failure, including a full or unavailable
 *         command queue.
 */
TaskHandle task_create_hp(void (*entry)(void *), void *args, size_t priority);

/**
 * @brief Request a task on the LP core.
 *
 * On LP, this behaves like task_create(). From the other core, a successful
 * O(1) enqueue reserves a handle. The LP scheduler then allocates the
 * task control block and stack from the LP heap when it processes the
 * request. Creation time is nondeterministic, and allocation can fail
 * without notifying the caller.
 *
 * @param entry Function linked for execution on LP.
 * @param args Optional pointer passed without copying. Keep the object
 *        alive and accessible to LP until the task finishes using it.
 * @param priority Scheduling priority on LP. Larger values run first.
 * @return Handle for the local task or queued request. Returns
 *         TASK_HANDLE_INVALID on failure, including a full or unavailable
 *         command queue.
 */
TaskHandle task_create_lp(void (*entry)(void *), void *args, size_t priority);

/**
 * @brief Cancel a local task or request cancellation on the other core.
 *
 * Local cancellation takes O(N). A remote request takes O(1) to enqueue.
 * The target scheduler processes requests in order, so a cancellation can
 * follow a queued creation. The task may run before cancellation takes
 * effect. Keep shared arguments alive until the task has stopped.
 *
 * Cancellation does not release locks or application resources. Arrange
 * cleanup first. To end the current task, return from its entry function.
 * Cancelling yourself does not immediately stop execution.
 *
 * @param handle Handle returned by any task creation function.
 * @return true if a local task was cancelled or a remote request was queued.
 *         A queued request does not confirm that the task exists or stopped.
 *         Returns false for an invalid ID, an unknown local task, or a full
 *         or unavailable command queue.
 */
bool task_cancel(TaskHandle handle);

/**
 * @brief Replace a local task's notification value.
 *
 * Updates accumulate in one 32-bit value until consumed. Even a zero
 * result marks a notification pending and wakes a notification waiter.
 * Costs O(N) including any wake-up.
 *
 * @param handle Task running or scheduled on the calling core.
 * @param bits New value.
 * @return true on delivery, false for an unknown, cancelled or remote task.
 */
bool task_notify_set(TaskHandle handle, uint32_t bits);

/**
 * @brief Set selected bits in a local task's notification value.
 *
 * Updates accumulate in one 32-bit value until consumed. Even a zero
 * result marks a notification pending and wakes a notification waiter.
 * Costs O(N) including any wake-up.
 *
 * @param handle Task running or scheduled on the calling core.
 * @param bits Ones set the corresponding bits. Zeros preserve them.
 * @return true on delivery, false for an unknown, cancelled or remote task.
 */
bool task_notify_or(TaskHandle handle, uint32_t bits);

/**
 * @brief Mask a local task's notification value.
 *
 * Updates accumulate in one 32-bit value until consumed. Even a zero
 * result marks a notification pending and wakes a notification waiter.
 * Costs O(N) including any wake-up.
 *
 * @param handle Task running or scheduled on the calling core.
 * @param mask Ones preserve the corresponding bits. Zeros clear them.
 * @return true on delivery, false for an unknown, cancelled or remote task.
 */
bool task_notify_and(TaskHandle handle, uint32_t mask);

/**
 * @brief Wait indefinitely for a notification to the calling task.
 *
 * Success consumes the pending notification and resets its value to zero.
 * A pending notification is consumed immediately. Costs O(1).
 *
 * @param[out] out_bits Receives the value on success, including zero.
 *        Pass NULL to discard it. Failure leaves the output unchanged.
 * @return true if consumed, false if there is no current task.
 */
bool task_notify_wait(uint32_t *out_bits);

/**
 * @brief Wait for a notification with a configurable timeout.
 *
 * Success consumes the pending notification and resets its value to zero.
 * Polling costs O(1). A finite blocking wait costs O(T). A notification
 * arriving after the timeout stays pending for the next wait.
 *
 * @param[out] out_bits Receives the value on success, including zero.
 *        Pass NULL to discard it. Failure leaves the output unchanged.
 * @param timeout_ticks Relative ticks, zero to poll or TASK_WAIT_FOREVER.
 * @return true if consumed, false on timeout, an empty poll or no current task.
 */
bool task_notify_wait_timeout(uint32_t *out_bits, uint64_t timeout_ticks);

/**
 * @brief Give other ready tasks of equal or higher priority a turn.
 *
 * The caller stays ready and may resume immediately. Yielding alone cannot
 * give lower-priority tasks a turn. Rejoining the ready tasks costs O(R).
 */
void task_yield();

/**
 * @brief Block the calling task for a relative delay in scheduler ticks.
 *
 * Scheduling the deadline costs O(T). Actual timing depends on the core's
 * timer resolution and when the task next runs.
 * @param ticks Delay in scheduler ticks on the calling core.
 */
void task_delay(uint64_t ticks);

/**
 * @brief Block the calling task for a relative delay in milliseconds.
 *
 * Scheduling the deadline costs O(T). Actual timing depends on the core's
 * timer resolution and when the task next runs.
 * @param ms Delay in milliseconds.
 */
void task_delay_ms(uint64_t ms);

/**
 * @brief Block the calling task for a relative delay in microseconds.
 *
 * Scheduling the deadline costs O(T). Actual timing depends on the core's
 * timer resolution and when the task next runs.
 * @param us Delay in microseconds.
 */
void task_delay_us(uint64_t us);

/**
 * @brief Get the calling core's current task handle in O(1) time.
 * @return Current handle, or TASK_HANDLE_INVALID when idle or outside a task.
 */
TaskHandle task_current_get(void);

/**
 * @brief Count tasks on the calling core in O(1) time.
 * @return Snapshot including running, ready and waiting tasks. Cancelled
 *         tasks remain counted until cleanup. The idle task and queued
 *         creation requests are excluded.
 */
size_t task_count();
