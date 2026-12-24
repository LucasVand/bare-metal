
scheduler_sources = files([
  'scheduler.c',
  'task.c',
  'task_cross_core.c',
  'task_notify.c',
  'task_waiting.c',
  'task_switch.c',
  'task_delete.c',
])

rv32_context = files('context.S')
sources += scheduler_sources + rv32_context
lp_vectors = files('vectors_lp.S')
