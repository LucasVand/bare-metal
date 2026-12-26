#include "pmu_hal.h"
#include "task_cross_core.h"

void pmu_hal_hp_request_sleep(void) {
  task_cross_core_suspend();
  __asm__ volatile("fence iorw, iorw" ::: "memory");
  PMU->slp_wakeup_cntl0.val = 1u << 31;
}

void pmu_hal_hp_resume_queues(void) { task_cross_core_resume(); }

