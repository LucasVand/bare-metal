#!/usr/bin/env bash
set -euo pipefail

# --- Configuration ---
BUILD_DIR="builddir"
BIN_FILE="${BUILD_DIR}/main.bin"
ELF_FILE="${BUILD_DIR}/main.elf"
FLASH_FILE="${BUILD_DIR}/flash.bin"
FLASH_OFFSET=0             # C6 ROM loads the image from flash offset 0x0
GDB_PORT=1234
EMU_LOG="${BUILD_DIR}/emu.log"

# Prefer an explicit debugger via $GDB, otherwise look for the Espressif
# riscv32 GDB, then whatever gdb is on PATH.
find_gdb() {
  if [[ -n "${GDB:-}" ]]; then
    printf '%s\n' "$GDB"
    return 0
  fi
  if command -v riscv32-esp-elf-gdb >/dev/null 2>&1; then
    command -v riscv32-esp-elf-gdb
    return 0
  fi
  local candidate
  for candidate in "$HOME"/.espressif/v*/tools/tools/riscv32-esp-elf-gdb/*/riscv32-esp-elf-gdb/bin/riscv32-esp-elf-gdb; do
    if [[ -x "$candidate" ]]; then
      printf '%s\n' "$candidate"
      return 0
    fi
  done
  command -v gdb || true
}

GDB_BIN="$(find_gdb)"
if [[ -z "$GDB_BIN" ]]; then
  echo "Error: no gdb found. Set \$GDB or install the Espressif riscv32 toolchain." >&2
  exit 1
fi

# 1. Verify build artifacts exist
if [[ ! -f "$BIN_FILE" || ! -f "$ELF_FILE" ]]; then
    echo "Error: Missing $BIN_FILE or $ELF_FILE. Build your project first."
    exit 1
fi

# Make sure the debugger can actually handle riscv32: load the ELF
# non-interactively and require gdb to report a riscv target.
GDB_VERSION="$("$GDB_BIN" --version 2>/dev/null | head -1)"
if ! "$GDB_BIN" -batch -ex "file $ELF_FILE" -ex "show architecture" -ex "quit" 2>&1 | grep -qi "riscv"; then
    echo "Error: $GDB_BIN ($GDB_VERSION) cannot load $ELF_FILE as riscv32." >&2
    echo "       Set \$GDB to a riscv32-capable gdb (e.g. riscv32-esp-elf-gdb)." >&2
    exit 1
fi

# 2. Create a 4 MB zero-padded flash image and write main.bin at 0x1000
echo "[1/3] Creating 4 MB flash image at $FLASH_FILE..."
python3 - "$BIN_FILE" "$FLASH_FILE" "$FLASH_OFFSET" <<'PY'
import sys

bin_path, flash_path, offset = sys.argv[1], sys.argv[2], int(sys.argv[3])
with open(bin_path, "rb") as f:
    data = f.read()

image = bytearray(4 * 1024 * 1024)
image[offset:offset + len(data)] = data
with open(flash_path, "wb") as f:
    f.write(image)
PY

# 3. Start esp-emu in the background, halted at the reset vector until GDB
#    connects (--gdb-halt); it stays halted until you 'continue' in GDB.
echo "[2/3] Starting esp-emu (esp32c6) with GDB stub on port $GDB_PORT..."
esp-emu \
    --chip esp32c6 \
    --firmware "$FLASH_FILE" \
    --gdb-halt \
    --gdb "$GDB_PORT" \
    > "$EMU_LOG" 2>&1 &

EMU_PID=$!
trap 'kill "$EMU_PID" 2>/dev/null || true' EXIT

# Wait for the GDB stub to bind the TCP port
sleep 0.5

# 4. Launch GDB and connect to esp-emu
echo "[3/3] Launching gdb ($GDB_VERSION)..."
echo "      (UART output is logged to $EMU_LOG)"
TERM=xterm-256color "$GDB_BIN" -q "$ELF_FILE" -ex "target remote :$GDB_PORT"
