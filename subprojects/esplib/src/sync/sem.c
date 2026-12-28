

#include "collections.h"
#include "critical.h"
#include "sync.h"
#include "task.h"
#include "task_int.h"

void sem_new(Semaphore *sem, uint32_t inital_value, uint32_t max_value) {
  if (!sem) {
    return;
  }
  *sem = (Semaphore){
      .counter = inital_value <= max_value ? inital_value : max_value,
      .max = max_value,
  };
  dll_new(&sem->waiting_queue);
}

bool sem_take_try(Semaphore *sem) { return sem_take_timeout(sem, 0); }
bool sem_take(Semaphore *sem) {
  return sem_take_timeout(sem, TASK_WAIT_FOREVER);
}
bool sem_take_timeout(Semaphore *sem, uint64_t timeout_ticks) {
  bool taken = true;
  CRITICAL_SECTION_START();

  if (sem->counter > 0) {
    sem->counter -= 1;
  } else if (timeout_ticks == 0) {
    taken = false;
  } else {
    Task *current_task = task_int_current;

    current_task->status = WAITING;
    dll_push_sorted(&sem->waiting_queue, &current_task->event_link,
                    task_cmp_event_link);

    if (timeout_ticks == TASK_WAIT_FOREVER) {
      task_yield();
    } else {
      task_delay(timeout_ticks);
    }

    dll_remove(&current_task->link);
    taken = !current_task->wait_timed_out;
  }

  CRITICAL_SECTION_END();
  return taken;
}
static Task *sem_next_task(Semaphore *sem) {
  return dll_pop_Task_event_link(&sem->waiting_queue);
}
bool sem_give(Semaphore *sem) {
  bool given = false;
  CRITICAL_SECTION_START();

  if (!dll_is_empty(&sem->waiting_queue)) {
    Task *next = sem_next_task(sem);

    next->status = READY;
    next->wait_timed_out = false;

    dll_remove(&next->link);
    task_int_ready_queue_push(next);
    given = true;
  } else if (sem->counter < sem->max) {
    sem->counter += 1;
    given = true;
  }

  CRITICAL_SECTION_END();
  return given;
}
