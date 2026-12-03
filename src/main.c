#include "stdio.h"
#include "systimer.h"
#include "task.h"
#include <stdint.h>

TaskHandle main_handle;

void say(void *arg) {
  uint64_t now = systimer_now_ms();
  printf("say now %llu\r\n", now);
  printf("this is from a task1 (number: %d) \r\n", *(int *)arg);
  task_delay_ms(2000);
  task_cancel(main_handle);
}

void say2(void *arg) {
  uint64_t now = systimer_now_ms();
  printf("say2 now %llu\r\n", now);
  printf("this is from a task2\r\n");
}

int number = 10;

void main(void *arg) {
  uint64_t now = systimer_now_ms();
  printf("hello from main before %llu\r\n", now);
  task_create(say, &number, 1);
  task_create(say2, NULL, 100);

  main_handle = task_current_get();
  while (1) {
  }

  uint64_t then = systimer_now_ms();
  printf("hello from main new %llu \n\r", then);
}
