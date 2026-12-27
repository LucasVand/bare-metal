"""Embed the flat LP image and publish its LPRAM functions as absolute symbols."""

import subprocess
import sys

objdump, objcopy, elf, binary, output = sys.argv[1:]
symbols = subprocess.check_output([objdump, '-t', elf], text=True)
# Both linkers must place the retained state at the same LP addresses.
layout = {'__lp_sleep_request', '__lp_stop_request', '__lp_boot_ack',
          '__lp_shared_start', '__lp_shared_end', '__lp_commands_size',
          '__lp_hp_shared_start', '__lp_hp_shared_size'}
exports = []
for line in symbols.splitlines():
    fields = line.split()
    if fields and fields[-1] in layout:
        exports.append(f'--add-symbol={fields[-1]}=0x{fields[0]},global')
        layout.remove(fields[-1])
    # llvm-objdump prints address, binding, type, section, size, name.
    if len(fields) >= 6 and fields[1:4] == ['g', 'F', '.lp_exports']:
        exports.append(f'--add-symbol={fields[-1]}=0x{fields[0]},global,function')

if layout:
    sys.exit(f'Missing LP layout symbols: {sorted(layout)}')

subprocess.run([
    objcopy, '-I', 'binary', '-O', 'elf32-littleriscv', '-B', 'riscv',
    '--rename-section', '.data=.rodata.lp_image,alloc,load,readonly,data,contents',
    *exports, binary, output,
], check=True)
