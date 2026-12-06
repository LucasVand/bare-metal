#pragma once

#include "collections.h"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

// Spinlock
typedef struct {
  _Atomic uint32_t locked;
  bool interrupts_were_enabled;
} SpinLock;

void spinlock_new(SpinLock *lock);
void spinlock_lock(SpinLock *lock);
bool spinlock_try_lock(SpinLock *lock);
void spinlock_unlock(SpinLock *lock);

// Single-core semaphore protected by interrupt masking.
typedef struct {
  uint32_t counter;
  uint32_t max;
  DoubleLinkedListNode waiting_queue;
} Semaphore;

void sem_new(Semaphore *sem, uint32_t inital_value, uint32_t max_value);

bool sem_take_timeout(Semaphore *sem, uint64_t timeout_ticks);
bool sem_take(Semaphore *sem);
bool sem_take_try(Semaphore *sem);

bool sem_give(Semaphore *sem);
