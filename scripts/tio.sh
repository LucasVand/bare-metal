#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_dir="$(cd -- "$script_dir/.." && pwd)"
source "$repo_dir/start.sh"

if (( $# > 1 )); then
  echo "Usage: $0 [serial-port]" >&2
  exit 2
fi

if (( $# == 1 )); then
  port="$1"
else
  if ! port="$(python3 - <<'PY'
import sys

try:
    from serial.tools import list_ports
except ImportError:
    print(
        "Unable to discover ESP USB Serial/JTAG: pyserial is unavailable.",
        file=sys.stderr,
    )
    sys.exit(1)

ports = [
    port.device
    for port in list_ports.comports()
    if port.vid == 0x303A and port.pid == 0x1001
]

if len(ports) == 1:
    print(ports[0])
elif len(ports) > 1:
    print(
        "Multiple ESP USB Serial/JTAG ports found; pass one explicitly:",
        file=sys.stderr,
    )
    print(*ports, sep="\n", file=sys.stderr)
    sys.exit(1)
else:
    print("No ESP USB Serial/JTAG port found; pass a serial port explicitly.", file=sys.stderr)
    sys.exit(1)
PY
  )"; then
    exit 1
  fi
fi

echo "Connected to $port at 115200 baud."
echo "Press Ctrl+T, then q to quit tio."
exec tio -b 115200 "$port"
