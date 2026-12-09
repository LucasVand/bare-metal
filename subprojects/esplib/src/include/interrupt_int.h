
#include "interrupt.h"
#include "sync.h"
#include <stdint.h>

void interrupt_vector_table_start();
void interrupt_start();

typedef struct {
  IRQConfig config;
  Semaphore pending;
} IRQWorker;

void irq_handle_interrupt(uint32_t line);
