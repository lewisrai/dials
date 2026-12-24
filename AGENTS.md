# AGENTS.md

## Project

Single-target Pebble watchface for `gabbro` written against the Pebble C SDK. `src/c/dials.c` is the app entrypoint. `package.json` defines the watchface UUID, `gabbro` target, `health` capability, and bitmap resource `FACE` (`resources/face.png`). There is no JS or worker code currently.

The window stacks a full-screen transparent `Layer` over the static `BitmapLayer`. `resources/face.png` contains the black/`#AAAAFF` markings; `overlay_update()` draws all dynamic content in white (`GColorWhite`, `#FFFFFF`): date text, time hands, and the battery/step hands. Dial geometry is duplicated between `resources/face.py` and `overlay_update()` (for example, the subarea center distance of `50`); update both when moving dials.

## Commands

- Build: `.venv/bin/pebble build` (uses the project venv; output is `build/dials.pbw`).
- Install to the emulator: `.venv/bin/pebble install --emulator gabbro`.
- Format C: `clang-format -i src/c/dials.c` (`.clang-format` enforces 4-space indentation, left-aligned pointers, 100 columns).
- There is no test suite; verify changes by building and checking the watchface in the emulator.

`wscript` globs `src/c/**/*.c`, so new C sources are picked up without editing a file list. Generated files under `build/` should not be edited; `build/` and `.venv/` are untracked.

## Artwork workflow

- `resources/face.py` is a Krita Scripter script, not a Pebble build input or standalone CPython script. Run it from Krita (Tools > Scripts > Scripter) with `resources/face.kra` active, the document at 260x260 RGBA/U8, and an unlocked paint layer selected at the origin. It replaces that layer's contents with the black/`#AAAAFF` artwork.
- After running it, save/export the result as `resources/face.png`; the watchface loads that file as `RESOURCE_ID_FACE`. Editing `face.py` alone does not change the watchface; the PNG must be regenerated and rebuilt.
- Krita's Scripter needs its Qt Python bindings. On this Arch-based machine install `python-pyqt6` if Python plugins fail to load; `.venv` cannot run `face.py` because the `krita` Python module is only available inside Krita.
- New Pebble resources must be added under `resources/` and declared in `package.json` under `pebble.resources.media`.

## Constraints

- Do not change the UUID, `targetPlatforms`, or `capabilities` in `package.json` unless the task requires it; changing the UUID makes it a different watchface, and code using health APIs needs the declared `health` capability.
