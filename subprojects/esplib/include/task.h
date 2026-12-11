
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef void *TaskHandle;
typedef enum {
  READY = 1,
  CANCELLED = 0,
  WAITING = 2,
  __IDLE_TASK = 3
} task_status_t;

TaskHandle task_create(void (*entry)(void *), void *args, size_t priority);
void task_cancel(TaskHandle handle);

bool task_notify_set(TaskHandle handle, uint32_t bits);
bool task_notify_or(TaskHandle handle, uint32_t bits);
bool task_notify_and(TaskHandle handle, uint32_t mask);

bool task_notify_wait(uint32_t *out_bits);
bool task_notify_wait_timeout(uint32_t *out_bits, uint64_t timeout_ticks);

void task_yield();
void task_delay(uint64_t ticks);
void task_delay_ms(uint64_t ms);
void task_delay_us(uint64_t us);
TaskHandle task_current_get();
size_t task_count();
