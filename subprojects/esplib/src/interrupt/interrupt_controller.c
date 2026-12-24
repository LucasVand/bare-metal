
#include "heap.h"
#include "alloc.h"
#include "interrupt/interrupt_hal.h"
#include "interrupt_int.h"
#include "sync.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

#include "interrupt_worker_hal.h"

static IRQWorker *irq_workers[IRQ_WORKER_COUNT];

static void irq_worker_entry(void *arg) {
  IRQWorker *worker = arg;
  for (;;) {
    worker->config.handler(worker->config.arg);
    sem_take(&worker->pending);
  }
}

bool irq_register(IRQConfig *config) {
  bool enabled = interrupt_global_save_disable();
  if (!config || !config->ack || !config->handler) {
    interrupt_global_restore(enabled);
    return false;
  }

  uint32_t slot = irq_hal_slot(config);
  if (slot >= IRQ_WORKER_COUNT || irq_workers[slot]) {
    interrupt_global_restore(enabled);
    return false;
  }

  IRQWorker *worker = heap_alloc(sizeof(*worker));
  if (!worker) {
    interrupt_global_restore(enabled);
    return false;
  }
  *worker = (IRQWorker){.config = *config};
  sem_new(&worker->pending, 0, 1);

  Task *task = task_int_create(irq_worker_entry, worker, config->priority);
  if (!task || !task_int_register(task)) {
    heap_free(worker);
    interrupt_global_restore(enabled);
    return false;
  }
  worker->task = task->handle;
  task->status = WAITING;
  dll_push_sorted(&worker->pending.waiting_queue, &task->event_link,
                  task_cmp_event_link);

  irq_workers[slot] = worker;
  irq_hal_enable(config);
  interrupt_global_restore(enabled);
  return true;
}

bool irq_unregister(interrupt_source_t source) {
  bool enabled = interrupt_global_save_disable();
  bool removed = false;
  for (uint32_t slot = 0; slot < IRQ_WORKER_COUNT; ++slot) {
    IRQWorker *worker = irq_workers[slot];
    if (!worker || worker->config.source != source) {
      continue;
    }

    // Only this worker waits on its private semaphore. A handler blocked
    // elsewhere is still busy, even though its task is also WAITING.
    if (worker->acknowledging || worker->pending.counter ||
        dll_is_empty(&worker->pending.waiting_queue)) {
      break;
    }

    irq_hal_disable(&worker->config);
    irq_workers[slot] = NULL;
    // Cancellation unlinks the waiter before its semaphore is freed.
    task_cancel(worker->task);
    heap_free(worker);
    removed = true;
    break;
  }
  interrupt_global_restore(enabled);
  return removed;
}

bool irq_handle_interrupt(uint32_t slot) {
  if (slot >= IRQ_WORKER_COUNT || !irq_workers[slot]) {
    return false;
  }
  IRQWorker *worker = irq_workers[slot];
  worker->acknowledging = true;
  worker->config.ack(worker->config.arg);
  worker->acknowledging = false;
  irq_hal_ack(&worker->config);
  sem_give(&worker->pending);
  return true;
}
