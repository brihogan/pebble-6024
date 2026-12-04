#!/bin/sh
# Serve the 6024 settings page at http://localhost:8624/ and forward saves
# to the running gabbro emulator. Uses the pebble-tool venv python so the
# phonesim protocol libraries are available.
cd "$(dirname "$0")"
exec "$HOME/.local/share/uv/tools/pebble-tool/bin/python" settings-server.py
