#!/usr/bin/env bash
# Report the last linked firmware. Pass a build directory or set BUILD_DIR.
set -eo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
if ! command -v llvm-objdump >/dev/null; then
    source "$root/start.sh"
fi

python3 - "${1:-${BUILD_DIR:-$root/builddir}}" <<'PY'
import subprocess
import sys
from pathlib import Path

build = Path(sys.argv[1])


def read_elf(path):
    if not path.is_file():
        sys.exit(f"Missing {path}. Build the firmware with meson compile -C {build}")
    output = subprocess.check_output(["llvm-objdump", "-h", "-t", path], text=True)
    sections, addresses = {}, {}
    for line in output.splitlines():
        fields = line.split()
        if len(fields) == 5 and fields[0].isdigit() and fields[1].startswith("."):
            sections[fields[1]] = int(fields[2], 16)
            addresses[fields[1]] = int(fields[3], 16)
        elif fields and fields[-1].startswith("__"):
            addresses[fields[-1]] = int(fields[0], 16)
    return sections, addresses


def bar(label, size, capacity):
    ratio = size / capacity
    count = round(24 * ratio)
    meter = "#" * count + "-" * (24 - count)
    print(f"  {label:16} [{meter}] {size:>7,} / {capacity:>7,} B  {ratio:6.1%}")


def detail(label, size):
    print(f"    {label:40} {size:>7,} B")


def report(core, elf):
    sizes, addr = read_elf(elf)
    lp = core == "LP"
    base = addr[".lp_vectors" if lp else ".hp_commands"]
    code_sections = (".lp_vectors", ".text", ".lp_exports")
    code_size = sum(sizes.get(name, 0) for name in code_sections)
    heap = addr["__heap_end"] - addr["__heap_start"]
    stack_top = addr[f"__{core.lower()}_stack_top"]
    stack = stack_top - addr[f"__{core.lower()}_stack_bottom"]
    capacity = (stack_top if lp else addr["__hp_ram_end"]) - base
    static = addr["__heap_start"] - base - code_size

    print(f"\n{core} RAM   {elf.name}")
    bar("Instructions", code_size, capacity)
    for name in code_sections:
        if name in sizes:
            detail(name, sizes[name])

    bar("Static data", static, capacity)
    sections = [".rodata", ".data", ".bss"]
    sections += [".lp_boot", ".queue_state", ".lp_shared"] if lp else [".hp_commands"]
    for name in sections:
        detail(name, sizes.get(name, 0))
        if name == ".rodata" and not lp:
            detail("  includes embedded LP image", addr["__lp_image_end"] - addr["__lp_image_start"])
    detail("Alignment", static - sum(sizes.get(n, 0) for n in sections))
    bar("Heap capacity", heap, capacity)
    bar("Stack reserve", stack, capacity)
    if not lp:
        bar("ROM reserved", addr["__hp_ram_end"] - stack_top, capacity)


try:
    report("HP", build / "main.elf")
    report("LP", build / "subprojects/esplib/lp.elf")
except FileNotFoundError:
    sys.exit("llvm-objdump is missing. Check the ESP toolchain in start.sh.")
except KeyError as error:
    sys.exit(f"Missing ELF section or symbol {error}. Rebuild with the project linker scripts.")
print("\nBars show fractions of each core’s SRAM. Heap capacity is before allocations.")
PY
