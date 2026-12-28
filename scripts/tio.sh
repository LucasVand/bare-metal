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
  # The USB-UART bridge is identified by its USB serial number, not the
  # /dev/cu.usbmodem* suffix that macOS can renumber.
  target_serial="${TIO_UART_SERIAL:-5B8F085394}"
  if ! port="$(python3 - "$target_serial" <<'PY'
import sys

try:
    from serial.tools import list_ports
except ImportError:
    print(
        "Unable to discover ESP USB-UART bridge: pyserial is unavailable.",
        file=sys.stderr,
    )
    sys.exit(1)

target_serial = sys.argv[1].upper()
ports = [
    port
    for port in list_ports.comports()
    if port.vid == 0x1A86
    and port.pid == 0x55D3
    and (
        not target_serial
        or (port.serial_number or "").upper() == target_serial
    )
]

if len(ports) == 1:
    print(ports[0].device)
elif len(ports) > 1:
    print(
        "Multiple ESP USB-UART bridge ports found; pass one explicitly:",
        file=sys.stderr,
    )
    for port in ports:
        print(port.device, sep="\n", file=sys.stderr)
    sys.exit(1)
elif target_serial:
    print(
        f"No ESP USB-UART bridge port with serial {target_serial} found; "
        "set TIO_UART_SERIAL or pass a serial port explicitly.",
        file=sys.stderr,
    )
    sys.exit(1)
else:
    print(
        "No ESP USB-UART bridge port found; pass a serial port explicitly.",
        file=sys.stderr,
    )
    sys.exit(1)
PY
  )"; then
    exit 1
  fi
fi

echo "Connected to $port at 115200 baud."
echo "Press Ctrl+T, then q to quit tio."
# Pulse the USB-UART bridge reset lines so boot output appears after attach.
exec tio -b 115200 \
  --script 'set{DTR=high,RTS=low}; msleep(100); set{DTR=low,RTS=low}' \
  "$port"
