#include "interrupt.h"
#include "sync.h"

void spinlock_new(SpinLock *lock) {
  atomic_init(&lock->locked, 0);
  lock->interrupts_were_enabled = false;
}

static bool spinlock_try_acquire(SpinLock *lock, bool interrupts_were_enabled) {
  if (atomic_exchange_explicit(&lock->locked, 1, memory_order_acquire) != 0) {
    return false;
  }
  lock->interrupts_were_enabled = interrupts_were_enabled;
  return true;
}

void spinlock_lock(SpinLock *lock) {
  bool interrupts_were_enabled = interrupt_global_save_disable();
  while (!spinlock_try_acquire(lock, interrupts_were_enabled)) {
  }
}

bool spinlock_try_lock(SpinLock *lock) {
  bool interrupts_were_enabled = interrupt_global_save_disable();
  if (spinlock_try_acquire(lock, interrupts_were_enabled)) {
    return true;
  }
  interrupt_global_restore(interrupts_were_enabled);
  return false;
}

void spinlock_unlock(SpinLock *lock) {
  bool interrupts_were_enabled = lock->interrupts_were_enabled;
  atomic_store_explicit(&lock->locked, 0, memory_order_release);
  interrupt_global_restore(interrupts_were_enabled);
}
