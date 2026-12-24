# HP loads the LP binary. Each firmware links its own entry and scheduler HAL.
sources += files('hp_entry.c', 'lp_core.c', 'scheduler_hal_hp.c')
lp_entry = files('lp_entry.c')
lp_scheduler_hal = static_library('lp_scheduler_hal',
  ['scheduler_hal_lp.c', lp_vectors, rv32_context],
  include_directories: [esplib_inc, private_inc],
  c_args: ['-Os'],
  pic: false,
)
