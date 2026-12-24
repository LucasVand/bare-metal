#include "sync.h"
#include "interrupt/interrupt_hal.h"
#include "task_int.h"

struct event_group_waiter {
  EventBits mask;
  EventBits matched;
  bool wait_all;
  bool clear_on_exit;
};

static EventBits event_group_match(EventBits bits, EventBits mask,
                                   bool wait_all) {
  EventBits matched = bits & mask;
  return wait_all && matched != mask ? 0 : matched;
}

void event_group_new(EventGroup *group, EventBits initial_bits) {
  if (!group) {
    return;
  }

  group->bits = initial_bits;
  dll_new(&group->waiting_queue);
}

void event_group_set(EventGroup *group, EventBits mask) {
  bool enabled = interrupt_global_save_disable();
  group->bits |= mask;

  EventBits bits_to_clear = 0;
  DoubleLinkedListNode *head = &group->waiting_queue;
  DoubleLinkedListNode *node = head->next;
  while (node != head) {
    Task *task = DOUBLE_LINKED_LIST_TO_CONTAINER(node, Task, event_link);
    node = node->next;
    struct event_group_waiter *waiter = task->event_group_waiter;
    EventBits matched =
        event_group_match(group->bits, waiter->mask, waiter->wait_all);
    if (matched == 0) {
      continue;
    }

    waiter->matched = matched;
    if (waiter->clear_on_exit) {
      bits_to_clear |= matched;
    }

    dll_remove(&task->event_link);
    dll_remove(&task->link);
    task->status = READY;
    task->wait_timed_out = false;
    task_int_ready_queue_push(task);
  }

  // Every eligible waiter matches against the same bits for this update.
  group->bits &= ~bits_to_clear;
  interrupt_global_restore(enabled);
}

void event_group_clear(EventGroup *group, EventBits mask) {
  bool enabled = interrupt_global_save_disable();
  group->bits &= ~mask;
  interrupt_global_restore(enabled);
}

EventBits event_group_get(const EventGroup *group) {
  bool enabled = interrupt_global_save_disable();
  EventBits bits = group->bits;
  interrupt_global_restore(enabled);
  return bits;
}

static EventBits event_group_wait(EventGroup *group, EventBits mask,
                                  bool clear_on_exit, uint64_t timeout_ticks,
                                  bool wait_all) {
  if (mask == 0) {
    return 0;
  }

  bool enabled = interrupt_global_save_disable();
  EventBits matched = event_group_match(group->bits, mask, wait_all);
  if (matched != 0 || timeout_ticks == 0) {
    if (clear_on_exit) {
      group->bits &= ~matched;
    }
    interrupt_global_restore(enabled);
    return matched;
  }

  Task *task = task_int_current;
  struct event_group_waiter waiter = {
      .mask = mask,
      .wait_all = wait_all,
      .clear_on_exit = clear_on_exit,
  };
  task->event_group_waiter = &waiter;
  // The scheduler removes event_link on timeout or cancellation.
  dll_push(&group->waiting_queue, &task->event_link);
  if (timeout_ticks == TASK_WAIT_FOREVER) {
    task->status = WAITING;
    task_yield();
  } else {
    task_delay(timeout_ticks);
  }

  task->event_group_waiter = NULL;
  interrupt_global_restore(enabled);
  return waiter.matched;
}

EventBits event_group_wait_all(EventGroup *group, EventBits mask,
                               bool clear_on_exit) {
  return event_group_wait(group, mask, clear_on_exit, TASK_WAIT_FOREVER, true);
}

EventBits event_group_wait_all_try(EventGroup *group, EventBits mask,
                                   bool clear_on_exit) {
  return event_group_wait(group, mask, clear_on_exit, 0, true);
}

EventBits event_group_wait_all_timeout(EventGroup *group, EventBits mask,
                                       bool clear_on_exit,
                                       uint64_t timeout_ticks) {
  return event_group_wait(group, mask, clear_on_exit, timeout_ticks, true);
}

EventBits event_group_wait_any(EventGroup *group, EventBits mask,
                               bool clear_on_exit) {
  return event_group_wait(group, mask, clear_on_exit, TASK_WAIT_FOREVER, false);
}

EventBits event_group_wait_any_try(EventGroup *group, EventBits mask,
                                   bool clear_on_exit) {
  return event_group_wait(group, mask, clear_on_exit, 0, false);
}

EventBits event_group_wait_any_timeout(EventGroup *group, EventBits mask,
                                       bool clear_on_exit,
                                       uint64_t timeout_ticks) {
  return event_group_wait(group, mask, clear_on_exit, timeout_ticks, false);
}
