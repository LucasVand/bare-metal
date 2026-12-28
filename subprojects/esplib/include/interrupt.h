/**
 * @file interrupt.h
 * @brief Handle peripheral interrupts on the calling core.
 *
 * Two registration models are available:
 *
 * - irq_register() installs a deferred worker. Each event calls
 *   IRQConfig::ack in interrupt context and then runs IRQConfig::handler later
 *   as a task on the same core. This is useful when processing can block or
 *   needs normal task scheduling.
 * - irq_register_isr() installs a lightweight interrupt handler that runs
 *   directly in interrupt context. It allocates no task, stack, semaphore or
 *   heap memory, so it is suitable for quick lightweight tasks that do not
 * require a heavy task context
 *
 * Register the callback before enabling the peripheral interrupt. With a
 * deferred worker, multiple interrupts can produce a single pending handler
 * call. If every event matters, capture the data in ack using an
 * interrupt-safe buffer and drain it in handler. Synchronize any state shared
 * by the two callbacks. A lightweight ISR runs for every event but must still
 * be short: never block, sleep, yield or call a context that may block.
 */
#pragma once

#include "interrupt/interrupt_hal.h"
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Settings and callbacks for one interrupt worker.
 *
 * On HP, choose an unused CPU line and a hardware priority. On LP, select
 * the peripheral by source and omit line and irq_priority. The scheduler
 * reserves SYSTIMER target 0 on HP and the RTC timer interrupt on LP.
 *
 * @par Example
 * Register a periodic HP timer from an application task. This example
 * assumes SYSTIMER target 1 and CPU line 3 are available.
 *
 * @code{.c}
 * #include "interrupt.h"
 * #include "systimer.h"
 *
 * static volatile unsigned timer_runs;
 *
 * static void timer_ack(void *arg) {
 *   (void)arg;
 *   systimer_int_clear(SYSTIMER_INT_TARGET1);
 * }
 *
 * static void timer_handler(void *arg) {
 *   (void)arg;
 *   ++timer_runs;  // Counts worker runs, which may cover multiple events.
 * }
 *
 * bool start_timer_worker(void) {
 *   IRQConfig config = {
 *       .source = INTERRUPT_SOURCE_SYSTIMER_TARGET1,
 *       .line = 3,
 *       .priority = 2,
 *       .irq_priority = 5,
 *       .trigger = INTERRUPT_LEVEL,
 *       .handler = timer_handler,
 *       .ack = timer_ack,
 *   };
 *   if (!irq_register(&config)) return false;
 *   systimer_int_clear(SYSTIMER_INT_TARGET1);
 *   systimer_int_enable(SYSTIMER_INT_TARGET1);
 *   systimer_target_periodic(1, 0, systimer_ms_to_ticks(100));
 *   return true;
 * }
 * @endcode
 */
typedef struct {
  /**
   * Peripheral interrupt to handle. HP requires an unrouted source.
   * LP accepts INTERRUPT_SOURCE_GPIO (LP GPIO), INTERRUPT_SOURCE_LP_I2C,
   * INTERRUPT_SOURCE_LP_UART and INTERRUPT_SOURCE_PMU.
   */
  interrupt_source_t source;

  /** HP CPU interrupt line, 2 through 31. LP ignores this field. */
  uint32_t line;

  /** Worker task priority. Larger values run first among ready tasks. */
  size_t priority;

  /** HP hardware interrupt priority, 1 through 15. LP ignores this field. */
  size_t irq_priority;

  /** HP accepts INTERRUPT_LEVEL or INTERRUPT_EDGE. LP requires INTERRUPT_LEVEL.
   */
  interrupt_trigger_t trigger;

  /**
   * Required task callback. Process pending work and return to wait for
   * another notification. Calls to this worker run one at a time.
   */
  void (*handler)(void *);

  /**
   * Required interrupt callback. Capture any transient status and clear
   * the peripheral condition before returning. Keep this short and never
   * block, sleep or yield. HP handles CPU edge acknowledgement separately.
   */
  void (*ack)(void *);

  /** Optional pointer passed to both callbacks. Its target must stay valid. */
  void *arg;

} IRQConfig;

/**
 * @brief Settings for one lightweight interrupt handler.
 *
 * The isr callback runs directly in interrupt context. For an edge-triggered
 * CPU line the HAL acknowledges the edge latch after isr returns. A level
 * source must be acknowledged in the peripheral inside isr before returning.
 */
typedef struct {
  /**
   * Peripheral interrupt to handle. HP requires an unrouted source.
   * LP accepts INTERRUPT_SOURCE_GPIO (LP GPIO), INTERRUPT_SOURCE_LP_I2C,
   * INTERRUPT_SOURCE_LP_UART and INTERRUPT_SOURCE_PMU.
   */
  interrupt_source_t source;

  /** HP CPU interrupt line, 2 through 31. LP ignores this field. */
  uint32_t line;

  /** HP hardware interrupt priority, 1 through 15. LP ignores this field. */
  size_t irq_priority;

  /** HP accepts INTERRUPT_LEVEL or INTERRUPT_EDGE. LP requires INTERRUPT_LEVEL.
   */
  interrupt_trigger_t trigger;

  /**
   * Required callback invoked directly in interrupt context. Capture or copy
   * transient device data, clear the peripheral condition and return. Never
   * block, sleep, yield, allocate memory or call task-blocking APIs.
   */
  void (*isr)(void *);

  /** Optional pointer passed to isr. Its target must stay valid. */
  void *arg;

} IRQConfigIsr;

/**
 * @brief Register a persistent interrupt worker on the calling core.
 *
 * Call from a task during setup. Each successful registration consumes a
 * worker task and stack from the local heap. Release it with irq_unregister().
 * Disabling the peripheral interrupt leaves the worker registered.
 *
 * @param[in] config Settings to copy. The structure may be local to the
 *            caller. The object referenced by arg remains caller-owned.
 * @return true when the worker is ready. Returns false for a null config,
 *         missing callback, unsupported settings, an occupied line or source,
 *         or failure to allocate or register the worker task.
 *
 * @note On success, enable the interrupt at the peripheral separately.
 *       On failure, leave it disabled. An unhandled LP interrupt can halt LP.
 */
bool irq_register(IRQConfig *config);

/**
 * @brief Register a lightweight interrupt handler directly in interrupt
 * context.
 *
 * Call from a task during setup. Registration reserves the HP line and source
 * route but allocates no heap object, task or stack. Release it with
 * irq_unregister().
 *
 * @param[in] config Settings to copy. The structure may be local to the
 *            caller. The object referenced by arg remains caller-owned.
 * @return true when the handler is installed. Returns false for a null config,
 *         missing isr, unsupported settings, or an occupied line or source.
 *
 * @note On success, enable the interrupt at the peripheral separately.
 *       The isr runs directly in interrupt context and must follow the rules
 *       in IRQIsrConfig::isr. On failure, leave the interrupt disabled.
 */
bool irq_register_isr(IRQConfigIsr *config);

/**
 * @brief Remove an idle worker or lightweight ISR on the calling core.
 *
 * Disable and clear the interrupt at the peripheral first. Call from task
 * context. If a deferred worker is busy, let it finish and retry. Keep its
 * callback argument valid until unregistration succeeds.
 *
 * @param source Peripheral source originally passed to irq_register() or
 *     irq_register_isr().
 * @return true if removed. Returns false for an unknown source or a deferred
 *         worker with an active callback or queued work. Failure leaves the
 *         registration intact.
 *
 * The source can be registered again immediately. For a deferred worker the
 * scheduler reclaims the cancelled task and its stack on a later context
 * switch.
 *
 * @code{.c}
 * systimer_int_disable(SYSTIMER_INT_TARGET1);
 * systimer_int_clear(SYSTIMER_INT_TARGET1);
 * bool removed = irq_unregister(INTERRUPT_SOURCE_SYSTIMER_TARGET1);
 * @endcode
 */
bool irq_unregister(interrupt_source_t source);
