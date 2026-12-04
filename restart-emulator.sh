#!/bin/sh
# Restart the Pebble emulator stack cleanly.
# Note: the QEMU process is named "qemu-pebble", not "qemu-system-arm".
# Add "wipe" as an argument to also clear emulator storage (factory reset —
# this erases saved watchface settings).
export PATH="$HOME/.local/bin:$PATH"
pkill -f qemu-pebble
pkill -f pypkjs
pkill -f "pebble emu-app-config"
pkill -f "pebble logs"
sleep 2
if [ "$1" = "wipe" ]; then
  pebble wipe
fi
cd "$(dirname "$0")" && pebble install --emulator gabbro
