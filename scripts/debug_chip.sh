#!/usr/bin/env bash
set -euo pipefail

# Debug the ESP32-C6 over its built-in USB Serial/JTAG interface.
#
# Usage:
#   scripts/debug_chip.sh            # reset and run to the HP core C entry
#   scripts/debug_chip.sh --flash    # flash main.bin at 0x0 before attaching
#   scripts/debug_chip.sh --lpcore   # debug both HP and LP cores
#   scripts/debug_chip.sh --help
#
# The script runs OpenOCD in the background, waits for its GDB server, then
# launches GDB with the firmware symbols connected, resets the chip, sets a
# hardware breakpoint at hp_start_c (the HP core C entry in hp_entry.c), and
# continues until that breakpoint is hit. A hardware breakpoint is required
# because the reset boot path reloads the firmware into RAM, which would
# overwrite a software breakpoint. OpenOCD is stopped when GDB exits.
#
# GDB runs with TERM=xterm-256color so its TUI terminal initialization works
# inside tmux even when the inherited TERM is tmux-256color.
#
# Environment overrides:
#   BUILD_DIR     build directory (default: builddir)
#   OPENOCD       OpenOCD executable
#   OPENOCD_CFG   OpenOCD board configuration
#   GDB           riscv32-capable GDB executable
#   GDB_PORT      OpenOCD GDB port (default: 3333)
#   OPENOCD_LOG   OpenOCD log file (default: $BUILD_DIR/openocd.log)

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd -- "$SCRIPT_DIR/.." && pwd)"
cd "$ROOT_DIR"

usage() {
  sed -n '6,10p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

FLASH_FIRST=false
LP_CORE=false
while (( $# > 0 )); do
  case "$1" in
    --flash)
      FLASH_FIRST=true
      ;;
    --lpcore)
      LP_CORE=true
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "Error: unknown option: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
  shift
done

# Load the installed ESP-IDF tool paths so OpenOCD and the RISC-V GDB are found.
# shellcheck source=../start.sh
source "$ROOT_DIR/start.sh"

BUILD_DIR="${BUILD_DIR:-builddir}"
BIN_FILE="$BUILD_DIR/main.bin"
ELF_FILE="$BUILD_DIR/main.elf"
GDB_PORT="${GDB_PORT:-3333}"
OPENOCD_LOG="${OPENOCD_LOG:-$BUILD_DIR/openocd.log}"

if [[ "$LP_CORE" == true && -z "${OPENOCD_CFG:-}" ]]; then
  OPENOCD_CFG="board/esp32c6-lpcore-builtin.cfg"
elif [[ -z "${OPENOCD_CFG:-}" ]]; then
  OPENOCD_CFG="board/esp32c6-builtin.cfg"
fi

find_openocd() {
  if [[ -n "${OPENOCD:-}" ]]; then
    printf '%s\n' "$OPENOCD"
    return 0
  fi
  if command -v openocd >/dev/null 2>&1; then
    command -v openocd
    return 0
  fi
  local candidate
  for candidate in "$HOME"/.espressif/v*/tools/tools/openocd-esp32/*/openocd-esp32/bin/openocd; do
    if [[ -x "$candidate" ]]; then
      printf '%s\n' "$candidate"
      return 0
    fi
  done
  return 0
}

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

OPENOCD_BIN="$(find_openocd)"
if [[ -z "$OPENOCD_BIN" ]]; then
  echo "Error: openocd not found. Set \$OPENOCD or install the Espressif tools." >&2
  exit 1
fi

GDB_BIN="$(find_gdb)"
if [[ -z "$GDB_BIN" ]]; then
  echo "Error: no gdb found. Set \$GDB or install the Espressif riscv32 GDB." >&2
  exit 1
fi

if [[ ! -f "$ELF_FILE" ]]; then
  echo "Error: Missing $ELF_FILE. Run: ninja -C $BUILD_DIR" >&2
  exit 1
fi
if [[ "$FLASH_FIRST" == true && ! -f "$BIN_FILE" ]]; then
  echo "Error: Missing $BIN_FILE. Run: ninja -C $BUILD_DIR" >&2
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

if [[ "$FLASH_FIRST" == true ]]; then
  echo "[1/3] Flashing $BIN_FILE at 0x0 through OpenOCD..."
  "$OPENOCD_BIN" -f "$OPENOCD_CFG" \
    -c "program_esp {$BIN_FILE} 0x0 verify reset exit"
fi

mkdir -p "$(dirname -- "$OPENOCD_LOG")"
: > "$OPENOCD_LOG"

echo "[2/3] Starting OpenOCD ($OPENOCD_CFG)..."
"$OPENOCD_BIN" -f "$OPENOCD_CFG" >"$OPENOCD_LOG" 2>&1 &
OPENOCD_PID=$!

cleanup() {
  local status=$?
  trap - EXIT INT TERM
  if kill -0 "$OPENOCD_PID" 2>/dev/null; then
    kill "$OPENOCD_PID" 2>/dev/null || true
    wait "$OPENOCD_PID" 2>/dev/null || true
  fi
  exit "$status"
}
trap cleanup EXIT INT TERM

# Wait for OpenOCD to finish target examination and bind the GDB port. A
# failed USB/JTAG connection can leave OpenOCD logging an error instead of
# exiting, so check the log as well as the process state.
ready=false
for _ in $(seq 1 100); do
  if ! kill -0 "$OPENOCD_PID" 2>/dev/null; then
    break
  fi
  if grep -q "Listening on port $GDB_PORT for gdb connections" "$OPENOCD_LOG" 2>/dev/null; then
    if grep -q "^Error:" "$OPENOCD_LOG" 2>/dev/null; then
      break
    fi
    ready=true
    break
  fi
  sleep 0.1
done

if [[ "$ready" != true ]]; then
  echo "Error: OpenOCD did not become ready." >&2
  echo "       OpenOCD log ($OPENOCD_LOG):" >&2
  sed 's/^/       /' "$OPENOCD_LOG" >&2
  exit 1
fi

echo "[3/3] Launching GDB ($GDB_VERSION)..."
echo "      (OpenOCD log: $OPENOCD_LOG)"
TERM=xterm-256color "$GDB_BIN" -q "$ELF_FILE" \
  -ex "set pagination off" \
  -ex "target extended-remote :$GDB_PORT" \
  -ex "monitor reset halt" \
  -ex "maintenance flush register-cache" \
  -ex "hbreak hp_start_c" \
  -ex "continue"
