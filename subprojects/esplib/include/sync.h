#pragma once

#include "collections.h"
#include "task.h"
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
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

// Single-core semaphore
typedef struct {
  uint32_t counter;
  uint32_t max;
  DoubleLinkedListNode waiting_queue;
} Semaphore;

void sem_new(Semaphore *sem, uint32_t inital_value, uint32_t max_value);

void sem_waiting_queue_push(Semaphore *sem, TaskHandle *task);
bool sem_take_timeout(Semaphore *sem, uint64_t timeout_ticks);
bool sem_take(Semaphore *sem);
bool sem_take_try(Semaphore *sem);

bool sem_give(Semaphore *sem);

// Single-core mutex

typedef struct {
  TaskHandle held;
  size_t held_count;
  void *data;
  DoubleLinkedListNode waiting_queue;
} Mutex;

void mutex_new(Mutex *mut, void *data);

bool mutex_take(Mutex *mut, void **out);
bool mutex_take_try(Mutex *mut, void **out);
bool mutex_take_timeout(Mutex *mut, void **out, uint64_t timeout);
bool mutex_release(Mutex *mut);

bool mutex_is_locked(const Mutex *mut);
TaskHandle mutex_get_owner(const Mutex *mut);

// Single-core event group
typedef uint32_t EventBits;

typedef struct {
  EventBits bits;
  DoubleLinkedListNode waiting_queue;
} EventGroup;

void event_group_new(EventGroup *group, EventBits initial_bits);
void event_group_set(EventGroup *group, EventBits mask);
void event_group_clear(EventGroup *group, EventBits mask);
EventBits event_group_get(const EventGroup *group);

EventBits event_group_wait_all(EventGroup *group, EventBits mask,
                               bool clear_on_exit, uint64_t timeout_ticks);
EventBits event_group_wait_any(EventGroup *group, EventBits mask,
                               bool clear_on_exit, uint64_t timeout_ticks);
