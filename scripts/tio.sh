#!/usr/bin/env bash
set -euo pipefail

# Pass a serial device path to override the ESP32-C6 UART0 bridge.
port="${1:-/dev/cu.usbmodem5B8F0853941}"
echo "Press Ctrl+T, then q to quit tio."
exec tio -b 115200 "$port"
