/**
 * @file interrupt_worker_hal.h
 * @brief Bind interrupt sources to local worker slots.
 *
 * Use a non-null configuration throughout registration and removal. Mask local
 * interrupts across changes. Drivers own the peripheral enable and status
 * bits. The scheduler owns HP line 1 and the LP RTC timer.
 */
#pragma once

#include "interrupt.h"

#ifdef ESPLIB_LP_CORE
/**
 * Local slot capacity and error sentinel. LP dispatches GPIO, I2C, UART and
 * PMU on vector 30. HP indexes slots by line minus two.
 */
#define IRQ_WORKER_COUNT 4u
#else
/**
 * Local slot capacity and error sentinel. LP dispatches GPIO, I2C, UART and
 * PMU on vector 30. HP indexes slots by line minus two.
 */
#define IRQ_WORKER_COUNT (INTERRUPT_LINE_COUNT - 2u)
#endif

/**
 * @brief Check the source and find its candidate worker slot without reserving
 * it.
 * @param config HP requires a free line and route, supported trigger and
 *     priority 1 through 15. LP accepts only level triggers for the four
 *     worker sources.
 * @return Slot index, or IRQ_WORKER_COUNT on failure. HP range checks also
 * accept local positions 3, 4 and 7, which cannot carry external sources.
 * Check slot ownership separately.
 */
uint32_t irq_hal_slot(const IRQConfig *config);

/**
 * @brief Activate the route after installing the worker. LP keeps the shared
 * vector enabled independently.
 * @param config Validated worker configuration.
 */
void irq_hal_enable(const IRQConfig *config);

/**
 * @brief Mask and disconnect the HP line and acknowledge residual edge state.
 * LP leaves its shared vector active. Disable the peripheral source before
 * removal.
 * @param config Configuration used when enabling this worker.
 */
void irq_hal_disable(const IRQConfig *config);

/**
 * @brief Pulse the HP edge latch clear bit. Level sources and LP workers
 * require acknowledgement at their peripheral.
 * @param config Configuration of the interrupt being serviced.
 */
void irq_hal_ack(const IRQConfig *config);
