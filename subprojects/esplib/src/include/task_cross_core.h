#pragma once

#include "task.h"

typedef enum { TASK_CMD_CREATE, TASK_CMD_DELETE } TaskCommandType;

typedef struct {
  TaskCommandType type;
  TaskHandle handle;
  // CREATE only. The entry must be linked for the destination core, and
  // the argument must remain accessible there until the task is finished.
  void (*entry)(void *);
  void *arg;
  size_t priority;
} TaskCommand;

#ifndef ESPLIB_LP_CORE
// HP initializes both queues before LP access, including after HP SRAM loss.
// Quiesce both users before reinitializing the locks or powering down HP SRAM.
void task_cross_core_init(void);
// HP only, after stopping LP. Preserve commands already sent to HP.
void task_cross_core_clear_lp(void);
// Suspend before HP SRAM loss. Resume only if the queues were retained.
void task_cross_core_suspend(void);
void task_cross_core_resume(void);
#endif

// Returns false while HP queues are offline. Pending commands do not survive deep sleep.
// Send to the other core or receive from this core's inbox. Neither waits
// for space or data. The caller processes commands outside the lock.
bool task_cross_core_send(TaskCommand command);
bool task_cross_core_receive(TaskCommand *out);

// Scheduler stack only, with interrupts masked. Skips offline queues.
void task_cross_core_drain(void);
