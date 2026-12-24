
#include "alloc.h"
#include "interrupt/interrupt_hal.h"
#include "interrupt_int.h"
#include "sync.h"
#include "task.h"
#include "task_int.h"
#include <stdint.h>

#define IRQ_WORKER_COUNT 29
#define IRQ_INTERRUPT_RESERVED_COUNT 2

static IRQWorker *irq_workers[IRQ_WORKER_COUNT] = {0};

static IRQWorker *irq_worker_get_or_create(uint32_t line) {
  IRQWorker *worker = irq_workers[line - IRQ_INTERRUPT_RESERVED_COUNT];

  if (!worker) {
    worker = heap_alloc(sizeof(IRQWorker));
    if (!worker) {
      return NULL;
    }
  }
  irq_workers[line - IRQ_INTERRUPT_RESERVED_COUNT] = worker;
  return worker;
}
static IRQWorker *irq_worker_get(uint32_t line) {
  return irq_workers[line - IRQ_INTERRUPT_RESERVED_COUNT];
}
static void irq_worker_entry(void *arg) {
  IRQWorker *worker = arg;
  for (;;) {
    worker->config.handler(worker->config.arg);
    sem_take(&worker->pending);
  }
}

bool irq_register(IRQConfig *config) {
  bool enabled = interrupt_global_save_disable();
  if (!config || !config->ack || !config->handler ||
      !interrupt_line_valid(config->line)) {
    interrupt_global_restore(enabled);
    return false;
  }

  IRQWorker *worker = irq_worker_get_or_create(config->line);
  if (!worker) {
    interrupt_global_restore(enabled);
    return false;
  }

  bool already_used = interrupt_line_enabled(config->line);
  bool line_config = interrupt_line_configure(config->line, config->trigger,
                                              config->irq_priority);
  bool is_disabled =
      interrupt_matrix_get_route(config->source) == INTERRUPT_LINE_DISABLED;
  if (!line_config || already_used || !is_disabled) {
    interrupt_global_restore(enabled);
    return false;
  }
  worker->config = *config;
  sem_new(&worker->pending, 0, 1);

  Task *task = task_int_create(irq_worker_entry, worker, config->priority);
  if (!task || !task_int_register(task)) {
    interrupt_global_restore(enabled);
    return false;
  }
  task->status = WAITING;
  dll_push_sorted(&worker->pending.waiting_queue, &task->event_link,
                  task_cmp_event_link);

  interrupt_matrix_route(config->source, config->line);
  interrupt_line_enable(config->line);

  interrupt_global_restore(enabled);

  return true;
}
void irq_handle_interrupt(uint32_t line) {
  if (!interrupt_line_valid(line)) {
    return;
  }
  IRQWorker *worker = irq_worker_get(line);
  if (!worker) {
    return;
  }
  worker->config.ack(worker->config.arg);

  if (worker->config.trigger == INTERRUPT_EDGE) {
    interrupt_line_ack_edge(line);
  }

  sem_give(&worker->pending);
}
