project('esplib', 'c')

cc = meson.get_compiler('c')
lib_c_args = []

esplib_inc = include_directories('include')
private_inc = include_directories('src/include')

portable_sources = [
]
test_helpers = []
subdir('tests/helpers')

sources = [
  'src/pmu_hal.c',
]
subdir('src/mem')
subdir('src/stdio')
subdir('src/uart')
subdir('src/gpio')
subdir('src/task')
subdir('src/cores')
subdir('src/alloc')
subdir('src/collections')
subdir('src/interrupt')
subdir('src/sync')

sources += portable_sources


esplib = static_library('esplib',
  sources,
  include_directories: [esplib_inc, private_inc],
  implicit_include_directories: false,
  c_args: lib_c_args,
  pic: false,
)

esplib_native = static_library('esplib_native',
  portable_sources + test_helpers,
  include_directories: [esplib_inc, private_inc],
  implicit_include_directories: false,
  c_args: lib_c_args,
  native: true
)


linker_script = files('linker.ld')

dep_link_args = ['-T', meson.current_source_dir() / 'linker.ld', '-e', 'call_start_cpu0']
dep_link_args += ['-lclang_rt.builtins']



esplib_dep = declare_dependency(
  link_whole: esplib,
  include_directories: esplib_inc,
  link_args: dep_link_args,
)

esplib_dep_native = declare_dependency(
  link_whole: esplib_native,
  include_directories: esplib_inc,
)
subdir('tests')

lp_linker_script = files('lp_linker.ld')
lp_dep = declare_dependency(
  sources: scheduler_sources + portable_sources + lp_entry + files('src/alloc/heap.c', 'src/sync/spinlock.c',
    'src/sync/sem.c', 'src/interrupt/interrupt_controller.c', 'src/interrupt/interrupt_hal_lp.c'),
  link_with: lp_scheduler_hal,
  include_directories: [esplib_inc, private_inc],
  link_args: ['-T', meson.current_source_dir() / 'lp_linker.ld', '-Wl,--gc-sections', '-lclang_rt.builtins'],
)
