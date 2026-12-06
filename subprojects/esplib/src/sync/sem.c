

#include "collections.h"
#include "interrupt.h"
#include "sync.h"
#include "task.h"
#include "task_int.h"

void sem_new(Semaphore *sem, uint32_t inital_value, uint32_t max_value) {
  if (!sem) {
    return;
  }
  SpinLock lock;
  spinlock_new(&lock);

  *sem = (Semaphore){
      .counter = inital_value <= max_value ? inital_value : max_value,
      .max = max_value,
      .lock = lock,
  };
  dll_new(&sem->waiting_queue);
}

bool sem_take_try(Semaphore *sem) { return sem_take_timeout(sem, 0); }
bool sem_take(Semaphore *sem) {
  return sem_take_timeout(sem, TASK_WAIT_FOREVER);
}
bool sem_take_timeout(Semaphore *sem, uint64_t timeout_ticks) {
  bool enabled = interrupt_global_save_disable();

  task_int_lock();
  spinlock_lock(&sem->lock);

  if (sem->counter > 0) {
    sem->counter -= 1;
    spinlock_unlock(&sem->lock);
    task_int_unlock();
    interrupt_global_restore(enabled);

    return true;
  }

  if (timeout_ticks == 0) {
    spinlock_unlock(&sem->lock);
    task_int_unlock();
    interrupt_global_restore(enabled);

    return false;
  }

  Task *current_task = task_current_get();

  current_task->status = WAITING;
  dll_push_sorted(&sem->waiting_queue, &current_task->event_link,
                  task_cmp_event_link);

  spinlock_unlock(&sem->lock);
  task_int_unlock();
  if (timeout_ticks == TASK_WAIT_FOREVER) {
    task_yield();
  } else {
    task_delay(timeout_ticks);
  }

  interrupt_global_restore(enabled);

  if (current_task->wait_timed_out) {
    return false;
  }

  return true;
}
static Task *sem_next_task(Semaphore *sem) {
  return dll_pop_Task_event_link(&sem->waiting_queue);
}
bool sem_give(Semaphore *sem) {
  bool enabled = interrupt_global_save_disable();

  task_int_lock();
  spinlock_lock(&sem->lock);

  if (!dll_is_empty(&sem->waiting_queue)) {
    Task *current = task_current_get();
    Task *next = sem_next_task(sem);

    next->status = READY;
    next->wait_timed_out = false;

    dll_remove(&next->link);
    task_int_ready_queue_push(next);

    if (task_cmp_link(&current->link, &next->link) >= 0) {
      spinlock_unlock(&sem->lock);
      task_int_unlock();
      task_yield();
    } else {
      spinlock_unlock(&sem->lock);
      task_int_unlock();
    }

    interrupt_global_restore(enabled);
    return true;
  }

  if (sem->counter < sem->max) {
    sem->counter += 1;
    spinlock_unlock(&sem->lock);
    task_int_unlock();
    interrupt_global_restore(enabled);
    return true;
  }

  spinlock_unlock(&sem->lock);
  task_int_unlock();
  interrupt_global_restore(enabled);
  return false;
}
