
#include "heap.h"
#include "task.h"
#include "collections.h"
#include "scheduler_hal.h"
#include "task_int.h"
#include "task_cross_core.h"
#include <stddef.h>
#include <stdint.h>

static DoubleLinkedListNode task_ready_queue_head = {
    .next = &task_ready_queue_head,
    .prev = &task_ready_queue_head,
};
Task *task_int_current = NULL;

uint32_t *scheduler_entry_sp;
size_t task_int_count = 0;

static Task *live_tasks;
static uint32_t next_task_id = 1;

#ifdef ESPLIB_LP_CORE
#define LOCAL_HANDLE_BITS (TASK_HANDLE_TARGET_LP | TASK_HANDLE_CREATOR_LP)
#else
#define LOCAL_HANDLE_BITS 0u
#endif

static Task **find_live_task(TaskHandle handle) {
  Task **link = &live_tasks;
  while (*link && (*link)->handle != handle) {
    link = &(*link)->next_live;
  }
  return link;
}

Task *task_int_lookup(TaskHandle handle) { return *find_live_task(handle); }

Task *task_int_unregister(TaskHandle handle) {
  Task **link = find_live_task(handle);
  Task *task = *link;
  if (task) {
    *link = task->next_live;
  }
  return task;
}

bool task_is_valid(TaskHandle handle) {
  bool enabled = scheduler_hal_irq_save_disable();
  bool valid = task_int_lookup(handle) != NULL;
  scheduler_hal_irq_restore(enabled);
  return valid;
}

size_t task_count() {
  bool enabled = scheduler_hal_irq_save_disable();
  size_t count = task_int_count;
  scheduler_hal_irq_restore(enabled);
  return count;
}

static void *align_task_stack(void *ptr) {
  const size_t ALIGNMENT = 16;
  uintptr_t addr = (uintptr_t)ptr;
  uintptr_t mask = ALIGNMENT - 1;
  return (void *)(addr & ~mask);
}

TaskHandle task_current_get(void) {
  return task_int_current ? task_int_current->handle : TASK_HANDLE_INVALID;
}

size_t task_int_ready_queue_size() {
  size_t size = dll_size(&task_ready_queue_head);
  return size;
}

void task_int_ready_queue_push(Task *task) {
  dll_push_sorted(&task_ready_queue_head, &task->link, task_cmp_link);
}

Task *task_int_ready_queue_next() {
  Task *out = dll_pop_Task_link(&task_ready_queue_head);
  while (out != NULL && out->status != READY) {
    out = dll_pop_Task_link(&task_ready_queue_head);
  }
  return out;
}

Task *task_int_create(void (*entry)(void *), void *args, size_t priority) {
  if (!entry) {
    return NULL;
  }
  Task *t = heap_alloc(sizeof(Task));
  uint8_t *stack = heap_alloc(TASK_STACK_SIZE);
  if (!t || !stack) {
    heap_free(t);
    heap_free(stack);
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

  t->sp = align_task_stack(t->sp);
  scheduler_hal_stack_setup(t);

  return t;
}

bool task_int_register(Task *t) {
  if (next_task_id > TASK_HANDLE_ID_MASK) {
    heap_free(t->original_sp);
    heap_free(t);
    return false;
  }
  task_int_register_handle(t, LOCAL_HANDLE_BITS | next_task_id++);
  return true;
}

void task_int_register_handle(Task *t, TaskHandle handle) {
  t->handle = handle;
  t->next_live = live_tasks;
  live_tasks = t;
  task_int_count++;
}

TaskHandle task_create(void (*entry)(void *), void *args, size_t priority) {
  Task *t = task_int_create(entry, args, priority);
  bool enabled = scheduler_hal_irq_save_disable();
  TaskHandle handle = TASK_HANDLE_INVALID;
  if (t && task_int_register(t)) {
    handle = t->handle;
    task_int_ready_queue_push(t);
  }
  scheduler_hal_irq_restore(enabled);
  return handle;
}

static TaskHandle create_on_core(TaskHandle target, void (*entry)(void *),
                                 void *args, size_t priority) {
  if (target == (LOCAL_HANDLE_BITS & TASK_HANDLE_TARGET_LP)) {
    return task_create(entry, args, priority);
  }

  // Share the creator's ID sequence with local tasks. Commit the ID only
  // after enqueue succeeds, while local interrupts are still masked.
  bool enabled = scheduler_hal_irq_save_disable();
  TaskHandle handle = TASK_HANDLE_INVALID;
  if (next_task_id <= TASK_HANDLE_ID_MASK) {
    TaskCommand cmd = {
        .type = TASK_CMD_CREATE,
        .handle = target | (LOCAL_HANDLE_BITS & TASK_HANDLE_CREATOR_LP) |
                  next_task_id,
        .entry = entry,
        .arg = args,
        .priority = priority,
    };
    if (task_cross_core_send(cmd)) {
      handle = cmd.handle;
      next_task_id++;
    }
  }
  scheduler_hal_irq_restore(enabled);
  return handle;
}

TaskHandle task_create_hp(void (*entry)(void *), void *args, size_t priority) {
  return create_on_core(0, entry, args, priority);
}

TaskHandle task_create_lp(void (*entry)(void *), void *args, size_t priority) {
  return create_on_core(TASK_HANDLE_TARGET_LP, entry, args, priority);
}

void task_yield() { scheduler_hal_yield(); }

extern Task idle_task;
void task_idle_task_start() { scheduler_hal_stack_setup(&idle_task); }
