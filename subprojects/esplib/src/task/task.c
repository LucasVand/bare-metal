
#include "task.h"
#include "collections.h"
#include "scheduler_hal.h"
#include "task_int.h"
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
  t->handle = LOCAL_HANDLE_BITS | next_task_id++;
  t->next_live = live_tasks;
  live_tasks = t;
  task_int_count++;
  return true;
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

void task_yield() { scheduler_hal_yield(); }

extern Task idle_task;
void task_idle_task_start() { scheduler_hal_stack_setup(&idle_task); }
