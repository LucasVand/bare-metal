#include "interrupt/interrupt_hal.h"
#include "mem.h"
#include "scheduler_hal.h"
#include "task_int.h"
#include <stddef.h>

extern void __bootstrap_task(void *arg, void (*entry)(void *));
_Static_assert(offsetof(Task, sp) == 12,
               "context.S requires Task.sp at offset 12");

void scheduler_entry(void) {
  task_yield();
}

void scheduler_start(void) {
  scheduler_hal_init();
  task_timer_start();
  task_idle_task_start();
}

void scheduler_hal_stack_setup(Task *task) {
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

void scheduler_hal_yield(void) { asm volatile("ecall" ::: "memory"); }
void scheduler_hal_idle(void) { asm volatile("wfi" ::: "memory"); }

bool scheduler_hal_irq_save_disable(void) {
  return interrupt_global_save_disable();
}

void scheduler_hal_irq_restore(bool enabled) {
  interrupt_global_restore(enabled);
}
