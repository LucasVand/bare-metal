
#pragma once

#include "collections.h"
#include "task.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef ESPLIB_LP_CORE
#define TASK_STACK_SIZE 512
#else
#define TASK_STACK_SIZE 2048
#endif

#define TASK_WAIT_FOREVER UINT64_MAX

struct event_group_waiter;

typedef struct task_s {
  void (*entry)(void *);
  void *arg;
  task_status_t status;
  uint32_t *sp;
  uint32_t *original_sp;
  size_t priority;
  uint64_t wake_up;
  uint32_t notification_bits;
  bool wait_timed_out;
  bool notification_pending;
  bool notification_waiting;
  DoubleLinkedListNode link;
  DoubleLinkedListNode event_link;
  struct event_group_waiter *event_group_waiter;
  TaskHandle handle;
  struct task_s *next_live;
} Task;

extern Task *task_int_current;
// Registry operations require scheduler interrupts to be masked.
// Registration takes ownership and frees the task on ID exhaustion.
bool task_int_register(Task *task);
// Link a new task with a unique handle reserved by its creator.
void task_int_register_handle(Task *task, TaskHandle handle);
Task *task_int_lookup(TaskHandle handle);
Task *task_int_unregister(TaskHandle handle);

DLL_DEFINE_NODE_OPERATION(peek, Task, link)
DLL_DEFINE_NODE_OPERATION(pop, Task, link)
DLL_DEFINE_NODE_OPERATION(peek, Task, event_link)
DLL_DEFINE_NODE_OPERATION(pop, Task, event_link)

enum {
  TASK_PREEMPTIVE_TIME_SLICE_DURATION_MS = 10
};

// HP exits after the last task. LP idles to accept cross-core work.
void scheduler_entry();

void scheduler_start();

void task_timer_start(void);
void task_idle_task_start();

// Scheduler queue operations and cleanup require interrupts to be masked.
void task_wake_due();

void task_int_ready_queue_push(Task *task);
Task *task_int_ready_queue_next();
size_t task_int_ready_queue_size();

void task_int_waiting_queue_push(Task *task);
Task *task_int_waiting_queue_next();
size_t task_int_waiting_queue_size();

void task_cleanup();
Task *task_int_create(void (*entry)(void *), void *args, size_t priority);

// Define task_cmp_<Member> using the named Task list node.
// Return -1 for higher priority, 1 for lower priority, and 0 for a tie.
#define TASK_DEFINE_CMP(Member)                                                \
  static inline int task_cmp_##Member(const DoubleLinkedListNode *a,           \
                                      const DoubleLinkedListNode *b) {         \
    const Task *left = DOUBLE_LINKED_LIST_TO_CONTAINER(a, Task, Member);       \
    const Task *right = DOUBLE_LINKED_LIST_TO_CONTAINER(b, Task, Member);      \
    if (left->priority > right->priority) {                                    \
      return -1;                                                               \
    }                                                                          \
    if (left->priority < right->priority) {                                    \
      return 1;                                                                \
    }                                                                          \
    return 0;                                                                  \
  }

TASK_DEFINE_CMP(link)
TASK_DEFINE_CMP(event_link)

// Return -1 if a wakes earlier than b, 1 if a wakes later,
// and 0 if their wake-up times are equal.
static inline int task_waiting_cmp(const DoubleLinkedListNode *a,
                                   const DoubleLinkedListNode *b) {
  Task *at = DOUBLE_LINKED_LIST_TO_CONTAINER(a, Task, link);
  Task *bt = DOUBLE_LINKED_LIST_TO_CONTAINER(b, Task, link);

  if (at->wake_up > bt->wake_up) {
    return 1;
  } else if (at->wake_up == bt->wake_up) {
    return 0;
  }
  return -1;
}
