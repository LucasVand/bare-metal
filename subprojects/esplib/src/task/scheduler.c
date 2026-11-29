
#include "task_int.h"
void scheduler_start() {
  scheduler_allocators_start();
  scheduler_interrupt_start();
}
