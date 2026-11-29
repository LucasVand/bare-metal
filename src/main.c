#include "stdio.h"
#include "systimer.h"
#include "task.h"
#include <stdint.h>

void say(void *arg) {
  printf("this is from a task1 (number: %d) \r\n", *(int *)arg);
}

void say2(void *arg) { printf("this is from a task2\r\n"); }

int number = 10;

void main(void *arg) {
  uint64_t now = systimer_now_ms();
  printf("hello from main before %llu\r\n", now);
  task_create(say, &number, 1);
  task_create(say2, NULL, 100);

  task_delay_ms(1000);

  uint64_t then = systimer_now_ms();
  printf("hello from main new %llu \n\r", then);
}
