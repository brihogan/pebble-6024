#!/usr/bin/env python
"""Local settings server for the 6024 watchface emulator.

Serves config-desktop.html at http://localhost:8624/ and forwards saves to
the running gabbro emulator over the phonesim protocol (the same packets
`pebble emu-app-config` sends). This avoids the fragile browser flows: macOS
strips query strings from file:// URLs, which breaks both Clay's legacy S3
proxy page and `pebble emu-app-config --file`.

Run with the pebble-tool virtualenv python (see settings-server.sh).
"""
import json
import os
import time
import traceback
import urllib.parse
from http.server import BaseHTTPRequestHandler, HTTPServer

from libpebble2.exceptions import TimeoutError as PebbleTimeoutError
from libpebble2.communication import PebbleConnection
from libpebble2.communication.transports.websocket import MessageTargetPhone
from libpebble2.communication.transports.websocket.protocol import (
    AppConfigResponse, AppConfigSetup, WebSocketPhonesimAppConfig,
    WebSocketPhonesimConfigResponse)
from pebble_tool.sdk.emulator import ManagedEmulatorTransport

PORT = 8624
PLATFORM = 'gabbro'
PAGE = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                    'config-desktop.html')
# Last saved payload, so the page can prefill instead of showing defaults
LAST = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                    'last-settings.json')


def deliver(payload):
    """Send a config response to the emulator, mimicking emu-app-config."""
    transport = ManagedEmulatorTransport(PLATFORM)
    pebble = PebbleConnection(transport)
    pebble.connect()
    pebble.run_async()
    transport.send_packet(WebSocketPhonesimAppConfig(config=AppConfigSetup()),
                          target=MessageTargetPhone())
    # pypkjs answers with the Clay page URL; we only need the side effect of
    # opening a config session so the response below is accepted
    pebble.read_transport_message(MessageTargetPhone,
                                  WebSocketPhonesimConfigResponse)
    transport.send_packet(
        WebSocketPhonesimAppConfig(config=AppConfigResponse(data=payload)),
        target=MessageTargetPhone())
    # let the packet flush, then drop the connection — leaving these open
    # accumulates websocket clients in the phonesim until it stops responding
    time.sleep(0.5)
    try:
        transport.ws.close()
    except Exception:
        pass


class Handler(BaseHTTPRequestHandler):
    def _respond(self, code, body, ctype='text/html'):
        self.send_response(code)
        self.send_header('Content-Type', ctype)
        self.end_headers()
        self.wfile.write(body.encode() if isinstance(body, str) else body)

    def do_GET(self):
        path, _, query = self.path.partition('?')
        if path == '/':
            with open(PAGE, 'rb') as f:
                self._respond(200, f.read())
        elif path == '/last':
            try:
                with open(LAST) as f:
                    self._respond(200, f.read(), 'application/json')
            except OSError:
                self._respond(200, '{}', 'application/json')
        elif path == '/save':
            try:
                raw = urllib.parse.unquote(query)
                try:
                    json.loads(raw)  # only persist valid payloads
                    with open(LAST, 'w') as f:
                        f.write(raw)
                except ValueError:
                    pass
                deliver(query)
                # the page saves via fetch and stays put, so a JSON ack is all
                # that's needed here
                self._respond(200, '{"ok": true}', 'application/json')
            except PebbleTimeoutError:
                # The config handshake only answers when the watchface's own
                # phone-side JS is running — it isn't after another app takes
                # the foreground or the emulator stack restarts
                self._respond(500,
                              'The watchface is not the running app in the '
                              'emulator (another app took over, or the '
                              'emulator restarted). Run: pebble install '
                              '--emulator gabbro')
            except Exception:
                self._respond(500, '<pre>' + traceback.format_exc() + '</pre>')
        else:
            self._respond(404, 'Not Found')

    def log_message(self, fmt, *args):
        print('[settings-server]', fmt % args)


if __name__ == '__main__':
    print('6024 settings server: http://localhost:%d/' % PORT)
    HTTPServer(('localhost', PORT), Handler).serve_forever()
