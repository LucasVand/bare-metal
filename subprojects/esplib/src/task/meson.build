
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
sources += scheduler_sources + files('scheduler_hal_hp.c') + rv32_context

# Link only into LP firmware. HP provides its own scheduler_hal_* symbols.
lp_scheduler_hal = static_library('lp_scheduler_hal',
  ['scheduler_hal_lp.c', 'vectors_lp.S', rv32_context],
  include_directories: [esplib_inc, private_inc],
  c_args: ['-Os'],
  pic: false,
)
