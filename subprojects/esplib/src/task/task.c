
#include "task.h"
#include "alloc.h"
#include "collections.h"
#include "interrupt.h"
#include "mem.h"
#include "stdio.h"
#include "sync.h"
#include "task_int.h"
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

extern void __bootstrap_task(void *arg, void (*entry)(void *));
void task_yield(void);
void end_scheduler(void);

static DoubleLinkedListNode task_ready_queue_head = {
    .next = &task_ready_queue_head,
    .prev = &task_ready_queue_head,
};
static SpinLock task_int_spin_lock;

static SpinLock task_ready_queue_lock;

Task *task_int_current = NULL;

uint32_t *scheduler_entry_sp;
atomic_size_t task_int_count = ATOMIC_VAR_INIT(0);

size_t task_count() {
  return atomic_load_explicit(&task_int_count, memory_order_relaxed);
}

static void *align_task_stack(void *ptr) {
  const size_t ALIGNMENT = 16;
  uintptr_t addr = (uintptr_t)ptr;
  uintptr_t mask = ALIGNMENT - 1;
  return (void *)(addr & ~mask);
}

TaskHandle task_current_get() { return (TaskHandle)task_int_current; }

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

size_t task_int_ready_queue_size() {
  spinlock_lock(&task_ready_queue_lock);
  size_t size = dll_size(&task_ready_queue_head);
  spinlock_unlock(&task_ready_queue_lock);
  return size;
}

void task_int_ready_queue_push(Task *task) {
  spinlock_lock(&task_ready_queue_lock);
  dll_push_sorted(&task_ready_queue_head, &task->link, task_cmp_link);
  spinlock_unlock(&task_ready_queue_lock);
}

Task *task_int_ready_queue_next() {
  spinlock_lock(&task_ready_queue_lock);
  Task *out = dll_pop_Task_link(&task_ready_queue_head);
  while (out != NULL && out->status != READY) {
    out = dll_pop_Task_link(&task_ready_queue_head);
  }
  spinlock_unlock(&task_ready_queue_lock);
  return out;
}

TaskHandle task_create(void (*entry)(void *), void *args, size_t priority) {
  bool enabled = interrupt_global_save_disable();

  Task *t = heap_alloc(sizeof(Task));
  uint8_t *stack = heap_alloc(TASK_STACK_SIZE);
  if (!t || !stack) {
    heap_free(t);
    heap_free(stack);
    interrupt_global_restore(enabled);
    return NULL;
  }

  *t = (Task){
      .original_sp = (uint32_t *)stack,
      .sp = (uint32_t *)(stack + TASK_STACK_SIZE),
      .entry = entry,
      .arg = args,
      .status = READY,
      .priority = priority,
      .link = (DoubleLinkedListNode){0},
      .event_link = (DoubleLinkedListNode){0},
  };

  t->sp = align_task_stack(t->sp), task_stack_setup(t);
  task_int_ready_queue_push(t);
  task_int_count += 1;
  atomic_fetch_add_explicit(&task_int_count, 1, memory_order_relaxed);

  interrupt_global_restore(enabled);
  return (TaskHandle)t;
}

void task_yield() { asm volatile("ecall" ::: "memory"); }

void task_int_ready_start() {
  spinlock_new(&task_ready_queue_lock);
  spinlock_new(&task_int_spin_lock);
}
void task_int_lock() { spinlock_lock(&task_int_spin_lock); }
void task_int_unlock() { spinlock_unlock(&task_int_spin_lock); }
