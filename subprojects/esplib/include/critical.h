/**
 * @file critical.h
 * @brief Mask local interrupts around a short critical section.
 *
 * CRITICAL_SECTION_START() atomically saves and clears the calling RISC-V
 * core's global machine interrupt enable (mstatus.MIE, bit 3). The matching
 * CRITICAL_SECTION_END() writes the saved bit back. Interrupts therefore
 * remain enabled only if they were already enabled on entry, which makes
 * critical sections safe to nest.
 *
 * The section affects only the executing core. Peripheral interrupt sources
 * stay configured and can latch pending events while masked; pending events
 * may be delivered as soon as CRITICAL_SECTION_END() re-enables interrupts.
 * Other cores continue to run, so use a SpinLock instead when state is shared
 * between cores. Keep sections short: do not block, sleep, yield, allocate
 * memory, or call task-blocking APIs while interrupts are masked.
 *
 * Each start/end pair forms a C block, and only the saved state of the
 * innermost block is restored when it ends. Do not leave the block through
 * return, break, continue or goto without reaching CRITICAL_SECTION_END(),
 * because the interrupt state would stay masked. Declarations made inside
 * the section are scoped to it.
 *
 * @code{.c}
 * #include "critical.h"
 *
 * void increment(volatile uint32_t *counter) {
 *   CRITICAL_SECTION_START();
 *   ++*counter;
 *   CRITICAL_SECTION_END();
 * }
 * @endcode
 */
#pragma once

#include "interrupt/interrupt_hal.h"

/**
 * @brief Begin a critical section by masking local interrupts.
 *
 * Saves the calling core's global interrupt enable and clears it atomically.
 * Opens a block that must be closed by CRITICAL_SECTION_END() in the same
 * scope. Must be used as a statement, not in an expression.
 */
#define CRITICAL_SECTION_START()                                               \
  bool __critical_section_was_enabled = interrupt_global_save_disable()

/**
 * @brief End a critical section by restoring local interrupts.
 *
 * Restores the enable state saved by the matching CRITICAL_SECTION_START().
 * If interrupts were enabled on entry, this orders prior memory and device
 * accesses before unmasking and pending interrupts may be delivered before
 * execution continues. Closes the block opened by CRITICAL_SECTION_START().
 */
#define CRITICAL_SECTION_END()                                                 \
  interrupt_global_restore(__critical_section_was_enabled);

/**
 * @brief Call a value-returning expression with local interrupts masked.
 *
 * Evaluates call once between CRITICAL_SECTION_START() and
 * CRITICAL_SECTION_END() and yields its value with the original result type.
 * Commas inside the call's argument list do not need extra parentheses. The
 * expression may be used as a statement or in another expression.
 *
 * @param call Function call or expression with a non-void result. It must not
 *     transfer control out of the function without returning, because the
 *     saved interrupt state would stay masked.
 * @return Value produced by call.
 * @note Requires the statement-expression extension supported by Clang and
 *       GCC. For void calls or multiple statements, use
 *       CRITICAL_SECTION_RUN().
 */
#define CRITICAL_FUNCTION(call)                                                \
  ({                                                                           \
    __typeof__(call) critical_function_result_;                                \
    CRITICAL_SECTION_START();                                                  \
    critical_function_result_ = (call);                                        \
    CRITICAL_SECTION_END();                                                    \
    critical_function_result_;                                                 \
  })

/**
 * @brief Execute statements with local interrupts masked.
 *
 * Expands statements between CRITICAL_SECTION_START() and
 * CRITICAL_SECTION_END(). Use for void calls, assignments that do not need a
 * result, or several statements kept in one critical section.
 *
 * @param ... One or more statements. Do not use return, break, continue or
 *     goto to leave the surrounding block, because interrupts would stay
 *     masked.
 * @note Must be used as a statement.
 */
#define CRITICAL_SECTION_RUN(...)                                              \
  do {                                                                         \
    CRITICAL_SECTION_START();                                                  \
    __VA_ARGS__;                                                               \
    CRITICAL_SECTION_END();                                                    \
  } while (0)
