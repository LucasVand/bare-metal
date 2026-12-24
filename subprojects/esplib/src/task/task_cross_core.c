#include "task_cross_core.h"
#include "collections.h"
#include "scheduler_hal.h"
#include "sync.h"
#include "task_int.h"
#include <stdatomic.h>

enum { HP = 0, LP = 1, COMMAND_CAPACITY = 20 };
#ifdef ESPLIB_LP_CORE
enum { LOCAL = LP, REMOTE = HP };
#else
enum { LOCAL = HP, REMOTE = LP };
#endif

typedef struct {
  SpinLock lock;
  Queue queue;
  TaskCommand storage[COMMAND_CAPACITY];
} Inbox;

static Inbox inbox[2] __attribute__((section(".hp_commands"), used));

// Retained LP SRAM. Use only aligned loads/stores and fences here, no AMOs.
// HP publishes readiness, LP publishes whether it might touch an HP lock.
static struct {
  _Atomic uint32_t hp_ready;
  _Atomic uint32_t lp_busy;
} gate __attribute__((section(".queue_state"), used));

#ifndef ESPLIB_LP_CORE
void task_cross_core_suspend(void) {
  atomic_store(&gate.hp_ready, 0);
  while (atomic_load(&gate.lp_busy)) {
  }
}

void task_cross_core_resume(void) { atomic_store(&gate.hp_ready, 1); }

void task_cross_core_clear_lp(void) {
  Inbox *box = &inbox[LP];
  spinlock_lock(&box->lock);
  queue_new(&box->queue, box->storage, sizeof(box->storage), sizeof(TaskCommand));
  spinlock_unlock(&box->lock);
}

void task_cross_core_init(void) {
  atomic_store(&gate.hp_ready, 0);
  atomic_store(&gate.lp_busy, 0);
  for (unsigned i = 0; i < 2; ++i) {
    Inbox *box = &inbox[i];
    spinlock_new(&box->lock);
    spinlock_lock(&box->lock);
    queue_new(&box->queue, box->storage, sizeof(box->storage),
              sizeof(TaskCommand));
    spinlock_unlock(&box->lock);
  }
  task_cross_core_resume();
}
#endif

// Mask local interrupts so a nested caller cannot clear another access's
// busy flag. Sequential consistency orders the LP claim against HP suspend.
static bool inbox_lock(Inbox *box, bool *enabled) {
  *enabled = scheduler_hal_irq_save_disable();
#ifdef ESPLIB_LP_CORE
  atomic_store(&gate.lp_busy, 1);
#endif
  if (!atomic_load(&gate.hp_ready)) {
#ifdef ESPLIB_LP_CORE
    atomic_store(&gate.lp_busy, 0);
#endif
    scheduler_hal_irq_restore(*enabled);
    return false;
  }
  spinlock_lock(&box->lock);
  return true;
}

static void inbox_unlock(Inbox *box, bool enabled) {
  spinlock_unlock(&box->lock);
#ifdef ESPLIB_LP_CORE
  atomic_store(&gate.lp_busy, 0);
#endif
  scheduler_hal_irq_restore(enabled);
}

bool task_cross_core_send(TaskCommand command) {
  if (!(command.handle & TASK_HANDLE_ID_MASK) ||
      ((command.handle & TASK_HANDLE_TARGET_LP) != 0) != (REMOTE == LP) ||
      (command.type != TASK_CMD_CREATE && command.type != TASK_CMD_DELETE) ||
      (command.type == TASK_CMD_CREATE &&
       (!command.entry ||
        ((command.handle & TASK_HANDLE_CREATOR_LP) != 0) != (LOCAL == LP)))) {
    return false;
  }
  Inbox *box = &inbox[REMOTE];
  bool enabled;
  if (!inbox_lock(box, &enabled)) {
    return false;
  }
  bool ok = queue_push(&box->queue, &command);
  inbox_unlock(box, enabled);
  return ok;
}

bool task_cross_core_receive(TaskCommand *out) {
  Inbox *box = &inbox[LOCAL];
  bool enabled;
  if (!inbox_lock(box, &enabled)) {
    return false;
  }
  bool ok = queue_pop(&box->queue, out);
  inbox_unlock(box, enabled);
  return ok;
}

void task_cross_core_drain(void) {
  if (!atomic_load(&gate.hp_ready)) {
    return;
  }
  // One full inbox per switch bounds interrupt latency under continuous sends.
  // receive releases the spinlock before touching the scheduler or heap.
  TaskCommand cmd;
  for (unsigned i = 0; i < COMMAND_CAPACITY && task_cross_core_receive(&cmd);
       ++i) {
    switch (cmd.type) {
    case TASK_CMD_CREATE: {
      if (task_int_lookup(cmd.handle)) {
        break;
      }
      Task *task = task_int_create(cmd.entry, cmd.arg, cmd.priority);
      if (task) {
        task_int_register_handle(task, cmd.handle);
        task_int_ready_queue_push(task);
      }
      break;
    }
    case TASK_CMD_DELETE:
      task_cancel(cmd.handle);
      // A following CREATE may need the just-released stack, especially on LP.
      task_cleanup();
      break;
    }
  }
}
