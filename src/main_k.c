#include "alloc.h"
#include "cores.h"
#include "cores/hp_core.h"
#include "cores/lp_core.h"
#include "interrupt.h"
#include "interrupt/interrupt_hal.h"
#include "stdio.h"
#include "sync.h"
#include "systimer.h"
#include "task.h"
#include <stdint.h>

TaskHandle main_handle;

LPSHARED volatile uint32_t lp_change;

LPRAM void lp_main(void *arg) {
  (void)arg;
  lp_change = 100;
  hp_core_stop();
}

void say(void *arg) {
  uint64_t now = systimer_now_ms();
  printf("say now %llu\r\n", now);
  printf("this is from a task1 (number: %d) \r\n", *(int *)arg);
}

void ack(void *arg) { systimer_int_clear(SYSTIMER_INT_TARGET1); }
void irq(void *arg) {
  PRINTLN("LP core number %u", lp_change);
  PRINTLN("LP core running %d", lp_core_is_running());
  PRINTLN("Y made it %d %llu", (int)arg, systimer_now_ms());
}
void say2(void *arg) {
  uint64_t now = systimer_now_ms();
  printf("say2 now %llu\r\n", now);
  printf("this is from a task2\r\n");

  IRQConfig c = (IRQConfig){.line = 3,
                            .source = INTERRUPT_SOURCE_SYSTIMER_TARGET1,
                            .arg = (void *)10,
                            .ack = ack,
                            .handler = irq,
                            .priority = 1000,
                            .irq_priority = 5,
                            .trigger = INTERRUPT_LEVEL};

  if (!irq_register(&c)) {
    PRINTLN("did not st upt");
  }

  systimer_int_enable(SYSTIMER_INT_TARGET1);
  systimer_target_periodic(1, 0, systimer_ms_to_ticks(1000));

  while (1) {
  }
}

int number = 10;

static void mutex_test_waiter(void *arg) {
  Mutex *mutex = arg;
  void *data;

  if (mutex_take_try(mutex, &data) || mutex_release(mutex)) {
    PRINTLN("mutex test FAIL: another task could take or release the lock");
    return;
  }

  if (!mutex_take(mutex, &data) ||
      mutex_get_owner(mutex) != task_current_get() || !mutex_release(mutex) ||
      mutex_is_locked(mutex)) {
    PRINTLN("mutex test FAIL: ownership handoff");
    return;
  }

  PRINTLN("mutex test PASS");
}

static void mutex_test(void) {
  static Mutex mutex;
  void *data;
  mutex_new(&mutex, NULL);

  if (mutex_is_locked(&mutex) || !mutex_take(&mutex, &data) ||
      !mutex_take_try(&mutex, &data) || !mutex_release(&mutex) ||
      mutex_get_owner(&mutex) != task_current_get()) {
    PRINTLN("mutex test FAIL: recursive locking");
    return;
  }

  // The higher-priority waiter runs until it blocks on the mutex.
  task_create(mutex_test_waiter, &mutex, 1);
  task_yield();
  if (!mutex_release(&mutex)) {
    PRINTLN("mutex test FAIL: owner could not release the lock");
  }
  task_yield();
}

void main(void *arg) {
  PRINTLN("LP core number %u", lp_change);
  // .lp_shared is NOLOAD. Initialize before releasing the LP core.
  lp_change = 0;
  if (!lp_core_init() || !lp_core_start()) {
    PRINTLN("LP startup failed");
  } else {
    PRINTLN("LP scheduler ready");
  }
  uint64_t now = systimer_now_ms();
  printf("hello from main before %llu\r\n", now);
  mutex_test();
  task_create(say, &number, 1);
  task_create(say2, NULL, 100);

  main_handle = task_current_get();
  while (1) {
  }

  uint64_t then = systimer_now_ms();
  printf("hello from main new %llu \n\r", then);
}
