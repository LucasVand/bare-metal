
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
  worker->config = *config;
  sem_new(&worker->pending, 0, 1);

  Task *task = task_int_create(irq_worker_entry, worker, config->priority);
  if (!task || !task_int_register(task)) {
    heap_free(worker);
    interrupt_global_restore(enabled);
    return false;
  }
  task->status = WAITING;
  dll_push_sorted(&worker->pending.waiting_queue, &task->event_link,
                  task_cmp_event_link);

  irq_workers[slot] = worker;
  irq_hal_enable(config);
  interrupt_global_restore(enabled);
  return true;
}

bool irq_handle_interrupt(uint32_t slot) {
  if (slot >= IRQ_WORKER_COUNT || !irq_workers[slot]) {
    return false;
  }
  IRQWorker *worker = irq_workers[slot];
  worker->config.ack(worker->config.arg);
  irq_hal_ack(&worker->config);
  sem_give(&worker->pending);
  return true;
}
