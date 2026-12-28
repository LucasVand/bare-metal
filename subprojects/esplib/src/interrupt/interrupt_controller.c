
#include "alloc.h"
#include "critical.h"
#include "heap.h"
#include "interrupt/interrupt_hal.h"
#include "interrupt_int.h"
#include "sync.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

#include "interrupt_worker_hal.h"

typedef struct {
  IRQConfig config;
  void (*isr)(void *);
  void *arg;
} IRQIsr;

static IRQWorker *irq_workers[IRQ_WORKER_COUNT];
static IRQIsr irq_isrs[IRQ_WORKER_COUNT];

static void irq_worker_entry(void *arg) {
  IRQWorker *worker = arg;
  for (;;) {
    worker->config.handler(worker->config.arg);
    sem_take(&worker->pending);
  }
}

static bool irq_slot_occupied(uint32_t slot) {
  return irq_workers[slot] || irq_isrs[slot].isr;
}

bool irq_register(IRQConfig *config) {
  bool registered = false;
  CRITICAL_SECTION_START();
  if (config && config->ack && config->handler) {
    uint32_t slot = irq_hal_slot(config);
    if (slot < IRQ_WORKER_COUNT && !irq_slot_occupied(slot)) {
      IRQWorker *worker = heap_alloc(sizeof(*worker));
      if (worker) {
        *worker = (IRQWorker){.config = *config};
        sem_new(&worker->pending, 0, 1);

        Task *task =
            task_int_create(irq_worker_entry, worker, config->priority);
        if (task && task_int_register(task)) {
          worker->task = task->handle;
          task->status = WAITING;
          dll_push_sorted(&worker->pending.waiting_queue, &task->event_link,
                          task_cmp_event_link);

          irq_workers[slot] = worker;
          irq_hal_enable(config);
          registered = true;
        } else {
          heap_free(worker);
        }
      }
    }
  }
  CRITICAL_SECTION_END();
  return registered;
}

bool irq_register_isr(IRQConfigIsr *config) {
  bool registered = false;
  CRITICAL_SECTION_START();
  if (config && config->isr) {
    IRQConfig hal_config = {
        .source = config->source,
        .line = config->line,
        .irq_priority = config->irq_priority,
        .trigger = config->trigger,
    };
    uint32_t slot = irq_hal_slot(&hal_config);
    if (slot < IRQ_WORKER_COUNT && !irq_slot_occupied(slot)) {
      irq_isrs[slot] = (IRQIsr){
          .config = hal_config,
          .isr = config->isr,
          .arg = config->arg,
      };
      irq_hal_enable(&irq_isrs[slot].config);
      registered = true;
    }
  }
  CRITICAL_SECTION_END();
  return registered;
}

bool irq_unregister(interrupt_source_t source) {
  bool removed = false;
  CRITICAL_SECTION_START();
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
  if (!removed) {
    for (uint32_t slot = 0; slot < IRQ_WORKER_COUNT; ++slot) {
      IRQIsr *isr = &irq_isrs[slot];
      if (!isr->isr || isr->config.source != source) {
        continue;
      }
      irq_hal_disable(&isr->config);
      *isr = (IRQIsr){0};
      removed = true;
      break;
    }
  }
  CRITICAL_SECTION_END();
  return removed;
}

bool irq_handle_interrupt(uint32_t slot) {
  if (slot >= IRQ_WORKER_COUNT) {
    return false;
  }
  IRQIsr *isr = &irq_isrs[slot];
  if (isr->isr) {
    isr->isr(isr->arg);
    irq_hal_ack(&isr->config);
    return true;
  }
  IRQWorker *worker = irq_workers[slot];
  if (!worker) {
    return false;
  }
  worker->acknowledging = true;
  worker->config.ack(worker->config.arg);
  worker->acknowledging = false;
  irq_hal_ack(&worker->config);
  sem_give(&worker->pending);
  return true;
}
