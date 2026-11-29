IDF_TOOLS=~/.espressif/v6.1/tools

# Drop any xtensa toolchain dirs inherited from the environment, so sourcing
# this script always leaves a riscv32-only ESP toolchain on PATH.
_clean_path="$(printf '%s' "$PATH" | tr ':' '\n' | { grep -v xtensa || true; } | paste -sd: -)"
if [ -n "$_clean_path" ]; then
  PATH="$_clean_path"
  export PATH
fi
unset _clean_path

export ESP_IDF_VERSION=6.1.0
export IDF_TOOLS_PATH=$IDF_TOOLS
export ESP_ROM_ELF_DIR=$IDF_TOOLS/tools/esp-rom-elfs/20241011
export OPENOCD_SCRIPTS=$IDF_TOOLS/tools/openocd-esp32/v0.12.0-esp32-20260703/openocd-esp32/share/openocd/scripts

# riscv32 toolchain (riscv32-esp-elf-gcc, riscv32-esp-elf-readelf, etc.)
export PATH=$IDF_TOOLS/tools/riscv32-esp-elf/esp-15.2.0_20251204/riscv32-esp-elf/bin:$PATH

# riscv32 gdb
export PATH=$IDF_TOOLS/tools/riscv32-esp-elf-gdb/17.1_20260402/riscv32-esp-elf-gdb/bin:$PATH

# esp32 ULP assembler
export PATH=$IDF_TOOLS/tools/esp32ulp-elf/2.38_20240113/esp32ulp-elf/bin:$PATH

# clang/clangd
export PATH=$IDF_TOOLS/esp-clang/bin:$PATH
export PATH=$IDF_TOOLS/esp-clangd/bin:$PATH

# openocd
export PATH=$IDF_TOOLS/tools/openocd-esp32/v0.12.0-esp32-20260703/openocd-esp32/bin:$PATH

# esptool/espefuse/espsecure (venv bin, scripts hardcode their shebang so no activate needed)
export PATH=$IDF_TOOLS/python/bin:$PATH
