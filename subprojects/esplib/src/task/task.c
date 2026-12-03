
#include "task.h"
#include "alloc.h"
#include "collections.h"
#include "interrupt.h"
#include "mem.h"
#include "stdio.h"
#include "task_int.h"
#include <stddef.h>
#include <stdint.h>

extern void __bootstrap_task(void *arg, void (*entry)(void *));
void task_yield(void);
void end_scheduler(void);

extern MinHeap task_waiting_queue;
MinHeap task_queue;

Task *task_current = NULL;

uint32_t *scheduler_entry_sp;

static void *align_task_stack(void *ptr) {
  const size_t ALIGNMENT = 16;
  uintptr_t addr = (uintptr_t)ptr;
  uintptr_t mask = ALIGNMENT - 1;
  return (void *)(addr & ~mask);
}

int task_cmp(const void *a, const void *b) {
  Task *at = *(Task **)a;
  Task *bt = *(Task **)b;

  if (at->priority < bt->priority) {
    return 1;
  } else if (at->priority == bt->priority) {
    if (at->ready_order < bt->ready_order) {
      return 1;
    }
    return -1;
  }
  return -1;
}

int task_waiting_cmp(const void *a, const void *b) {
  Task *at = *(Task **)a;
  Task *bt = *(Task **)b;

  if (at->wake_up > bt->wake_up) {
    return 1;
  } else if (at->wake_up == bt->wake_up) {
    return 0;
  }
  return -1;
}
void scheduler_allocators_start() {
  printf("Starting scheduler allocators\n");
  min_heap_new_dynamic(&task_queue, sizeof(Task *), task_cmp);

  min_heap_new_dynamic(&task_waiting_queue, sizeof(Task *), task_waiting_cmp);
}
void scheduler_allocators_destory() {
  min_heap_destroy(&task_queue);
  min_heap_destroy(&task_waiting_queue);
}

void task_current_status_set(task_status_t status) {
  task_current->status = status;
}
task_status_t task_current_status_get() { return task_current->status; }

TaskHandle task_current_get() { return (TaskHandle)task_current; }

void task_stack_setup(Task *task) {
  // Word offsets in the 128-byte frame restored by __common_isr.
  enum {
    FRAME_WORDS = 32,
    GP_WORD = 0,
    TP_WORD = 2,
    A0_WORD = 8,
    A1_WORD = 9,
    MEPC_WORD = 30,
    MSTATUS_WORD = 31,
    MSTATUS_MPP_MACHINE = 3u << 11,
    MSTATUS_MPIE = 1u << 7,
  };

  uint32_t *frame = task->sp - FRAME_WORDS;
  memset(frame, 0, FRAME_WORDS * sizeof(*frame));

  uint32_t gp, tp;
  asm volatile("mv %0, gp" : "=r"(gp));
  asm volatile("mv %0, tp" : "=r"(tp));

  frame[GP_WORD] = gp;
  frame[TP_WORD] = tp;
  frame[A0_WORD] = (uintptr_t)task->arg;
  frame[A1_WORD] = (uintptr_t)task->entry;
  frame[MEPC_WORD] = (uintptr_t)__bootstrap_task;
  frame[MSTATUS_WORD] = MSTATUS_MPP_MACHINE | MSTATUS_MPIE;
  task->sp = frame;
}

void task_queue_push(Task **task) {
  static uint64_t next_ready_order = 0;

  (*task)->ready_order = next_ready_order;
  next_ready_order += 1;
  min_heap_push(&task_queue, task);
}

Task *task_queue_next_ready() {
  Task *out = NULL;
  if (!min_heap_pop(&task_queue, &out)) {
    return NULL;
  }

  while (out != NULL && out->status != READY) {
    if (!min_heap_pop(&task_queue, &out)) {
      return NULL;
    }
  }
  return out;
}

TaskHandle task_create(void (*entry)(void *), void *args, size_t priority) {
  bool enabled = interrupt_global_save_disable();

  Task *t = heap_alloc(sizeof(Task));
  uint8_t *stack = heap_alloc(TASK_STACK_SIZE);
  if (!t || !stack) {
    return NULL;
  }

  t->original_sp = (uint32_t *)stack;
  t->sp = (uint32_t *)(stack + TASK_STACK_SIZE);
  // ensure that the stack is aligned
  t->sp = align_task_stack(t->sp);

  t->entry = entry;
  t->arg = args;
  t->status = READY;
  t->priority = priority;

  task_stack_setup(t);
  task_queue_push(&t);

  interrupt_global_restore(enabled);
  return (TaskHandle)t;
}

void task_cancel(TaskHandle handle) {
  Task *task = (Task *)handle;
  task->status = CANCELLED;
}

void task_free(Task *task) {
  heap_free(task->original_sp);
  heap_free(task);
}

void task_yield() { asm volatile("ecall" ::: "memory"); }
