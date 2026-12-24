/**
 * @file scheduler_hal.h
 * @brief Local scheduling clock, alarm and context operations.
 *
 * HP uses SYSTIMER unit 0 and target 0 at 16 ticks per microsecond. LP uses
 * the LP alarm on the shared RTC timer. LP conversions round up to whole ticks
 * at RTC_TIMER_HZ and saturate at RTC_TIMER_MASK. Keep absolute times in the
 * clock domain of the executing core.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

struct task_s;

/**
 * @brief Initialize the local scheduler interrupt path after starting the
 * platform clock. HP takes line 1 at priority 5. LP installs the vector table
 * and enables shared external interrupt 30. Install once before dispatch.
 */
void scheduler_hal_init(void);

/**
 * @brief Sample the current counter without changing its alarm.
 * @return Local ticks, wrapping at the hardware counter width.
 */
uint64_t scheduler_hal_now(void);

/**
 * @brief Convert a relative duration to local timer ticks.
 * @param ms Milliseconds. Keep the HP product within 64 bits.
 * @return Relative ticks. Add to scheduler_hal_now() for an absolute deadline.
 */
uint64_t scheduler_hal_ms_to_ticks(uint64_t ms);

/**
 * @brief Convert a relative duration to local timer ticks.
 * @param us Microseconds. Keep the HP product within 64 bits.
 * @return Relative ticks. LP resolution depends on the slow clock.
 */
uint64_t scheduler_hal_us_to_ticks(uint64_t us);

/**
 * @brief Replace the current scheduler alarm. This does not suspend the
 * caller.
 * @param deadline Absolute tick count in the local timer domain.
 */
void scheduler_hal_set_alarm(uint64_t deadline);

/**
 * @brief Acknowledge the local timer when servicing a trap. LP checks the
 * timer on shared line 30. Dispatch any other active LP sources separately.
 * @param line CPU interrupt number without the interrupt flag.
 * @return True when handled, false for an unrelated interrupt.
 */
bool scheduler_hal_handle_irq(uint32_t line);

/**
 * @brief Clear local machine interrupt delivery and save its previous state.
 * Other cores continue running.
 * @return Previous interrupt enable bit. Restore in reverse nesting order.
 */
bool scheduler_hal_irq_save_disable(void);

/**
 * @brief Restore the caller's local interrupt state.
 * @param enabled Value returned by the matching
 *     scheduler_hal_irq_save_disable().
 */
void scheduler_hal_irq_restore(bool enabled);

/**
 * @brief Prepare a new task to enter its function with its argument on the
 * first restore.
 * @param task Initialized task with an aligned stack top and space for the
 *     128-byte initial context.
 */
void scheduler_hal_stack_setup(struct task_s *task);

/**
 * @brief Request a scheduler switch via a synchronous environment call. The
 * current task may be selected again.
 */
void scheduler_hal_yield(void);

/**
 * @brief Wait for an interrupt in the idle task. Recheck runnable work after
 * wake. This does not request power-domain shutdown.
 */
void scheduler_hal_idle(void);
