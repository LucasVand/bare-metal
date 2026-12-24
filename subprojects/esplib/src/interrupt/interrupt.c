
#include "interrupt.h"
#include "interrupt_int.h"
#include "scheduler_hal.h"
#include <stdint.h>

extern uint32_t __vector_table;
uint32_t rom_exception_entry = 0;

void common_c_int_handler(uint32_t cause, bool is_synchronous) {
  if (is_synchronous) {
    return;
  }
  if (scheduler_hal_handle_irq(cause)) {
    return;
  }

  irq_handle_interrupt(cause);
}

void interrupt_start() { interrupt_vector_table_start(); }
void interrupt_vector_table_start() {
  uint32_t old_mtvec;
  asm volatile("csrr %0, mtvec" : "=r"(old_mtvec));
  rom_exception_entry = old_mtvec & ~0xFFu;

  uint32_t new_mtvec = ((uint32_t)&__vector_table & ~0xFFu) | 0x1u;

  asm volatile("csrw mtvec, %0" ::"r"(new_mtvec));
}
