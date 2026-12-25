project('baremetal', 'c', version: '1.0')

app_sources = files('src/main.c')

meson.override_dependency('esplib-app', declare_dependency(sources: app_sources))
esplib = subproject('esplib').get_variable('esplib')

my_elf = executable('main.elf',
  dependencies: esplib['hp'],
  link_depends: esplib['linker_script'],
  implicit_include_directories: false,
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
    '--flash-mode', 'dio',
    '--flash-freq', '40m',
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

run_target('ram',
  command: [find_program('scripts/ram.sh'), meson.project_build_root()],
  depends: my_elf,
)
