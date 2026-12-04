# 6024

A heavily configurable analog watchface for modern Pebble hardware, built
primarily for **gabbro** (Pebble Round 2). Two concentric bands sweep the hour
and minute — each with its own track, ticks, trails, badges, and indicator
styles — around a center stack of time, date, and weather.

Features:

- **Dual rings** — hour (24h or 12h dial) and minute bands, each independently
  styled: track type/width, major/minor ticks, taper trails, badges, and
  per-element colors (~106 settings exposed through the config page).
- **Sun arc** — sunrise-to-sunset arc with the four twilight stages, computed
  from NOAA solar math.
- **Weather** — fetched phone-side from Open-Meteo (no API key): current
  conditions, temperature, and a rain ridge built from the hourly forecast.
- **Schedule pins** — glyph markers pinned to the 24-hour dial at configured
  times (e.g. meds, meals), set via a schedule string.
- **Step bars** — intraday step history drawn as bars around the dial.
- A desktop settings page (`settings-server.py` + `config-desktop.html`) for
  rapid iteration on the emulator without a phone.

A Garmin Connect IQ port of the same dial geometry lives in the
[garmin-6024](https://github.com/brihogan/garmin-6024) repo (Forerunner 955).

## Building & running

```sh
pebble build                          # build for all targetPlatforms
pebble install --emulator emery       # install on the emery emulator
pebble install --phone <ip>           # install to a paired phone
```

## Target platforms

`targetPlatforms` in `package.json` controls which watches you build for. The
modern Pebble hardware is **emery** (Pebble Time 2), **gabbro** (Pebble Round
2), and **flint** (Pebble 2 Duo); the original Pebble platforms (aplite,
basalt, chalk, diorite) are included by default for backwards compatibility.

## Project layout

```
src/c/           C source for the watchapp
src/pkjs/        PebbleKit JS (phone-side) source, if any
worker_src/c/    Background worker source, if any
resources/       Images, fonts, and other bundled resources
package.json     Project metadata (UUID, platforms, resources, message keys)
wscript          Build rules — usually no need to edit
```

By default this project is configured as a watchapp. To make it a watchface,
set `pebble.watchapp.watchface` to `true` in `package.json`.

## Documentation

Full SDK docs, tutorials, and API reference: <https://developer.repebble.com>
