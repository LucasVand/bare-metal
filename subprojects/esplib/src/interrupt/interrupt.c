#include "cores/hp_hal.h"
#include "interrupt_int.h"
#include <stdint.h>

extern uint32_t __vector_table;
uint32_t rom_exception_entry = 0;

void interrupt_start() { interrupt_vector_table_start(); }
void interrupt_vector_table_start() {
  rom_exception_entry = hp_hal_set_vector_table((uintptr_t)&__vector_table);
}
