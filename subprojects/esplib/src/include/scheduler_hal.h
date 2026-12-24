#pragma once

#include <stdbool.h>
#include <stdint.h>

struct task_s;

// The platform clock must be running before scheduler initialization.
void scheduler_hal_init(void);
uint64_t scheduler_hal_now(void);
uint64_t scheduler_hal_ms_to_ticks(uint64_t ms);
uint64_t scheduler_hal_us_to_ticks(uint64_t us);
// Absolute deadline in the same clock domain as scheduler_hal_now().
void scheduler_hal_set_alarm(uint64_t deadline);
// Acknowledge scheduler interrupts and return false for unrelated lines.
bool scheduler_hal_handle_irq(uint32_t line);

bool scheduler_hal_irq_save_disable(void);
void scheduler_hal_irq_restore(bool enabled);
void scheduler_hal_stack_setup(struct task_s *task);
void scheduler_hal_yield(void);
void scheduler_hal_idle(void);
