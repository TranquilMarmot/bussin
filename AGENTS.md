---
alwaysApply: true
---

## Project Overview

bussin is a Pebble watchapp that shows live bus arrivals near the user, from
OneBusAway.

- **The watch:** C, with the Pebble SDK, in `src/c/`.
- **The phone:** PebbleKit JS in TypeScript, in `src/pkjs/`. The phone gets
  all the data from OneBusAway. The watch never parses OneBusAway JSON.

Before you change the app, load the `pebble-watchface` skill. Do not move the
watch app to Alloy. An Alloy version ran out of memory on a busy stop.

## Supported Platforms

The app targets two watches:

- emery (Pebble Time 2, 200×228, rectangular)
- gabbro (Pebble Round 2, 260×260, round)

These two are the only targets. Do not add code paths for black-and-white or
144 px screens. Use `PBL_ROUND` for the gabbro layout.

## Setup

```bash
mise install    # Node, Python, uv, and the pebble tool
npm install     # TypeScript 6.0.3 in node_modules
```

`.env` holds `OBA_KEY` and `OBA_BASE`. `wscript` writes them to
`src/pkjs/env.ts` on each build. Do not commit `.env` or `env.ts`.

## Commands

```bash
# Build the app for all platforms. A type error on either side stops the build.
pebble build

# Type-check the phone side without a build
npx tsc -p src/pkjs --noEmit

# Build, start the emulator, set the Seattle location, and install
mise run time2    # emery
mise run round2   # gabbro

# Clean build artifacts
pebble clean

# Install the app on an emulator
pebble install --emulator emery

# Set the location of the emulator (Pine St & 5th Ave, Seattle)
pebble emu-set-location 47.611676 -122.336465

# Screenshot the running emulator, with the true colors
pebble screenshot --no-correction --scale 2 --no-open screenshot.png
```

If you need more information on the `pebble` command or a sub-command, append
`--help`.

## Project Structure

```
src/c/                  The watch app. bussin.c lists the files.
src/c/protocol.h        The message values for the watch.
src/pkjs/               The phone side. tsconfig.json targets ES5.
src/pkjs/protocol.ts    The same values for the phone.
resources/images/       The launcher icon.
```

## Architecture

1. The phone sends the stops when it starts. After that, the watch sends a
   `Command` key: refresh the stops, or get the arrivals of one stop.
2. The phone sends one AppMessage for each row, with the keys from
   `messageKeys` in `package.json`.
3. `comm.c` keeps the new rows aside. After the last row arrives, it copies
   the list to `model.c` and tells the window to redraw.
4. Each window is a `MenuLayer`. `route_row.c` draws the arrival rows.

## Rules for this codebase

- **The phone code is ES5.** The SDK bundles it with webpack 1. TypeScript
  turns the syntax into ES5, but it adds no polyfills. Do not use an ES2015
  library call, for example `Array.prototype.find`, on the phone side.
- **Two protocol files.** `src/c/protocol.h` and `src/pkjs/protocol.ts`
  must hold the same numbers. No tool compares them. Change both together.
- **Message keys.** The key list is in `package.json` and in `MessageKeys` in
  `src/pkjs/pebble.d.ts`. Change both together. An array key such as
  `Time[3]` must have `MAX_CHIPS` items.
- **Text sizes.** The phone cuts each text with `clip()` to fit the watch
  buffer in bytes (`TEXT_LENGTH`, `ROUTE_LENGTH`). Use `clip()` for each new
  text.
- **Bounds.** Make sure that each index from the phone is in range before the
  watch writes to an array.

## Verify your work

After every change, build, install, look at the result and read the logs. Do
not stop at a successful build.

```bash
pebble build
pebble install --emulator emery --logs   # streams the logs; Ctrl-C once the app is up
pebble screenshot --no-correction --scale 2 --no-open screenshot.png   # then view screenshot.png
pebble emu-button click select                                         # drive the app
pebble screenshot --no-correction --scale 2 --no-open screenshot.png   # check the new state
```

Wait about 12 seconds after an install before you push a button. Before that
time, the stop list is not loaded.

`pebble logs --emulator emery` streams until Ctrl-C, so run it in a second
terminal or in the background while you interact with the app, and stop it
before moving on.

Only keep a connection open (`pebble logs`, `--logs`) while you actually need
its output. On a physical watch (`--phone` / `--cloudpebble`), an open log
stream keeps Bluetooth active and drains the battery of the watch and phone.
Leave out `--logs` when you only need to install, and stop any log stream as
soon as you have what you need.

Repeat with `--emulator gabbro`. The round gabbro display needs its own check.

`pebble emu-button` does not show all button problems. The arrow keys in the
emulator window use a different path. To copy the arrow keys, send
`sendkey down 60` to the QEMU monitor port (find it with `ps aux | grep qemu`).
Taps closer than about 150 ms can give one move too many. The app uses the
stock `MenuLayer` for scrolling, so the cause is in the SDK or in QEMU, not in
the app code.

### Headless Environments

If you're running in an environment without a window server (e.g., headless Linux, Docker, CI), you must add `--vnc` to **all commands that interact with the emulator**. This includes app installs, screenshots, button presses, and any `emu-*` commands:

```bash
pebble install --emulator emery --vnc
pebble screenshot --vnc --scale 6 --no-open screenshot.png
pebble emu-button --emulator emery --vnc click select
```

The `--vnc` flag enables a VNC-based display backend that doesn't require X11.

## SDK Documentation

The full Pebble SDK documentation is available at https://developer.repebble.com.

An index of every page is at https://developer.repebble.com/llms.txt. Use it to discover what's available. Every page also has a Markdown version: append `.md` to any documentation URL to fetch plain Markdown instead of HTML (e.g. `https://developer.repebble.com/guides/events-and-services/buttons.md`). Prefer the `.md` form when reading docs.

The C headers are the most exact reference. They are in the SDK at
`sdk-core/pebble/<platform>/include/pebble.h` (on macOS, under
`~/Library/Application Support/Pebble SDK/SDKs/current`).

## Emulator Button Control

Control emulator buttons programmatically with `pebble emu-button`:

```bash
# Click a button (press and release)
pebble emu-button click select

# Long press (e.g., 2 seconds to exit app)
pebble emu-button click back --duration 2000

# Repeat clicks (e.g., scroll down 5 times)
pebble emu-button click down --repeat 5

# Faster repeat interval
pebble emu-button click up --repeat 3 --interval 100
```

**Actions:**

- `click` - Press then release (use `--duration` for long press)
- `push` - Hold button down (use `release` to let go)
- `release` - Release all buttons

**Buttons:** `back`, `up`, `select`, `down`

## Writing

All prose (comments, docs, commit messages) follows the `ste-writing` skill:
Simplified Technical English.

## AI Code Review Guidelines

- Once you think you've fulfilled the user's request, ask yourself if you see any issues with the current screenshot, and if there are any differences between the screenshot and the reference image or the user's description. If so, fix them.
