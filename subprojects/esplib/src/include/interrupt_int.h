
#include "interrupt.h"
#include "sync.h"
#include <stdint.h>

void interrupt_vector_table_start();
void interrupt_start();

typedef struct {
  IRQConfig config;
  Semaphore pending;
  TaskHandle task;
  bool acknowledging;
} IRQWorker;

bool irq_handle_interrupt(uint32_t slot);
