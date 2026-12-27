
#include "mem.h"
#include "stdio.h"
#include <stdint.h>

extern void *__bss_start;
extern char __bss_size;

void start_bss() {
  void *bss_addr = (void *)&__bss_start;

  uint32_t bss_size = (uint32_t)&__bss_size;

  memset(bss_addr, 0, bss_size);
  printf("Clearing .bss (%p) (0x%x bytes)\r\n", bss_addr, bss_size);
}
