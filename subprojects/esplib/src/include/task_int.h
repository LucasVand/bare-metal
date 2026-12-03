
#pragma once

#include "task.h"
#include <stddef.h>
#include <stdint.h>

#define TASK_MAX 5
#define TASK_STACK_SIZE 2048

typedef struct {
  void (*entry)(void *);
  void *arg;
  task_status_t status;
  uint32_t *sp;
  uint32_t *original_sp;
  size_t priority;
  uint64_t wake_up;
  uint64_t ready_order;
} Task;

enum {
  TASK_WAKEUP_INTERRUPT_LINE = 1,
  TASK_PREEMPTIVE_TIME_SLICE_DURATION_MS = 10
};

/// Starts the scheduler, will exit after all tasks are completed
void scheduler_entry();

/// Initalizes the required allocators to enable task creation
void scheduler_allocators_start();
void scheduler_allocators_destory();

void scheduler_start();
void scheduler_interrupt_start();

void task_delay_interrupt();

void task_wake_due();

void task_queue_push(Task **task);
Task *task_queue_next_ready();
void task_free(Task *task);
