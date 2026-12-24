
project('baremetal', 'c', version: '1.0')

esplib_dep = subproject('esplib').get_variable('esplib_dep')
linker_script = subproject('esplib').get_variable('linker_script')

shared_sources = files('src/shared.c')

lp_elf = executable('lp.elf',
  sources: shared_sources + files('src/main_lp.c'),
  dependencies: subproject('esplib').get_variable('lp_dep'),
  link_depends: subproject('esplib').get_variable('lp_linker_script'),
  c_args: ['-DESPLIB_LP_CORE', '-Os', '-ffunction-sections', '-fdata-sections'],
  implicit_include_directories: false,
)

lp_bin = custom_target('lp_firmware_image',
  input: lp_elf,
  output: 'lp.bin',
  command: [find_program('llvm-objcopy'), '-O', 'binary', '@INPUT@', '@OUTPUT@'],
  build_by_default: true,
)

# Link the flat LP image as read-only data in the HP firmware.
lp_image = custom_target('embedded_lp_image',
  input: lp_bin,
  output: 'lp_image.o',
  command: [find_program('llvm-objcopy'), '-I', 'binary', '-O', 'elf32-littleriscv',
            '-B', 'riscv', '--rename-section', '.data=.rodata.lp_image,alloc,load,readonly,data,contents',
            '@INPUT@', '@OUTPUT@'],
)

my_elf = executable('main.elf',
  sources: shared_sources + files('src/main.c'),
  objects: [lp_image],
  dependencies: esplib_dep,
  implicit_include_directories: false,
  link_depends: linker_script
)

# Extract the esptool binary we defined in cross.ini
esptool = find_program('esptool')
nm = find_program('llvm-nm') 
addr2line = find_program('scripts/addr2line.sh') 
objdump = find_program('scripts/objdump.sh') 

# Convert the ELF to a firmware BIN image
# This handles: esptool --chip esp32 elf2image main.elf
my_bin = custom_target('firmware_image',
  input: my_elf,
  output: 'main.bin', 
  command: [
    esptool, 
    '--chip', 'esp32c6', 
    'elf2image', 
    '@INPUT@', 
    '--output', '@OUTPUT@' 
  ],
  build_by_default: true # Ensures this runs automatically when you type 'ninja'
)


# Add the Flash Target (Only runs when explicitly called)
# This mimics: esptool --chip esp32 write_flash 0x10000 builddir/main.bin
run_target('flash',
  command: [
    esptool,
    '--chip', 'esp32c6',
    'write-flash',
    '0x0',         # C6 ROM loads the 2nd stage image from flash offset 0x0
    my_bin          # Meson automatically resolves this to the compiled main.bin file path
  ]
)

run_target('image-info',
  command: [
    esptool,
    '--chip', 'esp32c6',
    'image-info',
    my_bin
]
)

run_target('nm', command: [nm, '-S', '--size-sort', my_elf])
run_target('addr2line', command: [addr2line, my_elf])
run_target('objdump', command: [objdump, my_elf])
