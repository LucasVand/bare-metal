project('esplib', 'c')

esplib_inc = include_directories('include')
private_inc = include_directories('src/include')

# Portable code also runs in native tests. Shared firmware builds for both cores.
portable_sources = []
shared_sources = []
hp_sources = files('src/pmu_hal.c')
lp_sources = []

test_helpers = []
subdir('tests/helpers')
subdir('src/mem')
subdir('src/stdio')
subdir('src/uart')
subdir('src/usb_serial')
subdir('src/gpio')
subdir('src/task')
subdir('src/cores')
subdir('src/alloc')
subdir('src/collections')
subdir('src/interrupt')
subdir('src/sync')

firmware_c_args = ['-ffunction-sections', '-fdata-sections']
firmware_link_args = ['-Wl,--gc-sections', '-lclang_rt.builtins']
lp_c_args = firmware_c_args + ['-DESPLIB_LP_CORE', '-Os']

esplib_hp = static_library('esplib_hp',
  portable_sources + shared_sources + hp_sources,
  include_directories: [esplib_inc, private_inc],
  implicit_include_directories: false,
  c_args: firmware_c_args,
  pic: false,
)

esplib_lp = static_library('esplib_lp',
  portable_sources + shared_sources + lp_sources,
  include_directories: [esplib_inc, private_inc],
  implicit_include_directories: false,
  c_args: lp_c_args,
  pic: false,
)

esplib_native = static_library('esplib_native',
  portable_sources + test_helpers,
  include_directories: [esplib_inc, private_inc],
  implicit_include_directories: false,
  native: true,
)

lp_linker_script = files('lp_linker.ld')
lp_dep = declare_dependency(
  link_whole: esplib_lp,
  include_directories: esplib_inc,
  compile_args: lp_c_args,
  link_args: ['-T', meson.current_source_dir() / 'lp_linker.ld'] + firmware_link_args,
)

esplib_dep_native = declare_dependency(
  link_whole: esplib_native,
  include_directories: esplib_inc,
)

# The parent supplies application sources. Standalone library builds skip embedding.
app = dependency('esplib-app', required: false, allow_fallback: false)
lp_image = []
if app.found()
  lp_elf = executable('lp.elf',
    dependencies: [lp_dep, app],
    link_depends: lp_linker_script,
    implicit_include_directories: false,
  )

  objcopy = find_program('llvm-objcopy')
  lp_bin = custom_target('lp_firmware_image',
    input: lp_elf,
    output: 'lp.bin',
    command: [objcopy, '-O', 'binary', '@INPUT@', '@OUTPUT@'],
    build_by_default: true,
  )

  # Export LP entry addresses alongside the image for HP task creation.
  lp_image = custom_target('embedded_lp_image',
    input: [lp_elf, lp_bin],
    output: 'lp_image.o',
    command: [find_program('python3'), files('embed_lp.py'),
              find_program('llvm-objdump'), objcopy, '@INPUT0@', '@INPUT1@', '@OUTPUT@'],
  )
endif

linker_script = files('linker.ld')
esplib_dep = declare_dependency(
  link_whole: esplib_hp,
  sources: lp_image,
  dependencies: app.found() ? [app] : [],
  include_directories: esplib_inc,
  compile_args: firmware_c_args,
  link_args: ['-T', meson.current_source_dir() / 'linker.ld', '-e', 'call_start_cpu0'] + firmware_link_args,
)

esplib = {
  'hp': esplib_dep,
  'lp': lp_dep,
  'native': esplib_dep_native,
  'linker_script': linker_script,
}

subdir('tests')
