"""Embed the flat LP image and publish its LPRAM functions as absolute symbols."""

import subprocess
import sys

objdump, objcopy, elf, binary, output = sys.argv[1:]
symbols = subprocess.check_output([objdump, '-t', elf], text=True)
exports = []
for line in symbols.splitlines():
    fields = line.split()
    # llvm-objdump prints address, binding, type, section, size, name.
    if len(fields) >= 6 and fields[1:4] == ['g', 'F', '.lp_exports']:
        exports.append(f'--add-symbol={fields[-1]}=0x{fields[0]},global,function')

subprocess.run([
    objcopy, '-I', 'binary', '-O', 'elf32-littleriscv', '-B', 'riscv',
    '--rename-section', '.data=.rodata.lp_image,alloc,load,readonly,data,contents',
    *exports, binary, output,
], check=True)
