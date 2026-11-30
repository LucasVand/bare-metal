#!/usr/bin/env bash
set -euo pipefail

# Debug a native unit test under lldb.
#
#   scripts/debug_test.sh                     # list available tests
#   scripts/debug_test.sh fit-first-allocator # debug a test (stop at main)
#   scripts/debug_test.sh min-heap test_min_heap # stop at a specific function
#
# Extra arguments after the breakpoint are passed to the program as argv.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(dirname "$SCRIPT_DIR")"
cd "$ROOT_DIR"

BUILD_DIR="${BUILD_DIR:-builddir}"
TEST_DIR="$BUILD_DIR/subprojects/esplib/tests"

# Prefer an explicit debugger via $LLDB, otherwise whatever lldb is on PATH.
LLDB="${LLDB:-$(command -v lldb || true)}"
if [[ -z "$LLDB" ]]; then
  echo "Error: lldb not found." >&2
  exit 1
fi

# Test names live in subprojects/esplib/tests/meson.build; meson's
# underscorify() turns "fit-first-allocator" into "fit_first_allocator".
TESTS=(mem min-heap vector fixed-block-allocator fit-first-allocator)

if [[ $# -eq 0 ]]; then
  echo "Available tests:"
  for t in "${TESTS[@]}"; do
    echo "  $t"
  done
  echo
  echo "Usage: $0 <test-name> [breakpoint] [program-args...]"
  echo "  e.g. $0 fit-first-allocator test_ff_alloc"
  exit 0
fi

NAME="$1"
shift

if [[ ! " ${TESTS[*]} " == *" $NAME "* ]]; then
  echo "Error: unknown test '$NAME'. Available:" >&2
  printf '  %s\n' "${TESTS[@]}" >&2
  exit 1
fi

EXE="$TEST_DIR/${NAME//-/_}"

# Build if the binary is missing; ninja is cheap and drops out when stale.
if [[ -x "$EXE" ]]; then
  echo "[1/2] $EXE exists."
else
  echo "[1/2] Building tests..."
  ninja -C "$BUILD_DIR" >/dev/null
fi

if [[ ! -x "$EXE" ]]; then
  echo "Error: $EXE not found. Run: ninja -C $BUILD_DIR" >&2
  exit 1
fi

echo "[2/2] Launching lldb on $NAME..."
echo

# Stop at main (or the requested function) so you can step from there.
if [[ $# -ge 1 ]]; then
  FN="$1"
  shift
  exec "$LLDB" "$EXE" \
    -o "breakpoint set --name $FN" \
    -o "run" \
    -o "bt" \
    -- "$@"
else
  exec "$LLDB" "$EXE" -o "breakpoint set --name main" -o "run" -o "bt"
fi
