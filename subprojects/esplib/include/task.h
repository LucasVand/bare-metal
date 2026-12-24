
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Bits 31 and 30 identify target and creator respectively (HP=0, LP=1).
// The low 30 bits increase per creator. Handles are local to a firmware boot.
typedef uint32_t TaskHandle;
#define TASK_HANDLE_INVALID UINT32_C(0)
#define TASK_HANDLE_TARGET_LP (UINT32_C(1) << 31)
#define TASK_HANDLE_CREATOR_LP (UINT32_C(1) << 30)
#define TASK_HANDLE_ID_MASK (TASK_HANDLE_CREATOR_LP - 1u)

typedef enum {
  READY = 1,
  CANCELLED = 0,
  WAITING = 2,
  __IDLE_TASK = 3
} task_status_t;

// Returns TASK_HANDLE_INVALID on allocation failure or ID exhaustion.
TaskHandle task_create(void (*entry)(void *), void *args, size_t priority);
// Unknown, foreign and previously cancelled handles are ignored.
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
TaskHandle task_current_get(void);
size_t task_count();
